// The clamp for Lesson 76's shader: the level the texture is never drawn below, the sharpest level from which every
// smaller level is bound too.
#pragma once

#include <cstdint>
#include <vector>

namespace colleague
{

/// @p bound[k]: whether level k has memory. The level to hand the shader as firstResident; the level count when none
/// can be drawn.
inline uint32_t FirstResident(const std::vector<bool>& bound)
{
    uint32_t first = uint32_t(bound.size());
    while (first > 0u && bound[first - 1u]) --first;   // from the last level up, while every level is bound
    return first;
}

} // namespace colleague
