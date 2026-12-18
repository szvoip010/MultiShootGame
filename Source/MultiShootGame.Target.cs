// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class MultiShootGameTarget : TargetRules
{
	public MultiShootGameTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		CppStandard = CppStandardVersion.Cpp20;
		ExtraModuleNames.Add("MultiShootGame");
	}
}
