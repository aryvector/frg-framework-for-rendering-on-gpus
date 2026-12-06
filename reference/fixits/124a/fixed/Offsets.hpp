// A colleague's record offsets for a scene of instances, each a bottom level of some geometries, traced with some ray
// types: geometry g's ray type r is record offset + g x rayTypes + r, as Lesson 124 plans it. With two ray types, three
// arrows of two geometries each, and a table of four-record blocks, the second arrow's head runs a shaft's hit group,
// and its shaft a head's (Lesson 124, Step 5).
#pragma once

#include <cstdint>
#include <vector>

namespace colleague
{

// Each instance's record offset, in instance order: each block starts where the one before ended.
inline std::vector<uint32_t> Offsets(const std::vector<uint32_t>& geometryCounts, uint32_t rayTypes)
{
    std::vector<uint32_t> offsets;
    uint32_t next = 0u;
    for (uint32_t count : geometryCounts)
    {
        offsets.push_back(next);
        next += count * rayTypes;                     // a record for each geometry and each ray type
    }
    return offsets;
}

} // namespace colleague
