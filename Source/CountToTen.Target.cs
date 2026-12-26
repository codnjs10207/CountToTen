using UnrealBuildTool;

public class CountToTenTarget : TargetRules
{
	public CountToTenTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("CountToTen");
	}
}
