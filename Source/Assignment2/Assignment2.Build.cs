// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Assignment2 : ModuleRules
{
	public Assignment2(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate"
		});

		PrivateDependencyModuleNames.AddRange(new string[] {
			"Slate",
			"SlateCore"
		});

		PublicIncludePaths.AddRange(new string[] {
			"Assignment2",
			"Assignment2/Multiplayer",
			"Assignment2/Variant_Platforming",
			"Assignment2/Variant_Platforming/Animation",
			"Assignment2/Variant_Combat",
			"Assignment2/Variant_Combat/AI",
			"Assignment2/Variant_Combat/Animation",
			"Assignment2/Variant_Combat/Gameplay",
			"Assignment2/Variant_Combat/Interfaces",
			"Assignment2/Variant_Combat/UI",
			"Assignment2/Variant_SideScrolling",
			"Assignment2/Variant_SideScrolling/AI",
			"Assignment2/Variant_SideScrolling/Gameplay",
			"Assignment2/Variant_SideScrolling/Interfaces",
			"Assignment2/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
