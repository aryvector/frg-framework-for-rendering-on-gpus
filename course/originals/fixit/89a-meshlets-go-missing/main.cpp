// fixit 89a - "Meshlets go missing." Run it, read what it reports, and fix Meshlets.hpp; leave main.cpp as it is.
// main.cpp spreads a launch for 2500 meshlets with your Lesson 89 SplitGroupCount, on a GPU whose x limit is 1000, then
// walks every group of the launch as the GPU would and asks the colleague's MeshletOf which meshlet it draws. It passes
// when every meshlet is drawn exactly once.
#include "Meshlets.hpp"

#include <MeshShading/MeshPipeline.hpp>

#include <cstdio>
#include <vector>

int main()
{
    const uint32_t meshlets = 2500u;
    FRG::MeshShading::MeshLimits limits;   // a GPU whose x limit is 1000; its y and z limits and its total leave room for the rows
    limits.maxMeshWorkGroupCount[0] = colleague::kRowWidth;
    limits.maxMeshWorkGroupCount[1] = limits.maxMeshWorkGroupCount[2] = 65535u;
    limits.maxMeshWorkGroupTotalCount = 4194304u;
    const FRG::MeshShading::GroupCount launch = FRG::MeshShading::SplitGroupCount(meshlets, limits);
    std::printf("the launch for %u meshlets: %u x %u x %u groups\n", meshlets, launch.x, launch.y, launch.z);
    std::vector<uint32_t> drawn(meshlets, 0u);
    uint32_t exited = 0u;
    for (uint32_t y = 0; y < launch.y; ++y)
        for (uint32_t x = 0; x < launch.x; ++x)
        {
            const uint32_t id = colleague::MeshletOf(x, y, launch.x);
            if (id >= meshlets) { ++exited; continue; }
            ++drawn[id];
        }
    uint32_t missing = 0u, twice = 0u, firstMissing = meshlets;
    for (uint32_t i = 0; i < meshlets; ++i)
    {
        if (drawn[i] == 0u) { ++missing; if (firstMissing == meshlets) firstMissing = i; }
        if (drawn[i] > 1u) ++twice;
    }
    std::printf("groups that exited: %u; meshlets never drawn: %u", exited, missing);
    if (missing) std::printf(", the first %u", firstMissing);
    std::printf("; meshlets drawn more than once: %u\n", twice);
    if (launch.x != 0u && missing == 0u && twice == 0u) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %u of %u meshlets never drawn\n", missing, meshlets);
    return 1;
}
