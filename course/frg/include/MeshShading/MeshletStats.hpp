/**
 * @file    MeshletStats.hpp
 * @brief   What a meshlet build costs: the vertices made more than once, the room left empty, the lanes left idle.
 * @details Design discussion: lessons/92-when-mesh-shaders-lose.html
 *
 *          The classic pipeline reuses a vertex its vertex shader has just made without being asked. A mesh pipeline
 *          reuses only what each meshlet's own list holds: a vertex in two meshlets is made twice, a meshlet of a few
 *          triangles takes a whole workgroup, and invocations with no vertex to make wait for those that have one.
 *          These numbers come from the build alone, so they are the same on every GPU (Lesson 92, Steps 2 to 5).
 */
#pragma once

#include <cstdint>

#include <MeshShading/Meshlets.hpp>

namespace FRG::MeshShading
{

/// @brief What a meshlet build will cost, before any GPU is involved. All 0 for an empty build.
struct MeshletStats final
{
    uint32_t meshlets{0u};          ///< Workgroups a draw of every meshlet launches.
    uint32_t triangles{0u};         ///< The meshlets' triangle counts, summed.
    uint32_t uniqueVertices{0u};    ///< Distinct mesh vertices in MeshletBuild::vertices.
    uint32_t emittedVertices{0u};   ///< The meshlets' vertex counts, summed: the vertices mesh shaders make.
    /// @brief emittedVertices / uniqueVertices: 1 when no vertex is made twice.
    float duplication{0.0f};
    /// @brief triangles / (meshlets * maxTriangles): how much of the meshlets' triangle room is used.
    float triangleFill{0.0f};
    /// @brief emittedVertices over the lanes launched for them: a meshlet of n vertices on t invocations takes
    ///        ceil(n / t) passes of t lanes each, worked out in 64 bits (n + t - 1 can pass 32).
    float vertexLaneUse{0.0f};
};

/**
 * @brief   The counts, and the three ratios, of one build.
 *
 * @par What must hold
 * - @c meshlets, the meshlets' number; @c triangles and @c emittedVertices, their counts summed; @c uniqueVertices,
 *   the distinct entries of @c build.vertices, which holds a vertex once for each meshlet that uses it.
 * - @c duplication, @c triangleFill and @c vertexLaneUse as their fields say, each 0 where its divisor is 0: an empty
 *   build, @p maxTriangles 0, @p threadsPerGroup 0.
 *
 * @param maxTriangles     The triangle limit the build was cut with.
 * @param threadsPerGroup  The mesh shader's invocations a workgroup.
 */
[[nodiscard]] MeshletStats ComputeMeshletStats(const MeshletBuild& build,
                                               uint32_t maxTriangles,
                                               uint32_t threadsPerGroup);

} // namespace FRG::MeshShading