// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License.

#include "AcousticsGameCharacter.h"
#include "AcousticsGameSoundSource.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/InputSettings.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "MotionControllerComponent.h"
#include "XRMotionControllerBase.h" // for FXRMotionControllerBase::RightHandSourceId
#include "AkInclude.h"
#include "AkAudioDevice.h"
#include "AkComponent.h"
#include "AcousticsAudioComponent.h"
#include "TritonWwiseParams.h"
#include "AcousticsGameHUD.h"

//////////////////////////////////////////////////////////////////////////
// AAcousticsGameCharacter

AAcousticsGameCharacter::AAcousticsGameCharacter(const class FObjectInitializer& ObjectInitializer)
{
    // Set size for collision capsule
    GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);

    // set our turn rates for input
    BaseTurnRate = 45.f;
    BaseLookUpRate = 45.f;

    // Create a CameraComponent
    FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
    FirstPersonCameraComponent->SetupAttachment(GetCapsuleComponent());
    FirstPersonCameraComponent->RelativeLocation = FVector(-39.56f, 1.75f, 64.f); // Position the camera
    FirstPersonCameraComponent->bUsePawnControlRotation = true;

    // Create a mesh component that will be used when being viewed from a '1st person' view (when controlling this pawn)
    Mesh1P = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("CharacterMesh1P"));
    Mesh1P->SetOnlyOwnerSee(true);
    Mesh1P->SetupAttachment(FirstPersonCameraComponent);
    Mesh1P->bCastDynamicShadow = false;
    Mesh1P->CastShadow = false;
    Mesh1P->RelativeRotation = FRotator(1.9f, -19.19f, 5.2f);
    Mesh1P->RelativeLocation = FVector(-0.5f, -4.4f, -155.7f);

    // Create a gun mesh component
    FP_Gun = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("FP_Gun"));
    FP_Gun->SetOnlyOwnerSee(true); // only the owning player will see this mesh
    FP_Gun->bCastDynamicShadow = false;
    FP_Gun->CastShadow = false;
    // FP_Gun->SetupAttachment(Mesh1P, TEXT("GripPoint"));
    FP_Gun->SetupAttachment(RootComponent);

    FP_MuzzleLocation = CreateDefaultSubobject<USceneComponent>(TEXT("MuzzleLocation"));
    FP_MuzzleLocation->SetupAttachment(FP_Gun);
    FP_MuzzleLocation->SetRelativeLocation(FVector(0.2f, 48.4f, -10.6f));

    // Default offset from the character location for projectiles to spawn
    GunOffset = FVector(100.0f, 0.0f, 10.0f);

    // Set up acoustics component for the impulse response firing
    AcousticsAudioComponent = CreateDefaultSubobject<UAcousticsAudioComponent>(TEXT("AcousticsAudioComp"));
    AcousticsAudioComponent->SetupAttachment(RootComponent);

    // Note: The ProjectileClass and the skeletal mesh/anim blueprints for Mesh1P, FP_Gun, and VR_Gun
    // are set in the derived blueprint asset named MyCharacter to avoid direct content references in C++.

    // Create VR Controllers.
    R_MotionController = CreateDefaultSubobject<UMotionControllerComponent>(TEXT("R_MotionController"));
    R_MotionController->MotionSource = FXRMotionControllerBase::RightHandSourceId;
    R_MotionController->SetupAttachment(RootComponent);

    // Create a gun and attach it to the right-hand VR controller.
    // Create a gun mesh component
    VR_Gun = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("VR_Gun"));
    VR_Gun->SetOnlyOwnerSee(true); // only the owning player will see this mesh
    VR_Gun->bCastDynamicShadow = false;
    VR_Gun->CastShadow = false;
    VR_Gun->SetupAttachment(R_MotionController);
    VR_Gun->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));

    VR_MuzzleLocation = CreateDefaultSubobject<USceneComponent>(TEXT("VR_MuzzleLocation"));
    VR_MuzzleLocation->SetupAttachment(VR_Gun);
    VR_MuzzleLocation->SetRelativeLocation(FVector(0.000004, 53.999992, 10.000000));
    VR_MuzzleLocation->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f)); // Counteract the rotation of the VR gun model.

    // Set the following to true to turn motion controllers on by default:
    bUsingMotionControllers = false;
}

void AAcousticsGameCharacter::BeginPlay()
{
    // Call the base class
    Super::BeginPlay();

    CurrentDesignControl = DesignControl::OcclusionMultiplier;

    // Start playing the first sound source on start
    if (SoundSource1 != nullptr)
    {
        CurrentSoundSource = SoundSource1;
        CurrentSoundSource->PlayPause();
    }

    auto AudioDevice = FAkAudioDevice::Get();
    AudioDevice->PostEvent(TEXT("Seahawks_ResetPlaylist"), this, 0, nullptr, nullptr, false);

    // Attach gun mesh component to Skeleton, doing it here because the skeleton is not yet created in the constructor
    FP_Gun->AttachToComponent(
        Mesh1P, FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true), TEXT("GripPoint"));

    // Show or hide the two versions of the gun based on whether or not we're using motion controllers.
    if (bUsingMotionControllers)
    {
        VR_Gun->SetHiddenInGame(false, true);
        Mesh1P->SetHiddenInGame(true, true);
    }
    else
    {
        VR_Gun->SetHiddenInGame(true, true);
        Mesh1P->SetHiddenInGame(false, true);
    }
}

//////////////////////////////////////////////////////////////////////////
// Input

void AAcousticsGameCharacter::SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent)
{
    // set up gameplay key bindings
    check(PlayerInputComponent);

    // Bind jump events
    PlayerInputComponent->BindAction("Jump", IE_Pressed, this, &ACharacter::Jump);
    PlayerInputComponent->BindAction("Jump", IE_Released, this, &ACharacter::StopJumping);

    // Bind fire event
    PlayerInputComponent->BindAction("Fire", IE_Pressed, this, &AAcousticsGameCharacter::OnFire);

    // Enable touchscreen input
    EnableTouchscreenMovement(PlayerInputComponent);

    PlayerInputComponent->BindAction("ResetVR", IE_Pressed, this, &AAcousticsGameCharacter::OnResetVR);

    // Sound source events
    PlayerInputComponent->BindAction("PlaceSoundSource", IE_Pressed, this, &AAcousticsGameCharacter::PlaceSoundSource);
    PlayerInputComponent->BindAction("ShootSoundSource", IE_Pressed, this, &AAcousticsGameCharacter::ShootSoundSource);
    PlayerInputComponent->BindAction("NextClip", IE_Pressed, this, &AAcousticsGameCharacter::NextClip);
    PlayerInputComponent->BindAction("PlayPauseClip", IE_Pressed, this, &AAcousticsGameCharacter::PlayPauseClip);
    PlayerInputComponent->BindAction("NextSoundSource", IE_Pressed, this, &AAcousticsGameCharacter::NextSoundSource);
    PlayerInputComponent->BindAction(
        "NextDesignControl", IE_Pressed, this, &AAcousticsGameCharacter::NextDesignControl);
    PlayerInputComponent->BindAction(
        "RevertDesignControl", IE_Pressed, this, &AAcousticsGameCharacter::RevertDesignControl);

    // Bind movement events
    PlayerInputComponent->BindAxis("MoveForward", this, &AAcousticsGameCharacter::MoveForward);
    PlayerInputComponent->BindAxis("MoveRight", this, &AAcousticsGameCharacter::MoveRight);
    PlayerInputComponent->BindAxis("AdjustDesignControl", this, &AAcousticsGameCharacter::AdjustDesignControl);

    // We have 2 versions of the rotation bindings to handle different kinds of devices differently
    // "turn" handles devices that provide an absolute delta, such as a mouse.
    // "turnrate" is for devices that we choose to treat as a rate of change, such as an analog joystick
    PlayerInputComponent->BindAxis("Turn", this, &APawn::AddControllerYawInput);
    PlayerInputComponent->BindAxis("TurnRate", this, &AAcousticsGameCharacter::TurnAtRate);
    PlayerInputComponent->BindAxis("LookUp", this, &APawn::AddControllerPitchInput);
    PlayerInputComponent->BindAxis("LookUpRate", this, &AAcousticsGameCharacter::LookUpAtRate);
}

void AAcousticsGameCharacter::OnFire()
{
    // Play impulse response
    auto AudioDevice = FAkAudioDevice::Get();
    AudioDevice->PostEvent(TEXT("Seahawks_Play"), this, 0, nullptr, nullptr, false);

    // try and play a firing animation if specified
    if (FireAnimation != nullptr)
    {
        // Get the animation object for the arms mesh
        UAnimInstance* AnimInstance = Mesh1P->GetAnimInstance();
        if (AnimInstance != nullptr)
        {
            AnimInstance->Montage_Play(FireAnimation, 1.f);
        }
    }
}

void AAcousticsGameCharacter::OnResetVR()
{
    UHeadMountedDisplayFunctionLibrary::ResetOrientationAndPosition();
}

void AAcousticsGameCharacter::BeginTouch(const ETouchIndex::Type FingerIndex, const FVector Location)
{
    if (TouchItem.bIsPressed == true)
    {
        return;
    }
    if ((FingerIndex == TouchItem.FingerIndex) && (TouchItem.bMoved == false))
    {
        OnFire();
    }
    TouchItem.bIsPressed = true;
    TouchItem.FingerIndex = FingerIndex;
    TouchItem.Location = Location;
    TouchItem.bMoved = false;
}

void AAcousticsGameCharacter::EndTouch(const ETouchIndex::Type FingerIndex, const FVector Location)
{
    if (TouchItem.bIsPressed == false)
    {
        return;
    }
    TouchItem.bIsPressed = false;
}

// Commenting this section out to be consistent with FPS BP template.
// This allows the user to turn without using the right virtual joystick

// void AAcousticsGameCharacter::TouchUpdate(const ETouchIndex::Type FingerIndex, const FVector Location)
//{
//	if ((TouchItem.bIsPressed == true) && (TouchItem.FingerIndex == FingerIndex))
//	{
//		if (TouchItem.bIsPressed)
//		{
//			if (GetWorld() != nullptr)
//			{
//				UGameViewportClient* ViewportClient = GetWorld()->GetGameViewport();
//				if (ViewportClient != nullptr)
//				{
//					FVector MoveDelta = Location - TouchItem.Location;
//					FVector2D ScreenSize;
//					ViewportClient->GetViewportSize(ScreenSize);
//					FVector2D ScaledDelta = FVector2D(MoveDelta.X, MoveDelta.Y) / ScreenSize;
//					if (FMath::Abs(ScaledDelta.X) >= 4.0 / ScreenSize.X)
//					{
//						TouchItem.bMoved = true;
//						float Value = ScaledDelta.X * BaseTurnRate;
//						AddControllerYawInput(Value);
//					}
//					if (FMath::Abs(ScaledDelta.Y) >= 4.0 / ScreenSize.Y)
//					{
//						TouchItem.bMoved = true;
//						float Value = ScaledDelta.Y * BaseTurnRate;
//						AddControllerPitchInput(Value);
//					}
//					TouchItem.Location = Location;
//				}
//				TouchItem.Location = Location;
//			}
//		}
//	}
//}

void AAcousticsGameCharacter::MoveForward(float Value)
{
    if (Value != 0.0f)
    {
        // add movement in that direction
        AddMovementInput(GetFirstPersonCameraComponent()->GetForwardVector(), Value);
    }
}

void AAcousticsGameCharacter::MoveRight(float Value)
{
    if (Value != 0.0f)
    {
        // add movement in that direction
        AddMovementInput(GetFirstPersonCameraComponent()->GetRightVector(), Value);
    }
}

void AAcousticsGameCharacter::PlaceSoundSource()
{
    if (CurrentSoundSource != nullptr)
    {
        const FRotator SpawnRotation = GetFirstPersonCameraComponent()->GetComponentRotation();
        const FVector SpawnLocation =
            ((FP_MuzzleLocation != nullptr) ? FP_MuzzleLocation->GetComponentLocation() : GetActorLocation()) +
            SpawnRotation.RotateVector(GunOffset);
        CurrentSoundSource->PlaceSoundSource(SpawnLocation);
    }
}

void AAcousticsGameCharacter::ShootSoundSource()
{
    if (CurrentSoundSource != nullptr)
    {
        const FRotator SpawnRotation = GetFirstPersonCameraComponent()->GetComponentRotation();
        const FVector SpawnLocation =
            ((FP_MuzzleLocation != nullptr) ? FP_MuzzleLocation->GetComponentLocation() : GetActorLocation()) +
            SpawnRotation.RotateVector(GunOffset);
        CurrentSoundSource->ShootSoundSource(SpawnLocation, SpawnRotation);
    }

    // try and play a firing animation if specified
    if (FireAnimation != nullptr)
    {
        // Get the animation object for the arms mesh
        UAnimInstance* AnimInstance = Mesh1P->GetAnimInstance();
        if (AnimInstance != nullptr)
        {
            AnimInstance->Montage_Play(FireAnimation, 1.f);
        }
    }
}

void AAcousticsGameCharacter::NextClip()
{
    if (CurrentSoundSource != nullptr)
    {
        CurrentSoundSource->NextClip();
    }
}

void AAcousticsGameCharacter::PlayPauseClip()
{
    if (CurrentSoundSource != nullptr)
    {
        CurrentSoundSource->PlayPause();
    }
}

void AAcousticsGameCharacter::NextSoundSource()
{
    if (CurrentSoundSource == SoundSource1)
    {
        CurrentSoundSource = SoundSource2;
    }
    else
    {
        CurrentSoundSource = SoundSource1;
    }
}

void AAcousticsGameCharacter::TurnAtRate(float Rate)
{
    // calculate delta for this frame from the rate information
    AddControllerYawInput(Rate * BaseTurnRate * GetWorld()->GetDeltaSeconds());
}

void AAcousticsGameCharacter::LookUpAtRate(float Rate)
{
    // calculate delta for this frame from the rate information
    AddControllerPitchInput(Rate * BaseLookUpRate * GetWorld()->GetDeltaSeconds());
}

bool AAcousticsGameCharacter::EnableTouchscreenMovement(class UInputComponent* PlayerInputComponent)
{
    if (FPlatformMisc::SupportsTouchInput() || GetDefault<UInputSettings>()->bUseMouseForTouch)
    {
        PlayerInputComponent->BindTouch(EInputEvent::IE_Pressed, this, &AAcousticsGameCharacter::BeginTouch);
        PlayerInputComponent->BindTouch(EInputEvent::IE_Released, this, &AAcousticsGameCharacter::EndTouch);

        // Commenting this out to be more consistent with FPS BP template.
        // PlayerInputComponent->BindTouch(EInputEvent::IE_Repeat, this, &AAcousticsGameCharacter::TouchUpdate);
        return true;
    }

    return false;
}

int32 AAcousticsGameCharacter::GetCurrentSoundSourceId()
{
    if (CurrentSoundSource == SoundSource1)
    {
        return 1;
    }
    else if (CurrentSoundSource == SoundSource2)
    {
        return 2;
    }
    else
    {
        return 0;
    }
}

AAcousticsGameSoundSource* AAcousticsGameCharacter::GetCurrentSoundSource()
{
    return CurrentSoundSource;
}

FString AAcousticsGameCharacter::GetCurrentDesignControlText()
{
    switch (CurrentDesignControl)
    {
        case DesignControl::DecayTimeMultiplier:
            return "DecayTime";
        case DesignControl::OcclusionMultiplier:
            return "Occlusion";
        case DesignControl::OutdoornessAdjustment:
            return "Outdoorness";
        case DesignControl::TransmissionDb:
            return "Transmission";
        case DesignControl::WetnessAdjustment:
            return "Wetness";
        case DesignControl::WetRatioDistance:
            return "WetRatio";
        default:
            return "";
    }
}

void AAcousticsGameCharacter::AdjustDesignControl(float sign)
{
    if (sign != 0.0f)
    {
        /*
         * These design values are clamped when you adjust them through the UI but are NOT clamped when you adjust
         * them in C++. They do get clamped before they are processed in the Mixer plugin though, so there is no risk
         * of invalid arguments. But we still don't want to confuse the user in the demo by allowing them to adjust them
         * beyond their appropriate range, so we will clamp them here too.
         */
        UserDesign max = UserDesign::Max();
        UserDesign min = UserDesign::Min();
        auto aac = CurrentSoundSource->AcousticsAudioComponent;
        float adjuster = 0.0f;
        const float increments = 200.0f;
        switch (CurrentDesignControl)
        {
            case DesignControl::OcclusionMultiplier:
                adjuster = FMath::Abs(max.OcclusionMultiplier - min.OcclusionMultiplier) / increments;
                aac->OcclusionMultiplier = FMath::Clamp(
                    aac->OcclusionMultiplier + (adjuster * sign), min.OcclusionMultiplier, max.OcclusionMultiplier);
                break;
            case DesignControl::WetnessAdjustment:
                adjuster = FMath::Abs(max.WetnessAdjustment - min.WetnessAdjustment) / increments;
                aac->WetnessAdjustment = FMath::Clamp(
                    aac->WetnessAdjustment + (adjuster * sign), min.WetnessAdjustment, max.WetnessAdjustment);
                break;
            case DesignControl::DecayTimeMultiplier:
                adjuster = FMath::Abs(max.DecayTimeMultiplier - min.DecayTimeMultiplier) / increments;
                aac->DecayTimeMultiplier = FMath::Clamp(
                    aac->DecayTimeMultiplier + (adjuster * sign), min.DecayTimeMultiplier, max.DecayTimeMultiplier);
                break;
            case DesignControl::OutdoornessAdjustment:
                adjuster = FMath::Abs(max.OutdoornessAdjustment - min.OutdoornessAdjustment) / increments;
                aac->OutdoornessAdjustment = FMath::Clamp(
                    aac->OutdoornessAdjustment + (adjuster * sign),
                    min.OutdoornessAdjustment,
                    max.OutdoornessAdjustment);
                break;
            case DesignControl::TransmissionDb:
                adjuster = FMath::Abs(max.TransmissionDb - min.TransmissionDb) / increments;
                aac->TransmissionDb =
                    FMath::Clamp(aac->TransmissionDb + (adjuster * sign), min.TransmissionDb, max.TransmissionDb);
                break;
            case DesignControl::WetRatioDistance:
                adjuster = FMath::Abs(max.DRRDistanceWarp - min.DRRDistanceWarp) / increments;
                aac->WetRatioDistanceWarp = FMath::Clamp(
                    aac->WetRatioDistanceWarp + (adjuster * sign), min.DRRDistanceWarp, max.DRRDistanceWarp);
                break;
        }
    }
}

void AAcousticsGameCharacter::NextDesignControl()
{
    switch (CurrentDesignControl)
    {
        case DesignControl::OcclusionMultiplier:
            CurrentDesignControl = DesignControl::WetnessAdjustment;
            break;
        case DesignControl::WetnessAdjustment:
            CurrentDesignControl = DesignControl::DecayTimeMultiplier;
            break;
        case DesignControl::DecayTimeMultiplier:
            CurrentDesignControl = DesignControl::OutdoornessAdjustment;
            break;
        case DesignControl::OutdoornessAdjustment:
            CurrentDesignControl = DesignControl::TransmissionDb;
            break;
        case DesignControl::TransmissionDb:
            CurrentDesignControl = DesignControl::WetRatioDistance;
            break;
        case DesignControl::WetRatioDistance:
            CurrentDesignControl = DesignControl::OcclusionMultiplier;
            break;
        default:
            CurrentDesignControl = DesignControl::WetnessAdjustment;
            break;
    }
}

void AAcousticsGameCharacter::RevertDesignControl()
{
    if (CurrentSoundSource != nullptr)
    {
        UserDesign def = UserDesign::Default();
        auto aac = CurrentSoundSource->AcousticsAudioComponent;
        switch (CurrentDesignControl)
        {
            case DesignControl::OcclusionMultiplier:
                aac->OcclusionMultiplier = def.OcclusionMultiplier;
                break;
            case DesignControl::WetnessAdjustment:
                aac->WetnessAdjustment = def.WetnessAdjustment;
                break;
            case DesignControl::DecayTimeMultiplier:
                aac->DecayTimeMultiplier = def.DecayTimeMultiplier;
                break;
            case DesignControl::OutdoornessAdjustment:
                aac->OutdoornessAdjustment = def.OutdoornessAdjustment;
                break;
            case DesignControl::TransmissionDb:
                aac->TransmissionDb = -60.f;
                break;
            case DesignControl::WetRatioDistance:
                aac->WetRatioDistanceWarp = def.DRRDistanceWarp;
                break;
            default:
                return;
        }
    }
}
