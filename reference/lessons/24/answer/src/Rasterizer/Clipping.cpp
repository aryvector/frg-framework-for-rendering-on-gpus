#include "Pch.hpp"   // the standard library, for this module (frg/src/Rasterizer/Pch.hpp)
#include <Rasterizer/Clipping.hpp>



namespace FRG::Rasterizer
{
//@@ step 11
uint32_t OutsidePlanes(const ClipPosition& p, bool depthClip) noexcept
{
    uint32_t outside = 0u;
    if (p.x < -p.w) outside |= ClipPlane::MinusX;
    if (p.x > p.w)  outside |= ClipPlane::PlusX;
    if (p.y < -p.w) outside |= ClipPlane::MinusY;
    if (p.y > p.w)  outside |= ClipPlane::PlusY;
    if (depthClip)                                              // depth clamp on: no near or far plane
    {
        if (p.z < 0.0f) outside |= ClipPlane::Near;
        if (p.z > p.w)  outside |= ClipPlane::Far;
    }
    return outside;
}

float ClampDepth(float depth, const VkViewport& viewport) noexcept
{
    const float low = std::min(viewport.minDepth, viewport.maxDepth);    // the range may run either way
    const float high = std::max(viewport.minDepth, viewport.maxDepth);
    return std::clamp(depth, low, high);
}
//@@ end

//@@ step 12
FramebufferPosition ToFramebuffer(const ClipPosition& p, const VkViewport& viewport) noexcept
{
    const float xd = p.x / p.w, yd = p.y / p.w, zd = p.z / p.w;        // normalised device coordinates
    return FramebufferPosition{viewport.width * 0.5f * xd + viewport.x + viewport.width * 0.5f,
                               viewport.height * 0.5f * yd + viewport.y + viewport.height * 0.5f,
                               (viewport.maxDepth - viewport.minDepth) * zd + viewport.minDepth};
}

VkViewport FlippedViewport(float width, float height, float minDepth, float maxDepth) noexcept
{
    return VkViewport{0.0f, height, width, -height, minDepth, maxDepth};
}
//@@ end

//@@ step 13
namespace
{
// The signed distance of p from one plane of the view volume: 0 or more is inside it.
float Distance(const ClipPosition& p, int plane) noexcept
{
    switch (plane)
    {
    case 0: return p.w + p.x;                                   // -w <= x
    case 1: return p.w - p.x;                                   //  x <= w
    case 2: return p.w + p.y;
    case 3: return p.w - p.y;
    case 4: return p.z;                                         //  0 <= z
    default: return p.w - p.z;                                  //  z <= w
    }
}
} // namespace

std::vector<ClipPosition> ClipPolygon(std::span<const ClipPosition> polygon, bool depthClip)
{
    std::vector<ClipPosition> in(polygon.begin(), polygon.end());
    const int planes = depthClip ? 6 : 4;
    for (int plane = 0; plane < planes && !in.empty(); ++plane)
    {
        std::vector<ClipPosition> out;
        for (size_t i = 0; i < in.size(); ++i)
        {
            const ClipPosition& a = in[i];
            const ClipPosition& b = in[(i + 1) % in.size()];        // the edge from a to the next vertex, the last to the first
            const float da = Distance(a, plane), db = Distance(b, plane);
            if (da >= 0.0f)
                out.push_back(a);
            if ((da > 0.0f && db < 0.0f) || (da < 0.0f && db > 0.0f))   // the edge crosses the plane: a new vertex on it
            {
                const float t = da / (da - db);
                out.push_back(ClipPosition{a.x + t * (b.x - a.x), a.y + t * (b.y - a.y), a.z + t * (b.z - a.z), a.w + t * (b.w - a.w)});
            }
        }
        in = std::move(out);
    }
    return in;
}
//@@ end

//@@ step 14
std::vector<std::string> ViewportProblems(const VkViewport& v, const VkPhysicalDeviceLimits& limits)
{
    std::vector<std::string> problems;
    const float maxW = static_cast<float>(limits.maxViewportDimensions[0]);
    const float maxH = static_cast<float>(limits.maxViewportDimensions[1]);
    const float lo = limits.viewportBoundsRange[0], hi = limits.viewportBoundsRange[1];
    if (!(v.width > 0.0f)) problems.push_back("the width must be more than 0 (VUID-VkViewport-width-01770)");
    if (v.width > maxW) problems.push_back("the width is more than maxViewportDimensions[0] (VUID-VkViewport-width-01771)");
    if (std::fabs(v.height) > maxH) problems.push_back("the height is more than maxViewportDimensions[1] (VUID-VkViewport-height-01773)");
    if (v.x < lo) problems.push_back("x is below viewportBoundsRange[0] (VUID-VkViewport-x-01774)");
    if (v.x + v.width > hi) problems.push_back("x + width is above viewportBoundsRange[1] (VUID-VkViewport-x-01232)");
    if (v.y < lo) problems.push_back("y is below viewportBoundsRange[0] (VUID-VkViewport-y-01775)");
    if (v.y > hi) problems.push_back("y is above viewportBoundsRange[1] (VUID-VkViewport-y-01776)");
    if (v.y + v.height < lo) problems.push_back("y + height is below viewportBoundsRange[0] (VUID-VkViewport-y-01777)");
    if (v.y + v.height > hi) problems.push_back("y + height is above viewportBoundsRange[1] (VUID-VkViewport-y-01233)");
    if (v.minDepth < 0.0f || v.minDepth > 1.0f) problems.push_back("minDepth is outside 0 to 1 (VUID-VkViewport-minDepth-01234)");
    if (v.maxDepth < 0.0f || v.maxDepth > 1.0f) problems.push_back("maxDepth is outside 0 to 1 (VUID-VkViewport-maxDepth-01235)");
    return problems;
}
//@@ end
} // namespace FRG::Rasterizer
