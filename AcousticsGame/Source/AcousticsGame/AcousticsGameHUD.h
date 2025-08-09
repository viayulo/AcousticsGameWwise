// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "AcousticsGameHUD.generated.h"

UCLASS()
class AAcousticsGameHUD : public AHUD
{
    GENERATED_BODY()

public:
    AAcousticsGameHUD();

    /** Primary draw call for the HUD */
    virtual void DrawHUD() override;

private:
    /** Crosshair asset pointer */
    class UTexture2D* CrosshairTex;
    class UFont* Font;
};
