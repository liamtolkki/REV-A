#pragma once

#include "GameFramework/Actor.h"
#include "reva/Simulation.h"
#include "RevAPickup.generated.h"

class ACharacter;

namespace RevAYardSupply
{
	constexpr reva::PickupId Id = 50;
	constexpr reva::Quantity Wood = 3;
}

// A transient query result, never a second inventory or a cached permission to gather.
struct FRevAGatherTarget
{
	reva::PickupId Id;
	reva::Stack Stack;
	FVector Marker;
	double DistanceCm;
	bool bTree;

	bool InReach() const { return DistanceCm <= 200.0; }
};

UCLASS(Abstract)
class ARevAPickup : public AActor
{
	GENERATED_BODY()

public:
	ARevAPickup();
	reva::PickupId GetSourceId() const { return static_cast<reva::PickupId>(SourceId); }
	static TOptional<FRevAGatherTarget> FindTarget(const ACharacter& Player);

protected:
	void SetSourceId(int32 Id) { SourceId = Id; }
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	UStaticMeshComponent* Piece(FName Name, const TCHAR* Shape, const TCHAR* Finish, FVector Center, FVector Size,
		FRotator Rotation, USceneComponent* Parent = nullptr);
	virtual void SetDepleted(bool bDepleted);
	reva::Stack InitialStack;
	double MarkerHeight = 0.0;

private:
	UPROPERTY(EditInstanceOnly, Category="Gathering", meta=(ClampMin="1"))
	int32 SourceId = 0;

	void RefreshVisibility();
};

UCLASS()
class ARevAStone : public ARevAPickup
{
	GENERATED_BODY()
public:
	ARevAStone();
};

UCLASS()
class ARevASticks : public ARevAPickup
{
	GENERATED_BODY()
public:
	ARevASticks();
};

UCLASS()
class ARevAPlantFiber : public ARevAPickup
{
	GENERATED_BODY()
public:
	ARevAPlantFiber();
};

UCLASS()
class ARevATree final : public ARevAPickup
{
	GENERATED_BODY()
public:
	ARevATree();
private:
	virtual void SetDepleted(bool bDepleted) override;
	UPROPERTY()
	TObjectPtr<USceneComponent> Standing;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Trunk;
};

UCLASS()
class ARevAWoodStack final : public ARevAPickup
{
	GENERATED_BODY()
public:
	ARevAWoodStack();
};
