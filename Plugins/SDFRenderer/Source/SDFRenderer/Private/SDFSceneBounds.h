#pragma once

#include "CoreMinimal.h"
#include "../Public/SDFPrimitive.h"

// Scene-space AABB over every bounded primitive
// Scene-space is the frame GRHISupportsPrimitiveShaders.Position is authored in
// (prototype axes, relative to SceneOrigin),
// so no LWC or per-view translation is involved
struct FSDFSceneBounds
{
	FVector3f Min = FVector3f(0.0f);
	FVector3f Max = FVector3f(0.0f);
	bool bValid = false; // false = nothing to bound, or something that can't be bounded
};

namespace SDFSceneBounds
{
	// Prototype primLocalExtent()
	// Returns false for a type with no finite extent
	bool PrimLocalExtent(const FSDFPrimitive& Prim, FVector3f& OutExtent);
	
	// Prototype computeSceneBounds(), once per upload on the CPU instead of per pixel
	// BlendScale must be the same clamped value the shader receives
	FSDFSceneBounds Compute(TConstArrayView<FSDFPrimitive> Prims, float BlendScale);
}