// A colleague's CPU copy of Lesson 107's overlap rule, for a test of a culling pass's output: "two commands overlap when
// each one's range reaches the other's". On commands that sit side by side in the instance list, every one is flagged.
#pragma once

#include <cstdint>

namespace colleague
{

struct Command { uint32_t instanceCount, firstInstance; };

// Whether the two commands draw a slot of the instance list in common.
inline bool Overlap(const Command& a, const Command& b)
{
    if (a.instanceCount == 0u || b.instanceCount == 0u) return false;   // an empty draw draws nothing
    return a.firstInstance < b.firstInstance + b.instanceCount && b.firstInstance < a.firstInstance + a.instanceCount;   // the end is past the last slot
}

} // namespace colleague
