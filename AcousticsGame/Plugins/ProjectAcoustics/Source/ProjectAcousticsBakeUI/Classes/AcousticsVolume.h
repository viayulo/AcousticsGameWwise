// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License.

#pragma once

#include "GameFramework/Volume.h"
#include "AcousticsVolume.generated.h"

UENUM()
enum class AcousticsVolumeType : uint8
{
    Include,
    Exclude
};

UCLASS(ClassGroup = ProjectAcoustics, hidecategories = (Advanced, Attachment), BlueprintType)
class AAcousticsVolume : public AVolume
{
    GENERATED_UCLASS_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = AcousticsVolume)
    AcousticsVolumeType VolumeType;

    // This class only helps with Acoustics pre-bake design, and is not meant for use in-game.
    virtual bool IsEditorOnly() const override
    {
        return true;
    }
};