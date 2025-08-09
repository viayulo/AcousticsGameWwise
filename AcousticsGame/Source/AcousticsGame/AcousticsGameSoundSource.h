// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "AkInclude.h"
#include "AkAudioDevice.h"
#include "AkComponent.h"
#include "AkAudioEvent.h"
#include "AcousticsAudioComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "AcousticsGameSoundSource.generated.h"

enum PlayModeState
{
    Stopped,
    Playing,
    Paused
};

UCLASS(config = Game)
class AAcousticsGameSoundSource : public AActor
{
    GENERATED_UCLASS_BODY()

    UPROPERTY(VisibleAnywhere, Category = Collision, meta = (AllowPrivateAccess = "true"))
    USphereComponent* Sphere;

    UPROPERTY(VisibleDefaultsOnly, Category = Mesh, meta = (AllowPrivateAccess = "true"))
    UStaticMeshComponent* Mesh;

    /* Acoustics object component */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
    UAcousticsAudioComponent* AcousticsAudioComponent;

    /** Projectile movement component */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
    UProjectileMovementComponent* ProjectileMovement;

    UPROPERTY(VisibleAnywhere, Category = "HUD", BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
    FString Name;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Acoustics", meta = (UIMin = 0, ClampMax = 2500))
    float SpeedMultiplier;

public:
    UFUNCTION(BlueprintPure, Category = "HUD")
    FString GetCurrentStateName();

    virtual void PlayPause();
    virtual void NextClip();
    virtual void PlaceSoundSource(FVector spawnLocation);
    virtual void ShootSoundSource(FVector spawnLocation, FRotator spawnRotation);

protected:
    // Called when the game starts or when spawned
    virtual void BeginPlay() override;

private:
    void PostAkEvent(FName eventName);
    PlayModeState PlayModeState;
};
