// Lesson 93, Step 9: the two forms of the "past the list's" line that no test has, from this lesson's answer.
// Built and run by zero.sh; its output is zero.out.
#include "GpuDriven/DrawGeneration.hpp"
#include <cstdio>
#include <tuple>
using namespace FRG::GpuDriven;
int main()
{
    const std::vector<MeshRange> meshes = {{0u, 3u}, {3u, 6u}, {9u, 6u}};   // triangle, quad, diamond: firstVertex, vertexCount
    const std::vector<uint32_t> meshOf = {0u, 1u, 2u, 0u, 1u, 2u, 0u}, visible = {6u, 0u, 3u};   // three triangles
    for (const auto& [what, count, first] : {std::tuple{"one slot, at the list's end", 1u, 3u}, std::tuple{"0 instances, firstInstance 40", 0u, 40u}})
    {
        GeneratedDraws d = GenerateInstancedDraws(visible, meshOf, meshes, EmptyMeshes::KeepSlot);
        d.commands[2].instanceCount = count;
        d.commands[2].firstInstance = first;
        std::printf("the diamond's command with %s:\n", what);
        for (const std::string& line : ValidateGeneratedDraws(d, visible, meshOf, meshes)) std::printf("    %s\n", line.c_str());
    }
}
