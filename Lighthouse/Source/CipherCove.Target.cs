using UnrealBuildTool;

public class CipherCoveTarget : TargetRules
{
    public CipherCoveTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
        ExtraModuleNames.Add("CipherCove");
    }
}
