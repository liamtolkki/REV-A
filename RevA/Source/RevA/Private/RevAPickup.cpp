#include "RevAPickup.h"

#include "RevASimulationSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(RevAPickup)

ARevAPickup::ARevAPickup()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
}

void ARevAPickup::BeginPlay()
{
	Super::BeginPlay();
	auto* Host = GetWorld()->GetSubsystem<URevASimulationSubsystem>();
	if (!Host || SourceId <= 0 || !Host->AddPickup(SourceId, InitialStack))
	{
		UE_LOG(LogTemp, Error, TEXT("Cannot register pickup %s with ID %d"), *GetName(), SourceId);
		SetActorHiddenInGame(true);
		return;
	}
	Host->OnPickupsChanged().AddUObject(this, &ARevAPickup::RefreshVisibility);
	RefreshVisibility();
}

void ARevAPickup::EndPlay(const EEndPlayReason::Type Reason)
{
	if (auto* Host = GetWorld()->GetSubsystem<URevASimulationSubsystem>())
	{
		Host->OnPickupsChanged().RemoveAll(this);
	}
	Super::EndPlay(Reason);
}

void ARevAPickup::RefreshVisibility()
{
	const auto Source = GetWorld()->GetSubsystem<URevASimulationSubsystem>()->GetSimulation().pickup(SourceId);
	SetActorHiddenInGame(!Source || Source->quantity == 0);
}

TOptional<FRevAGatherTarget> ARevAPickup::FindTarget(const ACharacter& Player)
{
	UWorld* World = Player.GetWorld();
	const auto* Host = World->GetSubsystem<URevASimulationSubsystem>();
	if (!Host)
	{
		return {};
	}
	const FVector Feet = Player.GetActorLocation() - FVector(0, 0, Player.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	const FVector Eyes = Player.GetPawnViewLocation();
	const FCollisionQueryParams Trace(NAME_None, false, &Player);
	TOptional<FRevAGatherTarget> Best;
	for (TActorIterator<ARevAPickup> It(World); It; ++It)
	{
		const auto& Source = **It;
		if (Source.IsHidden()) continue;
		const auto Id = static_cast<reva::PickupId>(Source.SourceId);
		const FVector Base = Source.GetActorLocation();
		const FVector Offset = Base - Feet;
		const double Distance = Offset.Size();
		if (Distance > 900.0 || (Best && (Distance > Best->DistanceCm ||
			(Distance == Best->DistanceCm && Id >= Best->Id))))
		{
			continue;
		}
		// Keep the same reach and line of sight in both views, including directly underfoot.
		if (Offset.Size2D() > 40.0 && Offset.GetSafeNormal2D().Dot(Player.GetActorForwardVector()) < 0.5)
		{
			continue;
		}
		if (World->LineTraceTestByChannel(Eyes, Base + FVector(0,0,10), ECC_Visibility, Trace))
		{
			continue;
		}
		const auto Stack = Host->GetSimulation().pickup(Id);
		if (Stack && Stack->quantity > 0)
		{
			Best = FRevAGatherTarget{Id, *Stack, Base + FVector(0,0,Source.MarkerHeight), Distance};
		}
	}
	return Best;
}

void ARevAPickup::Piece(FName Name, const TCHAR* Shape, const TCHAR* Finish, FVector Center, FVector Size, FRotator Rotation)
{
	ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(*(FString(TEXT("/Engine/BasicShapes/")) + Shape));
	ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(*(FString(TEXT("/Game/Prototype/Materials/MI_")) + Finish));
	auto* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(RootComponent);
	Part->SetStaticMesh(Mesh.Object);
	Part->SetMaterial(0, Material.Object);
	Part->SetRelativeLocationAndRotation(Center, Rotation);
	Part->SetRelativeScale3D(Size / 100.0);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetGenerateOverlapEvents(false);
}

ARevAStone::ARevAStone()
{
	InitialStack = {reva::Item::Stone, 1};
	MarkerHeight = 35;
	Piece(TEXT("Stone"), TEXT("Sphere"), TEXT("Steel"), {0,0,12}, {37,48,26}, {10,24,-8});
}

ARevASticks::ARevASticks()
{
	InitialStack = {reva::Item::Stick, 2};
	MarkerHeight = 26;
	Piece(TEXT("Branch"), TEXT("Cylinder"), TEXT("Bark"), {0,0,4}, {8,8,82}, {90,32,0});
	Piece(TEXT("Fork"), TEXT("Cylinder"), TEXT("Bark"), {16,20,5}, {5,5,27}, {86,78,0});
	Piece(TEXT("Twig"), TEXT("Cylinder"), TEXT("Bark"), {3,-4,10}, {6,6,68}, {84,112,0});
}

ARevAPlantFiber::ARevAPlantFiber()
{
	InitialStack = {reva::Item::PlantFiber, 2};
	MarkerHeight = 62;
	for (int32 Index = 0; Index < 10; ++Index)
	{
		const double Yaw = Index * 137.5;
		const double Tilt = 15.0 + Index * 5.0;
		const FRotator Rotation(Tilt, Yaw, 0);
		const double Length = 54.0 - Index * 1.8;
		const FVector Center = Rotation.RotateVector(FVector(0,0,Length / 2.0));
		Piece(FName(TEXT("Blade"), Index + 1), TEXT("Sphere"), Index % 2 ? TEXT("Shoot") : TEXT("Leaf"),
			Center, {5,12,Length}, Rotation);
	}
}
