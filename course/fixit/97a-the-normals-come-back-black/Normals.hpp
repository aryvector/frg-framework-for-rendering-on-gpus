// A colleague's normals for a G-buffer with half the bytes: "an RGBA8 UNORM target in place of RGBA16F, 4 bytes a pixel
// in place of 8". Pack is what the first pass writes; Unpack is what the lighting pass makes of what the target holds.
#pragma once

#include <array>

namespace colleague
{

using Vec3 = std::array<float, 3>;

inline Vec3 Pack(Vec3 n) { return n; }     // written as it is
inline Vec3 Unpack(Vec3 t) { return t; }   // read as it is

} // namespace colleague
