using UnrealBuildTool;

public class GaleKitEditorTarget : TargetRules
{
    public GaleKitEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("GaleKit");
    }
}
