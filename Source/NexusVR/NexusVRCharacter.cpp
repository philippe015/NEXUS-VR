#include "NexusVRCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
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
    LeftHandle = CreateDefaultSubobject<UPhysicsHandleComponent>(TEXT("LeftHandle"));
    RightHandle = CreateDefaultSubobject<UPhysicsHandleComponent>(TEXT("RightHandle"));
}
void ANexusVRCharacter::PawnClientRestart()
{
    Super::PawnClientRestart();
    if (auto* PC = Cast<APlayerController>(GetController()))
        if (auto* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
            if (Mapping) { Sub->RemoveMappingContext(Mapping); Sub->AddMappingContext(Mapping, 0); }
}
void ANexusVRCharacter::UnPossessed()
{
    if (auto* PC = Cast<APlayerController>(GetController()))
        if (auto* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
            if (Mapping) Sub->RemoveMappingContext(Mapping);
    ReleaseLeft(); ReleaseRight(); ResetTurn();
    Super::UnPossessed();
}
void ANexusVRCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
    ReleaseLeft(); ReleaseRight();
    Super::EndPlay(Reason);
}
void ANexusVRCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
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
        E->BindAction(LeftGripAction, ETriggerEvent::Triggered, this, &ANexusVRCharacter::GrabLeft);
        E->BindAction(LeftGripAction, ETriggerEvent::Completed, this, &ANexusVRCharacter::ReleaseLeft);
        E->BindAction(LeftGripAction, ETriggerEvent::Canceled, this, &ANexusVRCharacter::ReleaseLeft);
    }
    if (RightGripAction)
    {
        E->BindAction(RightGripAction, ETriggerEvent::Triggered, this, &ANexusVRCharacter::GrabRight);
        E->BindAction(RightGripAction, ETriggerEvent::Completed, this, &ANexusVRCharacter::ReleaseRight);
        E->BindAction(RightGripAction, ETriggerEvent::Canceled, this, &ANexusVRCharacter::ReleaseRight);
    }
    if (TeleportAction) E->BindAction(TeleportAction, ETriggerEvent::Started, this, &ANexusVRCharacter::TryTeleport);
}
void ANexusVRCharacter::MoveForward(const FInputActionValue& V)
{
    if (bSmoothMovement) AddMovementInput(FRotator(0,HMD->GetComponentRotation().Yaw,0).Vector(), FMath::Clamp(V.Get<float>(),-1.f,1.f));
}
void ANexusVRCharacter::MoveRight(const FInputActionValue& V)
{
    if (bSmoothMovement) AddMovementInput(FRotator(0,HMD->GetComponentRotation().Yaw+90.f,0).Vector(), FMath::Clamp(V.Get<float>(),-1.f,1.f));
}
void ANexusVRCharacter::ResetTurn() { bTurnLatched = false; }
void ANexusVRCharacter::SnapTurn(const FInputActionValue& V)
{
    const float X = V.Get<float>();
    if (FMath::Abs(X)<0.25f) { ResetTurn(); return; }
    if (bTurnLatched || FMath::Abs(X)<0.7f) return;
    bTurnLatched = true;
    const FVector Pivot = HMD->GetComponentLocation();
    const FRotator Delta(0,FMath::Sign(X)*SnapDegrees,0);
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
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(NexusTeleport),false,this);
    if (!GetWorld()->LineTraceSingleByChannel(Hit,RightAim->GetComponentLocation(),RightAim->GetComponentLocation()+RightAim->GetForwardVector()*TeleportRange,ECC_Visibility,Query)) return;
    if (Hit.ImpactNormal.Z < 0.7f) return;
    auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    FNavLocation Point;
    if (!Nav || !Nav->ProjectPointToNavigation(Hit.ImpactPoint,Point,FVector(35,35,80))) return;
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
    if (!Hand->IsTracked() || Handle->GetGrabbedComponent()) return;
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
        const float Dist=FVector::DistSquared(P->GetComponentLocation(),Pos);
        if (Dist<BestDist) { Best=P; BestDist=Dist; }
    }
    if (Best) Handle->GrabComponentAtLocationWithRotation(Best,NAME_None,Pos,Hand->GetComponentRotation());
}
void ANexusVRCharacter::UpdateGrab(UMotionControllerComponent* Hand, UPhysicsHandleComponent* Handle)
{
    if (!Handle->GetGrabbedComponent()) return;
    if (!Hand->IsTracked()) { Handle->ReleaseComponent(); return; }
    Handle->SetTargetLocationAndRotation(Hand->GetComponentLocation(),Hand->GetComponentRotation());
}
void ANexusVRCharacter::GrabLeft(){TryGrab(LeftHand,LeftHandle,RightHandle);}
void ANexusVRCharacter::GrabRight(){TryGrab(RightHand,RightHandle,LeftHandle);}
void ANexusVRCharacter::ReleaseLeft(){LeftHandle->ReleaseComponent();}
void ANexusVRCharacter::ReleaseRight(){RightHandle->ReleaseComponent();}
void ANexusVRCharacter::Tick(float Delta)
{
    Super::Tick(Delta);
    UpdateGrab(LeftHand,LeftHandle); UpdateGrab(RightHand,RightHandle);
}
