#include "NexusVRGameMode.h"
#include "NexusVRCharacter.h"
#include "NexusSessionSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

ANexusVRGameMode::ANexusVRGameMode()
{
    DefaultPawnClass = ANexusVRCharacter::StaticClass();
}

void ANexusVRGameMode::PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& UniqueId,FString& ErrorMessage)
{
    Super::PreLogin(Options,Address,UniqueId,ErrorMessage);
    if (!ErrorMessage.IsEmpty() || GetNetMode()!=NM_ListenServer) return;
    if (auto* GI=GetGameInstance())
        if (auto* S=GI->GetSubsystem<UNexusSessionSubsystem>())
            if (S->IsHostAdmissionBlocked()) ErrorMessage=TEXT("NEXUS_HOST_OVERLOADED");
}
