using UnrealBuildTool;
using System.IO;

public class SDFRenderer : ModuleRules
{
	public SDFRenderer(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"RenderCore",   // shader infrastructure, RDG
			"RHI",          // resource types
			"Renderer",     // FPostProcessingInputs, scene textures
			"Projects"      // IPluginManager, for the shader path
		});
	    
		// Shared defines are read by both C++ and HLSL
		// SDFPrimitive.h is public and includes SDFSceneTypes.ush, so the shared path has to also be public
		PublicIncludePaths.AddRange(new string[]
		{
			Path.Combine(ModuleDirectory, "../../Shaders/Shared")
		});
		
        PrivateIncludePaths.AddRange(new string[]
		{
			Path.Combine(EngineDirectory, "Source/Runtime/Renderer/Internal")
		});
    }
}