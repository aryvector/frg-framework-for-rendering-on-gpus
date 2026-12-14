// A colleague's clamp for Lesson 76's shader: the level the texture is never drawn below. "The first level bound is
// the sharpest one there is, so that is the clamp."
#pragma once

#include <cstdint>
#include <vector>

namespace colleague
{

/// @p bound[k]: whether level k has memory. The level to hand the shader as firstResident; the level count when none
/// can be drawn.
inline uint32_t FirstResident(const std::vector<bool>& bound)
{
    for (uint32_t k = 0; k < bound.size(); ++k)
        if (bound[k]) return k;   // the sharpest level bound
    return uint32_t(bound.size());
}

} // namespace colleague
