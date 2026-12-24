#include "RevACharacter.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "RevASimulationSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRevAYardTest, "RevA.Yard.Traversal",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FRevAYardTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	if (!World || World->GetMapName() != TEXT("TestYard"))
	{
		AddError(TEXT("Run in a fresh -game session on the default TestYard map."));
		return false;
	}
	auto* Player = World->GetFirstPlayerController();
	auto* Pawn = Player ? Cast<ARevACharacter>(Player->GetPawn()) : nullptr;
	auto* Host = World->GetSubsystem<URevASimulationSubsystem>();
	if (!TestNotNull(TEXT("Possessed yard character"), Pawn) || !TestNotNull(TEXT("World simulation"), Host))
	{
		return false;
	}
	TestTrue(TEXT("Empty inventory"), Host->GetSimulation().inventory() == reva::Inventory{});
	TestTrue(TEXT("Grounded at start"), Pawn->GetCharacterMovement()->IsMovingOnGround()
		&& Pawn->GetActorLocation().Equals(FVector(-1000, 0, 92), 3));

	// Wait in game seconds so the checks follow actual input and movement ticks.
	auto After = [this, WeakPawn = TWeakObjectPtr<ARevACharacter>(Pawn)](float Delay, TFunction<void()> Check)
	{
		AddCommand(new FFunctionLatentCommand([this, WeakPawn, Delay, Check, Start = -1.0]() mutable
		{
			if (!WeakPawn.IsValid() || !WeakPawn->GetController())
			{
				AddError(TEXT("Character lost during traversal"));
				return true;
			}
			const double Now = WeakPawn->GetWorld()->GetTimeSeconds();
			if (Start < 0.0)
			{
				Start = Now;
			}
			if (Now - Start < Delay)
			{
				return false;
			}
			Check();
			return true;
		}));
	};
	auto Key = [Player](FKey Button, bool bDown)
	{
		Player->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), Button,
			bDown ? IE_Pressed : IE_Released, bDown ? 1.0f : 0.0f, false, FPlatformTime::Cycles64()));
	};
	auto CameraDistance = [Player, Pawn]()
	{
		return FVector::Distance(Player->PlayerCameraManager->GetCameraLocation(), Pawn->GetActorLocation() + FVector(0,0,68));
	};
	auto Reposition = [Pawn, Player](FVector Position, float Yaw)
	{
		Pawn->GetCharacterMovement()->StopMovementImmediately();
		Pawn->SetActorLocationAndRotation(Position, FRotator(0,Yaw,0));
		Player->SetControlRotation(FRotator(0,Yaw,0));
	};

	TestTrue(TEXT("Third person by default"), CameraDistance() > 300);
	TestTrue(TEXT("Initial view looks down the lane"), Player->GetControlRotation().GetNormalized().Pitch < -10.0);
	if (FParse::Param(FCommandLine::Get(), TEXT("YardScreenshots")))
	{
		FScreenshotRequest::RequestScreenshot(TEXT("YardStart"), false, true);
	}
	After(0.25f, [Key]() { Key(EKeys::V, true); });
	After(0.15f, [=, this]()
	{
		Key(EKeys::V, false);
		TestTrue(TEXT("Eye view"), CameraDistance() < 2);
		if (FParse::Param(FCommandLine::Get(), TEXT("YardScreenshots")))
		{
			FScreenshotRequest::RequestScreenshot(TEXT("YardEye"), false, true);
		}
		Key(EKeys::W, true);
		Key(EKeys::LeftShift, true);
	});
	After(0.65f, [=, this]()
	{
		TestTrue(TEXT("Sprinting forward"), Pawn->GetVelocity().X > 550);
		Key(EKeys::LeftShift, false);
		Key(EKeys::V, true);
	});
	After(0.3f, [=, this]()
	{
		Key(EKeys::V, false);
		TestTrue(TEXT("Back to walk speed"), FMath::IsNearlyEqual(Pawn->GetVelocity().X, 425.0, 2.0));
		TestTrue(TEXT("Follow camera restored"), CameraDistance() > 300);
	});
	After(1.8f, [=, this]()
	{
		Key(EKeys::W, false);
		TestTrue(TEXT("Capsule stops at barrier"), FMath::IsNearlyEqual(Pawn->GetActorLocation().X, -86.0, 3.0));
		Player->SetControlRotation(FRotator(0,180,0));
	});
	After(0.2f, [=, this]()
	{
		TestTrue(TEXT("Camera retracts against barrier"), CameraDistance() < 36);
		Reposition({-250,0,92}, 0);
		FHitResult Hit;
		const FVector Start = Pawn->GetActorLocation();
		const bool bHit = World->LineTraceSingleByChannel(Hit, Start, Start + FVector(220,0,0),
			ECC_Visibility, FCollisionQueryParams(NAME_None, false, Pawn));
		TestTrue(TEXT("Gold line is two metres from barrier"), bHit && FMath::IsNearlyEqual(Hit.Distance, 200.0f, 1.0f));
		Key(EKeys::SpaceBar, true);
		Key(EKeys::D, true);
	});
	After(0.35f, [=, this]()
	{
		Key(EKeys::D, false);
		Key(EKeys::SpaceBar, false);
		TestTrue(TEXT("Jump and strafe"), Pawn->GetActorLocation().Z > 140 && Pawn->GetActorLocation().Y > 10);
	});
	After(0.95f, [=, this]()
	{
		TestTrue(TEXT("Landed"), Pawn->GetCharacterMovement()->IsMovingOnGround());
		Reposition({-375,675,92}, 0);
		Key(EKeys::W, true);
	});
	After(1.55f, [=, this]()
	{
		TestTrue(TEXT("Walk through gate"), Pawn->GetActorLocation().X > 125);
		Reposition({-580,-685,92}, 0);
	});
	After(1.65f, [=, this]()
	{
		Key(EKeys::W, false);
		TestTrue(TEXT("Climb steps to landing"), FMath::IsNearlyEqual(Pawn->GetActorLocation().Z, 192.0, 4.0));
		Reposition({-1000,0,92}, 0);
		Key(EKeys::S, true);
		Key(EKeys::A, true);
	});
	After(0.45f, [=, this]()
	{
		Key(EKeys::S, false);
		Key(EKeys::A, false);
		TestTrue(TEXT("Reverse and left"), Pawn->GetActorLocation().X < -1050 && Pawn->GetActorLocation().Y < -50);
		for (const auto& Axis : {EKeys::MouseX, EKeys::MouseY})
		{
			Player->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0),
				Axis, 50.0f, 0.016f, 1, FPlatformTime::Cycles64()));
		}
	});
	After(0.2f, [=, this]()
	{
		const FRotator View = Player->GetControlRotation().GetNormalized();
		TestTrue(TEXT("Mouse right and up increase yaw and pitch"), View.Yaw > 1.0 && View.Pitch > 1.0);
		Reposition({-1500, 0, 92}, 180);
		Key(EKeys::W, true);
	});
	After(1.7f, [=, this]()
	{
		Key(EKeys::W, false);
		TestTrue(TEXT("W follows yaw and perimeter prevents a fall"),
			FMath::IsNearlyEqual(Pawn->GetActorLocation().X, -1964.0, 3.0) && Pawn->GetCharacterMovement()->IsMovingOnGround());
		TestTrue(TEXT("Traversal leaves inventory empty"), Host->GetSimulation().inventory() == reva::Inventory{});
	});
	return true;
}

#endif
