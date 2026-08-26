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

static TAutoConsoleVariable<float> CVarSDFDepthVizScale(
	TEXT("r.SDF.DepthVizScale"),
	5000.0f,
	TEXT("World units mapped to white in the depth visualisation."),
	ECVF_RenderThreadSafe);

static TAutoConsoleVariable<float> CVarSDFTestDepth(
	TEXT("r.SDF.TestDepth"),
	500.0f,
	TEXT("World-space depth of the test disc."),
	ECVF_RenderThreadSafe);

static TAutoConsoleVariable<float> CVarSDFErrorScale(
	TEXT("r.SDF.ErrorScale"),
	100.0f,
	TEXT("Amplification for the reconstruction difference views (debug 95).\n")
	TEXT("At 100, a 1 cm error saturates the channel."),
	ECVF_RenderThreadSafe);

static TAutoConsoleVariable<float> CVarSDFTRange(
	TEXT("r.SDF.TRange"),
	5000.0f,
	TEXT("World units mapped to the top of the heatmap in debug 97."),
	ECVF_RenderThreadSafe);

static TAutoConsoleVariable<float> CVarSDFRelErrorScale(
	TEXT("r.SDF.RelErrorScale"),
	100000.0f,
	TEXT("Amplification for the relative reconstruction error view (debug 99).\n")
	TEXT("At 1e5, a relative error of 1e-5 saturates the channel."),
	ECVF_RenderThreadSafe);

static TAutoConsoleVariable<int32> CVarSDFDebug(
	TEXT("r.SDF.Debug"),
	0,
	TEXT("SDF pass debug visualisation.\n")
	TEXT("  0  default (payload)\n")
	TEXT("  1  step count, greyscale        [not ported]\n")
	TEXT("  2  step count, heatmap          [not ported]\n")
	TEXT("  3  march status                 [not ported]\n")
	TEXT("  4  linear depth                 [not ported]\n")
	TEXT("  5  primitive ID                 [not ported]\n")
	TEXT("  6  surface normal               [not ported]\n")
	TEXT("  7  total field evaluations      [not ported]\n")
	TEXT("  8  map/mapShaded drift          [not ported]\n")
	TEXT("  9  white furnace                [not ported]\n")
	TEXT(" 90  flat magenta (plumbing)\n")
	TEXT(" 91  heatmap ramp\n")
	TEXT(" 92  IdColor swatches\n")
	TEXT(" 93  screen UV\n")
	TEXT(" 94  ray direction\n")
	TEXT(" 95  ray/raster reconstruction difference, per axis\n")
	TEXT(" 97  t along ray\n")
	TEXT(" 99  relative to t ray/raster reconstrution difference\n"),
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
	
    Inputs.Validate();

	FRDGTextureRef SceneColor = Inputs.SceneTextures->GetContents()->SceneColorTexture;
	FRDGTextureRef SceneDepth = Inputs.SceneTextures->GetContents()->SceneDepthTexture;
	if (!SceneColor || !SceneDepth)
	{
		return;
	}

	RDG_EVENT_SCOPE(GraphBuilder, "SDFRaymarch");

	FSDFRaymarchPS::FParameters* PassParameters = GraphBuilder.AllocParameters<FSDFRaymarchPS::FParameters>();

	// ELoad, not EClear: everything the base pass drew must survive.
	PassParameters->RenderTargets[0] = FRenderTargetBinding(SceneColor, ERenderTargetLoadAction::ELoad);
	
	PassParameters->RenderTargets.DepthStencil = FDepthStencilBinding(
		SceneDepth,
		ERenderTargetLoadAction::ELoad,      // depth
		ERenderTargetLoadAction::ELoad,      // stencil
		FExclusiveDepthStencil::DepthWrite_StencilNop);
	
	PassParameters->SceneDepthTexture = SceneDepth;
	PassParameters->View = InView.ViewUniformBuffer;
	PassParameters->TestParams = FVector4f(
		CVarSDFTestDepth.GetValueOnRenderThread(), 200.0f, 0.0f, 0.0f);
	PassParameters->DepthVizParams = FVector4f(
		CVarSDFDepthVizScale.GetValueOnRenderThread(), 0.0f, 0.0f, 0.0f);
	PassParameters->DebugMode = CVarSDFDebug.GetValueOnRenderThread();
	
	PassParameters->DebugParams = FVector4f(
		CVarSDFErrorScale.GetValueOnRenderThread(),
		CVarSDFRelErrorScale.GetValueOnRenderThread(),
		CVarSDFTRange.GetValueOnRenderThread(),
		0.0f);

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