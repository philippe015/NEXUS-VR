#include "NexusBugReportSubsystem.h"

#include "CoreGlobals.h"
#include "Engine/Engine.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "StereoRendering.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformProperties.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "IXRTrackingSystem.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CoreDelegates.h"
#include "Misc/EngineVersion.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Internationalization/Regex.h"
#include "RHI.h"
#include "RHIStats.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonWriter.h"
#include "Algo/Reverse.h"
#include "Algo/Sort.h"
#include "HAL/OutputDevice.h"
#include "HAL/OutputDeviceRedirector.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/WindowsPlatformMisc.h"
#endif

#ifndef NEXUS_GIT_COMMIT
#define NEXUS_GIT_COMMIT "unknown"
#endif

class FNexusReportLogSink final : public FOutputDevice
{
public:
    explicit FNexusReportLogSink(UNexusBugReportSubsystem* InOwner) : Owner(InOwner) {}
    void Serialize(const TCHAR* Message, ELogVerbosity::Type Verbosity, const FName& Category) override
    {
        if (UNexusBugReportSubsystem* Subsystem = Owner.Get())
        {
            Subsystem->CaptureLog(Message, Verbosity, Category);
        }
    }
private:
    TWeakObjectPtr<UNexusBugReportSubsystem> Owner;
};

namespace
{
    constexpr TCHAR ReportSection[] = TEXT("NexusVR.BugReports");
    constexpr double MinimumIncidentIntervalSeconds = 60.0;
    constexpr double MinimumUploadIntervalSeconds = 10.0;
constexpr int32 MaximumQueuedReports = 100;
}

void UNexusBugReportSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    if (GConfig)
    {
        GConfig->GetBool(ReportSection, TEXT("AutomaticUploadConsent"), bAutomaticUploadConsent, GGameUserSettingsIni);
        GConfig->GetDouble(ReportSection, TEXT("LastSendUtc"), LastSendAt, GGameUserSettingsIni);
    }
    RecoverInterruptedSession();
    IFileManager::Get().MakeDirectory(*QueueDirectory(), true);
    FFileHelper::SaveStringToFile(FDateTime::UtcNow().ToIso8601(), *ActiveSessionPath());
    if (!IsRunningDedicatedServer() && !IsRunningCommandlet()
        && FParse::Param(FCommandLine::Get(), TEXT("vr"))
        && !FParse::Param(FCommandLine::Get(), TEXT("nohmd")))
    {
        FParse::Value(FCommandLine::Get(), TEXT("NexusLaunchId="), OpenXRLaunchId);
        OpenXRLaunchId = OpenXRLaunchId.Left(32);
        OpenXRDeadline = FPlatformTime::Seconds() + 120.0;
        bOpenXRFailureReported = false;
        bOpenXRReadyReported = false;
        CaptureOpenXRStartupLog();
    }
    LogSink = new FNexusReportLogSink(this);
    if (GLog) GLog->AddOutputDevice(LogSink);
    FCoreDelegates::OnHandleSystemError.AddUObject(this, &UNexusBugReportSubsystem::HandleSystemError);
    DispatchQueuedReports();
}

void UNexusBugReportSubsystem::Deinitialize()
{
    FCoreDelegates::OnHandleSystemError.RemoveAll(this);
    if (GLog && LogSink) GLog->RemoveOutputDevice(LogSink);
    delete LogSink;
    LogSink = nullptr;
    IFileManager::Get().Delete(*ActiveSessionPath(), false, true);
    Super::Deinitialize();
}

FString UNexusBugReportSubsystem::QueueDirectory() const
{
    return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("IncidentQueue"));
}

FString UNexusBugReportSubsystem::ActiveSessionPath() const
{
    return FPaths::Combine(QueueDirectory(), TEXT("session-active.marker"));
}

FString UNexusBugReportSubsystem::Endpoint() const
{
    FString Value;
    if (GConfig) GConfig->GetString(ReportSection, TEXT("Endpoint"), Value, GGameIni);
    Value.TrimStartAndEndInline();
    if (!Value.StartsWith(TEXT("https://"), ESearchCase::IgnoreCase)) return FString();
    return Value;
}

void UNexusBugReportSubsystem::SetAutomaticUploadConsent(bool bEnabled)
{
    bAutomaticUploadConsent = bEnabled;
    if (GConfig)
    {
        GConfig->SetBool(ReportSection, TEXT("AutomaticUploadConsent"), bAutomaticUploadConsent, GGameUserSettingsIni);
        GConfig->Flush(false, GGameUserSettingsIni);
    }
    if (!bEnabled && ActiveRequest.IsValid())
    {
        ActiveRequest->CancelRequest();
        ActiveRequest.Reset();
        bDispatchInProgress = false;
        LastTransmissionStatus = TEXT("Consentement retiré; envoi en cours annulé si encore réversible.");
    }
    else if (bEnabled) LastTransmissionStatus = TEXT("Consentement donné; traitement de la file locale.");
    if (bAutomaticUploadConsent) DispatchQueuedReports();
}

FString UNexusBugReportSubsystem::GetQueueStatus() const
{
    TArray<FString> Pending;
    IFileManager::Get().FindFiles(Pending, *(QueueDirectory() / TEXT("*.json")), true, false);
    return FString::Printf(TEXT("Rapports en attente : %d | envoi automatique : %s | endpoint : %s | %s"),
        Pending.Num(), bAutomaticUploadConsent ? TEXT("consenti") : TEXT("désactivé"),
        Endpoint().IsEmpty() ? TEXT("non configuré") : TEXT("HTTPS configuré"), *LastTransmissionStatus);
}

FString UNexusBugReportSubsystem::Sanitize(FString Value) const
{
    const FString ProjectPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
    if (!ProjectPath.IsEmpty()) Value.ReplaceInline(*ProjectPath, TEXT("<PROJET>"), ESearchCase::IgnoreCase);
    const FString User = FPlatformProcess::UserName();
    if (!User.IsEmpty()) Value.ReplaceInline(*User, TEXT("<UTILISATEUR>"), ESearchCase::IgnoreCase);
    const FString Computer = FPlatformProcess::ComputerName();
    if (!Computer.IsEmpty()) Value.ReplaceInline(*Computer, TEXT("<PC>"), ESearchCase::IgnoreCase);
    const FString Patterns[] = {
        TEXT("authorization\\s*[:=]\\s*[A-Za-z]+\\s+[^\\s,;]+"),
        TEXT("\\bBearer\\s+[A-Za-z0-9._~+/-]+=*"),
        TEXT("(?:access_?token|refresh_?token|token|password|passwd|api[_-]?key)\\s*[:=]\\s*[^\\s,;]+"),
        TEXT("\\b[A-Z0-9._%+-]+@[A-Z0-9.-]+\\.[A-Z]{2,}\\b"),
        TEXT("\\b(?:ip|ipaddress|remoteaddress|localaddress)\\s*[:=]\\s*(?:[0-9]{1,3}\\.){3}[0-9]{1,3}\\b")
    };
    const TCHAR* Replacements[] = {TEXT("authorization=<MASQUÉ>"),TEXT("Bearer <MASQUÉ>"),TEXT("secret=<MASQUÉ>"),TEXT("<EMAIL>"),TEXT("<IP>")};
    for (int32 Index=0; Index<UE_ARRAY_COUNT(Patterns); ++Index)
    {
        const FRegexPattern Pattern(Patterns[Index], ERegexPatternFlags::CaseInsensitive);
        FRegexMatcher Matcher(Pattern, Value);
        Value = Matcher.ReplaceAll(Replacements[Index]);
    }
    return Value.Left(1200);
}

void UNexusBugReportSubsystem::CaptureLog(const TCHAR* Message, ELogVerbosity::Type Verbosity, const FName& Category)
{
    const FString CategoryName = Category.ToString();
    const bool bError = Verbosity == ELogVerbosity::Error || Verbosity == ELogVerbosity::Fatal;
    const bool bWarningOrWorse = Verbosity == ELogVerbosity::Warning || bError;
    const bool bRelevantXR = bWarningOrWorse && CategoryName.Contains(TEXT("OpenXR"), ESearchCase::IgnoreCase);
    const bool bRelevantGraphics = bWarningOrWorse && (CategoryName.Contains(TEXT("D3D"), ESearchCase::IgnoreCase)
        || CategoryName.Contains(TEXT("RHI"), ESearchCase::IgnoreCase));
    const bool bRelevantController = bWarningOrWorse && (CategoryName.Contains(TEXT("MotionController"), ESearchCase::IgnoreCase)
        || CategoryName.Contains(TEXT("OpenXRInput"), ESearchCase::IgnoreCase));
    if (!bError && !bRelevantXR && !bRelevantGraphics && !bRelevantController) return;

    FScopeLock Lock(&EventMutex);
    const TCHAR* Level = Verbosity == ELogVerbosity::Fatal ? TEXT("Fatal")
        : Verbosity == ELogVerbosity::Error ? TEXT("Error")
        : Verbosity == ELogVerbosity::Warning ? TEXT("Warning") : TEXT("Log");
    RecentEvents.Add(Sanitize(FString::Printf(TEXT("[%s][%s] %s"), *CategoryName, Level,
        Message ? Message : TEXT(""))).Left(500));
    while (RecentEvents.Num() > 32) RecentEvents.RemoveAt(0, 1, EAllowShrinking::No);
    if (bError) { ++ErrorCount; bSawErrorSinceReport = true; }
    if (bRelevantXR) bSawErrorSinceReport = true;
    if (bRelevantGraphics) bSawErrorSinceReport = true;
    if (bRelevantController) bSawErrorSinceReport = true;
    if (bRelevantXR && bError) ++OpenXRErrorCount;
    if (bRelevantGraphics && bError) ++GraphicsErrorCount;
    if (bRelevantController && bError) ++ControllerIssueCount;
}

void UNexusBugReportSubsystem::CaptureOpenXRStartupLog()
{
    FString LogPath;
    if (!FParse::Value(FCommandLine::Get(), TEXT("abslog="), LogPath))
        LogPath = FPaths::ProjectLogDir() / (FString(FApp::GetProjectName()) + TEXT(".log"));

    if (GLog) GLog->Flush();
    const int64 Size = IFileManager::Get().FileSize(*LogPath);
    FString StartupLog;
    if (Size <= 0 || Size > 4 * 1024 * 1024 || !FFileHelper::LoadFileToString(StartupLog, *LogPath)) return;
    TArray<FString> Lines;
    StartupLog.ParseIntoArrayLines(Lines);
    for (const FString& Line : Lines)
    {
        const int32 CategoryStart = Line.Find(TEXT("LogOpenXR"));
        if (CategoryStart == INDEX_NONE) continue;
        const int32 CategoryEnd = Line.Find(TEXT(": "), ESearchCase::CaseSensitive, ESearchDir::FromStart, CategoryStart);
        if (CategoryEnd == INDEX_NONE) continue;
        const FString Category = Line.Mid(CategoryStart, CategoryEnd - CategoryStart);
        const FString Message = Line.Mid(CategoryEnd + 2);
        if (Message.StartsWith(TEXT("Error: ")))
            CaptureLog(*Message.Mid(7), ELogVerbosity::Error, FName(*Category));
        else if (Message.StartsWith(TEXT("Warning: ")))
            CaptureLog(*Message.Mid(9), ELogVerbosity::Warning, FName(*Category));
    }
}

void UNexusBugReportSubsystem::CheckOpenXRStartup()
{
    if (OpenXRLaunchId.IsEmpty() || bOpenXRReadyReported) return;

    const bool bIsOpenXR = GEngine && GEngine->XRSystem.IsValid()
        && GEngine->XRSystem->GetSystemName() == FName(TEXT("OpenXR"));
    const bool bStereoActive = bIsOpenXR && GEngine->StereoRenderingDevice.IsValid()
        && GEngine->StereoRenderingDevice->IsStereoEnabled()
        && UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayConnected();
    if (bStereoActive)
    {
        bOpenXRReadyReported = true;
        OpenXRDeadline = 0.0;
        UE_LOG(LogTemp, Display, TEXT("NEXUS_OPENXR_READY %s"), *OpenXRLaunchId);
        if (GLog) GLog->Flush();
    }
    else if (!bOpenXRFailureReported && OpenXRDeadline > 0.0
        && FPlatformTime::Seconds() >= OpenXRDeadline)
    {
        bOpenXRFailureReported = true;
        OpenXRDeadline = 0.0;
        const TCHAR* Reason = bIsOpenXR
            ? TEXT("OpenXR : casque ou rendu stéréo indisponible après le démarrage.")
            : TEXT("OpenXR : le moteur n’a pas initialisé le système XR.");
        CaptureLog(Reason, ELogVerbosity::Error, FName(TEXT("LogOpenXR")));
        UE_LOG(LogTemp, Display, TEXT("NEXUS_OPENXR_START_FAILED %s | %s"), *OpenXRLaunchId, Reason);
        if (GLog) GLog->Flush();
    }
    // Keep polling after the warning: SteamVR or the headset may become ready later.
}

void UNexusBugReportSubsystem::HandleSystemError()
{
    { FScopeLock Lock(&EventMutex); ++CrashCount; }
    const FString CrashMarker = FPaths::Combine(QueueDirectory(), TEXT("fatal-crash.marker"));
    FFileHelper::SaveStringToFile(FDateTime::UtcNow().ToIso8601(), *CrashMarker);
}

void UNexusBugReportSubsystem::RecoverInterruptedSession()
{
    const FString ActiveMarker = ActiveSessionPath();
    const FString FatalMarker = FPaths::Combine(QueueDirectory(), TEXT("fatal-crash.marker"));
    if (!FPaths::FileExists(ActiveMarker) && !FPaths::FileExists(FatalMarker)) return;
    const bool bWasFatal = FPaths::FileExists(FatalMarker);
    const FString Reason = bWasFatal
        ? TEXT("Récupération après erreur fatale Unreal") : TEXT("Session précédente interrompue sans arrêt normal");
    if (bWasFatal) ++CrashCount;
    if (FPaths::FileExists(FatalMarker)) IFileManager::Get().Delete(*FatalMarker, false, true);
    IFileManager::Get().Delete(*ActiveMarker, false, true);

    TArray<FString> Logs;
    IFileManager::Get().FindFiles(Logs, *(FPaths::ProjectLogDir() / TEXT("*.log")), true, false);
    Logs.Remove(FString(FApp::GetProjectName()) + TEXT(".log"));
    Logs.Remove(FPaths::GetBaseFilename(FPlatformProcess::ExecutablePath()) + TEXT(".log"));
    if (!Logs.IsEmpty())
    {
        Logs.Sort([](const FString& A, const FString& B) { return IFileManager::Get().GetTimeStamp(*(FPaths::ProjectLogDir() / A)) > IFileManager::Get().GetTimeStamp(*(FPaths::ProjectLogDir() / B)); });
        FString PreviousLog;
        FFileHelper::LoadFileToString(PreviousLog, *(FPaths::ProjectLogDir() / Logs[0]));
        TArray<FString> Lines;
        PreviousLog.ParseIntoArrayLines(Lines);
        for (int32 I = FMath::Max(0, Lines.Num() - 150); I < Lines.Num(); ++I)
        {
            if (Lines[I].Contains(TEXT("Error:"), ESearchCase::IgnoreCase)
                || Lines[I].Contains(TEXT("Fatal"), ESearchCase::IgnoreCase)
                || Lines[I].Contains(TEXT("LogOpenXR"), ESearchCase::IgnoreCase)
                || Lines[I].Contains(TEXT("LogD3D12"), ESearchCase::IgnoreCase))
            {
                RecentEvents.Add(Sanitize(Lines[I]));
                if (RecentEvents.Num() >= 24) break;
            }
        }
    }
    QueueIncident(Reason);
}

void UNexusBugReportSubsystem::RecordFrame(float DeltaSeconds, bool bInHmdEnabled, bool bInLeftTracked,
    bool bInRightTracked, bool bInLeftGripping, bool bInRightGripping)
{
    bHeadsetEnabled = bInHmdEnabled;
    if (bHeadsetEnabled && ((bLeftTracked && !bInLeftTracked) || (bRightTracked && !bInRightTracked)))
    {
        FScopeLock Lock(&EventMutex);
        ++ControllerIssueCount;
        bSawErrorSinceReport = true;
        RecentEvents.Add(TEXT("Suivi d’un contrôleur perdu pendant une session HMD."));
        while (RecentEvents.Num() > 32) RecentEvents.RemoveAt(0, 1, EAllowShrinking::No);
    }
    bLeftTracked = bInLeftTracked;
    bRightTracked = bInRightTracked;
    bLeftGripping = bInLeftGripping;
    bRightGripping = bInRightGripping;
    if (DeltaSeconds > 0.f && FMath::IsFinite(DeltaSeconds))
    {
        FrameMilliseconds.Add(static_cast<double>(DeltaSeconds) * 1000.0);
        if (FrameMilliseconds.Num() > 600) FrameMilliseconds.RemoveAt(0, 1, EAllowShrinking::No);
    }
    CheckOpenXRStartup();
    bool bShouldQueueIncident = false;
    const double MonotonicNow = FPlatformTime::Seconds();
    if (MonotonicNow - LastQueuedAt >= MinimumIncidentIntervalSeconds)
    {
        FScopeLock Lock(&EventMutex);
        bShouldQueueIncident = bSawErrorSinceReport;
        bSawErrorSinceReport = false;
    }
    if (bShouldQueueIncident)
    {
        QueueIncident(TEXT("Erreur détectée pendant l’exécution"));
    }
    if (MonotonicNow - LastQueuePollAt >= 5.0)
    {
        LastQueuePollAt = MonotonicNow;
        DispatchQueuedReports();
    }
}

FString UNexusBugReportSubsystem::BuildReportJson(const FString& Reason) const
{
    TArray<FString> Events;
    int32 LocalErrorCount = 0, LocalCrashCount = 0, LocalOpenXRErrorCount = 0;
    int32 LocalGraphicsErrorCount = 0, LocalControllerIssueCount = 0;
    {
        FScopeLock Lock(&EventMutex);
        Events = RecentEvents;
        LocalErrorCount = ErrorCount;
        LocalCrashCount = CrashCount;
        LocalOpenXRErrorCount = OpenXRErrorCount;
        LocalGraphicsErrorCount = GraphicsErrorCount;
        LocalControllerIssueCount = ControllerIssueCount;
    }
    TArray<double> SortedFrames = FrameMilliseconds;
    SortedFrames.Sort();
    double AverageFrameMs = 0.0;
    for (const double Sample : SortedFrames) AverageFrameMs += Sample;
    if (!SortedFrames.IsEmpty()) AverageFrameMs /= SortedFrames.Num();
    const int32 P95Index = SortedFrames.IsEmpty() ? INDEX_NONE : FMath::Clamp(FMath::CeilToInt(SortedFrames.Num() * .95f) - 1, 0, SortedFrames.Num() - 1);
    const FPlatformMemoryStats Memory = FPlatformMemory::GetStats();
    FTextureMemoryStats VideoMemory;
    if (GDynamicRHI) RHIGetTextureMemoryStats(VideoMemory);
    const bool bXRAvailable = GEngine && GEngine->XRSystem.IsValid();
    const FString RuntimeName = bXRAvailable ? GEngine->XRSystem->GetSystemName().ToString() : TEXT("none");
    FString ActiveRuntime = TEXT("unknown");
#if PLATFORM_WINDOWS
    FString Manifest = FPlatformMisc::GetEnvironmentVariable(TEXT("XR_RUNTIME_JSON"));
    if (Manifest.IsEmpty())
        FWindowsPlatformMisc::QueryRegKey(HKEY_LOCAL_MACHINE, TEXT("SOFTWARE\\Khronos\\OpenXR\\1"), TEXT("ActiveRuntime"), Manifest);
    const FString ManifestName = FPaths::GetCleanFilename(Manifest);
    if (ManifestName.Equals(TEXT("steamxr_win64.json"), ESearchCase::IgnoreCase))
        ActiveRuntime = TEXT("SteamVR");
    else if (ManifestName.Equals(TEXT("oculus_openxr_64.json"), ESearchCase::IgnoreCase))
        ActiveRuntime = TEXT("Meta Quest Link");
#endif
    FString ProjectVersion = TEXT("unknown");
    if (GConfig) GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), ProjectVersion, GGameIni);

    TSharedRef<FJsonObject> Report = MakeShared<FJsonObject>();
    Report->SetStringField(TEXT("schemaVersion"), TEXT("1.0"));
    Report->SetStringField(TEXT("product"), TEXT("NEXUS VR"));
    Report->SetStringField(TEXT("reason"), Sanitize(Reason));
    Report->SetStringField(TEXT("gameVersion"), ProjectVersion);
    Report->SetStringField(TEXT("gitCommit"), UTF8_TO_TCHAR(NEXUS_GIT_COMMIT));
    Report->SetStringField(TEXT("unrealVersion"), FEngineVersion::Current().ToString());
    Report->SetStringField(TEXT("platform"), ANSI_TO_TCHAR(FPlatformProperties::PlatformName()));
    UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
    Report->SetStringField(TEXT("map"), World ? Sanitize(World->GetMapName()) : TEXT("unknown"));
    Report->SetStringField(TEXT("openxrSystem"), RuntimeName);
    Report->SetStringField(TEXT("openxrRuntime"), Sanitize(ActiveRuntime));
    Report->SetNumberField(TEXT("fpsAverage"), AverageFrameMs > 0.0 ? 1000.0 / AverageFrameMs : 0.0);
    Report->SetNumberField(TEXT("frameTimeAverageMs"), AverageFrameMs);
    Report->SetNumberField(TEXT("frameTimeP95Ms"), P95Index >= 0 ? SortedFrames[P95Index] : 0.0);
    Report->SetNumberField(TEXT("ramAvailableBytes"), Memory.AvailablePhysical);
    Report->SetNumberField(TEXT("vramDedicatedBytes"), VideoMemory.DedicatedVideoMemory);
    Report->SetNumberField(TEXT("vramTexturePoolBytes"), VideoMemory.TexturePoolSize);
    Report->SetBoolField(TEXT("headsetEnabled"), bHeadsetEnabled);
    Report->SetBoolField(TEXT("leftControllerTracked"), bLeftTracked);
    Report->SetBoolField(TEXT("rightControllerTracked"), bRightTracked);
    Report->SetBoolField(TEXT("leftGripPressed"), bLeftGripping);
    Report->SetBoolField(TEXT("rightGripPressed"), bRightGripping);
    Report->SetNumberField(TEXT("errors"), LocalErrorCount);
    Report->SetNumberField(TEXT("fatalCrashes"), LocalCrashCount);
    Report->SetNumberField(TEXT("openxrErrors"), LocalOpenXRErrorCount);
    Report->SetNumberField(TEXT("graphicsErrors"), LocalGraphicsErrorCount);
    Report->SetNumberField(TEXT("controllerIssues"), LocalControllerIssueCount);
    Report->SetBoolField(TEXT("automaticallyAnonymized"), true);
    TArray<TSharedPtr<FJsonValue>> EventValues;
    for (const FString& Event : Events) EventValues.Add(MakeShared<FJsonValueString>(Sanitize(Event)));
    Report->SetArrayField(TEXT("recentEvents"), EventValues);
    FString Result;
    const auto Writer = TJsonWriterFactory<>::Create(&Result);
    FJsonSerializer::Serialize(Report, Writer);
    return Result;
}

FString UNexusBugReportSubsystem::BuildReportText(const FString& Reason) const
{
    return FString::Printf(TEXT("NEXUS VR — RAPPORT DE DIAGNOSTIC\nLes valeurs inconnues sont indiquées explicitement. Relire avant partage.\n\n%s"), *BuildReportJson(Reason));
}

bool UNexusBugReportSubsystem::ExportReportPair(const FString& Reason, FString& OutJsonPath, FString& OutTextPath)
{
    const FString Directory = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("TestReports"));
    if (!IFileManager::Get().MakeDirectory(*Directory, true)) return false;
    const FString BaseName = FString::Printf(TEXT("NEXUS-VR-%s-%s"),
        *FDateTime::UtcNow().ToString(TEXT("%Y%m%d-%H%M%S")), *FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8));
    OutJsonPath = FPaths::Combine(Directory, BaseName + TEXT(".json"));
    OutTextPath = FPaths::Combine(Directory, BaseName + TEXT(".txt"));
    return FFileHelper::SaveStringToFile(BuildReportJson(Reason), *OutJsonPath)
        && FFileHelper::SaveStringToFile(BuildReportText(Reason), *OutTextPath);
}

void UNexusBugReportSubsystem::QueueIncident(const FString& Reason)
{
    const double Now = FPlatformTime::Seconds();
    if (Now - LastQueuedAt < MinimumIncidentIntervalSeconds) return;
    LastQueuedAt = Now;
    if (!IFileManager::Get().MakeDirectory(*QueueDirectory(), true)) return;
    TArray<FString> Pending;
    IFileManager::Get().FindFiles(Pending, *(QueueDirectory() / TEXT("incident-*.json")), true, false);
    if (Pending.Num() >= MaximumQueuedReports)
    {
        LastTransmissionStatus = TEXT("File pleine; les rapports déjà en attente sont conservés.");
        return;
    }
    const FString Filename = FString::Printf(TEXT("incident-%s.json"), *FGuid::NewGuid().ToString(EGuidFormats::Digits));
    FFileHelper::SaveStringToFile(BuildReportJson(Reason), *(QueueDirectory() / Filename));
    DispatchQueuedReports();
}

void UNexusBugReportSubsystem::DispatchQueuedReports()
{
    if (!bAutomaticUploadConsent || bDispatchInProgress || Endpoint().IsEmpty()) return;
    const double UtcNow = static_cast<double>(FDateTime::UtcNow().ToUnixTimestamp());
    if (FPlatformTime::Seconds() < NextRetryAt || UtcNow - LastSendAt < MinimumUploadIntervalSeconds) return;
    TArray<FString> Pending;
    IFileManager::Get().FindFiles(Pending, *(QueueDirectory() / TEXT("incident-*.json")), true, false);
    Pending.Sort();
    if (!Pending.IsEmpty()) SendQueuedReport(QueueDirectory() / Pending[0]);
}

void UNexusBugReportSubsystem::SendQueuedReport(const FString& Path)
{
    FString Payload;
    if (!FFileHelper::LoadFileToString(Payload, *Path)) return;
    const FString Url = Endpoint();
    if (Url.IsEmpty()) return;
    TSharedPtr<FJsonObject> UploadReport;
    const auto PayloadReader = TJsonReaderFactory<>::Create(Payload);
    if (!FJsonSerializer::Deserialize(PayloadReader, UploadReport) || !UploadReport.IsValid()) return;
    UploadReport->SetBoolField(TEXT("explicitUploadConsent"), bAutomaticUploadConsent);
    Payload.Reset();
    const auto PayloadWriter = TJsonWriterFactory<>::Create(&Payload);
    if (!FJsonSerializer::Serialize(UploadReport.ToSharedRef(), PayloadWriter)) return;
    bDispatchInProgress = true;
    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
    Request->SetURL(Url);
    Request->SetVerb(TEXT("POST"));
    Request->SetHeader(TEXT("Content-Type"), TEXT("application/json; charset=utf-8"));
    Request->SetHeader(TEXT("User-Agent"), TEXT("NEXUS-VR-TestClient/1"));
    Request->SetTimeout(12.0f);
    Request->SetContentAsString(Payload);
    LastSendAt = static_cast<double>(FDateTime::UtcNow().ToUnixTimestamp());
    NextRetryAt = FPlatformTime::Seconds() + 60.0;
    if (GConfig)
    {
        GConfig->SetDouble(ReportSection, TEXT("LastSendUtc"), LastSendAt, GGameUserSettingsIni);
        GConfig->Flush(false, GGameUserSettingsIni);
    }
    const TWeakObjectPtr<UNexusBugReportSubsystem> WeakThis(this);
    Request->OnProcessRequestComplete().BindLambda([WeakThis, Path](FHttpRequestPtr, FHttpResponsePtr Response, bool bConnected)
    {
        if (UNexusBugReportSubsystem* Self = WeakThis.Get())
        {
            Self->bDispatchInProgress = false;
            if (bConnected && Response.IsValid() && Response->GetResponseCode() >= 200 && Response->GetResponseCode() < 300)
            {
                IFileManager::Get().Delete(*Path, false, true);
                Self->LastTransmissionStatus = FString::Printf(TEXT("Dernier rapport transmis, HTTP %d."), Response->GetResponseCode());
                Self->ActiveRequest.Reset();
                Self->DispatchQueuedReports();
            }
            else
            {
                const int32 RetryAfter = Response.IsValid() ? FCString::Atoi(*Response->GetHeader(TEXT("Retry-After"))) : 0;
                Self->NextRetryAt = FPlatformTime::Seconds() + FMath::Clamp(RetryAfter > 0 ? RetryAfter : 60, 10, 3600);
                Self->LastTransmissionStatus = TEXT("Envoi échoué; rapport conservé dans la file locale.");
                Self->ActiveRequest.Reset();
            }
        }
    });
    ActiveRequest = Request;
    LastTransmissionStatus = TEXT("Transmission HTTPS en cours.");
    if (!Request->ProcessRequest())
    {
        bDispatchInProgress = false;
        ActiveRequest.Reset();
        LastTransmissionStatus = TEXT("Impossible de démarrer la transmission; rapport conservé localement.");
    }
}
