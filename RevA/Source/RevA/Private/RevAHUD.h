#pragma once

#include "GameFramework/HUD.h"
#include "reva/Simulation.h"
#include "RevAHUD.generated.h"

UCLASS()
class ARevAHUD final : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
	void ShowGatherResult(reva::GatherResult Result, reva::Stack Stack);

private:
	void DrawItemIcon(reva::Item Item, float X, float Y, float Scale);
	FString Feedback;
	double FeedbackUntil = 0.0;
};
