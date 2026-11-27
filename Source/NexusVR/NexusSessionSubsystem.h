#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineSessionSettings.h"
#include "NexusHostPolicy.h"
#include "NexusMigrationSave.h"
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
    void SampleLocalFrame();
    bool IsHostAdmissionBlocked() const { return bAdmissionBlocked; }
    FString LocalMetrics() const;
    int32 CandidateScore(const FOnlineSessionSearchResult& R) const;
    int32 BestCandidate() const;
    void JoinBest();
    bool CanVolunteer() const;
    bool StoreCheckpoint(const FNexusCheckpoint& Checkpoint);
    void ResumeCheckpoint();
    bool TakeRestoreProps(TArray<FNexusPropCheckpoint>& Out);
    void RestoreHostPosition(APawn* Pawn);
    void ReportMigration(const FString& Message) { Status=Message; }
    bool IsBusy() const { return bBusy; }
    const FString& GetStatus() const { return Status; }
    const TArray<FOnlineSessionSearchResult>& Results() const;
private:
    IOnlineSessionPtr Sessions;
    TSharedPtr<FOnlineSessionSearch> Search;
    FDelegateHandle CreateHandle, FindHandle, JoinHandle, DestroyHandle, UpdateHandle;
    FString Status = TEXT("LAN prive : choisir un mode.");
    UPROPERTY() TObjectPtr<UNexusMigrationSave> PendingRestore;
    bool bRestorePropsTaken=false;
    bool bRestorePositionPending=false;
    bool bBusy = false;
    bool bAdmissionBlocked = false;
    TWeakObjectPtr<UWorld> SampleWorld;
    TArray<double> FrameTimes;
    NexusHostPolicy::Sample Metrics;
    double LastFrameAt = 0;
    double LastMeasureAt = 0;
    double LastAdvertiseAt = 0;
    double LastSearchAt = 0;
    void SetTelemetry(FOnlineSessionSettings& Settings) const;
    void PublishTelemetry();
    void OnUpdate(FName Name, bool bOk);
    bool Prepare();
    void ClearDelegates();
    void OnCreate(FName Name, bool bOk);
    void OnFind(bool bOk);
    void OnJoin(FName Name, EOnJoinSessionCompleteResult::Type Result);
    void OnDestroy(FName Name, bool bOk);
    void TravelSolo();
};
