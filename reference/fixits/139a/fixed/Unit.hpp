// A colleague's conversion of 32 random bits to a float in [0, 1), as Lesson 139's NextFloat needs one, and the bin of
// 64 a sample falls in, as a sampler that picks one of 64 lights from a random number does.
#pragma once

#include <cstdint>

namespace colleague
{

// 32 random bits as a float in [0, 1): the top 24, all a float holds exactly, times 2^-24.
inline float ToUnit(uint32_t bits) { return float(bits >> 8u) * (1.0f / 16777216.0f); }

// Which of `count` bins u falls in.
inline uint32_t Bin(float u, uint32_t count) { return uint32_t(u * float(count)); }

} // namespace colleague
