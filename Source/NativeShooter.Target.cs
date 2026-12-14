using UnrealBuildTool;
using System.Collections.Generic;

public class NativeShooterTarget : TargetRules
{
	public NativeShooterTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("NativeShooter");
	}
}
