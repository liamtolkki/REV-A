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
	const bool bRegistered = Host && SourceId > 0 && (IsA<ARevATree>()
		? Host->AddTree(SourceId, InitialStack.quantity) : Host->AddPickup(SourceId, InitialStack));
	if (!bRegistered)
	{
		UE_LOG(LogTemp, Error, TEXT("Cannot register pickup %s with ID %d"), *GetName(), SourceId);
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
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
	SetActorHiddenInGame(!Source);
	SetActorEnableCollision(Source.has_value());
	if (Source) SetDepleted(Source->quantity == 0);
}

void ARevAPickup::SetDepleted(bool bDepleted)
{
	SetActorHiddenInGame(bDepleted);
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
		FCollisionQueryParams Trace(NAME_None, false, &Player);
		Trace.AddIgnoredActor(&Source);
		if (World->LineTraceTestByChannel(Eyes, Base + FVector(0,0,10), ECC_Visibility, Trace))
		{
			continue;
		}
		const auto Stack = Host->GetSimulation().pickup(Id);
		if (Stack && Stack->quantity > 0)
		{
			Best = FRevAGatherTarget{Id, *Stack, Base + FVector(0,0,Source.MarkerHeight), Distance, Source.IsA<ARevATree>()};
		}
	}
	return Best;
}

UStaticMeshComponent* ARevAPickup::Piece(FName Name, const TCHAR* Shape, const TCHAR* Finish, FVector Center,
	FVector Size, FRotator Rotation, USceneComponent* Parent)
{
	ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(*(FString(TEXT("/Engine/BasicShapes/")) + Shape));
	ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(*(FString(TEXT("/Game/Prototype/Materials/MI_")) + Finish));
	auto* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(Parent ? Parent : GetRootComponent());
	Part->SetStaticMesh(Mesh.Object);
	Part->SetMaterial(0, Material.Object);
	Part->SetRelativeLocationAndRotation(Center, Rotation);
	Part->SetRelativeScale3D(Size / 100.0);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetGenerateOverlapEvents(false);
	return Part;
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

ARevATree::ARevATree()
{
	InitialStack = {reva::Item::Wood, 3};
	MarkerHeight = 130;
	Piece(TEXT("Stump"), TEXT("Cylinder"), TEXT("Bark"), {0,0,14}, {56,56,28}, FRotator::ZeroRotator);
	Piece(TEXT("Cut"), TEXT("Cylinder"), TEXT("Gold"), {0,0,28}, {44,44,1}, FRotator::ZeroRotator);
	Standing = CreateDefaultSubobject<USceneComponent>(TEXT("Standing"));
	Standing->SetupAttachment(RootComponent);
	Trunk = Piece(TEXT("Trunk"), TEXT("Cylinder"), TEXT("Bark"), {0,0,142}, {48,48,230}, FRotator::ZeroRotator, Standing);
	Trunk->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Trunk->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	for (int32 Branch = 0; Branch < 4; ++Branch)
	{
		const FRotator Tilt(45, 20 + Branch * 102, 0);
		const FVector Base(0, 0, 145 + Branch * 22);
		Piece(FName(TEXT("Limb"), Branch+1), TEXT("Cylinder"), TEXT("Bark"),
			Base + Tilt.RotateVector({0,0,60}), {18,18,120}, Tilt, Standing);
		Piece(FName(TEXT("Leaves"), Branch+1), TEXT("Sphere"), Branch % 2 ? TEXT("Shoot") : TEXT("Leaf"),
			Base + Tilt.RotateVector({0,0,120}), {175,190,160}, Tilt, Standing);
	}
	Piece(TEXT("Crown"), TEXT("Sphere"), TEXT("Leaf"), {0,0,335}, {220,230,215}, FRotator::ZeroRotator, Standing);
}

void ARevATree::SetDepleted(bool bDepleted)
{
	Standing->SetVisibility(!bDepleted, true);
	Trunk->SetCollisionEnabled(bDepleted ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
}

ARevAWoodStack::ARevAWoodStack()
{
	SetSourceId(static_cast<int32>(RevAYardSupply::Id));
	InitialStack = {reva::Item::Wood, RevAYardSupply::Wood};
	MarkerHeight = 38;
	for (int32 Index = -1; Index <= 1; ++Index)
	{
		Piece(FName(TEXT("Log"), Index+2), TEXT("Cylinder"), TEXT("Bark"), {0,Index*22.0,11}, {20,20,90}, {90,0,0});
		Piece(FName(TEXT("End"), Index+2), TEXT("Cylinder"), TEXT("Gold"), {45,Index*22.0,11}, {17,17,2}, {90,0,0});
	}
}
