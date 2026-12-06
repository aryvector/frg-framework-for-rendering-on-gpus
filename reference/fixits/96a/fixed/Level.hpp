// A colleague's mip level, "the one the sampler picks, worked out on the CPU, to choose which levels to stream in": from
// the two rates of change of a texture coordinate, one pixel right and one pixel down, and the texture's size in texels.
// Their streamer leaves the far floor's coarse levels out, as never needed.
#pragma once

#include <algorithm>
#include <cmath>

namespace colleague
{

struct Rate { float u, v; };   // the change of the coordinate, 0 to 1 across the texture, over one pixel

inline float Level(Rate ddx, Rate ddy, float size, float levels)
{
    const float alongX = std::sqrt(ddx.u * ddx.u + ddx.v * ddx.v) * size;   // texels a pixel, to the right
    const float alongY = std::sqrt(ddy.u * ddy.u + ddy.v * ddy.v) * size;   // and down
    const float texels = std::max(alongX, alongY);                          // the larger of the two, as the sampler takes
    return std::clamp(std::log2(std::max(texels, 1e-6f)), 0.0f, levels - 1.0f);
}

} // namespace colleague
