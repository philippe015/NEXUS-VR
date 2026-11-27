#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NexusMigrationSave.h"
#include "NexusNetworkProp.generated.h"

class UStaticMesh;
class UStaticMeshComponent;

UCLASS()
class NEXUSVR_API ANexusNetworkProp : public AActor
{
    GENERATED_BODY()
public:
    ANexusNetworkProp();
    void Configure(bool bUseSphere, float Mass);
    FNexusPropCheckpoint CaptureCheckpoint() const;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
protected:
    virtual void BeginPlay() override;
private:
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Mesh;
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMesh> Sphere;
    UPROPERTY(ReplicatedUsing=OnRep_Shape) bool bSphere = false;
    UPROPERTY(ReplicatedUsing=OnRep_Shape) float MassKg = 1.f;
    UFUNCTION() void OnRep_Shape();
};
