// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License.

#pragma once
#include "AkInclude.h"
#include "Components/SceneComponent.h"
#include "AkAudioDevice.h"
#include "AkComponent.h"
#include "IAcoustics.h"
#include "AcousticsAudioComponent.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogProjectAcoustics, Log, All);

UCLASS(
    hidecategories = Auto, AutoExpandCategories = (AkComponent, Acoustics), BlueprintType, Blueprintable,
    ClassGroup = Acoustics, meta = (BlueprintSpawnableComponent))
class PROJECTACOUSTICS_API UAcousticsAudioComponent : public UAkComponent
{
    GENERATED_UCLASS_BODY()

    /** Range: 0 to 2: Apply a multiplier to the occlusion dB level computed from physics.
    If this multiplier is greater than 1, occlusion will be exaggerated, while values less than 1 make
    the occlusion effect more subtle, and a value of 0 disables occlusion. */
    UPROPERTY(
        EditAnywhere, BlueprintReadWrite, Category = "Acoustics",
        meta = (UIMin = 0, ClampMin = 0, UIMax = 2, ClampMax = 2))
    float OcclusionMultiplier;

    /** Range: -20 to 20. Adds specified dB value to reverb level computed
      from physics. Positive values make a sound more reverberant, negative values make a
      sound more dry. */
    UPROPERTY(
        EditAnywhere, BlueprintReadWrite, Category = "Acoustics",
        meta = (UIMin = -20, ClampMin = -20, UIMax = 20, ClampMax = 20))
    float WetnessAdjustment;

    /** Range: 0 to 2. Applies a multiplier to the reverb decay time from physics.
      For example, if the bake result specifies a decay time of 500 milliseconds, but this value is set
      to 2, the decay time applied to the source is 1 second. */
    UPROPERTY(
        EditAnywhere, BlueprintReadWrite, Category = "Acoustics",
        meta = (UIMin = 0, ClampMin = 0, UIMax = 2, ClampMax = 2))
    float DecayTimeMultiplier;

    /** Range: -1 to 1.  The acoustics system computes a continuous
    value between 0 and 1, 0 meaning the player is fully indoors and 1 being outdoors.
     This is an additive adjustment to this value.
     Setting this to 1 will make a source always sound completely outdoors,
     while setting it to -1 will make it always sound indoors. */
    UPROPERTY(
        EditAnywhere, BlueprintReadWrite, Category = "Acoustics",
        meta = (UIMin = -1, ClampMin = -1, UIMax = 1, ClampMax = 1))
    float OutdoornessAdjustment;

    /** Range: -60 to 0. Specify additional dry signal propagated
     *  in straight line from source to listener through geometry, in dB. */
    UPROPERTY(
        EditAnywhere, BlueprintReadWrite, Category = "Acoustics",
        meta = (UIMin = -60, ClampMin = -60, UIMax = 0, ClampMax = 0))
    float TransmissionDb;

    /* Range: -1 to 1. Changes how wet-dry ratio changes with distance.
     * Values smaller than 0 makes the source sound drier and more intimate,
     * larger than zero makes a sound more aggressively reverberant as it moves
     * away from the listener.
     */
    UPROPERTY(
        EditAnywhere, BlueprintReadWrite, Category = "Acoustics",
        meta = (UIMin = -1, ClampMin = -1, UIMax = 1, ClampMax = 1))
    float WetRatioDistanceWarp;

    // Trigger this sound during this component's OnBeginPlay?
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Acoustics")
    bool PlayOnStart;

public:
    /** Show acoustic parameters in-editor */
    UPROPERTY(EditAnywhere, Category = "Acoustics|Debug Controls")
    bool ShowAcousticParameters;
#if CPP
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void
    TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
    virtual void OnUnregister() override;

    // Do nothing on update transform -- the tick function handles all pertinent update logic
    // We need to override this function to disable the underlying AkComponent's implementation, which can break our
    // intended functionality
    virtual void
    OnUpdateTransform(EUpdateTransformFlags UpdateTransformFlags, ETeleportType Teleport = ETeleportType::None) override
    {
    }
#endif

private:
    void SetWwiseDryPath(
        FAkAudioDevice* AudioDevice, UAkComponent* curListener, const FVector sourceLocation,
        const FVector listenerPosition, const IAcoustics& acoustics, const TritonWwiseParams& wwiseParams);

    IAcoustics* m_Acoustics;
};
