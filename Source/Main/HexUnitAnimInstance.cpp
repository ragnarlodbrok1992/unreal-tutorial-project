#include "HexUnitAnimInstance.h"
#include "HexUnit.h"

#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNode_SequencePlayer.h"
#include "Animation/AnimSequence.h"
#include "AnimNodes/AnimNode_TwoWayBlend.h"
#include "UObject/ConstructorHelpers.h"

// Ground speed at which the feet don't slide, in cm/s. Art/Character/build_character.py prints it.
static constexpr float WalkAnimationSpeed = 156.f;
static constexpr float BlendTime = 0.2f; // seconds between standing and walking

// Holds the animation graph. Unreal can run it on another thread, so it must not read the unit directly.
struct FHexUnitAnimProxy : public FAnimInstanceProxy
{
    explicit FHexUnitAnimProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

protected:
    virtual void Initialize(UAnimInstance* Instance) override
    {
        const auto* UnitInstance = CastChecked<UHexUnitAnimInstance>(Instance);
        Idle.SetSequence(UnitInstance->IdleAnimation);
        Idle.SetLoopAnimation(true);
        Walk.SetSequence(UnitInstance->WalkAnimation);
        Walk.SetLoopAnimation(true);

        Blend.A.SetLinkNode(&Idle);
        Blend.B.SetLinkNode(&Walk);
        Blend.AlphaInputType = EAnimAlphaInputType::Bool;
        Blend.bAlphaBoolEnabled = false;
        Blend.AlphaBoolBlend.BlendInTime = BlendTime;
        Blend.AlphaBoolBlend.BlendOutTime = BlendTime;

        FAnimInstanceProxy::Initialize(Instance);
    }

    // Runs on the game thread before the graph, so this is the place to copy values into it
    virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override
    {
        FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);

        const float Speed = CastChecked<UHexUnitAnimInstance>(Instance)->Speed;
        Blend.bAlphaBoolEnabled = Speed > 0.f;
        if (Speed > 0.f)
        {
            // When the unit stops, the walk keeps its last rate while it blends out
            Walk.SetPlayRate(Speed / WalkAnimationSpeed);
        }
    }

    virtual FAnimNode_Base* GetCustomRootNode() override { return &Blend; }

    virtual void GetCustomNodes(TArray<FAnimNode_Base*>& OutNodes) override
    {
        OutNodes.Append({ &Blend, &Idle, &Walk });
    }

private:
    FAnimNode_SequencePlayer_Standalone Idle;
    FAnimNode_SequencePlayer_Standalone Walk;
    FAnimNode_TwoWayBlend Blend;
};

UHexUnitAnimInstance::UHexUnitAnimInstance()
{
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Idle(TEXT("/Game/Character/A_Character_Idle.A_Character_Idle"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Walk(TEXT("/Game/Character/A_Character_Walk.A_Character_Walk"));
    IdleAnimation = Idle.Object;
    WalkAnimation = Walk.Object;
}

void UHexUnitAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
    Super::NativeUpdateAnimation(DeltaSeconds);

    if (const auto* Unit = Cast<AHexUnit>(GetOwningActor()))
    {
        Speed = Unit->GetSpeed();
    }
}

FAnimInstanceProxy* UHexUnitAnimInstance::CreateAnimInstanceProxy()
{
    return new FHexUnitAnimProxy(this);
}
