#include "NexusVRCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "Engine/LocalPlayer.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "MotionControllerComponent.h"
#include "NavigationSystem.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"

ANexusVRCharacter::ANexusVRCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    SetReplicateMovement(true);
    NetUpdateFrequency = 30.f;
    MinNetUpdateFrequency = 15.f;
    GetCapsuleComponent()->InitCapsuleSize(34.f, 88.f);
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->MaxWalkSpeed = 160.f;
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
    static ConstructorHelpers::FObjectFinder<UStaticMesh> MarkerMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* LeftMarker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftMarker"));
    auto* RightMarker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightMarker"));
    LeftMarker->SetupAttachment(LeftHand);
    RightMarker->SetupAttachment(RightHand);
    for (auto* Marker : {LeftMarker, RightMarker})
    {
        Marker->SetStaticMesh(MarkerMesh.Object);
        Marker->SetRelativeScale3D(FVector(.09));
        Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Marker->SetCastShadow(false);
    }
    RemoteHead = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RemoteHead"));
    RemoteHead->SetupAttachment(HMD);
    RemoteHead->SetStaticMesh(MarkerMesh.Object);
    RemoteHead->SetRelativeScale3D(FVector(.22,.18,.24));
    RemoteHead->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RemoteHead->SetOwnerNoSee(true);
    RemoteHead->SetCastShadow(false);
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
    if (UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled())
        UHeadMountedDisplayFunctionLibrary::SetTrackingOrigin(EHMDTrackingOrigin::Floor);
    if (auto* PC = Cast<APlayerController>(GetController()))
        if (auto* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
            if (Mapping) { Sub->RemoveMappingContext(Mapping); Sub->AddMappingContext(Mapping, 0); }
}
void ANexusVRCharacter::UnPossessed()
{
    if (auto* PC = Cast<APlayerController>(GetController()))
        if (auto* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
            if (Mapping) Sub->RemoveMappingContext(Mapping);
    ApplyGrip(true,false); ApplyGrip(false,false); ResetTurn();
    bLocalLeftGrip = bLocalRightGrip = false;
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
    if (TeleportAction) E->BindAction(TeleportAction, ETriggerEvent::Started, this, &ANexusVRCharacter::TryTeleport);
}
void ANexusVRCharacter::MoveForward(const FInputActionValue& V)
{
    if (bSmoothMovement && FMath::Abs(V.Get<float>()) > .2f) AddMovementInput(FRotator(0,HMD->GetComponentRotation().Yaw,0).Vector(), FMath::Clamp(V.Get<float>(),-1.f,1.f));
}
void ANexusVRCharacter::MoveRight(const FInputActionValue& V)
{
    if (bSmoothMovement && FMath::Abs(V.Get<float>()) > .2f) AddMovementInput(FRotator(0,HMD->GetComponentRotation().Yaw+90.f,0).Vector(), FMath::Clamp(V.Get<float>(),-1.f,1.f));
}
void ANexusVRCharacter::ResetTurn() { bTurnLatched = false; }
void ANexusVRCharacter::SnapTurn(const FInputActionValue& V)
{
    const float X = V.Get<float>();
    if (FMath::Abs(X)<0.25f) { ResetTurn(); return; }
    if (bTurnLatched || FMath::Abs(X)<0.7f) return;
    bTurnLatched = true;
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
    if (!RightAim->IsTracked()) return;
    if (HasAuthority()) ApplyTeleport();
    else ServerTeleport();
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
        if (!IsValid(P) || P==Other->GetGrabbedComponent() || !P->IsSimulatingPhysics() || P->GetMass()>25.f || !P->ComponentHasTag(FName(TEXT("NexusGrabbable")))) continue;
        bool bTaken = false;
        for (TActorIterator<ANexusVRCharacter> It(GetWorld()); It; ++It)
        {
            if (It->LeftHandle->GetGrabbedComponent()==P || It->RightHandle->GetGrabbedComponent()==P)
            { bTaken = true; break; }
        }
        if (bTaken) continue;
        FHitResult Obstruction;
        FCollisionQueryParams ReachQuery(SCENE_QUERY_STAT(NexusReach),false,this);
        ReachQuery.AddIgnoredActor(P->GetOwner());
        if (GetWorld()->LineTraceSingleByChannel(Obstruction,HMD->GetComponentLocation(),Pos,ECC_Visibility,ReachQuery)) continue;
        const float Dist=FVector::DistSquared(P->GetComponentLocation(),Pos);
        if (Dist<BestDist) { Best=P; BestDist=Dist; }
    }
    if (Best) Handle->GrabComponentAtLocationWithRotation(Best,NAME_None,Pos,Hand->GetComponentRotation());
}
void ANexusVRCharacter::UpdateGrab(UMotionControllerComponent* Hand, UPhysicsHandleComponent* Handle)
{
    if (!Handle->GetGrabbedComponent()) return;
    if (!HandTracked(Hand)) { Handle->ReleaseComponent(); return; }
    Handle->SetTargetLocationAndRotation(Hand->GetComponentLocation(),Hand->GetComponentRotation());
}
void ANexusVRCharacter::GripLeft(const FInputActionValue& V)
{
    const float Pressure = V.GetValueType()==EInputActionValueType::Boolean ? (V.Get<bool>()?1.f:0.f) : V.Get<float>();
    if (Pressure >= .55f) SendGrip(true,true);
    else if (Pressure < .35f) SendGrip(true,false);
}
void ANexusVRCharacter::GripRight(const FInputActionValue& V)
{
    const float Pressure = V.GetValueType()==EInputActionValueType::Boolean ? (V.Get<bool>()?1.f:0.f) : V.Get<float>();
    if (Pressure >= .55f) SendGrip(false,true);
    else if (Pressure < .35f) SendGrip(false,false);
}
void ANexusVRCharacter::ReleaseLeft(){SendGrip(true,false);}
void ANexusVRCharacter::ReleaseRight(){SendGrip(false,false);}
void ANexusVRCharacter::SendGrip(bool bLeft, bool bPressed)
{
    bool& bPrevious = bLeft ? bLocalLeftGrip : bLocalRightGrip;
    if (bPrevious == bPressed) return;
    bPrevious = bPressed;
    if (HasAuthority()) ApplyGrip(bLeft,bPressed);
    else ServerGrip(bLeft,bPressed);
}
void ANexusVRCharacter::ApplyGrip(bool bLeft, bool bPressed)
{
    if (!HasAuthority()) return;
    auto* Handle = bLeft ? LeftHandle.Get() : RightHandle.Get();
    if (!bPressed) { Handle->ReleaseComponent(); return; }
    const double Now = GetWorld()->GetTimeSeconds();
    double& Last = LastGripPress[bLeft ? 0 : 1];
    if (Now-Last < .15) return;
    Last = Now;
    TryGrab(bLeft ? LeftHand.Get() : RightHand.Get(),Handle,bLeft ? RightHandle.Get() : LeftHandle.Get());
}
void ANexusVRCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const
{
    Super::GetLifetimeReplicatedProps(Out);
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
        PoseAccumulator += Delta;
        if (PoseAccumulator >= .05f)
        {
            PoseAccumulator = 0.f;
            const FNexusTrackedPose P = CapturePose();
            if (HasAuthority()) AcceptPose(P);
            else ServerPose(P);
        }
        if (!LeftHand->IsTracked()) SendGrip(true,false);
        if (!RightHand->IsTracked()) SendGrip(false,false);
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
        UpdateGrab(RightHand,RightHandle);
    }
}
