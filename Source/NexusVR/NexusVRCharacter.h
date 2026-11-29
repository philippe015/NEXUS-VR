#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "Engine/NetSerialization.h"
#include "NexusMigrationSave.h"
#include "NexusVRCharacter.generated.h"

class UCameraComponent;
class USceneComponent;
class UMotionControllerComponent;
class UPhysicsHandleComponent;
class UInputMappingContext;
class UInputAction;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UTextRenderComponent;

USTRUCT()
struct FNexusTrackedPose
{
    GENERATED_BODY()
    UPROPERTY() FVector_NetQuantize10 Head = FVector::ZeroVector;
    UPROPERTY() FRotator HeadRot = FRotator::ZeroRotator;
    UPROPERTY() FVector_NetQuantize10 Left = FVector::ZeroVector;
    UPROPERTY() FRotator LeftRot = FRotator::ZeroRotator;
    UPROPERTY() FVector_NetQuantize10 Right = FVector::ZeroVector;
    UPROPERTY() FRotator RightRot = FRotator::ZeroRotator;
    UPROPERTY() FVector_NetQuantize10 Aim = FVector::ZeroVector;
    UPROPERTY() FRotator AimRot = FRotator::ZeroRotator;
    UPROPERTY() bool bLeftTracked = false;
    UPROPERTY() bool bRightTracked = false;
    UPROPERTY() bool bAimTracked = false;
    UPROPERTY() bool bLeftGripping = false;
    UPROPERTY() bool bRightGripping = false;
};

UCLASS(Blueprintable)
class NEXUSVR_API ANexusVRCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    ANexusVRCharacter();
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual void PawnClientRestart() override;
    virtual void UnPossessed() override;
    bool UsesDesktopControls() const { return bDesktopControls; }
    bool IsVRStartupPending() const;
protected:
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="VR") TObjectPtr<USceneComponent> VROrigin;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="VR") TObjectPtr<UCameraComponent> HMD;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="VR") TObjectPtr<UMotionControllerComponent> LeftHand;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="VR") TObjectPtr<UMotionControllerComponent> RightHand;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="VR") TObjectPtr<UMotionControllerComponent> RightAim;
    UPROPERTY(VisibleAnywhere, Category="VR") TObjectPtr<UPhysicsHandleComponent> LeftHandle;
    UPROPERTY(VisibleAnywhere, Category="VR") TObjectPtr<UPhysicsHandleComponent> RightHandle;
    UPROPERTY(VisibleAnywhere, Category="VR|Hands") TObjectPtr<UInstancedStaticMeshComponent> LeftGlove;
    UPROPERTY(VisibleAnywhere, Category="VR|Hands") TObjectPtr<UInstancedStaticMeshComponent> RightGlove;
    float LastHandCurl[2] = {-1.f, -1.f};
    float LastIndexCurl[2] = {-1.f, -1.f};
    UPROPERTY(VisibleAnywhere, Category="VR|Teleport") TArray<TObjectPtr<UStaticMeshComponent>> TeleportArcMeshes;
    UPROPERTY(VisibleAnywhere, Category="VR|Teleport") TObjectPtr<UStaticMeshComponent> TeleportLandingMarker;

    UPROPERTY(EditDefaultsOnly, Category="VR|Input") TObjectPtr<UInputMappingContext> Mapping;
    UPROPERTY(EditDefaultsOnly, Category="VR|Input") TObjectPtr<UInputAction> MoveForwardAction;
    UPROPERTY(EditDefaultsOnly, Category="VR|Input") TObjectPtr<UInputAction> MoveRightAction;
    UPROPERTY(EditDefaultsOnly, Category="VR|Input") TObjectPtr<UInputAction> TurnAction;
    UPROPERTY(EditDefaultsOnly, Category="VR|Input") TObjectPtr<UInputAction> LeftGripAction;
    UPROPERTY(EditDefaultsOnly, Category="VR|Input") TObjectPtr<UInputAction> RightGripAction;
    UPROPERTY(EditDefaultsOnly, Category="VR|Input") TObjectPtr<UInputAction> TeleportAction;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="VR|Comfort") bool bSmoothMovement = true;
    UPROPERTY(EditAnywhere, Category="VR|Comfort", meta=(ClampMin="15",ClampMax="90")) float SnapDegrees = 30.f;
    UPROPERTY(EditAnywhere, Category="VR|Comfort", meta=(ClampMin="100",ClampMax="1500")) float TeleportRange = 800.f;
    UPROPERTY(EditAnywhere, Category="VR|Interaction", meta=(ClampMin="5",ClampMax="40")) float GrabRadius = 18.f;
private:
    UPROPERTY(Replicated) FNexusTrackedPose NetPose;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> RemoteHead;
    float PoseAccumulator = 0.f;
    double LastPoseTime = -100.0;
    double LastTurnTime = -100.0;
    double LastTeleportTime = -100.0;
    double LastGripPress[2] = {-100.0, -100.0};
    bool bLocalLeftGrip = false;
    bool bLocalRightGrip = false;
    bool bControllerWasTracked[2] = {};
    bool bGripRequiresNeutral[2] = {};
    bool bSecondaryGrip[2] = {};
    bool bExpectedPhysicalGrip[2] = {};
    FVector SecondaryGripDirection[2] = {};
    FVector GripLocalAnchor[2] = {};
    FVector GripHandOffset[2] = {};
    FQuat SecondaryObjectRotation[2] = {};
    FVector GripTarget[2] = {};
    FQuat GripRotationOffset[2] = {};
    FRotator GripTargetRotation[2] = {};
    FTimerHandle GripHapticsTimer[2];
    bool bTeleportAiming = false;
    bool bTeleportDestinationValid = false;
    bool bTurnLatched = false;
    bool bDesktopControls = false;
    bool bVRRequested = false;
    bool bXRControlModeInitialized = false;
    bool bXRControlModeActive = false;
    bool bDesktopHolding = false;
    float DesktopHoldDistance = 0.f;
    double LastDesktopGrab = -100.0;
    UPROPERTY() TObjectPtr<UInputAction> MenuAction;
    UPROPERTY() TObjectPtr<UTextRenderComponent> MenuText;
    bool bMenuOpen = false;
    bool bTestCenterOpen = false;
    bool bAnonymizeTestReport = true;
    FString TestReportJson;
    FString TestReportText;
    FString TestReportStatus;
    int32 TestReportScrollOffset = 0;
    bool bMigrationVolunteer=false;
    bool bRemoteVolunteer=false;
    FGuid PendingTransferId;
    void VolunteerForMigration();
    void PrepareMigration();
    UFUNCTION(Server,Reliable) void ServerVolunteer(bool bReady);
    UFUNCTION(Client,Reliable) void ClientCheckpoint(const FNexusCheckpoint& Checkpoint);
    UFUNCTION(Server,Reliable) void ServerCheckpointAck(FGuid TransferId,bool bSaved);
    int32 MenuIndex = 0;
    float MenuRefresh = 0.f;
    void ToggleMenu();
    void RefreshMenu();
    void ConfirmMenu();
    void MenuPrevious();
    void MenuNext();
    void MenuConfirm();
    void BuildTestReport();
    bool ExportTestReport(bool bJson);
    int32 MenuCount() const;
    FNexusTrackedPose CapturePose() const;
    bool AcceptPose(const FNexusTrackedPose& Pose);
    void DisplayRemotePose(float Delta);
    bool HasFreshPose() const;
    bool HandTracked(const UMotionControllerComponent* Hand) const;
    void ApplySnap(float Sign);
    void ApplyTeleport();
    void ApplyGrip(bool bLeft, bool bPressed);
    void SendGrip(bool bLeft, bool bPressed);
    void RefreshLocalGrip(bool bLeft, const class UEnhancedPlayerInput* Input);
    void RecoverLocalGrip(bool bLeft);
    void SetHandGripVisual(bool bLeft, bool bGripping);
    void AnimateGlove(bool bLeft, float Curl, float IndexCurl);
    void PulseGrip(bool bLeft);
    UFUNCTION(Server, Unreliable) void ServerPose(const FNexusTrackedPose& Pose);
    UFUNCTION(Server, Reliable) void ServerSnap(bool bRight);
    UFUNCTION(Server, Reliable) void ServerTeleport();
    UFUNCTION(Server, Reliable) void ServerGrip(bool bLeft, bool bPressed);
    void MoveForward(const FInputActionValue& Value);
    void MoveRight(const FInputActionValue& Value);
    void SnapTurn(const FInputActionValue& Value);
    void ResetTurn();
    void GripLeft(const FInputActionValue& Value);
    void GripRight(const FInputActionValue& Value);
    void LoadDefaultInputAssets();
    void ReleaseLeft();
    void ReleaseRight();
    void TryTeleport();
    void BeginTeleportAim();
    void UpdateTeleportPreview();
    void EndTeleportAim();
    void TryGrab(UMotionControllerComponent* Hand, UPhysicsHandleComponent* Handle, UPhysicsHandleComponent* Other);
    void UpdateGrab(bool bLeft, float Delta);
    void ReleaseVRGrip(bool bLeft);
    bool TryActivateNearHand(UMotionControllerComponent* Hand);
    void WalkForward(float Value);
    void WalkRight(float Value);
    void LookYaw(float Value);
    void LookPitch(float Value);
    void StartDesktopSprint();
    void StopDesktopSprint();
    void StartDesktopJump();
    void StartDesktopCrouch();
    void StopDesktopCrouch();
    void PressDesktopGrab();
    void ReleaseDesktopGrab();
    void ApplyDesktopGrab(bool bPressed);
    void UpdateDesktopGrab();
    void RefreshXRControlMode();
    bool CanGrab(const UPrimitiveComponent* Component) const;
    UFUNCTION(Server, Reliable) void ServerDesktopGrab(bool bPressed);
};
