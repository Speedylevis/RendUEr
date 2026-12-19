#pragma once

#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"
#include "SDFDebugModes.ush" // shared with the plugin and HLSL, on SDFRenderer's public include path
#include "SDFSceneTypes.ush"

// The game module talks to the renderer only through CVar names
// SDFCVars' externs aren't exported from the plugin (and they don't need to be)
namespace SDFViewer
{
	inline constexpr const TCHAR* CVarScene = TEXT("r.SDF.Scene");
	inline constexpr const TCHAR* CVarDebug = TEXT("r.SDF.Debug");
	inline constexpr const TCHAR* CVarRandomSeed = TEXT("r.SDF.RandomSeed");
	inline constexpr const TCHAR* CVarRandomCount = TEXT("r.SDF.RandomCount");
	inline constexpr const TCHAR* CmdRandomNext = TEXT("r.SDF.RandomNext");
	
	// Mirrors SDFRandomScene::MaxCount (plugin-private)
	// ReadParams() clamps again, so this only keeps the HUD honest
	inline constexpr int32 MaxRandomCount = 512;
	
	struct FViewMode
	{
		int32 Mode;
		const TCHAR* Label;
	};
	
	// Curated for viewers, not exhausted
	// Left out:
	//		DBG_CALLS - needs SDF_COUNT_MAP_CALLS 1
	//		DBG_PRIMBUF - needs SDF_REFERENCE_PRIMS 1
	//		DBG_FURNACE - only meaningful in r.SDF.Scene 2
	//		DBG_DRIFT - black is the pass condition, read as broken to a viewer
	//		10-15 - rung-0 harness bring-up views
	//		16-20 - needs raster geometry under every pixel, mostly the no-geometry markers with meshes off
	inline constexpr FViewMode ViewModes[] = {
		{ DBG_DEFAULT,		TEXT("Shaded") },
		{ DBG_NORMAL,		TEXT("Normals, scene space") },
		{ DBG_NORMAL_WORLD,	TEXT("Normals, UE world axes") },
		{ DBG_PRIM,		TEXT("Primitive ID") },
		{ DBG_DEPTH,		TEXT("Linear depth, SDF over raster") },
		{ DBG_SHADOW,		TEXT("Shadow visibility, RGB = key / fill / rim") },
		{ DBG_AO,			TEXT("Ambient occlusion") },
		{ DBG_STEPS_C,		TEXT("March step count, heatmap") },
		{ DBG_STEPS_BW,		TEXT("March step count, grayscale") },
		{ DBG_STATUS,		TEXT("March status: green hit / red miss / blue exhaust") },
		{ DBG_CSG,			TEXT("CSG cutter check: cyan carved wall, magenta failure") },
		{ DBG_BOUNDS,		TEXT("CPU bounds vs march: magenta failure") },
		{ DBG_ACCEL,		TEXT("Accelerated vs full march: magenta lost hit") },
		{ DBG_DEPTH_CLAMP,	TEXT("Depth clamp savings (needs static meshes on)") }
	};
	
	inline int32 FindViewMode(int32 Mode)
	{
		for (int32 i = 0; i < UE_ARRAY_COUNT(ViewModes); ++i)
		{
			if (ViewModes[i].Mode == Mode) { return i; }
		}
		return INDEX_NONE;
	}
	
	inline const TCHAR* ViewModeLabel(int32 Mode)
	{
		const int32 i = FindViewMode(Mode);
		return i == INDEX_NONE ? TEXT("(not in viewer list)") : ViewModes[i].Label;
	}
	
	inline int32 GetInt(const TCHAR* Name)
	{
		const IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name);
		return Var ? Var->GetInt() : 0;
	}
	
	// SetByConsole, the same priority r.SDF.RandomNext uses
	// SetByCode ranks below it, so once anything had set a CVar from a console,
	// a SetByCode write would be refused with only a log warning
	inline void SetInt(const TCHAR* Name, int32 Value)
	{
		if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			Var->Set(Value, ECVF_SetByConsole);
		}
	}
	
	inline void RunCommand(const TCHAR* Name, const TCHAR* Arg)
	{
		IConsoleObject* Obj = IConsoleManager::Get().FindConsoleObject(Name);
		if (IConsoleCommand* Cmd = Obj ? Obj->AsCommand() : nullptr)
		{
			Cmd->Execute(TArray<FString>{ FString(Arg) }, nullptr, *GLog);
		}
	}
}