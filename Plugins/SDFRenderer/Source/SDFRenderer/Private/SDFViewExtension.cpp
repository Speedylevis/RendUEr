#include "SDFViewExtension.h"
#include "SDFShaders.h"
#include "SDFCVars.h"
#include "ProfilingDebugging/RealtimeGPUProfiler.h"
#include "SceneView.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "PixelShaderUtils.h"
#include "PostProcess/PostProcessInputs.h"

// Registers a named bucket that `stat gpu` and Insights both report against
DECLARE_GPU_STAT_NAMED(SDFRaymarch, TEXT("SDF Raymarch"));
DECLARE_GPU_STAT_NAMED(SDFDepthCopy, TEXT("SDF Depth Copy"));

FSDFViewExtension::FSDFViewExtension(const FAutoRegister& AutoRegister)
	: FSceneViewExtensionBase(AutoRegister)
{
	UE_LOG(LogTemp, Warning, TEXT("SDFViewExtension: constructed"));
}

void FSDFViewExtension::PrePostProcessPass_RenderThread(
	FRDGBuilder& GraphBuilder,
	const FSceneView& InView,
	const FPostProcessingInputs& Inputs)
{
	if (SDFCVars::Enable.GetValueOnRenderThread() == 0) { return; }
	
	TRACE_CPUPROFILER_EVENT_SCOPE(SDF_PrePostProcessPass);
		
    Inputs.Validate();

	FRDGTextureRef SceneColor = Inputs.SceneTextures->GetContents()->SceneColorTexture;
	FRDGTextureRef SceneDepth = Inputs.SceneTextures->GetContents()->SceneDepthTexture;
	if (!SceneColor || !SceneDepth)
	{
		return;
	}
	
	// Aliased SRV + write-DSV binding of scene depth tested clean originally
	// After testing with -rhivalidation, error thrown shows conflict
	// Use non-aliased full-res copy as default
	FRDGTextureRef DepthForSRV = SceneDepth;

	if (SDFCVars::DepthCopy.GetValueOnRenderThread() != 0)
	{
		RDG_EVENT_SCOPE_STAT(GraphBuilder, SDFDepthCopy, "SDFDepthCopy");
		
		FRDGTextureDesc CopyDesc = SceneDepth->Desc;
		CopyDesc.Flags |= TexCreate_ShaderResource;
		
		static FIntPoint LoggedExtent = FIntPoint::ZeroValue;
		if (CopyDesc.Extent != LoggedExtent)
		{
			const FRHICalcTextureSizeResult SizeInfo = RHICalcTexturePlatformSize(CopyDesc);
			UE_LOG(LogTemp, Log, TEXT("SDF.SceneDepthCopy %dx%d: %llu bytes (align %u)"),
				CopyDesc.Extent.X, CopyDesc.Extent.Y, SizeInfo.Size, SizeInfo.Align);
			LoggedExtent = CopyDesc.Extent;
		}

		FRDGTextureRef DepthCopy = GraphBuilder.CreateTexture(CopyDesc, TEXT("SDF.SceneDepthCopy"));
		AddCopyTexturePass(GraphBuilder, SceneDepth, DepthCopy);

		DepthForSRV = DepthCopy;
	}

	//RDG_GPU_STAT_SCOPE deprecated, combine event and stat scope into single statement:
	RDG_EVENT_SCOPE_STAT(GraphBuilder, SDFRaymarch, "SDFRaymarch");

	FSDFRaymarchPS::FParameters* PassParameters = GraphBuilder.AllocParameters<FSDFRaymarchPS::FParameters>();

	// ELoad, not EClear: everything the base pass drew must survive
	PassParameters->RenderTargets[0] = FRenderTargetBinding(SceneColor, ERenderTargetLoadAction::ELoad);
	
	PassParameters->RenderTargets.DepthStencil = FDepthStencilBinding(
		SceneDepth,
		ERenderTargetLoadAction::ELoad, // depth
		ERenderTargetLoadAction::ELoad, // stencil
		FExclusiveDepthStencil::DepthWrite_StencilNop);

	PassParameters->SceneDepthTexture = DepthForSRV;
		
	PassParameters->View = InView.ViewUniformBuffer;
	
	PassParameters->TestDiscDepth = SDFCVars::TestDiscDepth.GetValueOnRenderThread();
	PassParameters->TestDiscRadius = SDFCVars::TestDiscRadius.GetValueOnRenderThread();
	PassParameters->DepthVizScale = SDFCVars::DepthVizScale.GetValueOnRenderThread();
	PassParameters->DebugMode = SDFCVars::Debug.GetValueOnRenderThread();
	
	const FVector SphereWorld(
		SDFCVars::SphereX.GetValueOnRenderThread(),
		SDFCVars::SphereY.GetValueOnRenderThread(),
		SDFCVars::SphereZ.GetValueOnRenderThread());

	const FVector3f SphereTranslated = FVector3f(SphereWorld + InView.ViewMatrices.GetPreViewTranslation());

	PassParameters->SphereParams = FVector4f(SphereTranslated, SDFCVars::SphereRadius.GetValueOnRenderThread());
	
	// Same LWC rule as the sphere, offset in doubles on the CPU and upload float
	const FVector SceneWorldOrigin(
		SDFCVars::SceneOriginX.GetValueOnRenderThread(),
		SDFCVars::SceneOriginY.GetValueOnRenderThread(),
		SDFCVars::SceneOriginZ.GetValueOnRenderThread());
	
	PassParameters->SceneOrigin = FVector3f(SceneWorldOrigin + InView.ViewMatrices.GetPreViewTranslation());
	PassParameters->SceneSelect = SDFCVars::Scene.GetValueOnRenderThread();
	PassParameters->GroundEnable = SDFCVars::Ground.GetValueOnRenderThread();
	PassParameters->CallsVisRange = SDFCVars::CallsVisRange.GetValueOnRenderThread();
	PassParameters->CSGEnable = SDFCVars::CSG.GetValueOnRenderThread();
	// Clamp >= 0 because a negative K flips smin into smax and prevents the /K guard from working
	PassParameters->BlendScale = FMath::Max(0.0f, SDFCVars::BlendScale.GetValueOnRenderThread());
	
	PassParameters->MaxDist = SDFCVars::MaxDist.GetValueOnRenderThread();
	PassParameters->StepScale = SDFCVars::StepScale.GetValueOnRenderThread();
	PassParameters->HitEpsMin = SDFCVars::HitEpsMin.GetValueOnRenderThread();
	PassParameters->PixelEpsFrac = SDFCVars::PixelEpsFrac.GetValueOnRenderThread();

	PassParameters->ErrorScale = SDFCVars::ErrorScale.GetValueOnRenderThread();
	PassParameters->RelErrorScale = SDFCVars::RelErrorScale.GetValueOnRenderThread();
	PassParameters->TRange = SDFCVars::TRange.GetValueOnRenderThread();
	PassParameters->StepsVisRange = SDFCVars::StepsVisRange.GetValueOnRenderThread();
	
	PassParameters->DepthDeltaRange = SDFCVars::DepthDeltaRange.GetValueOnRenderThread();
	PassParameters->WriteDepth = SDFCVars::WriteDepth.GetValueOnRenderThread();

	FGlobalShaderMap* ShaderMap = GetGlobalShaderMap(GMaxRHIFeatureLevel);
	TShaderMapRef<FSDFRaymarchPS> PixelShader(ShaderMap);

	FPixelShaderUtils::AddFullscreenPass(
		GraphBuilder,
		ShaderMap,
		RDG_EVENT_NAME("SDFRaymarchPS"),
		PixelShader,
		PassParameters,
		FIntRect(FIntPoint::ZeroValue, SceneColor->Desc.Extent),
		nullptr, // Blend
		nullptr, // Rasterizer
		TStaticDepthStencilState<true, CF_GreaterEqual>::GetRHI() // depth writer + test
	);
}