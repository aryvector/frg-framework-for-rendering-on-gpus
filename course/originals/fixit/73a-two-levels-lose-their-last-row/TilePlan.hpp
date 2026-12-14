// A colleague's plan for a sparse image streamed whole: every tile of every level bound, one page each, the pages in
// the order of the tiles. "Each level has half the tiles of the one before, across and down, and never fewer than one."
#pragma once

#include <GpuMemory/Sparse.hpp>

#include <algorithm>
#include <vector>

namespace colleague
{

inline std::vector<FRG::GpuMemory::TileBinding> PlanEveryTile(const FRG::GpuMemory::SparseImageLayout& layout)
{
    std::vector<FRG::GpuMemory::TileBinding> plan;
    const VkExtent2D first = FRG::GpuMemory::TilesInLevel(layout, 0u);
    for (uint32_t level = 0; level < layout.mipTailFirstLevel; ++level)
    {
        const uint32_t across = std::max(first.width >> level, 1u);   // half the tiles of the level before
        const uint32_t down = std::max(first.height >> level, 1u);
        for (uint32_t y = 0; y < down; ++y)
            for (uint32_t x = 0; x < across; ++x)
                plan.push_back({{x, y, level}, VkDeviceSize(plan.size()) * layout.pageBytes});
    }
    return plan;
}

} // namespace colleague
