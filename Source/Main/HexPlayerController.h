#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "HexCoord.h"
#include "HexPlayerController.generated.h"

class AHexFloor;
class AHexUnit;
class UInputAction;
class UInputMappingContext;

UCLASS()
class AHexPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    AHexPlayerController();

    virtual void PlayerTick(float DeltaTime) override;

protected:
    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;

private:
    void Quit();
    void Select();
    void MoveSelectedUnit();
    void UpdateShownPath();

    UPROPERTY(Transient)
    TObjectPtr<AHexFloor> Floor;

    // Unset when no tile is hovered or selected
    TOptional<FHexCoord> HoveredTile;
    TOptional<FHexCoord> SelectedTile;

    // Unit on the selected tile. The selection follows it when it moves.
    TWeakObjectPtr<AHexUnit> SelectedUnit;

    TArray<FHexCoord> ShownPath;

    UPROPERTY(Transient)
    TObjectPtr<UInputMappingContext> InputContext;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> QuitAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> SelectAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> MoveAction;
};
