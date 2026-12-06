#include "Pch.hpp"   // the standard library, for this module (frg/src/Rasterizer/Pch.hpp)
#include <Rasterizer/LinesAndPoints.hpp>



namespace FRG::Rasterizer
{
//@@ step 12
PointCoverage PointCovers(float x, float y, float pointX, float pointY, float size) noexcept
{
    const float dx = std::fabs(x - pointX);
    const float dy = std::fabs(y - pointY);
    const float half = size * 0.5f;
    if (dx > half || dy > half)
        return PointCoverage::Outside;
    if (dx == half || dy == half)                               // on the square's boundary: the GPU's choice
        return PointCoverage::OnEdge;
    return PointCoverage::Inside;
}

PointCoordinate PointCoord(float x, float y, float pointX, float pointY, float size) noexcept
{
    return PointCoordinate{0.5f + (x - pointX) / size, 0.5f + (y - pointY) / size};
}
//@@ end

//@@ step 13
namespace
{
// The whole number nearest num / den (den > 0), rounding a tie down, and whether it was a tie: num / den exactly halfway
// between two whole numbers. In integers, so a tie is found exactly; a float would round it one way or the other.
int64_t Nearest(int64_t num, int64_t den, bool& tie)
{
    int64_t q = num / den;
    int64_t r = num % den;
    if (r < 0)                                                  // C++ rounds toward 0: make it floor, r in [0, den)
    {
        q -= 1;
        r += den;
    }
    tie = 2 * r == den;
    return 2 * r > den ? q + 1 : q;
}
} // namespace

std::vector<Pixel> BresenhamLine(Pixel from, Pixel to)
{
    std::vector<Pixel> line;
    const int64_t dx = int64_t(to.x) - from.x;
    const int64_t dy = int64_t(to.y) - from.y;
    const bool xMajor = std::llabs(dy) <= std::llabs(dx);       // slope in [-1, 1]: one pixel a column
    const int64_t steps = xMajor ? std::llabs(dx) : std::llabs(dy);
    for (int64_t k = 0; k < steps; ++k)                         // `to` itself left out: k stops one short
    {
        bool tie = false;
        if (xMajor)
        {
            const int64_t x = from.x + (dx > 0 ? k : -k);
            // y = from.y + (x - from.x) * dy / dx, as a fraction with a positive denominator
            const int64_t sign = dx > 0 ? 1 : -1;
            int64_t y = Nearest(sign * (int64_t(from.y) * dx + (x - from.x) * dy), sign * dx, tie);
            if (tie && dx * dy > 0)                             // a positive slope: the larger y
                y += 1;
            line.push_back(Pixel{int32_t(x), int32_t(y)});
        }
        else
        {
            const int64_t y = from.y + (dy > 0 ? k : -k);
            const int64_t sign = dy > 0 ? 1 : -1;
            const int64_t x = Nearest(sign * (int64_t(from.x) * dy + (y - from.y) * dx), sign * dy, tie);   // a tie: the smaller x
            line.push_back(Pixel{int32_t(x), int32_t(y)});
        }
    }
    return line;
}
//@@ end

//@@ step 14
std::vector<std::string> CheckBresenhamLine(Pixel from, Pixel to, std::span<const Pixel> drawn)
{
    std::vector<std::string> problems;
    const std::vector<Pixel> rule = BresenhamLine(from, to);
    const bool xMajor = std::llabs(int64_t(to.y) - from.y) <= std::llabs(int64_t(to.x) - from.x);
    const auto major = [&](const Pixel& p) { return xMajor ? p.x : p.y; };

    const int64_t difference = int64_t(drawn.size()) - int64_t(rule.size());
    if (difference > 1 || difference < -1)
        problems.push_back(std::to_string(drawn.size()) + " pixels, where the diamond-exit rule makes " +
                           std::to_string(rule.size()) + ": more than one apart");
    for (size_t i = 0; i < drawn.size(); ++i)
        for (size_t j = 0; j < i; ++j)
            if (major(drawn[i]) == major(drawn[j]))
                problems.push_back(std::string("two pixels in ") + (xMajor ? "column " : "row ") +
                                   std::to_string(major(drawn[i])));
    for (const Pixel& p : drawn)
    {
        const bool near = std::any_of(rule.begin(), rule.end(), [&](const Pixel& r) {
            return std::llabs(int64_t(r.x) - p.x) <= 1 && std::llabs(int64_t(r.y) - p.y) <= 1; });
        if (!near)
            problems.push_back("pixel (" + std::to_string(p.x) + ", " + std::to_string(p.y) +
                               ") is more than one unit from every pixel of the diamond-exit rule's line");
    }
    return problems;
}
//@@ end

//@@ step 15
uint32_t BresenhamWidth(float lineWidth, float rangeMin, float rangeMax) noexcept
{
    const float w = std::clamp(std::round(lineWidth), std::round(rangeMin), std::round(rangeMax));
    return w < 1.0f ? 1u : static_cast<uint32_t>(w);
}

bool StippleKeeps(uint16_t pattern, uint32_t factor, uint32_t counter) noexcept
{
    if (factor < 1u || factor > 256u)                           // Vulkan allows 1 to 256; 0 would divide by 0
        return false;
    const uint32_t bit = (counter / factor) % 16u;              // bit 0 is the least significant
    return ((pattern >> bit) & 1u) != 0u;
}
//@@ end
} // namespace FRG::Rasterizer
