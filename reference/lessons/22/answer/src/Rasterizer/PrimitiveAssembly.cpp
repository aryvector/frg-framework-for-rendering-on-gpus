#include "Pch.hpp"   // the standard library, for this module (frg/src/Rasterizer/Pch.hpp)
#include <Rasterizer/PrimitiveAssembly.hpp>



namespace FRG::Rasterizer
{
//@@ step 8
uint32_t VerticesPerPrimitive(VkPrimitiveTopology topology, uint32_t patchControlPoints) noexcept
{
    switch (topology)
    {
    case VK_PRIMITIVE_TOPOLOGY_POINT_LIST:
        return 1u;
    case VK_PRIMITIVE_TOPOLOGY_LINE_LIST:
    case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP:
        return 2u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST:
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP:
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN:
        return 3u;
    case VK_PRIMITIVE_TOPOLOGY_LINE_LIST_WITH_ADJACENCY:
    case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY:
        return 4u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST_WITH_ADJACENCY:
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP_WITH_ADJACENCY:
        return 6u;
    case VK_PRIMITIVE_TOPOLOGY_PATCH_LIST:
        return patchControlPoints;
    default:
        return 0u;                                              // not a topology this function knows
    }
}

uint32_t PrimitiveCount(VkPrimitiveTopology topology, uint32_t vertexCount, uint32_t patchControlPoints) noexcept
{
    // Each "n >= k ? n - k : 0" compares before it subtracts: in unsigned arithmetic, 1 - 2 is four billion.
    const uint32_t n = vertexCount;
    switch (topology)
    {
    case VK_PRIMITIVE_TOPOLOGY_POINT_LIST:                     return n;
    case VK_PRIMITIVE_TOPOLOGY_LINE_LIST:                      return n / 2u;
    case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP:                     return n >= 1u ? n - 1u : 0u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST:                  return n / 3u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP:
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN:                   return n >= 2u ? n - 2u : 0u;
    case VK_PRIMITIVE_TOPOLOGY_LINE_LIST_WITH_ADJACENCY:       return n / 4u;
    case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY:      return n >= 3u ? n - 3u : 0u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST_WITH_ADJACENCY:   return n / 6u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP_WITH_ADJACENCY:  return n >= 4u ? (n - 4u) / 2u : 0u;
    case VK_PRIMITIVE_TOPOLOGY_PATCH_LIST:                     return patchControlPoints != 0u ? n / patchControlPoints : 0u;
    default:                                                   return 0u;
    }
}
//@@ end

//@@ step 9
std::vector<uint32_t> PrimitiveVertices(VkPrimitiveTopology topology, uint32_t vertexCount, uint32_t index,
                                        uint32_t patchControlPoints)
{
    const uint32_t count = PrimitiveCount(topology, vertexCount, patchControlPoints);
    if (index >= count)
        return {};
    const uint32_t i = index;
    switch (topology)
    {
    case VK_PRIMITIVE_TOPOLOGY_POINT_LIST:
        return {i};
    case VK_PRIMITIVE_TOPOLOGY_LINE_LIST:
        return {2u * i, 2u * i + 1u};
    case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP:
        return {i, i + 1u};
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST:
        return {3u * i, 3u * i + 1u, 3u * i + 2u};
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP:
        return {i, i + 1u + i % 2u, i + 2u - i % 2u};           // an odd triangle's last two swapped: all wind one way
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN:
        return {i + 1u, i + 2u, 0u};                            // the shared vertex last
//@@ end
//@@ step 10
    case VK_PRIMITIVE_TOPOLOGY_LINE_LIST_WITH_ADJACENCY:
        return {4u * i, 4u * i + 1u, 4u * i + 2u, 4u * i + 3u};
    case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY:
        return {i, i + 1u, i + 2u, i + 3u};
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST_WITH_ADJACENCY:
        return {6u * i, 6u * i + 1u, 6u * i + 2u, 6u * i + 3u, 6u * i + 4u, 6u * i + 5u};
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP_WITH_ADJACENCY:
    {
        // The specification's six cases, by where the triangle is in the strip. v is the triangle's first vertex.
        const uint32_t v = 2u * i;
        if (count == 1u)
            return {0u, 1u, 2u, 5u, 4u, 3u};                    // one triangle alone
        if (i == 0u)
            return {v, v + 1u, v + 2u, v + 6u, v + 4u, v + 3u}; // the first
        const uint32_t opposite = i == count - 1u ? v + 5u : v + 6u; // the last has no triangle after it
        if (i % 2u == 1u)
            return {v, v + 3u, v + 4u, opposite, v + 2u, v - 2u};   // odd
        return {v, v - 2u, v + 2u, opposite, v + 4u, v + 3u};   // even
    }
//@@ end
//@@ step 9
    case VK_PRIMITIVE_TOPOLOGY_PATCH_LIST:
    {
        std::vector<uint32_t> patch;
        for (uint32_t k = 0; k < patchControlPoints; ++k)
            patch.push_back(patchControlPoints * i + k);
        return patch;
    }
    default:
        return {};
    }
}
//@@ end
//@@ step 11
std::optional<uint32_t> ProvokingVertexOf(VkPrimitiveTopology topology, uint32_t vertexCount, uint32_t index,
                                          ProvokingVertex mode, uint32_t patchControlPoints)
{
    if (topology == VK_PRIMITIVE_TOPOLOGY_PATCH_LIST || index >= PrimitiveCount(topology, vertexCount, patchControlPoints))
        return std::nullopt;                                    // a patch has none; nor has a primitive past the end
    const uint32_t i = index;
    const bool first = mode == ProvokingVertex::First;
    switch (topology)
    {
    case VK_PRIMITIVE_TOPOLOGY_POINT_LIST:                     return i;
    case VK_PRIMITIVE_TOPOLOGY_LINE_LIST:                      return first ? 2u * i : 2u * i + 1u;
    case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP:                     return first ? i : i + 1u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST:                  return first ? 3u * i : 3u * i + 2u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP:                 return first ? i : i + 2u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN:                   return first ? i + 1u : i + 2u;
    case VK_PRIMITIVE_TOPOLOGY_LINE_LIST_WITH_ADJACENCY:       return first ? 4u * i + 1u : 4u * i + 2u;
    case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY:      return first ? i + 1u : i + 2u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST_WITH_ADJACENCY:   return first ? 6u * i : 6u * i + 4u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP_WITH_ADJACENCY:  return first ? 2u * i : 2u * i + 4u;
    default:                                                   return std::nullopt;
    }
}
//@@ end

//@@ step 12
uint32_t RestartIndex(VkIndexType type) noexcept
{
    switch (type)
    {
    case VK_INDEX_TYPE_UINT16:    return 0xFFFFu;
    case VK_INDEX_TYPE_UINT32:    return 0xFFFFFFFFu;
    case VK_INDEX_TYPE_UINT8_EXT: return 0xFFu;
    default:                      return 0u;                    // no restart value
    }
}

std::vector<IndexRun> SplitAtRestart(std::span<const uint32_t> indices, VkIndexType type)
{
    const uint32_t restart = RestartIndex(type);
    std::vector<IndexRun> runs;
    size_t start = 0u;                                          // where the current run began
    for (size_t k = 0; k <= indices.size(); ++k)                // size_t: k reaches the size itself without wrapping
    {
        const bool ends = k == indices.size() || (restart != 0u && indices[k] == restart);
        if (!ends)
            continue;
        if (k > start)                                          // a run of at least one index
            runs.push_back(IndexRun{uint32_t(start), uint32_t(k - start)});
        start = k + 1u;                                         // the next run begins after the restart
    }
    return runs;
}

bool RestartAllowedWithoutFeature(VkPrimitiveTopology topology) noexcept
{
    switch (topology)
    {
    case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP:
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP:
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN:
    case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY:
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP_WITH_ADJACENCY:
        return true;
    default:
        return false;                                           // every list, and patches
    }
}
//@@ end
} // namespace FRG::Rasterizer
