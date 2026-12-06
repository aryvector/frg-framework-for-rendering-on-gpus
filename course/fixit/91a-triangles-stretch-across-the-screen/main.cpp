// fixit 91a - "Triangles stretch across the screen." Run it, read what it reports, and fix Cutter.hpp; leave main.cpp
// as it is. main.cpp cuts a grid of 8 x 8 quads, 128 triangles over 81 vertices, with the colleague's Cut at 16 vertices
// and 8 triangles, and checks the cut with your Lesson 91 ValidateMeshlets. It passes when nothing is reported.
#include "Cutter.hpp"

#include <MeshShading/Meshlets.hpp>

#include <cstdio>
#include <string>
#include <vector>

int main()
{
    std::vector<uint32_t> indices;   // 8 x 8 quads over a 9 x 9 grid of vertices, row by row
    for (uint32_t y = 0; y < 8u; ++y)
        for (uint32_t x = 0; x < 8u; ++x)
        {
            const uint32_t a = y * 9u + x, b = a + 1u, c = a + 9u, d = c + 1u;
            indices.insert(indices.end(), {a, c, b, b, c, d});
        }
    const FRG::MeshShading::MeshletBuild build = colleague::Cut(indices, 16u, 8u);
    std::printf("the cut: %zu meshlets for %zu triangles\n", build.meshlets.size(), indices.size() / 3u);
    const std::vector<std::string> problems = FRG::MeshShading::ValidateMeshlets(build, indices, 81u, 16u, 8u);
    for (size_t k = 0; k < problems.size() && k < 6u; ++k) std::printf("ValidateMeshlets: %s\n", problems[k].c_str());
    if (problems.size() > 6u) std::printf("... and %zu more\n", problems.size() - 6u);
    if (problems.empty() && !build.meshlets.empty()) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %zu problems\n", problems.size());
    return 1;
}
