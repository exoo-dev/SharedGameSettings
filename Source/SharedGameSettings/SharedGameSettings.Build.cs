// Copyright 2026 Nicolas Pauchet. All rights reserved.

using UnrealBuildTool;

public class SharedGameSettings : ModuleRules
{
	public SharedGameSettings(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
			{
				"Core",
				"CoreUObject",
				"DeveloperSettings",
				"Engine",
				"Json",
				"UMG"
			});

		PrivateDependencyModuleNames.AddRange(new string[]
			{
				"ApplicationCore",
				"AudioMixer",
				"AudioMixerCore",
				"RHI",
				"Slate",
				"SlateCore"
			});
	}
}
