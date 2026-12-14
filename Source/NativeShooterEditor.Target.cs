using UnrealBuildTool;
using System.Collections.Generic;

public class NativeShooterEditorTarget : TargetRules
{
	public NativeShooterEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("NativeShooter");
	}
}
