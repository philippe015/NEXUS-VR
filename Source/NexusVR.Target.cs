using UnrealBuildTool;
public class NexusVRTarget : TargetRules
{
    public NexusVRTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("NexusVR");
    }
}
