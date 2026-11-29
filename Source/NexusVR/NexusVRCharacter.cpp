#include "NexusVRCharacter.h"
#include "NexusBugReportSubsystem.h"
#include "NexusSessionSubsystem.h"
#include "NexusNetworkProp.h"
#include "Components/TextRenderComponent.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerState.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformProperties.h"
#include "HAL/PlatformMemory.h"
#include "Misc/EngineVersion.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/ConfigCacheIni.h"
#include "Algo/Reverse.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "IXRTrackingSystem.h"
#include "StereoRendering.h"
#include "Engine/LocalPlayer.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "EnhancedInputComponent.h"
#include "EnhancedPlayerInput.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "MotionControllerComponent.h"
#include "NavigationSystem.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogNexusMotionController, Log, All);

namespace
{
    constexpr float WalkSpeed = 160.f;
    constexpr float StickDeadZone = .2f;
    constexpr float GripReleaseThreshold = .35f;

    float GripPressure(const FInputActionValue& Value)
    {
        return Value.GetValueType() == EInputActionValueType::Boolean
            ? (Value.Get<bool>() ? 1.f : 0.f) : Value.Get<float>();
    }
    constexpr TCHAR LocomotionSection[] = TEXT("NexusVR.Locomotion");

    float ScaleMovementAxis(float Input)
    {
        const float Magnitude = FMath::Clamp((FMath::Abs(Input) - StickDeadZone) / (1.f - StickDeadZone), 0.f, 1.f);
        return FMath::Sign(Input) * Magnitude;
    }

    constexpr float SprintSpeed = 340.f;
}

ANexusVRCharacter::ANexusVRCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    SetReplicateMovement(true);
    SetNetUpdateFrequency(30.f);
    SetMinNetUpdateFrequency(15.f);
    GetCapsuleComponent()->InitCapsuleSize(34.f, 88.f);
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
    GetCharacterMovement()->MaxWalkSpeedCrouched = 100.f;
    GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
    VROrigin = CreateDefaultSubobject<USceneComponent>(TEXT("VROrigin"));
    VROrigin->SetupAttachment(GetCapsuleComponent());
    VROrigin->SetRelativeLocation(FVector(0,0,-88.f));
    HMD = CreateDefaultSubobject<UCameraComponent>(TEXT("HMD"));
    HMD->SetupAttachment(VROrigin);
    HMD->bLockToHmd = true;
    HMD->bUsePawnControlRotation = false;
    LeftHand = CreateDefaultSubobject<UMotionControllerComponent>(TEXT("LeftHand"));
    LeftHand->SetupAttachment(VROrigin);
    LeftHand->SetTrackingMotionSource(FName(TEXT("Left")));
    RightHand = CreateDefaultSubobject<UMotionControllerComponent>(TEXT("RightHand"));
    RightHand->SetupAttachment(VROrigin);
    RightHand->SetTrackingMotionSource(FName(TEXT("Right")));
    RightAim = CreateDefaultSubobject<UMotionControllerComponent>(TEXT("RightAim"));
    RightAim->SetupAttachment(VROrigin);
    RightAim->SetTrackingMotionSource(FName(TEXT("RightAim")));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> HandMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> MarkerMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> ArcMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto BuildHand = [this](UMotionControllerComponent* Parent, const TCHAR* Prefix,
        TArray<TObjectPtr<UStaticMeshComponent>>& Parts, float Side)
    {
        auto AddPart = [this, Parent, &Parts](const FString& Name, const FVector& Location,
            const FVector& Scale)
        {
            auto* Part = CreateDefaultSubobject<UStaticMeshComponent>(*Name);
            Part->SetupAttachment(Parent);
            Part->SetStaticMesh(HandMesh.Object);
            Part->SetRelativeLocation(Location);
            Part->SetRelativeScale3D(Scale);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCastShadow(false);
            Parts.Add(Part);
        };
        AddPart(FString(Prefix) + TEXT("Palm"), FVector(4.f, 0.f, 0.f), FVector(.10f, .075f, .022f));
        for (int32 Finger = 0; Finger < 4; ++Finger)
        {
            const float Y = (1.5f - Finger) * .027f;
            AddPart(FString::Printf(TEXT("%sFinger%d"), Prefix, Finger), FVector(12.f, Y, 0.f),
                FVector(.045f, .011f, .012f));
        }
        AddPart(FString(Prefix) + TEXT("Thumb"), FVector(3.f, Side * .066f, 0.f),
            FVector(.025f, .014f, .014f));
    };
    BuildHand(LeftHand, TEXT("LeftHand"), LeftHandMeshes, -1.f);
    BuildHand(RightHand, TEXT("RightHand"), RightHandMeshes, 1.f);
    for (int32 Segment = 0; Segment < 16; ++Segment)
    {
        auto* Arc = CreateDefaultSubobject<UStaticMeshComponent>(
            *FString::Printf(TEXT("TeleportArc%d"), Segment));
        Arc->SetupAttachment(RightAim);
        Arc->SetStaticMesh(ArcMesh.Object);
        Arc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Arc->SetCastShadow(false);
        Arc->SetVisibility(false);
        TeleportArcMeshes.Add(Arc);
    }
    TeleportLandingMarker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TeleportLandingMarker"));
    TeleportLandingMarker->SetupAttachment(RightAim);
    TeleportLandingMarker->SetStaticMesh(MarkerMesh.Object);
    TeleportLandingMarker->SetRelativeScale3D(FVector(.18f));
    TeleportLandingMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TeleportLandingMarker->SetCastShadow(false);
    TeleportLandingMarker->SetVisibility(false);
    RemoteHead = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RemoteHead"));
    RemoteHead->SetupAttachment(HMD);
    RemoteHead->SetStaticMesh(MarkerMesh.Object);
    RemoteHead->SetRelativeScale3D(FVector(.22,.18,.24));
    RemoteHead->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RemoteHead->SetOwnerNoSee(true);
    RemoteHead->SetCastShadow(false);
    MenuText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("VRMenu"));
    MenuText->SetupAttachment(VROrigin);
    MenuText->SetAbsolute(true,true,false);
    MenuText->SetHorizontalAlignment(EHTA_Center);
    MenuText->SetVerticalAlignment(EVRTA_TextCenter);
    MenuText->SetWorldSize(4.f);
    MenuText->SetTextRenderColor(FColor(180,240,255));
    MenuText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    MenuText->SetVisibility(false);
    LeftHandle = CreateDefaultSubobject<UPhysicsHandleComponent>(TEXT("LeftHandle"));
    RightHandle = CreateDefaultSubobject<UPhysicsHandleComponent>(TEXT("RightHandle"));
}
void ANexusVRCharacter::PawnClientRestart()
{
    LoadDefaultInputAssets();
    Super::PawnClientRestart();
    LeftHand->SetComponentTickEnabled(true);
    RightHand->SetComponentTickEnabled(true);
    RightAim->SetComponentTickEnabled(true);
    bVRRequested = FParse::Param(FCommandLine::Get(), TEXT("vr"))
        && !FParse::Param(FCommandLine::Get(), TEXT("nohmd"));
    if (GConfig)
        GConfig->GetBool(LocomotionSection, TEXT("SmoothMovement"), bSmoothMovement, GGameUserSettingsIni);
    RefreshXRControlMode();
    if (auto* PC = Cast<APlayerController>(GetController()))
        if (auto* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
            if (Mapping) { Sub->RemoveMappingContext(Mapping); Sub->AddMappingContext(Mapping, 0); }
}

void ANexusVRCharacter::RefreshXRControlMode()
{
    const bool bUseXR = GEngine && GEngine->XRSystem.IsValid() && GetWorld()
        && GEngine->XRSystem->GetSystemName() == FName(TEXT("OpenXR"))
        && GEngine->XRSystem->IsHeadTrackingAllowedForWorld(*GetWorld())
        && GEngine->StereoRenderingDevice.IsValid()
        && GEngine->StereoRenderingDevice->IsStereoEnabled()
        && UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayConnected()
        && UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled();
    const bool bNewDesktopControls = !bVRRequested && !bUseXR;
    const bool bModeChanged = !bXRControlModeInitialized
        || bDesktopControls != bNewDesktopControls || bXRControlModeActive != bUseXR;
    bDesktopControls = bNewDesktopControls;
    if (bModeChanged)
    {
        HMD->bUsePawnControlRotation = bDesktopControls;
        HMD->SetRelativeLocation((bUseXR || bVRRequested)
            ? FVector::ZeroVector : FVector(0.0, 0.0, 160.0));
        LeftHand->SetVisibility(bUseXR, true);
        RightHand->SetVisibility(bUseXR, true);
        RightAim->SetVisibility(bUseXR, true);
        if (bUseXR)
            UHeadMountedDisplayFunctionLibrary::SetTrackingOrigin(EHMDTrackingOrigin::LocalFloor);
        bXRControlModeInitialized = true;
        bXRControlModeActive = bUseXR;
    }
    if (bModeChanged)
    {
        UE_LOG(LogTemp, Display, TEXT("NEXUS_XR_CONTROL_MODE %s"),
            bUseXR ? TEXT("OpenXR stereo active")
                : bVRRequested ? TEXT("VR requested; waiting for OpenXR headset and stereo")
                    : TEXT("desktop"));
    }
}

bool ANexusVRCharacter::IsVRStartupPending() const
{
    return bVRRequested && bDesktopControls == false
        && !(GEngine && GEngine->XRSystem.IsValid()
            && GEngine->XRSystem->GetSystemName() == FName(TEXT("OpenXR"))
            && GEngine->StereoRenderingDevice.IsValid()
            && GEngine->StereoRenderingDevice->IsStereoEnabled()
            && UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayConnected()
            && UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled());
}
void ANexusVRCharacter::UnPossessed()
{
    if (auto* PC = Cast<APlayerController>(GetController()))
        if (auto* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
            if (Mapping) Sub->RemoveMappingContext(Mapping);
    ApplyGrip(true,false); ApplyGrip(false,false); ResetTurn();
    StopDesktopSprint();
    bDesktopHolding = false;
    bLocalLeftGrip = bLocalRightGrip = false;
    bControllerWasTracked[0] = bControllerWasTracked[1] = false;
    bGripRequiresNeutral[0] = bGripRequiresNeutral[1] = false;
    Super::UnPossessed();
}
void ANexusVRCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
    ApplyGrip(true,false); ApplyGrip(false,false);
    Super::EndPlay(Reason);
}
void ANexusVRCharacter::LoadDefaultInputAssets()
{
    if (!Mapping) Mapping = LoadObject<UInputMappingContext>(nullptr,TEXT("/Game/NexusVR/Input/IMC_NexusVR.IMC_NexusVR"));
    if (!MoveForwardAction) MoveForwardAction = LoadObject<UInputAction>(nullptr,TEXT("/Game/NexusVR/Input/IA_MoveForward.IA_MoveForward"));
    if (!MoveRightAction) MoveRightAction = LoadObject<UInputAction>(nullptr,TEXT("/Game/NexusVR/Input/IA_MoveRight.IA_MoveRight"));
    if (!TurnAction) TurnAction = LoadObject<UInputAction>(nullptr,TEXT("/Game/NexusVR/Input/IA_Turn.IA_Turn"));
    if (!LeftGripAction) LeftGripAction = LoadObject<UInputAction>(nullptr,TEXT("/Game/NexusVR/Input/IA_LeftGrip.IA_LeftGrip"));
    if (!RightGripAction) RightGripAction = LoadObject<UInputAction>(nullptr,TEXT("/Game/NexusVR/Input/IA_RightGrip.IA_RightGrip"));
    if (!TeleportAction) TeleportAction = LoadObject<UInputAction>(nullptr,TEXT("/Game/NexusVR/Input/IA_Teleport.IA_Teleport"));
    if (!MenuAction) MenuAction = LoadObject<UInputAction>(nullptr,TEXT("/Game/NexusVR/Input/IA_Menu.IA_Menu"));
    if (!Mapping) UE_LOG(LogTemp,Warning,TEXT("NEXUS VR: run Scripts/setup_vr_test.py before testing."));
}
void ANexusVRCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    LoadDefaultInputAssets();
    auto* E = Cast<UEnhancedInputComponent>(Input);
    if (!E) { UE_LOG(LogTemp, Error, TEXT("NEXUS VR: Enhanced Input missing")); return; }
    if (MoveForwardAction) E->BindAction(MoveForwardAction, ETriggerEvent::Triggered, this, &ANexusVRCharacter::MoveForward);
    if (MoveRightAction) E->BindAction(MoveRightAction, ETriggerEvent::Triggered, this, &ANexusVRCharacter::MoveRight);
    if (TurnAction)
    {
        E->BindAction(TurnAction, ETriggerEvent::Triggered, this, &ANexusVRCharacter::SnapTurn);
        E->BindAction(TurnAction, ETriggerEvent::Completed, this, &ANexusVRCharacter::ResetTurn);
        E->BindAction(TurnAction, ETriggerEvent::Canceled, this, &ANexusVRCharacter::ResetTurn);
    }
    if (LeftGripAction)
    {
        E->BindAction(LeftGripAction, ETriggerEvent::Triggered, this, &ANexusVRCharacter::GripLeft);
        E->BindAction(LeftGripAction, ETriggerEvent::Completed, this, &ANexusVRCharacter::ReleaseLeft);
        E->BindAction(LeftGripAction, ETriggerEvent::Canceled, this, &ANexusVRCharacter::ReleaseLeft);
    }
    if (RightGripAction)
    {
        E->BindAction(RightGripAction, ETriggerEvent::Triggered, this, &ANexusVRCharacter::GripRight);
        E->BindAction(RightGripAction, ETriggerEvent::Completed, this, &ANexusVRCharacter::ReleaseRight);
        E->BindAction(RightGripAction, ETriggerEvent::Canceled, this, &ANexusVRCharacter::ReleaseRight);
    }
    if (MenuAction) E->BindAction(MenuAction,ETriggerEvent::Started,this,&ANexusVRCharacter::ToggleMenu);
    Input->BindKey(EKeys::M,IE_Pressed,this,&ANexusVRCharacter::ToggleMenu);
    Input->BindKey(EKeys::Up,IE_Pressed,this,&ANexusVRCharacter::MenuPrevious);
    Input->BindKey(EKeys::Down,IE_Pressed,this,&ANexusVRCharacter::MenuNext);
    Input->BindKey(EKeys::Enter,IE_Pressed,this,&ANexusVRCharacter::MenuConfirm);
    Input->BindAxis(TEXT("NexusWalkForward"), this, &ANexusVRCharacter::WalkForward);
    Input->BindAxis(TEXT("NexusWalkRight"), this, &ANexusVRCharacter::WalkRight);
    Input->BindAxis(TEXT("NexusLookYaw"), this, &ANexusVRCharacter::LookYaw);
    Input->BindAxis(TEXT("NexusLookPitch"), this, &ANexusVRCharacter::LookPitch);
    Input->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ANexusVRCharacter::PressDesktopGrab);
    Input->BindKey(EKeys::LeftMouseButton, IE_Released, this, &ANexusVRCharacter::ReleaseDesktopGrab);
    Input->BindKey(EKeys::LeftShift, IE_Pressed, this, &ANexusVRCharacter::StartDesktopSprint);
    Input->BindKey(EKeys::LeftShift, IE_Released, this, &ANexusVRCharacter::StopDesktopSprint);
    Input->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ANexusVRCharacter::StartDesktopJump);
    Input->BindKey(EKeys::SpaceBar, IE_Released, this, &ANexusVRCharacter::StopJumping);
    Input->BindKey(EKeys::LeftControl, IE_Pressed, this, &ANexusVRCharacter::StartDesktopCrouch);
    Input->BindKey(EKeys::LeftControl, IE_Released, this, &ANexusVRCharacter::StopDesktopCrouch);
    if (TeleportAction)
    {
        E->BindAction(TeleportAction, ETriggerEvent::Started, this, &ANexusVRCharacter::BeginTeleportAim);
        E->BindAction(TeleportAction, ETriggerEvent::Completed, this, &ANexusVRCharacter::TryTeleport);
        E->BindAction(TeleportAction, ETriggerEvent::Canceled, this, &ANexusVRCharacter::EndTeleportAim);
    }
}
void ANexusVRCharacter::MoveForward(const FInputActionValue& V)
{
    if (!bMenuOpen && bXRControlModeActive && bSmoothMovement)
        AddMovementInput(FRotator(0, HMD->GetComponentRotation().Yaw, 0).Vector(), ScaleMovementAxis(V.Get<float>()));
}
void ANexusVRCharacter::WalkForward(float Value)
{
    if (bDesktopControls && !bMenuOpen && Controller && !FMath::IsNearlyZero(Value))
        AddMovementInput(FRotator(0.f, GetControlRotation().Yaw, 0.f).Vector(), FMath::Clamp(Value, -1.f, 1.f));
}
void ANexusVRCharacter::WalkRight(float Value)
{
    if (bDesktopControls && !bMenuOpen && Controller && !FMath::IsNearlyZero(Value))
        AddMovementInput(FRotator(0.f, GetControlRotation().Yaw + 90.f, 0.f).Vector(), FMath::Clamp(Value, -1.f, 1.f));
}
void ANexusVRCharacter::LookYaw(float Value)
{
    if (bDesktopControls) AddControllerYawInput(Value);
}
void ANexusVRCharacter::LookPitch(float Value)
{
    if (bDesktopControls) AddControllerPitchInput(Value);
}
void ANexusVRCharacter::StartDesktopSprint()
{
    // A speed change needs movement prediction before enabling it for remote clients.
    if (bDesktopControls && !bMenuOpen && GetNetMode() == NM_Standalone)
        GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
}
void ANexusVRCharacter::StopDesktopSprint()
{
    if (bDesktopControls && GetNetMode() == NM_Standalone)
        GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}
void ANexusVRCharacter::StartDesktopJump()
{
    if (bDesktopControls && !bMenuOpen) Jump();
}
void ANexusVRCharacter::StartDesktopCrouch()
{
    if (bDesktopControls && !bMenuOpen) Crouch();
}
void ANexusVRCharacter::StopDesktopCrouch()
{
    if (bDesktopControls) UnCrouch();
}
void ANexusVRCharacter::MoveRight(const FInputActionValue& V)
{
    if (!bMenuOpen && bXRControlModeActive && bSmoothMovement)
        AddMovementInput(FRotator(0, HMD->GetComponentRotation().Yaw + 90.f, 0).Vector(), ScaleMovementAxis(V.Get<float>()));
}
void ANexusVRCharacter::ResetTurn() { bTurnLatched = false; }
void ANexusVRCharacter::SnapTurn(const FInputActionValue& V)
{
    const float X = V.Get<float>();
    if (FMath::Abs(X)<0.25f) { ResetTurn(); return; }
    if (bTurnLatched || FMath::Abs(X)<0.7f) return;
    bTurnLatched = true;
    if (bMenuOpen) { MenuIndex=(MenuIndex+(X>0.f?1:-1)+MenuCount())%MenuCount(); RefreshMenu(); return; }
    if (HasAuthority()) ApplySnap(FMath::Sign(X));
    else ServerSnap(X > 0.f);
}
void ANexusVRCharacter::ApplySnap(float Sign)
{
    if (!HasAuthority() || (!IsLocallyControlled() && !HasFreshPose())) return;
    const double Now = GetWorld()->GetTimeSeconds();
    if (Now - LastTurnTime < .25) return;
    LastTurnTime = Now;
    const FVector Pivot = HMD->GetComponentLocation();
    const FRotator Delta(0,Sign*SnapDegrees,0);
    const FVector Offset = GetActorLocation()-Pivot;
    FVector Destination = Pivot+Delta.RotateVector(Offset);
    Destination.Z = GetActorLocation().Z;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(NexusSnap),false,this);
    const auto* C = GetCapsuleComponent();
    const FCollisionShape Shape = FCollisionShape::MakeCapsule(C->GetScaledCapsuleRadius(),C->GetScaledCapsuleHalfHeight());
    FHitResult Hit;
    if (GetWorld()->SweepSingleByChannel(Hit,GetActorLocation(),Destination,FQuat::Identity,ECC_Pawn,Shape,Query)) return;
    SetActorLocationAndRotation(Destination, GetActorRotation()+Delta, false, nullptr, ETeleportType::TeleportPhysics);
}
void ANexusVRCharacter::TryTeleport()
{
    if (bMenuOpen) { ConfirmMenu(); EndTeleportAim(); return; }
    EndTeleportAim();
    if (!RightAim->IsTracked()) return;
    if (HasAuthority()) ApplyTeleport();
    else ServerTeleport();
}
void ANexusVRCharacter::BeginTeleportAim()
{
    if (bMenuOpen || bDesktopControls || !RightAim->IsTracked()) return;
    bTeleportAiming = true;
    UpdateTeleportPreview();
}
void ANexusVRCharacter::EndTeleportAim()
{
    bTeleportAiming = false;
    bTeleportDestinationValid = false;
    for (UStaticMeshComponent* Segment : TeleportArcMeshes) if (Segment) Segment->SetVisibility(false);
    if (TeleportLandingMarker) TeleportLandingMarker->SetVisibility(false);
}
void ANexusVRCharacter::UpdateTeleportPreview()
{
    if (!bTeleportAiming || !RightAim->IsTracked()) { EndTeleportAim(); return; }
    constexpr float StepSeconds = .045f;
    constexpr float LaunchSpeed = 650.f;
    constexpr float Gravity = 980.f;
    const FVector Start = RightAim->GetComponentLocation();
    const FVector Velocity = RightAim->GetForwardVector() * LaunchSpeed;
    FVector Previous = Start;
    FHitResult LandingHit;
    bool bHit = false;
    int32 VisibleSegments = 0;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(NexusTeleportPreview), false, this);
    for (int32 Index = 1; Index <= TeleportArcMeshes.Num(); ++Index)
    {
        const float Time = StepSeconds * Index;
        const FVector Point = Start + Velocity * Time + FVector(0.f, 0.f, -.5f * Gravity * Time * Time);
        FHitResult Hit;
        if (GetWorld()->LineTraceSingleByChannel(Hit, Previous, Point, ECC_Visibility, Query))
        {
            LandingHit = Hit;
            bHit = true;
        }
        if (VisibleSegments < TeleportArcMeshes.Num())
        {
            UStaticMeshComponent* Segment = TeleportArcMeshes[VisibleSegments++];
            const FVector Delta = (bHit ? Hit.ImpactPoint : Point) - Previous;
            Segment->SetWorldLocation((Previous + (bHit ? Hit.ImpactPoint : Point)) * .5f);
            Segment->SetWorldRotation(FQuat::FindBetweenNormals(FVector::UpVector, Delta.GetSafeNormal()).Rotator());
            Segment->SetWorldScale3D(FVector(.018f, .018f, Delta.Size() / 100.f));
            Segment->SetVisibility(true);
        }
        Previous = bHit ? Hit.ImpactPoint : Point;
        if (bHit) break;
    }
    for (int32 Index = VisibleSegments; Index < TeleportArcMeshes.Num(); ++Index)
        TeleportArcMeshes[Index]->SetVisibility(false);
    auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    FNavLocation NavPoint;
    const bool bOnNav = bHit && Nav && Nav->ProjectPointToNavigation(
        LandingHit.ImpactPoint, NavPoint, FVector(35.f, 35.f, 80.f));
    const bool bTaggedTestFloor = bHit && LandingHit.GetComponent() &&
        LandingHit.GetComponent()->ComponentHasTag(TEXT("NexusTestFloor"));
    bTeleportDestinationValid = bHit && LandingHit.ImpactNormal.Z >= .7f && (bOnNav || bTaggedTestFloor);
    if (TeleportLandingMarker)
    {
        TeleportLandingMarker->SetWorldLocation(bOnNav ? NavPoint.Location : LandingHit.ImpactPoint);
        TeleportLandingMarker->SetVisibility(bTeleportDestinationValid);
    }
}
void ANexusVRCharacter::ApplyTeleport()
{
    if (!HasAuthority() || !HandTracked(RightAim)) return;
    const double Now = GetWorld()->GetTimeSeconds();
    if (Now - LastTeleportTime < .5) return;
    LastTeleportTime = Now;
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(NexusTeleport),false,this);
    if (!GetWorld()->LineTraceSingleByChannel(Hit,RightAim->GetComponentLocation(),RightAim->GetComponentLocation()+RightAim->GetForwardVector()*TeleportRange,ECC_Visibility,Query)) return;
    if (Hit.ImpactNormal.Z < 0.7f) return;
    auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    FNavLocation Point;
    const bool bOnNav = Nav && Nav->ProjectPointToNavigation(Hit.ImpactPoint,Point,FVector(35,35,80));
    if (!bOnNav)
    {
        // Only the explicitly tagged, flat test floor can bypass the navmesh.
        if (!Hit.GetComponent() || !Hit.GetComponent()->ComponentHasTag(TEXT("NexusTestFloor"))) return;
        Point.Location = Hit.ImpactPoint;
    }
    FVector HeadOffset = HMD->GetComponentLocation()-GetActorLocation(); HeadOffset.Z=0;
    const auto* C = GetCapsuleComponent();
    FVector Destination = Point.Location-HeadOffset+FVector(0,0,C->GetScaledCapsuleHalfHeight()+2.f);
    const FCollisionShape Shape = FCollisionShape::MakeCapsule(C->GetScaledCapsuleRadius(),C->GetScaledCapsuleHalfHeight());
    if (GetWorld()->OverlapBlockingTestByChannel(Destination,FQuat::Identity,ECC_Pawn,Shape,Query)) return;
    // Prototype: do not teleport while carrying physics objects.
    if (LeftHandle->GetGrabbedComponent() || RightHandle->GetGrabbedComponent()) return;
    if (TeleportTo(Destination,GetActorRotation())) GetCharacterMovement()->StopMovementImmediately();
}
void ANexusVRCharacter::TryGrab(UMotionControllerComponent* Hand, UPhysicsHandleComponent* Handle, UPhysicsHandleComponent* Other)
{
    if (!HasAuthority() || !HandTracked(Hand) || Handle->GetGrabbedComponent()) return;
    const FVector Pos=Hand->GetComponentLocation();
    TArray<FOverlapResult> Hits;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(NexusGrab),false,this);
    FCollisionObjectQueryParams Objects(ECC_PhysicsBody);
    GetWorld()->OverlapMultiByObjectType(Hits,Pos,FQuat::Identity,Objects,FCollisionShape::MakeSphere(GrabRadius),Params);
    UPrimitiveComponent* Best=nullptr;
    float BestDist=MAX_flt;
    for (const auto& Hit : Hits)
    {
        auto* P=Hit.GetComponent();
        if (P==Other->GetGrabbedComponent() || !CanGrab(P)) continue;
        FHitResult Obstruction;
        FCollisionQueryParams ReachQuery(SCENE_QUERY_STAT(NexusReach),false,this);
        ReachQuery.AddIgnoredActor(P->GetOwner());
        if (GetWorld()->LineTraceSingleByChannel(Obstruction,HMD->GetComponentLocation(),Pos,ECC_Visibility,ReachQuery)) continue;
        const float Dist=FVector::DistSquared(P->GetComponentLocation(),Pos);
        if (Dist<BestDist) { Best=P; BestDist=Dist; }
    }
    if (Best) Handle->GrabComponentAtLocationWithRotation(Best,NAME_None,Pos,Hand->GetComponentRotation());
}
bool ANexusVRCharacter::CanGrab(const UPrimitiveComponent* Component) const
{
    if (!IsValid(Component) || !Component->IsSimulatingPhysics() || Component->GetMass() > 25.f
        || (!Component->ComponentHasTag(TEXT("NexusGrabbable"))
            && !Component->ComponentHasTag(TEXT("NexusInteractableDoor")))) return false;
    for (TActorIterator<ANexusVRCharacter> It(GetWorld()); It; ++It)
    {
        if (It->LeftHandle->GetGrabbedComponent() == Component || It->RightHandle->GetGrabbedComponent() == Component)
            return false;
    }
    return true;
}
void ANexusVRCharacter::PressDesktopGrab()
{
    if (!bDesktopControls || bMenuOpen) return;
    if (HasAuthority()) ApplyDesktopGrab(true);
    else ServerDesktopGrab(true);
}
void ANexusVRCharacter::ReleaseDesktopGrab()
{
    if (!bDesktopControls) return;
    if (HasAuthority()) ApplyDesktopGrab(false);
    else ServerDesktopGrab(false);
}
void ANexusVRCharacter::ServerDesktopGrab_Implementation(bool bPressed)
{
    ApplyDesktopGrab(bPressed);
}
void ANexusVRCharacter::ApplyDesktopGrab(bool bPressed)
{
    if (!bPressed)
    {
        if (bDesktopHolding) RightHandle->ReleaseComponent();
        bDesktopHolding = false;
        return;
    }
    if (RightHandle->GetGrabbedComponent()
        || (IsLocallyControlled() ? !bDesktopControls
            : !HasFreshPose() || NetPose.bLeftTracked || NetPose.bRightTracked || NetPose.bAimTracked))
        return;
    const double Now = GetWorld()->GetTimeSeconds();
    if (Now - LastDesktopGrab < .15) return;
    LastDesktopGrab = Now;

    const FVector Origin = HMD->GetComponentLocation();
    const FRotator Rotation = IsLocallyControlled() ? GetControlRotation() : HMD->GetComponentRotation();
    FCollisionQueryParams Params(SCENE_QUERY_STAT(NexusDesktopGrab), false, this);
    FHitResult Hit;
    if (!GetWorld()->LineTraceSingleByChannel(Hit, Origin, Origin + Rotation.Vector() * 300.f, ECC_Visibility, Params)
        || !CanGrab(Hit.GetComponent())) return;

    DesktopHoldDistance = FMath::Max(Hit.Distance, 45.f);
    RightHandle->GrabComponentAtLocationWithRotation(Hit.GetComponent(), Hit.BoneName, Hit.ImpactPoint, Rotation);
    bDesktopHolding = RightHandle->GetGrabbedComponent() != nullptr;
}
void ANexusVRCharacter::UpdateDesktopGrab()
{
    auto* Component = RightHandle->GetGrabbedComponent();
    if (!IsValid(Component) || (!IsLocallyControlled() && !HasFreshPose()))
    {
        ApplyDesktopGrab(false);
        return;
    }
    const FVector Origin = HMD->GetComponentLocation();
    const FRotator Rotation = IsLocallyControlled() ? GetControlRotation() : HMD->GetComponentRotation();
    const FVector Direction = Rotation.Vector();
    FCollisionQueryParams Params(SCENE_QUERY_STAT(NexusDesktopHold), false, this);
    Params.AddIgnoredActor(Component->GetOwner());
    FHitResult Hit;
    float Distance = DesktopHoldDistance;
    if (GetWorld()->SweepSingleByChannel(Hit, Origin, Origin + Direction * Distance,
        FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(10.f), Params))
        Distance = FMath::Max(0.f, Hit.Distance);
    RightHandle->SetTargetLocationAndRotation(Origin + Direction * Distance, Rotation);
}
void ANexusVRCharacter::UpdateGrab(UMotionControllerComponent* Hand, UPhysicsHandleComponent* Handle)
{
    UPrimitiveComponent* Component = Handle->GetGrabbedComponent();
    if (!Component) return;
    if (!HandTracked(Hand) || !IsValid(Component) || !Component->IsSimulatingPhysics())
    {
        Handle->ReleaseComponent();
        if (IsLocallyControlled())
        {
            const bool bLeft = Hand == LeftHand.Get();
            UE_LOG(LogNexusMotionController, Warning, TEXT("Grip recovered: invalid tracking or physics (%s)."), bLeft ? TEXT("left") : TEXT("right"));
            RecoverLocalGrip(bLeft);
        }
        return;
    }
    Handle->SetTargetLocationAndRotation(Hand->GetComponentLocation(),Hand->GetComponentRotation());
}
void ANexusVRCharacter::GripLeft(const FInputActionValue& V)
{
    const float Pressure = GripPressure(V);
    if (Pressure >= .55f) SendGrip(true,true);
    else if (Pressure < GripReleaseThreshold) SendGrip(true,false);
}
void ANexusVRCharacter::GripRight(const FInputActionValue& V)
{
    const float Pressure = GripPressure(V);
    if (Pressure >= .55f) SendGrip(false,true);
    else if (Pressure < GripReleaseThreshold) SendGrip(false,false);
}
void ANexusVRCharacter::ReleaseLeft(){SendGrip(true,false);}
void ANexusVRCharacter::ReleaseRight(){SendGrip(false,false);}
void ANexusVRCharacter::SendGrip(bool bLeft, bool bPressed)
{
    const int32 Index = bLeft ? 0 : 1;
    UMotionControllerComponent* Hand = bLeft ? LeftHand.Get() : RightHand.Get();
    if (bPressed && (bMenuOpen || !bXRControlModeActive || bGripRequiresNeutral[Index] || !Hand->IsTracked())) return;
    if (!bPressed && !bLeft && bDesktopHolding) return;
    bool& bPrevious = bLeft ? bLocalLeftGrip : bLocalRightGrip;
    if (bPrevious == bPressed)
    {
        UPhysicsHandleComponent* Handle = bLeft ? LeftHandle.Get() : RightHandle.Get();
        if (!bPressed && HasAuthority() && Handle->GetGrabbedComponent())
            ApplyGrip(bLeft, false);
        return;
    }
    bPrevious = bPressed;
    SetHandGripVisual(bLeft, bPressed);
    if (HasAuthority()) ApplyGrip(bLeft,bPressed);
    else ServerGrip(bLeft,bPressed);
}
void ANexusVRCharacter::RecoverLocalGrip(bool bLeft)
{
    bGripRequiresNeutral[bLeft ? 0 : 1] = true;
    SendGrip(bLeft, false);
    if (!bLeft) EndTeleportAim();
}

void ANexusVRCharacter::RefreshLocalGrip(bool bLeft, const UEnhancedPlayerInput* Input)
{
    const int32 Index = bLeft ? 0 : 1;
    UMotionControllerComponent* Hand = bLeft ? LeftHand.Get() : RightHand.Get();
    const bool bTracked = bXRControlModeActive && Hand->IsTracked();
    Hand->SetVisibility(bTracked, true);
    if (!bTracked)
    {
        if (bControllerWasTracked[Index])
        {
            UE_LOG(LogNexusMotionController, Warning, TEXT("Controller tracking lost (%s); grip released."), bLeft ? TEXT("left") : TEXT("right"));
            RecoverLocalGrip(bLeft);
        }
        bControllerWasTracked[Index] = false;
        return;
    }
    if (!bControllerWasTracked[Index] && bGripRequiresNeutral[Index])
        UE_LOG(LogNexusMotionController, Log, TEXT("Controller tracking restored (%s)."), bLeft ? TEXT("left") : TEXT("right"));
    bControllerWasTracked[Index] = true;

    const UInputAction* Action = bLeft ? LeftGripAction.Get() : RightGripAction.Get();
    if (Input && Action && GripPressure(Input->GetActionValue(Action)) < GripReleaseThreshold)
    {
        SendGrip(bLeft, false);
        bGripRequiresNeutral[Index] = false;
    }
}

void ANexusVRCharacter::SetHandGripVisual(bool bLeft, bool bGripping)
{
    auto& Parts = bLeft ? LeftHandMeshes : RightHandMeshes;
    for (int32 Index = 1; Index <= 4 && Parts.IsValidIndex(Index); ++Index)
    {
        Parts[Index]->SetRelativeLocation(FVector(bGripping ? 5.f : 12.f,
            (1.5f - (Index - 1)) * .027f, bGripping ? -2.f : 0.f));
        Parts[Index]->SetRelativeRotation(FRotator(bGripping ? 38.f : 0.f, 0.f, 0.f));
    }
}
void ANexusVRCharacter::ApplyGrip(bool bLeft, bool bPressed)
{
    if (!HasAuthority()) return;
    auto* Handle = bLeft ? LeftHandle.Get() : RightHandle.Get();
    if (!bPressed) { Handle->ReleaseComponent(); return; }
    const double Now = GetWorld()->GetTimeSeconds();
    double& Last = LastGripPress[bLeft ? 0 : 1];
    if (!IsLocallyControlled() && Now-Last < .15) return;
    Last = Now;
    TryGrab(bLeft ? LeftHand.Get() : RightHand.Get(),Handle,bLeft ? RightHandle.Get() : LeftHandle.Get());
}
void ANexusVRCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(ANexusVRCharacter, NetPose, COND_SkipOwner);
}
FNexusTrackedPose ANexusVRCharacter::CapturePose() const
{
    FNexusTrackedPose P;
    P.Head=HMD->GetRelativeLocation(); P.HeadRot=HMD->GetRelativeRotation();
    P.Left=LeftHand->GetRelativeLocation(); P.LeftRot=LeftHand->GetRelativeRotation();
    P.Right=RightHand->GetRelativeLocation(); P.RightRot=RightHand->GetRelativeRotation();
    P.Aim=RightAim->GetRelativeLocation(); P.AimRot=RightAim->GetRelativeRotation();
    P.bLeftTracked=LeftHand->IsTracked(); P.bRightTracked=RightHand->IsTracked(); P.bAimTracked=RightAim->IsTracked();
    P.bLeftGripping=bLocalLeftGrip; P.bRightGripping=bLocalRightGrip;
    return P;
}
bool ANexusVRCharacter::AcceptPose(const FNexusTrackedPose& P)
{
    const double Now = GetWorld()->GetTimeSeconds();
    if (Now-LastPoseTime < .025) return false;
    auto Valid = [](const FVector& V,const FRotator& R) {
        return !V.ContainsNaN() && !R.ContainsNaN() && V.SizeSquared() <= FMath::Square(350.f) && V.Z >= -50.f && V.Z <= 300.f;
    };
    if (!Valid(P.Head,P.HeadRot) || !Valid(P.Left,P.LeftRot) || !Valid(P.Right,P.RightRot) || !Valid(P.Aim,P.AimRot)) return false;
    if ((P.bLeftTracked && FVector::DistSquared(P.Head,P.Left)>FMath::Square(160.f)) ||
        (P.bRightTracked && FVector::DistSquared(P.Head,P.Right)>FMath::Square(160.f)) ||
        (P.bAimTracked && (!P.bRightTracked || FVector::DistSquared(P.Right,P.Aim)>FMath::Square(50.f)))) return false;
    NetPose=P; LastPoseTime=Now;
    return true;
}
bool ANexusVRCharacter::HasFreshPose() const
{
    return GetWorld() && GetWorld()->GetTimeSeconds()-LastPoseTime < .5;
}
bool ANexusVRCharacter::HandTracked(const UMotionControllerComponent* Hand) const
{
    if (IsLocallyControlled()) return Hand->IsTracked();
    if (!HasFreshPose()) return false;
    return Hand==LeftHand.Get() ? NetPose.bLeftTracked :
        (Hand==RightHand.Get() ? NetPose.bRightTracked : NetPose.bAimTracked);
}
void ANexusVRCharacter::DisplayRemotePose(float Delta)
{
    const float Alpha = HasAuthority() ? 1.f : 1.f-FMath::Exp(-18.f*Delta);
    auto Apply = [Alpha](USceneComponent* C,const FVector& P,const FRotator& R) {
        C->SetRelativeLocationAndRotation(FMath::Lerp(C->GetRelativeLocation(),P,Alpha),
            FQuat::Slerp(C->GetRelativeRotation().Quaternion(),R.Quaternion(),Alpha).GetNormalized());
    };
    Apply(HMD,NetPose.Head,NetPose.HeadRot);
    Apply(LeftHand,NetPose.Left,NetPose.LeftRot);
    Apply(RightHand,NetPose.Right,NetPose.RightRot);
    Apply(RightAim,NetPose.Aim,NetPose.AimRot);
    LeftHand->SetVisibility(NetPose.bLeftTracked,true);
    RightHand->SetVisibility(NetPose.bRightTracked,true);
    SetHandGripVisual(true,NetPose.bLeftGripping);
    SetHandGripVisual(false,NetPose.bRightGripping);
}
void ANexusVRCharacter::ServerPose_Implementation(const FNexusTrackedPose& P)
{
    if (AcceptPose(P)) DisplayRemotePose(0.f);
}
void ANexusVRCharacter::ServerSnap_Implementation(bool bRight){ApplySnap(bRight?1.f:-1.f);}
void ANexusVRCharacter::ServerTeleport_Implementation(){ApplyTeleport();}
void ANexusVRCharacter::ServerGrip_Implementation(bool bLeft,bool bPressed){ApplyGrip(bLeft,bPressed);}
void ANexusVRCharacter::Tick(float Delta)
{
    Super::Tick(Delta);
    if (IsLocallyControlled())
    {
        RefreshXRControlMode();
        const auto* PC = Cast<APlayerController>(GetController());
        const auto* EnhancedInput = PC ? Cast<UEnhancedPlayerInput>(PC->PlayerInput) : nullptr;
        RefreshLocalGrip(true, EnhancedInput);
        RefreshLocalGrip(false, EnhancedInput);
        if (auto* GI=GetGameInstance())
            if (auto* Reports=GI->GetSubsystem<UNexusBugReportSubsystem>())
                Reports->RecordFrame(Delta,UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled(),
                    LeftHand && LeftHand->IsTracked(),RightHand && RightHand->IsTracked(),bLocalLeftGrip,bLocalRightGrip);
        if (bTeleportAiming) UpdateTeleportPreview();
        if (auto* GI=GetGameInstance())
            if (auto* S=GI->GetSubsystem<UNexusSessionSubsystem>()) { S->SampleLocalFrame(); S->RestoreHostPosition(this); }
        if (bMenuOpen)
        {
            MenuRefresh += Delta;
            if (MenuRefresh >= .25f) { MenuRefresh=0.f; RefreshMenu(); }
        }
        PoseAccumulator += Delta;
        if (PoseAccumulator >= .05f)
        {
            PoseAccumulator = 0.f;
            const FNexusTrackedPose P = CapturePose();
            if (HasAuthority()) AcceptPose(P);
            else ServerPose(P);
        }
    }
    else
    {
        LeftHand->SetComponentTickEnabled(false);
        RightHand->SetComponentTickEnabled(false);
        RightAim->SetComponentTickEnabled(false);
        DisplayRemotePose(Delta);
    }
    if (HasAuthority())
    {
        UpdateGrab(LeftHand,LeftHandle);
        if (bDesktopHolding) UpdateDesktopGrab();
        else UpdateGrab(RightHand,RightHandle);
    }
}

int32 ANexusVRCharacter::MenuCount() const
{
    if (bTestCenterOpen) return 10;
    const auto* GI=GetGameInstance();
    const auto* S=GI?GI->GetSubsystem<UNexusSessionSubsystem>():nullptr;
    return 10+(S?FMath::Min(5,S->Results().Num()):0);
}
void ANexusVRCharacter::ToggleMenu()
{
    if (!IsLocallyControlled()) return;
    bMenuOpen=!bMenuOpen;
    MenuText->SetVisibility(bMenuOpen);
    if (!bMenuOpen) { bTestCenterOpen=false; return; }
    StopDesktopSprint();
    StopDesktopCrouch();
    ReleaseDesktopGrab();
    SendGrip(true,false); SendGrip(false,false);
    MenuIndex=0;
    const FRotator Facing(0,HMD->GetComponentRotation().Yaw,0);
    MenuText->SetWorldLocationAndRotation(HMD->GetComponentLocation()+Facing.Vector()*150.f,
        FRotator(0,Facing.Yaw+180.f,0));
    RefreshMenu();
}
void ANexusVRCharacter::RefreshMenu()
{
    if (bTestCenterOpen)
    {
        MenuIndex=FMath::Clamp(MenuIndex,0,MenuCount()-1);
        const auto* GI=GetGameInstance();
        const auto* Reports=GI?GI->GetSubsystem<UNexusBugReportSubsystem>():nullptr;
        const TArray<FString> Items={
            TEXT("RETOUR AU MENU"), TEXT("ACTUALISER LE RAPPORT"),
            TEXT("APERÇU : PAGE PRÉCÉDENTE"), TEXT("APERÇU : PAGE SUIVANTE"),
            bAnonymizeTestReport?TEXT("ANONYMISATION : OUI (changer)"):TEXT("ANONYMISATION : NON (changer)"),
            TEXT("EXPORTER JSON"), TEXT("EXPORTER TXT"),
            TEXT("OUVRIR LE FORMULAIRE GITHUB"), TEXT("EXPORTER JSON + TXT"),
            Reports && Reports->HasAutomaticUploadConsent()?TEXT("TRANSMISSION AUTOMATIQUE : OUI (désactiver)"):TEXT("TRANSMISSION AUTOMATIQUE : NON (consentir)")};
        FString Text=TEXT("NEXUS VR | TEST CENTER\nEnvoi seulement après consentement; les signalements reçus créent/commentent une issue GitHub publique.\n");
        if (Reports) Text+=Reports->GetQueueStatus()+TEXT("\n\n");
        if (TestReportText.IsEmpty()) BuildTestReport();
        const int32 PageLength=1100;
        TestReportScrollOffset=FMath::Clamp(TestReportScrollOffset,0,FMath::Max(0,TestReportText.Len()-1));
        Text+=FString::Printf(TEXT("APERÇU %d / %d\n"),TestReportScrollOffset/PageLength+1,
            FMath::Max(1,FMath::DivideAndRoundUp(TestReportText.Len(),PageLength)));
        Text+=TestReportText.Mid(TestReportScrollOffset,PageLength)+TEXT("\n\n");
        if (!TestReportStatus.IsEmpty()) Text+=TestReportStatus+TEXT("\n\n");
        for (int32 I=0;I<Items.Num();++I)
            Text+=(I==MenuIndex?TEXT("> "):TEXT("  "))+Items[I]+TEXT("\n");
        Text+=TEXT("\nStick droit : choix | A : OK | B : fermer");
        MenuText->SetText(FText::FromString(Text));
        return;
    }
    auto* GI=GetGameInstance();
    auto* S=GI?GI->GetSubsystem<UNexusSessionSubsystem>():nullptr;
    if (!S) return;
    MenuIndex=FMath::Clamp(MenuIndex,0,MenuCount()-1);
    FString Text=TEXT("NEXUS VR | MULTIJOUEUR\n");
    if (const auto* PS=GetPlayerState())
        Text+=FString::Printf(TEXT("%s | %.0f ms\n"),*PS->GetPlayerName(),PS->GetPingInMilliseconds());
    Text+=S->LocalMetrics()+TEXT("\n");
    if (bMigrationVolunteer) Text+=TEXT("VOLONTAIRE REPRISE : OUI\n");
    Text+=S->GetStatus()+TEXT("\n\n");
    TArray<FString> Items={TEXT("SOLO / QUITTER PARTIE"),TEXT("HEBERGER LAN"),TEXT("RECHERCHER LAN"),TEXT("FERMER MENU"),TEXT("REJOINDRE MEILLEUR HOTE"),TEXT("VOLONTAIRE POUR REPRISE"),TEXT("PREPARER TRANSFERT"),TEXT("REPRENDRE SAUVEGARDE"),TEXT("TEST CENTER / DIAGNOSTICS"),
        bSmoothMovement ? TEXT("LOCOMOTION VR : CONTINUE (A pour changer)") : TEXT("LOCOMOTION VR : TELEPORTATION (A pour changer)")};
    const auto& R=S->Results();
    for (int32 I=0;I<FMath::Min(5,R.Num());++I)
    {
        FString HostName=R[I].Session.OwningUserName.Left(24);
        HostName.ReplaceInline(TEXT("\n"),TEXT(" "));
        HostName.ReplaceInline(TEXT("\r"),TEXT(" "));
        const int32 Score=S->CandidateScore(R[I]);
        const FString Label=Score<0?TEXT("score ?"):FString::Printf(TEXT("%d/100"),Score);
        Items.Add(FString::Printf(TEXT("%s | %d ms | %s"),*HostName,R[I].PingInMs,*Label));
    }
    for (int32 I=0;I<Items.Num();++I)
        Text+=(I==MenuIndex?TEXT("> "):TEXT("  "))+Items[I]+TEXT("\n");
    Text+=TEXT("\nStick droit : choix | A : OK | B : fermer");
    MenuText->SetText(FText::FromString(Text));
}
void ANexusVRCharacter::ConfirmMenu()
{
    if (bTestCenterOpen)
    {
        switch (MenuIndex)
        {
            case 0: bTestCenterOpen=false; MenuIndex=8; RefreshMenu(); return;
            case 1: BuildTestReport(); TestReportStatus=TEXT("Rapport actualisé. Parcourez toutes les pages avant partage."); RefreshMenu(); return;
            case 2: TestReportScrollOffset=FMath::Max(0,TestReportScrollOffset-900); RefreshMenu(); return;
            case 3: TestReportScrollOffset=FMath::Min(FMath::Max(0,TestReportText.Len()-1),TestReportScrollOffset+900); RefreshMenu(); return;
            case 4: bAnonymizeTestReport=!bAnonymizeTestReport; BuildTestReport(); TestReportScrollOffset=0;
                TestReportStatus=bAnonymizeTestReport?TEXT("Anonymisation activée."):TEXT("Attention : le rapport peut contenir des données identifiantes.");
                RefreshMenu(); return;
            case 5: ExportTestReport(true); RefreshMenu(); return;
            case 6: ExportTestReport(false); RefreshMenu(); return;
            case 7: FPlatformProcess::LaunchURL(TEXT("https://github.com/philippe015/NEXUS-VR/issues/new/choose"),nullptr,nullptr);
                TestReportStatus=TEXT("Formulaire ouvert dans le navigateur. Aucune donnée n’a été envoyée."); RefreshMenu(); return;
            case 8: ExportTestReport(true); ExportTestReport(false); RefreshMenu(); return;
            case 9:
                if (auto* GI=GetGameInstance())
                    if (auto* Reports=GI->GetSubsystem<UNexusBugReportSubsystem>())
                    {
                        const bool bEnable=!Reports->HasAutomaticUploadConsent();
                        Reports->SetAutomaticUploadConsent(bEnable);
                        TestReportStatus=bEnable
                            ? TEXT("Consentement enregistré. Les rapports anonymisés peuvent être publiés dans les issues GitHub. Endpoint HTTPS requis.")
                            : TEXT("Transmission automatique désactivée. La file locale est conservée.");
                    }
                RefreshMenu(); return;
            default: return;
        }
    }
    auto* GI=GetGameInstance();
    auto* S=GI?GI->GetSubsystem<UNexusSessionSubsystem>():nullptr;
    if (MenuIndex==3) { ToggleMenu(); return; }
    if (MenuIndex == 9)
    {
        bSmoothMovement = !bSmoothMovement;
        if (GConfig && !GGameUserSettingsIni.IsEmpty())
        {
            GConfig->SetBool(LocomotionSection, TEXT("SmoothMovement"), bSmoothMovement, GGameUserSettingsIni);
            GConfig->Flush(false, GGameUserSettingsIni);
        }
        RefreshMenu();
        return;
    }
    if (!S || S->IsBusy()) return;
    switch (MenuIndex)
    {
        case 0: S->Solo(); break;
        case 1: S->Host(); break;
        case 2: S->Find(); break;
        case 4: S->JoinBest(); break;
        case 5: VolunteerForMigration(); break;
        case 6: PrepareMigration(); break;
        case 7: S->ResumeCheckpoint(); break;
        case 8:
            bTestCenterOpen=true; MenuIndex=0; BuildTestReport(); RefreshMenu(); return;
        default: S->Join(MenuIndex-10); break;
    }
}

void ANexusVRCharacter::MenuPrevious()
{
    if (!bDesktopControls || !bMenuOpen) return;
    MenuIndex=(MenuIndex-1+MenuCount())%MenuCount();
    RefreshMenu();
}
void ANexusVRCharacter::MenuNext()
{
    if (!bDesktopControls || !bMenuOpen) return;
    MenuIndex=(MenuIndex+1)%MenuCount();
    RefreshMenu();
}
void ANexusVRCharacter::MenuConfirm()
{
    if (bDesktopControls && bMenuOpen) ConfirmMenu();
}

void ANexusVRCharacter::BuildTestReport()
{
    TestReportScrollOffset=0;
    const bool bXRAvailable=GEngine && GEngine->XRSystem.IsValid();
    const FString Runtime=bXRAvailable?GEngine->XRSystem->GetSystemName().ToString():TEXT("Aucun système XR déclaré");
    const bool bHeadsetEnabled=UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled();
    const FString PlatformName=ANSI_TO_TCHAR(FPlatformProperties::PlatformName());
    const FPlatformMemoryStats Memory=FPlatformMemory::GetStats();
    const float FrameMs=GetWorld() && GetWorld()->GetDeltaSeconds()>0.f
        ? GetWorld()->GetDeltaSeconds()*1000.f : 0.f;
    auto Anonymize=[this](FString Value)
    {
        if (!bAnonymizeTestReport) return Value;
        const FString ProjectPath=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
        if (!ProjectPath.IsEmpty()) Value.ReplaceInline(*ProjectPath,TEXT("<PROJET>"),ESearchCase::IgnoreCase);
        const FString User=FPlatformProcess::UserName();
        if (!User.IsEmpty()) Value.ReplaceInline(*User,TEXT("<UTILISATEUR>"),ESearchCase::IgnoreCase);
        const FString Computer=FPlatformProcess::ComputerName();
        if (!Computer.IsEmpty()) Value.ReplaceInline(*Computer,TEXT("<PC>"),ESearchCase::IgnoreCase);
        return Value;
    };
    TArray<FString> RelevantLogLines;
    FString RawLog;
    const FString ReportLogPath=FPaths::Combine(FPaths::ProjectLogDir(),FString(FApp::GetProjectName())+TEXT(".log"));
    if (FFileHelper::LoadFileToString(RawLog,*ReportLogPath))
    {
        TArray<FString> Lines;
        RawLog.ParseIntoArrayLines(Lines);
        for (int32 I=Lines.Num()-1;I>=0 && RelevantLogLines.Num()<16;--I)
        {
            const FString& Line=Lines[I];
            if (Line.Contains(TEXT("Error:"),ESearchCase::IgnoreCase)
                || Line.Contains(TEXT("Fatal error"),ESearchCase::IgnoreCase)
                || Line.Contains(TEXT("LogD3D12RHI"),ESearchCase::IgnoreCase)
                || Line.Contains(TEXT("LogOpenXR"),ESearchCase::IgnoreCase))
                RelevantLogLines.Add(Anonymize(Line.Left(500)));
        }
        Algo::Reverse(RelevantLogLines);
    }
    if (RelevantLogLines.IsEmpty()) RelevantLogLines.Add(TEXT("Aucune erreur D3D12/OpenXR récente trouvée dans le journal accessible."));

    const auto* GI=GetGameInstance();
    const auto* Sessions=GI?GI->GetSubsystem<UNexusSessionSubsystem>():nullptr;
    const FString Map=GetWorld()?GetWorld()->GetMapName():TEXT("Indisponible");
    const bool bLeftTracked=LeftHand && LeftHand->IsTracked();
    const bool bRightTracked=RightHand && RightHand->IsTracked();
    const bool bAimTracked=RightAim && RightAim->IsTracked();
    const double FreeGiB=Memory.AvailablePhysical>0
        ? static_cast<double>(Memory.AvailablePhysical)/1073741824.0 : -1.0;

    TSharedRef<FJsonObject> Report=MakeShared<FJsonObject>();
    Report->SetStringField(TEXT("product"),TEXT("NEXUS VR Public Test Program"));
    Report->SetStringField(TEXT("engine"),FEngineVersion::Current().ToString());
    Report->SetStringField(TEXT("platform"),PlatformName);
    Report->SetStringField(TEXT("map"),Map);
    Report->SetStringField(TEXT("openxrRuntime"),Runtime);
    Report->SetStringField(TEXT("openxrRuntimeNote"),TEXT("Nom du système XR Unreal; vérifier le runtime OpenXR actif dans les journaux et le panneau du runtime."));
    Report->SetStringField(TEXT("sessionMetrics"),Sessions?Sessions->LocalMetrics():TEXT("Indisponible"));
    Report->SetStringField(TEXT("cpuGpuFrameTimings"),TEXT("Non exposés par cette version du rapport; mesure séparée requise."));
    Report->SetNumberField(TEXT("lastFrameMs"),FrameMs);
    Report->SetNumberField(TEXT("instantFpsEstimate"),FrameMs>0.f?1000.f/FrameMs:0.f);
    Report->SetNumberField(TEXT("availableRamGiB"),FreeGiB);
    Report->SetBoolField(TEXT("headsetEnabled"),bHeadsetEnabled);
    Report->SetBoolField(TEXT("leftControllerTracked"),bLeftTracked);
    Report->SetBoolField(TEXT("rightControllerTracked"),bRightTracked);
    Report->SetBoolField(TEXT("rightAimTracked"),bAimTracked);
    Report->SetBoolField(TEXT("leftGripHeld"),bLocalLeftGrip);
    Report->SetBoolField(TEXT("rightGripHeld"),bLocalRightGrip);
    Report->SetBoolField(TEXT("leftObjectHeld"),LeftHandle && LeftHandle->GetGrabbedComponent()!=nullptr);
    Report->SetBoolField(TEXT("rightObjectHeld"),RightHandle && RightHandle->GetGrabbedComponent()!=nullptr);
    Report->SetBoolField(TEXT("anonymized"),bAnonymizeTestReport);
    TArray<TSharedPtr<FJsonValue>> LogValues;
    for (const FString& Line:RelevantLogLines) LogValues.Add(MakeShared<FJsonValueString>(Line));
    Report->SetArrayField(TEXT("recentErrorsAndXRDiagnostics"),LogValues);
    if (auto* BugReports=GI?GI->GetSubsystem<UNexusBugReportSubsystem>():nullptr)
    {
        TSharedPtr<FJsonObject> AutomaticReport;
        const auto AutoReader=TJsonReaderFactory<>::Create(BugReports->BuildReportJson(TEXT("aperçu TEST CENTER")));
        if (FJsonSerializer::Deserialize(AutoReader,AutomaticReport) && AutomaticReport.IsValid())
            Report->SetObjectField(TEXT("automaticDiagnostics"),AutomaticReport);
        Report->SetStringField(TEXT("automaticReportQueue"),BugReports->GetQueueStatus());
    }
    auto Writer=TJsonWriterFactory<>::Create(&TestReportJson);
    FJsonSerializer::Serialize(Report,Writer);

    TestReportText=FString::Printf(
        TEXT("Moteur: %s | Plateforme: %s | Carte: %s\nSystème XR (à recouper avec le runtime actif): %s | casque actif: %s\n" )
        TEXT("Contrôleurs: gauche=%s, droit=%s, visée=%s | saisie: gauche=%s, droite=%s\n" )
        TEXT("Image courante: %.2f ms (estimation %.1f FPS; ce n’est pas une mesure casque) | RAM libre: %.2f Gio | %s\n" )
        TEXT("Anonymisé: %s\nÉvénements récents:\n%s"),
        *FEngineVersion::Current().ToString(),*PlatformName,*Map,*Runtime,
        bHeadsetEnabled?TEXT("oui"):TEXT("non"),bLeftTracked?TEXT("suivi"):TEXT("non suivie"),
        bRightTracked?TEXT("suivi"):TEXT("non suivie"),bAimTracked?TEXT("suivi"):TEXT("non suivie"),
        bLocalLeftGrip?TEXT("oui"):TEXT("non"),bLocalRightGrip?TEXT("oui"):TEXT("non"),
        FrameMs,FrameMs>0.f?1000.f/FrameMs:0.f,FreeGiB,* (Sessions?Sessions->LocalMetrics():TEXT("métriques indisponibles")),
        bAnonymizeTestReport?TEXT("oui"):TEXT("NON — vérifier les chemins et noms avant partage"),*FString::Join(RelevantLogLines,TEXT("\n")));
    if (auto* BugReports=GI?GI->GetSubsystem<UNexusBugReportSubsystem>():nullptr)
        TestReportText+=TEXT("\n\n")+BugReports->BuildReportText(TEXT("aperçu TEST CENTER"));
}

bool ANexusVRCharacter::ExportTestReport(bool bJson)
{
    BuildTestReport();
    const FString Directory=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("TestReports"));
    if (!FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*Directory))
    { TestReportStatus=TEXT("Échec de création du dossier local de rapports."); return false; }
    const FString Extension=bJson?TEXT("json"):TEXT("txt");
    const FString Filename=FString::Printf(TEXT("NEXUS-VR-TestReport-%s.%s"),*FDateTime::UtcNow().ToString(TEXT("%Y%m%d-%H%M%S")),*Extension);
    const FString Path=FPaths::Combine(Directory,Filename);
    const FString& Contents=bJson?TestReportJson:TestReportText;
    if (!FFileHelper::SaveStringToFile(Contents,*Path))
    { TestReportStatus=TEXT("Échec d’écriture du rapport local."); return false; }
    TestReportStatus=FString::Printf(TEXT("Rapport enregistré localement : %s"),*Filename);
    return true;
}

void ANexusVRCharacter::VolunteerForMigration()
{
    auto* S=GetGameInstance()->GetSubsystem<UNexusSessionSubsystem>();
    if (!S || GetNetMode()!=NM_Client) { if (S) S->ReportMigration(TEXT("Option reservee au client de la partie.")); return; }
    if (bMigrationVolunteer)
    {
        bMigrationVolunteer=false; ServerVolunteer(false);
        S->ReportMigration(TEXT("Volontariat annule.")); return;
    }
    if (!S->CanVolunteer()) { S->ReportMigration(TEXT("Mesures insuffisantes ou PC surcharge.")); return; }
    bMigrationVolunteer=true;
    ServerVolunteer(true);
    S->ReportMigration(TEXT("Volontaire : attendre le point de reprise de l'hote."));
}
void ANexusVRCharacter::ServerVolunteer_Implementation(bool bReady)
{
    bRemoteVolunteer=bReady;
    if (!bReady) PendingTransferId.Invalidate();
}
void ANexusVRCharacter::PrepareMigration()
{
    auto* S=GetGameInstance()->GetSubsystem<UNexusSessionSubsystem>();
    if (!S) return;
    if (!HasAuthority() || !IsLocallyControlled() || GetNetMode()!=NM_ListenServer)
    { S->ReportMigration(TEXT("Seul l'hote peut preparer le transfert.")); return; }
    ANexusVRCharacter* Successor=nullptr;
    for (TActorIterator<ANexusVRCharacter> It(GetWorld()); It; ++It)
    {
        if (It->IsLocallyControlled() || !It->GetController() || !It->bRemoteVolunteer) continue;
        if (Successor) { S->ReportMigration(TEXT("Prototype limite a un successeur.")); return; }
        Successor=*It;
    }
    if (!Successor) { S->ReportMigration(TEXT("Aucun client volontaire.")); return; }
    if (Successor->PendingTransferId.IsValid())
    { S->ReportMigration(TEXT("Transfert deja envoye ; attendre confirmation.")); return; }
    ApplyGrip(true,false); ApplyGrip(false,false);
    Successor->ApplyGrip(true,false); Successor->ApplyGrip(false,false);
    FNexusCheckpoint C;
    C.TransferId=FGuid::NewGuid(); C.CreatedUtc=FDateTime::UtcNow();
    C.SuccessorTransform=Successor->GetActorTransform();
    for (TActorIterator<ANexusNetworkProp> It(GetWorld()); It; ++It)
    {
        if (C.Props.Num()>=3) { S->ReportMigration(TEXT("Scene hors perimetre de reprise.")); return; }
        C.Props.Add(It->CaptureCheckpoint());
    }
    if (!C.IsValid()) { S->ReportMigration(TEXT("Scene invalide : replacer joueurs et objets dans l'arene.")); return; }
    Successor->PendingTransferId=C.TransferId;
    S->ReportMigration(TEXT("Point de reprise envoye ; ne pas quitter avant confirmation."));
    Successor->ClientCheckpoint(C);
}
void ANexusVRCharacter::ClientCheckpoint_Implementation(const FNexusCheckpoint& C)
{
    auto* S=GetGameInstance()->GetSubsystem<UNexusSessionSubsystem>();
    const bool bSaved=bMigrationVolunteer && S && S->CanVolunteer() && S->StoreCheckpoint(C);
    ServerCheckpointAck(C.TransferId,bSaved);
}
void ANexusVRCharacter::ServerCheckpointAck_Implementation(FGuid Id,bool bSaved)
{
    if (!PendingTransferId.IsValid() || Id!=PendingTransferId) return;
    PendingTransferId.Invalidate();
    auto* S=GetGameInstance()->GetSubsystem<UNexusSessionSubsystem>();
    if (S) S->ReportMigration(bSaved?
        TEXT("Sauvegarde confirmee. Hote : quitter en solo puis confirmer arret au client."):
        TEXT("Reprise refusee ou sauvegarde en echec. Partie conservee."));
}
