#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineSessionSettings.h"
#include "NexusSessionSubsystem.generated.h"

UCLASS()
class NEXUSVR_API UNexusSessionSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Deinitialize() override;
    void Host();
    void Find();
    void Join(int32 Index);
    void Solo();
    bool IsBusy() const { return bBusy; }
    const FString& GetStatus() const { return Status; }
    const TArray<FOnlineSessionSearchResult>& Results() const;
private:
    IOnlineSessionPtr Sessions;
    TSharedPtr<FOnlineSessionSearch> Search;
    FDelegateHandle CreateHandle, FindHandle, JoinHandle, DestroyHandle;
    FString Status = TEXT("LAN prive : choisir un mode.");
    bool bBusy = false;
    bool Prepare();
    void ClearDelegates();
    void OnCreate(FName Name, bool bOk);
    void OnFind(bool bOk);
    void OnJoin(FName Name, EOnJoinSessionCompleteResult::Type Result);
    void OnDestroy(FName Name, bool bOk);
    void TravelSolo();
};
