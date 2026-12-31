using UnrealBuildTool;

public class GaleKitTarget : TargetRules
{
    public GaleKitTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("GaleKit");
    }
}
