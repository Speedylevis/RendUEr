#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SDFViewerHUD.generated.h"

UCLASS()
class RENDUER_API ASDFViewerHUD : public AHUD
{
	GENERATED_BODY()
	
public:
	virtual void DrawHUD() override;
	
private:
	void Line(const FString& Text, const FLinearColor& Color = FLinearColor::White);
	
	float CursorY = 0.0f;
	float SmoothedFrameMs = 0.0f;
	float SmoothedGpuMs = 0.0f;
};