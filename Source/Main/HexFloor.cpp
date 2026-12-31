#include "HexFloor.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

DEFINE_LOG_CATEGORY_STATIC(LogHexFloor, Log, All);

// With three colors, touching tiles never share one
static const FLinearColor TileColors[] = {
    FLinearColor(0.10f, 0.16f, 0.20f), // slate
    FLinearColor(0.16f, 0.24f, 0.16f), // moss
    FLinearColor(0.32f, 0.27f, 0.18f), // sand
};

// Size of one texture repeat, in cm
static constexpr float UVSize = 100.f;

// Thickness of a tile at level 0, in cm
static constexpr double BaseThickness = 25;

static int32 GetColorIndex(const FHexCoord& Coord)
{
    const int32 Remainder = (Coord.Q - Coord.R) % 3;
    return Remainder < 0 ? Remainder + 3 : Remainder;
}

// Adds a flat convex face. Points go counterclockwise around the normal: Cross(P1 - P0, P2 - P0) points along it.
static void AddFace(FMeshDescription& Mesh, FPolygonGroupID Group, TConstArrayView<FVector3f> Points, const FVector3f& Normal)
{
    FStaticMeshAttributes Attributes(Mesh);
    auto Positions = Attributes.GetVertexPositions();
    auto Normals = Attributes.GetVertexInstanceNormals();
    auto Tangents = Attributes.GetVertexInstanceTangents();
    auto BinormalSigns = Attributes.GetVertexInstanceBinormalSigns();
    auto Colors = Attributes.GetVertexInstanceColors();
    auto UVs = Attributes.GetVertexInstanceUVs();

    const FVector3f Tangent = (Points[1] - Points[0]).GetSafeNormal();
    const FVector3f Binormal = FVector3f::CrossProduct(Normal, Tangent);

    // Faces do not share vertices, which keeps the edges sharp
    TArray<FVertexInstanceID> Corners;
    for (const FVector3f& Point : Points)
    {
        const FVertexID Vertex = Mesh.CreateVertex();
        Positions[Vertex] = Point;

        const FVertexInstanceID Corner = Mesh.CreateVertexInstance(Vertex);
        Normals[Corner] = Normal;
        Tangents[Corner] = Tangent;
        BinormalSigns[Corner] = 1.f;
        Colors[Corner] = FVector4f(1.f, 1.f, 1.f, 1.f);
        const FVector3f Offset = Point - Points[0];
        UVs.Set(Corner, 0, FVector2f(FVector3f::DotProduct(Offset, Tangent), FVector3f::DotProduct(Offset, Binormal)) / UVSize);
        Corners.Add(Corner);
    }

    // Unreal draws the side where the triangle is clockwise, so swap the last two
    for (int32 i = 1; i + 1 < Corners.Num(); ++i)
    {
        Mesh.CreateTriangle(Group, {Corners[0], Corners[i + 1], Corners[i]});
    }
}

AHexFloor::AHexFloor()
{
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

    for (int32 i = 0; i < UE_ARRAY_COUNT(TileColors); ++i)
    {
        auto* Component = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*FString::Printf(TEXT("Tiles%d"), i));
        Component->SetupAttachment(RootComponent);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        TileComponents.Add(Component);
    }
}

void AHexFloor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);

    GenerateTiles();
    BuildTileMesh();
    DrawTiles();
}

FVector AHexFloor::GetTileTop(const FHexCoord& Coord) const
{
    const FHexTile* Tile = FindTile(Coord);
    const double Z = Tile ? Tile->Height * LevelHeight : 0.0;
    return GetActorTransform().TransformPosition(FVector(Coord.ToPosition(GetCornerRadius()), Z));
}

FHexCoord AHexFloor::WorldToHex(const FVector& WorldPosition) const
{
    const FVector Local = GetActorTransform().InverseTransformPosition(WorldPosition);
    return FHexCoord::FromPosition(FVector2D(Local), GetCornerRadius());
}

void AHexFloor::GenerateTiles()
{
    Tiles.Reset();

    // Smooth noise gives hills with mostly small steps, so units can walk between tiles
    FRandomStream Random(Seed);
    const FVector2D NoiseOffset(Random.FRandRange(0.f, 200.f), Random.FRandRange(0.f, 200.f));
    constexpr double NoiseScale = 0.17;

    for (int32 Q = -GridRadius; Q <= GridRadius; ++Q)
    {
        const int32 MinR = FMath::Max(-GridRadius, -Q - GridRadius);
        const int32 MaxR = FMath::Min(GridRadius, -Q + GridRadius);
        for (int32 R = MinR; R <= MaxR; ++R)
        {
            const FHexCoord Coord(Q, R);
            const float Noise = FMath::PerlinNoise2D(NoiseOffset + Coord.ToPosition(1.0) * NoiseScale);

            FHexTile Tile;
            Tile.Height = FMath::Clamp(FMath::RoundToInt32((Noise + 0.5f) * MaxLevel), 0, MaxLevel);
            Tiles.Add(Coord, Tile);
        }
    }
}

void AHexFloor::BuildTileMesh()
{
    // The top is at Z = 0 and the bottom at Z = -1, so an instance's Z scale is its thickness in cm
    const double CornerRadius = GetCornerRadius() - TileGap / UE_DOUBLE_SQRT_3;
    TArray<FVector3f> Top;
    TArray<FVector3f> Bottom;
    for (int32 i = 0; i < 6; ++i)
    {
        const double Angle = FMath::DegreesToRadians(30.0 + 60.0 * i);
        const FVector3f Corner(CornerRadius * FMath::Cos(Angle), CornerRadius * FMath::Sin(Angle), 0.0);
        Top.Add(Corner);
        Bottom.Insert(Corner - FVector3f::UpVector, 0); // reversed, because it faces down
    }

    FMeshDescription Mesh;
    FStaticMeshAttributes Attributes(Mesh);
    Attributes.Register();

    const FName SlotName = TEXT("Tile");
    const FPolygonGroupID Group = Mesh.CreatePolygonGroup();
    Attributes.GetPolygonGroupMaterialSlotNames()[Group] = SlotName;

    AddFace(Mesh, Group, Top, FVector3f::UpVector);
    AddFace(Mesh, Group, Bottom, FVector3f::DownVector);
    for (int32 i = 0; i < 6; ++i)
    {
        const FVector3f A = Top[i];
        const FVector3f B = Top[(i + 1) % 6];
        AddFace(Mesh, Group, {A - FVector3f::UpVector, B - FVector3f::UpVector, B, A}, (A + B).GetSafeNormal());
    }

    // Packaged games only support the fast build
    UStaticMesh::FBuildMeshDescriptionsParams Params;
    Params.bFastBuild = true;
    Params.bCommitMeshDescription = false;
    Params.bMarkPackageDirty = false;

    TileMesh = NewObject<UStaticMesh>(this, NAME_None, RF_Transient);
    FStaticMaterial& Slot = TileMesh->GetStaticMaterials().Add_GetRef(FStaticMaterial(nullptr, SlotName));
    Slot.UVChannelData = FMeshUVChannelInfo(UVSize); // texture streaming in packaged games needs this
    TileMesh->BuildFromMeshDescriptions({&Mesh}, Params);
}

void AHexFloor::DrawTiles()
{
    TArray<FTransform> Transforms[UE_ARRAY_COUNT(TileColors)];
    for (const auto& [Coord, Tile] : Tiles)
    {
        // Columns reach down to a shared base, so height differences leave no holes
        const double Z = Tile.Height * LevelHeight;
        Transforms[GetColorIndex(Coord)].Emplace(
            FQuat::Identity, FVector(Coord.ToPosition(GetCornerRadius()), Z), FVector(1, 1, Z + BaseThickness));
    }

    auto* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    for (int32 i = 0; i < TileComponents.Num(); ++i)
    {
        auto* Material = UMaterialInstanceDynamic::Create(BaseMaterial, this);
        Material->SetVectorParameterValue(TEXT("Color"), TileColors[i]);

        UInstancedStaticMeshComponent* Component = TileComponents[i];
        Component->ClearInstances();
        Component->SetStaticMesh(TileMesh);
        Component->SetMaterial(0, Material);
        Component->AddInstances(Transforms[i], false);
    }

    UE_LOG(LogHexFloor, Log, TEXT("Built %d tiles"), Tiles.Num());
}
