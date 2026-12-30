using UnrealBuildTool;

public class TutorialGameEditorTarget : TargetRules
{
    public TutorialGameEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Main");
    }
}
