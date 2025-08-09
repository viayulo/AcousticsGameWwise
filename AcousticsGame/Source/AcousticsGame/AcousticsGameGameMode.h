// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AcousticsGameGameMode.generated.h"

UCLASS(minimalapi)
class AAcousticsGameGameMode : public AGameModeBase
{
    GENERATED_BODY()

    virtual void BeginPlay() override;

public:
    AAcousticsGameGameMode();
};
