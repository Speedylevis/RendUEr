#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "SDFViewerPawn.generated.h"

class UCameraComponent;

UCLASS()
class RENDUER_API ASDFViewerPawn : public APawn
{
	GENERATED_BODY()
	
public:
	ASDFViewerPawn();
	
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	
	void ResetView();
	float GetMoveSpeed() const { return MoveSpeed; }
	
	// Tag a CameraActor with this to choose it as home when the level has several
	static const FName HomeCameraTag;
	
protected:
	UPROPERTY(VisibleAnywhere, Category = "Viewer")
	TObjectPtr<UCameraComponent> Camera;
	
	UPROPERTY(EditDefaultsOnly, Category = "Viewer")
	float MoveSpeed = 600.0f; // uu/s
	
	UPROPERTY(EditDefaultsOnly, Category = "Viewer")
	float FastMultiplier = 4.0f;
	
	// Degrees per unit of mouse input (tune to preference)
	UPROPERTY(EditDefaultsOnly, Category = "Viewer")
	float LookSensitivity = 2.5f;
	
private:
	FVector HomeLocation = FVector::ZeroVector;
	FRotator HomeRotation = FRotator::ZeroRotator;
	float HomeFOV = 83.27;
	float DefaultMoveSpeed = 600.0f;
	
	// Owned here rather than by the controller's control rotation,
	// so a reset is sone assignment and there are no legacy input scales involved
	float Yaw = 0.0f;
	float Pitch = 0.0f;
};