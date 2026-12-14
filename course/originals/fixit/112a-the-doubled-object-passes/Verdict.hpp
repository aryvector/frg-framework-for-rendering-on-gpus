// A colleague's CPU copy of Lesson 112's check, for a test that predicts the report: "each object's appearances in the
// list, against the reference's flag". An object drawn twice comes out fine.
#pragma once

#include <cstdint>
#include <vector>

namespace colleague
{

// 'G' fine, 'R' missing, 'Y' drawn though culled, 'M' drawn more than once.
inline char Verdict(const std::vector<uint32_t>& flags, const std::vector<uint32_t>& list, uint32_t o)
{
    uint32_t count = 0u;
    for (uint32_t id : list)
        if (id == o) { ++count; break; }
    if (flags[o] == 1u && count == 0u) return 'R';
    if (flags[o] == 0u && count == 1u) return 'Y';
    if (count > 1u) return 'M';
    return 'G';
}

} // namespace colleague
