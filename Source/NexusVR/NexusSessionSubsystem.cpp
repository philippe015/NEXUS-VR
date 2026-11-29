#include "NexusSessionSubsystem.h"
#include "NexusVersion.h"
#include "OnlineSubsystemUtils.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"

namespace
{
    const FName NexusTag(TEXT("NEXUS_BUILD"));
    const FString BuildTag(NEXUS_BUILD_TAG);
    const FString MigrationSlot(TEXT("NexusHandoffV1"));
    const FName FrameTag(TEXT("NDN_FRAME10"));
    const FName MemoryTag(TEXT("NDN_FREE_MIB"));
    const FName BlockTag(TEXT("NDN_BLOCKED"));
    const FName MapName(TEXT("/Game/NexusVR/Maps/VRTest"));
}
bool UNexusSessionSubsystem::Prepare()
{
    if (bBusy || UpdateHandle.IsValid()) return false;
    Sessions = Online::GetSessionInterface(GetWorld());
    if (!Sessions.IsValid()) { Status=TEXT("Service LAN indisponible."); return false; }
    return true;
}
void UNexusSessionSubsystem::ClearDelegates()
{
    if (!Sessions.IsValid()) return;
    if (CreateHandle.IsValid()) Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle);
    if (FindHandle.IsValid()) Sessions->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle);
    if (JoinHandle.IsValid()) Sessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinHandle);
    if (DestroyHandle.IsValid()) Sessions->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle);
    if (UpdateHandle.IsValid()) Sessions->ClearOnUpdateSessionCompleteDelegate_Handle(UpdateHandle);
    UpdateHandle.Reset();
    CreateHandle.Reset(); FindHandle.Reset(); JoinHandle.Reset(); DestroyHandle.Reset();
}
void UNexusSessionSubsystem::Deinitialize()
{
    ClearDelegates();
    Search.Reset(); Sessions.Reset();
    Super::Deinitialize();
}
const TArray<FOnlineSessionSearchResult>& UNexusSessionSubsystem::Results() const
{
    static const TArray<FOnlineSessionSearchResult> Empty;
    return Search.IsValid() ? Search->SearchResults : Empty;
}
void UNexusSessionSubsystem::Host()
{
    if (!Prepare()) return;
    if (GetWorld()->GetNetMode()!=NM_Standalone || Sessions->GetNamedSession(NAME_GameSession))
    { Status=TEXT("Retourner en solo avant d'heberger."); return; }
    if (!NexusHostPolicy::Ready(Metrics)) { Status=TEXT("Mesure en cours : attendre 5 secondes en jeu."); return; }
    if (bAdmissionBlocked) { Status=TEXT("PC surcharge : hebergement refuse pour le moment."); return; }
    FOnlineSessionSettings Settings;
    Settings.bIsLANMatch=true; Settings.bShouldAdvertise=true;
    Settings.bAllowJoinInProgress=true; Settings.NumPublicConnections=2;
    Settings.bIsDedicated=false; Settings.bUsesPresence=false;
    Settings.Set(NexusTag,BuildTag,EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
    SetTelemetry(Settings);
    bBusy=true; Status=TEXT("Creation de la partie...");
    CreateHandle=Sessions->AddOnCreateSessionCompleteDelegate_Handle(FOnCreateSessionCompleteDelegate::CreateUObject(this,&UNexusSessionSubsystem::OnCreate));
    if (!Sessions->CreateSession(0,NAME_GameSession,Settings)) { ClearDelegates(); bBusy=false; PendingRestore=nullptr; Status=TEXT("Creation refusee."); }
}
void UNexusSessionSubsystem::OnCreate(FName Name,bool bOk)
{
    if (Name!=NAME_GameSession) return;
    ClearDelegates(); bBusy=false;
    Status=bOk?TEXT("Partie LAN creee."):TEXT("Echec de creation.");
    if (bOk && GetWorld()) UGameplayStatics::OpenLevel(GetWorld(),MapName,true,TEXT("listen"));
    else { PendingRestore=nullptr; bRestorePositionPending=false; }
}
void UNexusSessionSubsystem::Find()
{
    if (!Prepare()) return;
    if (GetWorld()->GetNetMode()!=NM_Standalone || Sessions->GetNamedSession(NAME_GameSession))
    { Status=TEXT("Retourner en solo avant de rechercher."); return; }
    Search=MakeShared<FOnlineSessionSearch>();
    Search->bIsLanQuery=true; Search->MaxSearchResults=32;
    bBusy=true; Status=TEXT("Recherche LAN...");
    FindHandle=Sessions->AddOnFindSessionsCompleteDelegate_Handle(FOnFindSessionsCompleteDelegate::CreateUObject(this,&UNexusSessionSubsystem::OnFind));
    if (!Sessions->FindSessions(0,Search.ToSharedRef())) { ClearDelegates(); bBusy=false; Search.Reset(); Status=TEXT("Recherche refusee."); }
}
void UNexusSessionSubsystem::OnFind(bool bOk)
{
    ClearDelegates(); bBusy=false;
    if (!bOk || !Search.IsValid()) { Search.Reset(); Status=TEXT("Recherche LAN en echec."); return; }
    Search->SearchResults.RemoveAll([](const FOnlineSessionSearchResult& R){
        FString Tag; return !R.IsValid() || !R.Session.SessionSettings.Get(NexusTag,Tag) || Tag!=BuildTag || R.Session.NumOpenPublicConnections<=0;
    });
    LastSearchAt=FPlatformTime::Seconds();
    Search->SearchResults.Sort([this](const FOnlineSessionSearchResult& A,const FOnlineSessionSearchResult& B){
        const int32 SA=CandidateScore(A), SB=CandidateScore(B);
        return SA!=SB ? SA>SB : A.PingInMs<B.PingInMs;
    });
    Status=FString::Printf(TEXT("%d partie(s) LAN disponible(s)."),Search->SearchResults.Num());
}
void UNexusSessionSubsystem::Join(int32 Index)
{
    if (!Prepare()) return;
    if (GetWorld()->GetNetMode()!=NM_Standalone || Sessions->GetNamedSession(NAME_GameSession))
    { Status=TEXT("Retourner en solo avant de rejoindre."); return; }
    if (!Results().IsValidIndex(Index) || FPlatformTime::Seconds()-LastSearchAt>30.0) { Status=TEXT("Actualiser les parties LAN."); return; }
    bool bBlocked=false;
    Results()[Index].Session.SessionSettings.Get(BlockTag,bBlocked);
    if (bBlocked) { Status=TEXT("Hote surcharge : choisir une autre partie."); return; }
    bBusy=true; Status=TEXT("Connexion...");
    JoinHandle=Sessions->AddOnJoinSessionCompleteDelegate_Handle(FOnJoinSessionCompleteDelegate::CreateUObject(this,&UNexusSessionSubsystem::OnJoin));
    if (!Sessions->JoinSession(0,NAME_GameSession,Results()[Index])) { ClearDelegates(); bBusy=false; Status=TEXT("Connexion refusee."); }
}
void UNexusSessionSubsystem::OnJoin(FName Name,EOnJoinSessionCompleteResult::Type Result)
{
    if (Name!=NAME_GameSession) return;
    ClearDelegates(); bBusy=false;
    FString URL;
    auto* PC=GetWorld()?GetWorld()->GetFirstPlayerController():nullptr;
    if (Result==EOnJoinSessionCompleteResult::Success && PC && Sessions->GetResolvedConnectString(Name,URL))
    { Status=TEXT("Connexion au serveur LAN."); PC->ClientTravel(URL,TRAVEL_Absolute); }
    else Status=TEXT("Echec de connexion. Revenir en solo pour reessayer.");
}
void UNexusSessionSubsystem::Solo()
{
    if (bBusy || UpdateHandle.IsValid()) return;
    Sessions=Online::GetSessionInterface(GetWorld());
    if (!Sessions.IsValid() || !Sessions->GetNamedSession(NAME_GameSession)) { TravelSolo(); return; }
    bBusy=true; Status=TEXT("Fermeture de la session...");
    DestroyHandle=Sessions->AddOnDestroySessionCompleteDelegate_Handle(FOnDestroySessionCompleteDelegate::CreateUObject(this,&UNexusSessionSubsystem::OnDestroy));
    if (!Sessions->DestroySession(NAME_GameSession)) { ClearDelegates(); bBusy=false; Status=TEXT("Fermeture refusee ; relancer le jeu."); }
}
void UNexusSessionSubsystem::OnDestroy(FName Name,bool bOk)
{
    if (Name!=NAME_GameSession) return;
    ClearDelegates(); bBusy=false;
    if (bOk) TravelSolo(); else Status=TEXT("Fermeture impossible ; relancer le jeu.");
}
void UNexusSessionSubsystem::TravelSolo()
{
    Status=TEXT("Mode solo."); Search.Reset(); PendingRestore=nullptr; bRestorePositionPending=false; bRestorePropsTaken=false;
    if (GetWorld()) UGameplayStatics::OpenLevel(GetWorld(),MapName,true);
}

void UNexusSessionSubsystem::SampleLocalFrame()
{
    UWorld* World=GetWorld();
    if (!World) return;
    const double Now=FPlatformTime::Seconds();
    if (SampleWorld.Get()!=World)
    {
        SampleWorld=World; FrameTimes.Reset(); Metrics=NexusHostPolicy::Sample{};
        LastFrameAt=Now; LastMeasureAt=Now; LastAdvertiseAt=Now;
        bAdmissionBlocked=false;
        return;
    }
    const double Ms=(Now-LastFrameAt)*1000.0;
    LastFrameAt=Now;
    if (FMath::IsFinite(Ms) && Ms>0.0) FrameTimes.Add(FMath::Min(Ms,1000.0));
    if (Now-LastMeasureAt>=5.0)
    {
        NexusHostPolicy::Sample Next;
        if (FrameTimes.Num()>=10)
        {
            FrameTimes.Sort();
            const int32 Index=FMath::Clamp(FMath::CeilToInt(.95*FrameTimes.Num())-1,0,FrameTimes.Num()-1);
            Next.P95FrameMs=FrameTimes[Index];
        }
        else if (FrameTimes.Num()>0) Next.P95FrameMs=1000.0;
        const FPlatformMemoryStats Memory=FPlatformMemory::GetStats();
        if (Memory.TotalPhysical>0 && Memory.AvailablePhysical<=Memory.TotalPhysical)
            Next.AvailableGiB=static_cast<double>(Memory.AvailablePhysical)/1073741824.0;
        Metrics=Next;
        bAdmissionBlocked=NexusHostPolicy::UpdateBlocked(Metrics,bAdmissionBlocked);
        FrameTimes.Reset(); LastMeasureAt=Now;
    }
    if (World->GetNetMode()==NM_ListenServer && Now-LastAdvertiseAt>=5.0)
    {
        LastAdvertiseAt=Now;
        PublishTelemetry();
    }
}
void UNexusSessionSubsystem::SetTelemetry(FOnlineSessionSettings& Settings) const
{
    const int32 Frame=NexusHostPolicy::ValidFrame(Metrics.P95FrameMs)?FMath::RoundToInt(Metrics.P95FrameMs*10.0):-1;
    const int32 Memory=NexusHostPolicy::ValidMemory(Metrics.AvailableGiB)?FMath::RoundToInt(Metrics.AvailableGiB*1024.0):-1;
    Settings.Set(FrameTag,Frame,EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
    Settings.Set(MemoryTag,Memory,EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
    Settings.Set(BlockTag,bAdmissionBlocked,EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
    Settings.bAllowJoinInProgress=!bAdmissionBlocked;
}
void UNexusSessionSubsystem::PublishTelemetry()
{
    if (bBusy || UpdateHandle.IsValid() || !Sessions.IsValid()) return;
    const auto* Existing=Sessions->GetSessionSettings(NAME_GameSession);
    if (!Existing) return;
    FOnlineSessionSettings Settings=*Existing;
    SetTelemetry(Settings);
    UpdateHandle=Sessions->AddOnUpdateSessionCompleteDelegate_Handle(FOnUpdateSessionCompleteDelegate::CreateUObject(this,&UNexusSessionSubsystem::OnUpdate));
    if (!Sessions->UpdateSession(NAME_GameSession,Settings,true))
    {
        if (UpdateHandle.IsValid()) Sessions->ClearOnUpdateSessionCompleteDelegate_Handle(UpdateHandle);
        UpdateHandle.Reset();
        UE_LOG(LogTemp,Warning,TEXT("NDN: LAN telemetry update rejected"));
    }
}
void UNexusSessionSubsystem::OnUpdate(FName Name,bool bOk)
{
    if (Name!=NAME_GameSession) return;
    if (Sessions.IsValid() && UpdateHandle.IsValid()) Sessions->ClearOnUpdateSessionCompleteDelegate_Handle(UpdateHandle);
    UpdateHandle.Reset();
    if (!bOk) UE_LOG(LogTemp,Warning,TEXT("NDN: LAN telemetry update failed"));
}
FString UNexusSessionSubsystem::LocalMetrics() const
{
    const FString Frame=NexusHostPolicy::ValidFrame(Metrics.P95FrameMs)?FString::Printf(TEXT("%.1f ms"),Metrics.P95FrameMs):TEXT("?");
    const FString Ram=NexusHostPolicy::ValidMemory(Metrics.AvailableGiB)?FString::Printf(TEXT("%.1f GiB"),Metrics.AvailableGiB):TEXT("?");
    return FString::Printf(TEXT("P95 %s | RAM %s | %s"),*Frame,*Ram,
        bAdmissionBlocked?TEXT("SURCHARGE"):(NexusHostPolicy::Ready(Metrics)?TEXT("MESURE OK"):TEXT("MESURE EN COURS")));
}
int32 UNexusSessionSubsystem::CandidateScore(const FOnlineSessionSearchResult& R) const
{
    int32 Frame=-1, Memory=-1; bool bBlocked=true;
    const auto& Settings=R.Session.SessionSettings;
    if (!Settings.Get(FrameTag,Frame) || !Settings.Get(MemoryTag,Memory) || !Settings.Get(BlockTag,bBlocked)) return -1;
    return NexusHostPolicy::Score({Frame/10.0,Memory/1024.0},R.PingInMs,bBlocked);
}
int32 UNexusSessionSubsystem::BestCandidate() const
{
    if (FPlatformTime::Seconds()-LastSearchAt>30.0) return INDEX_NONE;
    int32 Best=INDEX_NONE, BestScore=-1;
    const auto& R=Results();
    for (int32 I=0;I<R.Num();++I)
    {
        const int32 Score=CandidateScore(R[I]);
        if (Score>BestScore) { BestScore=Score; Best=I; }
    }
    return Best;
}
void UNexusSessionSubsystem::JoinBest()
{
    const int32 Best=BestCandidate();
    if (Best==INDEX_NONE) { Status=TEXT("Aucun hote mesure disponible : rechercher de nouveau."); return; }
    Join(Best);
}

bool UNexusSessionSubsystem::CanVolunteer() const
{
    return NexusHostPolicy::Ready(Metrics) && !bAdmissionBlocked;
}
bool UNexusSessionSubsystem::StoreCheckpoint(const FNexusCheckpoint& C)
{
    if (!C.IsValid()) { Status=TEXT("Point de reprise invalide."); return false; }
    auto* Save=Cast<UNexusMigrationSave>(UGameplayStatics::CreateSaveGameObject(UNexusMigrationSave::StaticClass()));
    if (!Save) return false;
    Save->Checkpoint=C;
    const bool bOk=UGameplayStatics::SaveGameToSlot(Save,MigrationSlot,0);
    Status=bOk?TEXT("Point de reprise enregistre. Attendre arret de l'ancien hote."):TEXT("Echec sauvegarde locale.");
    return bOk;
}
void UNexusSessionSubsystem::ResumeCheckpoint()
{
    if (!Prepare() || !GetWorld()) return;
    if (GetWorld()->GetNetMode()!=NM_Standalone || Sessions->GetNamedSession(NAME_GameSession))
    { Status=TEXT("Quitter l'ancienne partie et revenir en solo."); return; }
    if (!CanVolunteer()) { Status=TEXT("Mesures insuffisantes ou PC surcharge."); return; }
    auto* Save=Cast<UNexusMigrationSave>(UGameplayStatics::LoadGameFromSlot(MigrationSlot,0));
    if (!Save || !Save->Checkpoint.IsValid())
    { Status=TEXT("Aucun point de reprise valide."); return; }
    PendingRestore=Save;
    bRestorePropsTaken=false;
    bRestorePositionPending=true;
    Host();
}
bool UNexusSessionSubsystem::TakeRestoreProps(TArray<FNexusPropCheckpoint>& Out)
{
    if (!GetWorld() || GetWorld()->GetNetMode()!=NM_ListenServer ||
        !PendingRestore || bRestorePropsTaken || !PendingRestore->Checkpoint.IsValid()) return false;
    Out=PendingRestore->Checkpoint.Props;
    bRestorePropsTaken=true;
    return true;
}
void UNexusSessionSubsystem::RestoreHostPosition(APawn* Pawn)
{
    if (!Pawn || !Pawn->HasAuthority() || !Pawn->IsLocallyControlled() ||
        !GetWorld() || GetWorld()->GetNetMode()!=NM_ListenServer || !bRestorePropsTaken ||
        !bRestorePositionPending || !PendingRestore) return;
    bRestorePositionPending=false;
    const FTransform T=PendingRestore->Checkpoint.SuccessorTransform;
    const bool bOk=Pawn->TeleportTo(T.GetLocation(),FRotator(0,T.Rotator().Yaw,0),false,false);
    Status=bOk?TEXT("Point de reprise applique."):TEXT("Objets restaures ; position bloquee, depart normal.");
    PendingRestore=nullptr;
}
