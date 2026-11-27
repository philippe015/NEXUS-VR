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
    LeftHandle = CreateDefaultSubobject<UPhysicsHandleComponent>(TEXT("LeftHandle"));
    RightHandle = CreateDefaultSubobject<UPhysicsHandleComponent>(TEXT("RightHandle"));
}
void ANexusVRCharacter::PawnClientRestart()
{
    LoadDefaultInputAssets();
    Super::PawnClientRestart();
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
    ReleaseLeft(); ReleaseRight(); ResetTurn();
    Super::UnPossessed();
}
void ANexusVRCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
    ReleaseLeft(); ReleaseRight();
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
void ANexusVRCharacter::GripLeft(const FInputActionValue& V)
{
    const float Pressure = V.GetValueType()==EInputActionValueType::Boolean ? (V.Get<bool>()?1.f:0.f) : V.Get<float>();
    if (Pressure >= .55f) TryGrab(LeftHand,LeftHandle,RightHandle);
    else if (Pressure < .35f) ReleaseLeft();
}
void ANexusVRCharacter::GripRight(const FInputActionValue& V)
{
    const float Pressure = V.GetValueType()==EInputActionValueType::Boolean ? (V.Get<bool>()?1.f:0.f) : V.Get<float>();
    if (Pressure >= .55f) TryGrab(RightHand,RightHandle,LeftHandle);
    else if (Pressure < .35f) ReleaseRight();
}
void ANexusVRCharacter::ReleaseLeft(){LeftHandle->ReleaseComponent();}
void ANexusVRCharacter::ReleaseRight(){RightHandle->ReleaseComponent();}
void ANexusVRCharacter::Tick(float Delta)
{
    Super::Tick(Delta);
    UpdateGrab(LeftHand,LeftHandle); UpdateGrab(RightHand,RightHandle);
}
