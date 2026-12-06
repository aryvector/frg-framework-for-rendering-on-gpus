// GpuPicker.hpp - the renderer team's GPU picker. Header-only.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

// Subgroup operations, one bit each, with the values Vulkan's VkSubgroupFeatureFlagBits uses.
enum SubgroupBit : uint32_t
{
    SubgroupBasic      = 1u << 0,
    SubgroupVote       = 1u << 1,
    SubgroupArithmetic = 1u << 2,
    SubgroupBallot     = 1u << 3,
    SubgroupShuffle    = 1u << 4,
    SubgroupQuad       = 1u << 7,
};

struct Gpu
{
    std::string name;
    uint32_t    subgroupOps;   // the bits the driver reports
    int         memoryGiB;
};

// The GPU with the most memory among those that support the subgroup operations in `needed`.
// -1 if none does.
inline int PickGpu(const std::vector<Gpu>& gpus, uint32_t needed)
{
    int best = -1;
    for (int i = 0; i < static_cast<int>(gpus.size()); ++i)
    {
        if ((gpus[i].subgroupOps & needed) != needed)
            continue;                                   // lacks at least one of them
        if (best < 0 || gpus[i].memoryGiB > gpus[best].memoryGiB)
            best = i;
    }
    return best;
}
