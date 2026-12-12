#include "SDFViewExtension.h"
#include "SDFShaders.h"
#include "SDFCVars.h"
#include "ProfilingDebugging/RealtimeGPUProfiler.h"
#include "SceneView.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "PixelShaderUtils.h"
#include "../../Source/SDFRenderer/Public/SDFPrimitive.h"
#include "SDFAuthoredScene.h"
#include "SDFSceneBounds.h"
#include "SDFRandomScene.h"
#include "PostProcess/PostProcessInputs.h"

// Registers a named bucket that `stat gpu` and Insights both report against
DECLARE_GPU_STAT_NAMED(SDFRaymarch, TEXT("SDF Raymarch"));
DECLARE_GPU_STAT_NAMED(SDFDepthCopy, TEXT("SDF Depth Copy"));

namespace
{
	FRDGBufferSRVRef CreatePrimitiveSRV(FRDGBuilder& GraphBuilder, int32 Scene, float BlendScale,
		uint32& OutPrimCount, FSDFSceneBounds& OutBounds, FSDFAccelInfo& OutAccel)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(SDF_UploadPrimitives);
		
		TArray<FSDFPrimitive> Prims;
		SDFAuthoredScene::BuildFrameList(
			Prims,
			Scene,
			SDFRandomScene::ReadParams(),
			SDFCVars::NudgePrim.GetValueOnRenderThread(),
			SDFCVars::NudgeX.GetValueOnRenderThread());
		
		OutPrimCount = static_cast<uint32>(Prims.Num());
		
		// From the list as uploaded, before the zero-size padding below
		// Per frame, so edits and nudges are bounded with no dirty tracking
		OutBounds = SDFSceneBounds::Compute(Prims, BlendScale);
		
		// The test sphere is drawn from SphereParams, not the buffer
		// bCoversAll = false, not just !bValid: an empty-but-covered box tells the shader to discard everything
		if (Scene == SDF_SCENE_TEST_SPHERE)
		{
			OutBounds = FSDFSceneBounds();
			OutBounds.bCoversAll = false;
		}
		
		// Same list and BlendScale as the bounds, before the zero-size padding
		OutAccel = SDFSceneBounds::ResolveAccel(Prims, OutBounds, BlendScale);
		
		// RDG rejects zero-sized buffers
		// The shader loops on SDFPrimCount, so this element is never read
		if (Prims.IsEmpty()) { Prims.AddZeroed(); }
		
		// ERDGInitialDataFlags::None
		// RDG copies into its own allocator, so the local array can die here
		FRDGBufferRef Buffer = CreateStructuredBuffer(
			GraphBuilder,
			TEXT("SDF.Primitives"), // the name to look for in RenderDoc
			sizeof(FSDFPrimitive),
			Prims.Num(),
			Prims.GetData(),
			Prims.Num() * sizeof(FSDFPrimitive),
			ERDGInitialDataFlags::None);
		
		return GraphBuilder.CreateSRV(Buffer);
	}
}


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

	const int32 Scene = SDFCVars::Scene.GetValueOnRenderThread();
	
	// Clamp >= 0 because a negative K flips smin into smax and prevents the /K guard from working
	const float BlendScale = FMath::Max(0.0f, SDFCVars::BlendScale.GetValueOnRenderThread());
	
	uint32 PrimCount = 0;
	
	FSDFSceneBounds Bounds;
	FSDFAccelInfo Accel;
	FRDGBufferSRVRef PrimitivesSRV = CreatePrimitiveSRV(GraphBuilder, Scene, BlendScale, PrimCount, Bounds, Accel);
	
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
	
	PassParameters->BlendScale = BlendScale;
	
	PassParameters->SceneBoundsMin = Bounds.Min;
	PassParameters->SceneBoundsMax = Bounds.Max;
	PassParameters->SceneBoundsValid = Bounds.bValid ? 1 : 0;
	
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
	
	PassParameters->SDFPrimitives = PrimitivesSRV;
	PassParameters->SDFPrimCount = PrimCount;
	PassParameters->SceneSelect = Scene;
	
	// Zero collapses all four taps into one point, causes G = 0, and normalize returns NaN
	PassParameters->NormalEpsMul = FMath::Max(1e-3f, SDFCVars::NormalEpsMul.GetValueOnRenderThread());
	
	// Rung 9 shading
	PassParameters->ShadeMask = static_cast<uint32>(SDFCVars::ShadeMask.GetValueOnRenderThread()) & SDF_SHADE_ALL;
	// Prototype rule: metallic is 0 or 1
	// Clamp so a typo can't push F0 outside [0.04, 1]
	PassParameters->FurnaceMetallic = FMath::Clamp(SDFCVars::FurnaceMetallic.GetValueOnRenderThread(), 0.0f, 1.0f);

	// Occlusion
	PassParameters->ShadowEnable = SDFCVars::Shadows.GetValueOnRenderThread();
	PassParameters->AOEnable = SDFCVars::AO.GetValueOnRenderThread();
	// 0 is allowed on purpose as the acne demonstration
	PassParameters->SurfOffsetMul = FMath::Max(0.0f, SDFCVars::SurfOffsetMul.GetValueOnRenderThread());
	PassParameters->ShadowEpsMul = FMath::Max(0.0f, SDFCVars::ShadowEpsMul.GetValueOnRenderThread());
	// SDFCalcAO divides by this
	PassParameters->AOScale = FMath::Max(1.0f, SDFCVars::AOScale.GetValueOnRenderThread());
	
	PassParameters->AccelMode = Accel.Mode;
	PassParameters->GroundPlane = Accel.GroundPlane;
	
	PassParameters->DepthClamp = SDFCVars::DepthClamp.GetValueOnRenderThread();
	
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