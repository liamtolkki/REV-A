#include "RevASimulationSubsystem.h"
#include "RevASaveFile.h"
#include "Engine/World.h"
#include "Misc/Paths.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(RevASimulationSubsystem)

bool URevASimulationSubsystem::DoesSupportWorldType(EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId URevASimulationSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(URevASimulationSubsystem, STATGROUP_Tickables);
}

void URevASimulationSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const double Milliseconds = static_cast<double>(DeltaTime) * 1000.0 + FractionalMilliseconds;
	// Reject invalid frames before converting to signed whole milliseconds.
	if (!FMath::IsFinite(DeltaTime) || DeltaTime < 0.0f || Milliseconds >= static_cast<double>(MAX_int64))
	{
		return;
	}

	const int64 Whole = static_cast<int64>(Milliseconds);
	if (Simulation.advance(reva::Duration{Whole}))
	{
		FractionalMilliseconds = Milliseconds - static_cast<double>(Whole);
	}
}

bool URevASimulationSubsystem::AddPickup(reva::PickupId Id, reva::Stack Stack)
{
	return Simulation.addPickup(Id, Stack);
}

bool URevASimulationSubsystem::AddTree(reva::PickupId Id, reva::Quantity Wood)
{
	return Simulation.addTree(Id, Wood);
}

bool URevASimulationSubsystem::SetAxeEquipped(bool bEquipped)
{
	return Simulation.setAxeEquipped(bEquipped);
}

reva::GatherResult URevASimulationSubsystem::Gather(reva::PickupId Id)
{
	const auto Result = Simulation.gather(Id);
	if (Result == reva::GatherResult::Gathered)
	{
		PickupsChanged.Broadcast();
	}
	return Result;
}

reva::CraftResult URevASimulationSubsystem::StartCraft(const reva::Recipe& Recipe)
{
	return Simulation.startCraft(Recipe);
}

bool URevASimulationSubsystem::SetBlocked(bool bBlocked)
{
	return Simulation.setBlocked(bBlocked);
}

FRevASimulationSnapshot URevASimulationSubsystem::SaveSnapshot() const
{
	return {Simulation.snapshot(), FractionalMilliseconds};
}

bool URevASimulationSubsystem::RestoreSnapshot(const FRevASimulationSnapshot& Snapshot)
{
	const double Remainder = Snapshot.FractionalMilliseconds;
	if (!FMath::IsFinite(Remainder) || Remainder < 0.0 || Remainder >= 1.0)
	{
		return false;
	}
	Simulation = reva::Simulation(Snapshot.Core);
	FractionalMilliseconds = Remainder;
	PickupsChanged.Broadcast();
	return true;
}

FString URevASimulationSubsystem::GetSavePath() const
{
#if WITH_DEV_AUTOMATION_TESTS
	if (!TestSavePath.IsEmpty()) return TestSavePath;
#endif
	return FPaths::ProjectSavedDir() / TEXT("SaveGames") / (UWorld::RemovePIEPrefix(GetWorld()->GetMapName()) + TEXT(".sav"));
}

ERevASaveResult URevASimulationSubsystem::SaveToDisk(const FString& Path)
{
	return RevASaveFile::Save(Path, SaveSnapshot());
}

ERevASaveResult URevASimulationSubsystem::LoadFromDisk(const FString& Path)
{
	FRevASimulationSnapshot Candidate;
	const auto Result = RevASaveFile::Load(Path, Simulation, Candidate);
	if (Result == ERevASaveResult::Loaded || Result == ERevASaveResult::Recovered)
	{
		if (!RestoreSnapshot(Candidate)) return ERevASaveResult::Invalid;
	}
	return Result;
}
