#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "reva/Simulation.h"
#include "RevASimulationSubsystem.generated.h"

// In-memory saves must include frame time that has not yet reached the core.
struct FRevASimulationSnapshot
{
	reva::Simulation::Snapshot Core;
	double FractionalMilliseconds = 0.0;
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

	[[nodiscard]] const reva::Simulation& GetSimulation() const { return Simulation; }
	[[nodiscard]] FRevASimulationSnapshot SaveSnapshot() const;
	[[nodiscard]] bool RestoreSnapshot(const FRevASimulationSnapshot& Snapshot);
	DECLARE_EVENT(URevASimulationSubsystem, FPickupsChanged);
	FPickupsChanged& OnPickupsChanged() { return PickupsChanged; }

protected:
	virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

private:
	reva::Simulation Simulation;
	const reva::Recipe AxeRecipe = reva::stoneAxeRecipe();
	FPickupsChanged PickupsChanged;
	double FractionalMilliseconds = 0.0;
};
