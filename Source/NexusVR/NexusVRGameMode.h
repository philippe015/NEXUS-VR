#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NexusVRGameMode.generated.h"

UCLASS()
class NEXUSVR_API ANexusVRGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ANexusVRGameMode();
    virtual void PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& UniqueId,FString& ErrorMessage) override;
};
