// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License.

#include "AcousticsAudioComponent.h"
#include "TritonWwiseParams.h"
#include "MathUtils.h"
#include "AkComponent.h"
#include "AkAudioEvent.h"
#include <Classes/GameFramework/HUD.h>
#include <Classes/GameFramework/PlayerController.h>

DEFINE_LOG_CATEGORY(LogProjectAcoustics);
constexpr float TRANSMISSION_DEFAULT_DB = -60.0f;

static TAutoConsoleVariable<int32>
    CVarAcousticDebug(TEXT("PA.ShowParameters"), 0, TEXT("Show debug info for Project Acoustics"));

UAcousticsAudioComponent::UAcousticsAudioComponent(const class FObjectInitializer& ObjectInitializer)
    : UAkComponent(ObjectInitializer)
{
    // Do not use Wwise's occlusion/reverb behavior.
    OcclusionRefreshInterval = 0.0f;
    UseReverbVolumes(false);
    EnableSpotReflectors = 0;
    bUseSpatialAudio = false;

    auto d = UserDesign::Default();
    OcclusionMultiplier = d.OcclusionMultiplier;
    WetnessAdjustment = d.WetnessAdjustment;
    DecayTimeMultiplier = d.DecayTimeMultiplier;
    OutdoornessAdjustment = d.OutdoornessAdjustment;
    WetRatioDistanceWarp = d.DRRDistanceWarp;
    TransmissionDb = TRANSMISSION_DEFAULT_DB;
    ShowAcousticParameters = false;
    PlayOnStart = true;

    m_Acoustics = nullptr;
}

void UAcousticsAudioComponent::BeginPlay()
{
    Super::BeginPlay();

    // cache module instance
    if (IAcoustics::IsAvailable())
    {
        m_Acoustics = &(IAcoustics::Get());
    }

    if (PlayOnStart)
    {
        FAkAudioDevice* AkAudioDevice = FAkAudioDevice::Get();
        if (AkAudioDevice)
        {
            AkAudioDevice->SetAttenuationScalingFactor(this, AttenuationScalingFactor);
            AkAudioDevice->PostEvent(GET_AK_EVENT_NAME(AkAudioEvent, EventName), this, 0, nullptr, nullptr);
        }
    }
}

void UAcousticsAudioComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    // Make sure to stop audio when this component goes away
    // Otherwise, Wwise will let it continue to play
    Stop();

    Super::EndPlay(EndPlayReason);
}

void UAcousticsAudioComponent::OnUnregister()
{
#if !UE_BUILD_SHIPPING
    if (m_Acoustics)
    {
        // Tell debug renderer this source is going away so stop rendering it
        m_Acoustics->UpdateSourceDebugInfo(
            GetAkGameObjectID(),
            ShowAcousticParameters || CVarAcousticDebug.GetValueOnGameThread() > 0,
            AkAudioEvent ? AkAudioEvent->GetFName() : "",
            true);
    }
#endif

    Super::OnUnregister();
}

void UAcousticsAudioComponent::TickComponent(
    float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    // Do not continue to querying acoustics if:
    //    - Acoustics module isn't available
    //    - We're not in game mode
    //    - The source isn't playing, and we're not displaying debug data
    if (!m_Acoustics || !GetWorld()->IsGameWorld() ||
        (!HasActiveEvents() && !(ShowAcousticParameters || CVarAcousticDebug.GetValueOnGameThread() > 0)))
    {
        return;
    }

    auto* AudioDevice = FAkAudioDevice::Get();

    // Can't do anything if AudioDevice isn't initialized
    if (AudioDevice == nullptr)
    {
        return;
    }

    // All checks passed -- query triton for this source
    FVector sourceLocation = this->GetComponentLocation();
    AkGameObjectID sourceID = GetAkGameObjectID();

    // Loop through all listeners and update parameters for each one

    TritonWwiseParams wwiseParams;
    UAkComponent* listener = AudioDevice->GetSpatialAudioListener();
    const auto listenerPosition = listener->GetPosition();

    wwiseParams.Design = {OcclusionMultiplier,
                          WetnessAdjustment,
                          DecayTimeMultiplier,
                          OutdoornessAdjustment,
                          TransmissionDb,
                          WetRatioDistanceWarp};

    bool acousticsSuccess = m_Acoustics->UpdateWwiseParameters(sourceID, sourceLocation, listenerPosition, wwiseParams);

#if !UE_BUILD_SHIPPING
    // Note: This call must be after acoustics computation as this information
    // is combined with internal acoustics debug information from prior call
    m_Acoustics->UpdateSourceDebugInfo(
        sourceID,
        this->ShowAcousticParameters || CVarAcousticDebug.GetValueOnGameThread() > 0,
        AkAudioEvent ? AkAudioEvent->GetFName() : "",
        false);
#endif
    // If query fails, don't update Wwise so that momentary failures
    // like listener head poking into a wall don't cause glitches
    if (!acousticsSuccess)
    {
        return;
    }

    const auto& ac = *m_Acoustics;
    SetWwiseDryPath(AudioDevice, listener, sourceLocation, listenerPosition, ac, wwiseParams);
}

void UAcousticsAudioComponent::SetWwiseDryPath(
    FAkAudioDevice* AudioDevice, UAkComponent* listener, const FVector sourceLocation, const FVector listenerPosition,
    const IAcoustics& acoustics, const TritonWwiseParams& wwiseParams)
{
    TArray<FTransform> transformsArray;
    TArray<float> wwiseObsValues;
    TArray<float> wwiseOccValues;

    // DIRECT/TRANSMITTED PATH
    // This is rendered in line-of-sight direction with Euclidean distance attenuation
    {
        auto directPathTransform = FTransform(GetComponentRotation(), sourceLocation);

        // The direct path is 100% occluded, unless the user has specified a non-default transmission effect
        transformsArray.Add(directPathTransform);
        wwiseObsValues.Add(0.0f);
        wwiseOccValues.Add(FMath::Clamp(TransmissionDb / TRANSMISSION_DEFAULT_DB, 0.0f, 1.0f));
    }

    // DIFFRACTED SHORTEST PATH
    // This is rendered coming as diffracted and attenuated around obstructions
    {
        float shortestDist = acoustics.TritonDelayToUnrealDistance(wwiseParams.TritonParams.DirectDelay);
        const float az = wwiseParams.TritonParams.DirectAzimuth;
        const float el = wwiseParams.TritonParams.DirectElevation;
        FVector portalDir = acoustics.TritonSphericalToUnrealCartesian(az, el);

        // Place portalled source at a distance equal to shortest path in portal direction.
        // This ensures Wwise will apply distance attenuation based on the "unfolded"
        // path length from source to listener that goes around obstructions
        FVector shortestPathSourcePos = listenerPosition + (portalDir * shortestDist);
        auto shortestPathTransform = FTransform(GetComponentRotation(), shortestPathSourcePos);

        // Arrival path uses the Project Acoustics-reported occlusion value.
        // Obstruction is turned off for the arrival path
        transformsArray.Add(shortestPathTransform);
        wwiseObsValues.Add(0);

        // Occlusion design is applied outside the mixer plugin because this value
        // will pass through Wwise's occlusion and distance attenuation design curves,
        // with final designed dry gain value available inside plugin.
        const float DesignedDirect = wwiseParams.TritonParams.DirectLoudnessDB * wwiseParams.Design.OcclusionMultiplier;
        auto occlusionValue = FMath::Clamp(DesignedDirect / -100.0f, 0.0f, 1.0f);
        wwiseOccValues.Add(occlusionValue);
    }

    // Configure multiple positions and their corresponding occlusion/obstruction values.
    AudioDevice->SetMultiplePositions(this, transformsArray, AkMultiPositionType::MultiDirections);
    AudioDevice->SetMultipleObstructionAndOcclusion(this, listener, wwiseObsValues, wwiseOccValues);
}