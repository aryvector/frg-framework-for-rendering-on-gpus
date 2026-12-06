/**
 * @file    PrimitiveAssembly.hpp
 * @brief   How a draw's vertices become primitives: how many a topology makes, which vertices each one has and in
 *          what order, which of them is the provoking vertex, and where primitive restart cuts an index stream.
 * @details Design discussion: lessons/22-primitive-assembly-and-topology.html
 *
 *          These are the rules of the Vulkan specification's Drawing chapter ("Primitive Topologies"), written out so
 *          they can be tested, printed, and compared with what a GPU draws. A vertex here is a position in the draw:
 *          0 is the first vertex the draw reads (firstVertex, or the first index of an indexed draw).
 */
#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace FRG::Rasterizer
{

/// Which vertex of a primitive gives its flat outputs: the first (Vulkan's own rule), or the last
/// (VK_EXT_provoking_vertex; OpenGL's default rule).
enum class ProvokingVertex { First, Last };

/**
 * @brief   The vertices one primitive of @p topology reads: 1 for points, 2 for lines, 3 for triangles, 4 for a line
 *          with adjacency, 6 for a triangle with adjacency, and @p patchControlPoints for a patch.
 * @return  0 for a topology the function does not know.
 */
[[nodiscard]] uint32_t VerticesPerPrimitive(VkPrimitiveTopology topology, uint32_t patchControlPoints = 0u) noexcept;

/**
 * @brief   How many primitives a draw of @p vertexCount vertices makes ("the number of primitives generated"): a list
 *          rounds down, a strip or a fan shares vertices between neighbours, and too few vertices make none.
 * @par What must hold
 * For each topology, as the specification counts them: a list of k-vertex primitives is vertexCount / k; a line strip
 * vertexCount - 1; a triangle strip or fan vertexCount - 2; a line strip with adjacency vertexCount - 3; a triangle
 * strip with adjacency (vertexCount - 4) / 2; a patch list vertexCount / patchControlPoints. Never below 0, and no
 * division by 0: a patch list of 0 control points makes none.
 */
[[nodiscard]] uint32_t PrimitiveCount(VkPrimitiveTopology topology, uint32_t vertexCount,
                                      uint32_t patchControlPoints = 0u) noexcept;

/**
 * @brief   The vertices of primitive @p index of a draw of @p vertexCount vertices, in the order the specification lists
 *          them. In a triangle strip every second triangle's last two are swapped, so that all of them wind the same way;
 *          a fan's shared vertex comes last; with adjacency, the extra vertices are where the specification puts them.
 * @return  Empty if @p index is not below PrimitiveCount.
 */
[[nodiscard]] std::vector<uint32_t> PrimitiveVertices(VkPrimitiveTopology topology, uint32_t vertexCount, uint32_t index,
                                                      uint32_t patchControlPoints = 0u);

/**
 * @brief   The provoking vertex of primitive @p index: the vertex whose `flat` outputs the whole primitive takes.
 * @return  Nothing for a patch list, which has none, or for an @p index not below PrimitiveCount.
 */
[[nodiscard]] std::optional<uint32_t> ProvokingVertexOf(VkPrimitiveTopology topology, uint32_t vertexCount, uint32_t index,
                                                        ProvokingVertex mode = ProvokingVertex::First,
                                                        uint32_t patchControlPoints = 0u);

/// @brief The index value that restarts assembly: 0xFFFF for VK_INDEX_TYPE_UINT16, 0xFFFFFFFF for UINT32 and 0xFF for
///        UINT8; 0 for any other type, which has no restart value.
[[nodiscard]] uint32_t RestartIndex(VkIndexType type) noexcept;

/// One stretch of an index stream between restarts: where it starts in the stream, and how many indices it has.
struct IndexRun final
{
    uint32_t first{0u};
    uint32_t count{0u};
};

/**
 * @brief   @p indices cut at every restart index of @p type into runs, each of which is assembled as if it were a draw of
 *          its own. The restart indices belong to no run, and a run of no indices (two restarts together, or one at an
 *          end) is left out.
 */
[[nodiscard]] std::vector<IndexRun> SplitAtRestart(std::span<const uint32_t> indices, VkIndexType type);

/// @brief Whether Vulkan allows primitive restart with @p topology without asking for a feature: strips and fans only.
///        Lists need primitiveTopologyListRestart, patch lists primitiveTopologyPatchListRestart.
[[nodiscard]] bool RestartAllowedWithoutFeature(VkPrimitiveTopology topology) noexcept;

} // namespace FRG::Rasterizer