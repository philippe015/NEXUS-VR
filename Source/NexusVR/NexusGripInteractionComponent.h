#pragma once

#include "Components/ActorComponent.h"
#include "NexusGripInteractionComponent.generated.h"

class UPrimitiveComponent;
class APawn;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNexusGripActivated, APawn*, Player, UPrimitiveComponent*, Contact);

// Add to a button or equipment actor with a visibility-query collision shape.
UCLASS(ClassGroup=(NexusVR), meta=(BlueprintSpawnableComponent))
class NEXUSVR_API UNexusGripInteractionComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintAssignable, Category="NEXUS VR")
    FNexusGripActivated OnGripActivated;
};
