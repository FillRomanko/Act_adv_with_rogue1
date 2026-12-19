using UnrealBuildTool;

public class Act_adv_with_rogueTarget : TargetRules
{
	public Act_adv_with_rogueTarget(TargetInfo Target) : base(Target)
	{
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		Type = TargetType.Game;
		ExtraModuleNames.Add("Act_adv_with_rogue");
	}
}