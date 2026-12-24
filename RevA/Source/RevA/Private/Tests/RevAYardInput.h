#pragma once

#include "RevACharacter.h"
#include "RevAPickup.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"

// Queue input between fixed 60 Hz client frames. Latent commands outlive RunTest.
struct FRevAYardInput
{
	FAutomationTestBase& Test;
	ARevACharacter* Pawn;
	APlayerController* Player;

	void Key(FKey Button, bool bDown) const
	{
		Player->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), Button,
			bDown ? IE_Pressed : IE_Released, bDown ? 1.0f : 0.0f, false, FPlatformTime::Cycles64()));
	}

	void After(int32 Frames, TFunction<void()> Step) const
	{
		Test.AddCommand(new FFunctionLatentCommand([*this, Frames, Step]() mutable
		{
			if (!IsValid(Pawn) || Pawn->GetController() != Player)
			{
				Test.AddError(TEXT("Character lost during yard input"));
				return true;
			}
			if (--Frames > 0) return false;
			Step();
			return true;
		}));
	}

	void Tap(FKey Button) const
	{
		After(2, [*this, Button]() { Key(Button, true); });
		After(2, [*this, Button]() { Key(Button, false); });
	}

	void WalkTo(reva::PickupId Id) const
	{
		Test.AddCommand(new FFunctionLatentCommand([*this, Id, Remaining = 120]() mutable
		{
			if (!IsValid(Pawn) || !IsValid(Player))
			{
				Test.AddError(TEXT("Lost character on approach"));
				return true;
			}
			const auto Target = ARevAPickup::FindTarget(*Pawn);
			if (Target && Target->Id == Id && Target->DistanceCm <= 185.0)
			{
				Key(EKeys::W, false);
				return true;
			}
			if (--Remaining == 0)
			{
				Key(EKeys::W, false);
				Test.AddError(FString::Printf(TEXT("Could not walk into reach of %llu"), Id));
				return true;
			}
			return false;
		}));
	}

	static void Capture(const TCHAR* Name)
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("YardScreenshots")))
		{
			FScreenshotRequest::RequestScreenshot(Name, false, true);
		}
	}
};
