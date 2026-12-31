#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "HexPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;

UCLASS()
class AHexPlayerController : public APlayerController
{
    GENERATED_BODY()

protected:
    virtual void SetupInputComponent() override;

private:
    void Quit();

    UPROPERTY(Transient)
    TObjectPtr<UInputMappingContext> InputContext;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> QuitAction;
};
