#pragma once

#include "CoreMinimal.h"
#include "Logging/LogVerbosity.h"
#include "HAL/CriticalSection.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NexusBugReportSubsystem.generated.h"

class FOutputDevice;
class IHttpRequest;

UCLASS()
class NEXUSVR_API UNexusBugReportSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    UFUNCTION(BlueprintCallable, Category="NEXUS VR|Rapports")
    void SetAutomaticUploadConsent(bool bEnabled);
    UFUNCTION(BlueprintPure, Category="NEXUS VR|Rapports")
    bool HasAutomaticUploadConsent() const { return bAutomaticUploadConsent; }
    UFUNCTION(BlueprintPure, Category="NEXUS VR|Rapports")
    FString GetQueueStatus() const;

    void RecordFrame(float DeltaSeconds, bool bHeadsetEnabled, bool bLeftTracked,
        bool bRightTracked, bool bLeftGripping, bool bRightGripping);
    FString BuildReportJson(const FString& Reason = TEXT("rapport manuel")) const;
    FString BuildReportText(const FString& Reason = TEXT("rapport manuel")) const;
    bool ExportReportPair(const FString& Reason, FString& OutJsonPath, FString& OutTextPath);

private:
    friend class FNexusReportLogSink;
    void CaptureLog(const TCHAR* Message, ELogVerbosity::Type Verbosity, const FName& Category);
    void CaptureOpenXRStartupLog();
    void CheckOpenXRStartup();
    void HandleSystemError();
    void RecoverInterruptedSession();
    void QueueIncident(const FString& Reason);
    void DispatchQueuedReports();
    void SendQueuedReport(const FString& Path);
    FString Sanitize(FString Value) const;
    FString QueueDirectory() const;
    FString ActiveSessionPath() const;
    FString Endpoint() const;

    bool bAutomaticUploadConsent = false;
    bool bDispatchInProgress = false;
    bool bSawErrorSinceReport = false;
    FString LastTransmissionStatus = TEXT("Aucun envoi effectué.");
    bool bHeadsetEnabled = false;
    bool bLeftTracked = false;
    bool bRightTracked = false;
    bool bLeftGripping = false;
    bool bRightGripping = false;
    int32 ErrorCount = 0;
    int32 CrashCount = 0;
    int32 OpenXRErrorCount = 0;
    int32 GraphicsErrorCount = 0;
    int32 ControllerIssueCount = 0;
    FString OpenXRLaunchId;
    double OpenXRDeadline = 0.0;
    bool bOpenXRFailureReported = false;
    bool bOpenXRReadyReported = false;
    double LastQueuedAt = 0.0;
    double LastSendAt = 0.0;
    double LastQueuePollAt = 0.0;
    double NextRetryAt = 0.0;
    TArray<double> FrameMilliseconds;
    TArray<FString> RecentEvents;
    FCriticalSection EventMutex;
    FOutputDevice* LogSink = nullptr;
    TSharedPtr<IHttpRequest, ESPMode::ThreadSafe> ActiveRequest;
};
