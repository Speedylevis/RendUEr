#pragma once

#include "CoreMinimal.h"
#include "../Public/SDFPrimitive.h"

// Owns the CPU primitive list
// The renderer only ever sees FSDFPrimitive
namespace SDFAuthoredScene
{
	// initSceneAuthored(), built once, immutable afterwards
	TConstArrayView<FSDFPrimitive> GetAuthored();
	
	void BuildFrameList(TArray<FSDFPrimitive>& Out, int32 NudgeIndex, float NudgeX);
}