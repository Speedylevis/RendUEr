#pragma once

#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"

// Every r.SDF tunable CVar, declared here and defined in SDFCVars.cpp

// Extern rather than file-static so multiple files can read the same variables

namespace SDFCVars
{
	/* PASS CONTROL */
	
	extern TAutoConsoleVariable<int32> Enable;
	extern TAutoConsoleVariable<int32> Debug;
	
	/* SPHERE */
	// Authored in world space, pre-tanslated before upload
	
	extern TAutoConsoleVariable<float> SphereX;
	extern TAutoConsoleVariable<float> SphereY;
	extern TAutoConsoleVariable<float> SphereZ;
	extern TAutoConsoleVariable<float> SphereRadius;
	
	/* MARCH TUNING */
	
	extern TAutoConsoleVariable<float> MaxDist;
	extern TAutoConsoleVariable<float> StepScale;
	extern TAutoConsoleVariable<float> HitEpsMin;
	extern TAutoConsoleVariable<float> PixelEpsFrac;
	
	/* DEPTH */
	
	extern TAutoConsoleVariable<int32> WriteDepth;
	extern TAutoConsoleVariable<int32> DepthCopy;
	extern TAutoConsoleVariable<float> DepthDeltaRange;
	extern TAutoConsoleVariable<int32> DepthClamp;
	
	/* DEBUG VIEW SCALING */
	
	extern TAutoConsoleVariable<float> ErrorScale;
	extern TAutoConsoleVariable<float> RelErrorScale;
	extern TAutoConsoleVariable<float> TRange;
	extern TAutoConsoleVariable<float> StepsVisRange;
	extern TAutoConsoleVariable<float> DepthVizScale;
	extern TAutoConsoleVariable<float> CallsVisRange;
	
	/* RUNG-0 TEST DISC */
	
	extern TAutoConsoleVariable<float> TestDiscDepth;
	extern TAutoConsoleVariable<float> TestDiscRadius;
	
	/* SCENE */
	// Origin authored in world space, pre-translated before upload
	extern TAutoConsoleVariable<int32> Scene;
	extern TAutoConsoleVariable<float> SceneOriginX;
	extern TAutoConsoleVariable<float> SceneOriginY;
	extern TAutoConsoleVariable<float> SceneOriginZ;
	extern TAutoConsoleVariable<int32> Ground;
	extern TAutoConsoleVariable<int32> CSG;
	extern TAutoConsoleVariable<float> BlendScale;
	
	/* PRIMITIVE BUFFER */
	// Liveness test: slide on primitive along scene X after hte CPU list is built
	extern TAutoConsoleVariable<int32> NudgePrim;
	extern TAutoConsoleVariable<float> NudgeX;
	
	/* NORMALS */
	extern TAutoConsoleVariable<float> NormalEpsMul;
	
	/* SHADING */
	extern TAutoConsoleVariable<int32> ShadeMask;
	extern TAutoConsoleVariable<float> FurnaceMetallic;
	
	/* SHADOWS AND AO */
	extern TAutoConsoleVariable<int32> Shadows;
	extern TAutoConsoleVariable<int32> AO;
	extern TAutoConsoleVariable<float> SurfOffsetMul;
	extern TAutoConsoleVariable<float> ShadowEpsMul;
	extern TAutoConsoleVariable<float> AOScale;
	
	/* RANDOM SCENE */
	// Generator inputs, r.SDF.Scene 3
	// Seed + count (+ intersect toggle) fully reproduce a batch
	extern TAutoConsoleVariable<int32> RandomSeed;
	extern TAutoConsoleVariable<int32> RandomCount;
	extern TAutoConsoleVariable<int32> RandomIntersect;
	
	/* MARCH ACCELERATION */
	extern TAutoConsoleVariable<int32> BoxInterval;
	extern TAutoConsoleVariable<int32> AnalyticGround;
}