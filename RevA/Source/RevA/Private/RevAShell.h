#pragma once

#include "GameFramework/Actor.h"
#include "reva/Construction.h"
#include "RevAShell.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;

// The simulation owns identity, geometry and paid materials. This actor owns their presentation.
UCLASS()
class ARevAShell final : public AActor
{
	GENERATED_BODY()

public:
	ARevAShell();
	void Initialize(reva::BuildingId Id, const reva::Shell& Shell);
	void RebuildModel(bool bBoardStyle);
	reva::BuildingId GetBuildingId() const { return BuildingId; }
	const reva::Shell& GetShell() const { return Record; }

private:
	struct FPart
	{
		FVector Center;
		FVector Size;
		bool bWall;
	};
	TArray<FPart> Parts;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Model;
	UPROPERTY()
	TObjectPtr<UStaticMesh> Cube;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> WallFinish;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> BoardFinish;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> SlabFinish;
	reva::BuildingId BuildingId = 0;
	reva::Shell Record;
};
