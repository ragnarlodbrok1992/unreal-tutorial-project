#include "HexPlayerController.h"
#include "HexFloor.h"
#include "HexUnit.h"

#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

DEFINE_LOG_CATEGORY_STATIC(LogHexPlayer, Log, All);

AHexPlayerController::AHexPlayerController()
{
    bShowMouseCursor = true;
}

void AHexPlayerController::BeginPlay()
{
    Super::BeginPlay();

    // Without this the game captures the mouse and hides the cursor
    FInputModeGameAndUI InputMode;
    InputMode.SetHideCursorDuringCapture(false);
    SetInputMode(InputMode);
}

void AHexPlayerController::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);

    // The game mode spawns the floor, which can happen after this controller starts
    if (!Floor)
    {
        Floor = Cast<AHexFloor>(UGameplayStatics::GetActorOfClass(this, AHexFloor::StaticClass()));
        if (!Floor)
        {
            return;
        }
    }

    FHitResult Hit;
    GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_Visibility), false, Hit);
    const TOptional<FHexCoord> Tile = Floor->FindTileFromHit(Hit);
    if (Tile != HoveredTile)
    {
        HoveredTile = Tile;
        Floor->SetHoveredTile(HoveredTile);
    }

    if (SelectedUnit.IsValid() && SelectedTile != SelectedUnit->GetTile())
    {
        SelectedTile = SelectedUnit->GetTile();
        Floor->SetSelectedTile(SelectedTile);
    }

    UpdateShownPath();
}

void AHexPlayerController::UpdateShownPath()
{
    // A moving unit shows the way that is left, a waiting one shows the way to the cursor
    TArray<FHexCoord> Path;
    if (SelectedUnit.IsValid())
    {
        if (SelectedUnit->IsMoving())
        {
            Path = SelectedUnit->GetPath();
        }
        else if (HoveredTile)
        {
            Path = Floor->FindPath(SelectedUnit->GetTile(), *HoveredTile);
        }
    }

    if (Path != ShownPath)
    {
        ShownPath = MoveTemp(Path);
        Floor->SetShownPath(ShownPath);
    }
}

void AHexPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    InputContext = NewObject<UInputMappingContext>(this);
    QuitAction = NewObject<UInputAction>(this);
    InputContext->MapKey(QuitAction, EKeys::Escape);
    SelectAction = NewObject<UInputAction>(this);
    InputContext->MapKey(SelectAction, EKeys::LeftMouseButton);
    MoveAction = NewObject<UInputAction>(this);
    InputContext->MapKey(MoveAction, EKeys::RightMouseButton);

    auto* Input = CastChecked<UEnhancedInputComponent>(InputComponent);
    Input->BindAction(QuitAction, ETriggerEvent::Started, this, &AHexPlayerController::Quit);
    Input->BindAction(SelectAction, ETriggerEvent::Started, this, &AHexPlayerController::Select);
    Input->BindAction(MoveAction, ETriggerEvent::Started, this, &AHexPlayerController::MoveSelectedUnit);

    ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer())->AddMappingContext(InputContext, 0);
}

void AHexPlayerController::Select()
{
    if (!Floor)
    {
        return;
    }

    // Clicking outside the floor clears the selection
    SelectedTile = HoveredTile;
    SelectedUnit = nullptr;
    Floor->SetSelectedTile(SelectedTile);

    if (SelectedTile)
    {
        const FHexTile* Tile = Floor->FindTile(*SelectedTile);
        SelectedUnit = Tile->Unit;
        UE_LOG(LogHexPlayer, Log, TEXT("Selected tile (%d, %d), level %d%s"),
            SelectedTile->Q, SelectedTile->R, Tile->Height, SelectedUnit.IsValid() ? TEXT(", with a unit") : TEXT(""));
    }
}

void AHexPlayerController::MoveSelectedUnit()
{
    if (!SelectedUnit.IsValid() || !HoveredTile)
    {
        return;
    }

    const bool bFoundPath = SelectedUnit->MoveTo(*HoveredTile);
    UE_LOG(LogHexPlayer, Log, TEXT("%s (%d, %d)"),
        bFoundPath ? TEXT("Moving to") : TEXT("No path to"), HoveredTile->Q, HoveredTile->R);
}

void AHexPlayerController::Quit()
{
    UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}
