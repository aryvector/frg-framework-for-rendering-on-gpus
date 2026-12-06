/**
 * @file    HybridFrame.hpp
 * @brief   Hybrid pass orchestration: the barriers between the steps that write and read acceleration structures.
 * @details Design discussion: lessons/128-hybrid-pass-orchestration.html
 *
 * A hybrid frame builds or updates its acceleration structures, then reads them from passes in different pipeline
 * stages: a fragment shader's ray query, a compute shader's, a ray tracing pipeline. Every read needs a barrier from the
 * build that wrote the structure, naming the stage the reader runs in; every rewrite must wait for the reads before it.
 *
 * The rules, from the specification:
 *   - a build's source and destination structures: the ACCELERATION_STRUCTURE_BUILD stage, and
 *     ACCELERATION_STRUCTURE_READ or _WRITE access;
 *   - its other input buffers, the instances among them: the same stage, and SHADER_READ access;
 *   - a trace or a ray query: the stage of the shader that runs it, and ACCELERATION_STRUCTURE_READ.
 */
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <vulkan/vulkan_core.h>

namespace FRG::RayTracing
{

/// One step of a hybrid frame, in submission order.
enum class HybridStep : uint8_t
{
    WriteInstances,       ///< a transfer copy into the instance buffer
    BuildBlas,            ///< build the bottom levels
    BuildTlas,            ///< build the top level from the instances and the bottom levels
    UpdateTlas,           ///< update (refit) the top level in place: it reads what it rewrites
    TraceFromFragment,    ///< a fragment shader's ray query (Lesson 125)
    TraceFromCompute,     ///< a compute shader's ray query (Lesson 126)
    TraceFromPipeline,    ///< a ray tracing pipeline (Lessons 119 to 124)
};

/// What the steps touch.
enum class AsResource : uint8_t
{
    Instances,            ///< the instance buffer the top level is built from
    Blas,                 ///< the bottom-level structures
    Tlas,                 ///< the top-level structure
};

/// A stage and an access: one side of a dependency.
struct SyncScope final
{
    VkPipelineStageFlags2 stage{0};
    VkAccessFlags2        access{0};
};

/// A barrier recorded immediately before step @c beforeStep.
struct HybridBarrier final
{
    uint32_t  beforeStep{0u};
    SyncScope src;
    SyncScope dst;
};

/**
 * @brief   How @p step reads @p resource: its stage and access, or an empty scope if it does not. A build reads its
 *          instances as SHADER_READ and its bottom levels as ACCELERATION_STRUCTURE_READ; an update reads the same,
 *          and the top level it rewrites; a trace reads both structures in its own shader stage.
 */
[[nodiscard]] SyncScope ReadScope(HybridStep step, AsResource resource) noexcept;

/// @brief How @p step writes @p resource, or an empty scope if it does not.
[[nodiscard]] SyncScope WriteScope(HybridStep step, AsResource resource) noexcept;

/**
 * @brief   The barriers @p steps need, at most one before each step, in step order: before a write's first reader,
 *          one barrier that every reader until the next write shares; before each rewrite, one that waits for the
 *          reads since (their stages, an execution dependency) and for the write before it (stage and access).
 */
[[nodiscard]] std::vector<HybridBarrier> PlanHybridBarriers(const std::vector<HybridStep>& steps);

/**
 * @brief   Every hazard in @p steps that no single barrier in @p barriers covers, one sentence each, in step order.
 * @details A barrier covers a hazard between steps a and b when it is recorded after a and before b, or at b, and
 *          names both sides' stages, and, for a read after a write or a write after a write, their accesses. The
 *          sentence starts "step 2 (TraceFromFragment) reads the top level after step 1 (BuildTlas)" ("rewrites" for a
 *          write) and ends:
 *          - ", with no barrier between them";
 *          - ": it runs in FRAGMENT_SHADER, which no barrier between them names": no barrier between names the second
 *            step's stage;
 *          - ", but no barrier between them waits for FRAGMENT_SHADER": a barrier between names the second step's
 *            stage, none waits for the first's (here a fragment query before a rebuild);
 *          - ": the barrier has the stages but not the access, ACCELERATION_STRUCTURE_WRITE to
 *            ACCELERATION_STRUCTURE_READ".
 */
[[nodiscard]] std::vector<std::string> ValidateHybridBarriers(const std::vector<HybridStep>& steps,
                                                              const std::vector<HybridBarrier>& barriers);

} // namespace FRG::RayTracing