#include "HexCameraPawn.h"

#include "Camera/CameraComponent.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

static constexpr float CameraPitch = -50.f;
static constexpr float StartDistance = 1500.f; // cm from the camera to the floor
static constexpr float MinDistance = 500.f;
static constexpr float MaxDistance = 3500.f;
static constexpr float ZoomStep = 0.12f;      // part of the distance per mouse wheel step
static constexpr float RotateSpeed = 90.f;    // degrees per second

AHexCameraPawn::AHexCameraPawn()
{
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

    Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm"));
    Arm->SetupAttachment(RootComponent);
    Arm->SetRelativeRotation(FRotator(CameraPitch, 0, 0));
    Arm->TargetArmLength = StartDistance;
    Arm->bDoCollisionTest = false;

    auto* Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(Arm, USpringArmComponent::SocketName);
}

void AHexCameraPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    const auto CreateAction = [this](EInputActionValueType Type)
    {
        auto* Action = NewObject<UInputAction>(this);
        Action->ValueType = Type;
        return Action;
    };
    MoveAction = CreateAction(EInputActionValueType::Axis2D); // X is forward, Y is right
    RotateAction = CreateAction(EInputActionValueType::Axis1D);
    ZoomAction = CreateAction(EInputActionValueType::Axis1D);

    // A key only gives a positive X value. Swizzle turns X into Y, and Negate flips the sign.
    InputContext = NewObject<UInputMappingContext>(this);
    const auto MapKey = [this](UInputAction* Action, FKey Key, bool bSwizzle, bool bNegate)
    {
        FEnhancedActionKeyMapping& Mapping = InputContext->MapKey(Action, Key);
        if (bSwizzle)
        {
            Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(InputContext));
        }
        if (bNegate)
        {
            Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(InputContext));
        }
    };
    MapKey(MoveAction, EKeys::W, false, false);
    MapKey(MoveAction, EKeys::S, false, true);
    MapKey(MoveAction, EKeys::D, true, false);
    MapKey(MoveAction, EKeys::A, true, true);
    MapKey(RotateAction, EKeys::E, false, false);
    MapKey(RotateAction, EKeys::Q, false, true);
    MapKey(ZoomAction, EKeys::MouseWheelAxis, false, false);

    auto* Input = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);
    Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AHexCameraPawn::Move);
    Input->BindAction(RotateAction, ETriggerEvent::Triggered, this, &AHexCameraPawn::Rotate);
    Input->BindAction(ZoomAction, ETriggerEvent::Triggered, this, &AHexCameraPawn::Zoom);

    const auto* Player = CastChecked<APlayerController>(GetController());
    ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player->GetLocalPlayer())->AddMappingContext(InputContext, 0);
}

void AHexCameraPawn::Move(const FInputActionValue& Value)
{
    // Move faster when zoomed out, so it always looks the same speed
    const FVector2D Direction = Value.Get<FVector2D>().GetSafeNormal();
    const float Distance = Arm->TargetArmLength * GetWorld()->GetDeltaSeconds();
    AddActorLocalOffset(FVector(Direction * Distance, 0));
}

void AHexCameraPawn::Rotate(const FInputActionValue& Value)
{
    AddActorLocalRotation(FRotator(0, Value.Get<float>() * RotateSpeed * GetWorld()->GetDeltaSeconds(), 0));
}

void AHexCameraPawn::Zoom(const FInputActionValue& Value)
{
    const float Distance = Arm->TargetArmLength * (1.f - Value.Get<float>() * ZoomStep);
    Arm->TargetArmLength = FMath::Clamp(Distance, MinDistance, MaxDistance);
}
