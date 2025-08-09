// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License.

#include "AcousticsGameGameMode.h"
#include "AcousticsGameHUD.h"
#include "AcousticsGameCharacter.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Blueprint/UserWidget.h"

AAcousticsGameGameMode::AAcousticsGameGameMode() : Super()
{
    // set default pawn class to our Blueprinted character
    static ConstructorHelpers::FClassFinder<APawn> PlayerPawnClassFinder(
        TEXT("/Game/FirstPersonCPP/Blueprints/FirstPersonCharacter"));
    DefaultPawnClass = PlayerPawnClassFinder.Class;

    // use our custom HUD class
    HUDClass = AAcousticsGameHUD::StaticClass();
}

void AAcousticsGameGameMode::BeginPlay()
{
    Super::BeginPlay();
}
