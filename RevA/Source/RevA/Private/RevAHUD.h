#pragma once

#include "GameFramework/HUD.h"
#include "reva/Simulation.h"
#include "RevAHUD.generated.h"

class ARevACharacter;
struct FRevAShellPreview;
struct FRevAEquipmentPreview;

UCLASS()
class ARevAHUD final : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
	void ShowGatherResult(reva::GatherResult Result, reva::Stack Stack);
	void ShowCraftResult(reva::CraftResult Result);
	void ShowFeedback(const FString& Message);

private:
	void DrawInventory(const reva::Simulation& Sim, bool bRecipeOpen);
	void DrawRecipe(const reva::Simulation& Sim, const reva::Recipe& Recipe);
	void DrawBuild(const reva::Simulation& Sim, const FRevAShellPreview& Preview, bool bDebug);
	void DrawEquipment(const reva::Simulation& Sim, const FRevAEquipmentPreview& Preview, bool bDebug);
	void DrawInteraction(const reva::Simulation& Sim, const ARevACharacter& Pawn);
	void Label(const FString& Text, float X, float Y, FLinearColor Color, float Size, float Align = 0.f);
	void Key(const TCHAR* Button, float X, float Y);
	float HudScale = 1.f;
	void DrawItemIcon(reva::Item Item, float X, float Y, float Scale);
	FString Feedback;
	double FeedbackUntil = 0.0;
};
