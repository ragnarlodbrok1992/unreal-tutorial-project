#include "HexUnit.h"
#include "HexFloor.h"
#include "HexUnitAnimInstance.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "UObject/ConstructorHelpers.h"

static constexpr float StepTime = 0.75f; // seconds per tile
static constexpr float TurnTime = 0.25f; // seconds to turn to the next tile, while already walking

// Size of the character, for clicking on it (cm)
static constexpr float ClickRadius = 30.f;
static constexpr float ClickHalfHeight = 88.f;

AHexUnit::AHexUnit()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

    static ConstructorHelpers::FObjectFinder<USkeletalMesh> CharacterMesh(TEXT("/Game/Character/SK_Character.SK_Character"));
    auto* Mesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Mesh"));
    Mesh->SetupAttachment(RootComponent);
    Mesh->SetSkeletalMesh(CharacterMesh.Object);
    Mesh->SetAnimInstanceClass(UHexUnitAnimInstance::StaticClass());
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    // The mesh has no collision of its own. Like the tiles, this only reacts to the cursor trace.
    auto* ClickArea = CreateDefaultSubobject<UCapsuleComponent>(TEXT("ClickArea"));
    ClickArea->SetupAttachment(RootComponent);
    ClickArea->SetRelativeLocation(FVector(0, 0, ClickHalfHeight));
    ClickArea->InitCapsuleSize(ClickRadius, ClickHalfHeight);
    ClickArea->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    ClickArea->SetCollisionResponseToAllChannels(ECR_Ignore);
    ClickArea->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

void AHexUnit::PlaceOn(AHexFloor* InFloor, const FHexCoord& Coord)
{
    Floor = InFloor;
    Tile = Coord;
    Floor->SetUnit(Tile, this);
    SetActorLocation(Floor->GetTileTop(Tile));
}

bool AHexUnit::MoveTo(const FHexCoord& Goal)
{
    TArray<FHexCoord> NewPath = Floor->FindPath(Tile, Goal);
    if (NewPath.IsEmpty() && Goal != Tile)
    {
        return false;
    }

    // A step that already started is finished first. The new path begins where it ends.
    Path = MoveTemp(NewPath);
    if (!bStepping)
    {
        StartNextStep();
    }
    return true;
}

float AHexUnit::GetSpeed() const
{
    return bStepping ? FVector::Dist2D(StepStart.GetLocation(), StepEnd.GetLocation()) / StepTime : 0.f;
}

void AHexUnit::StartNextStep()
{
    bStepping = false;
    if (Path.IsEmpty())
    {
        return;
    }

    // Another unit may have moved into the way since the path was found
    const FHexCoord Next = Path[0];
    if (!Floor->CanStep(Tile, Next))
    {
        Path.Reset();
        return;
    }
    Path.RemoveAt(0);

    Floor->SetUnit(Tile, nullptr);
    Floor->SetUnit(Next, this);
    Tile = Next;

    const FVector Target = Floor->GetTileTop(Tile);
    const double Yaw = (Target - GetActorLocation()).Rotation().Yaw;
    StepStart = GetActorTransform();
    StepEnd = FTransform(FRotator(0, Yaw, 0), Target);
    StepAlpha = 0.f;
    bStepping = true;
}

void AHexUnit::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!bStepping)
    {
        return;
    }

    StepAlpha = FMath::Min(StepAlpha + DeltaTime / StepTime, 1.f);
    FVector Location = FMath::Lerp(StepStart.GetLocation(), StepEnd.GetLocation(), StepAlpha);

    // The edge between the tiles is halfway. Climb before it and go down after it, so the feet don't cut through it.
    const double StartZ = StepStart.GetLocation().Z;
    const double EndZ = StepEnd.GetLocation().Z;
    const float ClimbStart = EndZ > StartZ ? 0.1f : 0.5f;
    Location.Z = FMath::Lerp(StartZ, EndZ, FMath::SmoothStep(ClimbStart, ClimbStart + 0.4f, StepAlpha));

    const float TurnAlpha = FMath::Min(StepAlpha * StepTime / TurnTime, 1.f);
    SetActorLocationAndRotation(Location, FQuat::Slerp(StepStart.GetRotation(), StepEnd.GetRotation(), TurnAlpha));

    if (StepAlpha >= 1.f)
    {
        StartNextStep();
    }
}
