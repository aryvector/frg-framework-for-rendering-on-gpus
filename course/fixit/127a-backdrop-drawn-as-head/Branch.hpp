// A colleague's CPU copy of Lesson 127's inline branch: what a pipeline's binding table chose by records, chosen by
// the committed hit's custom index and geometry index. The arrows are custom indices 0 and 1, each of two geometries,
// head 0 and shaft 1; the backdrop is custom index 2, one geometry. The backdrop comes out red, as a head.
#pragma once

#include <cstdint>

namespace colleague
{

enum class Part { Head, Shaft, Backdrop };

inline Part Which(uint32_t customIndex, uint32_t geometryIndex)
{
    if (geometryIndex == 0u) return Part::Head;       // the arrow's first geometry
    if (geometryIndex == 1u) return Part::Shaft;
    return customIndex == 2u ? Part::Backdrop : Part::Head;
}

} // namespace colleague
