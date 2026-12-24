#include "RevASimulationSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS


#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "RevAYardInput.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRevAPersistenceTest, "RevA.Simulation.Persistence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FRevAPersistenceTest::RunTest(const FString& Parameters)
{
	using reva::Item;
	using reva::GatherResult;
	using enum ERevASaveResult;
	const FString Path = FPaths::ProjectSavedDir() / TEXT("Automation") / (FGuid::NewGuid().ToString() + TEXT(".sav"));
	auto& Files = FPlatformFileManager::Get().GetPlatformFile();
	UWorld* World = nullptr;
	ON_SCOPE_EXIT
	{
		if (World) World->DestroyWorld(false);
		Files.DeleteFile(*Path);
		Files.DeleteFile(*(Path + TEXT(".bak")));
		Files.DeleteFile(*(Path + TEXT(".tmp")));
	};
	const auto Fresh = [&]()
	{
		if (World) World->DestroyWorld(false);
		World = UWorld::CreateWorld(EWorldType::Game, false);
		auto* Host = World->GetSubsystem<URevASimulationSubsystem>();
		TestTrue(TEXT("Fresh sources"), Host->AddPickup(10, {Item::Stone, 1}) && Host->AddPickup(20, {Item::Stick, 2})
			&& Host->AddPickup(30, {Item::PlantFiber, 2}) && Host->AddTree(40, 3));
		return Host;
	};
	const auto Same = [this](const URevASimulationSubsystem* Host, const FRevASimulationSnapshot& Expected)
	{
		const auto Actual = Host->SaveSnapshot();
		TestTrue(TEXT("Complete core state equal"), Actual.Core == Expected.Core);
		TestEqual(TEXT("Exact fractional time"), Actual.FractionalMilliseconds, Expected.FractionalMilliseconds);
	};

	auto* Host = Fresh();
	TestTrue(TEXT("Missing save"), Host->LoadFromDisk(Path) == Missing);
	for (int32 Id : {10, 20, 30}) TestTrue(TEXT("Gather source"), Host->Gather(Id) == GatherResult::Gathered);
	TestTrue(TEXT("Reserve recipe"), Host->StartCraft(Host->GetAxeRecipe()).status == reva::CraftStatus::Started);
	Host->Tick(2.0f);
	Host->Tick(0.0005f);
	const auto Halfway = Host->SaveSnapshot();
	TestTrue(TEXT("Write halfway"), Host->SaveToDisk(Path) == Saved);
	Host = Fresh();
	TestTrue(TEXT("Load halfway into a new world"), Host->LoadFromDisk(Path) == Loaded);
	Same(Host, Halfway);
	TestTrue(TEXT("Depletion restored"), Host->Gather(10) == GatherResult::Depleted);
	TestTrue(TEXT("Block"), Host->SetBlocked(true));
	Host->Tick(0.0005f);
	Host->Tick(1.0f);
	const auto Blocked = Host->SaveSnapshot();
	TestTrue(TEXT("Save blocked"), Host->SaveToDisk(Path) == Saved);
	Host = Fresh();
	TestTrue(TEXT("Load stalled job into new world"), Host->LoadFromDisk(Path) == Loaded);
	Same(Host, Blocked);
	Host->Tick(1.0f);
	TestTrue(TEXT("No progress while blocked"), Host->GetSimulation().craft() == reva::Simulation(Blocked.Core).craft());
	TestTrue(TEXT("Resume"), Host->SetBlocked(false));
	Host->Tick(1.999f);
	TestEqual(TEXT("Still no axe"), Host->GetSimulation().inventory().count(Item::StoneAxe), 0LL);
	Host->Tick(0.002f);
	TestTrue(TEXT("Bare hands rejected"), Host->Gather(40) == GatherResult::RequiresAxe);
	TestTrue(TEXT("Equip"), Host->SetAxeEquipped(true));
	TestTrue(TEXT("Harvest"), Host->Gather(40) == GatherResult::Gathered);
	const auto Harvested = Host->SaveSnapshot();
	TestTrue(TEXT("Save harvested"), Host->SaveToDisk(Path) == Saved);
	Host = Fresh();
	TestTrue(TEXT("Load harvested into new world"), Host->LoadFromDisk(Path) == Loaded);
	Same(Host, Harvested);
	TestTrue(TEXT("Harvest cannot repeat"), Host->Gather(40) == GatherResult::Depleted);
	TestEqual(TEXT("One axe"), Host->GetSimulation().inventory().count(Item::StoneAxe), 1LL);
	TestEqual(TEXT("Three wood"), Host->GetSimulation().inventory().count(Item::Wood), 3LL);
	TestEqual(TEXT("One spare stick"), Host->GetSimulation().inventory().count(Item::Stick), 1LL);
	Same(Host, Harvested);

	TArray<uint8> ValidBytes;
	if (!TestTrue(TEXT("Read committed save"), FFileHelper::LoadFileToArray(ValidBytes, *Path)) || ValidBytes.Num() < 13) return false;
	// Empty schema 3 construction state ends with a shell count, last equipment ID and equipment count.
	TArray<uint8> Legacy = ValidBytes;
	Legacy.SetNum(Legacy.Num() - 2*sizeof(uint32) - sizeof(uint64));
	Legacy[4] = 1;
	const uint32 LegacyCrc = FCrc::MemCrc32(Legacy.GetData() + 12, Legacy.Num() - 12);
	FMemory::Memcpy(Legacy.GetData() + 8, &LegacyCrc, sizeof(LegacyCrc));
	TestTrue(TEXT("Write schema 1 fixture"), FFileHelper::SaveArrayToFile(Legacy, *Path));
	Host = Fresh();
	TestTrue(TEXT("M007 save still loads"), Host->LoadFromDisk(Path) == Loaded);
	Same(Host, Harvested);
	TestTrue(TEXT("Schema 1 has empty construction state"), Host->GetSimulation().shells().empty());
	TArray<uint8> Corrupt = ValidBytes;
	Corrupt.Last() ^= 0x80;
	TestTrue(TEXT("Damaged primary"), FFileHelper::SaveArrayToFile(Corrupt, *Path));
	TestTrue(TEXT("Fallback to previous valid save"), Host->LoadFromDisk(Path) == Recovered);
	Same(Host, Blocked);
	TestTrue(TEXT("Resave after recovery"), Host->SaveToDisk(Path) == Saved);
	TestTrue(TEXT("Backup still readable after resave"), FFileHelper::SaveArrayToFile(Corrupt, *Path));
	TestTrue(TEXT("Recover again"), Host->LoadFromDisk(Path) == Recovered);
	Same(Host, Blocked);
	TestTrue(TEXT("Missing primary during rotation"), Files.DeleteFile(*Path));
	TestTrue(TEXT("Recover interrupted promotion"), Host->LoadFromDisk(Path) == Recovered);
	Same(Host, Blocked);
	TestTrue(TEXT("Remove backup"), Files.DeleteFile(*(Path + TEXT(".bak"))));
	TestTrue(TEXT("Write damaged save again"), FFileHelper::SaveArrayToFile(Corrupt, *Path));
	TestTrue(TEXT("Reject corrupt save"), Host->LoadFromDisk(Path) == Invalid);
	Same(Host, Blocked);
	Corrupt = ValidBytes;
	Corrupt[4] = 0xff;
	TestTrue(TEXT("Write unsupported version"), FFileHelper::SaveArrayToFile(Corrupt, *Path));
	TestTrue(TEXT("Reject unsupported version"), Host->LoadFromDisk(Path) == Invalid);
	Same(Host, Blocked);
	Corrupt = ValidBytes;
	Corrupt.SetNum(13);
	TestTrue(TEXT("Write truncated save"), FFileHelper::SaveArrayToFile(Corrupt, *Path));
	TestTrue(TEXT("Reject truncated save"), Host->LoadFromDisk(Path) == Invalid);
	Same(Host, Blocked);
	// Schema 1 has a 12-byte header and two 8-byte time fields before inventory.
	Corrupt = ValidBytes;
	Corrupt[35] = 0x80; // Negative stone count, with a valid checksum.
	const uint32 Checksum = FCrc::MemCrc32(Corrupt.GetData() + 12, Corrupt.Num() - 12);
	FMemory::Memcpy(Corrupt.GetData() + 8, &Checksum, sizeof(Checksum));
	TestTrue(TEXT("Write invalid payload with matching checksum"), FFileHelper::SaveArrayToFile(Corrupt, *Path));
	TestTrue(TEXT("Reject invalid inventory despite checksum"), Host->LoadFromDisk(Path) == Invalid);
	Same(Host, Blocked);

	TestTrue(TEXT("Restore valid bytes"), FFileHelper::SaveArrayToFile(ValidBytes, *Path));
	TestTrue(TEXT("Reject write into existing file as directory"), Host->SaveToDisk(Path / TEXT("child.sav")) == WriteFailed);
	Same(Host, Blocked);
	TestTrue(TEXT("Different placed source set"), Host->AddPickup(50, {Item::Stone, 1}));
	const auto Changed = Host->SaveSnapshot();
	TestTrue(TEXT("Reject incompatible source layout"), Host->LoadFromDisk(Path) == Invalid);
	Same(Host, Changed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRevAResumeTest, "RevA.Persistence.Resume",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FRevAResumeTest::RunTest(const FString& Parameters)
{
	using reva::Item;
	FString SavePath;
	UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	if (!World || World->GetMapName() != TEXT("TestYard") ||
		!FParse::Value(FCommandLine::Get(), TEXT("RevATestSavePath="), SavePath))
	{
		AddError(TEXT("Run this test in a fresh game client with the save from RevA.Crafting."));
		return false;
	}
	auto* Host = World->GetSubsystem<URevASimulationSubsystem>();
	auto* Player = World->GetFirstPlayerController();
	auto* Pawn = Player ? Cast<ARevACharacter>(Player->GetPawn()) : nullptr;
	TActorIterator<ARevATree> Trees(World);
	if (!TestNotNull(TEXT("Character"), Pawn) || !TestNotNull(TEXT("Host"), Host) || !TestTrue(TEXT("Tree"), !!Trees)) return false;
	auto* Trunk = Cast<UStaticMeshComponent>((*Trees)->GetDefaultSubobjectByName(TEXT("Trunk")));
	if (!TestNotNull(TEXT("Trunk"), Trunk)) return false;
	TestTrue(TEXT("Fresh process starts empty"), Host->GetSimulation().inventory() == reva::Inventory{} && Trunk->IsVisible());
	const FRevAYardInput Input{*this, Pawn, Player};
	Host->SetTestSavePath(SavePath + TEXT(".halfway"));
	Input.Tap(EKeys::L);
	Input.After(4, [=, this]()
	{
		const auto& Sim = Host->GetSimulation();
		const auto& Job = Sim.craft();
		TestTrue(TEXT("Fresh session restores halfway craft"), Job && !Job->blocked && Job->progress.count() >= 1900
			&& Job->progress.count() < 2500 && Job->reserved.count(Item::Stone) == 1
			&& Job->reserved.count(Item::Stick) == 1 && Job->reserved.count(Item::PlantFiber) == 2);
		TestTrue(TEXT("No axe before completion"), Sim.inventory().count(Item::StoneAxe) == 0 && Sim.inventory().count(Item::Stick) == 1);
		Input.Capture(TEXT("FreshSessionCraft"));
		Host->SetTestSavePath(SavePath + TEXT(".blocked"));
	});
	Input.Tap(EKeys::L);
	const auto Stall = MakeShared<std::optional<reva::Craft>>();
	Input.After(4, [=, this]()
	{
		*Stall = Host->GetSimulation().craft();
		TestTrue(TEXT("Fresh session restores stalled craft"), Stall->has_value() && (*Stall)->blocked);
		Input.Capture(TEXT("FreshSessionBlocked"));
	});
	Input.After(60, [=, this]()
	{
		TestTrue(TEXT("Stall does not progress after loading"), Host->GetSimulation().craft() == *Stall);
		Host->SetTestSavePath(SavePath);
	});
	Input.Tap(EKeys::L);
	Input.After(4, [=, this]()
	{
		const auto& Sim = Host->GetSimulation();
		TestTrue(TEXT("Restored equipped axe"), Sim.axeEquipped() && Sim.inventory().count(Item::StoneAxe) == 1);
		TestTrue(TEXT("Restored wood and spare stick"), Sim.inventory().count(Item::Wood) == 3 && Sim.inventory().count(Item::Stick) == 1);
		TestFalse(TEXT("Restored stump"), Trunk->IsVisible());
		for (int32 Id : {10, 20, 30, 40}) TestTrue(TEXT("Source remains depleted"), Host->Gather(Id) == reva::GatherResult::Depleted);
		Input.Capture(TEXT("FreshSessionLoaded"));
	});
	return true;
}

#endif
