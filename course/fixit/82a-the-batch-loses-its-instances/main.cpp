// fixit 82a - "The batch loses its instances." Run it, read what it reports, and fix Batch.hpp; leave main.cpp as it
// is. main.cpp packs eight indexed draws, draw k of 3 (k + 1) indices with firstInstance k, with the colleague's
// PackIndexed, checks the call vkCmdDrawIndexedIndirect would make of them with your Lesson 82 ValidateIndirectDraw, and
// reads each command back from the bytes at the batch's stride, as the GPU would. It passes when nothing is reported and
// every command reads back as it was packed.
#include "Batch.hpp"

#include <Commands/IndirectCommands.hpp>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

int main()
{
    std::vector<VkDrawIndexedIndirectCommand> draws(8u);
    for (uint32_t k = 0; k < 8u; ++k) draws[k] = {3u * (k + 1u), 1u, 0u, 0, k};
    const colleague::Batch batch = colleague::PackIndexed(draws);
    std::printf("the batch: %u commands, a stride of %u, %zu bytes\n", batch.count, batch.stride, batch.bytes.size());

    FRG::Commands::IndirectLimits limits;   // the course's GPU (Lesson 82, Step 1)
    limits.multiDrawIndirect = true;
    limits.drawIndirectFirstInstance = true;
    limits.maxDrawIndirectCount = 4294967295u;
    const std::vector<std::string> problems =
        FRG::Commands::ValidateIndirectDraw(batch.bytes.size(), VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT, 0u, batch.count, batch.stride,
                                  sizeof(VkDrawIndexedIndirectCommand), limits);
    for (const std::string& p : problems) std::printf("ValidateIndirectDraw: %s\n", p.c_str());

    uint32_t wrong = 0u;
    for (uint32_t k = 0; k < batch.count; ++k)
    {
        VkDrawIndexedIndirectCommand read{};
        const size_t at = size_t(k) * batch.stride;
        const size_t n = at + sizeof(read) <= batch.bytes.size() ? sizeof(read) : batch.bytes.size() - at;
        std::memcpy(&read, batch.bytes.data() + at, n);
        const bool same = std::memcmp(&read, &draws[k], sizeof(read)) == 0;
        std::printf("command %u read back: indexCount %u, instanceCount %u, firstIndex %u, vertexOffset %d, firstInstance %u%s\n",
                    k, read.indexCount, read.instanceCount, read.firstIndex, read.vertexOffset, read.firstInstance,
                    same ? "" : "  (not what was packed)");
        wrong += same ? 0u : 1u;
    }
    if (problems.empty() && wrong == 0u) { std::printf("PASS\n"); return 0; }
    std::string why;
    if (!problems.empty()) why += std::to_string(problems.size()) + " problems with the call";
    if (wrong) why += std::string(why.empty() ? "" : "; ") + std::to_string(wrong) + " of 8 commands read back wrong";
    std::printf("FAIL: %s\n", why.c_str());
    return 1;
}
