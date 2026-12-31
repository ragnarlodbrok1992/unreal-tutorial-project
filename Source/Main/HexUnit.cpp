#include "HexUnit.h"
#include "HexFloor.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

static constexpr float StepTime = 0.35f;  // seconds per tile
static constexpr double HopHeight = 40;   // cm, high enough to clear the edge of a tile one level up

AHexUnit::AHexUnit()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

    // The cube is 1 m high with its pivot in the center, so raise it by half to stand on the tile
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    Mesh->SetupAttachment(RootComponent);
    Mesh->SetRelativeLocation(FVector(0, 0, 50));
    Mesh->SetStaticMesh(CubeMesh.Object);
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
    Location.Z += FMath::Sin(StepAlpha * UE_PI) * HopHeight;
    SetActorLocationAndRotation(Location, FQuat::Slerp(StepStart.GetRotation(), StepEnd.GetRotation(), StepAlpha));

    if (StepAlpha >= 1.f)
    {
        StartNextStep();
    }
}
