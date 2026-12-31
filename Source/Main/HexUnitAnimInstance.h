#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "HexUnitAnimInstance.generated.h"

class UAnimSequence;

// Animates a hex unit: blends between standing and walking.
// The animation graph is built in C++ (see the .cpp file), so there is no Animation Blueprint.
UCLASS(Transient)
class UHexUnitAnimInstance : public UAnimInstance
{
    GENERATED_BODY()

public:
    UHexUnitAnimInstance();

    virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;

private:
    friend struct FHexUnitAnimProxy;

    UPROPERTY()
    TObjectPtr<UAnimSequence> IdleAnimation;

    UPROPERTY()
    TObjectPtr<UAnimSequence> WalkAnimation;

    // Speed of the unit over the ground, in cm/s
    float Speed = 0.f;
};
