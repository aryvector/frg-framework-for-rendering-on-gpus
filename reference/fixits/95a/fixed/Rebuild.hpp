// A colleague's CPU copy of a visibility buffer's rebuild, "to test the shader's maths on the CPU": from a pixel and the
// triangle that covers it, the point of the triangle the pixel shows. Their rebuild shader is written from it.
#pragma once

#include <array>

namespace colleague
{

struct Vec2 { float x, y; };
struct Vec3 { float x, y, z; };
struct Vec4 { float x, y, z, w; };

inline Vec4 Project(Vec3 p)   // Lesson 95's camera: 0.6 above the floor, looking along +z
{
    const Vec3 v{p.x, p.y - 0.6f, p.z};
    return {v.x, -v.y, 0.5f * v.z, v.z};
}

inline Vec2 OnScreen(Vec4 c, Vec2 size)   // clip space to pixels
{
    return {(c.x / c.w * 0.5f + 0.5f) * size.x, (c.y / c.w * 0.5f + 0.5f) * size.y};
}

inline Vec3 PointAt(Vec2 pixel, const std::array<Vec3, 3>& tri, Vec2 size)
{
    Vec4 c[3];
    Vec2 s[3];
    for (int k = 0; k < 3; ++k)
    {
        c[k] = Project(tri[k]);
        s[k] = OnScreen(c[k], size);
    }
    const Vec2 e1{s[1].x - s[0].x, s[1].y - s[0].y}, e2{s[2].x - s[0].x, s[2].y - s[0].y}, d{pixel.x - s[0].x, pixel.y - s[0].y};
    const float den = e1.x * e2.y - e2.x * e1.y;
    const float b1 = (d.x * e2.y - e2.x * d.y) / den, b2 = (e1.x * d.y - d.x * e1.y) / den;
    float w[3] = {1.0f - b1 - b2, b1, b2};      // the pixel's weights on the screen
    for (int k = 0; k < 3; ++k) w[k] /= c[k].w;  // corrected for perspective
    const float sum = w[0] + w[1] + w[2];       // and made to add up to 1 again
    for (float& x : w) x /= sum;
    return {w[0] * tri[0].x + w[1] * tri[1].x + w[2] * tri[2].x, w[0] * tri[0].y + w[1] * tri[1].y + w[2] * tri[2].y,
            w[0] * tri[0].z + w[1] * tri[1].z + w[2] * tri[2].z};
}

} // namespace colleague
