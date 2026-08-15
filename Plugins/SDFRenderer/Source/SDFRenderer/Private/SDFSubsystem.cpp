#include "SDFSubsystem.h"
#include "SDFViewExtension.h"
#include "Engine/World.h"

bool USDFSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	// World subsystems are created for every world type: editor, preview thumbnails, PIE
	// Without this gate, several extensions registered at once, all firing, and an unreadable log
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld();
}

void USDFSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	ViewExtension = FSceneViewExtensions::NewExtension<FSDFViewExtension>();

	UE_LOG(LogTemp, Warning, TEXT("SDFSubsystem: view extension registered"));
}

void USDFSubsystem::Deinitialize()
{
	// Dropping the last reference deregisters it
	// The engine keeps it alive until the render thread has finished the in-flight frame
	ViewExtension.Reset();

	UE_LOG(LogTemp, Warning, TEXT("SDFSubsystem: view extension released"));

	Super::Deinitialize();
}