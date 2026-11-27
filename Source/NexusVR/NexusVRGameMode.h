#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "NexusVRGameMode.generated.h"

UCLASS()
class ANexusVRHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

UCLASS()
class NEXUSVR_API ANexusVRGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ANexusVRGameMode();
    virtual void PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& UniqueId,FString& ErrorMessage) override;
};
