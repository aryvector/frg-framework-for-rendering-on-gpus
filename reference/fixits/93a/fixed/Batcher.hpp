// A colleague's batcher: "the engine's GenerateInstancedDraws in three phases, and no copy of the starts: each mesh's
// start moves along its range as objects are placed, and the commands are written once, at the end". Every count in
// its draws is right.
#pragma once

#include <GpuDriven/DrawGeneration.hpp>

#include <cstdint>
#include <vector>

namespace colleague
{

inline FRG::GpuDriven::GeneratedDraws Batch(const std::vector<uint32_t>& visible, const std::vector<uint32_t>& meshOf,
                                 const std::vector<FRG::GpuDriven::MeshRange>& meshes)
{
    std::vector<uint32_t> count(meshes.size(), 0u);
    for (const uint32_t object : visible) ++count[meshOf[object]];
    std::vector<uint32_t> start(meshes.size(), 0u);   // where each mesh's range starts: the counts before it
    uint32_t total = 0u;
    for (size_t m = 0; m < meshes.size(); ++m)
    {
        start[m] = total;
        total += count[m];
    }
    FRG::GpuDriven::GeneratedDraws draws;
    for (size_t m = 0; m < meshes.size(); ++m)   // the commands while start[m] is still each range's start
        draws.commands.push_back({meshes[m].vertexCount, count[m], meshes[m].firstVertex, start[m]});
    draws.instances.assign(total, 0u);
    for (const uint32_t object : visible) draws.instances[start[meshOf[object]]++] = object;   // the next slot of its range
    return draws;
}

} // namespace colleague
