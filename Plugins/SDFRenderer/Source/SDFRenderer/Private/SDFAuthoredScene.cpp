#include "SDFAuthoredScene.h"
#include "SDFCVars.h"
#include "SDFSceneBounds.h"
#include "SDFRandomScene.h"
#include "Hal/IConsoleManager.h"

namespace
{
	// QuatIdentity() and MakePrim() definitions replaced with utility functions in SDFPrimitive.h
	using SDFPrimUtil::QuatIdentity;
	using SDFPrimUtil::MakePrim;	
	
	// Literal-for-literal copy of GReferencePrims in SDFScene.ush, change both or neither
	// DBG_PRIMBUF compares the two bit for bit
	TArray<FSDFPrimitive> BuildAuthored()
	{
		return {
			// 0 - Ground
			MakePrim(FVector3f(0, -100, 0), SDF_TYPE_PLANE, QuatIdentity(),
				FVector4f(0,1,0,0), SDF_OP_UNION, 0.0f,
				SDF_PRIM_FLAG_UNBOUNDED),
			
			// 1,2 - blend seam, k on prim 2 decides fillet
			MakePrim(FVector3f(-380,40,150), SDF_TYPE_SPHERE, QuatIdentity(),
				FVector4f(120,0,0,0), SDF_OP_UNION, 0.0f,
				SDF_PRIM_FLAG_NONE),
			MakePrim(FVector3f(-190,0,180), SDF_TYPE_SPHERE, QuatIdentity(),
				FVector4f(95,0,0,0), SDF_OP_UNION, 85.0,
				SDF_PRIM_FLAG_NONE),
			
			// 3 - rotated round box
			MakePrim(FVector3f(280,70,100), SDF_TYPE_BOX,
				FVector4f(0.053000535f, 0.265002676f, 0.026500268f, 0.962425198f),
				FVector4f(150,100,120,12), SDF_OP_UNION, 0.0f,
				SDF_PRIM_FLAG_NONE),
			
			// 4 - hard cave
			MakePrim(FVector3f(180,150,30), SDF_TYPE_SPHERE, QuatIdentity(),
				FVector4f(85,0,0,0), SDF_OP_SUBTRACT, 0.0f,
				SDF_PRIM_FLAG_NONE),
			
			// 5 - smooth cave
			MakePrim(FVector3f(400,40,190), SDF_TYPE_SPHERE, QuatIdentity(),
				FVector4f(70,0,0,0), SDF_OP_SUBTRACT, 35.0f,
				SDF_PRIM_FLAG_NONE),
			
			// 6 - capsule
			MakePrim(FVector3f(-60,60,-150), SDF_TYPE_CAPSULE,
				FVector4f(0.0f,0.0f,0.479425539f,0.877582562f),
				FVector4f(120,45,0,0), SDF_OP_UNION, 0.0f,
				SDF_PRIM_FLAG_NONE),
			
			// 7 - torus
			MakePrim(FVector3f(60,70,-420), SDF_TYPE_TORUS,
				FVector4f(0.533273887f,0.0f,0.106654777f,0.8391923202f),
				FVector4f(130,38,0,0), SDF_OP_UNION, 0.0f,
				SDF_PRIM_FLAG_NONE),
			
			// 8,9,10,11 - roughness ramp, sitting on the floor
			MakePrim(FVector3f(-240,-45,620), SDF_TYPE_SPHERE, QuatIdentity(),
				FVector4f(55,0,0,0), SDF_OP_UNION, 0.0f,
				SDF_PRIM_FLAG_NONE),
			MakePrim(FVector3f(-80,-45,620), SDF_TYPE_SPHERE, QuatIdentity(),
				FVector4f(55,0,0,0), SDF_OP_UNION, 0.0f,
				SDF_PRIM_FLAG_NONE),
			MakePrim(FVector3f(80,-45,620), SDF_TYPE_SPHERE, QuatIdentity(),
				FVector4f(55,0,0,0), SDF_OP_UNION, 0.0f,
				SDF_PRIM_FLAG_NONE),
			MakePrim(FVector3f(240,-45,620), SDF_TYPE_SPHERE, QuatIdentity(),
				FVector4f(55,0,0,0), SDF_OP_UNION, 0.0f,
				SDF_PRIM_FLAG_NONE),
			
			// 12,13 - depth markers
			MakePrim(FVector3f(-520,130,-1100), SDF_TYPE_BOX,
				FVector4f(0.0f,0.149438132f,0.0f,0.988771078f),
				FVector4f(120,230,120,8), SDF_OP_UNION, 0.0f,
				SDF_PRIM_FLAG_NONE),
			MakePrim(FVector3f(460,220,-2300), SDF_TYPE_BOX,
				FVector4f(0.0f,0.342897807f,0.0f,0.939372713f),
				FVector4f(160,320,160,8), SDF_OP_UNION, 0.0f,
				SDF_PRIM_FLAG_NONE),
		};
	}
	
	// Prototype initSceneFurnace() with SCENE_PRIM_COUNT 9
	// No plane: a floor occludes half the environment and the IBL probe is not aware
	// Spacing 3r so nothing blends or self-occludes
	TArray<FSDFPrimitive> BuildFurnace()
	{
		constexpr int32 Count = 9;
		constexpr float R = 100.0f;
		constexpr float Spacing = R * 3.0f;
		const float X0 = -0.5f * Spacing * float(Count - 1);
		
		TArray<FSDFPrimitive> Out;
		Out.Reserve(Count);
		for (int32 i = 0; i < Count; i++)
		{
			Out.Add(MakePrim(FVector3f(X0 + Spacing * float(i), 0.0f, 0.0f), SDF_TYPE_SPHERE, QuatIdentity(),
				FVector4f(R, 0, 0, 0), SDF_OP_UNION, 0.0f, SDF_PRIM_FLAG_NONE));
		}
		return Out;
	}
}

TConstArrayView<FSDFPrimitive> SDFAuthoredScene::GetAuthored()
{
	// Function-local static: thread-safe one-time init
	// Never written afterwards so the render thread reads it with no lock
	static const TArray<FSDFPrimitive> Authored = BuildAuthored();
	return Authored;
}

TConstArrayView<FSDFPrimitive> SDFAuthoredScene::GetFurnace()
{
	static const TArray<FSDFPrimitive> Furnace = BuildFurnace();
	return Furnace;
}

void SDFAuthoredScene::BuildFrameList(TArray<FSDFPrimitive>& Out, int32 Scene,
	const FSDFRandomSceneParams& Random, int32 NudgeIndex, float NudgeX)
{
	if (Scene == SDF_SCENE_RANDOM)
	{
		// Cached, regenerated only when (seed, count, intersects) changes
		// Copy and upload stay per frame, so nudges and bounds behave exactly as in the authored scene
		SDFRandomScene::CopyCached(Out, Random);
	}
	else
	{
		const TConstArrayView<FSDFPrimitive> Source = (Scene == SDF_SCENE_FURNACE) ? GetFurnace() : GetAuthored();
	
		Out.Reset(Source.Num());
		Out.Append(Source.GetData(), Source.Num());
	}
	
	// Scene-space X = UE +Y (right)
	if (NudgeX != 0.0f && Out.IsValidIndex(NudgeIndex))
	{
		Out[NudgeIndex].Position.X += NudgeX;
	}
}

static FAutoConsoleCommand GSDFDumpPrimsCmd(
	TEXT("r.SDF.DumpPrims"),
	TEXT("Log the primitive list exactly as the next frame uploads it (nudge applied), with strides and offsets."),
	FConsoleCommandDelegate::CreateLambda([]()
	{
		const int32 Scene = SDFCVars::Scene.GetValueOnGameThread();
		const FSDFRandomSceneParams Random = SDFRandomScene::ReadParams();
		
		TArray<FSDFPrimitive> Prims;
		SDFAuthoredScene::BuildFrameList(
			Prims,
			Scene,
			Random,
			SDFCVars::NudgePrim.GetValueOnGameThread(),
			SDFCVars::NudgeX.GetValueOnGameThread());
		
		if (Scene == SDF_SCENE_RANDOM)
		{
			UE_LOG(LogTemp, Log, TEXT("SDF.Random: seed %d, count %d, intersects %d, gen v%d"),
				Random.Seed, Random.Count, Random.bIntersects ? 1 : 0, SDFRandomScene::GeneratorVersion);
		}
		
		UE_LOG(LogTemp, Log,
			TEXT("SDF.Primitives: %d x %d B | Position %d, Type %d, Rotation %d, Params %d, Op %d, BlendRadius %d, Flags %d, Pad %d"),
			Prims.Num(), (int32)sizeof(FSDFPrimitive),
			(int32)STRUCT_OFFSET(FSDFPrimitive, Position), (int32)STRUCT_OFFSET(FSDFPrimitive, Type),
			(int32)STRUCT_OFFSET(FSDFPrimitive, Rotation), (int32)STRUCT_OFFSET(FSDFPrimitive, Params),
			(int32)STRUCT_OFFSET(FSDFPrimitive, Op), (int32)STRUCT_OFFSET(FSDFPrimitive, BlendRadius),
			(int32)STRUCT_OFFSET(FSDFPrimitive, Flags), (int32)STRUCT_OFFSET(FSDFPrimitive, Pad));
		
		for (int32 i = 0; i < Prims.Num(); i++)
		{
			const FSDFPrimitive& P = Prims[i];
			UE_LOG(LogTemp, Log,
				TEXT("[%2d] Pos(%.9g, %.9g, %.9g) Type %d Rot(%.9g, %.9g, %.9g, %.9g) Params(%.9g, %.9g, %.9g, %.9g) Op %d Blend %.9g, Flags %d, Pad %d"),
				i,
				P.Position.X, P.Position.Y, P.Position.Z, P.Type,
				P.Rotation.X, P.Rotation.Y, P.Rotation.Z, P.Rotation.W,
				P.Params.X, P.Params.Y, P.Params.Z, P.Params.W,
				P.Op, P.BlendRadius, P.Flags, P.Pad);
		}
		
		// Same clamp as the view extension, so the logged bounds are the uploaded bounds
		float BlendScale = FMath::Max(0.0f, SDFCVars::BlendScale.GetValueOnGameThread());
		FSDFSceneBounds B = SDFSceneBounds::Compute(Prims, BlendScale);
		if (Scene == SDF_SCENE_TEST_SPHERE) { B = FSDFSceneBounds(); B.bCoversAll = false; }
		
		UE_LOG(LogTemp, Log, TEXT("SDF.SceneBounds valid %d Min(%.3f, %.3f %.3f) Max(%.3f, %.3f, %.3f)"),
			B.bValid ? 1 : 0, B.Min.X, B.Min.Y, B.Min.Z, B.Max.X, B.Max.Y, B.Max.Z);
		
		const FSDFAccelInfo A = SDFSceneBounds::ResolveAccel(Prims, B, BlendScale);
		UE_LOG(LogTemp, Log, TEXT("SDF.Accel mode %d (%s), ground index %d, plane (%.6g, %.6g, %.6g, %.6g)"),
			A.Mode, A.Reason, A.GroundIndex, A.GroundPlane.X, A.GroundPlane.Y, A.GroundPlane.Z, A.GroundPlane.W);
	})
);