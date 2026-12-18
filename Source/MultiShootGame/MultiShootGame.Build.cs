// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class MultiShootGame : ModuleRules
{
	public MultiShootGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "HeadMountedDisplay", "UMG", "Slate", "SlateCore", "Json", "AIModule", "AnimGraphRuntime", "PhysicsCore", "GameplayCameras", "GameplayTasks", "CascadeRuntime" 
		});
	}
}