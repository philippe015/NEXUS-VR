#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NexusTestArena.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class USceneComponent;

UCLASS()
class NEXUSVR_API ANexusTestArena : public AActor
{
    GENERATED_BODY()
public:
    ANexusTestArena();
protected:
    virtual void BeginPlay() override;
private:
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMesh> Sphere;
    UStaticMeshComponent* AddBlock(FName Name, FVector Position, FVector Scale, bool bFloor = false);
    void SpawnProp(UStaticMesh* Mesh, FVector Position, FVector Scale, float Mass);
};
