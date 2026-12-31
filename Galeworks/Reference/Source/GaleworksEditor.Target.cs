using UnrealBuildTool;

public class GaleworksEditorTarget : TargetRules
{
    public GaleworksEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Galeworks");
    }
}
