#include "RevAPickup.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "RevACharacter.h"
#include "RevAHUD.h"
#include "RevASimulationSubsystem.h"
#include "RevAYardInput.h"
#include "Components/BoxComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRevAGatheringTest, "RevA.Gathering.Interaction",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FRevAGatheringTest::RunTest(const FString& Parameters)
{
	using reva::Item;
	UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	if (!World || World->GetMapName() != TEXT("TestYard"))
	{
		AddError(TEXT("Use a fresh TestYard game client."));
		return false;
	}
	auto* Player = World->GetFirstPlayerController();
	auto* Pawn = Player ? Cast<ARevACharacter>(Player->GetPawn()) : nullptr;
	auto* Host = World->GetSubsystem<URevASimulationSubsystem>();
	if (!TestNotNull(TEXT("Possessed character"), Pawn) || !TestNotNull(TEXT("Simulation"), Host)
		|| !TestNotNull(TEXT("Inventory HUD"), Cast<ARevAHUD>(Player->GetHUD())))
	{
		return false;
	}

	const auto Initial = Host->SaveSnapshot();
	auto CheckStock = [=, this](int64 Stone, int64 Sticks, int64 Fiber)
	{
		const auto& Sim = Host->GetSimulation();
		const auto& Stock = Sim.inventory();
		TestEqual(TEXT("Stone"), Stock.count(Item::Stone), Stone);
		TestEqual(TEXT("Sticks"), Stock.count(Item::Stick), Sticks);
		TestEqual(TEXT("Fiber"), Stock.count(Item::PlantFiber), Fiber);
		TestTrue(TEXT("Stone accounted for"), Sim.pickup(10) == reva::Stack{Item::Stone, 1 - Stone});
		TestTrue(TEXT("Sticks accounted for"), Sim.pickup(20) == reva::Stack{Item::Stick, 2 - Sticks});
		TestTrue(TEXT("Fiber accounted for"), Sim.pickup(30) == reva::Stack{Item::PlantFiber, 2 - Fiber});
		int32 Visible = 0;
		for (TActorIterator<ARevAPickup> It(World); It; ++It)
		{
			if (!It->IsHidden() && It->GetSourceId() < 40) ++Visible;
		}
		TestEqual(TEXT("Remaining visible loose stacks"), Visible, (Stone == 0) + (Sticks == 0) + (Fiber == 0));
	};
	auto CheckTarget = [=, this](reva::PickupId Id, bool bNear)
	{
		const auto Target = ARevAPickup::FindTarget(*Pawn);
		TestTrue(TEXT("Prompt matches source and reach"), Target && Target->Id == Id && Target->InReach() == bNear);
	};
	const FRevAYardInput Input{*this, Pawn, Player};

	CheckStock(0, 0, 0);
	CheckTarget(10, true);
	Input.Capture(TEXT("GatherStart"));
	// A temporary wall stands between the player and the in-range stone.
	auto* Wall = World->SpawnActor<AActor>();
	auto* Box = NewObject<UBoxComponent>(Wall);
	Wall->SetRootComponent(Box);
	Box->InitBoxExtent(FVector(5, 140, 120));
	Box->SetCollisionProfileName(TEXT("BlockAll"));
	Box->RegisterComponent();
	Input.After(3, [Wall]() { Wall->SetActorLocation(FVector(-910, 0, 120)); });
	auto CheckBlocked = [=, this]()
	{
		TestFalse(TEXT("Wall prevents targeting"), ARevAPickup::FindTarget(*Pawn).IsSet());
		CheckStock(0, 0, 0);
	};
	Input.Tap(EKeys::E);
	Input.After(2, CheckBlocked);
	Input.Tap(EKeys::V);
	Input.Tap(EKeys::E);
	Input.After(2, [=, this]()
	{
		CheckBlocked();
		TestTrue(TEXT("First person"), Pawn->FindComponentByClass<USpringArmComponent>()->TargetArmLength == 0);
		Wall->Destroy();
		Pawn->SetActorLocation({-1020, 49, 92});
	});
	Input.Tap(EKeys::E);
	Input.After(2, [=]()
	{
		CheckStock(0, 0, 0);
		CheckTarget(10, false);
		Pawn->SetActorLocation({-1000, 0, 92});
	});
	Input.Tap(EKeys::E);
	Input.After(2, [=, this]()
	{
		CheckStock(1, 0, 0);
		CheckTarget(20, false);
		TestTrue(TEXT("Restore fresh state"), Host->RestoreSnapshot(Initial));
		CheckStock(0, 0, 0);
		CheckTarget(10, true);
	});
	Input.Tap(EKeys::V);
	Input.After(3, [=]()
	{
		CheckTarget(10, true);
		Input.Key(EKeys::E, true);
	});
	Input.After(3, [=]()
	{
		CheckStock(1, 0, 0);
		CheckTarget(20, false);
		Input.Capture(TEXT("GatherApproach"));
		Input.Key(EKeys::W, true);
	});
	Input.WalkTo(20);
	Input.After(2, [=]() { Input.Key(EKeys::E, false); });
	Input.After(12, [=]()
	{
		CheckStock(1, 0, 0);
		CheckTarget(20, true);
	});
	Input.Tap(EKeys::E);
	Input.Tap(EKeys::E);
	Input.After(3, [=]()
	{
		CheckStock(1, 2, 0);
		Input.Key(EKeys::W, true);
	});
	Input.WalkTo(30);
	Input.Tap(EKeys::V);
	Input.After(12, [=]()
	{
		CheckTarget(30, true);
		Input.Capture(TEXT("GatherFiber"));
	});
	Input.Tap(EKeys::E);
	Input.Tap(EKeys::E);
	Input.After(5, [=, this]()
	{
		CheckStock(1, 2, 2);
		Input.Capture(TEXT("GatherComplete"));
		const auto Complete = Host->SaveSnapshot();
		TestTrue(TEXT("Restore pre-gather"), Host->RestoreSnapshot(Initial));
		CheckStock(0, 0, 0);
		TestTrue(TEXT("Restore depleted"), Host->RestoreSnapshot(Complete));
		CheckStock(1, 2, 2);
		TestFalse(TEXT("No depleted prompt"), ARevAPickup::FindTarget(*Pawn).IsSet());
		TestTrue(TEXT("Duplicate request rejected"), Host->Gather(10) == reva::GatherResult::Depleted);
		CheckStock(1, 2, 2);
	});
	return true;
}

#endif
