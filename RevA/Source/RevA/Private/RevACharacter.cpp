#include "RevACharacter.h"

#include "RevAHUD.h"
#include "RevAPickup.h"
#include "RevAEquipment.h"
#include "RevASimulationSubsystem.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(RevACharacter)

namespace
{
	constexpr float WalkSpeed = 425.0f;
	constexpr float FollowDistance = 355.0f;
	const FVector ShoulderOffset(0, 54, 32);
}

ARevAGameMode::ARevAGameMode()
{
	DefaultPawnClass = ARevACharacter::StaticClass();
	HUDClass = ARevAHUD::StaticClass();
}

void ARevAGameMode::StartPlay()
{
	// Supplemental construction stock on the existing raised landing, outside the opening route.
	if (UWorld::RemovePIEPrefix(GetWorld()->GetMapName()) == TEXT("TestYard"))
	{
		GetWorld()->SpawnActor<ARevAWoodStack>(ARevAWoodStack::StaticClass(), FVector(100,-780,100), FRotator::ZeroRotator);
	}
	Super::StartPlay();
}

void ARevAGameMode::FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation)
{
	Super::FinishRestartPlayer(NewPlayer, FRotator(-13, StartRotation.Yaw, 0));
}

ARevACharacter::ARevACharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(36.0f, 90.0f);
	bUseControllerRotationYaw = true;
	auto* Movement = GetCharacterMovement();
	Movement->MaxWalkSpeed = WalkSpeed;
	Movement->MaxStepHeight = 35.0f;
	Movement->JumpZVelocity = 450.0f;
	Movement->AirControl = 0.3f;

	Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	Boom->SetupAttachment(RootComponent);
	Boom->SetRelativeLocation(FVector(0, 0, 68));
	Boom->TargetArmLength = FollowDistance;
	Boom->SocketOffset = ShoulderOffset;
	Boom->bUsePawnControlRotation = true;
	Boom->bDoCollisionTest = true;
	auto* Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("View"));
	Camera->SetupAttachment(Boom, USpringArmComponent::SocketName);

	// All dimensions in cm. Only the capsule participates in collision.
	Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Ink(TEXT("/Game/Prototype/Materials/MI_Ink"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Teal(TEXT("/Game/Prototype/Materials/MI_Teal"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Gold(TEXT("/Game/Prototype/Materials/MI_Gold"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Chalk(TEXT("/Game/Prototype/Materials/MI_Chalk"));
	auto Part = [this](FName Name, USceneComponent* Parent, FVector Position, FVector Size,
		UMaterialInterface* Material, bool bRound = false)
	{
		auto* Piece = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Piece->SetupAttachment(Parent);
		Piece->SetRelativeLocation(Position);
		Piece->SetRelativeScale3D(Size / 100.0);
		Piece->SetStaticMesh(bRound ? Sphere.Object : Cube.Object);
		Piece->SetMaterial(0, Material);
		Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Piece->SetGenerateOverlapEvents(false);
	};
	Part(TEXT("Jacket"), Body, {0,0,16}, {30,40,62}, Teal.Object);
	Part(TEXT("Belt"), Body, {0,0,-10}, {32,42,8}, Ink.Object);
	Part(TEXT("Pack"), Body, {-19,0,19}, {14,32,40}, Ink.Object);
	Part(TEXT("PackFlap"), Body, {-26,0,27}, {4,28,15}, Gold.Object);
	Part(TEXT("PackStripe"), Body, {-27,0,12}, {3,20,4}, Chalk.Object);
	Part(TEXT("Collar"), Body, {0,0,46}, {31,37,16}, Ink.Object, true);
	Part(TEXT("Helmet"), Body, {0,0,67}, {42,40,43}, Gold.Object, true);
	Part(TEXT("Visor"), Body, {10,0,66}, {30,39,25}, Ink.Object, true);
	Part(TEXT("Brim"), Body, {4,0,76}, {47,45,5}, Gold.Object, true);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const float Sign = Side == 0 ? -1.0f : 1.0f;
		auto Name = [Side](const TCHAR* Base) { return FName(Base, Side + 1); };
		Arms[Side] = CreateDefaultSubobject<USceneComponent>(Name(TEXT("Shoulder")));
		Arms[Side]->SetupAttachment(Body);
		Arms[Side]->SetRelativeLocation({0,Sign*26,36});
		Part(Name(TEXT("Sleeve")), Arms[Side], {0,0,-21}, {16,13,54}, Teal.Object);
		Part(Name(TEXT("Band")), Arms[Side], {0,0,-13}, {17,14,7}, Chalk.Object);
		Part(Name(TEXT("Glove")), Arms[Side], {0,0,-51}, {19,16,22}, Ink.Object, true);
		Legs[Side] = CreateDefaultSubobject<USceneComponent>(Name(TEXT("Hip")));
		Legs[Side]->SetupAttachment(Body);
		Legs[Side]->SetRelativeLocation({0,Sign*11,-12});
		Part(Name(TEXT("Leg")), Legs[Side], {0,0,-32}, {20,19,66}, Ink.Object);
		Part(Name(TEXT("Cuff")), Legs[Side], {0,0,-55}, {21,20,6}, Teal.Object);
		Part(Name(TEXT("Boot")), Legs[Side], {5,0,-69}, {30,20,16}, Ink.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Bark(TEXT("/Game/Prototype/Materials/MI_Bark"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Stone(TEXT("/Game/Prototype/Materials/MI_Steel"));
	Axe = CreateDefaultSubobject<USceneComponent>(TEXT("Axe"));
	Axe->SetupAttachment(Arms[1]);
	Axe->SetRelativeLocationAndRotation({0,0,-51}, FRotator(-59, 31, 0));
	Part(TEXT("Handle"), Axe, {0,0,13}, {5,5,60}, Bark.Object);
	Part(TEXT("AxeHead"), Axe, {0,5,36}, {10,26,13}, Stone.Object, true);
	Part(TEXT("Edge"), Axe, {0,14,36}, {6,11,19}, Stone.Object, true);
	for (int32 Wrap = 0; Wrap < 3; ++Wrap)
	{
		Part(FName(TEXT("Lashing"), Wrap+1), Axe, {0,0,32.0+4*Wrap}, {11,7,2}, Gold.Object);
	}
}

void ARevACharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const auto* Host = GetWorld()->GetSubsystem<URevASimulationSubsystem>();
	const bool bEquipped = Host && Host->GetSimulation().axeEquipped();
	const float Speed = GetVelocity().Size2D();
	Stride = FMath::Fmod(Stride + Speed * DeltaSeconds * 0.038f, 2.0f * PI);
	const float Angle = GetCharacterMovement()->IsFalling() ? 18.0f :
		FMath::Sin(Stride) * FMath::Min(Speed * 0.06f, 35.0f);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const float Swing = Side == 0 ? Angle : -Angle;
		Arms[Side]->SetRelativeRotation(FRotator(Side == 1 && bEquipped ? 32.f - Swing * 0.4f : -Swing, 0, 0));
		Legs[Side]->SetRelativeRotation(FRotator(Swing, 0, 0));
	}
	const bool bVisible = Boom->TargetArmLength > 0.0f &&
		FVector::DistSquared(Boom->GetSocketLocation(USpringArmComponent::SocketName), Boom->GetComponentLocation()) > 150.0 * 150.0;
	if (Body->IsVisible() != bVisible)
	{
		Body->SetVisibility(bVisible, true);
	}
	if (Axe->IsVisible() != (bVisible && bEquipped))
	{
		Axe->SetVisibility(bVisible && bEquipped, true);
	}
	UpdateShellPreview();
	UpdateEquipmentPreview();
}

void ARevACharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
	Super::SetupPlayerInputComponent(Input);
	UEnhancedInputComponent* Bindings = CastChecked<UEnhancedInputComponent>(Input);
	Controls = NewObject<UInputMappingContext>(this);
	auto Action = [this](FKey Key, EInputActionValueType Type = EInputActionValueType::Boolean)
	{
		auto* Result = NewObject<UInputAction>(Controls);
		Result->ValueType = Type;
		Controls->MapKey(Result, Key);
		return Result;
	};
	auto Axis = [&](FKey Positive, FKey Negative)
	{
		auto* Result = Action(Positive, EInputActionValueType::Axis1D);
		Result->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;
		Controls->MapKey(Result, Negative).Modifiers.Add(NewObject<UInputModifierNegate>(Controls));
		return Result;
	};
	Bindings->BindAction(Axis(EKeys::W, EKeys::S), ETriggerEvent::Triggered, this, &ARevACharacter::MoveForward);
	Bindings->BindAction(Axis(EKeys::D, EKeys::A), ETriggerEvent::Triggered, this, &ARevACharacter::Strafe);
	Bindings->BindAction(Action(EKeys::MouseX, EInputActionValueType::Axis1D), ETriggerEvent::Triggered, this, &ARevACharacter::Turn);
	Bindings->BindAction(Action(EKeys::MouseY, EInputActionValueType::Axis1D), ETriggerEvent::Triggered, this, &ARevACharacter::Look);
	auto* JumpAction = Action(EKeys::SpaceBar);
	Bindings->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
	Bindings->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	auto* RunAction = Action(EKeys::LeftShift);
	Bindings->BindAction(RunAction, ETriggerEvent::Started, this, &ARevACharacter::Sprint);
	Bindings->BindAction(RunAction, ETriggerEvent::Completed, this, &ARevACharacter::Sprint);
	Bindings->BindAction(Action(EKeys::V), ETriggerEvent::Started, this, &ARevACharacter::ToggleView);
	Bindings->BindAction(Action(EKeys::E), ETriggerEvent::Started, this, &ARevACharacter::Gather);
	Bindings->BindAction(Action(EKeys::C), ETriggerEvent::Started, this, &ARevACharacter::ToggleRecipe);
	Bindings->BindAction(Action(EKeys::F), ETriggerEvent::Started, this, &ARevACharacter::CraftAxe);
	Bindings->BindAction(Action(EKeys::One), ETriggerEvent::Started, this, &ARevACharacter::ToggleAxe);
	Bindings->BindAction(Action(EKeys::K), ETriggerEvent::Started, this, &ARevACharacter::SaveGame);
	Bindings->BindAction(Action(EKeys::L), ETriggerEvent::Started, this, &ARevACharacter::LoadGame);
	Bindings->BindAction(Action(EKeys::B), ETriggerEvent::Started, this, &ARevACharacter::ToggleBuild);
	Bindings->BindAction(Action(EKeys::R), ETriggerEvent::Started, this, &ARevACharacter::RotateShell);
	Bindings->BindAction(Action(EKeys::X), ETriggerEvent::Started, this, &ARevACharacter::CycleWidth);
	Bindings->BindAction(Action(EKeys::Y), ETriggerEvent::Started, this, &ARevACharacter::CycleDepth);
	Bindings->BindAction(Action(EKeys::H), ETriggerEvent::Started, this, &ARevACharacter::CycleHeight);
	Bindings->BindAction(Action(EKeys::G), ETriggerEvent::Started, this, &ARevACharacter::PlaceShell);
	Bindings->BindAction(Action(EKeys::N), ETriggerEvent::Started, this, &ARevACharacter::ToggleEquipment);
	Bindings->BindAction(Action(EKeys::T), ETriggerEvent::Started, this, &ARevACharacter::CycleEquipment);
	Bindings->BindAction(Action(EKeys::M), ETriggerEvent::Started, this, &ARevACharacter::SelectEquipmentToMove);
	Bindings->BindAction(Action(EKeys::U), ETriggerEvent::Started, this, &ARevACharacter::RecoverEquipment);
#if !UE_BUILD_SHIPPING
	Bindings->BindAction(Action(EKeys::J), ETriggerEvent::Started, this, &ARevACharacter::ToggleConstructionDebug);
#endif
}

void ARevACharacter::PawnClientRestart()
{
	RemoveControls();
	Super::PawnClientRestart();
	if (auto* Player = Cast<APlayerController>(GetController()))
	{
		if (auto* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player->GetLocalPlayer()))
		{
			Input->AddMappingContext(Controls, 0);
		}
	}
}

void ARevACharacter::RemoveControls()
{
	if (auto* Player = Cast<APlayerController>(GetController()); Player && Controls)
	{
		if (auto* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player->GetLocalPlayer()))
		{
			Input->RemoveMappingContext(Controls);
		}
	}
}

void ARevACharacter::UnPossessed()
{
	RemoveControls();
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	Super::UnPossessed();
}

void ARevACharacter::EndPlay(const EEndPlayReason::Type Reason)
{
	RemoveControls();
	Super::EndPlay(Reason);
}

void ARevACharacter::MoveForward(const FInputActionValue& Value)
{
	AddMovementInput(GetActorForwardVector(), Value.Get<float>());
}

void ARevACharacter::Strafe(const FInputActionValue& Value)
{
	AddMovementInput(GetActorRightVector(), Value.Get<float>());
}

void ARevACharacter::Turn(const FInputActionValue& Value)
{
	AddControllerYawInput(Value.Get<float>());
}

void ARevACharacter::Look(const FInputActionValue& Value)
{
	AddControllerPitchInput(Value.Get<float>());
}

void ARevACharacter::Sprint(const FInputActionValue& Value)
{
	GetCharacterMovement()->MaxWalkSpeed = Value.Get<bool>() ? 680.0f : WalkSpeed;
}

void ARevACharacter::ToggleView()
{
	Boom->TargetArmLength = Boom->TargetArmLength > 0.0f ? 0.0f : FollowDistance;
	Boom->SocketOffset = Boom->TargetArmLength > 0.0f ? ShoulderOffset : FVector::ZeroVector;
}

void ARevACharacter::Gather()
{
	const auto Target = ARevAPickup::FindTarget(*this);
	if (!Target || !Target->InReach())
	{
		return;
	}
	auto* Host = GetWorld()->GetSubsystem<URevASimulationSubsystem>();
	const auto Result = Host->Gather(Target->Id);
	if (const auto* Player = Cast<APlayerController>(Controller))
	{
		if (auto* HUD = Cast<ARevAHUD>(Player->GetHUD()))
		{
			HUD->ShowGatherResult(Result, Target->Stack);
		}
	}
}

void ARevACharacter::ToggleRecipe()
{
	const auto* Host = GetWorld()->GetSubsystem<URevASimulationSubsystem>();
	if (Host && !Host->GetSimulation().craft())
	{
		bRecipeOpen = !bRecipeOpen;
		bBuildOpen = false;
		CloseEquipment();
	}
}

void ARevACharacter::CraftAxe()
{
	auto* Host = GetWorld()->GetSubsystem<URevASimulationSubsystem>();
	if (!Host || !bRecipeOpen) return;
	const auto Result = Host->StartCraft(Host->GetAxeRecipe());
	if (Result.status == reva::CraftStatus::Started) bRecipeOpen = false;
	if (const auto* Player = Cast<APlayerController>(Controller))
	{
		if (auto* HUD = Cast<ARevAHUD>(Player->GetHUD())) HUD->ShowCraftResult(Result);
	}
}

void ARevACharacter::ToggleAxe()
{
	auto* Host = GetWorld()->GetSubsystem<URevASimulationSubsystem>();
	if (!Host) return;
	const bool bEquip = !Host->GetSimulation().axeEquipped();
	const bool bSuccess = Host->SetAxeEquipped(bEquip);
	if (const auto* Player = Cast<APlayerController>(Controller))
	{
		if (auto* HUD = Cast<ARevAHUD>(Player->GetHUD()))
		{
			if (!bSuccess) HUD->ShowFeedback(TEXT("Craft an axe first"));
			else HUD->ShowFeedback(bEquip ? TEXT("Axe equipped") : TEXT("Axe stowed"));
		}
	}
}

void ARevACharacter::SaveGame()
{
	auto* Host = GetWorld()->GetSubsystem<URevASimulationSubsystem>();
	const auto* Player = Cast<APlayerController>(Controller);
	if (!Host || !Player) return;
	const auto Result = Host->SaveToDisk(Host->GetSavePath());
	if (auto* HUD = Cast<ARevAHUD>(Player->GetHUD()))
	{
		HUD->ShowFeedback(Result == ERevASaveResult::Saved ? TEXT("Game saved") : TEXT("Save failed"));
	}
}

void ARevACharacter::LoadGame()
{
	auto* Host = GetWorld()->GetSubsystem<URevASimulationSubsystem>();
	const auto* Player = Cast<APlayerController>(Controller);
	if (!Host || !Player) return;
	const auto Result = Host->LoadFromDisk(Host->GetSavePath());
	const TCHAR* Message = TEXT("Invalid save");
	switch (Result)
	{
	case ERevASaveResult::Loaded: Message = TEXT("Game loaded"); bRecipeOpen = bBuildOpen = false; CloseEquipment(); break;
	case ERevASaveResult::Recovered: Message = TEXT("Backup loaded"); bRecipeOpen = bBuildOpen = false; CloseEquipment(); break;
	case ERevASaveResult::Missing: Message = TEXT("No saved game"); break;
	default: break;
	}
	if (auto* HUD = Cast<ARevAHUD>(Player->GetHUD())) HUD->ShowFeedback(Message);
}

void ARevACharacter::ToggleBuild()
{
	const auto* Host = GetWorld()->GetSubsystem<URevASimulationSubsystem>();
	if (Host && !Host->GetSimulation().craft())
	{
		bBuildOpen = !bBuildOpen;
		bRecipeOpen = false;
		CloseEquipment();
	}
}

void ARevACharacter::RotateShell()
{
	if (bBuildOpen) ShellDimensions.quarterTurns = (ShellDimensions.quarterTurns + 1) % 4;
	if (bEquipmentOpen) EquipmentRotation = (EquipmentRotation+1)%4;
}

void ARevACharacter::CycleWidth()
{
	if (bBuildOpen) ShellDimensions.width = ShellDimensions.width < 400 ? ShellDimensions.width + 100 : 200;
}

void ARevACharacter::CycleDepth()
{
	if (bBuildOpen) ShellDimensions.depth = ShellDimensions.depth < 400 ? ShellDimensions.depth + 100 : 200;
}

void ARevACharacter::CycleHeight()
{
	if (bBuildOpen) ShellDimensions.height = ShellDimensions.height == 200 ? 300 : 200;
}

reva::ShellPlan ARevACharacter::GetShellPlan() const
{
	auto Plan = ShellDimensions;
	const FVector Point = GetActorLocation() + GetActorForwardVector()*450;
	Plan.x = FMath::RoundToInt(Point.X/100)*100;
	Plan.y = FMath::RoundToInt(Point.Y/100)*100;
	return Plan;
}

void ARevACharacter::UpdateShellPreview()
{
	const auto* Host = GetWorld()->GetSubsystem<URevASimulationSubsystem>();
	if (!bBuildOpen || !Host || Host->GetSimulation().craft())
	{
		Preview.Reset();
		return;
	}
	const auto Plan = GetShellPlan();
	const auto Status = Host->CheckShell(Plan);
	Preview = FRevAShellPreview{Plan, Status};
	const FColor Color = Status == reva::PlacementStatus::Ready ? FColor(55,230,175) :
		(Status == reva::PlacementStatus::MissingWood ? FColor(255,180,30) : FColor(255,65,55));
	const FVector Base(Plan.x, Plan.y, 0);
	const FVector Half(reva::shellHalfX(Plan), reva::shellHalfY(Plan), Plan.height/2.0);
	DrawDebugBox(GetWorld(), Base + FVector(0,0,Half.Z), Half, Color, false, -1, 0, 3);
	DrawDebugBox(GetWorld(), Base + FVector(0,0,4), FVector(Half.X, Half.Y, 4), Color, false, -1, 0, 3);
	const FVector Entry = FRotator(0, Plan.quarterTurns*90, 0).Vector();
	DrawDebugDirectionalArrow(GetWorld(), Base + FVector(0,0,12), Base + FVector(0,0,12) + Entry*(Plan.depth/2.0+55),
		30, Color, false, -1, 0, 4);
	const FVector Right(-Entry.Y, Entry.X, 0);
	const FVector DoorBase = Base + Entry*(Plan.depth/2.0);
	const FVector DoorLeft = DoorBase - Right*(reva::ShellDoorCm/2.0) + FVector(0,0,reva::ShellSlabCm);
	const FVector DoorRight = DoorBase + Right*(reva::ShellDoorCm/2.0) + FVector(0,0,reva::ShellSlabCm);
	const FVector Rise(0,0,Plan.height-2*reva::ShellSlabCm);
	DrawDebugLine(GetWorld(), DoorLeft, DoorLeft+Rise, Color, false, -1, 0, 5);
	DrawDebugLine(GetWorld(), DoorRight, DoorRight+Rise, Color, false, -1, 0, 5);
	DrawDebugLine(GetWorld(), DoorLeft+Rise, DoorRight+Rise, Color, false, -1, 0, 5);
}

void ARevACharacter::PlaceShell()
{
	if (bEquipmentOpen) { ConfirmEquipment(); return; }
	auto* Host = GetWorld()->GetSubsystem<URevASimulationSubsystem>();
	if (!bBuildOpen || !Host || Host->GetSimulation().craft()) return;
	const auto Result = Host->PlaceShell(GetShellPlan());
	if (Result.status != reva::PlacementStatus::Placed) return; // The live preview explains rejection.
	bBuildOpen = false;
	const FString Message = FString::Printf(TEXT("Built shell %llu"), Result.id);
	if (const auto* Player = Cast<APlayerController>(Controller))
	{
		if (auto* HUD = Cast<ARevAHUD>(Player->GetHUD())) HUD->ShowFeedback(Message);
	}
}

void ARevACharacter::CloseEquipment()
{
	bEquipmentOpen = false;
	MovingEquipment = 0;
	EquipmentPreview.Reset();
}

void ARevACharacter::ToggleEquipment()
{
	const auto* Host = GetWorld()->GetSubsystem<URevASimulationSubsystem>();
	if (!Host || Host->GetSimulation().craft()) return;
	if (bEquipmentOpen) { CloseEquipment(); return; }
	bEquipmentOpen = true;
	bBuildOpen = bRecipeOpen = false;
}

void ARevACharacter::CycleEquipment()
{
	if (bEquipmentOpen && !MovingEquipment)
		EquipmentKind = static_cast<reva::EquipmentKind>((static_cast<uint8>(EquipmentKind)+1)%static_cast<uint8>(reva::EquipmentKind::Count));
}

void ARevACharacter::SelectEquipmentToMove()
{
	const auto* Host = GetWorld()->GetSubsystem<URevASimulationSubsystem>();
	if (!Host || Host->GetSimulation().craft()) return;
	if (const auto* Target = ARevAEquipment::FindTarget(*this))
	{
		MovingEquipment = Target->GetEquipmentId();
		EquipmentKind = Target->GetUnit().plan.kind;
		EquipmentRotation = Target->GetUnit().plan.quarterTurns;
		bEquipmentOpen = true;
		bBuildOpen = bRecipeOpen = false;
	}
}

void ARevACharacter::RecoverEquipment()
{
	auto* Host = GetWorld()->GetSubsystem<URevASimulationSubsystem>();
	if (!Host || MovingEquipment) return;
	const auto* Target = ARevAEquipment::FindTarget(*this);
	if (!Target) return;
	const auto Paid = Target->GetUnit().woodUsed;
	const auto Result = Host->RemoveEquipment(Target->GetEquipmentId());
	if (const auto* Player = Cast<APlayerController>(Controller))
	{
		if (auto* HUD = Cast<ARevAHUD>(Player->GetHUD()))
		{
			HUD->ShowFeedback(Result.status == reva::EquipmentStatus::Removed ? FString::Printf(TEXT("Recovered %lld wood"),Paid) : TEXT("Cannot recover equipment"));
		}
	}
}

void ARevACharacter::ToggleConstructionDebug()
{
	if (auto* Host = GetWorld()->GetSubsystem<URevASimulationSubsystem>()) Host->ToggleDebugConstruction();
}

reva::EquipmentPlan ARevACharacter::GetEquipmentPlan() const
{
	reva::EquipmentPlan Plan{0,EquipmentKind,0,0,EquipmentRotation};
	const auto* Host = GetWorld()->GetSubsystem<URevASimulationSubsystem>();
	if (!Host) return Plan;
	const FVector Target = GetActorLocation()+GetActorForwardVector()*150;
	for (const auto& [Id,Shell] : Host->GetSimulation().shells())
	{
		const auto& Base = Shell.plan;
		const auto Local = reva::rotateQuarter({FMath::RoundToInt(Target.X-Base.x),FMath::RoundToInt(Target.Y-Base.y)}, (4-Base.quarterTurns)%4);
		if (FMath::Abs(Local.x) > Base.depth/2 || FMath::Abs(Local.y) > Base.width/2) continue;
		Plan.building = Id;
		Plan.x = FMath::RoundToInt(static_cast<double>(Local.x)/reva::EquipmentGridCm)*reva::EquipmentGridCm;
		Plan.y = FMath::RoundToInt(static_cast<double>(Local.y)/reva::EquipmentGridCm)*reva::EquipmentGridCm;
		break;
	}
	return Plan;
}

void ARevACharacter::UpdateEquipmentPreview()
{
	const auto* Host = GetWorld()->GetSubsystem<URevASimulationSubsystem>();
	if (!bEquipmentOpen || !Host || Host->GetSimulation().craft()) { EquipmentPreview.Reset(); return; }
	const auto Plan = GetEquipmentPlan();
	const auto Status = Host->CheckEquipment(Plan,MovingEquipment);
	EquipmentPreview = FRevAEquipmentPreview{Plan,Status,MovingEquipment};
	if (!Plan.building) return;
	const auto& Shell = Host->GetSimulation().shells().at(Plan.building).plan;
	const auto* Spec = reva::equipmentSpec(Plan.kind);
	const auto Transform = ARevAEquipment::PlacementTransform(Plan,Shell);
	const FColor Color = Status == reva::EquipmentStatus::Ready ? FColor(55,230,175) :
		(Status == reva::EquipmentStatus::MissingWood ? FColor(255,180,30) : FColor(255,65,55));
	DrawDebugBox(GetWorld(),Transform.TransformPosition({0,0,Spec->height/2.0}), FVector(Spec->depth,Spec->width,Spec->height)/2,
		Transform.GetRotation(),Color,false,-1,0,3);
	const auto Service = reva::equipmentServiceArea(Plan);
	const FTransform ShellTransform(FRotator(0,Shell.quarterTurns*90,0),FVector(Shell.x,Shell.y,reva::ShellSlabCm));
	DrawDebugBox(GetWorld(),ShellTransform.TransformPosition({(Service.minX+Service.maxX)/2.0,(Service.minY+Service.maxY)/2.0,4}),
		FVector((Service.maxX-Service.minX)/2.0,(Service.maxY-Service.minY)/2.0,4),ShellTransform.GetRotation(),Color,false,-1,0,3);
	DrawDebugDirectionalArrow(GetWorld(), Transform.TransformPosition({0,0,10}),Transform.TransformPosition({Spec->depth/2.0+60,0,10}),
		20,Color,false,-1,0,3);
	for (const auto& Port : Spec->connections)
		DrawDebugSphere(GetWorld(),Transform.TransformPosition(FVector(Port.position.x,Port.position.y,Port.z)),6,8,FColor::Yellow,false,-1,0,2);
}

void ARevACharacter::ConfirmEquipment()
{
	auto* Host = GetWorld()->GetSubsystem<URevASimulationSubsystem>();
	if (!Host || Host->GetSimulation().craft()) return;
	const auto Plan = GetEquipmentPlan();
	const auto Result = MovingEquipment ? Host->MoveEquipment(MovingEquipment,Plan) : Host->PlaceEquipment(Plan);
	if (Result.status != reva::EquipmentStatus::Placed && Result.status != reva::EquipmentStatus::Moved) return;
	CloseEquipment();
	if (const auto* Player = Cast<APlayerController>(Controller))
	{
		if (auto* HUD = Cast<ARevAHUD>(Player->GetHUD())) HUD->ShowFeedback(FString::Printf(TEXT("%s #%llu"),
			Result.status == reva::EquipmentStatus::Moved ? TEXT("Moved unit") : TEXT("Installed unit"),Result.id));
	}
}
