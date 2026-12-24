#pragma once

#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "reva/Construction.h"
#include "RevACharacter.generated.h"

class UInputMappingContext;
class USpringArmComponent;
struct FInputActionValue;

struct FRevAShellPreview
{
	reva::ShellPlan Plan;
	reva::PlacementStatus Status;
};

struct FRevAEquipmentPreview
{
	reva::EquipmentPlan Plan;
	reva::EquipmentStatus Status;
	reva::EquipmentId Moving;
};

UCLASS()
class ARevAGameMode final : public AGameModeBase
{
	GENERATED_BODY()

public:
	ARevAGameMode();
	virtual void StartPlay() override;
	virtual void FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation) override;
};

UCLASS()
class ARevACharacter final : public ACharacter
{
	GENERATED_BODY()

public:
	ARevACharacter();
	virtual void Tick(float DeltaSeconds) override;
	virtual void PawnClientRestart() override;
	virtual void UnPossessed() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	bool IsRecipeOpen() const { return bRecipeOpen; }
	const TOptional<FRevAShellPreview>& GetShellPreview() const { return Preview; }
	const TOptional<FRevAEquipmentPreview>& GetEquipmentPreview() const { return EquipmentPreview; }

protected:
	virtual void SetupPlayerInputComponent(UInputComponent* Input) override;

private:
	void RemoveControls();
	void MoveForward(const FInputActionValue& Value);
	void Strafe(const FInputActionValue& Value);
	void Turn(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Sprint(const FInputActionValue& Value);
	void ToggleView();
	void Gather();
	void ToggleRecipe();
	void CraftAxe();
	void ToggleAxe();
	void SaveGame();
	void LoadGame();
	void ToggleBuild();
	void RotateShell();
	void CycleWidth();
	void CycleDepth();
	void CycleHeight();
	void PlaceShell();
	void ToggleEquipment();
	void CycleEquipment();
	void SelectEquipmentToMove();
	void RecoverEquipment();
	void ToggleConstructionDebug();
	void ConfirmEquipment();
	void CloseEquipment();
	reva::EquipmentPlan GetEquipmentPlan() const;
	void UpdateEquipmentPreview();
	reva::ShellPlan GetShellPlan() const;
	void UpdateShellPreview();
	bool bRecipeOpen = false;
	bool bBuildOpen = false;
	reva::ShellPlan ShellDimensions;
	TOptional<FRevAShellPreview> Preview;
	bool bEquipmentOpen = false;
	reva::EquipmentKind EquipmentKind = reva::EquipmentKind::Workbench;
	uint8 EquipmentRotation = 0;
	reva::EquipmentId MovingEquipment = 0;
	TOptional<FRevAEquipmentPreview> EquipmentPreview;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> Controls;
	UPROPERTY()
	TObjectPtr<USpringArmComponent> Boom;
	UPROPERTY()
	TObjectPtr<USceneComponent> Body;
	UPROPERTY()
	TObjectPtr<USceneComponent> Axe;
	UPROPERTY()
	TObjectPtr<USceneComponent> Arms[2];
	UPROPERTY()
	TObjectPtr<USceneComponent> Legs[2];
	float Stride = 0.0f;
};
