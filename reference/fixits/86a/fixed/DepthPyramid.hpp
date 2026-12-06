// A colleague's depth pyramid on the CPU, for a renderer that uses reverse-Z (Lesson 43): depth 1 is near, 0 is far.
// Their culling tests run against it before the GPU version is written.
#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>

namespace colleague
{

// The farther of two depths: under reverse-Z, the smaller.
inline float Farther(float a, float b)
{
    return std::min(a, b);
}

// Level 0 is the depth buffer, size x size, size a power of two; each level above it half the size, each texel the
// farther of the four below it.
struct Pyramid
{
    uint32_t size = 0u;
    std::vector<std::vector<float>> levels;
};

inline Pyramid Build(const std::vector<float>& depth, uint32_t size)
{
    Pyramid p{size, {depth}};
    for (uint32_t s = size / 2u; s >= 1u; s /= 2u)
    {
        const std::vector<float>& below = p.levels.back();
        std::vector<float> level(size_t(s) * s);
        for (uint32_t y = 0; y < s; ++y)
            for (uint32_t x = 0; x < s; ++x)
            {
                const uint32_t b = 2u * s;
                const float* r0 = &below[size_t(2u * y) * b + 2u * x];
                const float* r1 = r0 + b;
                level[size_t(y) * s + x] = Farther(Farther(r0[0], r0[1]), Farther(r1[0], r1[1]));
            }
        p.levels.push_back(std::move(level));
    }
    return p;
}

// A rectangle of level-0 texels, inclusive.
struct Rect
{
    uint32_t x0, y0, x1, y1;
};

// What a test read: the level, how many texels, the farthest depth among them.
struct Read
{
    uint32_t level = 0u, texels = 0u;
    float farthest = 0.0f;
};

// The finest level at which the rectangle spans at most two texels on each axis, and the farthest depth there.
inline Read ReadFor(const Pyramid& p, const Rect& r)
{
    uint32_t l = 0u;
    while (((r.x1 >> l) - (r.x0 >> l)) > 1u || ((r.y1 >> l) - (r.y0 >> l)) > 1u) ++l;
    const uint32_t s = p.size >> l;
    Read read{l, 0u, 0.0f};
    bool first = true;
    for (uint32_t y = r.y0 >> l; y <= (r.y1 >> l); ++y)
        for (uint32_t x = r.x0 >> l; x <= (r.x1 >> l); ++x)
        {
            const float d = p.levels[l][size_t(y) * s + x];
            read.farthest = first ? d : Farther(read.farthest, d);
            first = false;
            ++read.texels;
        }
    return read;
}

// Culled when the object's nearest depth is farther than the farthest it read: under reverse-Z, smaller.
inline bool Culled(float nearest, const Read& read)
{
    return nearest < read.farthest;
}

} // namespace colleague
