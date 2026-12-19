// Lesson 148: the traces behind the page. The answer is two apps, so these traces call the reference engine
// (PathTracing::Reservoir and the rest) and work the two shaders' arithmetic on the CPU, as carousel.comp and
// neighbours.comp work it; the mistakes are measured by appvariants.py (renders/appvariants.out), not by WRONG.
#include <Common/Maths.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <PathTracing/LowDiscrepancy.hpp>
#include <PathTracing/Random.hpp>
#include <PathTracing/Reservoir.hpp>
#include <Pipelines/Compute.hpp>
#include <RayTracing/ShadowRays.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numeric>
#include <set>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static bool Near3(glm::vec3 v, double x, double y, double z, double tol = 0.0006)
{
    return Near(v.x, x, tol) && Near(v.y, y, tol) && Near(v.z, z, tol);
}
// A value of 0 to 1 as the byte an rgba8 image stores: the float product, rounded to nearest, a half to the even byte
// (0.7f x 255 is 178.5 as a float and is stored as 178; every value the runs measured agrees: CHECKed in byhand_bytes).
static long Byte(float of1) { return std::lrint(std::nearbyint(std::clamp(of1, 0.f, 1.f) * 255.0f)); }
// A colour as a region check reads it back: the mean of its three bytes over 255.
static double Seen(glm::vec3 c) { return double(Byte(c.x) + Byte(c.y) + Byte(c.z)) / 765.0; }

static float Fract(float x) { return x - std::floor(x); }
// The READMEs' colour of a hue: clamp((|6h - 3| - 1, 2 - |6h - 2|, 2 - |6h - 4|), 0, 1).
static glm::vec3 Hue(float h)
{
    return glm::clamp(glm::vec3(std::abs(6.f * h - 3.f) - 1.f, 2.f - std::abs(6.f * h - 2.f), 2.f - std::abs(6.f * h - 4.f)),
                      0.f, 1.f);
}
struct Light
{
    glm::vec3 position;
    float     brightness;
    glm::vec3 intensity;
    float     padding{0.f};
};
static glm::vec3 Offset3(glm::vec3 p, glm::vec3 n)   // Lesson 129's OffsetRayOrigin, on glm vectors
{
    const RayTracing::Vec3 o = RayTracing::OffsetRayOrigin({p.x, p.y, p.z}, {n.x, n.y, n.z});
    return {o[0], o[1], o[2]};
}
static PathTracing::Reservoir FromStored(const PathTracing::GpuReservoir& g)   // a stored reservoir: its target left behind
{
    return {g.sample, 0.f, g.weightSum, g.count, g.contributionWeight};
}

// ================================================================ App A, as Carousel.cpp and carousel.comp work it
static Light MakeLight(uint32_t i)   // Carousel.cpp's MakeLight
{
    const float n      = static_cast<float>(i);
    const float radius = 3.0f * std::sqrt((n + 0.5f) / 1024.f);
    const float angle  = 2.39996323f * n;
    const float height = 1.0f + 0.6f * (n * 0.7548777f - std::floor(n * 0.7548777f));
    const float hue    = angle / glm::two_pi<float>() - std::floor(angle / glm::two_pi<float>());
    const glm::vec3 intensity = 0.035f * Hue(hue);
    return {{radius * std::cos(angle), height, radius * std::sin(angle)}, (intensity.r + intensity.g + intensity.b) / 3.0f,
            intensity};
}
static const glm::vec4 kBalls[4] = {
    {-1.3f, 0.45f, 0.3f, 0.45f}, {1.2f, 0.35f, -0.5f, 0.35f}, {0.2f, 0.3f, 1.4f, 0.3f}, {-0.1f, 0.4f, -1.5f, 0.4f}};
static glm::vec3 Eye(uint32_t frame)
{
    const float angle = glm::radians(static_cast<float>(std::min<uint64_t>(frame, 6u)) * 3.0f);
    return {4.6f * std::sin(angle), 3.2f, 4.6f * std::cos(angle)};
}
static glm::mat4 ViewProjection(uint32_t frame)
{
    return Common::Perspective(glm::radians(60.0f), 1.0f, 0.1f, 100.0f) * Common::LookAt(Eye(frame), glm::vec3(0.0f));
}
// What a pixel of the view sees: what = -1 nothing, 0 the floor, i ball i. The floor is the square |x|, |z| <= 6 at
// y = 0 and the balls are spheres, met by formula (the app's balls are meshes of 48 by 24: the same but at their rims).
struct Surface
{
    int       what{-1};
    float     t{100.f};
    glm::vec3 p{}, n{}, albedo{}, origin{};
};
static Surface See(uint32_t frame, int x, int y)
{
    const glm::vec3 eye = Eye(frame);
    const glm::vec2 ndc = (glm::vec2{float(x), float(y)} + 0.5f) / 256.f * 2.f - 1.f;
    const glm::vec4 far = glm::inverse(ViewProjection(frame)) * glm::vec4{ndc, 1.f, 1.f};
    const glm::vec3 d   = glm::normalize(glm::vec3(far) / far.w - eye);
    Surface s;
    if (d.y < 0.f)
    {
        const float     t = -eye.y / d.y;
        const glm::vec3 q = eye + t * d;
        if (t < s.t && std::fabs(q.x) <= 6.f && std::fabs(q.z) <= 6.f)
        {
            s.what = 0;
            s.t    = t;
        }
    }
    for (int i = 0; i < 4; ++i)
    {
        const glm::vec3 oc = eye - glm::vec3(kBalls[i]);
        const float     b = glm::dot(oc, d), disc = b * b - (glm::dot(oc, oc) - kBalls[i].w * kBalls[i].w);
        if (disc >= 0.f && -b - std::sqrt(disc) > 0.f && -b - std::sqrt(disc) < s.t)
        {
            s.what = i + 1;
            s.t    = -b - std::sqrt(disc);
        }
    }
    if (s.what < 0)
        return s;
    s.p      = eye + s.t * d;
    s.n      = s.what == 0 ? glm::vec3{0.f, 1.f, 0.f} : glm::normalize(s.p - glm::vec3(kBalls[s.what - 1]));
    s.albedo = s.what == 0 ? glm::vec3{0.5f} : glm::vec3{0.8f};
    s.origin = Offset3(s.p, s.n);
    return s;
}
static float Target(const Surface& s, uint32_t k)   // carousel.comp's Target
{
    const glm::vec3 toLight = MakeLight(k).position - s.origin;
    const float     d2 = glm::dot(toLight, toLight);
    return MakeLight(k).brightness * std::max(glm::dot(s.n, toLight) / std::sqrt(d2), 0.f) / d2;
}
static float Depth(uint32_t frame, const Surface& s) { return (ViewProjection(frame) * glm::vec4{s.p, 1.f}).w; }
// The 8 fresh candidates of a pixel in a frame, drawn from rng as the shader draws them.
static PathTracing::Reservoir Fresh(const Surface& s, PathTracing::Rng& rng)
{
    PathTracing::Reservoir fresh{};
    for (uint32_t m = 0u; m < 8u; ++m)
    {
        const uint32_t k = std::min(uint32_t(PathTracing::NextFloat(rng) * 1024.f), 1023u);
        const float    target = Target(s, k);
        const float    u = PathTracing::NextFloat(rng);
        PathTracing::UpdateReservoir(fresh, k, target * 1024.f, target, u);
    }
    PathTracing::FinalizeReservoir(fresh);
    return fresh;
}
// Last frame's pixel of the point p, by last frame's matrix.
static glm::ivec2 LastPixel(uint32_t frame, glm::vec3 p, float* w = nullptr)
{
    const glm::vec4 last = ViewProjection(frame - 1u) * glm::vec4{p, 1.f};
    if (w)
        *w = last.w;
    return glm::ivec2(glm::floor((glm::vec2(last) / last.w * 0.5f + 0.5f) * 256.f));
}
// What frame `frame` stores at pixel (x, y), as carousel.comp's main works it; reproject = false is Step 12's form (last
// frame's reservoir at the same pixel, no test), true is Step 13's. cap = false leaves the cap out; why, if given, says
// why the history was not taken in this frame: 0 taken, 1 frame 0, 2 off screen, 3 the depth test.
struct StoredA
{
    PathTracing::GpuReservoir r{};
    float                     depth{0.f};
};
static StoredA StoredAt(uint32_t frame, int x, int y, bool reproject, int* why = nullptr, bool cap = true)
{
    const Surface s = See(frame, x, y);
    if (why)
        *why = 0;
    if (s.what < 0)
        return {};
    PathTracing::Rng rng = PathTracing::PixelRng(uint32_t(x), uint32_t(y), 256u, frame + 65536u * 148u);
    const PathTracing::Reservoir fresh = Fresh(s, rng);
    PathTracing::Reservoir merged{};
    PathTracing::CombineReservoirs(merged, fresh, fresh.targetPdf, PathTracing::NextFloat(rng));
    const float u = PathTracing::NextFloat(rng);
    float       w = 0.f;
    const glm::ivec2 from = reproject && frame > 0u ? LastPixel(frame, s.p, &w) : glm::ivec2{x, y};
    bool take = frame > 0u;
    if (why && !take)
        *why = 1;
    if (take && reproject && (from.x < 0 || from.y < 0 || from.x >= 256 || from.y >= 256))
    {
        take = false;
        if (why)
            *why = 2;
    }
    if (take)
    {
        const StoredA last = StoredAt(frame - 1u, from.x, from.y, reproject, nullptr, cap);
        if (reproject && !(std::abs(last.depth - w) <= 0.01f * w))
        {
            if (why)
                *why = 3;
        }
        else
        {
            PathTracing::Reservoir history = FromStored(last.r);
            if (cap)
                history.count = std::min(history.count, 20u * 8u);
            PathTracing::CombineReservoirs(merged, history, Target(s, history.sample), u);
        }
    }
    PathTracing::FinalizeReservoir(merged);
    return {PathTracing::ToGpu(merged), Depth(frame, s)};
}
// The count alone (it does not depend on the random numbers): frames of history lost show as a lower count.
static uint32_t Count(uint32_t frame, int x, int y, bool reproject)
{
    const Surface s = See(frame, x, y);
    if (s.what < 0)
        return 0u;
    if (frame == 0u)
        return 8u;
    float w = 0.f;
    const glm::ivec2 from = reproject ? LastPixel(frame, s.p, &w) : glm::ivec2{x, y};
    if (from.x < 0 || from.y < 0 || from.x >= 256 || from.y >= 256)
        return 8u;
    const Surface there = See(frame - 1u, from.x, from.y);
    const float   depth = there.what < 0 ? 0.f : Depth(frame - 1u, there);
    if (reproject && !(std::abs(depth - w) <= 0.01f * w))
        return 8u;
    return 8u + std::min(Count(frame - 1u, from.x, from.y, reproject), 160u);
}
// The history panel's colour of a count, carousel.comp's ramp.
static glm::vec3 Ramp(uint32_t count)
{
    const glm::vec3 kNoHistory{0.05f, 0.1f, 0.4f}, kHalfHistory{0.7f, 0.15f, 0.55f}, kFullHistory{1.0f, 0.85f, 0.35f};
    const float full = std::clamp(float(count) / float(20u * 8u), 0.f, 1.f);
    return full < 0.5f ? glm::mix(kNoHistory, kHalfHistory, 2.f * full) : glm::mix(kHalfHistory, kFullHistory, 2.f * full - 1.f);
}

// ================================================================ App B, as Neighbours.cpp and neighbours.comp work it
static const glm::vec4 kBlocks[3] = {{-0.9f, -0.7f, 0.9f, 0.6f}, {0.8f, 0.2f, 0.6f, 1.0f}, {-0.3f, 1.0f, 1.0f, 0.5f}};
static Light MakeLamp(uint32_t i)   // Neighbours.cpp's MakeLamp
{
    const float n = static_cast<float>(i);
    const float x = -1.75f + 0.5f * static_cast<float>(i % 8u) + 0.3f * (Fract(0.618034f * n) - 0.5f);
    const float z = -1.75f + 0.5f * static_cast<float>(i / 8u) + 0.3f * (Fract(0.7548777f * n) - 0.5f);
    float height = 0.15f + 0.5f * Fract(0.5698403f * n);
    for (const glm::vec4& b : kBlocks)
        if (std::abs(x - b.x) < 0.5f * b.z + 0.05f && std::abs(z - b.y) < 0.5f * b.w + 0.05f)
            height += 0.6f;
    const glm::vec3 intensity = 0.15f * Hue(Fract(0.381966f * n));
    return {{x, height, z}, (intensity.r + intensity.g + intensity.b) / 3.0f, intensity};
}
static glm::vec3 PointAt(glm::ivec2 pixel, float height)   // neighbours.comp's, the view 256 wide
{
    const glm::vec2 xz = ((glm::vec2(pixel) + 0.5f) / 256.f * 2.f - 1.f) * 2.f;
    return {xz.x, height, xz.y};
}
// What pass 0's ray straight down finds: a block's top, 0.5, or the floor, 0.
static float Height(glm::ivec2 pixel)
{
    const glm::vec3 p = PointAt(pixel, 0.f);
    for (const glm::vec4& b : kBlocks)
        if (std::abs(p.x - b.x) <= 0.5f * b.z && std::abs(p.z - b.y) <= 0.5f * b.w)
            return 0.5f;
    return 0.f;
}
static float Target(glm::vec3 p, uint32_t k)   // neighbours.comp's Target
{
    const glm::vec3 toLamp = MakeLamp(k).position - p;
    const float     d2 = glm::dot(toLamp, toLamp);
    return MakeLamp(k).brightness * std::max(toLamp.y / std::sqrt(d2), 0.f) / d2;
}
// Pass 0 at a pixel in the frame the checks read, frame 1: its 8 fresh candidates, as stored.
static PathTracing::GpuReservoir StoredFresh(glm::ivec2 pixel)
{
    const glm::vec3 p = PointAt(pixel, Height(pixel));
    PathTracing::Rng rng = PathTracing::PixelRng(uint32_t(pixel.x), uint32_t(pixel.y), 256u, 2u * 1u + 65536u * 148u);
    PathTracing::Reservoir r{};
    for (uint32_t m = 0u; m < 8u; ++m)
    {
        const uint32_t k = std::min(uint32_t(PathTracing::NextFloat(rng) * 64.f), 63u);
        const float    target = Target(p, k);
        const float    u = PathTracing::NextFloat(rng);
        PathTracing::UpdateReservoir(r, k, target * 64.f, target, u);
    }
    PathTracing::FinalizeReservoir(r);
    return PathTracing::ToGpu(r);
}
static PathTracing::Rng ReuseStream(glm::ivec2 px)   // pass 1's stream in frame 1
{
    return PathTracing::PixelRng(uint32_t(px.x), uint32_t(px.y), 256u, 2u * 1u + 1u + 65536u * 148u);
}
static glm::ivec2 Offset(glm::vec2 u) { return glm::ivec2(glm::floor(u * 32.f)) - 16; }
static glm::ivec2 RandomOffset(PathTracing::Rng& rng)
{
    const float x = PathTracing::NextFloat(rng);
    return Offset({x, PathTracing::NextFloat(rng)});
}
static glm::ivec2 SobolOffset(uint32_t k, uint32_t seedX, uint32_t seedY)
{
    return Offset({PathTracing::ToUnitFloat(PathTracing::OwenScramble(PathTracing::SobolDimension0(k), seedX)),
                   PathTracing::ToUnitFloat(PathTracing::OwenScramble(PathTracing::SobolDimension1(k), seedY))});
}
static bool Accept(glm::ivec2 p, glm::ivec2 q, float height, bool sameSurface = true)
{
    if (q.x < 0 || q.y < 0 || q.x >= 256 || q.y >= 256 || q == p)
        return false;
    return !sameSurface || std::abs(Height(q) - height) <= 0.05f;
}
// Pass 1 at a pixel, as neighbours.comp's Reuse works it.
struct Reused
{
    std::array<glm::ivec2, 16> random{}, sobol{};
    PathTracing::Reservoir     byRandom{}, bySobol{};
    uint32_t                   takenRandom{0u}, takenSobol{0u};
};
static Reused Reuse(glm::ivec2 pixel, bool combine = true, bool sameSurface = true)
{
    Reused out;
    const float     height = Height(pixel);
    const glm::vec3 p = PointAt(pixel, height);
    PathTracing::Rng rng = ReuseStream(pixel);
    for (auto& o : out.random)
        o = RandomOffset(rng);
    const uint32_t seedX = PathTracing::PcgHash(ReuseStream(pixel).state), seedY = PathTracing::PcgHash(seedX);
    for (uint32_t k = 0u; k < 16u; ++k)
        out.sobol[k] = SobolOffset(k, seedX, seedY);
    if (combine)
    {
        const PathTracing::Reservoir own = FromStored(StoredFresh(pixel));
        PathTracing::CombineReservoirs(out.byRandom, own, Target(p, own.sample), PathTracing::NextFloat(rng));
        PathTracing::CombineReservoirs(out.bySobol, own, Target(p, own.sample), PathTracing::NextFloat(rng));
    }
    for (int which = 0; which < 2; ++which)
        for (uint32_t k = 0u; k < 16u; ++k)
        {
            const glm::ivec2 q = pixel + (which == 0 ? out.random[k] : out.sobol[k]);
            const float      u = combine ? PathTracing::NextFloat(rng) : 0.f;
            if (!Accept(pixel, q, height, sameSurface))
                continue;
            ++(which == 0 ? out.takenRandom : out.takenSobol);
            if (combine)
            {
                const PathTracing::Reservoir other = FromStored(StoredFresh(q));
                PathTracing::CombineReservoirs(which == 0 ? out.byRandom : out.bySobol, other, Target(p, other.sample), u);
            }
        }
    PathTracing::FinalizeReservoir(out.byRandom);
    PathTracing::FinalizeReservoir(out.bySobol);
    return out;
}
// How many of the 16 squares of 8 by 8 offsets hold none, one, two or more of 16 offsets.
static std::array<int, 3> Squares(const std::array<glm::ivec2, 16>& offsets)
{
    int in[4][4] = {};
    for (const glm::ivec2& o : offsets)
        ++in[(o.y + 16) / 8][(o.x + 16) / 8];
    std::array<int, 3> n{};
    for (const auto& row : in)
        for (int c : row)
            ++n[std::min(c, 2)];
    return n;
}
// neighbours.comp's PatternCell: the colour of pixel `at` of a poster cell of 128 by 128, for 16 offsets.
static glm::vec3 PatternCell(glm::ivec2 at, const std::array<glm::ivec2, 16>& offsets)
{
    const glm::vec3 kNone{0.3f, 0.06f, 0.06f}, kOne{0.15f, 0.45f, 0.2f}, kMany{0.85f, 0.45f, 0.1f};
    const glm::ivec2 slot = at / 4, square = slot / 8;
    uint32_t inSquare = 0u;
    bool     dot = false;
    for (const glm::ivec2& o : offsets)
    {
        const glm::ivec2 s = o + 16;
        inSquare += s / 8 == square ? 1u : 0u;
        dot = dot || (s == slot && at.x % 4 >= 1 && at.y % 4 >= 1 && at.x % 4 < 3 && at.y % 4 < 3);
    }
    return dot ? glm::vec3{1.f} : inSquare == 0u ? kNone : inSquare == 1u ? kOne : kMany;
}
// A poster cell as a check reads it: the mean over its 128 by 128 pixels.
static double CellSeen(const std::array<glm::ivec2, 16>& offsets)
{
    double sum = 0.0;
    for (int y = 0; y < 128; ++y)
        for (int x = 0; x < 128; ++x)
            sum += Seen(PatternCell({x, y}, offsets));
    return sum / 16384.0;
}
// The bottom left cell: a white dot at every slot some of the 16 pixels' Sobol offsets fall on; `slots` gets how many.
static double DotsSeen(bool scrambled, int* slots = nullptr)
{
    std::set<std::pair<int, int>> on;
    for (uint32_t e = 0u; e < 16u; ++e)
    {
        const glm::ivec2 px{32 + 64 * int(e % 4u), 32 + 64 * int(e / 4u)};
        const uint32_t   seedX = PathTracing::PcgHash(ReuseStream(px).state), seedY = PathTracing::PcgHash(seedX);
        for (uint32_t k = 0u; k < 16u; ++k)
        {
            const glm::ivec2 s = (scrambled ? SobolOffset(k, seedX, seedY)
                                            : Offset({PathTracing::ToUnitFloat(PathTracing::SobolDimension0(k)),
                                                      PathTracing::ToUnitFloat(PathTracing::SobolDimension1(k))})) + 16;
            on.insert({s.x, s.y});
        }
    }
    if (slots)
        *slots = int(on.size());
    const double background = Seen(glm::vec3{0.08f, 0.08f, 0.1f});
    return background + double(on.size()) * 4.0 * (1.0 - background) / 16384.0;
}
// A bar of 112 by 24 pixels as a check reads it, for a share of the neighbours taken.
static int Lit(double share)
{
    int lit = 0;
    for (int x = 0; x < 112; ++x)
        lit += float(x) < float(share) * 112.0f ? 1 : 0;
    return lit;
}
static double BarSeen(int lit, glm::vec3 colour) { return (lit * Seen(colour) + (112 - lit) * Seen(glm::vec3{0.2f})) / 112.0; }

// ================================================================ the page's traces
TRACE(step1)
{
    PathTracing::Reservoir mine{7u, 0.5f, 4.0f, 8u, 1.0f};     // light 7, target 0.5, sum 4, 8 candidates: W = 4 / (8 x 0.5) = 1
    PathTracing::Reservoir other{3u, 0.f, 6.0f, 8u, 3.0f};     // another reservoir: light 3, 8 candidates, W 3
    PathTracing::CombineReservoirs(mine, other, 0.25f, 0.9f);  // light 3's target here is 0.25: weight 0.25 x 3 x 8 = 6
    CHECK(mine.sample == 7u && Near(mine.weightSum, 10.0, 1e-5) && mine.count == 16u);
    PathTracing::FinalizeReservoir(mine);                      // sum 10, count 16; 0.9 x 10 is not below 6: light 7 stays, W 1.25
    CHECK(Near(mine.contributionWeight, 1.25, 1e-5) && mine.sample == 7u);
}

TRACE(byhand_step1)
{
    // The same combine with u = 0.5: 0.5 x 10 = 5 is below 6, so light 3 is kept, and W = 10 / (16 x 0.25) = 2.5.
    PathTracing::Reservoir mine{7u, 0.5f, 4.0f, 8u, 1.0f};
    const PathTracing::Reservoir other{3u, 0.f, 6.0f, 8u, 3.0f};
    PathTracing::CombineReservoirs(mine, other, 0.25f, 0.5f);
    PathTracing::FinalizeReservoir(mine);
    CHECK(mine.sample == 3u && mine.count == 16u && Near(mine.contributionWeight, 2.5, 1e-5));
    // The count left as UpdateReservoir leaves it, 9 where 16 belongs: W = 10 / (9 x 0.5) = 2.22, not 1.25.
    CHECK(Near(10.0 / (9.0 * 0.5), 2.2222, 0.0001));
}

TRACE(byhand_bytes)
{
    // Byte and Seen against what the runs measured (renders/steps.out, renders/appvariants.out).
    CHECK(Byte(0.1f) == 26 && Byte(0.7f) == 178 && Byte(0.3f) == 76 && Byte(0.5f) == 128);
    CHECK(Near(Seen(glm::vec3{0.1f}), 0.1020, 0.00005));               // the grey frame
    CHECK(Near(Seen(glm::vec3{0.5f}), 0.5020, 0.00005));               // the flat floor, Step 10
    CHECK(Near(Seen(glm::vec3{0.05f, 0.1f, 0.4f}), 0.1843, 0.00005));  // kNoHistory, Step 11's right panel
    CHECK(Near(Seen(glm::vec3{0.08f, 0.08f, 0.1f}), 0.0863, 0.00005)); // App B's poster background, Step 16
    CHECK(Near(Seen(Ramp(8u)), 0.2118, 0.00005));                      // no history: runs a01 and a09
    CHECK(Near(Seen(Ramp(80u)), 0.4654, 0.00005));                     // runs a07 and a12
    CHECK(Near(Seen(Ramp(128u)), 0.6261, 0.00005));                    // the floor that kept its history
    CHECK(Near(Seen(Ramp(160u)), Seen(Ramp(400u)), 1e-9));             // the ramp ends at the cap
}

TRACE(byhand_part1)
{
    // Step 2, the cap: band C adds 8 a frame; band D's pass 0 adds 8 fresh to its capped history, and pass 1 adds up to
    // 3 neighbours of the same count. Results after frames 0, 1, 2: 32, 160, 672; frames 3 to 7 read a history over 160.
    uint32_t c = 0u, d = 0u, cut = 0u;
    std::array<uint32_t, 8> afterD{};
    for (uint32_t f = 0u; f < 8u; ++f)
    {
        cut += (f > 0u && d > 160u) ? 1u : 0u;
        c = 8u + (f == 0u ? 0u : std::min(c, 160u));
        d = (8u + (f == 0u ? 0u : std::min(d, 160u))) * 4u;
        afterD[f] = d;
    }
    CHECK(c == 64u && afterD[0] == 32u && afterD[1] == 160u && afterD[2] == 672u && afterD[7] == 672u && cut == 5u);
    // Step 3: one seed's band mean moves by 0.0014 to 0.0027 (make.out's spreads of the six means); an average of six
    // by that over sqrt(6): 0.0006 to 0.0011. The averages 0.2575, 0.2590, 0.2587, 0.2587 are within 0.0011 of 0.2586.
    CHECK(Near(0.0014 / std::sqrt(6.0), 0.0006, 0.00005) && Near(0.0027 / std::sqrt(6.0), 0.0011, 0.00005));
    const double averages[4] = {0.2575, 0.2590, 0.2587, 0.2587};
    for (double a : averages)
        CHECK(std::abs(a - 0.2586) <= 0.0011 + 1e-9);
}

TRACE(step8)
{
    VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                           // the stand-in until Step 10 draws
    VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
    float step = 3.0f;                                                         // --step: the degrees the camera turns a frame
    uint32_t turns = 6u, candidates = 8u, seed = 148u;                         // --turns, --candidates and --seed
    float stops = step * static_cast<float>(turns);                            // 18 degrees round: where the camera stops
    CHECK(Near(stops, 18.0, 1e-5) && candidates == 8u && seed == 148u && whole.levelCount == 1u);
    double seen = Seen(glm::vec3{grey.float32[0], grey.float32[1], grey.float32[2]});  // 0.1020: each byte 26 of 255
    CHECK(Near(seen, 0.1020, 0.00005));
}

TRACE(step9)
{
    Light first = MakeLight(0u);    // at (0.0663, 1, 0), 0.0663 from the middle: hue 0, red; intensity (0.035, 0, 0)
    CHECK(Near3(first.position, 0.0663, 1.0, 0.0, 0.00006) && Near3(first.intensity, 0.035, 0.0, 0.0, 1e-6));
    float brightness = first.brightness;   // 0.01167: (0.035 + 0 + 0) / 3
    CHECK(Near(brightness, 0.01167, 0.000005));
    Light second = MakeLight(1u);   // turned 137.5 degrees, 0.1148 out: at (-0.0847, 1.4529, 0.0776); (0, 0.035, 0.0102)
    CHECK(Near3(second.position, -0.0847, 1.4529, 0.0776, 0.00006) && Near3(second.intensity, 0.0, 0.035, 0.0102, 0.00005));
    CHECK(Near(glm::degrees(2.39996323f), 137.5, 0.01) && Near(glm::length(glm::vec2{second.position.x, second.position.z}), 0.1148, 0.00005));
    size_t bytes = sizeof(Light);   // 32: position and brightness fill the first 16, intensity and a padding float the second
    CHECK(bytes == 32u);
    glm::mat4 ball = glm::scale(glm::translate(glm::mat4{1.f}, glm::vec3{-1.3f, 0.45f, 0.3f}), glm::vec3{0.45f});  // ball 1
    glm::vec4 top = ball * glm::vec4{0.f, 1.f, 0.f, 1.f};    // (-1.3, 0.9, 0.3): the unit ball's top, scaled, then lifted
    CHECK(Near3(glm::vec3(top), -1.3, 0.9, 0.3, 1e-5));
    glm::vec4 foot = ball * glm::vec4{0.f, -1.f, 0.f, 1.f};  // (-1.3, 0, 0.3): the ball stands on the floor
    CHECK(Near3(glm::vec3(foot), -1.3, 0.0, 0.3, 1e-5));
}

TRACE(byhand_step9)
{
    // The lights' heights run from 1 to 1.6; the last light is at the disc's rim, 3 from the middle.
    float lowest = 10.f, highest = 0.f;
    for (uint32_t i = 0u; i < 1024u; ++i)
    {
        lowest  = std::min(lowest, MakeLight(i).position.y);
        highest = std::max(highest, MakeLight(i).position.y);
    }
    CHECK(Near(lowest, 1.0, 0.001) && Near(highest, 1.6, 0.001));
    const Light last = MakeLight(1023u);
    CHECK(Near(glm::length(glm::vec2{last.position.x, last.position.z}), 3.0, 0.001));
    // The translate and the scale swapped: the centre is scaled too, and the ball's top is at (-0.585, 0.6525, 0.135).
    const glm::mat4 swapped = glm::translate(glm::scale(glm::mat4{1.f}, glm::vec3{0.45f}), glm::vec3{-1.3f, 0.45f, 0.3f});
    CHECK(Near3(glm::vec3(swapped * glm::vec4{0.f, 1.f, 0.f, 1.f}), -0.585, 0.6525, 0.135, 1e-5));
}

TRACE(step10)
{
    float angle = glm::radians(std::min(15.f, 6.f) * 3.0f);                    // frame 15: 18 degrees, it stopped after 6 turns
    glm::vec3 eye{4.6f * std::sin(angle), 3.2f, 4.6f * std::cos(angle)};       // (1.4215, 3.2, 4.3749)
    CHECK(Near3(eye, 1.4215, 3.2, 4.3749, 0.00006));
    glm::mat4 viewProjection = Common::Perspective(glm::radians(60.0f), 1.0f, 0.1f, 100.0f) * Common::LookAt(eye, glm::vec3{0.f});
    glm::vec2 ndc = (glm::vec2{40.f, 210.f} + 0.5f) / 256.f * 2.f - 1.f;       // (-0.6836, 0.6445): pixel (40, 210)'s centre
    CHECK(Near(ndc.x, -0.6836, 0.00006) && Near(ndc.y, 0.6445, 0.00006));
    glm::vec4 far = glm::inverse(viewProjection) * glm::vec4{ndc, 1.f, 1.f};   // a point of the far plane, its w 0.0100
    CHECK(Near(far.w, 0.0100, 0.00006));
    glm::vec3 d = glm::normalize(glm::vec3(far) / far.w - eye);                // (-0.4952, -0.7705, -0.4014): the pixel's ray
    CHECK(Near3(d, -0.4952, -0.7705, -0.4014, 0.00006));
    float t = -eye.y / d.y;                                                    // 4.1532: where the ray meets the floor, y = 0
    CHECK(Near(t, 4.1532, 0.0002));
    glm::vec3 p = eye + t * d;                                                 // (-0.6352, 0, 2.7077): what the pixel shows
    CHECK(Near3(p, -0.6352, 0.0, 2.7077, 0.0002));
    CHECK(Near3(See(15u, 40, 210).p, p.x, p.y, p.z, 1e-5) && See(15u, 40, 210).what == 0);
    float depth = (viewProjection * glm::vec4{p, 1.f}).w;                      // 3.6507: the point's depth, kept for Step 13
    CHECK(Near(depth, 3.6507, 0.0002));
    Pipelines::DispatchSize groups = Pipelines::DispatchFor({256u, 256u, 1u}, {8u, 8u, 1u});   // 32 x 32 x 1
    CHECK(groups.x == 32u && groups.y == 32u && groups.z == 1u);
    double flat = Seen(glm::vec3{0.5f});                                       // 0.5020: the floor's albedo as a check reads it
    CHECK(Near(flat, 0.5020, 0.00005));
}

TRACE(byhand_step10)
{
    // Without the half, pixel (40, 210)'s ray goes through its corner: ndc (-0.6875, 0.6406), half a pixel off.
    const glm::vec2 corner = glm::vec2{40.f, 210.f} / 256.f * 2.f - 1.f;
    CHECK(Near(corner.x, -0.6875, 0.00006) && Near(corner.y, 0.6406, 0.00006));
    // The groups of the whole target, 768 by 256: 96 by 32, three times the work.
    const Pipelines::DispatchSize target = Pipelines::DispatchFor({768u, 256u, 1u}, {8u, 8u, 1u});
    CHECK(target.x == 96u && target.y == 32u);
    // Frame 0's eye is on the z axis; frame 6's and frame 15's are the same.
    CHECK(Near3(Eye(0u), 0.0, 3.2, 4.6, 1e-5) && Near3(Eye(6u), Eye(15u).x, Eye(15u).y, Eye(15u).z, 1e-7));
    // The ball's albedo, 0.8, reads 0.8000.
    CHECK(Near(Seen(glm::vec3{0.8f}), 0.8000, 0.00005));
}

TRACE(step11)
{
    Surface s = See(15u, 40, 210);                               // Step 10's point: the floor at (-0.6352, 0, 2.7077)
    uint32_t seed = 15u + 65536u * 148u;                         // 9699343: frame 15 and the option's 148
    CHECK(seed == 9699343u);
    PathTracing::Rng rng = PathTracing::PixelRng(40u, 210u, 256u, seed);   // this pixel's stream in this frame
    float first = PathTracing::NextFloat(rng);                   // 0.8396
    CHECK(Near(first, 0.8396, 0.00006));
    uint32_t k = std::min(uint32_t(first * 1024.f), 1023u);      // light 859, at (2.1310, 1.2640, 1.7359)
    CHECK(k == 859u && Near3(MakeLight(k).position, 2.1310, 1.2640, 1.7359, 0.00006));
    float target = Target(s, k);                                 // 0.000749: brightness 0.01928 x cosine 0.3959 / 10.194
    CHECK(Near(target, 0.000749, 0.0000006) && Near(MakeLight(k).brightness, 0.01928, 0.000006));
    PathTracing::Reservoir reservoir{};
    float u = PathTracing::NextFloat(rng);
    PathTracing::UpdateReservoir(reservoir, k, target * 1024.f, target, u);   // weight 0.7668; the first candidate is always kept
    CHECK(Near(reservoir.weightSum, 0.7668, 0.00006) && reservoir.sample == 859u);
    for (uint32_t m = 1u; m < 8u; ++m)                           // seven more: lights 902, 33, 644, 421, 117, 522 and 77
    {
        k = std::min(uint32_t(PathTracing::NextFloat(rng) * 1024.f), 1023u);
        target = Target(s, k);
        u = PathTracing::NextFloat(rng);
        PathTracing::UpdateReservoir(reservoir, k, target * 1024.f, target, u);
    }
    PathTracing::FinalizeReservoir(reservoir);                       // light 77, target 0.001159, sum 6.0175, count 8: W 648.9
    CHECK(reservoir.sample == 77u && Near(reservoir.targetPdf, 0.001159, 0.0000006) && Near(reservoir.weightSum, 6.0175, 0.0001));
    CHECK(reservoir.count == 8u && Near(reservoir.contributionWeight, 648.9, 0.06));
    CHECK(Near(6.0175 / (8.0 * 0.00115922), 648.9, 0.06));
    float brought = 0.5f / glm::pi<float>() * reservoir.targetPdf * reservoir.contributionWeight;   // 0.1197: albedo / pi x sum / count
    CHECK(Near(brought, 0.1197, 0.00006) && Near(0.5 / 3.14159265 * 6.0175 / 8.0, 0.1197, 0.00006));
}

TRACE(byhand_step11)
{
    // The eight lights drawn, in order, and which were kept in turn (117, 522 and 77 after the first).
    const Surface s = See(15u, 40, 210);
    PathTracing::Rng rng = PathTracing::PixelRng(40u, 210u, 256u, 9699343u);
    const uint32_t expected[8] = {859u, 902u, 33u, 644u, 421u, 117u, 522u, 77u};
    const uint32_t keptAfter[8] = {859u, 859u, 859u, 859u, 859u, 117u, 522u, 77u};
    PathTracing::Reservoir fresh{};
    bool same = true;
    for (uint32_t m = 0u; m < 8u; ++m)
    {
        const uint32_t k = std::min(uint32_t(PathTracing::NextFloat(rng) * 1024.f), 1023u);
        const float target = Target(s, k);
        const float u = PathTracing::NextFloat(rng);
        PathTracing::UpdateReservoir(fresh, k, target * 1024.f, target, u);
        same = same && k == expected[m] && fresh.sample == keptAfter[m];
    }
    CHECK(same);
    // The same seed in the next frame gives other lights: frame 14's first light is not 859.
    PathTracing::Rng before = PathTracing::PixelRng(40u, 210u, 256u, 14u + 65536u * 148u);
    CHECK(std::min(uint32_t(PathTracing::NextFloat(before) * 1024.f), 1023u) != 859u);
    // The kept light 77 is green with some blue: its colour's mean is its brightness.
    const Light kept = MakeLight(77u);
    CHECK(Near((kept.intensity.r + kept.intensity.g + kept.intensity.b) / 3.f, kept.brightness, 1e-8) && kept.intensity.r == 0.f);
}

TRACE(step12_parts)
{
    PathTracing::ReservoirPlan plan = PathTracing::PlanReservoirBuffers({256u, 256u});  // 2 buffers of 1048576 bytes: 2097152
    CHECK(plan.buffers == 2u && plan.bytesPerBuffer == 1048576u && plan.totalBytes == 2097152u);
    uint32_t pixels = 256u * 256u;                      // 65536 reservoirs a part, 16 bytes each
    uint32_t current = (15u % 2u) * pixels;             // 65536: frame 15 writes the second part
    uint32_t previous = ((15u + 1u) % 2u) * pixels;     // 0: and reads the first, which frame 14 wrote
    CHECK(pixels == 65536u && current == 65536u && previous == 0u);
    uint32_t index = 210u * 256u + 40u;                 // 53800: pixel (40, 210)'s place in either part
    CHECK(index == 53800u);
    uint32_t depthBytes = plan.buffers * pixels * 4u;   // 524288: the depths, two parts of one float a pixel
    CHECK(depthBytes == 524288u);
}

TRACE(step12)
{
    StoredA last = StoredAt(0u, 40, 210, false);        // what frame 0 stored here: light 598, sum 14.387, count 8, W 503.84
    CHECK(last.r.sample == 598u && Near(last.r.weightSum, 14.387, 0.001) && last.r.count == 8u && Near(last.r.contributionWeight, 503.84, 0.01));
    Surface s = See(1u, 40, 210);                       // frame 1 at the same pixel: the floor at (-1.3144, 0, 2.4510)
    CHECK(s.what == 0 && Near3(s.p, -1.3144, 0.0, 2.4510, 0.0002));
    PathTracing::Rng rng = PathTracing::PixelRng(40u, 210u, 256u, 1u + 65536u * 148u);
    PathTracing::Reservoir fresh = Fresh(s, rng);       // frame 1's eight: light 51, target 0.001331, sum 3.0519, W 286.5
    CHECK(fresh.sample == 51u && Near(fresh.targetPdf, 0.001331, 0.0000006) && Near(fresh.weightSum, 3.0519, 0.0001) && Near(fresh.contributionWeight, 286.5, 0.06));
    PathTracing::Reservoir result{};
    float u = PathTracing::NextFloat(rng);              // 0.9730
    CHECK(Near(u, 0.9730, 0.00006));
    PathTracing::CombineReservoirs(result, fresh, fresh.targetPdf, u);   // weight 0.001331 x 286.5 x 8 = 3.0519: its own sum
    CHECK(result.sample == 51u && Near(result.weightSum, 3.0519, 0.0001) && result.count == 8u);
    u = PathTracing::NextFloat(rng);                    // 0.7289
    CHECK(Near(u, 0.7289, 0.00006));
    PathTracing::Reservoir history = FromStored(last.r);
    history.count = std::min(history.count, 20u * 8u);  // 8: far under the cap of 160
    CHECK(history.count == 8u);
    float here = Target(s, history.sample);             // 0.003095: light 598's target at this frame's point
    CHECK(Near(here, 0.003095, 0.0000006));
    PathTracing::CombineReservoirs(result, history, here, u);   // weight 0.003095 x 503.84 x 8 = 12.474; sum 15.526
    CHECK(Near(here * history.contributionWeight * 8.f, 12.474, 0.001) && Near(result.weightSum, 15.526, 0.001));
    CHECK(0.7289 * 15.526 < 12.474);
    PathTracing::FinalizeReservoir(result);             // 0.7289 x 15.526 = 11.32, below 12.474: light 598 kept; count 16; W 313.6
    CHECK(result.sample == 598u && result.count == 16u && Near(result.contributionWeight, 313.6, 0.06));
    CHECK(Near(15.526 / (16.0 * 0.00309479), 313.6, 0.06));
    glm::vec3 colour = Ramp(128u);                      // 16 frames later: 128 of 160 is 0.8, on the ramp (0.88, 0.57, 0.43)
    CHECK(Near3(colour, 0.88, 0.57, 0.43, 0.0001));
    double seen = Seen(colour);                         // 0.6261: bytes 224, 145 and 110
    CHECK(Near(seen, 0.6261, 0.00005) && Byte(colour.x) == 224 && Byte(colour.y) == 145 && Byte(colour.z) == 110);
}

TRACE(byhand_step12)
{
    // What StoredAt(1, 40, 210, false) stores is the trace's merged reservoir.
    const StoredA one = StoredAt(1u, 40, 210, false);
    CHECK(one.r.sample == 598u && one.r.count == 16u && Near(one.r.weightSum, 15.526, 0.001));
    // Frame 0's point at this pixel is another one, and light 598's target there was 0.003569.
    const Surface zero = See(0u, 40, 210);
    CHECK(Near3(zero.p, -1.4408, 0.0, 2.3789, 0.0002) && Near(Target(zero, 598u), 0.003569, 0.0000006));
    // Question "Standing still": frame 14 stored light 522, count 120, W 522.52; its target at frame 15's point is
    // 0.0022003, the same point: the weight is 0.0022003 x 522.52 x 120 = 137.96, the history's own sum.
    const StoredA fourteen = StoredAt(14u, 40, 210, false);
    CHECK(fourteen.r.sample == 522u && fourteen.r.count == 120u && Near(fourteen.r.contributionWeight, 522.52, 0.01));
    const float here = Target(See(15u, 40, 210), 522u);
    CHECK(Near(here, 0.0022003, 0.00000006) && Near(here * fourteen.r.contributionWeight * 120.f, 137.96, 0.01));
    CHECK(Near(fourteen.r.weightSum, 137.96, 0.01) && Near(0.0022003 * 522.52 * 120.0, 137.96, 0.01));
    // After 16 frames of 8 the count is 128, with the cap or without it; the cap changes nothing in this run.
    const StoredA capped = StoredAt(15u, 40, 210, false), free = StoredAt(15u, 40, 210, false, nullptr, false);
    CHECK(capped.r.count == 128u && free.r.count == 128u && capped.r.sample == free.r.sample && capped.r.weightSum == free.r.weightSum);
    // Question "The cap": a count that stands at the cap goes in as 160, and 8 are added: 168; the fresh 8 are 4.8% of it.
    CHECK(std::min(168u, 20u * 8u) + 8u == 168u && Near(8.0 / 168.0, 0.048, 0.0005));
    // Question "Half way": a count of 80 is half the cap: the ramp's middle colour, (0.7, 0.15, 0.55), bytes 178, 38, 140.
    CHECK(Near3(Ramp(80u), 0.7, 0.15, 0.55, 1e-6) && Byte(0.7f) == 178 && Byte(0.15f) == 38 && Byte(0.55f) == 140);
    CHECK(Near((178.0 + 38.0 + 140.0) / 765.0, 0.4654, 0.00005));
    // The history weighed without its target here (run a04): 503.84 x 8 = 4031 where 12.474 belongs.
    CHECK(Near(503.84 * 8.0, 4031.0, 1.0));
    // The count not added (run a03): the sum 15.526 over a count of 2, not 16: W 8 times too large.
    CHECK(Near((15.526 / (2.0 * 0.003095)) / (15.526 / (16.0 * 0.003095)), 8.0, 1e-9));
}

TRACE(step13)
{
    Surface s = See(6u, 40, 210);                       // frame 6, the last turn: the floor at (-0.6352, 0, 2.7077)
    CHECK(s.what == 0 && Near3(s.p, -0.6352, 0.0, 2.7077, 0.0002));
    glm::vec4 last = ViewProjection(5u) * glm::vec4{s.p, 1.f};   // (-2.2766, 2.4244, 3.4950, 3.5915) in frame 5's clip space
    CHECK(Near(last.x, -2.2766, 0.0003) && Near(last.y, 2.4244, 0.0003) && Near(last.z, 3.4950, 0.0003) && Near(last.w, 3.5915, 0.0003));
    glm::vec2 ndc = glm::vec2(last) / last.w;           // (-0.6339, 0.6750)
    CHECK(Near(ndc.x, -0.6339, 0.00006) && Near(ndc.y, 0.6750, 0.00006));
    glm::ivec2 from = glm::ivec2(glm::floor((ndc * 0.5f + 0.5f) * 256.f));   // (46, 214): where frame 5 saw this point
    CHECK(from == glm::ivec2(46, 214) && from == LastPixel(6u, s.p));
    float there = StoredAt(5u, from.x, from.y, true).depth;      // 3.5901: the depth frame 5 stored at (46, 214)
    CHECK(Near(there, 3.5901, 0.0002));
    bool same = std::abs(there - last.w) <= 0.01f * last.w;      // true: 0.04% apart, the same floor
    CHECK(same && Near(100.0 * std::abs(there - last.w) / last.w, 0.04, 0.005));
    float here = StoredAt(5u, 40, 210, true).depth;              // 3.6507 at (40, 210) itself: 1.65% off, another point
    CHECK(Near(here, 3.6507, 0.0002) && Near(100.0 * std::abs(here - last.w) / last.w, 1.65, 0.006) && !(std::abs(here - last.w) <= 0.01f * last.w));
    Surface edge = See(6u, 4, 87);                               // floor at the picture's left edge
    glm::ivec2 outside = LastPixel(6u, edge.p);                  // (-3, 90): left of frame 5's picture
    CHECK(edge.what == 0 && outside == glm::ivec2(-3, 90));
    Surface bare = See(6u, 92, 105);                             // floor beside ball 1, at (-1.359, 0, -0.784)
    CHECK(bare.what == 0 && Near3(bare.p, -1.359, 0.0, -0.784, 0.0006));
    float w = 0.f;
    glm::ivec2 hidden = LastPixel(6u, bare.p, &w);               // (90, 106), and w 6.5143
    CHECK(hidden == glm::ivec2(90, 106) && Near(w, 6.5143, 0.0003));
    float ball = StoredAt(5u, hidden.x, hidden.y, true).depth;   // 5.3369: frame 5 saw ball 1 there, 18% nearer
    CHECK(Near(ball, 5.3369, 0.0003) && See(5u, 90, 106).what == 1 && Near(100.0 * (w - ball) / w, 18.07, 0.02));
    uint32_t count = Count(15u, 92, 105, true);                  // 80: 8 a frame from frame 6 to frame 15
    CHECK(count == 80u && Near(Seen(Ramp(count)), 0.4654, 0.00005));
}

TRACE(byhand_step13)
{
    // The chain of whole reservoirs agrees with the counts: (40, 210) holds 128 after frame 15, (4, 87) and (92, 105) 80.
    int why = 0;
    CHECK(StoredAt(15u, 40, 210, true).r.count == 128u && Count(15u, 40, 210, true) == 128u);
    CHECK(StoredAt(15u, 4, 87, true).r.count == 80u && Count(15u, 4, 87, true) == 80u);
    CHECK(StoredAt(15u, 92, 105, true).r.count == 80u);
    (void)StoredAt(6u, 4, 87, true, &why);
    CHECK(why == 2);                                    // off screen
    (void)StoredAt(6u, 92, 105, true, &why);
    CHECK(why == 3);                                    // the depth test
    (void)StoredAt(6u, 40, 210, true, &why);
    CHECK(why == 0);                                    // taken
    (void)StoredAt(7u, 4, 87, true, &why);
    CHECK(why == 0 && LastPixel(7u, See(7u, 4, 87).p) == glm::ivec2(4, 87));   // the camera stands still: the same pixel
    // Question "The pixel": a clip position of (1.2, -0.6, 3.9, 4.0) lands on pixel (166, 108).
    const glm::vec4 clip{1.2f, -0.6f, 3.9f, 4.0f};
    CHECK(glm::ivec2(glm::floor((glm::vec2(clip) / clip.w * 0.5f + 0.5f) * 256.f)) == glm::ivec2(166, 108));
    // Question "Without the divide" (run a09): x -2.2766 gives floor((-2.2766 x 0.5 + 0.5) x 256) = -164.
    CHECK(int(std::floor((-2.2766f * 0.5f + 0.5f) * 256.f)) == -164);
    // Question "Uncovered in frame 4": frames 4 to 15 are 12 frames of 8: 96.
    CHECK(8u * (15u - 4u + 1u) == 96u);
    // Run a07, the same pixel with the depth test kept: 3.6507 against w 3.5915 is 1.65% apart, refused while the camera
    // turns, so 80 after frame 15. Run a12, the test against this frame's depth, 3.6507, of what frame 5 stored at
    // (46, 214), 3.5901: 1.66% apart, refused too.
    const float thisDepth = Depth(6u, See(6u, 40, 210));
    const float stored = StoredAt(5u, 46, 214, true).depth;
    CHECK(Near(thisDepth, 3.6507, 0.0002) && !(std::abs(stored - thisDepth) <= 0.01f * thisDepth));
    CHECK(Near(100.0 * std::abs(stored - thisDepth) / thisDepth, 1.66, 0.006));
    // The three history regions as the counts give them (view coordinates): the edge 0.4701, the floor 0.6261, and the
    // floor beside ball 1 0.5140 with balls met by formula, where the app's 48 by 24 mesh measured 0.5143.
    double edge = 0.0, floor = 0.0, bare = 0.0;
    for (int y = 78; y < 96; ++y)
        for (int x = 0; x < 8; ++x)
            edge += Seen(Ramp(Count(15u, x, y, true))) / (18.0 * 8.0);
    for (int y = 195; y < 225; ++y)
        for (int x = 18; x < 48; ++x)
            floor += Seen(Ramp(Count(15u, x, y, true))) / 900.0;
    for (int y = 98; y < 112; ++y)
        for (int x = 92; x < 98; ++x)
            bare += Seen(Ramp(Count(15u, x, y, true))) / (14.0 * 6.0);
    CHECK(Near(edge, 0.4701, 0.00005) && Near(floor, 0.6261, 0.00005) && Near(bare, 0.5140, 0.00006));
}

TRACE(step14)
{
    Devices::SubgroupOps wanted = Devices::SubgroupOp::Basic | Devices::SubgroupOp::Arithmetic;   // subgroupElect's and subgroupAdd's
    CHECK(wanted.Mask() == (VK_SUBGROUP_FEATURE_BASIC_BIT | VK_SUBGROUP_FEATURE_ARITHMETIC_BIT));
    Devices::SubgroupOps three = Devices::SubgroupOps::FromMask(0x7u);   // a GPU with basic, vote and arithmetic
    bool enough = three.Contains(wanted);                                 // yes: more than asked for is fine
    CHECK(enough);
    Devices::SubgroupOps two = Devices::SubgroupOps::FromMask(0x3u);     // a GPU with basic and vote only
    bool lacking = !two.Contains(wanted);                                 // yes: no subgroupAdd, so NotSupported
    CHECK(lacking);
    VkShaderStageFlags stages = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;   // subgroups in two stages only
    bool compute = (stages & VK_SHADER_STAGE_COMPUTE_BIT) != 0u;          // no: NotSupported too
    CHECK(!compute);
}

TRACE(step15)
{
    Light low = MakeLamp(0u);       // at (-1.9, 0.15, -1.9), the lowest; intensity (0.15, 0, 0), brightness 0.05
    CHECK(Near3(low.position, -1.9, 0.15, -1.9, 1e-5) && Near3(low.intensity, 0.15, 0.0, 0.0, 1e-6) && Near(low.brightness, 0.05, 1e-6));
    Light lifted = MakeLamp(17u);   // at (-1.248, 1.0936, -0.6501): at 0.4936 it stood in the first block, so 0.6 higher
    CHECK(Near3(lifted.position, -1.248, 1.0936, -0.6501, 0.00006));
    int below = 0;
    for (uint32_t i = 0u; i < 64u; ++i)
        below += MakeLamp(i).position.y < 0.5f ? 1 : 0;   // 38 of the 64 hang lower than a block's top
    CHECK(below == 38);
    glm::mat4 block = glm::scale(glm::translate(glm::mat4{1.f}, glm::vec3{0.8f, 0.25f, 0.2f}), glm::vec3{0.6f, 0.5f, 1.0f});
    glm::vec4 corner = block * glm::vec4{-0.5f, -0.5f, -0.5f, 1.f};   // (0.5, 0, -0.3): the middle block stands on the floor
    CHECK(Near3(glm::vec3(corner), 0.5, 0.0, -0.3, 1e-5));
    glm::vec4 opposite = block * glm::vec4{0.5f, 0.5f, 0.5f, 1.f};    // (1.1, 0.5, 0.7): its top is 0.5 up
    CHECK(Near3(glm::vec3(opposite), 1.1, 0.5, 0.7, 1e-5));
    size_t bytes = 256u * 256u * sizeof(PathTracing::GpuReservoir);   // 1048576: 16 bytes a pixel, one part
    CHECK(bytes == 1048576u);
}

TRACE(byhand_step15)
{
    // Eight lamps are lifted over a block: 17, 18, 29, 37, 42, 43, 51 and 52; the heights run from 0.15 to 1.2166.
    std::vector<uint32_t> lifted;
    float lowest = 10.f, highest = 0.f;
    for (uint32_t i = 0u; i < 64u; ++i)
    {
        const float y = MakeLamp(i).position.y;
        lowest  = std::min(lowest, y);
        highest = std::max(highest, y);
        if (y > 0.66f)
            lifted.push_back(i);
    }
    CHECK(lifted == (std::vector<uint32_t>{17u, 18u, 29u, 37u, 42u, 43u, 51u, 52u}));
    CHECK(Near(lowest, 0.15, 1e-5) && Near(highest, 1.2166, 0.00006));
    // 38 below 0.5, 8 lifted, and so 18 between a top's height and 0.65.
    int between = 0;
    for (uint32_t i = 0u; i < 64u; ++i)
        between += MakeLamp(i).position.y >= 0.5f && MakeLamp(i).position.y <= 0.66f ? 1 : 0;
    CHECK(between == 18);
    // The block not lifted by half its height: it would reach from -0.25 to 0.25, half of it under the floor.
    const glm::mat4 sunk = glm::scale(glm::translate(glm::mat4{1.f}, glm::vec3{0.8f, 0.f, 0.2f}), glm::vec3{0.6f, 0.5f, 1.0f});
    CHECK(Near((sunk * glm::vec4{0.5f, 0.5f, 0.5f, 1.f}).y, 0.25, 1e-6) && Near((sunk * glm::vec4{0.5f, -0.5f, 0.5f, 1.f}).y, -0.25, 1e-6));
}

TRACE(step16)
{
    glm::vec3 p = PointAt({128, 128}, 0.f);            // (0.0078, 0, 0.0078): the pixel's centre on the floor, 4 wide
    CHECK(Near3(p, 0.0078, 0.0, 0.0078, 0.00002));
    uint32_t pass0 = 2u * 1u + 65536u * 148u;          // 9699330: pass 0's seed in frame 1
    uint32_t pass1 = pass0 + 1u;                       // 9699331: pass 1's, so the two never draw the same numbers
    CHECK(pass0 == 9699330u && pass1 == 9699331u);
    PathTracing::Rng rng = PathTracing::PixelRng(128u, 128u, 256u, pass0);
    float first = PathTracing::NextFloat(rng);         // 0.0499
    CHECK(Near(first, 0.0499, 0.00006));
    uint32_t k = std::min(uint32_t(first * 64.f), 63u);   // lamp 3, at (-0.1438, 0.5048, -1.8206)
    CHECK(k == 3u && Near3(MakeLamp(k).position, -0.1438, 0.5048, -1.8206, 0.00006));
    float target = Target(p, k);                       // 0.00687: brightness 0.09377 x cosine 0.2653 / 3.6209
    CHECK(Near(target, 0.00687, 0.000006) && Near(MakeLamp(k).brightness, 0.09377, 0.000006));
    CHECK(Near(0.09377 * 0.2653 / 3.6209, 0.00687, 0.000006));
    float weight = target * 64.f;                      // 0.4396: the target over the chance, 1 / 64
    CHECK(Near(weight, 0.4396, 0.00006));
    PathTracing::GpuReservoir stored = StoredFresh({128, 128});   // all 8: lamp 26, sum 13.222, count 8, W 51.47
    CHECK(stored.sample == 26u && Near(stored.weightSum, 13.222, 0.001) && stored.count == 8u && Near(stored.contributionWeight, 51.47, 0.006));
    float again = Target(p, stored.sample);            // 0.03211: pass 1 works lamp 26's target out again
    CHECK(Near(again, 0.03211, 0.000006) && Near(13.222 / (8.0 * 0.0321114), 51.47, 0.006));
    float height = Height({190, 140});                 // 0.5: over the middle block; a ray from 10 down met it at 9.5
    CHECK(height == 0.5f && Height({200, 140}) == 0.f && Height({128, 128}) == 0.f);
    double poster = Seen(glm::vec3{0.08f, 0.08f, 0.1f});   // 0.0863: the poster's background as a check reads it
    CHECK(Near(poster, 0.0863, 0.00005));
}

TRACE(step17)
{
    glm::ivec2 pixel{128, 128};
    PathTracing::Rng rng = ReuseStream(pixel);         // pass 1's stream of this pixel
    std::array<glm::ivec2, 16> random;
    for (glm::ivec2& offset : random)
        offset = RandomOffset(rng);                    // (-5, -10), (-6, 3), (15, -1) and 13 more: two numbers each
    CHECK(random[0] == glm::ivec2(-5, -10) && random[1] == glm::ivec2(-6, 3) && random[2] == glm::ivec2(15, -1));
    glm::vec3 p = PointAt(pixel, 0.f);
    PathTracing::Reservoir own = FromStored(StoredFresh(pixel));   // Step 16's: lamp 26, sum 13.222, count 8, W 51.47
    PathTracing::Reservoir byRandom{};
    float u = PathTracing::NextFloat(rng);             // 0.0156
    CHECK(Near(u, 0.0156, 0.00006));
    PathTracing::CombineReservoirs(byRandom, own, Target(p, own.sample), u);   // weight 0.03211 x 51.47 x 8 = 13.222: its own sum
    CHECK(byRandom.sample == 26u && Near(byRandom.weightSum, 13.222, 0.001) && byRandom.count == 8u);
    u = PathTracing::NextFloat(rng);                   // the README's next number is Step 18's: drawn, not used yet
    glm::ivec2 q = pixel + random[0];                  // (123, 118), the first neighbour: floor too, so taken
    CHECK(q == glm::ivec2(123, 118) && Accept(pixel, q, 0.f));
    u = PathTracing::NextFloat(rng);                   // 0.2750
    CHECK(Near(u, 0.2750, 0.00006));
    PathTracing::Reservoir other = FromStored(StoredFresh(q));   // the neighbour's: lamp 5, count 8, W 189.11
    CHECK(other.sample == 5u && other.count == 8u && Near(other.contributionWeight, 189.11, 0.01));
    float here = Target(p, other.sample);              // 0.006701: lamp 5 at this pixel's point; 0.008016 at the neighbour's
    CHECK(Near(here, 0.006701, 0.0000006) && Near(Target(PointAt(q, 0.f), 5u), 0.008016, 0.0000006));
    PathTracing::CombineReservoirs(byRandom, other, here, u);    // weight 0.006701 x 189.11 x 8 = 10.139; sum 23.361; kept
    CHECK(byRandom.sample == 5u && Near(byRandom.weightSum, 23.361, 0.001) && byRandom.count == 16u);
    CHECK(Near(0.006701 * 189.11 * 8.0, 10.139, 0.002) && 0.2750 * 23.361 < 10.139);
    Reused all = Reuse(pixel);                         // all 16 taken: lamp 34, target 0.01777, sum 168.97, count 136, W 69.92
    CHECK(all.takenRandom == 16u && all.byRandom.sample == 34u && Near(all.byRandom.targetPdf, 0.01777, 0.000006));
    CHECK(Near(all.byRandom.weightSum, 168.97, 0.01) && all.byRandom.count == 136u && Near(all.byRandom.contributionWeight, 69.92, 0.006));
    Reused beside = Reuse({200, 140});                 // floor beside the middle block: 8 taken, 8 on the block's top refused
    CHECK(beside.takenRandom == 8u && beside.byRandom.sample == 31u && beside.byRandom.count == 72u);
    float kept = beside.byRandom.contributionWeight;   // lamp 31, sum 110.24, count 72: W 19.99
    CHECK(Near(beside.byRandom.weightSum, 110.24, 0.01) && Near(kept, 19.99, 0.006));
    Reused any = Reuse({200, 140}, true, false);       // the same with the 8 on the top taken too: sum 155.39, count 136
    CHECK(any.takenRandom == 16u && any.byRandom.sample == 31u && Near(any.byRandom.weightSum, 155.39, 0.01) && any.byRandom.count == 136u);
    float darker = any.byRandom.contributionWeight;    // W 14.91: the same lamp, a quarter less light
    CHECK(Near(darker, 14.91, 0.006) && Near(1.0 - darker / kept, 0.25, 0.006));
}

TRACE(byhand_step17)
{
    // Offsets: floor(u x 32) - 16.
    CHECK(Offset({0.35f, 0.2f}) == glm::ivec2(-5, -10) && Offset({0.f, 0.f}) == glm::ivec2(-16, -16));
    CHECK(Offset({0.5f, 0.25f}) == glm::ivec2(0, -8) && Offset({0.999f, 0.999f}) == glm::ivec2(15, 15));
    // The first neighbour's own number order: what Reuse works is what the trace worked by hand.
    // The eight refused neighbours of (200, 140) are on the middle block's top.
    const Reused beside = Reuse({200, 140}, false);
    int onTop = 0;
    for (const glm::ivec2& o : beside.random)
        onTop += Height(glm::ivec2{200, 140} + o) == 0.5f ? 1 : 0;
    CHECK(onTop == 8 && beside.takenRandom == 8u && beside.takenSobol == 9u);
    // Question "Every surface": the kept lamp 31's target here is 0.07661: 110.24 / (72 x 0.07661) = 19.99 and
    // 155.39 / (136 x 0.07661) = 14.91. The 8 from the top bring 64 to the count and 45.15 to the sum.
    // The pixel's own and the 8 floor neighbours, 9 reservoirs of 72 candidates, bring 110.24: 1.53 a candidate.
    const float target = Target(PointAt({200, 140}, 0.f), 31u);
    CHECK(Near(target, 0.07661, 0.000006) && Near(110.24 / (72.0 * 0.07661), 19.99, 0.006) && Near(155.39 / (136.0 * 0.07661), 14.91, 0.006));
    CHECK(Near(155.39 - 110.24, 45.15, 0.001) && Near(110.24 / 72.0, 1.53, 0.005) && Near(45.15 / 64.0, 0.71, 0.005));
    // At a point of the block's top, 38 of the 64 lamps have a target of 0; at the floor point beside it, none.
    int zeroTop = 0, zeroFloor = 0;
    for (uint32_t k = 0u; k < 64u; ++k)
    {
        zeroTop   += Target(PointAt({190, 140}, 0.5f), k) <= 0.f ? 1 : 0;
        zeroFloor += Target(PointAt({200, 140}, 0.f), k) <= 0.f ? 1 : 0;
    }
    CHECK(zeroTop == 38 && zeroFloor == 0);
    // A pixel on the top, (190, 140): 12 of its 16 random neighbours are on the top too: count 8 x 13 = 104.
    const Reused top = Reuse({190, 140});
    CHECK(top.takenRandom == 12u && top.byRandom.count == 104u);
    // 17 combines stand for 8 x 17 = 136 candidates.
    CHECK(8u * 17u == 136u && 8u * 9u == 72u);
}

TRACE(step18)
{
    glm::ivec2 pixel{128, 128};
    uint32_t seedX = PathTracing::PcgHash(ReuseStream(pixel).state);   // 1544417550, from the stream's start, 2756105581
    uint32_t seedY = PathTracing::PcgHash(seedX);                      // 3739149679
    CHECK(ReuseStream(pixel).state == 2756105581u && seedX == 1544417550u && seedY == 3739149679u);
    uint32_t x = PathTracing::OwenScramble(PathTracing::SobolDimension0(0u), seedX);   // point 0, first dimension, scrambled
    uint32_t y = PathTracing::OwenScramble(PathTracing::SobolDimension1(0u), seedY);   // and its second
    glm::ivec2 first = Offset({PathTracing::ToUnitFloat(x), PathTracing::ToUnitFloat(y)});   // (-4, 10)
    CHECK(first == glm::ivec2(-4, 10) && first == SobolOffset(0u, seedX, seedY));
    Reused both = Reuse(pixel, false);                    // the pixel's 16 offsets each way, nothing combined
    CHECK(both.sobol[0] == first && both.sobol[1] == glm::ivec2(10, -15) && both.random[0] == glm::ivec2(-5, -10));
    std::array<int, 3> random = Squares(both.random);     // 7 squares with none, 5 with one, 4 with two or more
    CHECK(random[0] == 7 && random[1] == 5 && random[2] == 4);
    std::array<int, 3> sobol = Squares(both.sobol);       // 0, 16, 0: one in every square
    CHECK(sobol[0] == 0 && sobol[1] == 16 && sobol[2] == 0);
    double left = CellSeen(both.random);                  // 0.2633: the top left cell as a check would read it
    double right = CellSeen(both.sobol);                  // 0.2695: the top right cell, every square green
    CHECK(Near(left, 0.2633, 0.00005) && Near(right, 0.2695, 0.00005));
    int slots = 0;
    double dots = DotsSeen(true, &slots);                 // 0.1367: 16 pixels' 256 offsets fall on 226 slots
    CHECK(Near(dots, 0.1367, 0.00005) && slots == 226);
}

TRACE(byhand_step18)
{
    // Unscrambled (run b08): every pixel's offsets the same, so 16 slots, and the cell reads 0.0898.
    int slots = 0;
    CHECK(Near(DotsSeen(false, &slots), 0.0898, 0.00005) && slots == 16);
    // Run b07, the second dimension the first's (each still scrambled with its own seed): 4 squares hold four each,
    // 12 none, and the cell reads 0.2230.
    {
        const uint32_t seedX = PathTracing::PcgHash(ReuseStream({128, 128}).state), seedY = PathTracing::PcgHash(seedX);
        std::array<glm::ivec2, 16> same{};
        for (uint32_t k = 0u; k < 16u; ++k)
            same[k] = Offset({PathTracing::ToUnitFloat(PathTracing::OwenScramble(PathTracing::SobolDimension0(k), seedX)),
                              PathTracing::ToUnitFloat(PathTracing::OwenScramble(PathTracing::SobolDimension0(k), seedY))});
        const std::array<int, 3> n = Squares(same);
        CHECK(n[0] == 12 && n[1] == 0 && n[2] == 4 && Near(CellSeen(same), 0.2230, 0.00005));
        int in[4][4] = {};
        for (const glm::ivec2& o : same)
            ++in[(o.y + 16) / 8][(o.x + 16) / 8];
        int fours = 0;
        for (const auto& row : in)
            for (int k : row)
                fours += k == 4 ? 1 : 0;
        CHECK(fours == 4);   // the 4 squares hold four each
    }
    // A square is 8 by 8 offsets, 32 by 32 pixels of a cell; a green square with one dot reads
    // (1020 x 0.2706 + 4) / 1024: bytes 38, 115, 51 are 0.2667, and the dot's 4 pixels are white.
    CHECK(Byte(0.15f) == 38 && Byte(0.45f) == 115 && Byte(0.2f) == 51);
    CHECK(Near((1020.0 * (38.0 + 115.0 + 51.0) / 765.0 + 4.0) / 1024.0, 0.2695, 0.00005));
    // With 32 a power of two, floor(u x 32) is the top 5 bits of the 32-bit point.
    const uint32_t bits = 0xB8000000u;
    CHECK(int(std::floor(PathTracing::ToUnitFloat(bits) * 32.f)) == int(bits >> 27u) && (bits >> 27u) == 23u);
    // Question "A dot": 4 white pixels in a cell of 16384 lift its mean by 4 x (1 - 0.0863) / 16384 = 0.000223;
    // 226 slots: 0.0863 + 226 x 0.000223 = 0.1367.
    CHECK(Near(0.0863 + 226.0 * 4.0 * (1.0 - 0.0863) / 16384.0, 0.1367, 0.00005) && Near(4.0 * (1.0 - 0.0863) / 16384.0, 0.000223, 0.0000005));
}

TRACE(step19)
{
    std::array<uint32_t, 8> lanes{16u, 16u, 15u, 12u, 8u, 16u, 16u, 13u};    // one subgroup: its 8 pixels' neighbours taken
    uint32_t sum = std::accumulate(lanes.begin(), lanes.end(), 0u);          // 112: what subgroupAdd gives every one of the 8
    CHECK(sum == 112u);
    uint32_t takenRandom = 0u, takenSobol = 0u;
    for (int y = 0; y < 256; ++y)
        for (int x = 0; x < 256; ++x)
        {
            Reused pixel = Reuse({x, y}, false);     // each pixel's offsets and tests, as pass 1 works them
            takenRandom += pixel.takenRandom;        // what the atomic adds come to, one a subgroup
            takenSobol += pixel.takenSobol;
        }
    CHECK(takenRandom == 914247u && takenSobol == 914270u);
    uint32_t offered = 256u * 256u * 16u;                          // 1048576 neighbours offered, each way
    float shareRandom = float(takenRandom) / float(offered);       // 914247 taken: 0.8719
    float shareSobol = float(takenSobol) / float(offered);         // 914270 taken: 0.8719
    CHECK(offered == 1048576u && Near(shareRandom, 0.8719, 0.00006) && Near(shareSobol, 0.8719, 0.00006));
    int lit = Lit(shareRandom);                                    // 98 of the bar's 112 pixels: 0.8719 x 112 = 97.65
    CHECK(lit == 98 && Lit(shareSobol) == 98 && Near(0.8719 * 112.0, 97.65, 0.005));
    double barRandom = BarSeen(lit, glm::vec3{0.95f, 0.6f, 0.2f});   // 0.5351: the random bar as its check reads it
    double barSobol = BarSeen(lit, glm::vec3{0.3f, 0.7f, 0.95f});    // 0.5923: the Sobol bar
    CHECK(Near(barRandom, 0.5351, 0.00005) && Near(barSobol, 0.5923, 0.00005));
    uint32_t adds = 256u * 256u / 8u;                              // 8192 atomic adds a counter, not 65536
    CHECK(adds == 8192u);
}

TRACE(byhand_step19)
{
    // Every lane adds the sum (run b10): 8 x 112 = 896; over the picture the shares are 8 times too large, both bars
    // full: 0.5830 and 0.6484. The counters not filled (run b12): two frames' counts, full too.
    CHECK(8u * 112u == 896u && Lit(8.0 * 0.8719) == 112 && Lit(2.0 * 0.8719) == 112);
    CHECK(Near(BarSeen(112, glm::vec3{0.95f, 0.6f, 0.2f}), 0.5830, 0.00005) && Near(BarSeen(112, glm::vec3{0.3f, 0.7f, 0.95f}), 0.6484, 0.00005));
    // Neighbours on another surface taken too (run b04): 983160 and 983104, shares 0.9376, 106 lit: 0.5625 and 0.6243.
    uint32_t anyRandom = 0u, anySobol = 0u;
    for (int y = 0; y < 256; ++y)
        for (int x = 0; x < 256; ++x)
        {
            const Reused pixel = Reuse({x, y}, false, false);
            anyRandom += pixel.takenRandom;
            anySobol += pixel.takenSobol;
        }
    CHECK(anyRandom == 983160u && anySobol == 983104u && Lit(double(anyRandom) / 1048576.0) == 106 && Lit(double(anySobol) / 1048576.0) == 106);
    CHECK(Near(BarSeen(106, glm::vec3{0.95f, 0.6f, 0.2f}), 0.5625, 0.00005) && Near(BarSeen(106, glm::vec3{0.3f, 0.7f, 0.95f}), 0.6243, 0.00005));
    // The elected lane adds its own count only (run b11): an eighth of the share lights 13 pixels: 0.2445 and 0.2520.
    CHECK(Lit(0.8719 / 8.0) == 13 && Near(BarSeen(13, glm::vec3{0.95f, 0.6f, 0.2f}), 0.2445, 0.00005) && Near(BarSeen(13, glm::vec3{0.3f, 0.7f, 0.95f}), 0.2520, 0.00005));
    // A bar of 98 lit pixels says the share is above 97 / 112 and at most 98 / 112: 0.866 to 0.875.
    CHECK(Near(97.0 / 112.0, 0.866, 0.0005) && Near(98.0 / 112.0, 0.875, 1e-9));
    // Question "A full bar": the share that lights the last pixel is above 111 / 112 = 0.991.
    CHECK(Near(111.0 / 112.0, 0.991, 0.0005));
}
