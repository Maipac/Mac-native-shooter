using UnrealBuildTool;

public class NativeShooter : ModuleRules
{
	public NativeShooter(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// The code is organised in subfolders (Core/, Character/, ...) and includes headers
		// relative to the module root, e.g. #include "Core/ShooterGameMode.h".
		// Newer build settings versions no longer add the module root as an include path.
		PrivateIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"OnlineSubsystem",
			"OnlineSubsystemUtils",
			"Slate",
			"SlateCore"
		});
	}
}
