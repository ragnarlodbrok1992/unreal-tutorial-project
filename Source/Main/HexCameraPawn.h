#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "HexCameraPawn.generated.h"

class UInputAction;
class UInputMappingContext;
class USpringArmComponent;
struct FInputActionValue;

// Overhead camera. The pawn is the point on the floor that the camera looks at.
UCLASS()
class AHexCameraPawn : public APawn
{
    GENERATED_BODY()

public:
    AHexCameraPawn();

    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
    void Move(const FInputActionValue& Value);
    void Rotate(const FInputActionValue& Value);
    void Zoom(const FInputActionValue& Value);

    UPROPERTY()
    TObjectPtr<USpringArmComponent> Arm;

    UPROPERTY(Transient)
    TObjectPtr<UInputMappingContext> InputContext;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> MoveAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> RotateAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> ZoomAction;
};
