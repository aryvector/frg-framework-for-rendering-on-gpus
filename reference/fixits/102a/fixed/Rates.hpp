// A colleague's CPU copy of Lesson 102's rate decision, for checking rate images in a test: "one neighbour a pixel, the
// one to the right: half the reads". On their frame, the horizontal stripes are given 4 x 4.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace colleague
{

// A frame's luminance, one float a pixel, rows top to bottom.
struct Frame
{
    int width = 0, height = 0;
    std::vector<float> luma;
    float At(int x, int y) const { return luma[size_t(y) * size_t(width) + size_t(x)]; }
};

// The rate of the 8 x 8 tile (tx, ty), in Vulkan's encoding: 10 is 4 x 4, 5 is 2 x 2, 0 is 1 x 1.
inline uint8_t TileRate(const Frame& f, int tx, int ty)
{
    const float kMaxError = 2.0f / 255.0f;
    float step = 0.0f;
    for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 8; ++x)
        {
            const int px = tx * 8 + x, py = ty * 8 + y;
            if (x + 1 < 8) step = std::max(step, std::fabs(f.At(px + 1, py) - f.At(px, py)));   // the neighbour to the right
            if (y + 1 < 8) step = std::max(step, std::fabs(f.At(px, py + 1) - f.At(px, py)));   // and the one below
        }
    if (step <= kMaxError / 1.5f) return (2u << 2) | 2u;
    if (step <= kMaxError / 0.5f) return (1u << 2) | 1u;
    return 0u;
}

} // namespace colleague
