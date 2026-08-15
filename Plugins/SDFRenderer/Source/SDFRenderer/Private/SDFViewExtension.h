#pragma once

#include "CoreMinimal.h"
#include "SceneViewExtension.h"

class FSDFViewExtension : public FSceneViewExtensionBase
{
public:
	FSDFViewExtension(const FAutoRegister& AutoRegister);

	virtual void PrePostProcessPass_RenderThread(
		FRDGBuilder& GraphBuilder,
		const FSceneView& InView,
		const FPostProcessingInputs& Inputs) override;

private:
	uint64 FrameCounter = 0;
};