// A colleague's bookkeeping for Lesson 148's reservoir buffer: part 0 holds this frame's candidates, parts 1 and 2 two
// frames' results, used in turn. Frame f writes its results to one part and reads last frame's from the other.
#pragma once

#include <cstdint>

namespace colleague
{

// The part frame f writes its results to.
inline uint32_t Current(uint32_t f) { return 1u + f % 2u; }

// The part frame f reads last frame's results from.
inline uint32_t Previous(uint32_t f) { return 1u + (f + 1u) % 2u; }   // the other part: last frame wrote it

} // namespace colleague
