// A colleague's CPU copy of the rule the specification gives for an instance's mask, for a tool that lists which
// instances each kind of ray can see. It lists the glass for every ray, though the rays' cull mask has none of its bits.
#pragma once

#include <cstdint>

namespace colleague
{

// Whether a ray with this cull mask can hit an instance with this mask.
inline bool CanBeHit(uint8_t cullMask, uint8_t instanceMask)
{
    return (cullMask & instanceMask) != 0u;
}

} // namespace colleague
