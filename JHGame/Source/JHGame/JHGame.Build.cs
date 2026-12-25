// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class JHGame : ModuleRules
{
	public JHGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		ForceIncludeFiles.Add(System.IO.Path.Combine(ModuleDirectory, "JHAssert.h"));
		ForceIncludeFiles.Add(System.IO.Path.Combine(ModuleDirectory, "JHStatusCode.h"));

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"UMG",
			"Slate",
			"SlateCore",
			"JHProtocol"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { "Sockets", "Protobuf" });

		PublicIncludePaths.AddRange(new string[] {
			"JHGame"
		});

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
