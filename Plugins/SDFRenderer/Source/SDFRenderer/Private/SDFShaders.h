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
		SHADER_PARAMETER(FVector4f, TestParams)
		SHADER_PARAMETER(FVector4f, DepthVizParams)
		SHADER_PARAMETER(FVector4f, DebugParams)
		SHADER_PARAMETER(FVector4f, SphereParams)
		SHADER_PARAMETER(FVector4f, MarchParams)
		SHADER_PARAMETER(int32, DebugMode)
		RENDER_TARGET_BINDING_SLOTS()
	END_SHADER_PARAMETER_STRUCT()

	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
	}
};