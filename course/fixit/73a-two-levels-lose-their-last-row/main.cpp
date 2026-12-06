// fixit 73a - "Every tile of every level, bound." Run it, read what it reports, and fix TilePlan.hpp; leave main.cpp as
// it is.
// main.cpp takes the colleague's plan for Lesson 73's 1000 x 600 image of 10 levels, as the course's GPU lays it out
// (128 x 128 tiles of 64 KiB, no mip tail), and checks it with your engine: ValidateTileBindings must find nothing,
// and every tile of every level must be in the plan exactly once. It passes when both hold.
#include "TilePlan.hpp"
#include <GpuMemory/Sparse.hpp>

#include <cstdio>
#include <set>
#include <string>
#include <tuple>
#include <vector>

int main()
{
    FRG::GpuMemory::SparseImageLayout layout;
    layout.extent = {1000u, 600u};
    layout.mipLevels = 10u;
    layout.tile = {128u, 128u};
    layout.pageBytes = 65536u;
    layout.totalBytes = 63u * 65536u;
    layout.mipTailFirstLevel = 10u;
    const std::vector<FRG::GpuMemory::TileBinding> plan = colleague::PlanEveryTile(layout);
    const std::vector<std::string> problems = FRG::GpuMemory::ValidateTileBindings(layout, plan, VkDeviceSize(plan.size()) * layout.pageBytes, false);
    for (const std::string& p : problems) std::printf("ValidateTileBindings: %s\n", p.c_str());
    std::set<std::tuple<uint32_t, uint32_t, uint32_t>> planned;
    for (const FRG::GpuMemory::TileBinding& b : plan) planned.insert({b.tile.level, b.tile.y, b.tile.x});
    uint32_t missing = 0u;
    for (uint32_t level = 0; level < layout.mipLevels; ++level)
    {
        const VkExtent2D tiles = FRG::GpuMemory::TilesInLevel(layout, level);
        uint32_t in = 0u;
        std::string first;
        for (uint32_t y = 0; y < tiles.height; ++y)
            for (uint32_t x = 0; x < tiles.width; ++x)
            {
                if (planned.count({level, y, x})) { ++in; continue; }
                if (first.empty()) first = "; the first not planned, tile (" + std::to_string(x) + ", " + std::to_string(y) + ")";
            }
        const uint32_t all = tiles.width * tiles.height;
        std::printf("level %u: %u of %u tiles planned%s\n", level, in, all, first.c_str());
        missing += all - in;
    }
    std::printf("tiles in the plan: %zu; tiles in the image: %llu\n", plan.size(), static_cast<unsigned long long>(FRG::GpuMemory::TileCount(layout)));
    if (problems.empty() && missing == 0u && plan.size() == FRG::GpuMemory::TileCount(layout)) { std::printf("PASS\n"); return 0; }
    std::string why;
    if (!problems.empty()) why += "ValidateTileBindings found problems";
    if (missing) why += std::string(why.empty() ? "" : "; ") + std::to_string(missing) + " tiles are never bound";
    if (plan.size() != FRG::GpuMemory::TileCount(layout)) why += std::string(why.empty() ? "" : "; ") + "the plan has another count of tiles than the image";
    std::printf("FAIL: %s\n", why.c_str());
    return 1;
}
