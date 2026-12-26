using UnrealBuildTool;

public class CountToTenEditorTarget : TargetRules
{
	public CountToTenEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("CountToTen");
	}
}
