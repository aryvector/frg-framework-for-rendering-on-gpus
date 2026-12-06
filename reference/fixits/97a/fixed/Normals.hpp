// A colleague's normals for a G-buffer with half the bytes: "an RGBA8 UNORM target in place of RGBA16F, 4 bytes a pixel
// in place of 8". Pack is what the first pass writes; Unpack is what the lighting pass makes of what the target holds.
#pragma once

#include <array>

namespace colleague
{

using Vec3 = std::array<float, 3>;

// A UNORM target holds 0 to 1: the normal's -1 to 1 moved into it, and moved back on reading.
inline Vec3 Pack(Vec3 n) { return {n[0] * 0.5f + 0.5f, n[1] * 0.5f + 0.5f, n[2] * 0.5f + 0.5f}; }
inline Vec3 Unpack(Vec3 t) { return {t[0] * 2.0f - 1.0f, t[1] * 2.0f - 1.0f, t[2] * 2.0f - 1.0f}; }

} // namespace colleague
