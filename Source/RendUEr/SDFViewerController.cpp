#include "SDFViewerController.h"
#include "SDFViewerSettings.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Kismet/KismetSystemLibrary.h"

void ASDFViewerController::BeginPlay()
{
	Super::BeginPlay();
	
	// Replaces -ExecCmds "ShowFlag.StaticMeshes 0"
	// The flag lives on the viewport, which works the same in Development and Shipping
	SetStaticMeshes(false);
}

void ASDFViewerController::PlayerTick(float DeltaTime)
{
	// Processes input first, so the just-pressed checks below see this frame
	Super::PlayerTick(DeltaTime);
	
	using namespace SDFViewer;
	
	const bool bShift = IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
	
	/* SCENE */
	if (WasInputKeyJustPressed(EKeys::One)) { SetInt(CVarScene, SDF_SCENE_AUTHORED); }
	if (WasInputKeyJustPressed(EKeys::Two)) {SetInt(CVarScene, SDF_SCENE_RANDOM); }
	
	/* RANDOM SCENE */
	// Through the existing command, so the seed step and its log line stay in one place
	if (WasInputKeyJustPressed(EKeys::N)) { RunCommand(CmdRandomNext, bShift ? TEXT("-1") : TEXT("1")); }
	
	// Doubling steps land on the R11 baseline counts (16, ..., 512)
	if (WasInputKeyJustPressed(EKeys::Equals))
	{
		SetInt(CVarRandomCount, FMath::Min(FMath::Max(GetInt(CVarRandomCount), 1) * 2, MaxRandomCount));
	}
	if (WasInputKeyJustPressed(EKeys::Hyphen))
	{
		SetInt(CVarRandomCount, FMath::Max(GetInt(CVarRandomCount) / 2, 1));
	}
	
	/* DEBUG VIEW */
	if (WasInputKeyJustPressed(EKeys::RightBracket)) { StepDebugView(+1); }
	if (WasInputKeyJustPressed(EKeys::LeftBracket)) { StepDebugView(-1); }
	if (WasInputKeyJustPressed(EKeys::Zero)) { SetInt(CVarDebug, DBG_DEFAULT); }
	
	/* MISC */
	if (WasInputKeyJustPressed(EKeys::M)) { SetStaticMeshes(!bStaticMeshes); }
	if (WasInputKeyJustPressed(EKeys::H)) { bShowHelp = !bShowHelp; }
	
	if (WasInputKeyJustPressed(EKeys::Escape))
	{
		UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
	}
}

void ASDFViewerController::StepDebugView(int32 Dir)
{
	using namespace SDFViewer;
	
	// Looked up from the live CVar each time, so a value typed in the console (Development builds) can't desync the cycle
	// A mode outside the list restarts at Shaded
	const int32 Num = UE_ARRAY_COUNT(ViewModes);
	const int32 Current = FindViewMode(GetInt(CVarDebug));
	const int32 Next = (Current == INDEX_NONE) ? 0 : (Current + Dir + Num) % Num;
	
	SetInt(CVarDebug, ViewModes[Next].Mode);
}

void ASDFViewerController::SetStaticMeshes(bool bVisible)
{
	bStaticMeshes = bVisible;
	
	if (IConsoleVariable* Override = IConsoleManager::Get().FindConsoleVariable(TEXT("ShowFlag.StaticMeshes")))
	{
		Override->Set(2, ECVF_SetByConsole);
	}
	
	UWorld* World = GetWorld();
	if (UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr)
	{
		Viewport->EngineShowFlags.SetStaticMeshes(bVisible);
	}
}
