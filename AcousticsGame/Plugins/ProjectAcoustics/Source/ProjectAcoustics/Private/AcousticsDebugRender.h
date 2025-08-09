// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License.

#pragma once
#include "CoreMinimal.h"
#include "TritonWwiseParams.h"
#include "QueryDebugInfo.h"

enum class AAFaceDirection
{
    X,
    Y,
    Z
};

class UWorld;
class UCanvas;

class FProjectAcousticsDebugRender
{
private:
    //! Additional debug information about emitter not contained in parameters cache
    struct EmitterDebugInfo
    {
        FName DisplayName;
        uint64_t SourceID;
        FVector SourceLocation;
        FVector ListenerLocation;
        bool DidQuerySucceed;
        TritonWwiseParams wwiseParams;
        TritonRuntime::QueryDebugInfo queryDebugInfo;
        bool ShouldDraw;
    };

    class FProjectAcousticsModule* m_Acoustics;
    UWorld* m_World;
    UCanvas* m_Canvas;
    FVector m_CameraPos;
    FVector m_CameraLook;
    float m_CameraFOV;
    FString m_LoadedFilename;
    TMap<uint64_t, EmitterDebugInfo> m_DebugCache;
    void DrawDirection(const EmitterDebugInfo& info, const TritonWwiseParams& params, float alpha);
    void DrawStats();
    void DrawVoxels();
    void DrawProbes();
    void DrawDistances();
    void DrawSources();

public:
    FProjectAcousticsDebugRender(FProjectAcousticsModule* owner);
    void SetLoadedFilename(FString fileName);
    bool UpdateSourceAcoustics(
        uint64_t sourceID, FVector sourceLocation, FVector listenerLocation, bool didQuerySucceed,
        const TritonWwiseParams& wwiseParams, const TritonRuntime::QueryDebugInfo& queryDebugInfo);
    bool UpdateSourceDebugInfo(uint64_t sourceID, bool shouldDraw, FName displayName, bool isBeingDestroyed);
    bool Render(
        UWorld* world, UCanvas* canvas, const FVector& cameraPos, const FVector& cameraLook, float cameraFOV,
        bool shouldDrawStats, bool shouldDrawVoxels, bool shouldDrawProbes, bool shouldDrawDistances);
    // Normal needs to point in an axis-aligned direction. Undefined behavior otherwise.
    static void DrawDebugAARectangle(
        const UWorld* inWorld, const FVector& faceCenter, const FVector& faceSize, AAFaceDirection dir,
        const FColor& color);
};
