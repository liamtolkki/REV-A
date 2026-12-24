#include "RevACharacter.h"

#include "RevAHUD.h"
#include "RevAPickup.h"
#include "RevASimulationSubsystem.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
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
}

void ARevACharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Speed = GetVelocity().Size2D();
	Stride = FMath::Fmod(Stride + Speed * DeltaSeconds * 0.038f, 2.0f * PI);
	const float Angle = GetCharacterMovement()->IsFalling() ? 18.0f :
		FMath::Sin(Stride) * FMath::Min(Speed * 0.06f, 35.0f);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const float Swing = Side == 0 ? Angle : -Angle;
		Arms[Side]->SetRelativeRotation(FRotator(-Swing, 0, 0));
		Legs[Side]->SetRelativeRotation(FRotator(Swing, 0, 0));
	}
	const bool bVisible = Boom->TargetArmLength > 0.0f &&
		FVector::DistSquared(Boom->GetSocketLocation(USpringArmComponent::SocketName), Boom->GetComponentLocation()) > 45.0 * 45.0;
	if (Body->IsVisible() != bVisible)
	{
		Body->SetVisibility(bVisible, true);
	}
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
