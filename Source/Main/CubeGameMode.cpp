#include "CubeGameMode.h"
#include "HexCameraPawn.h"
#include "HexFloor.h"
#include "HexPlayerController.h"
#include "HexUnit.h"

#include "Components/LightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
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

    auto* Unit = World->SpawnActor<AHexUnit>(FVector::ZeroVector, FRotator(0, 180, 0));
    Unit->PlaceOn(Floor, FHexCoord(0, 0));

    SpawnLight(World, FRotator(-50,   0, 0), 5.f, 1); // main light
    SpawnLight(World, FRotator( 50, 180, 0), 1.f, 0); // weak opposite light
}

void ACubeGameMode::RestartPlayer(AController* NewPlayer)
{
    // The camera orbits this point, so start at the unit
    RestartPlayerAtTransform(NewPlayer, FTransform::Identity);
}
