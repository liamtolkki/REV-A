#pragma once

#include "GameFramework/Actor.h"
#include "Components/SceneComponent.h"
#include "reva/Construction.h"
#include "RevAEquipment.generated.h"

class ACharacter;
class UBoxComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;

UCLASS()
class ARevAEquipment final : public AActor
{
	GENERATED_BODY()
public:
	ARevAEquipment();
	void Initialize(reva::EquipmentId Id, const reva::Equipment& Unit, const reva::ShellPlan& Shell);
	void SetPlacement(const reva::Equipment& Unit, const reva::ShellPlan& Shell);
	void RebuildModel(bool bAlternate);
	reva::EquipmentId GetEquipmentId() const { return EquipmentId; }
	const reva::Equipment& GetUnit() const { return Record; }
	FTransform GetConnectionTransform(int32 Index) const { return Connections[Index]->GetComponentTransform(); }
	static FTransform PlacementTransform(const reva::EquipmentPlan& Plan, const reva::ShellPlan& Shell);
	static ARevAEquipment* FindTarget(const ACharacter& Player);

private:
	UPROPERTY()
	TObjectPtr<UBoxComponent> Bounds;
	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> Connections;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Model;
	UPROPERTY()
	TObjectPtr<UStaticMesh> Cube;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Wood;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Steel;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Teal;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Gold;
	reva::EquipmentId EquipmentId = 0;
	reva::Equipment Record;
};
