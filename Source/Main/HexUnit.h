#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HexCoord.h"
#include "HexUnit.generated.h"

class AHexFloor;

// A unit that stands on a tile and walks along the floor. Its location is the center of the tile's top surface.
UCLASS()
class AHexUnit : public AActor
{
    GENERATED_BODY()

public:
    AHexUnit();

    virtual void Tick(float DeltaTime) override;

    // Puts the unit on a tile without moving there. Call this once after spawning.
    void PlaceOn(AHexFloor* InFloor, const FHexCoord& Coord);

    // Walks to a tile. Returns false when there is no way to get there.
    bool MoveTo(const FHexCoord& Goal);

    // Tile the unit occupies. During a step, this is the tile it is stepping to.
    const FHexCoord& GetTile() const { return Tile; }

    bool IsMoving() const { return bStepping; }

    // Speed over the ground in cm/s, 0 when standing
    float GetSpeed() const;

    // Tiles that are still ahead, without the current one
    const TArray<FHexCoord>& GetPath() const { return Path; }

private:
    void StartNextStep();

    UPROPERTY(Transient)
    TObjectPtr<AHexFloor> Floor;

    FHexCoord Tile;
    TArray<FHexCoord> Path;

    // Current step, StepAlpha goes from 0 to 1
    bool bStepping = false;
    float StepAlpha = 0.f;
    FTransform StepStart;
    FTransform StepEnd;
};
