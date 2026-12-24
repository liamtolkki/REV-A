#include "RevAHUD.h"

#include "RevAPickup.h"
#include "RevASimulationSubsystem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(RevAHUD)

namespace
{
	const FLinearColor Panel(0.007f, 0.019f, 0.031f, 0.93f);
	const FLinearColor Mint(0.23f, 0.92f, 0.79f);
	const FLinearColor Amber(1.0f, 0.66f, 0.08f);

	const TCHAR* ItemName(reva::Item Item)
	{
		switch (Item)
		{
		case reva::Item::Stone: return TEXT("Stone");
		case reva::Item::Stick: return TEXT("Sticks");
		case reva::Item::PlantFiber: return TEXT("Plant fiber");
		case reva::Item::StoneAxe: return TEXT("Stone axe");
		default: return TEXT("Unknown");
		}
	}
}

void ARevAHUD::ShowGatherResult(reva::GatherResult Result, reva::Stack Stack)
{
	if (Result == reva::GatherResult::Gathered)
	{
		Feedback = FString::Printf(TEXT("+%lld  %s"), Stack.quantity, ItemName(Stack.item));
	}
	else
	{
		Feedback = Result == reva::GatherResult::InventoryFull ? TEXT("Inventory full") : TEXT("Already gathered");
	}
	FeedbackUntil = GetWorld()->GetTimeSeconds() + 1.6;
}

void ARevAHUD::DrawItemIcon(reva::Item Item, float X, float Y, float Scale)
{
	auto Line = [&](float X1, float Y1, float X2, float Y2, FLinearColor Color, float Width = 2.0f)
	{
		DrawLine(X + X1 * Scale, Y + Y1 * Scale, X + X2 * Scale, Y + Y2 * Scale, Color, Width * Scale);
	};
	if (Item == reva::Item::Stone)
	{
		const FLinearColor Slate(0.49f, 0.67f, 0.78f);
		Line(-9, 3, -5, -5, Slate);
		Line(-5, -5, 3, -7, Slate);
		Line(3, -7, 9, 1, Slate);
		Line(9, 1, 5, 6, Slate);
		Line(5, 6, -7, 6, Slate);
		Line(-7, 6, -9, 3, Slate);
		Line(-4, -4, 1, 0, Slate, 1);
		Line(1, 0, 8, 1, Slate, 1);
	}
	else if (Item == reva::Item::Stick)
	{
		const FLinearColor Wood(0.94f, 0.49f, 0.18f);
		Line(-8, 6, 5, -8, Wood, 3);
		Line(0, -2, 0, -8, Wood);
		Line(-2, 8, 9, -4, Wood, 3);
	}
	else
	{
		const FLinearColor Leaf(0.48f, 0.87f, 0.21f);
		Line(-6, 8, 6, -5, Leaf);
		Line(-4, 5, -5, -2, Leaf);
		Line(-5, -2, 0, -7, Leaf);
		Line(0, -7, 8, -8, Leaf);
		Line(8, -8, 6, 1, Leaf);
		Line(6, 1, 1, 5, Leaf);
		Line(1, 5, -4, 5, Leaf);
	}
}

void ARevAHUD::DrawHUD()
{
	Super::DrawHUD();
	const auto* Host = GetWorld()->GetSubsystem<URevASimulationSubsystem>();
	const auto* Pawn = PlayerOwner ? PlayerOwner->GetCharacter() : nullptr;
	if (!Canvas || !Host || !Pawn) return;

	const float S = FMath::Min(Canvas->SizeX / 1280.0f, Canvas->SizeY / 720.0f);
	UFont* Font = GEngine->GetMediumFont();
	auto Label = [&](const FString& Text, float X, float Y, FLinearColor Color, float Size, float Align = 0.f)
	{
		float Width, Height;
		GetTextSize(Text, Width, Height, Font, Size * S);
		DrawText(Text, Color, X - Align * Width, Y - Height * 0.5f, Font, Size * S);
	};

	const auto& Stock = Host->GetSimulation().inventory();
	DrawRect(Panel, 24*S, 24*S, 202*S, 145*S);
	DrawRect(Mint, 24*S, 24*S, 4*S, 38*S);
	Label(TEXT("INVENTORY"), 42*S, 43*S, Mint, 1.05f);
	DrawRect(FLinearColor(0.24f,0.41f,0.46f,0.55f), 40*S, 62*S, 170*S, S);
	float Row = 82*S;
	for (auto Item : {reva::Item::Stone, reva::Item::Stick, reva::Item::PlantFiber})
	{
		DrawItemIcon(Item, 51*S, Row, S);
		Label(ItemName(Item), 73*S, Row, FLinearColor::White, 1.15f);
		const auto Count = Stock.count(Item);
		Label(FString::Printf(TEXT("%lld"), Count), 207*S, Row, Count ? Mint : FLinearColor::White, 1.25f, 1);
		Row += 33*S;
	}
	if (GetWorld()->GetTimeSeconds() < FeedbackUntil)
	{
		DrawRect(Panel, 24*S, 175*S, 202*S, 34*S);
		Label(Feedback, 41*S, 192*S, Mint, 1.1f);
	}

	const auto Target = ARevAPickup::FindTarget(*Pawn);
	if (!Target) return;
	const bool bNear = Target->InReach();
	const FVector Point = Project(Target->Marker);
	if (Point.Z > 0)
	{
		const float X = Point.X, Y = Point.Y;
		for (const float Side : {-1.f, 1.f})
		{
			DrawLine(X, Y, X + Side*8*S, Y - 8*S, Panel, 7*S);
			DrawLine(X, Y, X + Side*8*S, Y - 8*S, bNear ? Amber : FLinearColor::White, 3*S);
		}
	}
	const float Center = Canvas->SizeX * 0.5f;
	const float Y = Canvas->SizeY - 44*S;
	const FString Name(ItemName(Target->Stack.item));
	const FString Prompt = bNear
		? FString::Printf(TEXT("Gather %s  ×%lld"), *Name.ToLower(), Target->Stack.quantity)
		: FString::Printf(TEXT("%s   ·   %.1f m   ·   Move closer"), *Name, Target->DistanceCm / 100.0);
	float Width, Height;
	GetTextSize(Prompt, Width, Height, Font, 1.25f*S);
	const float Half = Width * 0.5f + (bNear ? 39 : 18)*S;
	DrawRect(Panel, Center - Half, Y - 25*S, 2*Half, 50*S);
	if (bNear)
	{
		DrawRect(Amber, Center - Half + 10*S, Y - 15*S, 30*S, 30*S);
		Label(TEXT("E"), Center - Half + 25*S, Y, FLinearColor::Black, 1.3f, 0.5f);
	}
	Label(Prompt, Center + (bNear ? 18 : 0)*S, Y, FLinearColor::White, 1.25f, 0.5f);
}
