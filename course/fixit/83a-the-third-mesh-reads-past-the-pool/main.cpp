// fixit 83a - "The third mesh reads past the pool." Run it, read what it reports, and fix MeshPool.hpp; leave
// main.cpp as it is.
// main.cpp adds three meshes to the colleague's MeshPool, a triangle, a quad and a triangle, each with indices counted from
// its own first vertex, and keeps the command each Add returns. It checks the call that would draw them with your Lesson 82
// ValidateIndirectDraw, then works out, as vkCmdDrawIndexedIndirect does, which vertices each command reads: index
// firstIndex + k, plus vertexOffset. It passes when every command reads exactly its own mesh's vertices.
#include "MeshPool.hpp"

#include <Commands/IndirectCommands.hpp>

#include <cstdio>
#include <string>
#include <vector>

int main()
{
    colleague::MeshPool pool;
    std::vector<VkDrawIndexedIndirectCommand> commands;
    std::vector<std::pair<uint32_t, uint32_t>> own;   // each mesh's vertices in the pool: first, count
    const std::vector<std::vector<colleague::Vertex>> meshes = {
        {{0, 0}, {1, 0}, {0, 1}},                     // a triangle
        {{0, 0}, {1, 0}, {1, 1}, {0, 1}},             // a quad
        {{0, 0}, {2, 0}, {1, 2}}};                    // another triangle
    const std::vector<std::vector<uint32_t>> indices = {{0, 1, 2}, {0, 1, 2, 0, 2, 3}, {0, 1, 2}};
    for (uint32_t m = 0; m < meshes.size(); ++m)
    {
        own.push_back({static_cast<uint32_t>(pool.Vertices().size()), static_cast<uint32_t>(meshes[m].size())});
        commands.push_back(pool.Add(meshes[m], indices[m], m));
    }

    FRG::Commands::IndirectLimits limits;   // the course's GPU (Lesson 82, Step 1)
    limits.multiDrawIndirect = true;
    limits.drawIndirectFirstInstance = true;
    limits.maxDrawIndirectCount = 4294967295u;
    const uint32_t stride = sizeof(VkDrawIndexedIndirectCommand);
    const std::vector<std::string> problems = FRG::Commands::ValidateIndirectDraw(commands.size() * stride, VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT, 0u,
                                                                        static_cast<uint32_t>(commands.size()), stride, stride, limits);
    for (const std::string& p : problems) std::printf("ValidateIndirectDraw: %s\n", p.c_str());

    uint32_t wrong = 0u;
    for (uint32_t m = 0; m < commands.size(); ++m)
    {
        const VkDrawIndexedIndirectCommand& c = commands[m];
        std::string read;
        bool right = true;
        for (uint32_t k = 0; k < c.indexCount; ++k)
        {
            const int64_t v = int64_t(pool.Indices()[c.firstIndex + k]) + c.vertexOffset;
            read += " " + std::to_string(v);
            right = right && v >= own[m].first && v < int64_t(own[m].first + own[m].second);
        }
        std::printf("mesh %u: firstIndex %u, vertexOffset %d; reads vertices%s; its own are %u to %u%s\n", m, c.firstIndex,
                    c.vertexOffset, read.c_str(), own[m].first, own[m].first + own[m].second - 1u,
                    right ? "" : "  (not its own)");
        wrong += right ? 0u : 1u;
    }
    std::printf("the pool holds %zu vertices\n", pool.Vertices().size());
    if (problems.empty() && wrong == 0u) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %u of %zu meshes would be drawn from vertices that are not theirs\n", wrong, commands.size());
    return 1;
}
