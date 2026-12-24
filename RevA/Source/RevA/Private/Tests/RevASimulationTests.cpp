#include "RevASimulationSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRevAWorldTimeTest, "RevA.Simulation.WorldTime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FRevAWorldTimeTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	UWorld* Other = UWorld::CreateWorld(EWorldType::Game, false);
	ON_SCOPE_EXIT
	{
		Other->DestroyWorld(false);
		World->DestroyWorld(false);
	};

	auto* Host = World->GetSubsystem<URevASimulationSubsystem>();
	auto* Second = Other->GetSubsystem<URevASimulationSubsystem>();
	if (!TestNotNull(TEXT("Game world owns a simulation"), Host)
		|| !TestNotNull(TEXT("Second world owns a simulation"), Second))
	{
		return false;
	}

	// Use Unreal's tick dispatcher to check registration, pause and world isolation.
	FTickableGameObject::TickObjects(World, LEVELTICK_All, false, 0.0005f);
	const auto Half = Host->SaveSnapshot();
	TestTrue(TEXT("Fractional tick does not advance early"), Host->GetSimulation().elapsed().count() == 0);
	FTickableGameObject::TickObjects(World, LEVELTICK_All, true, 1.0f);
	FTickableGameObject::TickObjects(World, LEVELTICK_All, false, 0.0005f);
	TestTrue(TEXT("Two half ticks make one ms despite pause"), Host->GetSimulation().elapsed().count() == 1);
	TestTrue(TEXT("Other world has not advanced"), Second->GetSimulation().elapsed().count() == 0);

	TestTrue(TEXT("Restore frame remainder into another world"), Second->RestoreSnapshot(Half));
	auto Invalid = Half;
	Invalid.FractionalMilliseconds = 1.0;
	TestFalse(TEXT("Reject invalid remainder"), Second->RestoreSnapshot(Invalid));
	Second->Tick(-0.0001f);
	Second->Tick(std::numeric_limits<float>::infinity());
	Second->Tick(std::numeric_limits<float>::max());
	Second->Tick(0.0005f);
	TestTrue(TEXT("Rejected frames leave the saved time intact"),
		Second->SaveSnapshot().FractionalMilliseconds == Host->SaveSnapshot().FractionalMilliseconds
		&& Second->GetSimulation().elapsed().count() == 1);
	for (int32 Frame = 0; Frame < 60; ++Frame)
	{
		Second->Tick(1.0f / 60.0f);
	}
	TestTrue(TEXT("Sixty frames add one second"), Second->GetSimulation().elapsed().count() == 1001);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRevAReplayTest, "RevA.Simulation.Replay",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FRevAReplayTest::RunTest(const FString& Parameters)
{
	using namespace std::chrono_literals;
	using reva::Item;

	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	ON_SCOPE_EXIT { World->DestroyWorld(false); };
	auto* Host = World->GetSubsystem<URevASimulationSubsystem>();
	if (!TestNotNull(TEXT("World simulation"), Host))
	{
		return false;
	}

	// The reference takes one integer step per interval and is never restored.
	reva::Simulation Reference;
	auto Advance = [&](reva::Duration Interval)
	{
		TestTrue(TEXT("Advance standalone reference"), Reference.advance(Interval));
		for (int64 Step = 0; Step < Interval.count(); ++Step)
		{
			Host->Tick(0.0005f);
			Host->Tick(0.0005f);
		}
		TestTrue(FString::Printf(TEXT("Full state agrees at %lld ms"), Reference.elapsed().count()),
			Reference.snapshot() == Host->SaveSnapshot().Core);
	};
	auto Register = [&](reva::PickupId Id, reva::Stack Stack)
	{
		TestTrue(TEXT("Register pickup"), Reference.addPickup(Id, Stack) && Host->AddPickup(Id, Stack));
	};
	auto Gather = [&](reva::PickupId Id, reva::GatherResult Expected)
	{
		TestTrue(TEXT("Gather result"), Reference.gather(Id) == Expected && Host->Gather(Id) == Expected);
	};

	const auto Recipe = reva::stoneAxeRecipe();
	TestTrue(TEXT("Empty start"), Host->GetSimulation().inventory() == reva::Inventory{});
	Register(10, {Item::Stone, 1});
	Register(20, {Item::Stick, 2});
	Register(30, {Item::PlantFiber, 2});
	Gather(10, reva::GatherResult::Gathered);
	Gather(10, reva::GatherResult::Depleted);
	Advance(100ms);
	Gather(20, reva::GatherResult::Gathered);
	const auto Missing = Host->StartCraft(Recipe);
	TestTrue(TEXT("Missing fiber reported"), Missing.status == reva::CraftStatus::MissingIngredient
		&& Missing.missing == Item::PlantFiber && Reference.startCraft(Recipe).missing == Missing.missing);
	Advance(200ms);
	Gather(30, reva::GatherResult::Gathered);
	TestTrue(TEXT("Start after gather at same timestamp"), Host->StartCraft(Recipe).status == reva::CraftStatus::Started
		&& Reference.startCraft(Recipe).status == reva::CraftStatus::Started);
	Advance(2000ms);
	const auto Halfway = Host->SaveSnapshot();
	Host->Tick(5.0f);
	TestTrue(TEXT("Restore halfway after completing once"), Host->RestoreSnapshot(Halfway));
	TestTrue(TEXT("Block"), Reference.setBlocked(true) && Host->SetBlocked(true));
	Advance(500ms);
	const auto Blocked = Host->SaveSnapshot();
	TestTrue(TEXT("Change stall state"), Host->SetBlocked(false));
	TestTrue(TEXT("Restore blocked"), Host->RestoreSnapshot(Blocked));
	Advance(500ms);
	Gather(10, reva::GatherResult::Depleted);
	TestTrue(TEXT("Resume"), Reference.setBlocked(false) && Host->SetBlocked(false));
	Advance(1999ms);
	TestTrue(TEXT("No premature axe"), Host->GetSimulation().inventory().count(Item::StoneAxe) == 0);
	Advance(1ms);
	const auto Finished = Host->SaveSnapshot();
	TestTrue(TEXT("Restore completed job"), Host->RestoreSnapshot(Finished));
	Advance(4700ms);
	const auto& Stock = Host->GetSimulation().inventory();
	TestTrue(TEXT("Exactly one axe and one spare stick"), Stock.count(Item::StoneAxe) == 1
		&& Stock.count(Item::Stick) == 1 && !Host->GetSimulation().craft());
	return true;
}

#endif
