// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class MultiShootGameServerTarget : TargetRules
{
    public MultiShootGameServerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Server;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		CppStandard = CppStandardVersion.Cpp20;
		ExtraModuleNames.Add("MultiShootGame");
	}
}
