// A colleague's plan for a sparse image streamed whole: every tile of every level bound, one page each, the pages in
// the order of the tiles. Each level's tiles are counted from the level's own extent.
#pragma once

#include <GpuMemory/Sparse.hpp>

#include <algorithm>
#include <vector>

namespace colleague
{

inline std::vector<FRG::GpuMemory::TileBinding> PlanEveryTile(const FRG::GpuMemory::SparseImageLayout& layout)
{
    std::vector<FRG::GpuMemory::TileBinding> plan;
    for (uint32_t level = 0; level < layout.mipTailFirstLevel; ++level)
    {
        const VkExtent2D tiles = FRG::GpuMemory::TilesInLevel(layout, level);   // from the level's own extent, rounded up
        const uint32_t across = tiles.width;
        const uint32_t down = tiles.height;
        for (uint32_t y = 0; y < down; ++y)
            for (uint32_t x = 0; x < across; ++x)
                plan.push_back({{x, y, level}, VkDeviceSize(plan.size()) * layout.pageBytes});
    }
    return plan;
}

} // namespace colleague
