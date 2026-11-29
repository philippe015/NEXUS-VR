using UnrealBuildTool;
public class NexusVR : ModuleRules
{
    public NexusVR(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] {
            "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "HeadMountedDisplay", "XRBase", "NavigationSystem", "OnlineSubsystem", "OnlineSubsystemUtils", "Json"
        });
    }
}
