#include "RevASimulationSubsystem.h"
#include "RevASaveFile.h"
#include "RevAPickup.h"
#include "RevAShell.h"
#include "RevAEquipment.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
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

bool URevASimulationSubsystem::IsShellSiteClear(const reva::ShellPlan& Plan, const reva::Simulation& Candidate, bool bCheckPawn) const
{
	if (!reva::validShellPlan(Plan)) return false;
	UWorld* World = GetWorld();
	const double HalfX = reva::shellHalfX(Plan), HalfY = reva::shellHalfY(Plan);
	const FVector Base(Plan.x, Plan.y, 0);
	const auto Covers = [&](const FVector& Point, double Margin)
	{
		return FMath::Abs(Point.X - Base.X) < HalfX + Margin && FMath::Abs(Point.Y - Base.Y) < HalfY + Margin;
	};

	FCollisionQueryParams Query(SCENE_QUERY_STAT(RevAShellSite), false);
	// Saved source state and canonical shell footprints are checked independently of actor presentation.
	for (TActorIterator<ARevAPickup> It(World); It; ++It)
	{
		const auto Source = Candidate.pickup(It->GetSourceId());
		if (((Source && Source->quantity > 0) || It->IsA<ARevATree>()) && Covers(It->GetActorLocation(), 50)) return false;
		Query.AddIgnoredActor(*It);
	}
	for (TActorIterator<ARevAShell> It(World); It; ++It) Query.AddIgnoredActor(*It);
	for (TActorIterator<ARevAEquipment> It(World); It; ++It) Query.AddIgnoredActor(*It);
	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		if (Covers(It->GetActorLocation(), 100)) return false;
		Query.AddIgnoredActor(*It);
	}
	FCollisionObjectQueryParams Objects(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	if (bCheckPawn) Objects.AddObjectTypesToQuery(ECC_Pawn);
	const FVector Center = Base + FVector(0, 0, Plan.height/2.0+1);
	const auto Box = FCollisionShape::MakeBox(FVector(HalfX-1, HalfY-1, Plan.height/2.0-1));
	if (World->OverlapAnyTestByObjectType(Center, FQuat::Identity, Objects, Box, Query)) return false;

	// Require the centre and all four inset corners to rest on the flat, zero-elevation deck.
	const FCollisionObjectQueryParams Ground(ECC_WorldStatic);
	for (const FVector& Offset : {FVector::ZeroVector, FVector(HalfX-1, HalfY-1, 0), FVector(HalfX-1, 1-HalfY, 0),
		FVector(1-HalfX, HalfY-1, 0), FVector(1-HalfX, 1-HalfY, 0)})
	{
		FHitResult Hit;
		const FVector Point = Base + Offset;
		if (!World->LineTraceSingleByObjectType(Hit, Point + FVector(0,0,10), Point - FVector(0,0,10), Ground, Query)
			|| FMath::Abs(Hit.ImpactPoint.Z) > 1 || Hit.ImpactNormal.Z < 0.99) return false;
	}
	return true;
}

reva::PlacementStatus URevASimulationSubsystem::CheckShell(const reva::ShellPlan& Plan) const
{
	return Simulation.checkShell(Plan, IsShellSiteClear(Plan, Simulation, true), Funding());
}

reva::PlacementResult URevASimulationSubsystem::PlaceShell(const reva::ShellPlan& Plan)
{
	const auto Result = Simulation.placeShell(Plan, IsShellSiteClear(Plan, Simulation, true), Funding());
	if (Result.status == reva::PlacementStatus::Placed) RefreshShells();
	return Result;
}

void URevASimulationSubsystem::ToggleDebugConstruction()
{
#if !UE_BUILD_SHIPPING
	bDebugConstruction = !bDebugConstruction;
#endif
}

bool URevASimulationSubsystem::IsEquipmentSiteClear(const reva::EquipmentPlan& Plan) const
{
	const auto Found = Simulation.shells().find(Plan.building);
	const auto* Spec = reva::equipmentSpec(Plan.kind);
	if (Found == Simulation.shells().end() || !Spec) return false;
	const FTransform Transform = ARevAEquipment::PlacementTransform(Plan, Found->second.plan);
	const FVector Center = Transform.GetLocation()+FVector(0,0,Spec->height/2.0);
	return !GetWorld()->OverlapAnyTestByObjectType(Center, Transform.GetRotation(), FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeBox(FVector(Spec->depth,Spec->width,Spec->height)/2));
}

reva::EquipmentStatus URevASimulationSubsystem::CheckEquipment(const reva::EquipmentPlan& Plan, reva::EquipmentId Moving) const
{
	return Simulation.checkEquipment(Plan, IsEquipmentSiteClear(Plan), Funding(), Moving);
}

reva::EquipmentResult URevASimulationSubsystem::PlaceEquipment(const reva::EquipmentPlan& Plan)
{
	const auto Result = Simulation.placeEquipment(Plan,IsEquipmentSiteClear(Plan),Funding());
	if (Result.status == reva::EquipmentStatus::Placed) RefreshEquipment();
	return Result;
}

reva::EquipmentResult URevASimulationSubsystem::MoveEquipment(reva::EquipmentId Id, const reva::EquipmentPlan& Plan)
{
	const auto Result = Simulation.moveEquipment(Id,Plan,IsEquipmentSiteClear(Plan));
	if (Result.status == reva::EquipmentStatus::Moved) RefreshEquipment();
	return Result;
}

reva::EquipmentResult URevASimulationSubsystem::RemoveEquipment(reva::EquipmentId Id)
{
	const auto Result = Simulation.removeEquipment(Id);
	if (Result.status == reva::EquipmentStatus::Removed) RefreshEquipment();
	return Result;
}

bool URevASimulationSubsystem::CheckSavedSites(const FRevASimulationSnapshot& Snapshot) const
{
	const reva::Simulation Candidate(Snapshot.Core);
	for (const auto& [Id, Shell] : Candidate.shells())
	{
		if (!IsShellSiteClear(Shell.plan, Candidate, false)) return false;
	}
	return true;
}

void URevASimulationSubsystem::RefreshShells()
{
	const auto& Shells = Simulation.shells();
	for (auto It = ShellActors.CreateIterator(); It; ++It)
	{
		const auto Found = Shells.find(It.Key());
		if (IsValid(It.Value()) && Found != Shells.end() && It.Value()->GetShell() == Found->second) continue;
		if (IsValid(It.Value()))
		{
			It.Value()->SetActorEnableCollision(false);
			It.Value()->SetActorHiddenInGame(true);
			It.Value()->Destroy();
		}
		It.RemoveCurrent();
	}
	for (const auto& [Id, Shell] : Shells)
	{
		if (ShellActors.Contains(Id)) continue;
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		auto* Actor = GetWorld()->SpawnActor<ARevAShell>(ARevAShell::StaticClass(), FVector(Shell.plan.x, Shell.plan.y, 0),
			FRotator(0, Shell.plan.quarterTurns*90, 0), Params);
		if (ensure(Actor))
		{
			Actor->Initialize(Id, Shell);
			ShellActors.Add(Id, Actor);
		}
	}
}

void URevASimulationSubsystem::RefreshEquipment()
{
	const auto& Units = Simulation.equipment();
	for (auto It = EquipmentActors.CreateIterator(); It; ++It)
	{
		const auto Found = Units.find(It.Key());
		if (IsValid(It.Value()) && Found != Units.end() && It.Value()->GetUnit().plan.kind == Found->second.plan.kind)
		{
			It.Value()->SetPlacement(Found->second,Simulation.shells().at(Found->second.plan.building).plan);
			continue;
		}
		if (IsValid(It.Value()))
		{
			It.Value()->SetActorEnableCollision(false);
			It.Value()->SetActorHiddenInGame(true);
			It.Value()->Destroy();
		}
		It.RemoveCurrent();
	}
	for (const auto& [Id, Unit] : Units)
	{
		if (EquipmentActors.Contains(Id)) continue;
		const auto& Shell = Simulation.shells().at(Unit.plan.building).plan;
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		auto* Actor = GetWorld()->SpawnActor<ARevAEquipment>(ARevAEquipment::StaticClass(), ARevAEquipment::PlacementTransform(Unit.plan,Shell), Params);
		if (ensure(Actor))
		{
			Actor->Initialize(Id,Unit,Shell);
			EquipmentActors.Add(Id,Actor);
		}
	}
}

void URevASimulationSubsystem::ResolveShellOverlap()
{
	auto* Player = GetWorld()->GetFirstPlayerController();
	auto* Pawn = Player ? Cast<ACharacter>(Player->GetPawn()) : nullptr;
	if (!Pawn || Simulation.shells().empty()) return;
	const auto* Capsule = Pawn->GetCapsuleComponent();
	TArray<FOverlapResult> Hits;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(RevAShellLoad), false, Pawn);
	GetWorld()->OverlapMultiByObjectType(Hits, Pawn->GetActorLocation(), FQuat::Identity,
		FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius()-1,
		Capsule->GetScaledCapsuleHalfHeight()-1), Query);
	for (const auto& Hit : Hits)
	{
		if (!Cast<ARevAShell>(Hit.GetActor()) && !Cast<ARevAEquipment>(Hit.GetActor())) continue;
		for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
		{
			if (Pawn->TeleportTo(It->GetActorLocation(), Pawn->GetActorRotation())) return;
		}
		return;
	}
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
	RefreshShells();
	RefreshEquipment();
	ResolveShellOverlap();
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
	return RevASaveFile::Save(Path, SaveSnapshot(),
		[this](const FRevASimulationSnapshot& Snapshot) { return CheckSavedSites(Snapshot); });
}

ERevASaveResult URevASimulationSubsystem::LoadFromDisk(const FString& Path)
{
	FRevASimulationSnapshot Candidate;
	const auto Result = RevASaveFile::Load(Path, Simulation, Candidate,
		[this](const FRevASimulationSnapshot& Snapshot) { return CheckSavedSites(Snapshot); });
	if (Result == ERevASaveResult::Loaded || Result == ERevASaveResult::Recovered)
	{
		if (!RestoreSnapshot(Candidate)) return ERevASaveResult::Invalid;
	}
	return Result;
}
