using UnrealBuildTool;
public class NexusVREditorTarget : TargetRules
{
    public NexusVREditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("NexusVR");
    }
}
