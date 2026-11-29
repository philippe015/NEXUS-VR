#include "NexusVRGameMode.h"
#include "NexusVRCharacter.h"
#include "NexusSessionSubsystem.h"
#include "Engine/Canvas.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void ANexusVRHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* Character = PlayerOwner ? Cast<ANexusVRCharacter>(PlayerOwner->GetPawn()) : nullptr;
    if (!Canvas || !Character) return;
    if (Character->IsVRStartupPending())
    {
        DrawText(TEXT("VR demandee, mais OpenXR ou le rendu stereo ne demarre pas.\nVerifiez le runtime SteamVR/Meta Quest Link et consultez le journal."),
            FLinearColor::Yellow, 24.f, 24.f);
        return;
    }
    if (!Character->UsesDesktopControls()) return;

    const float X = Canvas->ClipX * .5f;
    const float Y = Canvas->ClipY * .5f;
    DrawRect(FLinearColor(0.f, 0.f, 0.f, .65f), X - 3.f, Y - 3.f, 6.f, 6.f);
    DrawRect(FLinearColor::White, X - 1.f, Y - 1.f, 2.f, 2.f);
}

ANexusVRGameMode::ANexusVRGameMode()
{
    DefaultPawnClass = ANexusVRCharacter::StaticClass();
    HUDClass = ANexusVRHUD::StaticClass();
}

void ANexusVRGameMode::PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& UniqueId,FString& ErrorMessage)
{
    Super::PreLogin(Options,Address,UniqueId,ErrorMessage);
    if (!ErrorMessage.IsEmpty() || GetNetMode()!=NM_ListenServer) return;
    if (auto* GI=GetGameInstance())
        if (auto* S=GI->GetSubsystem<UNexusSessionSubsystem>())
            if (S->IsHostAdmissionBlocked()) ErrorMessage=TEXT("NEXUS_HOST_OVERLOADED");
}
