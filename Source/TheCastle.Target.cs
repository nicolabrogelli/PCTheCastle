using UnrealBuildTool;

public class TheCastleTarget : TargetRules
{
	public TheCastleTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("TheCastle");
	}
}
