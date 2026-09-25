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
	
	/* DEBUG VIEW SCALING */
	
	extern TAutoConsoleVariable<float> ErrorScale;
	extern TAutoConsoleVariable<float> RelErrorScale;
	extern TAutoConsoleVariable<float> TRange;
	extern TAutoConsoleVariable<float> StepsVisRange;
	extern TAutoConsoleVariable<float> DepthVizScale;
	
	/* RUNG-0 TEST DISC */
	
	extern TAutoConsoleVariable<float> TestDiscDepth;
	extern TAutoConsoleVariable<float> TestDiscRadius;
}