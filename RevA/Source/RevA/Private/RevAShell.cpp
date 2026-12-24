#include "RevAShell.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(RevAShell)

ARevAShell::ARevAShell()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Walls(TEXT("/Game/Prototype/Materials/MI_Bark"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Boards(TEXT("/Game/Prototype/Materials/MI_Teal"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Slab(TEXT("/Game/Prototype/Materials/MI_Steel"));
	Cube = Shape.Object;
	WallFinish = Walls.Object;
	BoardFinish = Boards.Object;
	SlabFinish = Slab.Object;
}

void ARevAShell::Initialize(reva::BuildingId Id, const reva::Shell& Shell)
{
	check(BuildingId == 0);
	BuildingId = Id;
	Record = Shell;
	const auto& Plan = Record.plan;
	SetActorLocationAndRotation(FVector(Plan.x, Plan.y, 0), FRotator(0, Plan.quarterTurns * 90, 0));
	const double W = Plan.width, D = Plan.depth, H = Plan.height;
	constexpr double Slab = reva::ShellSlabCm, Wall = reva::ShellWallCm, Door = reva::ShellDoorCm;
	Parts.Add({{0, 0, Slab/2}, {D, W, Slab}, false});
	Parts.Add({{0, 0, H-Slab/2}, {D, W, Slab}, false});
	const double WallHeight = H-2*Slab;
	for (double Side : {-1.0, 1.0})
	{
		Parts.Add({{0, Side*(W-Wall)/2, H/2}, {D, Wall, WallHeight}, true});
		Parts.Add({{(D-Wall)/2, Side*(W+Door)/4, H/2}, {Wall, (W-Door)/2, WallHeight}, true});
	}
	Parts.Add({{(Wall-D)/2, 0, H/2}, {Wall, W, WallHeight}, true});

	// Approximate bounced daylight for this simple roofed model. No simulated electrical load.
	auto* Daylight = NewObject<UPointLightComponent>(this);
	AddInstanceComponent(Daylight);
	Daylight->SetupAttachment(RootComponent);
	Daylight->SetRelativeLocation({0,0,H-30});
	Daylight->SetIntensityUnits(ELightUnits::Lumens);
	Daylight->SetIntensity(350);
	Daylight->SetAttenuationRadius(FMath::Max(W,D));
	Daylight->SetLightColor(FLinearColor(0.87f,0.93f,1.0f));
	Daylight->SetCastShadows(false);
	Daylight->RegisterComponent();

	// Physical bounds remain stable when the mesh model changes.
	for (const FPart& Part : Parts)
	{
		auto* Box = NewObject<UBoxComponent>(this);
		AddInstanceComponent(Box);
		Box->SetupAttachment(RootComponent);
		Box->SetRelativeLocation(Part.Center);
		Box->SetBoxExtent(Part.Size/2);
		Box->SetCollisionProfileName(TEXT("BlockAll"));
		Box->SetGenerateOverlapEvents(false);
		Box->RegisterComponent();
	}
	RebuildModel(false);
}

void ARevAShell::RebuildModel(bool bBoardStyle)
{
	for (const auto& Mesh : Model) Mesh->DestroyComponent();
	Model.Reset();
	for (const FPart& Part : Parts)
	{
		const int32 Boards = bBoardStyle && Part.bWall ? 3 : 1;
		const double Height = Part.Size.Z/Boards;
		for (int32 Index = 0; Index < Boards; ++Index)
		{
			auto* Mesh = NewObject<UStaticMeshComponent>(this);
			AddInstanceComponent(Mesh);
			Mesh->SetupAttachment(RootComponent);
			Mesh->SetStaticMesh(Cube);
			Mesh->SetMaterial(0, Part.bWall ? (bBoardStyle ? BoardFinish : WallFinish) : SlabFinish);
			Mesh->SetRelativeLocation(Part.Center + FVector(0, 0, Height*(Index+0.5)-Part.Size.Z/2));
			Mesh->SetRelativeScale3D(FVector(Part.Size.X, Part.Size.Y, Height-(Boards > 1 ? 1.0 : 0.0))/100);
			Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Mesh->SetGenerateOverlapEvents(false);
			Mesh->RegisterComponent();
			Model.Add(Mesh);
		}
	}
}
