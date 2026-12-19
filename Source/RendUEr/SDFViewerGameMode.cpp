#include "SDFViewerGameMode.h"
#include "SDFViewerController.h"
#include "SDFViewerHUD.h"
#include "SDFViewerPawn.h"

ASDFViewerGameMode::ASDFViewerGameMode()
{
	DefaultPawnClass = ASDFViewerPawn::StaticClass();
	PlayerControllerClass = ASDFViewerController::StaticClass();
	HUDClass = ASDFViewerHUD::StaticClass();
}
