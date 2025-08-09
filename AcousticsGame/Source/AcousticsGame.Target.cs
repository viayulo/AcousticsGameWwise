// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License.

using UnrealBuildTool;
using System.Collections.Generic;

public class AcousticsGameTarget : TargetRules
{
	public AcousticsGameTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		ExtraModuleNames.Add("AcousticsGame");
	}
}
