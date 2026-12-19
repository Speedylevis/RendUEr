#include "SDFViewerHUD.h"
#include "SDFViewerController.h"
#include "SDFViewerPawn.h"
#include "SDFViewerSettings.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Misc/App.h"
#include "RHI.h"

void ASDFViewerHUD::Line(const FString& Text, const FLinearColor& Color)
{
	UFont* Font = GEngine->GetMediumFont();
	
	// Shadowed so it stays readable over white furnace-bright surfaces and the AO view
	FCanvasTextItem Item(FVector2D(16.0f, CursorY), FText::FromString(Text), Font, Color);
	Item.EnableShadow(FLinearColor::Black);
	Canvas->DrawItem(Item);
	
	CursorY += Font->GetMaxCharHeight() + 2.0f;
}

void ASDFViewerHUD::DrawHUD()
{
	Super::DrawHUD();
	
	using namespace  SDFViewer;
	
	const ASDFViewerController* PC = Cast<ASDFViewerController>(PlayerOwner);
	const ASDFViewerPawn* ViewerPawn = PC ? Cast<ASDFViewerPawn>(PC->GetPawn()) : nullptr;
	
	// stat unit / stat gpu don't exist in Shipping, so the timing has to be drawn here
	// GPU is the whole frame's GPU time, not the SDF pass alone
	const float FrameMs = static_cast<float>(FApp::GetDeltaTime()) * 1000.0f;
	const float GpuMs = static_cast<float>(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles(0)));
	SmoothedFrameMs = FMath::Lerp(SmoothedFrameMs, FrameMs, 0.05f);
	SmoothedGpuMs = FMath::Lerp(SmoothedGpuMs, GpuMs, 0.05f);
	
	const FLinearColor Dim(0.7f, 0.7f, 0.7f);
	const int32 Scene = GetInt(CVarScene);
	const int32 Debug = GetInt(CVarDebug);
	
	CursorY = 16.0f;
	
	Line(FString::Printf(TEXT("Frame %.2f ms (%.0f fps)		GPU %.2f ms"),
		SmoothedFrameMs, 1000.0f / FMath::Max(SmoothedFrameMs, 0.001f), SmoothedGpuMs));
	
	Line(FString::Printf(TEXT("Scene: %s"),
		Scene == SDF_SCENE_AUTHORED ? TEXT("Authored") :
		Scene == SDF_SCENE_RANDOM ? TEXT("Random") : TEXT("OTHER")));
	
	if (Scene == SDF_SCENE_RANDOM)
	{
		Line(FString::Printf(TEXT("		seed %d		count %d"),
			GetInt(CVarRandomSeed), FMath::Clamp(GetInt(CVarRandomCount), 0, MaxRandomCount)));
	}
	
	Line(FString::Printf(TEXT("View: %s"), ViewModeLabel(Debug)));
	Line(FString::Printf(TEXT("Static meshes: %s"), PC && PC->AreStaticMeshesVisible() ? TEXT("on") : TEXT("off")));
	
	if (ViewerPawn)
	{
		Line(FString::Printf(TEXT("Move speed: %.0f uu/s"), ViewerPawn->GetMoveSpeed()));
	}
	
	CursorY += 10.0f;
	
	if (PC && PC->IsHelpVisible())
	{
		Line(TEXT("RMB + mouse : look     WASD : move     Q / E : down / up"), Dim);
		Line(TEXT("Shift : fast     Wheel: speed     R: reset camera"), Dim);
		Line(TEXT("1 / 2: authored / random scene"), Dim);
		Line(TEXT("N / Shift+N : next / prev seed     - / = : halve / double count"), Dim);
		Line(TEXT("[ / ] : debug view     0 : shaded     M : static meshes"), Dim);
		Line(TEXT("H : hide controls     Esc : quit"), Dim);
	}
	else
	{
		Line(TEXT("H : show controls"), Dim);
	}
}
