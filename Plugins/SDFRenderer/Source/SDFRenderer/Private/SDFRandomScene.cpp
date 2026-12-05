#include "SDFRandomScene.h"
#include "SDFCVars.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ScopeLock.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

// Named rather than anonymous: unity builds concatenate .cpp files,
// and generic helper names would collide with other files' anonymous namespaces
namespace SDFRandomSceneImpl
{
	using SDFPrimUtil::MakePrim;
	using SDFPrimUtil::QuatIdentity;
	
	/* REGION */
	// Scene space (prototype axes: +X = UE +Y right, +Y = UE +Z up, +Z = UE -X), relative to SceneOrigin
	// Fixed region, not fixed density: density rises with count, so culling gets honestly harder
	// Footprint matches the authored cluster, so the benchmark camera frames it at the default SceneOrigin
	// Ground is at Y = -100, so a low region still reads as "on the floor" with r.SDF.Ground 1
	const FVector3f RegionMin(-420.0f, -40.0f, -420.0f);
	const FVector3f RegionMax(420.0f, 240.0f, 620.0f);
	
	/* OP MIX */
	// Cumulative thresholds on one roll: 75% union / 25% subtract, each split evenly hard / smooth
	// Every op the culling rules over, nothing they can't
	constexpr float UnionHard = 0.375f;
	constexpr float UnionSmooth = 0.750f;
	constexpr float SubtractHard = 0.875f; // remainder is smooth subtract
	
	// Only with r.SDF.RandomIntersect 1
	constexpr float IntersectFrac = 1.0f / 16.0f;
	
	// Prototype initSceneProcedural() blend range
	constexpr float BlendMin = 30.0f;
	constexpr float BlendMax = 60.0f;
	
	constexpr int32 BoundedTypes[4] = { SDF_TYPE_SPHERE, SDF_TYPE_BOX, SDF_TYPE_CAPSULE, SDF_TYPE_TORUS };
	
	/* RNG */
	// PCG-RXS-M-XS permutation (Jarzynski & Olano 2020, "Hash Functions for GPU Rendering")
	// Spelled out instead of FRandomStream so an engine upgrade can't change the sequence
	uint32 Pcg(uint32 V)
	{
		const uint32 S = V * 747796405u + 2891336453u;
		const uint32 W = ((S >> ((S >> 28u) + 4u)) ^ S) * 277803737u;
		return (W >> 22u) ^ W;
	}
	
	// Counter-based stream keyed by (seed, primitive index)
	// Draw n of primitive i is Pcg(Key + Pcg(n)), so primitive i never depends on
	// how many draws earlier primitives used: that is what makes counts nest as prefixes
	struct FSDFRng
	{
		uint32 Key;
		uint32 Counter = 0;
		
		FSDFRng(int32 Seed, int32 Index)
			: Key(Pcg(static_cast<uint32>(Seed) ^ Pcg(static_cast<uint32>(Index)))) {}
		
		uint32 NextU32() { return Pcg(Key + Pcg(Counter++)); }
		
		// Top 24 bits -> [0,1) exact in float, can never round up to 1.0
		float U01() { return static_cast<float>(NextU32() >> 8) * (1.0f / 16777216.0f); }
		float Signed() { return U01() * 2.0f - 1.0f; }
	};
	
	// Uniform over SO(3): a uniform point in the unit 4-ball, normalized, is a uniform unit quaternion
	// Only +, *, / and sqrt, all correctly rounded, so no sin/cos and no CRT dependence
	// Acceptance is pi^2/32 (~31%), 64 tries fail with probability ~5e-11
	FVector4f RandomRotation(FSDFRng& Rng)
	{
		for (int32 Try = 0; Try < 64; ++Try)
		{
			// Separate statements: argument evaluation order inside one constructor calls is unspecified
			const float X = Rng.Signed();
			const float Y = Rng.Signed();
			const float Z = Rng.Signed();
			const float W = Rng.Signed();
			const float L2 = X * X + Y * Y + Z * Z + W * W;
			if (L2 > 1e-6f && L2 <= 1.0f)
			{
				// q and -q are the same rotation, w >= 0 keeps DumpPrims readable
				const float S = (W < 0.0f ? -1.0f : 1.0f) / FMath::Sqrt(L2);
				return FVector4f(X * S, Y * S, Z * S, W * S);
			}
		}
		
		return QuatIdentity();
	}
	
	// Prototype initSceneProcedural() ranges
	// Box rounding tops out at 20, below the smallest half-extent (40), so sdRoundBox stays valid
	FVector4f ShapeParams(int32 Type, float A, float B, float C, float D)
	{
		switch (Type)
		{
		case SDF_TYPE_SPHERE: return FVector4f(FMath::Lerp(40.0f, 120.0f, A),
			0.0f, 0.0f, 0.0f);
		case SDF_TYPE_BOX: return FVector4f(FMath::Lerp(40.0f, 120.0f, A),
			FMath::Lerp(40.0f, 120.0f, B),FMath::Lerp(40.0f, 120.0f, C),
			FMath::Lerp(0.0f, 20.0f, D));
		case SDF_TYPE_CAPSULE: return FVector4f(FMath::Lerp(40.0f, 120.0f, A),
			FMath::Lerp(15.0f, 40.0f, B), 0.0f, 0.0f);
		case SDF_TYPE_TORUS: return FVector4f(FMath::Lerp(60.0f, 120.0f, A),
			FMath::Lerp(15.0f, 40.0f, B), 0.0f, 0.0f);
		default: return FVector4f(0.0f);
		}
	}
}

FSDFRandomSceneParams SDFRandomScene::ReadParams()
{
	// GetValueOnAnyThread reads the render-thread shadow on teh render thread and the game value otherwise,
	// so teh upload and r.SDF.DumpPrims each see what their own thread should
	FSDFRandomSceneParams P;
	P.Seed = SDFCVars::RandomSeed.GetValueOnAnyThread();
	P.Count = FMath::Clamp(SDFCVars::RandomCount.GetValueOnAnyThread(), 0, MaxCount);
	P.bIntersects = SDFCVars::RandomIntersect.GetValueOnAnyThread() != 0;
	return P;
}

TArray<FSDFPrimitive> SDFRandomScene::Generate(const FSDFRandomSceneParams& Params)
{
	using namespace SDFRandomSceneImpl;
	
	TRACE_CPUPROFILER_EVENT_SCOPE(SDF_RandomGenerate);
	
	const int32 Count = FMath::Clamp(Params.Count, 0, MaxCount);
	const FVector3f RegionCenter = (RegionMin + RegionMax) * 0.5f;
	const float RegionRadius = ((RegionMax - RegionMin) * 0.5f).Size();
	
	TArray<FSDFPrimitive> Out;
	Out.Reserve(Count + 1);
	
	/* for v1: ground at index 0
	0 - ground, identical to the authored scene's primitive 0
	Always in the list: r.SDF.Ground 0 skips it in the shader, so indices (and materials) never shift,
	and the analytic-ground step can be tested in both scenes 
	
	Out.Add(MakePrim(FVector3f(0.0f, -100.0f, 0.0f), SDF_TYPE_PLANE, QuatIdentity(),
		FVector4f(0.0f, 1.0f, 0.0f, 0.0f), SDF_OP_UNION, 0.0f, SDF_PRIM_FLAG_UNBOUNDED));
	
	for (int32 i = 1; i <= Count; ++i)
	*/
	
	for (int32 i = 0; i < Count; ++i)
	{
		// Stream numbering kept from v1 (1-based), so every shape is identical to its v1 dump but one index lower
		// FSDFRng Rng(Params.Seed, i);
		FSDFRng Rng(Params.Seed, i+1);
		
		// Fixed draw order, every value drawn whether or not this primitive's branch uses it,
		// so changing one op's mapping later doesn't reshuffle the rest of the primitive
		const float PosX = Rng.U01();
		const float PosY = Rng.U01();
		const float PosZ = Rng.U01();
		const float TypeRoll = Rng.U01();
		const float A = Rng.U01();
		const float B = Rng.U01();
		const float C = Rng.U01();
		const float D = Rng.U01();
		const float OpRoll = Rng.U01();
		const float BlendRoll = Rng.U01();
		const float IntersectRoll = Rng.U01();
		// Last: rejection sampling consumes a variable number of draws
		const FVector4f RandomRot = RandomRotation(Rng);
		
		FVector3f Position(
			FMath::Lerp(RegionMin.X, RegionMax.X, PosX),
			FMath::Lerp(RegionMin.Y, RegionMax.Y, PosY),
			FMath::Lerp(RegionMin.Z, RegionMax.Z, PosZ));
		
		int32 Type = BoundedTypes[FMath::Min(static_cast<int32>(TypeRoll * 4.0f), 3)];
		FVector4f Shape = ShapeParams(Type, A, B, C, D);
		
		int32 Op = SDF_OP_UNION;
		float Blend = 0.0f;
		const float SmoothBlend = FMath::Lerp(BlendMin, BlendMax, BlendRoll);
		
		if (OpRoll < UnionHard) { Op = SDF_OP_UNION; }
		else if (OpRoll < UnionSmooth) { Op = SDF_OP_UNION; Blend = SmoothBlend; }
		else if (OpRoll < SubtractHard) { Op = SDF_OP_SUBTRACT; }
		else { Op = SDF_OP_SUBTRACT; Blend = SmoothBlend; }
		
		// Opt-in, and its own roll, so toggling replaces ~1 in 16 primitives and leaves the rest identical
		// An intersect clips everything folded before it (ground included) to its own interior,
		// so a primitive-sized one would erase most of the scene
		// These are region-sized trimming spheres instead, shaving the outer corners
		if (Params.bIntersects && IntersectRoll < IntersectFrac)
		{
			Op = SDF_OP_INTERSECT;
			Type = SDF_TYPE_SPHERE;
			Shape = FVector4f(RegionRadius * FMath::Lerp(0.8f, 1.0f, A), 0.0f, 0.0f, 0.0f);
			Position = RegionCenter;
			Blend = 0.0f;
		}
		
		// sdPrimitive skips rotation for spheres, identity matches the authored convention
		const FVector4f Rotation = (Type == SDF_TYPE_SPHERE) ? QuatIdentity() : RandomRot;
		
		Out.Add(MakePrim(Position, Type, Rotation, Shape, Op, Blend, SDF_PRIM_FLAG_NONE));
	}
	
	/* v2: Ground last
	The fold is ordered: a cutter (or intersect) only affects what came before it,
	so a ground folded after all of them can never be carved
	Hard union: the final step is an exact min(D, plane), which the analytic-ground step can solve directly
	// r.SDF.Ground 0 skips it by flag in the shader, so its index doesn't matter there
	*/
	Out.Add(MakePrim(FVector3f(0.0f, -100.0f, 0.0f), SDF_TYPE_PLANE, QuatIdentity(),
		FVector4f(0.0f, 1.0f, 0.0f, 0.0f), SDF_OP_UNION, 0.0f, SDF_PRIM_FLAG_UNBOUNDED));
	
	return Out;
}

void SDFRandomScene::CopyCached(TArray<FSDFPrimitive>& Out, const FSDFRandomSceneParams& Params)
{
	// Render thread every frame, game thread for r.SDF.DumpPrims
	// Uncontended in practice, and the copy is the same per-frame cost is the authored path
	struct FCache
	{
		FCriticalSection Lock;
		FSDFRandomSceneParams Key;
		TArray<FSDFPrimitive> Prims;
		bool bValid = false;
	};
	
	static FCache Cache; // function-local static: thread-safe one-time init
	
	FScopeLock ScopeLock(&Cache.Lock);
	
	if (!Cache.bValid || Cache.Key != Params)
	{
		Cache.Prims = Generate(Params);
		Cache.Key = Params;
		Cache.bValid = true;
		
		// Fires only on a key change: if this prints every frame, the cache is broken
		UE_LOG(LogTemp, Log, TEXT("SDF.Random: generated seed %d, count %d (max %d), intersects %d -> %d prims incl. ground, gen v%d"),
			Params.Seed, Params.Count, MaxCount, Params.bIntersects ? 1 : 0, Cache.Prims.Num(), GeneratorVersion);
	}
	
	Out.Reset(Cache.Prims.Num());
	Out.Append(Cache.Prims);
}

static FAutoConsoleCommand GSDFRandomNextCmd(
	TEXT("r.SDF.RandomNext"),
	TEXT("Step r.SDF.RandomSeed (default +1, or pass a step, e.g. -1) and log the new seed.\n")
	TEXT("Any batch is reproducible from its seed and count."),
	FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
	{
		const int32 Step = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 1;
		const int32 Seed = SDFCVars::RandomSeed.GetValueOnGameThread() + Step;
		
		// SetByConsole: same priority as typing r.SDF.RandomSeed N, so either can follow the other
		SDFCVars::RandomSeed->Set(Seed, ECVF_SetByConsole);
		
		const int32 Scene = SDFCVars::Scene.GetValueOnGameThread();
		UE_LOG(LogTemp, Log, TEXT("SDF.Random: seed %d, count %d%s"),
			Seed,
			FMath::Clamp(SDFCVars::RandomCount.GetValueOnGameThread(), 0, SDFRandomScene::MaxCount),
			Scene == SDF_SCENE_RANDOM ? TEXT("") : TEXT(" (not visible: set r.SDF.Scene 3)"));
	})
);