#include "RevAEquipment.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(RevAEquipment)

ARevAEquipment::ARevAEquipment()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	Bounds = CreateDefaultSubobject<UBoxComponent>(TEXT("PhysicalBounds"));
	Bounds->SetupAttachment(RootComponent);
	Bounds->SetCollisionProfileName(TEXT("BlockAll"));
	Bounds->SetGenerateOverlapEvents(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Bark(TEXT("/Game/Prototype/Materials/MI_Bark"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Metal(TEXT("/Game/Prototype/Materials/MI_Steel"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Paint(TEXT("/Game/Prototype/Materials/MI_Teal"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Marker(TEXT("/Game/Prototype/Materials/MI_Gold"));
	Cube = Shape.Object; Wood = Bark.Object; Steel = Metal.Object; Teal = Paint.Object; Gold = Marker.Object;
}

FTransform ARevAEquipment::PlacementTransform(const reva::EquipmentPlan& Plan, const reva::ShellPlan& Shell)
{
	const auto Offset = reva::rotateQuarter({Plan.x,Plan.y}, Shell.quarterTurns);
	return FTransform(FRotator(0, ((Plan.quarterTurns+Shell.quarterTurns)%4)*90, 0),
		FVector(Shell.x+Offset.x, Shell.y+Offset.y, reva::ShellSlabCm));
}

void ARevAEquipment::Initialize(reva::EquipmentId Id, const reva::Equipment& Unit, const reva::ShellPlan& Shell)
{
	check(EquipmentId == 0);
	EquipmentId = Id;
	const auto* Spec = reva::equipmentSpec(Unit.plan.kind);
	check(Spec);
	SetPlacement(Unit, Shell);
	Bounds->SetBoxExtent(FVector(Spec->depth,Spec->width,Spec->height)/2);
	Bounds->SetRelativeLocation({0,0,Spec->height/2.0});
	for (const auto& Port : Spec->connections)
	{
		auto* Mount = NewObject<USceneComponent>(this, FName(UTF8_TO_TCHAR(Port.name)));
		AddInstanceComponent(Mount);
		Mount->SetupAttachment(RootComponent);
		Mount->SetRelativeLocationAndRotation(FVector(Port.position.x,Port.position.y,Port.z), FRotator(0,Port.quarterTurns*90,0));
		Mount->RegisterComponent();
		Connections.Add(Mount);
	}
	RebuildModel(false);
}

void ARevAEquipment::SetPlacement(const reva::Equipment& Unit, const reva::ShellPlan& Shell)
{
	Record = Unit;
	SetActorTransform(PlacementTransform(Unit.plan, Shell));
}

void ARevAEquipment::RebuildModel(bool bAlternate)
{
	for (const auto& Mesh : Model) Mesh->DestroyComponent();
	Model.Reset();
	const auto* Spec = reva::equipmentSpec(Record.plan.kind);
	if (!Spec) return;
	const double W=Spec->width, D=Spec->depth, H=Spec->height;
	const auto Part = [&](FVector Position, FVector Size, UMaterialInterface* Finish)
	{
		auto* Mesh = NewObject<UStaticMeshComponent>(this);
		AddInstanceComponent(Mesh);
		Mesh->SetupAttachment(RootComponent);
		Mesh->SetStaticMesh(Cube);
		Mesh->SetMaterial(0,Finish);
		Mesh->SetRelativeLocation(Position);
		Mesh->SetRelativeScale3D(Size/100);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetGenerateOverlapEvents(false);
		Mesh->RegisterComponent();
		Model.Add(Mesh);
	};
	UMaterialInterface* Finish = bAlternate ? Gold.Get() : Teal.Get();
	switch (Record.plan.kind)
	{
	case reva::EquipmentKind::Workbench:
		Part({0,0,H-6}, {D,W,12}, Wood);
		for (double X : {-1.0,1.0}) for (double Y : {-1.0,1.0})
			Part({X*(D/2-5),Y*(W/2-5),(H-12)/2}, {10,10,H-12}, Finish);
		Part({0,0,25},{D-8,W-8,8},Steel);
		break;
	case reva::EquipmentKind::HandPress:
		Part({0,0,9},{D,W,18},Steel);
		for (double Y : {-1.0,1.0}) Part({-15,Y*(W/2-9),H/2},{18,18,H-18},Finish);
		Part({-10,0,H-10},{D-12,W,20},Finish);
		Part({10,0,92},{18,18,36},Steel);
		Part({0,0,55},{55,W-20,10},Wood);
		break;
	case reva::EquipmentKind::StorageRack:
		for (double X : {-1.0,1.0}) for (double Y : {-1.0,1.0})
			Part({X*(D/2-4),Y*(W/2-4),H/2},{8,8,H},Finish);
		for (double Z : {12.0,H/2,H-5}) Part({0,0,Z},{D,W,10},Wood);
		break;
	default: break;
	}
	for (const auto& Port : Spec->connections)
		Part({static_cast<double>(Port.position.x),static_cast<double>(Port.position.y),static_cast<double>(Port.z)}, {8,8,8}, Gold);
}

ARevAEquipment* ARevAEquipment::FindTarget(const ACharacter& Player)
{
	ARevAEquipment* Best = nullptr;
	double BestDistance = 250;
	for (TActorIterator<ARevAEquipment> It(Player.GetWorld()); It; ++It)
	{
		const FVector Offset = It->GetActorLocation() - Player.GetActorLocation();
		const double Distance = Offset.Size2D();
		if (Distance > BestDistance || It->IsActorBeingDestroyed() ||
			Offset.GetSafeNormal2D().Dot(Player.GetActorForwardVector()) < 0.5) continue;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(RevAEquipmentTarget),false,&Player);
		Query.AddIgnoredActor(*It);
		if (Player.GetWorld()->LineTraceTestByChannel(Player.GetPawnViewLocation(),It->GetActorLocation()+FVector(0,0,50),ECC_Visibility,Query)) continue;
		if (Best && Distance == BestDistance && It->GetEquipmentId() >= Best->GetEquipmentId()) continue;
		Best = *It;
		BestDistance = Distance;
	}
	return Best;
}
