// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AcousticsGameCharacter.generated.h"

class UInputComponent;
class AAcousticsGameSoundSource;

enum class DesignControl
{
    OcclusionMultiplier = 0,
    WetnessAdjustment = 1,
    DecayTimeMultiplier = 2,
    OutdoornessAdjustment = 3,
    TransmissionDb = 4,
    WetRatioDistance = 5
};

UCLASS(config = Game)
class AAcousticsGameCharacter : public ACharacter
{
    GENERATED_UCLASS_BODY()

    /** Pawn mesh: 1st person view (arms; seen only by self) */
    UPROPERTY(VisibleDefaultsOnly, Category = Mesh)
    class USkeletalMeshComponent* Mesh1P;

    /** Gun mesh: 1st person view (seen only by self) */
    UPROPERTY(VisibleDefaultsOnly, Category = Mesh)
    class USkeletalMeshComponent* FP_Gun;

    /** Location on gun mesh where projectiles should spawn. */
    UPROPERTY(VisibleDefaultsOnly, Category = Mesh)
    class USceneComponent* FP_MuzzleLocation;

    /** Gun mesh: VR view (attached to the VR controller directly, no arm, just the actual gun) */
    UPROPERTY(VisibleDefaultsOnly, Category = Mesh)
    class USkeletalMeshComponent* VR_Gun;

    /** Location on VR gun mesh where projectiles should spawn. */
    UPROPERTY(VisibleDefaultsOnly, Category = Mesh)
    class USceneComponent* VR_MuzzleLocation;

    /** First person camera */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
    class UCameraComponent* FirstPersonCameraComponent;

    /** Motion controller (right hand) */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
    class UMotionControllerComponent* R_MotionController;

    /* Acoustics object component */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
    class UAcousticsAudioComponent* AcousticsAudioComponent;

    UPROPERTY(EditAnywhere, Category = HUD)
    AAcousticsGameSoundSource* CurrentSoundSource;

    DesignControl CurrentDesignControl;

protected:
    virtual void BeginPlay();

public:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
    AAcousticsGameSoundSource* SoundSource1;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
    AAcousticsGameSoundSource* SoundSource2;

    /** Base turn rate, in deg/sec. Other scaling may affect final turn rate. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera)
    float BaseTurnRate;

    /** Base look up/down rate, in deg/sec. Other scaling may affect final rate. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera)
    float BaseLookUpRate;

    /** Gun muzzle's offset from the characters location */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Gameplay)
    FVector GunOffset;

    /** Sound to play each time we fire */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Gameplay)
    class USoundBase* FireSound;

    /** AnimMontage to play each time we fire */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Gameplay)
    class UAnimMontage* FireAnimation;

    /** Whether to use motion controller location for aiming. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Gameplay)
    uint32 bUsingMotionControllers : 1;

    UFUNCTION(BlueprintPure, Category = "HUD")
    int32 GetCurrentSoundSourceId();

    UFUNCTION(BlueprintPure, Category = "HUD")
    AAcousticsGameSoundSource* GetCurrentSoundSource();

    UFUNCTION(BlueprintPure, Category = "HUD")
    FString GetCurrentDesignControlText();

protected:
    /** Fires a projectile. */
    void OnFire();

    /** Resets HMD orientation and position in VR. */
    void OnResetVR();

    /** Handles moving forward/backward */
    void MoveForward(float Val);

    /** Handles stafing movement, left and right */
    void MoveRight(float Val);

    /** Place a sound source in front of player's current position */
    void PlaceSoundSource();

    /** Shoot a sound source in front of player's current position */
    void ShootSoundSource();

    /** Play the next clip on the current sound source */
    void NextClip();

    /** Play or pause the current sound source */
    void PlayPauseClip();

    /** Select the next sound source */
    void NextSoundSource();

    /** Adjust currently selected design control. sign indicates adjust direction */
    void AdjustDesignControl(float sign);

    /** Select the next design control */
    void NextDesignControl();

    /** Set the currently selected design control to its default value */
    void RevertDesignControl();

    /**
     * Called via input to turn at a given rate.
     * @param Rate	This is a normalized rate, i.e. 1.0 means 100% of desired turn rate
     */
    void TurnAtRate(float Rate);

    /**
     * Called via input to turn look up/down at a given rate.
     * @param Rate	This is a normalized rate, i.e. 1.0 means 100% of desired turn rate
     */
    void LookUpAtRate(float Rate);

    struct TouchData
    {
        TouchData()
        {
            bIsPressed = false;
            Location = FVector::ZeroVector;
        }
        bool bIsPressed;
        ETouchIndex::Type FingerIndex;
        FVector Location;
        bool bMoved;
    };
    void BeginTouch(const ETouchIndex::Type FingerIndex, const FVector Location);
    void EndTouch(const ETouchIndex::Type FingerIndex, const FVector Location);
    void TouchUpdate(const ETouchIndex::Type FingerIndex, const FVector Location);
    TouchData TouchItem;

protected:
    // APawn interface
    virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;
    // End of APawn interface

    /*
     * Configures input for touchscreen devices if there is a valid touch interface for doing so
     *
     * @param	InputComponent	The input component pointer to bind controls to
     * @returns true if touch controls were enabled.
     */
    bool EnableTouchscreenMovement(UInputComponent* InputComponent);

public:
    /** Returns Mesh1P subobject **/
    FORCEINLINE class USkeletalMeshComponent* GetMesh1P() const
    {
        return Mesh1P;
    }
    /** Returns FirstPersonCameraComponent subobject **/
    FORCEINLINE class UCameraComponent* GetFirstPersonCameraComponent() const
    {
        return FirstPersonCameraComponent;
    }
};
