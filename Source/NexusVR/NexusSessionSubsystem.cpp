#include "NexusSessionSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

namespace
{
    const FName NexusTag(TEXT("NEXUS_BUILD"));
    const FString BuildTag(TEXT("0.1.3-dev"));
    const FName MapName(TEXT("/Game/NexusVR/Maps/VRTest"));
}
bool UNexusSessionSubsystem::Prepare()
{
    if (bBusy) return false;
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
    FOnlineSessionSettings Settings;
    Settings.bIsLANMatch=true; Settings.bShouldAdvertise=true;
    Settings.bAllowJoinInProgress=true; Settings.NumPublicConnections=2;
    Settings.bIsDedicated=false; Settings.bUsesPresence=false;
    Settings.Set(NexusTag,BuildTag,EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
    bBusy=true; Status=TEXT("Creation de la partie...");
    CreateHandle=Sessions->AddOnCreateSessionCompleteDelegate_Handle(FOnCreateSessionCompleteDelegate::CreateUObject(this,&UNexusSessionSubsystem::OnCreate));
    if (!Sessions->CreateSession(0,NAME_GameSession,Settings)) { ClearDelegates(); bBusy=false; Status=TEXT("Creation refusee."); }
}
void UNexusSessionSubsystem::OnCreate(FName Name,bool bOk)
{
    if (Name!=NAME_GameSession) return;
    ClearDelegates(); bBusy=false;
    Status=bOk?TEXT("Partie LAN creee."):TEXT("Echec de creation.");
    if (bOk && GetWorld()) UGameplayStatics::OpenLevel(GetWorld(),MapName,true,TEXT("listen"));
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
    Search->SearchResults.Sort([](const FOnlineSessionSearchResult& A,const FOnlineSessionSearchResult& B){ return A.PingInMs<B.PingInMs; });
    Status=FString::Printf(TEXT("%d partie(s) LAN disponible(s)."),Search->SearchResults.Num());
}
void UNexusSessionSubsystem::Join(int32 Index)
{
    if (!Prepare()) return;
    if (GetWorld()->GetNetMode()!=NM_Standalone || Sessions->GetNamedSession(NAME_GameSession))
    { Status=TEXT("Retourner en solo avant de rejoindre."); return; }
    if (!Results().IsValidIndex(Index)) { Status=TEXT("Actualiser les parties LAN."); return; }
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
    if (bBusy) return;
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
    Status=TEXT("Mode solo."); Search.Reset();
    if (GetWorld()) UGameplayStatics::OpenLevel(GetWorld(),MapName,true);
}
