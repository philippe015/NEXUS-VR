using UnrealBuildTool;
using System;
using System.Text.RegularExpressions;
public class NexusVR : ModuleRules
{
    public NexusVR(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] {
            "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "HeadMountedDisplay", "XRBase", "NavigationSystem", "OnlineSubsystem", "OnlineSubsystemUtils", "Json", "HTTP"
        });
        PrivateDependencyModuleNames.Add("RHI");
        string commit = Environment.GetEnvironmentVariable("NEXUS_GIT_COMMIT") ?? "unknown";
        if (!Regex.IsMatch(commit, "^[0-9a-fA-F]{40}$")) commit = "unknown";
        PublicDefinitions.Add("NEXUS_GIT_COMMIT=\"" + commit + "\"");
    }
}
