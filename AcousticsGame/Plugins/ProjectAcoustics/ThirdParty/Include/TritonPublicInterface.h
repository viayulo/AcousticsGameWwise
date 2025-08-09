// Copyright (c) 2013 http://www.microsoft.com. All rights reserved.
//
// Triton Runtime API Entry-point
// Nikunjr, 1/16/2013
#pragma once

#include "TritonApiTypes.h"
#include "TritonHooks.h"
#include "TritonVector.h"

namespace TritonRuntime
{
    struct TritonStats
    {
        int ProbesInRAM;
        int ProbesLoaded;
        int ProbesLoadFailed;
        int ProbesUnloaded;
        int ProbesPendingLoad;
        int ProbesPendingUnload;

        int NumQueries;
        int NumFailed;
        int NumStreamingFailed;

        float AvgQueryTime;
        float MaxQueryTime;
        float StdDevQueryTime;

        int CacheQueries;
        int CacheHits;
    };

    /// <summary> Public API for Triton Runtime </summary>
    class TritonAcoustics
    {
    protected:
        class TritonAcousticsImpl* _Impl;
        TritonAcoustics();
        virtual ~TritonAcoustics();

    public:
        /// <summary>
        /// Performs global initializations for Triton, optionally
        /// setting user-supplied hooks.
        /// </summary>
        /// <remarks>
        /// Either argument can be nullptr, in which case that argument is ignored, and Triton
        /// will use internal defaults. This function should be the first to be called before any
        /// other Triton functions. Calling it thereafter, or multiple times, is illegal,
        /// unless TearDown() has been called. The general usage is to call this function,
        /// then create TritonAcoustics objects etc., clean them up,
        /// and then at the end of it all, call TearDown().
        /// </remarks>
        ///
        /// <param name="MemHook">
        /// Optional memory hook -- if provided, all Triton heap allocs/frees
        /// will be routed through this hook. It is very important
        /// that this hook be thread-safe.
        ///
        ///   <list type = "number">
        ///   <item><description>
        ///   The caller is responsible for cleaning up the hook object
        ///   after calling TearDown().
        ///   </description></item>
        ///   <item><description>
        ///   If you don't provide a TaskHook, Triton will internally use
        ///   std::thread which will cause a few-byte (16 bytes on VS 2015/2017)
        ///   allocation on the global heap instead of this hook,
        ///   on each call to InitLoad(). The C++ standard makes this unavoidable.
        ///   If this is unacceptable, provide your own TaskHook in InitLoad()
        ///   </description></item>
        /// </param>
        /// <param name="LogHook">
        /// Optional log hook -- if provided, all Triton debug messages will be
        /// routed through this hook.  NOTE: The caller is still
        /// responsible for cleaning up the hook object after Triton's
        /// TearDown().
        /// </param>
        /// <returns> true if success, false if its called illegally. </returns>

        static bool Init(ITritonMemHook* MemHook = nullptr, ITritonLogHook* LogHook = nullptr);

        /// <summary> Tear down Triton </summary>
        /// <remarks>
        /// This function will typically be called during shutdown for the game, and
        /// will clear any internal global allocations done by Triton. It also restores
        /// Triton to pristine uninitialized state, so it is valid to call Init()
        /// thereafter. It is important that all Triton objects be deleted before
        /// calling TearDown().
        /// </remarks>

        static void TearDown();

        /// <summary> Construct an instance of Triton. </summary>
        /// <remarks> This function should only be called after Init(). </remarks>

        static TritonAcoustics* CreateInstance();

        /// <summary> Destroy an instance of Triton. </summary>
        /// <remarks> Call this before TearDown(), never after. </remarks>

        static void DestroyInstance(TritonAcoustics* Instance);

        /// <summary> Initializes loading of acoustic data for game level. </summary>
        ///
        /// <remarks>
        /// Use the ParametersToLoad to control the memory usage of Triton. The resident memory
        /// used by Triton is directly proportional to the number of parameters loaded here.
        /// Caller is responsible for managing memory for the supplied IO hook.
        /// </remarks>
        ///
        /// <param name="IO">
        /// An implementation of TritonIOHook for reading precomputed Triton data.
        /// NOTE: The caller is responsible for cleaning up the hook object.
        /// Cleanup should only be done after calling Clear() on the current map.
        /// </param>
        /// <param name="TaskHook">
        /// An implementation of TritonAsyncTaskHook for asynchronous data loading.
        /// Can be nullptr, in which case C++ std::thread is used internally.
        /// NOTE: The caller is responsible for cleaning up the hook object.
        /// Cleanup should only be done after calling Clear() on the current map.
        /// </param>
        /// <param name="CacheScale">
        /// Controls RAM/CPU tradeoff. Values smaller than 1 make cache smaller,
        /// increasing potential CPU use.
        /// </param>
        /// <returns> true if it succeeds, false if it fails. </returns>

        bool InitLoad(ITritonIOHook* IO, ITritonAsyncTaskHook* TaskHook = nullptr, float CacheScale = 1.0f);

        /// <summary> Initializes loading of acoustic data for game level. </summary>
        ///
        /// <remarks>
        /// Use the ParametersToLoad to control the memory usage of Triton. The resident memory used by
        /// Triton is directly proportional to the number of parameters loaded here.
        /// </remarks>
        ///
        /// <param name="EncodedDataFile"> Filename to load precomputed Triton data from. </param>
        ///
        /// <returns>    true if it succeeds, false if it fails. </returns>

        bool InitLoad(const char* EncodedDataFile, float CacheScale = 1.0f);

        /// <summary> Restores instance to pristine state. Removes all acoustic data
        /// and metadata for current scene, and closes any open IO stream.
        /// </summary>
        ///
        /// <returns> true if it succeeds, false if it fails. </returns>

        bool Clear();

        /// <summary> Loads Triton data in a region around given point. </summary>
        ///
        /// <remarks> This method is useful for multiple scenarios.
        ///
        /// 1. Quickly load data around a player spawn point synchronously
        ///    and then let the remaining map data load asynchronously using LoadAll()
        ///
        /// 2. Pair LoadRegion() with UnloadRegion() to implement
        ///    a streaming system with fine-grained control on what regions
        ///    of the Triton map are actually loaded into RAM.
        ///
        /// In case of multiple LoadRegion() calls, they are prioritized in
        /// most-recent-first (Stack) order
        ///
        /// Also, note that Triton tries hard to avoid IO/delete operations when their
        /// combined effect will cancel out. For example,
        /// if a probe is to be unloaded as per an async Unload*() call and before it
        /// is actually unloaded, a Load*() call asks to load the same probe,
        /// no IO or deletion will be performed. Also, loading a probe that is already
        /// in RAM has no effect.
        ///
        /// Example usage: to implement a simple streaming system with a single player,
        /// call an async unload on a box around the player's previous position, and
        /// then immediately call a load with a box around the new position. The latter
        /// can be blocking or non-blocking as desired. The effect is to leave the probes
        /// in the overlap region of old and new boxes unmodified with no IO/mem ops.
        ///
        /// </remarks>
        ///
        /// <param name="RegionCenter"> The region center </param>
        /// <param name="RegionLength"> The region's size </param>
        /// <param name="UnloadOutside"> Unloads any loaded data outside input region </param>
        /// <param name="ShouldBlock"> If set to true, block until IO completes including
        ///  all past load requests. </param>
        ///
        /// <returns>    Number of probes whose data will be loaded. -1 on failure. </returns>

        int LoadRegion(Triton::Vec3f RegionCenter, Triton::Vec3f RegionLength, bool UnloadOutside, bool ShouldBlock);

        /// <summary> Loads all data in file. </summary>
        ///
        /// <remarks> Equivalent effect as calling LoadRegion() with world bounds.
        ///  This method can be used to launch a load for all data -- redundant
        ///  data already loaded from prior Load* calls will not be reloaded,
        ///  saving IO. For asynchronous, non-blocking IO, set ShouldBlock to false.
        /// </remarks>
        ///
        /// <param name="ShouldBlock"> If set to true, function will block until IO completes.
        /// </param>
        /// <returns>    true if it succeeds, false if it fails. </returns>

        bool LoadAll(bool ShouldBlock);

        /// <summary> Unloads Triton data in a region around given point. </summary>
        ///
        /// <remarks> This function lets one unload a specific region of the world.
        ///  When called asynchronously, unload operations are interleaved
        ///  with load operations. That is, one probe is unloaded and a new
        ///  probe immediate loaded after that. Since all probes take similar
        ///  amount of memory, usually this ensures fast memory allocs and
        ///  a reasonably constant mem footprint for Triton. In case you
        ///  want all memory represented by this region to be released
        ///  immediately, call with ShouldBlock = true. This will ensure all
        ///  probes that are not currently in use will be immediately
        ///  deallocated before returning from the function.
        /// </remarks>
        ///
        /// <param name="RegionCenter"> The region center </param>
        /// <param name="RegionLength"> The region size </param>
        ///
        /// <returns> true if it succeeds, false if it fails. </returns>

        bool UnloadRegion(Triton::Vec3f RegionCenter, Triton::Vec3f RegionLength, bool ShouldBlock);

        /// <summary> Unloads all acoustic data. </summary>
        ///
        /// <remarks> Equivalent effect as calling UnloadRegion() with world bounds.
        /// </remarks>
        ///
        /// <param name="ShouldBlock"> true if should block. </param>
        ///
        /// <returns> true if it succeeds, false if it fails. </returns>

        bool UnloadAll(bool ShouldBlock);

        /// <summary> Calculates environmental propagation effects between given source and
        ///  listener points. </summary>
        ///
        /// <param name="SourcePos"> Source position </param>
        /// <param name="ListenerPos"> Listener position </param>
        /// <param name="OutParameters"> The calculated acoustic parameters for global sound
        /// propagation between the source and listener through the environment. </param>
        ///
        /// <returns>    true on success, false on failure. </returns>
        ///
        /// <remarks>
        /// <list type="number">
        /// <item><description>
        ///   The coordinate system for all calls to Triton is "Maya Z Up metric."
        ///   Up is +Z, Front is +Y, right-handed with units of meters.
        ///   All input/output vectors or lengths to/from the API must be in this system.
        /// </description></item>
        ///
        /// <item><description>
        ///   If the required data for this query is not already loaded into RAM, the call will fail.
        /// </description></item>
        /// </list>
        /// </remarks>

        bool QueryAcoustics(
            Triton::Vec3f SourcePos, Triton::Vec3f ListenerPos, TritonAcousticParameters& OutParameters) const;

        /// <summary> Gets "outdoorness" at listener, a measure of the extent to which the current
        ///  listener location is outdoors.
        ///  The generated value will be 0.0 in a completely closed room and 1.0 in a
        ///  completely open space (like on the top of a dune in a desert).
        /// </summary>
        ///
        /// <param name="ListenerPos"> The listener position </param>
        /// <param name="Outdoorness"> The calculated outdoorness </param>
        ///
        /// <returns> true on success, false on failure. </returns>

        bool GetOutdoornessAtListener(Triton::Vec3f ListenerPos, float& Outdoorness) const;

        /// <summary> Populates an internal spherical map of distances to geometry around the given position.
        /// </summary>
        ///
        /// <param name="ListenerPos"> Listener position </param>
        ///
        /// <returns> true on success, false on failure. </returns>

        bool UpdateDistancesForListener(Triton::Vec3f ListenerPos);

        /// <summary> Once UpdateDistancesForListener() has been called, this function can be called multiple times
        /// to query the internal distance map for the listener location to figure out a smoothed distance
        /// to geometry in any given direction pointing away from the player.
        /// This call uses precomputed data, not real-time ray-tracing, and it costs a couple
        /// trignometric functions. Further, it computes a "soft" distance by (conceptually) shooting a
        /// soft cone with about 30 degree cone angle all over the sphere of directions. The smoothed
        /// distance for each cone is interpolated over both angle and listener location. Distances are
        /// soft-clamped to ~150 meters.
        ///
        /// One typical use case: directional reflections around player to drive 5.1 or any other
        /// spatial reflections.
        /// </summary>
        ///
        /// <param name="Direction"> World direction. Must be unit vector. </param>
        ///
        /// <returns> true on success, false on failure. </returns>

        float QueryDistanceForListener(Triton::Vec3f Direction) const;

        //
        // Dev functions
        //

        /// <summary> Starts collecting internal stats, collected by a subsequent call
        /// to GetPerfStats. Call after InitLoad(), otherwise ignored.
        /// </summary>

        void StartCollectingStats() const;

        /// <summary> Gets load statistics. </summary>
        ///
        /// <returns> true if it succeeds, false if it fails. </returns>

        bool GetPerfStats(TritonStats& OutStats) const;

        /// <summary> Utility method -- Triton maintains a voxel map of the level internally.
        ///  This traces a segment on the internal voxel map; Can be useful for fast,
        /// approximate ray-tracing on the level for audio/non-audio purposes
        /// </summary>
        ///
        /// <param name="Origin"> Start of traced segment</param>
        /// <param name="End"> End of traced segment </param>
        /// <param name="OutHitDistance">[out] If a wall is hit, the distance along the ray to the intersection.
        /// </param>
        ///
        /// <returns> true if the segment does NOT hit any geometry, false otherwise.
        /// Failure during the call is indicated by a negative returned OutHitDistance.
        /// </returns>

        bool TraceSegmentOnVoxelGrid(Triton::Vec3f Origin, Triton::Vec3f End, float& OutHitDistance) const;
    };
} // namespace TritonRuntime