// fixit 85a - "Objects leave trails." Run it, read what it reports, and fix CullModel.hpp; leave main.cpp as it is.
// main.cpp culls three frames with the colleague's model, the region moved each frame: in the middle, to the right, to
// the left. Each frame's draw is checked with your Lesson 82 ValidateIndirectDraw, a count of commands as the count
// buffer holds it, then drawn as vkCmdDrawIndirectCount draws: the first commands, as many as the count says, at most
// its maxDrawCount of 64. It passes when nothing is reported and each frame draws exactly the objects it keeps.
#include "CullModel.hpp"

#include <Commands/IndirectCommands.hpp>

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

int main()
{
    const colleague::Region regions[3] = {{-0.5f, 0.5f, -0.5f, 0.5f}, {0.0f, 1.0f, -0.5f, 0.5f}, {-1.0f, 0.0f, -0.5f, 0.5f}};
    const char* where[3] = {"in the middle", "to the right", "to the left"};
    const FRG::Commands::IndirectLimits limits{true, true, 4294967295u};
    const uint32_t stride = sizeof(VkDrawIndirectCommand), maxDrawCount = colleague::kObjects;
    colleague::CullBuffers buffers;
    uint32_t problems = 0u, wrong = 0u;
    for (int f = 0; f < 3; ++f)
    {
        colleague::Cull(buffers, regions[f]);
        std::vector<uint32_t> kept;
        for (uint32_t i = 0; i < colleague::kObjects; ++i)
            if (colleague::Kept(i, regions[f])) kept.push_back(i);
        const uint32_t count = buffers.count;
        for (const std::string& m : FRG::Commands::ValidateIndirectDraw(colleague::kObjects * stride, VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT, 0u,
                                                              count, stride, stride, limits))
        {
            std::printf("frame %d: ValidateIndirectDraw: %s\n", f, m.c_str());
            ++problems;
        }
        std::vector<uint32_t> drawn;
        for (uint32_t s = 0; s < std::min(count, maxDrawCount); ++s) drawn.push_back(buffers.commands[s].firstInstance);
        std::sort(drawn.begin(), drawn.end());
        uint32_t extra = 0u, missing = 0u, twice = 0u;
        for (size_t k = 0; k < drawn.size(); ++k)
        {
            if (!std::binary_search(kept.begin(), kept.end(), drawn[k])) ++extra;
            if (k > 0 && drawn[k] == drawn[k - 1]) ++twice;
        }
        for (const uint32_t i : kept)
            if (!std::binary_search(drawn.begin(), drawn.end(), i)) ++missing;
        const bool right = extra == 0u && missing == 0u && twice == 0u;
        std::printf("frame %d, the region %s: %zu kept; the count %u; %zu drawn: %u not kept, %u kept but not drawn, "
                    "%u drawn twice%s\n", f, where[f], kept.size(), count, drawn.size(), extra, missing, twice, right ? "" : "  (wrong)");
        wrong += right ? 0u : 1u;
    }
    if (problems == 0u && wrong == 0u) { std::printf("PASS\n"); return 0; }
    std::string why;
    if (problems) why += std::to_string(problems) + (problems == 1u ? " problem" : " problems") + " with the draws";
    if (wrong) why += std::string(why.empty() ? "" : "; ") + std::to_string(wrong) + " of 3 frames drawn wrongly";
    std::printf("FAIL: %s\n", why.c_str());
    return 1;
}
