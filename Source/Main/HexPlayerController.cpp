#include "HexPlayerController.h"

#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/KismetSystemLibrary.h"

void AHexPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    InputContext = NewObject<UInputMappingContext>(this);
    QuitAction = NewObject<UInputAction>(this);
    InputContext->MapKey(QuitAction, EKeys::Escape);

    CastChecked<UEnhancedInputComponent>(InputComponent)
        ->BindAction(QuitAction, ETriggerEvent::Started, this, &AHexPlayerController::Quit);

    ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer())->AddMappingContext(InputContext, 0);
}

void AHexPlayerController::Quit()
{
    UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}
