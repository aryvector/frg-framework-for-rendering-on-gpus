// A colleague's placement of bottom-level structures in one storage buffer, for a tool that packs a scene's meshes:
// each at a multiple of 256, as the specification asks. The second structure starts inside the first.
#pragma once

#include <cstdint>
#include <vector>

namespace colleague
{

// The offset of each structure, one after another, each at a multiple of 256.
inline std::vector<uint64_t> PlaceStructures(const std::vector<uint64_t>& sizes)
{
    std::vector<uint64_t> offsets;
    uint64_t at = 0u;
    for (uint64_t size : sizes)
    {
        at = (at + 255u) & ~uint64_t(255u);
        offsets.push_back(at);
        at += size;
    }
    return offsets;
}

} // namespace colleague
