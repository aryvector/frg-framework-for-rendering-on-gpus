// A colleague's unguided a-trous pass, as Lesson 151's ATrousIteration makes it without guides: a 5 x 5 B3-spline kernel,
// its taps `step` pixels apart, taps outside the image skipped.
#pragma once

#include <cstdint>
#include <vector>

namespace colleague
{

inline void Blur(const std::vector<float>& in, std::vector<float>& out, int width, int height, int step)
{
    const float taps[5] = {1.0f / 16.0f, 1.0f / 4.0f, 3.0f / 8.0f, 1.0f / 4.0f, 1.0f / 16.0f};
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
        {
            float sum = 0.0f, weights = 0.0f;
            for (int dy = -2; dy <= 2; ++dy)
                for (int dx = -2; dx <= 2; ++dx)
                {
                    const int qx = x + dx * step, qy = y + dy * step;
                    if (qx < 0 || qy < 0 || qx >= width || qy >= height) continue;   // outside: skipped
                    const float weight = taps[dx + 2] * taps[dy + 2];
                    sum += weight * in[size_t(qy) * width + qx];
                    weights += weight;
                }
            out[size_t(y) * width + x] = sum / weights;   // the weights actually used: near a border, less than 1
        }
}

} // namespace colleague
