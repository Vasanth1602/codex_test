using UnrealBuildTool;

public class CipherCoveEditorTarget : TargetRules
{
    public CipherCoveEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
        ExtraModuleNames.Add("CipherCove");
    }
}
