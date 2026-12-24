#include "RevACharacter.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "RevAHUD.h"
#include "RevASimulationSubsystem.h"
#include "RevAYardInput.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRevACraftingTest, "RevA.Crafting.FirstTool",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FRevACraftingTest::RunTest(const FString& Parameters)
{
	using reva::Item;
	using namespace std::chrono_literals;
	UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	if (!World || World->GetMapName() != TEXT("TestYard"))
	{
		AddError(TEXT("Use a fresh TestYard game client."));
		return false;
	}
	auto* Player = World->GetFirstPlayerController();
	auto* Pawn = Player ? Cast<ARevACharacter>(Player->GetPawn()) : nullptr;
	auto* Host = World->GetSubsystem<URevASimulationSubsystem>();
	TActorIterator<ARevATree> Trees(World);
	if (!TestNotNull(TEXT("Possessed character"), Pawn) || !TestNotNull(TEXT("Simulation"), Host)
		|| !TestNotNull(TEXT("HUD"), Cast<ARevAHUD>(Player->GetHUD())) || !TestTrue(TEXT("Tree placed"), !!Trees))
	{
		return false;
	}
	auto* Tree = *Trees;
	const FVector Base = Tree->GetActorLocation();
	auto* Trunk = Cast<UStaticMeshComponent>(Tree->GetDefaultSubobjectByName(TEXT("Trunk")));
	auto* Blade = Cast<UStaticMeshComponent>(Pawn->GetDefaultSubobjectByName(TEXT("Edge")));
	if (!TestNotNull(TEXT("Tree trunk"), Trunk) || !TestNotNull(TEXT("Axe blade"), Blade)) return false;

	const FRevAYardInput Input{*this, Pawn, Player};
	const auto Start = Host->GetSimulation().elapsed();
	const auto Halfway = MakeShared<FRevASimulationSnapshot>();
	const auto Blocked = MakeShared<reva::Craft>();
	FString SavePath;
	if (!FParse::Value(FCommandLine::Get(), TEXT("RevATestSavePath="), SavePath))
	{
		SavePath = FPaths::ProjectSavedDir() / TEXT("Automation") / (FGuid::NewGuid().ToString() + TEXT(".sav"));
	}
	Host->SetTestSavePath(SavePath);
	const auto CheckTree = [=, this](bool bStanding)
	{
		const auto& Sim = Host->GetSimulation();
		TestEqual(TEXT("Wood in inventory"), Sim.inventory().count(Item::Wood), bStanding ? 0LL : 3LL);
		TestTrue(TEXT("Wood at source"), Sim.pickup(40) == reva::Stack{Item::Wood, bStanding ? 3 : 0});
		TestEqual(TEXT("Visible trunk"), Trunk->IsVisible(), bStanding);
		TestFalse(TEXT("Stump stays visible"), Tree->IsHidden());
		FHitResult Hit;
		World->LineTraceSingleByChannel(Hit, Base + FVector(-60,0,100), Base + FVector(60,0,100), ECC_Visibility);
		TestEqual(TEXT("Trunk blocks sight only while standing"), Hit.GetActor() == Tree, bStanding);
	};
	const auto CheckAxe = [=, this](bool bEquipped, bool bVisible)
	{
		const auto& Sim = Host->GetSimulation();
		TestFalse(TEXT("No active craft"), Sim.craft().has_value());
		TestEqual(TEXT("Stone spent"), Sim.inventory().count(Item::Stone), 0LL);
		TestEqual(TEXT("Spare stick"), Sim.inventory().count(Item::Stick), 1LL);
		TestEqual(TEXT("Fiber spent"), Sim.inventory().count(Item::PlantFiber), 0LL);
		TestEqual(TEXT("Exactly one tool"), Sim.inventory().count(Item::StoneAxe), 1LL);
		TestEqual(TEXT("Equipped state"), Sim.axeEquipped(), bEquipped);
		TestEqual(TEXT("Tool model"), Blade->IsVisible(), bVisible);
	};

	CheckTree(true);
	TestFalse(TEXT("Start empty-handed"), Blade->IsVisible());
	Input.Tap(EKeys::One);
	Input.Tap(EKeys::C);
	Input.Tap(EKeys::F);
	Input.After(2, [=, this]()
	{
		const auto& Sim = Host->GetSimulation();
		TestTrue(TEXT("Missing inputs leave recipe open"), Pawn->IsRecipeOpen());
		TestTrue(TEXT("No free axe or job"), !Sim.axeEquipped() && !Sim.craft() && Sim.inventory() == reva::Inventory{});
		Input.Capture(TEXT("CraftMissing"));
	});
	Input.Tap(EKeys::E);
	for (const auto Id : {20, 30})
	{
		Input.After(2, [=]() { Input.Key(EKeys::W, true); });
		Input.WalkTo(Id);
		Input.After(12, [=]() { Input.Key(EKeys::E, true); });
		Input.After(2, [=]() { Input.Key(EKeys::E, false); });
	}
	Input.After(3, [=]() { Input.Capture(TEXT("CraftReady")); });
	Input.Tap(EKeys::F);
	Input.Tap(EKeys::F);
	Input.After(117, [=, this]()
	{
		const auto& Sim = Host->GetSimulation();
		const auto& Job = Sim.craft();
		if (!TestTrue(TEXT("Timed job"), Job.has_value())) return;
		TestTrue(TEXT("Within one frame of halfway"), Job->progress >= 1983ms && Job->progress <= 2017ms);
		TestTrue(TEXT("Reserved exactly one recipe"), Job->reserved.count(Item::Stone) == 1
			&& Job->reserved.count(Item::Stick) == 1 && Job->reserved.count(Item::PlantFiber) == 2);
		TestEqual(TEXT("Spare stick during work"), Sim.inventory().count(Item::Stick), 1LL);
		TestEqual(TEXT("No early output"), Sim.inventory().count(Item::StoneAxe), 0LL);
		*Halfway = Host->SaveSnapshot();
		Input.Capture(TEXT("CraftProgress"));
	});
	Input.Tap(EKeys::K);
	Input.After(2, [=, this]()
	{
		TestTrue(TEXT("Save halfway fixture for fresh session"), Host->SaveToDisk(SavePath + TEXT(".halfway")) == ERevASaveResult::Saved);
	});
	Input.After(2, [=, this]()
	{
		if (TestTrue(TEXT("Block job"), Host->SetBlocked(true))) *Blocked = *Host->GetSimulation().craft();
	});
	Input.After(60, [=, this]()
	{
		const auto& Job = Host->GetSimulation().craft();
		TestTrue(TEXT("Stall preserves progress and inputs"), Job && Job->blocked && *Job == *Blocked);
		TestTrue(TEXT("Save blocked fixture for fresh session"), Host->SaveToDisk(SavePath + TEXT(".blocked")) == ERevASaveResult::Saved);
		Input.Capture(TEXT("CraftBlocked"));
	});
	Input.After(2, [=, this]()
	{
		TestTrue(TEXT("Reload halfway"), Host->RestoreSnapshot(*Halfway));
		TestTrue(TEXT("Exact restored state"), Host->SaveSnapshot().Core == Halfway->Core);
	});
	Input.After(130, [=, this]()
	{
		CheckAxe(false, false);
		AddInfo(FString::Printf(TEXT("First axe observed after %lld simulation ms including input checks"),
			(Host->GetSimulation().elapsed() - Start).count()));
		const double Yaw = (Base - Pawn->GetActorLocation()).Rotation().Yaw;
		Player->SetControlRotation(FRotator(-13,Yaw,0));
	});
	Input.Tap(EKeys::One);
	Input.Tap(EKeys::E);
	Input.After(3, [=, this]()
	{
		const auto Target = ARevAPickup::FindTarget(*Pawn);
		TestTrue(TEXT("Tree out of reach"), Target && Target->bTree && !Target->InReach());
		CheckAxe(true, true);
		CheckTree(true);
	});
	Input.Tap(EKeys::One);
	Input.After(4, [=]() { Input.Key(EKeys::W, true); });
	Input.WalkTo(40);
	Input.After(4, [=]() { Player->SetControlRotation(Player->GetControlRotation() - FRotator(5,25,0)); });
	Input.After(12, [=, this]()
	{
		const auto Target = ARevAPickup::FindTarget(*Pawn);
		TestTrue(TEXT("Tree within reach"), Target && Target->bTree && Target->InReach());
		Input.Capture(TEXT("CraftBareHands"));
	});
	Input.Tap(EKeys::E);
	Input.After(2, [=]() { CheckTree(true); CheckAxe(false, false); });
	Input.Tap(EKeys::One);
	Input.After(4, [=]() { CheckAxe(true, true); Input.Capture(TEXT("CraftEquipped")); });
	Input.Tap(EKeys::One);
	Input.Tap(EKeys::E);
	Input.After(2, [=]() { CheckTree(true); CheckAxe(false, false); });
	Input.Tap(EKeys::One);
	Input.After(2, [=]() { Player->SetControlRotation(Player->GetControlRotation() + FRotator(5,25,0)); });
	Input.Tap(EKeys::V);
	Input.After(3, [=]() { CheckAxe(true, false); Input.Capture(TEXT("CraftEye")); });
	Input.Tap(EKeys::E);
	Input.Tap(EKeys::E);
	Input.Tap(EKeys::V);
	Input.After(2, [=]() { Player->SetControlRotation(Player->GetControlRotation() - FRotator(7,30,0)); });
	Input.After(4, [=, this]()
	{
		CheckTree(false);
		CheckAxe(true, true);
		TestFalse(TEXT("Stump cannot be targeted"), ARevAPickup::FindTarget(*Pawn).IsSet());
		Input.Capture(TEXT("CraftHarvest"));
		const auto Finished = Host->SaveSnapshot();
		TestTrue(TEXT("Restore standing tree"), Host->RestoreSnapshot(*Halfway));
		CheckTree(true);
		TestFalse(TEXT("No equipped axe during work"), Host->GetSimulation().axeEquipped());
		TestTrue(TEXT("Restore stump"), Host->RestoreSnapshot(Finished));
		CheckTree(false);
		CheckAxe(true, true);
		TestTrue(TEXT("Cannot harvest twice"), Host->Gather(40) == reva::GatherResult::Depleted);
		TestTrue(TEXT("Retry leaves state untouched"), Host->SaveSnapshot().Core == Finished.Core);
	});
	Input.Tap(EKeys::K);
	Input.After(2, [=, this]()
	{
		Input.Capture(TEXT("SaveHarvest"));
	});
	Input.After(2, [=, this]()
	{
		TestTrue(TEXT("Rewind to halfway before loading from disk"), Host->RestoreSnapshot(*Halfway));
		CheckTree(true);
	});
	Input.Tap(EKeys::L);
	Input.After(4, [=, this]()
	{
		CheckTree(false);
		CheckAxe(true, true);
		Input.Capture(TEXT("LoadHarvest"));
	});
	return true;
}

#endif
