#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HexCoord.h"
#include "HexFloor.generated.h"

class AHexUnit;
class UInstancedStaticMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;

struct FHexTile
{
    int32 Height = 0; // in levels, see AHexFloor::LevelHeight
    bool bWalkable = true;
    TWeakObjectPtr<AHexUnit> Unit; // unit standing here, if any
};

// Hexagonal floor. The Tiles map is the source of truth, the meshes are drawn from it.
UCLASS()
class AHexFloor : public AActor
{
    GENERATED_BODY()

public:
    AHexFloor();

    virtual void OnConstruction(const FTransform& Transform) override;

    // Returns nullptr when there is no tile at the coordinate
    const FHexTile* FindTile(const FHexCoord& Coord) const { return Tiles.Find(Coord); }

    // World position of the center of the tile's top surface
    FVector GetTileTop(const FHexCoord& Coord) const;

    // Coordinate under a world position. The floor may not have a tile there.
    FHexCoord WorldToHex(const FVector& WorldPosition) const;

    // Tile that was hit by a trace. For an actor standing on the floor, this is the tile below it.
    TOptional<FHexCoord> FindTileFromHit(const FHitResult& Hit) const;

    // Marks which unit stands on a tile, or nullptr when it leaves
    void SetUnit(const FHexCoord& Coord, AHexUnit* Unit);

    // Movement rules: whether a unit can go from a tile to the one next to it
    bool CanStep(const FHexCoord& From, const FHexCoord& To) const;

    // Shortest way between two tiles, without the start tile. Empty when there is none.
    TArray<FHexCoord> FindPath(const FHexCoord& Start, const FHexCoord& Goal) const;

    // Shows a marker on every tile of the path
    void SetShownPath(const TArray<FHexCoord>& Path);

    // Highlight a tile, or pass an unset value to remove the highlight
    void SetHoveredTile(const TOptional<FHexCoord>& Coord) { MoveMarker(HoverMarker, Coord); }
    void SetSelectedTile(const TOptional<FHexCoord>& Coord) { MoveMarker(SelectionMarker, Coord); }

protected:
    // Number of tile rings around the center tile
    UPROPERTY(EditAnywhere, Category = "Hex Floor", meta = (ClampMin = 0))
    int32 GridRadius = 10;

    // Distance between two opposite flat sides, in cm
    UPROPERTY(EditAnywhere, Category = "Hex Floor", meta = (ClampMin = 10))
    double TileWidth = 150;

    // Visible gap between neighbouring tiles, in cm
    UPROPERTY(EditAnywhere, Category = "Hex Floor", meta = (ClampMin = 0))
    double TileGap = 4;

    // Height difference between two levels, in cm
    UPROPERTY(EditAnywhere, Category = "Hex Floor", meta = (ClampMin = 1))
    double LevelHeight = 25;

    // Tile heights go from 0 to this level
    UPROPERTY(EditAnywhere, Category = "Hex Floor", meta = (ClampMin = 0))
    int32 MaxLevel = 4;

    // The same seed always gives the same heights
    UPROPERTY(EditAnywhere, Category = "Hex Floor")
    int32 Seed = 1;

private:
    double GetCornerRadius() const { return TileWidth / UE_DOUBLE_SQRT_3; }

    void GenerateTiles();
    void BuildTileMesh();
    void DrawTiles();
    void MoveMarker(UStaticMeshComponent* Marker, const TOptional<FHexCoord>& Coord);

    TMap<FHexCoord, FHexTile> Tiles;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMesh> TileMesh;

    // One component per tile color
    UPROPERTY()
    TArray<TObjectPtr<UInstancedStaticMeshComponent>> TileComponents;

    // Coordinate of every instance, in the same order as TileComponents
    TArray<TArray<FHexCoord>> InstanceCoords;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> HoverMarker;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> SelectionMarker;

    UPROPERTY()
    TObjectPtr<UInstancedStaticMeshComponent> PathMarkers;
};
