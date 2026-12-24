#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "reva/Simulation.h"
#include "RevASimulationSubsystem.generated.h"

class ARevAShell;

// Saves include frame time that has not yet reached the core.
struct FRevASimulationSnapshot
{
	reva::Simulation::Snapshot Core;
	double FractionalMilliseconds = 0.0;
};

enum class ERevASaveResult : uint8
{
	Saved, Loaded, Recovered, Missing, Invalid, WriteFailed
};

UCLASS()
class URevASimulationSubsystem final : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	// Commands execute synchronously in game-thread call order.
	[[nodiscard]] bool AddPickup(reva::PickupId Id, reva::Stack Stack);
	[[nodiscard]] bool AddTree(reva::PickupId Id, reva::Quantity Wood);
	[[nodiscard]] bool SetAxeEquipped(bool bEquipped);
	const reva::Recipe& GetAxeRecipe() const { return AxeRecipe; }
	[[nodiscard]] reva::GatherResult Gather(reva::PickupId Id);
	[[nodiscard]] reva::CraftResult StartCraft(const reva::Recipe& Recipe);
	[[nodiscard]] bool SetBlocked(bool bBlocked);
	[[nodiscard]] reva::PlacementStatus CheckShell(const reva::ShellPlan& Plan) const;
	[[nodiscard]] reva::PlacementResult PlaceShell(const reva::ShellPlan& Plan);

	[[nodiscard]] const reva::Simulation& GetSimulation() const { return Simulation; }
	[[nodiscard]] FRevASimulationSnapshot SaveSnapshot() const;
	[[nodiscard]] bool RestoreSnapshot(const FRevASimulationSnapshot& Snapshot);
	[[nodiscard]] ERevASaveResult SaveToDisk(const FString& Path);
	[[nodiscard]] ERevASaveResult LoadFromDisk(const FString& Path);
	FString GetSavePath() const;
#if WITH_DEV_AUTOMATION_TESTS
	void SetTestSavePath(const FString& Path) { TestSavePath = Path; }
#endif
	DECLARE_EVENT(URevASimulationSubsystem, FPickupsChanged);
	FPickupsChanged& OnPickupsChanged() { return PickupsChanged; }

protected:
	virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

private:
	bool IsShellSiteClear(const reva::ShellPlan& Plan, const reva::Simulation& Candidate, bool bCheckPawn) const;
	bool CheckSavedSites(const FRevASimulationSnapshot& Snapshot) const;
	void RefreshShells();
	void ResolveShellOverlap();
	UPROPERTY()
	TMap<uint64, TObjectPtr<ARevAShell>> ShellActors;
	reva::Simulation Simulation;
	const reva::Recipe AxeRecipe = reva::stoneAxeRecipe();
	FPickupsChanged PickupsChanged;
	double FractionalMilliseconds = 0.0;
#if WITH_DEV_AUTOMATION_TESTS
	FString TestSavePath;
#endif
};
