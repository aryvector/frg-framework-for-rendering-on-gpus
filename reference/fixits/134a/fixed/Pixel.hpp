// A colleague's pixel of a path tracer, as Lesson 134's bounce loop makes it: each sample is one path, its steps what
// each of its rays found; the pixel is the average of what the paths bring back. A miss adds the throughput times the
// sky and ends the path; a hit adds the throughput times its emission, then multiplies the throughput by its albedo.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace colleague
{

using Rgb = std::array<float, 3>;

struct Step
{
    bool hit = false;
    Rgb emission{0.0f, 0.0f, 0.0f};
    Rgb albedo{0.0f, 0.0f, 0.0f};
};

using Path = std::vector<Step>;

// The average of what each path brings back, at most maxBounces + 1 steps of each.
inline Rgb PixelRadiance(const std::vector<Path>& samples, Rgb sky, uint32_t maxBounces)
{
    Rgb sum{0.0f, 0.0f, 0.0f};
    for (const Path& path : samples)
    {
        Rgb throughput{1.0f, 1.0f, 1.0f};                           // each path starts with all of the light
        Rgb radiance{0.0f, 0.0f, 0.0f};
        const size_t count = std::min<size_t>(path.size(), size_t(maxBounces) + 1u);
        for (size_t i = 0; i < count; ++i)
        {
            if (!path[i].hit)
            {
                for (int c = 0; c < 3; ++c) radiance[c] += throughput[c] * sky[c];
                break;
            }
            for (int c = 0; c < 3; ++c)
            {
                radiance[c] += throughput[c] * path[i].emission[c];
                throughput[c] *= path[i].albedo[c];
            }
        }
        for (int c = 0; c < 3; ++c) sum[c] += radiance[c];
    }
    for (int c = 0; c < 3; ++c) sum[c] /= float(samples.size());
    return sum;
}

} // namespace colleague
