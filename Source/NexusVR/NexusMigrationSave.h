#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "NexusMigrationSave.generated.h"

USTRUCT()
struct FNexusPropCheckpoint
{
    GENERATED_BODY()
    UPROPERTY(SaveGame) FTransform Transform;
    UPROPERTY(SaveGame) bool bSphere=false;
    UPROPERTY(SaveGame) float MassKg=1.f;
};

USTRUCT()
struct FNexusCheckpoint
{
    GENERATED_BODY()
    UPROPERTY(SaveGame) int32 Schema=1;
    UPROPERTY(SaveGame) FGuid TransferId;
    UPROPERTY(SaveGame) FDateTime CreatedUtc;
    UPROPERTY(SaveGame) FTransform SuccessorTransform;
    UPROPERTY(SaveGame) TArray<FNexusPropCheckpoint> Props;
    bool IsValid() const;
};

UCLASS()
class NEXUSVR_API UNexusMigrationSave : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame) FNexusCheckpoint Checkpoint;
};
