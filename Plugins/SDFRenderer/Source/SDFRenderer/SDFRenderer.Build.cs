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
	    
        PrivateIncludePaths.AddRange(new string[]
		{
			Path.Combine(EngineDirectory, "Source/Runtime/Renderer/Internal"),
			Path.Combine(ModuleDirectory, "../../Shaders/Shared"),
		});
    }
}