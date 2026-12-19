using UnrealBuildTool;

public class Act_adv_with_rogueEditorTarget : TargetRules
{
	public Act_adv_with_rogueEditorTarget(TargetInfo Target) : base(Target)
	{
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		Type = TargetType.Editor;
		ExtraModuleNames.Add("Act_adv_with_rogue");
	}
}