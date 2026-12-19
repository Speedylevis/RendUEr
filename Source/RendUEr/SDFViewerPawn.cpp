#include "SDFViewerPawn.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

const FName ASDFViewerPawn::HomeCameraTag(TEXT("SDFHome"));

ASDFViewerPawn::ASDFViewerPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->FieldOfView = 83.27f; // replaced by the home camera's FOV if one is found
	Camera->bConstrainAspectRatio = false; // fill non-16:9 screens instead of letterboxing
	RootComponent = Camera;
}

void ASDFViewerPawn::BeginPlay()
{
	 Super::BeginPlay();
	
	HomeLocation = GetActorLocation();
	HomeRotation = GetActorRotation();
	HomeFOV = Camera->FieldOfView;
	DefaultMoveSpeed = MoveSpeed;
	
	// The level's benchmark camera is home, so the demo opens on the frame the measurements used
	// Tagged camera wins, otherwise the first one found, otherwise the spawn point
	ACameraActor* Home = nullptr;
	for (TActorIterator<ACameraActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(HomeCameraTag)) { Home = *It; break; }
		if (!Home) { Home = *It; }
	}
	
	if (Home)
	{
		HomeLocation = Home->GetActorLocation();
		HomeRotation = Home->GetActorRotation();
		HomeFOV = Home->GetCameraComponent()->FieldOfView;
	}
	
	ResetView();
}

void ASDFViewerPawn::ResetView()
{
	Yaw = HomeRotation.Yaw;
	Pitch = HomeRotation.Pitch;
	MoveSpeed = DefaultMoveSpeed;
	Camera->SetFieldOfView(HomeFOV);
	SetActorLocationAndRotation(HomeLocation, FRotator(Pitch, Yaw, 0.0f));
}

void ASDFViewerPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	
	// Controller ticks first (AddPawnTickDependency), so this frame's input is already processed
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) { return; }
	
	if (PC->WasInputKeyJustPressed(EKeys::R))
	{
		ResetView();
		return;
	}
	
	// Editor-style look: only while RMB is held
	if (PC->IsInputKeyDown(EKeys::RightMouseButton))
	{
		float DX = 0.0f, DY = 0.0f;
		PC->GetInputMouseDelta(DX, DY);
		Yaw += DX * LookSensitivity;
		Pitch = FMath::Clamp(Pitch + DY * LookSensitivity, -89.0f, 89.0f);
	}
	
	// Geometric, so the wheel is equally useful at 50 uu/s and at 5000 uu/s
	if (PC->WasInputKeyJustPressed(EKeys::MouseScrollUp)) { MoveSpeed *= 1.25f; }
	if (PC->WasInputKeyJustPressed(EKeys::MouseScrollDown)) { MoveSpeed /= -1.25f; }
	MoveSpeed = FMath::Clamp(MoveSpeed, 25.0f, 20000.0f);
	
	auto Axis = [PC](const FKey& Pos, const FKey& Neg)
	{
		return (PC->IsInputKeyDown(Pos) ? 1.0f : 0.0f) - (PC->IsInputKeyDown(Neg) ? 1.0f : 0.0f);
	};
	
	const FRotator View(Pitch, Yaw, 0.0f);
	const FRotationMatrix M(View);
	
	// Forward follows pitch (fly where you look), right stays level, Q/E is world up
	const FVector Move =
		M.GetUnitAxis(EAxis::X) * Axis(EKeys::W, EKeys::S) +
		M.GetUnitAxis(EAxis::Y) * Axis(EKeys::D, EKeys::A) +
		FVector::UpVector * Axis(EKeys::E, EKeys::Q);
	
	const bool bFast = PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
	const float Speed = MoveSpeed * (bFast ? FastMultiplier : 1.0f);
	
	SetActorLocationAndRotation(GetActorLocation() + Move.GetSafeNormal() * Speed * DeltaSeconds, View);
}