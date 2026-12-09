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
	
	// Every bounded primitive lies inside [Min, Max]
	// Vacuously true for a list with none (bValid false, bCoversAll true: an empty box)
	// False when a primitive had no extent, or the buffer doesn't describe what's drawn (test sphere)
	// Every march shortcut requires it
	bool bCoversAll = true;
};

// Which shortcut the shader may take this frame, and why
struct FSDFAccelInfo
{
	int32 Mode = SDF_ACCEL_NONE;
	FVector4f GroundPlane = FVector4f(0.0f); // scene space, G(P) = dot(P, xyz) + w, same value sdPrimitive returns
	int32 GroundIndex = INDEX_NONE;
	const TCHAR* Reason = TEXT("");
};

namespace SDFSceneBounds
{
	// Prototype primLocalExtent()
	// Returns false for a type with no finite extent
	bool PrimLocalExtent(const FSDFPrimitive& Prim, FVector3f& OutExtent);
	
	// Prototype computeSceneBounds(), once per upload on the CPU instead of per pixel
	// BlendScale must be the same clamped value the shader receives
	FSDFSceneBounds Compute(TConstArrayView<FSDFPrimitive> Prims, float BlendScale);
	
	// Reads r.SDF.Ground / CSG / BoxInterval / AnalyticGround on whichever thread calls it
	// Prims and BlendScale must be the list and the clamped value the bounds were computed from
	FSDFAccelInfo ResolveAccel(TConstArrayView<FSDFPrimitive> Prims, const FSDFSceneBounds& Bounds, float BlendScale);
}