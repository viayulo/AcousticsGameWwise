// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License.

#include "AcousticsGameSoundSource.h"

// Sets default values
AAcousticsGameSoundSource::AAcousticsGameSoundSource(const class FObjectInitializer& ObjectInitializer)
{
    // Collision sphere
    Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
    Sphere->SetupAttachment(RootComponent);
    Sphere->InitSphereRadius(3.0f);
    Sphere->CanCharacterStepUpOn = ECB_No;
    Sphere->SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Unwalkable, 0.f));
    Sphere->CanCharacterStepUpOn = ECB_No;
    Sphere->SetEnableGravity(false);

    // Set as root component
    RootComponent = Sphere;

    // Mesh sphere
    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    Mesh->SetupAttachment(RootComponent);

    // Use a ProjectileMovementComponent to govern this projectile's movement
    ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileComp"));
    ProjectileMovement->UpdatedComponent = Sphere;
    ProjectileMovement->InitialSpeed = 0.f;
    ProjectileMovement->Velocity = {0.f, 0.f, 0.f};
    ProjectileMovement->MaxSpeed = SpeedMultiplier;
    ProjectileMovement->bRotationFollowsVelocity = false;
    ProjectileMovement->bShouldBounce = true;
    ProjectileMovement->ProjectileGravityScale = 0.0f;
    ProjectileMovement->Bounciness = 1.0f;
    ProjectileMovement->Friction = 0.0f;
    ProjectileMovement->BounceVelocityStopSimulatingThreshold = 5.0f;

    // Acoustics audio component for the demo sounds loop
    AcousticsAudioComponent = CreateDefaultSubobject<UAcousticsAudioComponent>(TEXT("AcousticsAudioComp"));
    AcousticsAudioComponent->SetupAttachment(Sphere);

    PlayModeState = PlayModeState::Stopped;

    SpeedMultiplier = 1000.0f;
}

// Called when the game starts or when spawned
void AAcousticsGameSoundSource::BeginPlay()
{
    Super::BeginPlay();

    // Reset the demo loop sounds during every level start
    PostAkEvent(TEXT("DemoSounds_ResetPlaylist"));
}

void AAcousticsGameSoundSource::PlayPause()
{
    FName eventName = "";
    if (PlayModeState == PlayModeState::Playing)
    {
        eventName = TEXT("DemoSounds_Pause");
        PlayModeState = PlayModeState::Paused;
    }
    else if (PlayModeState == PlayModeState::Paused)
    {
        eventName = TEXT("DemoSounds_Resume");
        PlayModeState = PlayModeState::Playing;
    }
    else // Stopped
    {
        eventName = TEXT("DemoSounds_Play");
        PlayModeState = PlayModeState::Playing;
    }
    PostAkEvent(eventName);
}

void AAcousticsGameSoundSource::NextClip()
{
    // Move to the next clip in the demo loop. Stop the current clip first
    PostAkEvent(TEXT("DemoSounds_Stop"));
    PostAkEvent(TEXT("DemoSounds_Play"));
    PlayModeState = PlayModeState::Playing;
}

void AAcousticsGameSoundSource::PlaceSoundSource(FVector spawnLocation)
{
    // Place the sound source in front of player
    ProjectileMovement->SetVelocityInLocalSpace(FVector::ZeroVector);
    SetActorLocation(spawnLocation);
}

void AAcousticsGameSoundSource::ShootSoundSource(FVector spawnLocation, FRotator spawnRotation)
{
    // Shoot the sound source in front of player
    SetActorLocation(spawnLocation);
    SetActorRotation(spawnRotation);
    ProjectileMovement->SetVelocityInLocalSpace(FVector::ForwardVector * SpeedMultiplier);
}

FString AAcousticsGameSoundSource::GetCurrentStateName()
{
    if (PlayModeState == PlayModeState::Paused)
    {
        return "Paused";
    }
    else if (PlayModeState == PlayModeState::Playing)
    {
        return "Playing";
    }
    else // Stopped
    {
        return "Stopped";
    }
}

void AAcousticsGameSoundSource::PostAkEvent(FName eventName)
{
    AcousticsAudioComponent->AkAudioEvent = NewObject<UAkAudioEvent>(GetTransientPackage(), eventName);
    auto AudioDevice = FAkAudioDevice::Get();
    AudioDevice->PostEvent(AcousticsAudioComponent->AkAudioEvent, this);
}