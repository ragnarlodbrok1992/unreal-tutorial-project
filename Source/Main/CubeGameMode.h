#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CubeGameMode.generated.h"

UCLASS()
class ACubeGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ACubeGameMode();

    virtual void BeginPlay() override;
    virtual void RestartPlayer(AController* NewPlayer) override;
};
