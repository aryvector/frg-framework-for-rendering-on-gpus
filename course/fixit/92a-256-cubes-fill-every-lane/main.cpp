// fixit 92a - "256 cubes fill every lane." Run it, read what it reports, and fix CutReport.hpp; leave main.cpp as it is.
// main.cpp cuts one cube with hard edges, 24 vertices and 12 triangles, at 64 vertices and 124 triangles, and asks your
// Lesson 92 ComputeMeshletStats how full its workgroup of 32 is. A scene of 256 such cubes, each a mesh of its own, is
// 256 such workgroups: the colleague's SceneLaneUse must say the same of the scene. It passes when it does.
#include "CutReport.hpp"

#include <MeshShading/MeshletStats.hpp>

#include <cmath>
#include <cstdio>
#include <vector>

int main()
{
    std::vector<uint32_t> cube;   // four vertices a face, each face two triangles of its own
    for (uint32_t f = 0; f < 6u; ++f)
    {
        const uint32_t a = 4u * f;
        cube.insert(cube.end(), {a, a + 1u, a + 2u, a, a + 2u, a + 3u});
    }
    const FRG::MeshShading::MeshletBuild one = FRG::MeshShading::BuildMeshlets(cube, 64u, 124u);
    const std::vector<FRG::MeshShading::MeshletBuild> scene(256u, one);
    const float each = FRG::MeshShading::ComputeMeshletStats(one, 124u, 32u).vertexLaneUse;
    const float alone = colleague::SceneLaneUse({one}, 32u);
    const float all = colleague::SceneLaneUse(scene, 32u);
    std::printf("one cube: %zu meshlet, %u vertices\n", one.meshlets.size(), one.meshlets.empty() ? 0u : one.meshlets[0].vertexCount);
    std::printf("ComputeMeshletStats, one cube:  %.1f%% of the lanes\n", 100.0 * each);
    std::printf("SceneLaneUse, one cube:         %.1f%%\n", 100.0 * alone);
    std::printf("SceneLaneUse, 256 cubes:        %.1f%%\n", 100.0 * all);
    if (one.meshlets.size() == 1u && std::abs(alone - each) < 1e-6f && std::abs(all - each) < 1e-6f)
    {
        std::printf("PASS\n");
        return 0;
    }
    std::printf("FAIL: 256 workgroups, each %.1f%% full, reported as %.1f%% together\n", 100.0 * each, 100.0 * all);
    return 1;
}
