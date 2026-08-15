#include "SDFViewExtension.h"
#include "SDFShaders.h"
#include "SceneView.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "PixelShaderUtils.h"
#include "PostProcess/PostProcessInputs.h"

static TAutoConsoleVariable<int32> CVarSDFEnable(
	TEXT("r.SDF.Enable"),
	1,
	TEXT("Enable the SDF raymarching pass."),
	ECVF_RenderThreadSafe);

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
	if (CVarSDFEnable.GetValueOnRenderThread() == 0)
	{
		return;
	}

	// checkSlow(InView.bIsViewInfo);
	// const FViewInfo& View = static_cast<const FViewInfo&>(InView);

    Inputs.Validate();

	FRDGTextureRef SceneColor = Inputs.SceneTextures->GetContents()->SceneColorTexture;
	if (!SceneColor)
	{
		return;
	}

	RDG_EVENT_SCOPE(GraphBuilder, "SDFRaymarch");

	FSDFRaymarchPS::FParameters* PassParameters =
		GraphBuilder.AllocParameters<FSDFRaymarchPS::FParameters>();

	// ELoad, not EClear: everything the base pass drew must survive.
	PassParameters->RenderTargets[0] =
		FRenderTargetBinding(SceneColor, ERenderTargetLoadAction::ELoad);

	FGlobalShaderMap* ShaderMap = GetGlobalShaderMap(GMaxRHIFeatureLevel);
	TShaderMapRef<FSDFRaymarchPS> PixelShader(ShaderMap);

	FPixelShaderUtils::AddFullscreenPass(
		GraphBuilder,
		ShaderMap,
		RDG_EVENT_NAME("SDFRaymarchPS"),
		PixelShader,
		PassParameters,
		InView.UnscaledViewRect);
}