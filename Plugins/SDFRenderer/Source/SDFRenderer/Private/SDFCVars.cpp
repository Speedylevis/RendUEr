#include "SDFCVars.h"
#include "SDFDebugModes.ush"
#include "SDFSceneTypes.ush"
#include "SDFRandomScene.h"

namespace SDFCVars
{
	/* DEBUG HELP TEXT */
	// Mode numbers come from SDFDebugModes.h
	
	struct FSDFDebugModeInfo
	{
		int32 Mode;
		const TCHAR* Desc;
	};
	
	const FSDFDebugModeInfo GDebugModes[] = {
		{ DBG_DEFAULT,		TEXT("default (payload)") },
		{ DBG_STEPS_BW,	TEXT("step count, greyscale") },
		{ DBG_STEPS_C,		TEXT("step count, heatmap") },
		{ DBG_STATUS,		TEXT("march status") },
		{ DBG_DEPTH,		TEXT("linear depth, SDF over raster") },
		{ DBG_PRIM,		TEXT("primitive ID") },
		{ DBG_NORMAL,		TEXT("surface normal") },
		{ DBG_CALLS,		TEXT("total field evaluations") },
		{ DBG_DRIFT,		TEXT("map vs mapShaded distance drift (black = agree)") },
		{ DBG_FURNACE,		TEXT("white furnace error, needs r.SDF.Scene 2") },
		{ DBG_DISC,		TEXT("rung-0 test disc") },
		{ DBG_FLAT,		TEXT("flat magenta)") },
		{ DBG_HEATMAP,		TEXT("heatmap ramp") },
		{ DBG_IDCOLOR,		TEXT("IdColor swatches") },
		{ DBG_SCREENUV,	TEXT("screen UV") },
		{ DBG_RAYDIR,		TEXT("ray direction") },
		{ DBG_RECON,		TEXT("ray/raster reconstruction difference, per axis") },
		{ DBG_RAY_T,		TEXT("t along ray") },
		{ DBG_RECON_SPLIT,	TEXT("reconstruction diff, relative to t") },
		{ DBG_DEPTH_DELTA,	TEXT("signed SDF-vs-scene depth") },
		{ DBG_VIEWZ,		TEXT("t*cos vs view matrix, two paths to the same ViewZ") },
		{ DBG_CSG,			TEXT("cutter check")},
		{ DBG_PRIMBUF,		TEXT("prim buffer vs ref table, per field") },
		{ DBG_NORMAL_WORLD,TEXT("surface normal, UE world axes (gizmo colors)") },
		{ DBG_SHADOW,		TEXT("shadow visibility, RGB = key/fill/rim") },
		{ DBG_AO,			TEXT("ambient occlusion, grayscale")	},
		{ DBG_BOUNDS,		TEXT("CPU bounds and slab test against march")},
		{ DBG_ACCEL,		TEXT("accelerated trace vs full march (magenta = lost hit)")},
		{ DBG_DEPTH_CLAMP,	TEXT("depth clamp vs unclamped trace")}
	};
	
	FString BuildDebugHelp()
	{
		FString Help = TEXT("SDF pass debug visualization.\n");
		for (const FSDFDebugModeInfo& Info : GDebugModes)
		{
			Help += FString::Printf(TEXT("%3d %s\n"), Info.Mode, Info.Desc);
		}
		return Help;
	}
	
	static const FString GDebugHelp = BuildDebugHelp();
	
	/* PASS CONTROL */
	
	TAutoConsoleVariable<int32> Enable(
		TEXT("r.SDF.Enable"), 1,
		TEXT("Enable the SDF raymarching pass."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<int32> Debug(
		TEXT("r.SDF.Debug"), 0,
		*GDebugHelp,
		ECVF_RenderThreadSafe);
	
	/* SPHERE */
	
	TAutoConsoleVariable<float> SphereX(
		TEXT("r.SDF.SphereX"), 0.0f,
		TEXT("Test sphere center, world X."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> SphereY(
		TEXT("r.SDF.SphereY"), 0.0f,
		TEXT("Test sphere center, world Y."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> SphereZ(
		TEXT("r.SDF.SphereZ"), 300.0f,
		TEXT("Test sphere center, world Z."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> SphereRadius(
		TEXT("r.SDF.SphereRadius"), 100.0f,
		TEXT("Test sphere radius. Match the raster comparison mesh."),
		ECVF_RenderThreadSafe);
	
	/* MARCH TUNING */
	
	TAutoConsoleVariable<float> MaxDist(
		TEXT("r.SDF.MaxDist"), 10000.0f,
		TEXT("Ray march tMax (uu). Scene-depth clamps below it (r.SDF.DepthClamp)."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> StepScale(
		TEXT("r.SDF.StepScale"), 1.0f,
		TEXT("Multiplier on each safe step. 1.0 is conservative sphere-tracing bound."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> HitEpsMin(
		TEXT("r.SDF.HitEpsMin"), 0.05f,
		TEXT("World-unit floor on the hit epsilon, for geometry near the camera."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> PixelEpsFrac(
		TEXT("r.SDF.PixelEpsFrac"), 0.5f,
		TEXT("Hit epsilon as a fraction of the pixel footprint at t.\n")
		TEXT("Crank to 50 and the silhouette should visibly erode\n")
		TEXT("(live-wire test taht the projection term in SDFHitEps() is connected)."),
		ECVF_RenderThreadSafe);
	
	/* DEPTH */
	
	TAutoConsoleVariable<int32> WriteDepth(
		TEXT("r.SDF.WriteDepth"), 1,
		TEXT("Write SV_Depth from the march result.\n")
		TEXT("0 reverts to rung-3 overlay (no occlusion, depth buffer untouched)."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<int32> DepthCopy(
		TEXT("r.SDF.DepthCopy"), 1,
		TEXT("Read scene depth through a full-res copy\n")
		TEXT("instead of binding the same resource as SRV and DSV at the same time."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> DepthDeltaRange(
		TEXT("r.SDF.DepthDeltaRange"), 100.0f,
		TEXT("World units mapped to a saturated channel in signed depth-delta view"),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<int32> DepthClamp(
		TEXT("r.SDF.DepthClamp"), 1,
		TEXT("Clamp the march's tMax to the rasterized surface under each pixel.\n")
		TEXT("0: march to r.SDF.MaxDist and let the depth test reject occluded hits.\n")
		TEXT("The image must be identical either way, only cost changes."),
		ECVF_RenderThreadSafe);
	
	/* DEBUG VIEW SCALING */
	
	TAutoConsoleVariable<float> ErrorScale(
		TEXT("r.SDF.ErrorScale"), 100.0f,
		TEXT("Amplification for the reconstruction difference views."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> RelErrorScale(
		TEXT("r.SDF.RelErrorScale"), 100000.0f,
		TEXT("Amplification for the relative reconstruction error view."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> TRange(
		TEXT("r.SDF.Range"), 5000.0f,
		TEXT("World units mapped to the top of the heatmap in t -along-ray view."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> StepsVisRange(
		TEXT("r.SDF.StepsVisRange"), 30.0f,
		TEXT("Step count mapped to the top of the step-count views."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> DepthVizScale(
		TEXT("r.SDF.DepthVizScale"), 3000.0f,
		TEXT("World units mapped to white in the depth visualization."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> CallsVisRange(
		TEXT("r.SDF.CallsVisRange"), 100.0f,
		TEXT("Field evaluation count mapped to the top of the DBG_CALLS heatmap."),
		ECVF_RenderThreadSafe);
	
	/* RUNG-0 TEST DISC */
	
	TAutoConsoleVariable<float> TestDiscDepth(
		TEXT("r.SDF.TestDepth"), 500.0f,
		TEXT("World-space depth of the test disc."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> TestDiscRadius(
		TEXT("r.SDF.TestDiscRadius"), 200.0f,
		TEXT("Radius of the test disc, in pixels."),
		ECVF_RenderThreadSafe);
	
	/* SCENE */
	TAutoConsoleVariable<int32> Scene(
		TEXT("r.SDF.Scene"), SDF_SCENE_AUTHORED,
		TEXT("0: rung-3/4 test sphere (r.SDF.Sphere*)\n")
		TEXT("1: prototype authored scene")
		TEXT("2: white furnace (9 spheres, roughness 0-> 1, no lights, constant sky)")
		TEXT("3: seeded random scene (r.SDF.RandomSeed / RandomCount, r.SDF.RandomNext)"),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> SceneOriginX(
		TEXT("r.SDF.SceneOriginX"), 0.0f,
		TEXT("World X of the authored scene's origin."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> SceneOriginY(
		TEXT("r.SDF.SceneOriginY"), 0.0f,
		TEXT("World Y of the authored scene's origin."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> SceneOriginZ(
		TEXT("r.SDF.SceneOriginZ"), 100.0f,
		TEXT("World Z of the authored scene's origin."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<int32> Ground(
		TEXT("r.SDF.Ground"), 1,
		TEXT("Include unbounded primitives (the ground plane).\n")
		TEXT("0 avoids z-conflict with a raster floor at the same height."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<int32> CSG(
		TEXT("r.SDF.CSG"), 1,
		TEXT("1: apply each primitive's op (union / subtract / intersect).\n")
		TEXT("0: promote every op to union, so the cutters render solid (rung 5)."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> BlendScale(
		TEXT("r.SDF.BlendScale"), 1.0f,
		TEXT("Multiplier on primitive's blend radius.\n")
		TEXT("0 forces hard CSG everywhere, >1 widens fillets. Clamped >= 0"),
		ECVF_RenderThreadSafe);
	
	/* PRIMITIVE BUFFER */
	TAutoConsoleVariable<int32> NudgePrim(
		TEXT("r.SDF.NudgePrim"), 1,
		TEXT("Index of the primitive r.SDF.NudgeX moves."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> NudgeX(
		TEXT("r.SDF.NudgeX"), 0.0f,
		TEXT("Scene-space X offset (UE +Y, right) added to primitive r.SDF.NudgePrim on the CPU.\n")
		TEXT("0 must reproduce rung 6 exactly. Nonzero proves the buffer is live."),
		ECVF_RenderThreadSafe);
	
	/* NORMALS */
	TAutoConsoleVariable<float> NormalEpsMul(
		TEXT("r.SDF.NormalEpsMul"), 1.5f,
		TEXT("Tetrahedron tap offset as a multiple of the hit epsilon (prototype NORMAL_EPS_MUL).\n")
		TEXT("Too large: rounded edges flatten and fillets facet.\n")
		TEXT("Too small: float noise sparkles."),
		ECVF_RenderThreadSafe);
	
	/* SHADING */
	TAutoConsoleVariable<int32> ShadeMask(
		TEXT("r.SDF.ShadeMask"), SDF_SHADE_ALL,
		TEXT("Bitmask of shading terms, for bisecting against the prototype.\n")
		TEXT("1: direct diffuse, 2: direct specular, 4: IBL diffuse, 8: IBL Specular"),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> FurnaceMetallic(
		TEXT("r.SDF.FurnaceMetallic"), 1.0f,
		TEXT("Metallic of the furnace spheres\n")
		TEXT("1: conductor variant, 0: dielectric variant.\n")
		TEXT("Dielectric shows a gain: Filament omits Fd *= (1-F).\n"),
		ECVF_RenderThreadSafe);
	
	/* SHADOWS AND AO */
	TAutoConsoleVariable<int32> Shadows(
		TEXT("r.SDF.Shadows"), 1,
		TEXT("Soft shadows from the punctual lights.\n")
		TEXT("0: visibility = 1 for every light (rung 9 image)."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<int32> AO(
		TEXT("r.SDF.AO"), 1,
		TEXT("SDF ambient occlusion on the IBL terms.\n")
		TEXT("0: AO = 1 (rung 9 image). Always 1 in the furnace."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> SurfOffsetMul(
		TEXT("r.SDF.SurfMulOffset"), 3.0f,
		TEXT("Secondary-ray origin offset along N, x hit epsilon (prototype SURF_OFFSET_MUL).\n")
		TEXT("Too small (acne): 0 starts shadow rays on the surface and self-shadows everything.\n")
		TEXT("Too large: shadows shrink from their far ends, thin occluders lose them first.\n")
		TEXT("Contact shadows never detach: a start point pushed inside an occluder reads as blocked."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> ShadowEpsMul(
		TEXT("r.SDF.ShadowEpsMul"), 2.0f,
		TEXT("Shadow-ray occluder threshold, x hit epsilon (prototype SHADOW_EPS_MUL).\n")
		TEXT("Too large: thin gaps read as solid and shadows grow."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<float> AOScale(
		TEXT("r.SDF.AOScale"), 100.0f,
		TEXT("AO sampling reach in world units (prototype AO_SCALE).\n")
		TEXT("Taps span ~0.01-0.13 x this."),
		ECVF_RenderThreadSafe);
	
	/* RANDOM SCENE */
	// Help text built from the constant, same pattern as GDebugHelp, so the number can't drift
	static const FString GRandomCountHelp = FString::Printf(
		TEXT("Generated primitives for r.SDF.Scene 3, ground excluded. Clamped to [0, %d].\n")
		TEXT("Primitive i depends only on (seed, i): a smaller count is a prefix of a larger one."),
		SDFRandomScene::MaxCount);
	
	TAutoConsoleVariable<int32> RandomSeed(
		TEXT("r.SDF.RandomSeed"), 1,
		TEXT("Seed for r.SDF.Scene 3. The same seed and count always generate the same primitives.\n")
		TEXT("r.SDF.RandomNext steps it."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<int32> RandomCount(
		TEXT("r.SDF.RandomCount"), 64,
		*GRandomCountHelp,
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<int32> RandomIntersect(
		TEXT("r.SDF.RandomIntersect"), 0,
		TEXT("1: ~1 in 16 generated primitives become region-sized intersect volumes.\n")
		TEXT("Leave 0 for scaling runs: intersects can never be culled and would muddy the curve."),
		ECVF_RenderThreadSafe);
	
	/* MARCH ACCELERATION */
	TAutoConsoleVariable<int32> BoxInterval(
		TEXT("r.SDF.BoxInterval"), 1,
		TEXT("Clip the march to the scene AABB, padded by the hit epsilon at r.SDF.MaxDist.\n")
		TEXT("Rays that miss the box are discarded without marching.\n")
		TEXT("Only acts when no unbounded primitive is active (r.SDF.Ground 0, or no ground in the scene):\n")
		TEXT("otherwise a ray that misses the box can still hit the floor."),
		ECVF_RenderThreadSafe);
	
	TAutoConsoleVariable<int32> AnalyticGround(
		TEXT("r.SDF.AnalyticGround"), 1,
		TEXT("With exactly one hard ground plane active: march only inside the padded scene AABB\n")
		TEXT("and solve the plane directly outside it, removing the floor's grazing march.\n")
		TEXT("Independent of r.SDF.BoxInterval, each acts in its own regime.\n")
		TEXT("r.SDF.DumpPrims logs which mode is live and why."),
		ECVF_RenderThreadSafe);
}