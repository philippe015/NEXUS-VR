#include "NexusVRGameMode.h"
#include "NexusVRCharacter.h"

ANexusVRGameMode::ANexusVRGameMode()
{
    DefaultPawnClass = ANexusVRCharacter::StaticClass();
}
