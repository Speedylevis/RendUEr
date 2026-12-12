#pragma once

#include "CoreMinimal.h"
#include "GlobalShader.h"
#include "ShaderParameterStruct.h"
#include "RenderGraphResources.h"
#include "SceneView.h"

class FSDFRaymarchPS : public FGlobalShader
{
public:
	DECLARE_GLOBAL_SHADER(FSDFRaymarchPS);
	SHADER_USE_PARAMETER_STRUCT(FSDFRaymarchPS, FGlobalShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER_STRUCT_REF(FViewUniformShaderParameters, View)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, SceneDepthTexture)
		SHADER_PARAMETER(float, TestDiscDepth)
		SHADER_PARAMETER(float, TestDiscRadius)
		SHADER_PARAMETER(float, DepthVizScale)
		SHADER_PARAMETER(FVector4f, SphereParams)
		SHADER_PARAMETER(FVector3f, SceneOrigin)
		SHADER_PARAMETER(int32, SceneSelect)
		SHADER_PARAMETER(int32, GroundEnable)
		SHADER_PARAMETER(float, MaxDist)
		SHADER_PARAMETER(float, StepScale)
		SHADER_PARAMETER(float, HitEpsMin)
		SHADER_PARAMETER(float, PixelEpsFrac)
		SHADER_PARAMETER(float, ErrorScale)
		SHADER_PARAMETER(float, RelErrorScale)
		SHADER_PARAMETER(float, TRange)
		SHADER_PARAMETER(float, StepsVisRange)
		SHADER_PARAMETER(float, CallsVisRange)
		SHADER_PARAMETER(float, DepthDeltaRange)
		SHADER_PARAMETER(int32, WriteDepth)
		SHADER_PARAMETER(int32, DebugMode)
		SHADER_PARAMETER(int32, CSGEnable)
		SHADER_PARAMETER(float, BlendScale)
		SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<FSDFPrimitive>, SDFPrimitives)
		SHADER_PARAMETER(uint32, SDFPrimCount)
		SHADER_PARAMETER(float, NormalEpsMul)
		SHADER_PARAMETER(float, FurnaceMetallic)
		SHADER_PARAMETER(uint32, ShadeMask)	
		SHADER_PARAMETER(int32, ShadowEnable)
		SHADER_PARAMETER(int32, AOEnable)
		SHADER_PARAMETER(float, SurfOffsetMul)
		SHADER_PARAMETER(float, ShadowEpsMul)
		SHADER_PARAMETER(float, AOScale)
		SHADER_PARAMETER(FVector3f, SceneBoundsMin)
		SHADER_PARAMETER(FVector3f, SceneBoundsMax)
		SHADER_PARAMETER(int32, SceneBoundsValid)
		SHADER_PARAMETER(int32, AccelMode)
		SHADER_PARAMETER(FVector4f, GroundPlane)
		SHADER_PARAMETER(int32, DepthClamp)
		RENDER_TARGET_BINDING_SLOTS()
	END_SHADER_PARAMETER_STRUCT()

	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
	}
};