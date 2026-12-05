#pragma once

#include "CoreMinimal.h"
#include "../Public/SDFPrimitive.h"

// forward-declare the params struct
struct FSDFRandomSceneParams;

// Owns the CPU primitive list
// The renderer only ever sees FSDFPrimitive
// Built once and immutable after
namespace SDFAuthoredScene
{
	// initSceneAuthored()
	TConstArrayView<FSDFPrimitive> GetAuthored();
	
	// initSceneFurnace()
	TConstArrayView<FSDFPrimitive> GetFurnace();
	
	// Scene is r.SDF.Scene
	// Random is only read for SDF_SCENE_RANDOM
	// Test sphere doesn't read the buffer, so it gets authored list
	void BuildFrameList(TArray<FSDFPrimitive>& Out, int32 Scene,
		const FSDFRandomSceneParams& Random, int32 NudgeIndex, float NudgeX);
}