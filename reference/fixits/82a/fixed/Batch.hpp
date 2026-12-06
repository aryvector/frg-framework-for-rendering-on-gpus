// A colleague's batch: indexed draws packed into the bytes of an indirect buffer, for one vkCmdDrawIndexedIndirect.
#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace colleague
{

struct Batch
{
    std::vector<uint8_t> bytes;   // what goes into the buffer, from offset 0
    uint32_t stride{0u};          // from the start of one command to the next
    uint32_t count{0u};
};

inline Batch PackIndexed(const std::vector<VkDrawIndexedIndirectCommand>& draws)
{
    Batch b;
    b.count = static_cast<uint32_t>(draws.size());
    b.stride = sizeof(VkDrawIndexedIndirectCommand);   // 20 bytes: an indexed command has a fifth field
    b.bytes.resize(size_t(b.count) * b.stride);
    for (size_t k = 0; k < draws.size(); ++k) std::memcpy(b.bytes.data() + k * b.stride, &draws[k], b.stride);
    return b;
}

} // namespace colleague
