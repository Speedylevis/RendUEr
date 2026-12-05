#pragma once

#include "CoreMinimal.h"
#include "../Public/SDFPrimitive.h"

// Seeded procedural scene for scaling measurements (r.SDF.Scene 3)
// Same params -> same bytes, every session, on the same build
// Primitive i depends only on (seed, i), so a smaller count is a prefix of a larger one:
// the scaling curve measures one scene growing in place, like a sculpt
struct FSDFRandomSceneParams
{
	int32 Seed = 0;
	int32 Count = 0; // generated primitives, ground excluded, already clamped
	bool bIntersects = false;
	
	bool operator==(const FSDFRandomSceneParams& O) const
	{
		return Seed == O.Seed && Count == O.Count && bIntersects == O.bIntersects;
	}
	
	bool operator!=(const FSDFRandomSceneParams& O) const { return !(*this == O); }
};

namespace SDFRandomScene
{
	// Bump whenever Generate() changes its output bytes (region, ranges, op mix, draw order)
	// Logged with every rebuild so a bookmark names the generator that made it
	// v1: ground first (index 0), carved by any cutter that reached the floor
	// v2: ground last, folded after every cutter so it can't be carved
	//constexpr int32 GeneratorVersion = 1;
	constexpr int32 GeneratorVersion = 2;
	
	// r.SDF.RandomCount clamps to this, one doubling past the largest planned baseline (512)
	constexpr int32 MaxCount = 512;
	
	// r.SDF.Random* on whichever thread calls it (render thread for upload, game thread for DumpPrims)
	FSDFRandomSceneParams ReadParams();
	
	// Pure: no CVars, no cache
	// v1: [0] is the ground plane, [1...Count] are generated
	// v2: [0...Count-1] are generated, [Count] is the ground plane
	TArray<FSDFPrimitive> Generate(const FSDFRandomSceneParams& Params);
	
	// Copies the cached list into Out, regenerating only when Params differs from cached key
	void CopyCached(TArray<FSDFPrimitive>& Out, const FSDFRandomSceneParams& Params);
}