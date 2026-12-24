#include "RevACharacter.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "RevAEquipment.h"
#include "RevASimulationSubsystem.h"
#include "RevAYardInput.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
	void CheckActors(FAutomationTestBase& Test, UWorld* World, const reva::Simulation& Sim)
	{
		TSet<uint64> Seen;
		for (TActorIterator<ARevAEquipment> It(World); It; ++It)
		{
			if (It->IsActorBeingDestroyed()) continue;
			const auto Id = It->GetEquipmentId();
			const auto Found = Sim.equipment().find(Id);
			Test.TestTrue(TEXT("One actor per persistent equipment ID"), !Seen.Contains(Id) && Found != Sim.equipment().end());
			Seen.Add(Id);
			if (Found != Sim.equipment().end())
			{
				Test.TestTrue(TEXT("Actor matches canonical equipment"), It->GetUnit() == Found->second &&
					It->GetActorTransform().Equals(ARevAEquipment::PlacementTransform(Found->second.plan,Sim.shells().at(Found->second.plan.building).plan),0.01));
				const FVector Base = It->GetActorLocation();
				FHitResult Hit;
				const auto* Spec = reva::equipmentSpec(Found->second.plan.kind);
				World->LineTraceSingleByChannel(Hit,Base+FVector(0,0,Spec->height+5),Base+FVector(0,0,1),ECC_Visibility);
				Test.TestTrue(TEXT("Equipment has physical collision"),Hit.GetActor() == *It);
			}
		}
		Test.TestEqual(TEXT("Actor count matches core"),Seen.Num(),static_cast<int32>(Sim.equipment().size()));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRevAEquipmentTest, "RevA.Equipment.Layout",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FRevAEquipmentTest::RunTest(const FString& Parameters)
{
	using reva::Item;
	using reva::EquipmentKind;
	using reva::EquipmentStatus;
	FString SavePath;
	UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	if (!World || World->GetMapName() != TEXT("TestYard") || !FParse::Value(FCommandLine::Get(),TEXT("RevATestSavePath="),SavePath)) return false;
	auto* Host = World->GetSubsystem<URevASimulationSubsystem>();
	auto* Player = World->GetFirstPlayerController();
	auto* Pawn = Player ? Cast<ARevACharacter>(Player->GetPawn()) : nullptr;
	if (!TestNotNull(TEXT("Character"),Pawn) || !TestNotNull(TEXT("Simulation"),Host)) return false;
	const FRevAYardInput Input{*this,Pawn,Player};
	const auto Reposition = [=](FVector Position,double Yaw)
	{
		Pawn->GetCharacterMovement()->StopMovementImmediately();
		Pawn->SetActorLocationAndRotation(Position,FRotator(0,Yaw,0));
		Player->SetControlRotation(FRotator(-13,Yaw,0));
	};
	const auto Wood = [=,this](int64 Count,int32 Units)
	{
		const auto& Sim = Host->GetSimulation();
		TestEqual(TEXT("Wood balance"),Sim.inventory().count(Item::Wood),Count);
		TestEqual(TEXT("Equipment count"),static_cast<int32>(Sim.equipment().size()),Units);
		CheckActors(*this,World,Sim);
	};
	const auto CheckPlan = [=,this](const reva::EquipmentPlan& Plan,EquipmentStatus Status)
	{
		const auto& Preview = Pawn->GetEquipmentPreview();
		return TestTrue(TEXT("Preview plan and status"),Preview && Preview->Plan == Plan && Preview->Status == Status);
	};
	const reva::EquipmentPlan DebugBench{1,EquipmentKind::Workbench,-50,0,0};
	const reva::EquipmentPlan Bench{1,EquipmentKind::Workbench,-100,-100,0};
	const reva::EquipmentPlan MovedBench{1,EquipmentKind::Workbench,-100,100,3};
	const reva::EquipmentPlan Press{1,EquipmentKind::HandPress,-25,-100,0};
	const reva::EquipmentPlan Rack{1,EquipmentKind::StorageRack,-100,0,0};
	const auto Aim = [=](const reva::EquipmentPlan& Plan) { Reposition({-1000+Plan.x+150.0,900+Plan.y*1.0,100},180); };
	const auto SaveAndLoad = [=,this](const TCHAR* Suffix,int64 Count,int32 Units)
	{
		const FString Path=SavePath+Suffix;
		Input.After(2,[=]() { Host->SetTestSavePath(Path); });
		Input.Tap(EKeys::K);
		Input.Tap(EKeys::L);
		Input.After(3,[=]() { Wood(Count,Units); });
	};

	TestFalse(TEXT("Debug defaults off"),Host->IsDebugConstruction());
	TestTrue(TEXT("Fresh inventory"),Host->GetSimulation().inventory() == reva::Inventory{});
	Input.After(2,[=]() { Reposition({-1450,900,92},0); });
	Input.Tap(EKeys::J);
	Input.Tap(EKeys::B);
	Input.After(4,[=,this]()
	{
		TestTrue(TEXT("Debug free shell ready"),Host->IsDebugConstruction() && Pawn->GetShellPreview() && Pawn->GetShellPreview()->Status == reva::PlacementStatus::Ready);
		Input.Capture(TEXT("DebugShellPreview"));
	});
	Input.Tap(EKeys::G);
	Input.After(3,[=,this]()
	{
		TestTrue(TEXT("Zero paid wood in debug shell"),Host->GetSimulation().shells().contains(1) && Host->GetSimulation().shells().at(1).woodUsed == 0);
		TestTrue(TEXT("Debug shell still checks the barrier"),Host->PlaceShell({0,0}).status == reva::PlacementStatus::Obstructed);
		Wood(0,0);
		Aim(DebugBench);
	});
	Input.Tap(EKeys::N);
	Input.After(3,[=]() { CheckPlan(DebugBench,EquipmentStatus::Ready); Input.Capture(TEXT("DebugEquipmentPreview")); });
	Input.Tap(EKeys::G);
	Input.After(3,[=,this]()
	{
		Wood(0,1);
		TestTrue(TEXT("Debug equipment stores zero material"),Host->GetSimulation().equipment().contains(1) && Host->GetSimulation().equipment().at(1).woodUsed == 0);
		TestTrue(TEXT("Debug equipment still checks physical overlap"),Host->PlaceEquipment(DebugBench).status == EquipmentStatus::Obstructed);
	});
	SaveAndLoad(TEXT(".debug"),0,1);
	Input.Tap(EKeys::J);
	Input.After(2,[=]() { Aim(DebugBench); });
	Input.Tap(EKeys::U);
	Input.After(3,[=,this]()
	{
		Wood(0,0);
		TestFalse(TEXT("Debug switched off"),Host->IsDebugConstruction());
		Host->SetTestSavePath(SavePath);
	});
	Input.Tap(EKeys::L);
	Input.After(3,[=,this]()
	{
		Wood(3,0);
		TestTrue(TEXT("Harvested start from M006 fixture"),Host->GetSimulation().shells().empty());
		Reposition({100,-700,192},-90);
	});
	Input.Tap(EKeys::E);
	Input.After(4,[=,this]()
	{
		Wood(6,0);
		TestTrue(TEXT("Additional source consumed once"),Host->GetSimulation().pickup(50) == reva::Stack{Item::Wood,0});
		Input.Capture(TEXT("EquipmentSupply"));
		Reposition({-1450,900,92},0);
	});
	Input.Tap(EKeys::B);
	Input.Tap(EKeys::X);
	Input.Tap(EKeys::Y);
	Input.Tap(EKeys::Y);
	Input.Tap(EKeys::H);
	Input.Tap(EKeys::G);
	Input.After(4,[=,this]()
	{
		Wood(2,0);
		TestTrue(TEXT("Workshop shell paid four wood"),Host->GetSimulation().shells().contains(1) && Host->GetSimulation().shells().at(1).woodUsed == 4);
		Aim(Bench);
	});
	Input.Tap(EKeys::N);
	Input.After(3,[=]() { CheckPlan(Bench,EquipmentStatus::Ready); });
	Input.Tap(EKeys::G);
	Input.After(3,[=]() { Wood(1,1); });
	SaveAndLoad(TEXT(".bench"),1,1);
	Input.After(2,[=]() { Aim(Press); });
	Input.Tap(EKeys::N);
	Input.Tap(EKeys::T);
	Input.After(3,[=]() { CheckPlan(Press,EquipmentStatus::AccessBlocked); Input.Capture(TEXT("EquipmentBlocked")); });
	Input.Tap(EKeys::G);
	Input.After(3,[=]() { Wood(1,1); Aim(Bench); });
	Input.Tap(EKeys::M);
	Input.After(3,[=]() { Aim(MovedBench); });
	Input.Tap(EKeys::R);
	Input.Tap(EKeys::R);
	Input.Tap(EKeys::R);
	Input.After(3,[=,this]()
	{
		if (CheckPlan(MovedBench,EquipmentStatus::Ready)) TestEqual(TEXT("Moving stable ID"),Pawn->GetEquipmentPreview()->Moving,1ULL);
		Input.Capture(TEXT("EquipmentMove"));
	});
	Input.Tap(EKeys::G);
	Input.After(3,[=,this]()
	{
		Wood(1,1);
		TestTrue(TEXT("Move preserves paid ledger"),Host->GetSimulation().equipment().contains(1) && Host->GetSimulation().equipment().at(1) == reva::Equipment{MovedBench,1});
	});
	SaveAndLoad(TEXT(".moved"),1,1);
	Input.After(2,[=]() { Aim(Press); });
	Input.Tap(EKeys::N);
	Input.Tap(EKeys::T);
	Input.Tap(EKeys::R);
	Input.After(3,[=]() { CheckPlan(Press,EquipmentStatus::Ready); Input.Capture(TEXT("EquipmentAccessClear")); });
	Input.Tap(EKeys::G);
	Input.After(4,[=,this]()
	{
		Wood(0,2);
		Input.Capture(TEXT("EquipmentWorkshop"));
		for (TActorIterator<ARevAEquipment> It(World); It; ++It)
		{
			const FTransform Base = It->GetActorTransform(), InputPort = It->GetConnectionTransform(0), OutputPort = It->GetConnectionTransform(1);
			It->RebuildModel(true);
			TestTrue(TEXT("Replacement preserves origin and named connection poses"),It->GetActorTransform().Equals(Base)
				&& It->GetConnectionTransform(0).Equals(InputPort) && It->GetConnectionTransform(1).Equals(OutputPort));
		}
		CheckActors(*this,World,Host->GetSimulation());
	});
	SaveAndLoad(TEXT(".workshop"),0,2);
	Input.After(3,[=]() { Aim(MovedBench); });
	Input.Tap(EKeys::U);
	Input.After(3,[=]() { Wood(1,1); Aim(Press); });
	Input.Tap(EKeys::U);
	Input.After(3,[=,this]()
	{
		Wood(2,0);
		TestTrue(TEXT("Building survives equipment removal"),Host->GetSimulation().shells().size() == 1 && Host->GetSimulation().shells().at(1).woodUsed == 4);
		TestTrue(TEXT("Duplicate recovery rejected"),Host->RemoveEquipment(1).status == EquipmentStatus::UnknownEquipment);
	});
	SaveAndLoad(TEXT(".empty"),2,0);
	Input.After(2,[=]() { Aim(Rack); });
	Input.Tap(EKeys::N);
	Input.Tap(EKeys::T);
	Input.After(3,[=]() { CheckPlan(Rack,EquipmentStatus::Ready); });
	Input.Tap(EKeys::G);
	Input.After(3,[=,this]()
	{
		Wood(1,1);
		TestTrue(TEXT("Storage reuses same shell and new ID"),Host->GetSimulation().equipment().contains(3) && Host->GetSimulation().equipment().at(3) == reva::Equipment{Rack,1});
		Input.Capture(TEXT("EquipmentStorage"));
	});
	SaveAndLoad(TEXT(".storage"),1,1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRevAEquipmentResumeTest, "RevA.LayoutResume.FreshClient",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FRevAEquipmentResumeTest::RunTest(const FString& Parameters)
{
	FString SavePath;
	UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	if (!World || !FParse::Value(FCommandLine::Get(),TEXT("RevATestSavePath="),SavePath)) return false;
	auto* Host = World->GetSubsystem<URevASimulationSubsystem>();
	auto* Player = World->GetFirstPlayerController();
	auto* Pawn = Player ? Cast<ARevACharacter>(Player->GetPawn()) : nullptr;
	if (!TestNotNull(TEXT("Pawn"),Pawn) || !TestNotNull(TEXT("Host"),Host)) return false;
	const FRevAYardInput Input{*this,Pawn,Player};
	TestFalse(TEXT("Debug is off in fresh client"),Host->IsDebugConstruction());
	// Each path changes immediately before its input sequence executes.
	Input.After(2,[=]() { Host->SetTestSavePath(SavePath+TEXT(".debug")); });
	Input.Tap(EKeys::L);
	Input.After(3,[=,this]()
	{
		TestTrue(TEXT("Free unit persists without enabling debug"),!Host->IsDebugConstruction() && Host->GetSimulation().equipment().contains(1)
			&& Host->GetSimulation().equipment().at(1).woodUsed == 0);
		TestTrue(TEXT("No refund from old debug save"),Host->RemoveEquipment(1).status == reva::EquipmentStatus::Removed
			&& Host->GetSimulation().inventory() == reva::Inventory{});
		Host->SetTestSavePath(SavePath+TEXT(".workshop"));
	});
	Input.Tap(EKeys::L);
	Input.After(3,[=,this]()
	{
		TestTrue(TEXT("Workshop restored"),Host->GetSimulation().equipment().size() == 2 && Host->GetSimulation().equipment().contains(1)
			&& Host->GetSimulation().equipment().at(1).plan.y == 100 && Host->GetSimulation().equipment().at(1).plan.quarterTurns == 3
			&& Host->GetSimulation().inventory().count(reva::Item::Wood) == 0);
		CheckActors(*this,World,Host->GetSimulation());
		Host->SetTestSavePath(SavePath+TEXT(".empty"));
	});
	Input.Tap(EKeys::L);
	Input.After(3,[=,this]()
	{
		TestTrue(TEXT("Empty interior restores"),Host->GetSimulation().equipment().empty() && Host->GetSimulation().inventory().count(reva::Item::Wood) == 2);
		CheckActors(*this,World,Host->GetSimulation());
		Host->SetTestSavePath(SavePath+TEXT(".storage"));
	});
	Input.Tap(EKeys::L);
	Input.After(3,[=,this]()
	{
		const auto& Sim = Host->GetSimulation();
		TestTrue(TEXT("Storage restores exactly once"),Sim.equipment().size() == 1 && Sim.equipment().contains(3) &&
			Sim.equipment().at(3).plan.kind == reva::EquipmentKind::StorageRack && Sim.inventory().count(reva::Item::Wood) == 1);
		CheckActors(*this,World,Sim);
		Pawn->GetCharacterMovement()->StopMovementImmediately();
		Pawn->SetActorLocationAndRotation({-750,900,100},FRotator(0,180,0));
		Player->SetControlRotation(FRotator(-13,180,0));
	});
	Input.After(5,[=]() { Input.Capture(TEXT("EquipmentFreshStorage")); });
	return true;
}

#endif
