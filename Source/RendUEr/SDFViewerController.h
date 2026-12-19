#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SDFViewerController.generated.h"

UCLASS()
class RENDUER_API ASDFViewerController : public APlayerController
{
	GENERATED_BODY()
	
public:
	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaTime) override;
	
	bool IsHelpVisible() const { return bShowHelp; }
	bool AreStaticMeshesVisible() const { return bStaticMeshes; }
	
private:
	void SetStaticMeshes(bool bVisible);
	void StepDebugView(int32 Dir);
	
	bool bShowHelp = true;
	bool bStaticMeshes = false;
};