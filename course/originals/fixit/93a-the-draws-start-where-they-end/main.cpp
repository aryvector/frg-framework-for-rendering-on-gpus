// fixit 93a - "The draws start where they end." Run it, read what it reports, and fix Batcher.hpp; leave main.cpp as it
// is. main.cpp batches Lesson 93's scene, 32 visible objects of three meshes, with the colleague's Batch, checks the
// draws with your Lesson 93 ValidateGeneratedDraws, and compares them with your GenerateInstancedDraws. It passes when
// neither reports anything.
#include "Batcher.hpp"

#include <GpuDriven/DrawGeneration.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

int main()
{
    const std::vector<FRG::GpuDriven::MeshRange> meshes = {{0u, 3u}, {3u, 6u}, {9u, 6u}};   // a triangle, a quad, a diamond
    std::vector<uint32_t> meshOf, visible;
    for (uint32_t i = 0; i < 64u; ++i)   // 8 x 8 objects; kept when a circle of 0.15 touches the region -0.5 to 0.5
    {
        meshOf.push_back(i % 3u);
        const float x = -0.875f + 0.25f * float(i % 8u), y = -0.875f + 0.25f * float(i / 8u);
        const float nx = std::clamp(x, -0.5f, 0.5f), ny = std::clamp(y, -0.5f, 0.5f);
        if (std::sqrt((x - nx) * (x - nx) + (y - ny) * (y - ny)) <= 0.15f) visible.push_back(i);
    }
    const FRG::GpuDriven::GeneratedDraws draws = colleague::Batch(visible, meshOf, meshes);
    for (size_t c = 0; c < draws.commands.size(); ++c)
        std::printf("command %zu: instanceCount %u, firstInstance %u\n", c, draws.commands[c].instanceCount, draws.commands[c].firstInstance);
    std::vector<std::string> problems = FRG::GpuDriven::ValidateGeneratedDraws(draws, visible, meshOf, meshes);
    const std::vector<std::string> differences =
        FRG::GpuDriven::CompareGeneratedDraws(FRG::GpuDriven::GenerateInstancedDraws(visible, meshOf, meshes, FRG::GpuDriven::EmptyMeshes::KeepSlot), draws);
    for (size_t k = 0; k < problems.size(); ++k)   // the first four and the last three; the count of those between
    {
        if (k < 4u || k + 3u >= problems.size()) std::printf("ValidateGeneratedDraws: %s\n", problems[k].c_str());
        else if (k == 4u) std::printf("... %zu more ...\n", problems.size() - 7u);
    }
    for (const std::string& d : differences) std::printf("CompareGeneratedDraws: %s\n", d.c_str());
    if (problems.empty() && differences.empty()) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %zu problems, %zu differences\n", problems.size(), differences.size());
    return 1;
}
