// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License.

using UnrealBuildTool;
using System.Collections.Generic;

public class AcousticsGameEditorTarget : TargetRules
{
	public AcousticsGameEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		ExtraModuleNames.Add("AcousticsGame");
	}
}
