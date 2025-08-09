// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License.

#include "AcousticsVolume.h"
#include "Runtime/Launch/Resources/Version.h"
#include "AcousticsEdMode.h"

AAcousticsVolume::AAcousticsVolume(const class FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
    VolumeType = AcousticsVolumeType::Include;
#if ENGINE_MAJOR_VERSION == 4 && ENGINE_MINOR_VERSION >= 20
    bIsEditorOnlyActor = true;
#endif

    Tags.Add(c_AcousticsNavigationTag);
}