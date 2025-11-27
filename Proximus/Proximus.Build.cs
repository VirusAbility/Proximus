// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Proximus : ModuleRules
{
	public Proximus(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", 
			"CoreUObject", 
			"Engine", 
			"InputCore", 
			"EnhancedInput",
			"HeadMountedDisplay",
			"NavigationSystem",
			"AIModule",
			"Niagara",
			"PhysicsCore",
			"GameplayAbilities",
			"GameplayTags",
			"GameplayTasks"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{			
			"GameFeatures",
			
			"OnlineSubsystem",
			"OnlineSubsystemSteam",
			
			"UMG",
			"Slate",
			"SlateCore",
			
			"NetCore",
			"Sockets",
			"OnlineSubsystemUtils",
			
			"AssetRegistry",
			
			"DLCInBlueprints"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
		
		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
