#include "Pch.hpp"   // the standard library, for this module (frg/src/Rasterizer/Pch.hpp)
#include <Rasterizer/Rasterization.hpp>



namespace FRG::Rasterizer
{
//@@ step 13
SubpixelPosition SnapToSubpixel(float x, float y, uint32_t bits) noexcept
{
    const double scale = std::ldexp(1.0, static_cast<int>(bits));    // 2^bits steps a pixel
    // std::llrint rounds to the nearest whole number, and a value half-way to the even one (the default rounding mode).
    return SubpixelPosition{std::llrint(static_cast<double>(x) * scale), std::llrint(static_cast<double>(y) * scale)};
}

int64_t EdgeFunction(SubpixelPosition a, SubpixelPosition b, SubpixelPosition p) noexcept
{
    return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
}
//@@ end
//@@ step 14

namespace
{
// The triangle's vertices snapped to the grid and put in clockwise order on the screen; false if it has no area.
bool SnappedClockwise(const std::array<FramebufferPosition, 3>& triangle, uint32_t bits, std::array<SubpixelPosition, 3>& v) noexcept
{
    for (size_t i = 0; i < 3; ++i)
        v[i] = SnapToSubpixel(triangle[i].x, triangle[i].y, bits);
    const int64_t area = EdgeFunction(v[0], v[1], v[2]);           // twice the area, positive when clockwise
    if (area < 0)
        std::swap(v[1], v[2]);
    return area != 0;
}
} // namespace

SampleCoverage ClassifySample(const std::array<FramebufferPosition, 3>& triangle, float x, float y, uint32_t bits) noexcept
{
    std::array<SubpixelPosition, 3> v;
    if (!SnappedClockwise(triangle, bits, v))
        return SampleCoverage::Outside;
    const SubpixelPosition p = SnapToSubpixel(x, y, bits);
    bool onEdge = false;
    for (size_t i = 0; i < 3; ++i)
    {
        const int64_t e = EdgeFunction(v[i], v[(i + 1) % 3], p);
        if (e < 0)
            return SampleCoverage::Outside;
        if (e == 0)
            onEdge = true;
    }
    return onEdge ? SampleCoverage::OnEdge : SampleCoverage::Inside;
}
//@@ end
//@@ step 15

bool IsTopLeftEdge(SubpixelPosition from, SubpixelPosition to) noexcept
{
    const int64_t dx = to.x - from.x, dy = to.y - from.y;
    return dy < 0 || (dy == 0 && dx > 0);                         // runs up the screen, or level and to the right
}

bool TopLeftCovers(const std::array<FramebufferPosition, 3>& triangle, float x, float y, uint32_t bits) noexcept
{
    std::array<SubpixelPosition, 3> v;
    if (!SnappedClockwise(triangle, bits, v))
        return false;
    const SubpixelPosition p = SnapToSubpixel(x, y, bits);
    for (size_t i = 0; i < 3; ++i)
    {
        const int64_t e = EdgeFunction(v[i], v[(i + 1) % 3], p);
        if (e < 0 || (e == 0 && !IsTopLeftEdge(v[i], v[(i + 1) % 3])))
            return false;
    }
    return true;
}
//@@ end
//@@ step 16

std::span<const SampleLocation> StandardSampleLocations(VkSampleCountFlagBits samples) noexcept
{
    // The specification's table "Standard Sample Locations", sample 0 first.
    static constexpr SampleLocation k1[] = {{0.5f, 0.5f}};
    static constexpr SampleLocation k2[] = {{0.75f, 0.75f}, {0.25f, 0.25f}};
    static constexpr SampleLocation k4[] = {{0.375f, 0.125f}, {0.875f, 0.375f}, {0.125f, 0.625f}, {0.625f, 0.875f}};
    static constexpr SampleLocation k8[] = {{0.5625f, 0.3125f}, {0.4375f, 0.6875f}, {0.8125f, 0.5625f}, {0.3125f, 0.1875f},
                                            {0.1875f, 0.8125f}, {0.0625f, 0.4375f}, {0.6875f, 0.9375f}, {0.9375f, 0.0625f}};
    static constexpr SampleLocation k16[] = {{0.5625f, 0.5625f}, {0.4375f, 0.3125f}, {0.3125f, 0.625f}, {0.75f, 0.4375f},
                                             {0.1875f, 0.375f}, {0.625f, 0.8125f}, {0.8125f, 0.6875f}, {0.6875f, 0.1875f},
                                             {0.375f, 0.875f}, {0.5f, 0.0625f}, {0.25f, 0.125f}, {0.125f, 0.75f},
                                             {0.0f, 0.5f}, {0.9375f, 0.25f}, {0.875f, 0.9375f}, {0.0625f, 0.0f}};
    switch (samples)
    {
    case VK_SAMPLE_COUNT_1_BIT: return k1;
    case VK_SAMPLE_COUNT_2_BIT: return k2;
    case VK_SAMPLE_COUNT_4_BIT: return k4;
    case VK_SAMPLE_COUNT_8_BIT: return k8;
    case VK_SAMPLE_COUNT_16_BIT: return k16;
    default: return {};                                             // 32 and 64 have none; anything else is not a count
    }
}
//@@ end
//@@ step 17

std::optional<DepthSlope> DepthSlopeOf(const std::array<FramebufferPosition, 3>& triangle) noexcept
{
    // The edges from vertex 0, in double: z = z0 + a dx + b dy at both other vertices, solved for a and b.
    const FramebufferPosition& p0 = triangle[0];
    const double x1 = double(triangle[1].x) - p0.x, y1 = double(triangle[1].y) - p0.y, z1 = double(triangle[1].z) - p0.z;
    const double x2 = double(triangle[2].x) - p0.x, y2 = double(triangle[2].y) - p0.y, z2 = double(triangle[2].z) - p0.z;
    const double det = x1 * y2 - x2 * y1;
    if (det == 0.0)
        return std::nullopt;
    return DepthSlope{static_cast<float>((z1 * y2 - z2 * y1) / det), static_cast<float>((x1 * z2 - x2 * z1) / det)};
}

float MaxDepthSlope(const DepthSlope& slope, bool approximate) noexcept
{
    if (approximate)
        return std::max(std::fabs(slope.dzdx), std::fabs(slope.dzdy));
    return static_cast<float>(std::sqrt(double(slope.dzdx) * slope.dzdx + double(slope.dzdy) * slope.dzdy));
}
//@@ end
//@@ step 18

float MinimumResolvableDifference(VkFormat format, float maxDepth) noexcept
{
    switch (format)
    {
    case VK_FORMAT_D16_UNORM:
    case VK_FORMAT_D16_UNORM_S8_UINT:
        return std::ldexp(1.0f, -16);
    case VK_FORMAT_X8_D24_UNORM_PACK32:
    case VK_FORMAT_D24_UNORM_S8_UINT:
        return std::ldexp(1.0f, -24);
    case VK_FORMAT_D32_SFLOAT:
    case VK_FORMAT_D32_SFLOAT_S8_UINT:
        if (!std::isnormal(maxDepth))                               // 0, or too small to have an exponent of its own
            return 0.0f;
        return std::ldexp(1.0f, std::ilogb(maxDepth) - 23);       // 23 bits of mantissa
    default:
        return 0.0f;
    }
}

float DepthBias(float maxSlope, float r, float constantFactor, float slopeFactor, float clamp) noexcept
{
    const float bias = maxSlope * slopeFactor + r * constantFactor;
    if (clamp > 0.0f)
        return std::min(bias, clamp);
    if (clamp < 0.0f)
        return std::max(bias, clamp);
    return bias;                                                    // 0 or NaN: not clamped
}
//@@ end

} // namespace FRG::Rasterizer
