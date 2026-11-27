#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "NexusVRCharacter.generated.h"

class UCameraComponent;
class USceneComponent;
class UMotionControllerComponent;
class UPhysicsHandleComponent;
class UInputMappingContext;
class UInputAction;

UCLASS(Blueprintable)
class NEXUSVR_API ANexusVRCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    ANexusVRCharacter();
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual void PawnClientRestart() override;
    virtual void UnPossessed() override;
protected:
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="VR") TObjectPtr<USceneComponent> VROrigin;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="VR") TObjectPtr<UCameraComponent> HMD;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="VR") TObjectPtr<UMotionControllerComponent> LeftHand;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="VR") TObjectPtr<UMotionControllerComponent> RightHand;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="VR") TObjectPtr<UMotionControllerComponent> RightAim;
    UPROPERTY(VisibleAnywhere, Category="VR") TObjectPtr<UPhysicsHandleComponent> LeftHandle;
    UPROPERTY(VisibleAnywhere, Category="VR") TObjectPtr<UPhysicsHandleComponent> RightHandle;

    UPROPERTY(EditDefaultsOnly, Category="VR|Input") TObjectPtr<UInputMappingContext> Mapping;
    UPROPERTY(EditDefaultsOnly, Category="VR|Input") TObjectPtr<UInputAction> MoveForwardAction;
    UPROPERTY(EditDefaultsOnly, Category="VR|Input") TObjectPtr<UInputAction> MoveRightAction;
    UPROPERTY(EditDefaultsOnly, Category="VR|Input") TObjectPtr<UInputAction> TurnAction;
    UPROPERTY(EditDefaultsOnly, Category="VR|Input") TObjectPtr<UInputAction> LeftGripAction;
    UPROPERTY(EditDefaultsOnly, Category="VR|Input") TObjectPtr<UInputAction> RightGripAction;
    UPROPERTY(EditDefaultsOnly, Category="VR|Input") TObjectPtr<UInputAction> TeleportAction;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="VR|Comfort") bool bSmoothMovement = false;
    UPROPERTY(EditAnywhere, Category="VR|Comfort", meta=(ClampMin="15",ClampMax="90")) float SnapDegrees = 30.f;
    UPROPERTY(EditAnywhere, Category="VR|Comfort", meta=(ClampMin="100",ClampMax="1500")) float TeleportRange = 800.f;
    UPROPERTY(EditAnywhere, Category="VR|Interaction", meta=(ClampMin="5",ClampMax="40")) float GrabRadius = 18.f;
private:
    bool bTurnLatched = false;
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
    void TryGrab(UMotionControllerComponent* Hand, UPhysicsHandleComponent* Handle, UPhysicsHandleComponent* Other);
    void UpdateGrab(UMotionControllerComponent* Hand, UPhysicsHandleComponent* Handle);
};
