#include "HexPlayerController.h"
#include "HexFloor.h"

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
}

void AHexPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    InputContext = NewObject<UInputMappingContext>(this);
    QuitAction = NewObject<UInputAction>(this);
    InputContext->MapKey(QuitAction, EKeys::Escape);
    SelectAction = NewObject<UInputAction>(this);
    InputContext->MapKey(SelectAction, EKeys::LeftMouseButton);

    auto* Input = CastChecked<UEnhancedInputComponent>(InputComponent);
    Input->BindAction(QuitAction, ETriggerEvent::Started, this, &AHexPlayerController::Quit);
    Input->BindAction(SelectAction, ETriggerEvent::Started, this, &AHexPlayerController::Select);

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
    Floor->SetSelectedTile(SelectedTile);

    if (SelectedTile)
    {
        UE_LOG(LogHexPlayer, Log, TEXT("Selected tile (%d, %d), level %d"),
            SelectedTile->Q, SelectedTile->R, Floor->FindTile(*SelectedTile)->Height);
    }
}

void AHexPlayerController::Quit()
{
    UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}
