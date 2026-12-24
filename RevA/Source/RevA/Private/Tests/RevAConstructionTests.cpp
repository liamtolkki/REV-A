#include "RevACharacter.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "RevAShell.h"
#include "RevASimulationSubsystem.h"
#include "RevAYardInput.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"

namespace
{
	ARevAShell* FindShell(UWorld* World, FAutomationTestBase& Test)
	{
		ARevAShell* Result = nullptr;
		int32 Count = 0;
		for (TActorIterator<ARevAShell> It(World); It; ++It)
		{
			if (It->IsActorBeingDestroyed()) continue;
			Result = *It;
			++Count;
		}
		Test.TestEqual(TEXT("Exactly one visible building actor"), Count, 1);
		return Result;
	}

	void CheckShellPhysics(FAutomationTestBase& Test, UWorld* World, ARevAShell* Actor, ARevACharacter* Pawn,
		const reva::Shell& Expected)
	{
		if (!Test.TestNotNull(TEXT("Shell actor"), Actor)) return;
		const auto& Plan = Expected.plan;
		Test.TestTrue(TEXT("Stable model identity and record"), Actor->GetBuildingId() == 1 && Actor->GetShell() == Expected);
		Test.TestTrue(TEXT("Base-centred transform"), Actor->GetActorLocation().Equals(FVector(Plan.x, Plan.y, 0), 0.01)
			&& Actor->GetActorRotation().Equals(FRotator(0, Plan.quarterTurns*90, 0), 0.01));
		const FTransform Transform = Actor->GetActorTransform();
		const auto Trace = [&](FVector Start, FVector End, FHitResult& Hit)
		{
			return World->LineTraceSingleByChannel(Hit, Transform.TransformPosition(Start), Transform.TransformPosition(End),
				ECC_Visibility, FCollisionQueryParams(SCENE_QUERY_STAT(RevAShellTest), false, Pawn));
		};
		FHitResult Hit;
		Trace({0, Plan.width/2.0+50, 100}, {0,0,100}, Hit);
		Test.TestEqual(TEXT("Side wall blocks collision"), Hit.GetActor(), static_cast<AActor*>(Actor));
		Hit = {};
		Trace({Plan.depth/2.0+50,0,100}, {0,0,100}, Hit);
		Test.TestTrue(TEXT("Open entrance"), Hit.GetActor() != Actor);
		Hit = {};
		Trace({0,0,50}, {0,0,-10}, Hit);
		Test.TestTrue(TEXT("Foundation contacts deck at fixed origin"), Hit.GetActor() == Actor && FMath::IsNearlyEqual(Hit.ImpactPoint.Z, 8.0, 0.2));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRevAConstructionTest, "RevA.Construction.Place",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FRevAConstructionTest::RunTest(const FString& Parameters)
{
	using reva::Item;
	using reva::PlacementStatus;
	FString SavePath;
	UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	if (!World || World->GetMapName() != TEXT("TestYard") ||
		!FParse::Value(FCommandLine::Get(), TEXT("RevATestSavePath="), SavePath))
	{
		AddError(TEXT("Run in a fresh TestYard client using RevA.Crafting's save path."));
		return false;
	}
	auto* Host = World->GetSubsystem<URevASimulationSubsystem>();
	auto* Player = World->GetFirstPlayerController();
	auto* Pawn = Player ? Cast<ARevACharacter>(Player->GetPawn()) : nullptr;
	if (!TestNotNull(TEXT("Character"), Pawn) || !TestNotNull(TEXT("Simulation"), Host)) return false;
	const FRevAYardInput Input{*this, Pawn, Player};
	Host->SetTestSavePath(SavePath);
	const auto Reposition = [=](FVector Position, double Yaw)
	{
		Pawn->GetCharacterMovement()->StopMovementImmediately();
		Pawn->SetActorLocationAndRotation(Position, FRotator(0,Yaw,0));
		Player->SetControlRotation(FRotator(-13,Yaw,0));
	};
	const reva::ShellPlan Expected{-1000, 900, 200, 400, 300, 1};
	const auto MoveToClearSite = [=]() { Reposition({Expected.x-450.0, static_cast<double>(Expected.y),92}, 0); };
	const auto CheckPreview = [=, this](PlacementStatus Status)
	{
		const auto& Preview = Pawn->GetShellPreview();
		return TestTrue(TEXT("Expected placement preview"), Preview && Preview->Status == Status);
	};
	const auto Before = MakeShared<FRevASimulationSnapshot>();
	const auto CheckMaterial = [=, this](int64 Wood, int32 Buildings)
	{
		const auto& Sim = Host->GetSimulation();
		TestEqual(TEXT("Wood balance"), Sim.inventory().count(Item::Wood), Wood);
		TestEqual(TEXT("Canonical building count"), static_cast<int32>(Sim.shells().size()), Buildings);
	};

	TestTrue(TEXT("Empty start"), Host->GetSimulation().inventory() == reva::Inventory{});
	Input.After(2, MoveToClearSite);
	Input.Tap(EKeys::B);
	Input.After(3, [=]() { CheckPreview(PlacementStatus::MissingWood); Input.Capture(TEXT("BuildMissing")); });
	Input.Tap(EKeys::G);
	Input.After(2, [=]() { CheckMaterial(0, 0); });
	Input.Tap(EKeys::L);
	Input.After(3, [=, this]()
	{
		CheckMaterial(3, 0);
		TestTrue(TEXT("Retained axe"), Host->GetSimulation().axeEquipped());
		Reposition({-450,0,92}, 0);
	});
	Input.Tap(EKeys::B);
	Input.After(3, [=]() { CheckPreview(PlacementStatus::Obstructed); Input.Capture(TEXT("BuildBlocked")); });
	Input.Tap(EKeys::G);
	Input.After(3, [=, this]()
	{
		CheckMaterial(3, 0);
		TestTrue(TEXT("Unsupported site rejected"), Host->PlaceShell({3000,0}).status == PlacementStatus::Obstructed);
		TestTrue(TEXT("Player Start protected"), Host->PlaceShell({-1000,0}).status == PlacementStatus::Obstructed);
		CheckMaterial(3, 0);
		MoveToClearSite();
	});
	Input.Tap(EKeys::X);
	Input.Tap(EKeys::X);
	Input.Tap(EKeys::Y);
	Input.Tap(EKeys::Y);
	Input.Tap(EKeys::H);
	Input.Tap(EKeys::R);
	Input.After(4, [=, this]()
	{
		if (CheckPreview(PlacementStatus::Ready)) TestTrue(TEXT("Custom plan and rotation"), Pawn->GetShellPreview()->Plan == Expected);
		*Before = Host->SaveSnapshot();
		Input.Capture(TEXT("BuildReady"));
	});
	Input.Tap(EKeys::G);
	Input.After(4, [=, this]()
	{
		CheckMaterial(0, 1);
		const auto& Shells = Host->GetSimulation().shells();
		if (!TestTrue(TEXT("Paid shell record"), Shells.contains(1) && Shells.at(1) == reva::Shell{Expected,3})) return;
		auto* Actor = FindShell(World, *this);
		CheckShellPhysics(*this, World, Actor, Pawn, Shells.at(1));
		Input.Capture(TEXT("BuildPlaced"));
	});
	Input.After(3, [=, this]()
	{
		if (auto* Actor = FindShell(World, *this))
		{
			TArray<UStaticMeshComponent*> BeforeMeshes, AfterMeshes;
			Actor->GetComponents(BeforeMeshes);
			const auto Core = Host->SaveSnapshot().Core;
			Actor->RebuildModel(true);
			Actor->GetComponents(AfterMeshes);
			TestTrue(TEXT("Replacement uses different mesh pieces"), AfterMeshes.Num() > BeforeMeshes.Num());
			TestTrue(TEXT("Replacement retains the material ledger"), Host->SaveSnapshot().Core == Core);
			CheckShellPhysics(*this, World, Actor, Pawn, {Expected,3});
		}
		Input.Capture(TEXT("BuildReplacement"));
		Host->SetTestSavePath(SavePath + TEXT(".built"));
	});
	Input.Tap(EKeys::K);
	Input.After(3, [=, this]()
	{
		// Alter the schema 3 test file's shell centre without invalidating its CRC.
		TArray<uint8> Valid;
		constexpr int32 SourceCountOffset = 70, SourceRecordBytes = 26;
		constexpr int32 ExtraSourceOffset = SourceCountOffset+4+4*SourceRecordBytes;
		constexpr int32 ExpectedBytes = ExtraSourceOffset+SourceRecordBytes+4+37+12;
		if (TestTrue(TEXT("Read built save"), FFileHelper::LoadFileToArray(Valid, *(SavePath+TEXT(".built")))) && Valid.Num() == ExpectedBytes)
		{
			// Reconstruct the exact schema 2 layout (four sources, one shell, no equipment section).
			TArray<uint8> Legacy = Valid;
			Legacy.SetNum(Legacy.Num()-12);
			Legacy.RemoveAt(ExtraSourceOffset,SourceRecordBytes);
			Legacy[4] = 2;
			const uint32 SourceCount = 4;
			FMemory::Memcpy(Legacy.GetData()+SourceCountOffset,&SourceCount,sizeof(SourceCount));
			const uint32 LegacyCrc = FCrc::MemCrc32(Legacy.GetData()+12,Legacy.Num()-12);
			FMemory::Memcpy(Legacy.GetData()+8,&LegacyCrc,sizeof(LegacyCrc));
			const FString LegacyPath = SavePath+TEXT(".legacy2");
			TestTrue(TEXT("Write M008 legacy fixture"),FFileHelper::SaveArrayToFile(Legacy,*LegacyPath));
			TestTrue(TEXT("M008 shell loads with new supply"),Host->LoadFromDisk(LegacyPath) == ERevASaveResult::Loaded);
			TestTrue(TEXT("Migrated source is full at its origin"),Host->GetSimulation().pickup(50) == reva::Stack{Item::Wood,3});
			CheckMaterial(0,1);
			CheckShellPhysics(*this,World,FindShell(World,*this),Pawn,{Expected,3});
			const FString Bad = SavePath+TEXT(".badsite");
			TArray<uint8> Invalid = Valid;
			const int32 UnsupportedX = 3000;
			FMemory::Memcpy(Invalid.GetData()+Invalid.Num()-29-12, &UnsupportedX, sizeof(UnsupportedX));
			const uint32 Crc = FCrc::MemCrc32(Invalid.GetData()+12, Invalid.Num()-12);
			FMemory::Memcpy(Invalid.GetData()+8, &Crc, sizeof(Crc));
			TestTrue(TEXT("Write unsupported shell save"), FFileHelper::SaveArrayToFile(Invalid, *Bad));
			const auto Live = Host->SaveSnapshot();
			TestTrue(TEXT("Reject unsupported saved site"), Host->LoadFromDisk(Bad) == ERevASaveResult::Invalid);
			TestTrue(TEXT("Invalid site leaves material and clock unchanged"), Host->SaveSnapshot().Core == Live.Core
				&& Host->SaveSnapshot().FractionalMilliseconds == Live.FractionalMilliseconds);
			TestTrue(TEXT("Write good backup"), FFileHelper::SaveArrayToFile(Valid, *(Bad+TEXT(".bak"))));
			TestTrue(TEXT("Recover supported backup"), Host->LoadFromDisk(Bad) == ERevASaveResult::Recovered);
			TestTrue(TEXT("Resave after invalid-site recovery"), Host->SaveToDisk(Bad) == ERevASaveResult::Saved);
			TestTrue(TEXT("Damage primary again"), FFileHelper::SaveArrayToFile(Invalid, *Bad));
			TestTrue(TEXT("Retain previous supported backup"), Host->LoadFromDisk(Bad) == ERevASaveResult::Recovered);
			CheckMaterial(0,1);
		}
		else AddError(TEXT("Built test save missing or too small for schema 3"));
		TestTrue(TEXT("Rewind before placement"), Host->RestoreSnapshot(*Before));
		CheckMaterial(3, 0);
		// Stand where the side wall will return, testing safe relocation on reload.
		const FVector WallPoint = FTransform(FRotator(0,90,0), FVector(Expected.x,Expected.y,0)).TransformPosition({0,95,92});
		Reposition(WallPoint, 0);
	});
	Input.Tap(EKeys::L);
	Input.After(4, [=, this]()
	{
		CheckMaterial(0, 1);
		CheckShellPhysics(*this, World, FindShell(World, *this), Pawn, {Expected,3});
		TestTrue(TEXT("Player moved clear of restored wall"), Pawn->GetActorLocation().Equals(FVector(-1000,0,92), 10));
		MoveToClearSite();
	});
	Input.Tap(EKeys::B);
	Input.After(3, [=]() { CheckPreview(PlacementStatus::Obstructed); });
	Input.Tap(EKeys::G);
	Input.After(3, [=]() { CheckMaterial(0, 1); });
	Input.Tap(EKeys::B);
	Input.After(3, [=]() { Reposition({static_cast<double>(Expected.x), Expected.y+300.0, 92}, -90); });
	Input.After(5, [=]() { Input.Capture(TEXT("BuildEntrance")); });
	Input.After(2, [=]() { Input.Key(EKeys::W,true); });
	Input.After(80, [=, this]()
	{
		Input.Key(EKeys::W,false);
		if (auto* Actor = FindShell(World, *this))
		{
			const FVector Local = Actor->GetActorTransform().InverseTransformPosition(Pawn->GetActorLocation());
			TestTrue(TEXT("Walked through entrance and stopped at rear wall"), Local.X < -100 && Local.X > -170 && FMath::Abs(Local.Y) < 30);
			TestTrue(TEXT("Standing on foundation"), Pawn->GetActorLocation().Z >= 96 && Pawn->GetActorLocation().Z < 110);
		}
		Input.Capture(TEXT("BuildInterior"));
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRevABuildResumeTest, "RevA.BuildResume.FreshClient",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FRevABuildResumeTest::RunTest(const FString& Parameters)
{
	FString SavePath;
	UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	if (!World || World->GetMapName() != TEXT("TestYard") ||
		!FParse::Value(FCommandLine::Get(), TEXT("RevATestSavePath="), SavePath)) return false;
	auto* Host = World->GetSubsystem<URevASimulationSubsystem>();
	auto* Player = World->GetFirstPlayerController();
	auto* Pawn = Player ? Cast<ARevACharacter>(Player->GetPawn()) : nullptr;
	if (!TestNotNull(TEXT("Player"), Pawn) || !TestNotNull(TEXT("Simulation"), Host)) return false;
	TestTrue(TEXT("Fresh client is empty"), Host->GetSimulation().shells().empty() && Host->GetSimulation().inventory() == reva::Inventory{});
	Host->SetTestSavePath(SavePath + TEXT(".built"));
	const FRevAYardInput Input{*this, Pawn, Player};
	const reva::Shell Expected{{-1000,900,200,400,300,1},3};
	const auto Verify = [=, this]()
	{
		const auto& Sim = Host->GetSimulation();
		TestTrue(TEXT("Restored paid shell"), Sim.shells().size() == 1 && Sim.shells().contains(1) && Sim.shells().at(1) == Expected);
		TestTrue(TEXT("Material retained in shell and one axe remains"), Sim.inventory().count(reva::Item::Wood) == 0
			&& Sim.inventory().count(reva::Item::StoneAxe) == 1 && Sim.axeEquipped());
		TestTrue(TEXT("Tree cannot be harvested again"), Host->Gather(40) == reva::GatherResult::Depleted);
		CheckShellPhysics(*this, World, FindShell(World, *this), Pawn, Expected);
	};
	Input.Tap(EKeys::L);
	Input.After(4, Verify);
	Input.Tap(EKeys::L);
	Input.After(4, [=]()
	{
		Verify();
		Pawn->GetCharacterMovement()->StopMovementImmediately();
		Pawn->SetActorLocationAndRotation({-1000,1300,92}, FRotator(0,-90,0));
		Player->SetControlRotation(FRotator(-13,-90,0));
	});
	Input.After(8, [=]() { Input.Capture(TEXT("BuildFreshClient")); });
	return true;
}

#endif
