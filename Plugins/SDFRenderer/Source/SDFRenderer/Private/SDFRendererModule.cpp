#include "Modules/ModuleManager.h"
#include "Interfaces/IPluginManager.h"
#include "ShaderCore.h"
#include "Misc/Paths.h"

class FSDFRendererModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		UE_LOG(LogTemp, Warning, TEXT("SDFRenderer: StartupModule"));

		const FString ShaderDir = FPaths::Combine(
			IPluginManager::Get().FindPlugin(TEXT("SDFRenderer"))->GetBaseDir(),
			TEXT("Shaders"));

		AddShaderSourceDirectoryMapping(TEXT("/Plugin/SDFRenderer"), ShaderDir);
	}

	virtual void ShutdownModule() override {}
};

IMPLEMENT_MODULE(FSDFRendererModule, SDFRenderer)