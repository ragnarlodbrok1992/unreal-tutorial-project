#include "CubeGameMode.h"
#include "HexCameraPawn.h"
#include "HexFloor.h"
#include "HexPlayerController.h"

#include "Components/LightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, Main, "TutorialGame");

static void SpawnLight(UWorld *World, const FRotator& Rotation, float Intensity, int32 Priority) {
  auto *Light = World->SpawnActor<ADirectionalLight>(FVector::ZeroVector, Rotation);
  Light->SetMobility(EComponentMobility::Movable);
  Light->SetActorRotation(Rotation);

  auto *Component = CastChecked<UDirectionalLightComponent>(Light->GetLightComponent());
  Component->SetIntensity(Intensity);
  Component->ForwardShadingPriority = Priority;
  Component->MarkRenderStateDirty();
}

ACubeGameMode::ACubeGameMode()
{
    DefaultPawnClass = AHexCameraPawn::StaticClass();
    PlayerControllerClass = AHexPlayerController::StaticClass();
}

void ACubeGameMode::BeginPlay()
{
    Super::BeginPlay();
    UWorld* World = GetWorld();

    auto* Floor = World->SpawnActor<AHexFloor>();

    // The cube is 1 m high with its pivot in the center, so raise it by half to stand on the tile
    const FVector CubeLocation = Floor->GetTileTop(FHexCoord(0, 0)) + FVector(0, 0, 50);
    auto* Cube = World->SpawnActor<AStaticMeshActor>(CubeLocation, FRotator(0, 30, 0));
    Cube->SetMobility(EComponentMobility::Movable);
    Cube->GetStaticMeshComponent()->SetStaticMesh(
        LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));

    SpawnLight(World, FRotator(-50,   0, 0), 5.f, 1); // main light
    SpawnLight(World, FRotator( 50, 180, 0), 1.f, 0); // weak opposite light
}

void ACubeGameMode::RestartPlayer(AController* NewPlayer)
{
    // The camera orbits this point, so start at the cube
    RestartPlayerAtTransform(NewPlayer, FTransform::Identity);
}
