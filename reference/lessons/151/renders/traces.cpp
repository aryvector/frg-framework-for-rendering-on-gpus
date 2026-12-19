// Lesson 151's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 151 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/PathTracing/Denoiser.cpp), which is linked first, so the answer's
// definitions are what runs. Nothing here needs a GPU: the six functions are arithmetic on the CPU. The noise case uses
// Lesson 139's Rng, PcgHash and NextFloat from the reference engine, as the test "One pass cuts independent noise" does.
#include <PathTracing/Denoiser.hpp>
#include <PathTracing/Random.hpp>
#include "trace_support.hpp"

#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

using namespace FRG::RayTracing;
using namespace FRG::PathTracing;

namespace
{
bool Near(double a, double b, double within) { return std::fabs(a - b) <= within; }
} // namespace

// ---- Steps 1 to 3: the kernel's arithmetic, one row averaged, the reach, the guides figure
TRACE(byhand_part1)
{
    // Step 1: a row of five noisy values around 0.5, averaged with the five 1D taps, comes out 0.5; a plain mean 0.44
    const float row[5] = {0.2f, 0.7f, 0.5f, 0.4f, 0.4f};
    float avg = 0.0f;
    for (int k = 0; k < 5; ++k) avg += kB3Spline[size_t(k)] * row[k];
    CHECK(Near(avg, 0.5, 1e-6));
    CHECK(Near(kB3Spline[0] * row[0], 0.0125, 1e-7) && Near(kB3Spline[1] * row[1], 0.175, 1e-7) && Near(kB3Spline[2] * row[2], 0.1875, 1e-7));
    CHECK(Near(kB3Spline[3] * row[3], 0.1, 1e-7) && Near(kB3Spline[4] * row[4], 0.025, 1e-7));
    CHECK(Near((row[0] + row[1] + row[2] + row[3] + row[4]) / 5.0, 0.44, 1e-6) && 1 + 16 + 36 + 16 + 1 == 70 && 70.0 / 256.0 == 0.2734375);
    // the 1D taps sum to 1; their squares to 0.2734375; the 2D kernel's squares to 0.0748; the spread keeps 0.273
    float sum1 = 0.0f, sq1 = 0.0f;
    for (float t : kB3Spline) { sum1 += t; sq1 += t * t; }
    CHECK(sum1 == 1.0f && sq1 == 0.2734375f);
    double sq2 = 0.0;
    for (int dy = -2; dy <= 2; ++dy) for (int dx = -2; dx <= 2; ++dx) sq2 += double(ATrousWeight(dx, dy)) * ATrousWeight(dx, dy);
    CHECK(Near(sq2, 0.0748, 0.00005) && Near(std::sqrt(sq2), 0.273, 0.0005));
    // the kernel figure: 36/256 at the centre, 1/256 at the corners, 256/256 in all
    CHECK(ATrousWeight(0, 0) * 256.0f == 36.0f && ATrousWeight(-2, 2) * 256.0f == 1.0f && ATrousWeight(1, 0) * 256.0f == 24.0f);
    // Step 2: five passes reach 4 x (1 + 2 + 4 + 8 + 16) + 1 = 125 pixels, for 5 x 25 = 125 reads, not 125 x 125
    uint32_t reach = 1u;
    for (uint32_t i = 0; i < 5u; ++i) reach += 4u * ATrousStepWidth(i);
    CHECK(reach == 125u && 5u * 25u == 125u && 125u * 125u == 15625u);
    // Step 3, the guides figure: the box's top 1.45 against the floor 2.0 on a flat surface: 0.55 / 1e-4 = 5,500
    CHECK(Near(0.55 / 1e-4, 5500.0, 1e-6) && DepthWeight(1.45f, 2.0f, 0.0f, 1.0f, 1.0f) == 0.0f);
    CHECK(Near(DepthWeight(1.0f, 1.3f, 0.1f, 3.0f, 1.0f), std::exp(-1.0), 1e-5));
    const float t8 = 8.0f * 3.14159265f / 180.0f;
    CHECK(Near(std::cos(t8), 0.99027, 0.000005) && Near(std::pow(0.99027, 128.0), 0.286, 0.0005) && Near(NormalWeight(Vec3{0.0f, 1.0f, 0.0f}, Vec3{std::sin(t8), std::cos(t8), 0.0f}, 128.0f), 0.286, 0.0005));
}

// ---- Step 5: arithmetic behind the bullets
TRACE(byhand_step5)
{
    // gaps 1 to 5 reach 4 x 15 + 1 = 61 pixels
    CHECK(4u * (1u + 2u + 3u + 4u + 5u) + 1u == 61u);
    // gap 16 in a band 64 columns wide (and 128 rows tall): every pixel has a tap column outside; a corner 16 of 25 taps
    bool everyOne = true;
    for (int x = 0; x < 64; ++x)
    {
        bool outside = false;
        for (int dx = -2; dx <= 2; ++dx) outside = outside || x + 16 * dx < 0 || x + 16 * dx >= 64;
        everyOne = everyOne && outside;
    }
    CHECK(everyOne);
    int out = 0;
    for (int dy = -2; dy <= 2; ++dy) for (int dx = -2; dx <= 2; ++dx) out += (16 * dx < 0 || 16 * dy < 0) ? 1 : 0;
    CHECK(out == 16);
}

// ---- Step 11's figure: 42 bytes a pixel
TRACE(byhand_step6)
{
    CHECK(16u + 8u + 8u + 2u + 8u == 42u);
}

// ---- Step 8
TRACE(step8)
{
    uint32_t g0 = ATrousStepWidth(0u);   // g0: 1
    CHECK(g0 == 1u);
    uint32_t g4 = ATrousStepWidth(4u);   // g4: 16, the fifth pass's gap
    CHECK(g4 == 16u);
    WRONG("gaps_plus_one", g4 == 5u);
    float centre = ATrousWeight(0, 0);   // centre: 0.140625, 3/8 x 3/8
    CHECK(centre == 0.140625f && centre == kB3Spline[2] * kB3Spline[2]);
    float corner = ATrousWeight(2, -2);  // corner: 0.00390625, 1/16 x 1/16
    CHECK(corner == 0.00390625f);
    float past = ATrousWeight(3, 0);     // past: 0, outside the 5 x 5 footprint
    CHECK(past == 0.0f);
    WRONG("edge_weight_outside", past == 0.0234375f);
}

TRACE(byhand_step8)
{
    // further cases: (1, 0) is 1/4 x 3/8; (0, -3) is 0; the 25 weights sum to 1
    CHECK(ATrousWeight(1, 0) == 0.09375f && ATrousWeight(0, -3) == 0.0f && ATrousWeight(-3, -3) == 0.0f);
    float sum = 0.0f;
    for (int dy = -2; dy <= 2; ++dy) for (int dx = -2; dx <= 2; ++dx) sum += ATrousWeight(dx, dy);
    CHECK(sum == 1.0f);
    // By hand: the gaps of passes 0 to 4
    CHECK(ATrousStepWidth(1u) == 2u && ATrousStepWidth(2u) == 4u && ATrousStepWidth(3u) == 8u);
    // the edge's weight 1/16 x 3/8
    CHECK(0.0625f * 0.375f == 0.0234375f);
    // the reminder: 3u << 2 is 12
    CHECK((3u << 2) == 12u);
}

// ---- Step 9
TRACE(step9)
{
    float same = DepthWeight(2.0f, 2.0f, 0.0f, 3.0f, 1.0f);    // same: 1, no change at all
    CHECK(same == 1.0f);
    WRONG("no_floor", std::isnan(same));
    float slope = DepthWeight(1.0f, 1.3f, 0.1f, 3.0f, 1.0f);   // slope: 0.368, 1 / e: the change 0.3 is what the slope explains
    CHECK(Near(slope, 0.368, 0.0005) && Near(slope, std::exp(-1.0), 1e-5));
    WRONG("diff_signed", Near(slope, 2.718, 0.0005));
    float edge = DepthWeight(1.0f, 1.3f, 0.0f, 3.0f, 1.0f);    // edge: 0: on a flat surface 0.3 is 3,000 times the floor
    CHECK(edge == 0.0f && Near(0.3 / 1e-4, 3000.0, 1e-6));
    Vec3 up{0.0f, 1.0f, 0.0f};                                  // up: a normal facing straight up
    CHECK(up[0] == 0.0f && up[1] == 1.0f && up[2] == 0.0f);
    float alike = NormalWeight(up, up, 128.0f);                 // alike: 1
    CHECK(alike == 1.0f);
    float back = NormalWeight(up, Vec3{0.0f, -1.0f, 0.0f}, 1.0f);   // back: 0: the dot product -1, clamped to 0
    CHECK(back == 0.0f);
    WRONG("normal_abs", back == 1.0f);
}

TRACE(byhand_step9)
{
    // further cases
    const float other = DepthWeight(1.0f, 1.3f, -0.1f, 3.0f, 1.0f);
    CHECK(Near(other, 0.368, 0.0005));
    WRONG("gradient_signed", other == 0.0f);
    const float sigma2 = DepthWeight(1.0f, 1.3f, 0.1f, 3.0f, 2.0f);
    CHECK(Near(sigma2, 0.607, 0.0005) && Near(sigma2, std::exp(-0.5), 1e-5));
    WRONG("sigma_left_out", Near(sigma2, 0.368, 0.0005));
    const Vec3 up{0.0f, 1.0f, 0.0f};
    CHECK(Near(NormalWeight(up, Vec3{0.8660254f, 0.5f, 0.0f}, 1.0f), 0.5, 1e-6));
    CHECK(NormalWeight(up, Vec3{1.0f, 0.0f, 0.0f}, 1.0f) == 0.0f);
    const float t8 = 8.0f * 3.14159265f / 180.0f;
    const float tilted = NormalWeight(up, Vec3{std::sin(t8), std::cos(t8), 0.0f}, 128.0f);
    CHECK(Near(tilted, 0.286, 0.0005));
    WRONG("normal_no_power", Near(tilted, 0.990, 0.0005));
    // the reminder: a Vec3 is three floats, read by index
    const Vec3 v{0.5f, 0.25f, 2.0f};
    CHECK(v[1] == 0.25f && v.size() == 3u);
}

// ---- Step 10
TRACE(step10)
{
    std::vector<float> ramp{0, 1, 2, 3, 4, 5, 6, 7};   // ramp: one row of 8 pixels, 0 to 7
    CHECK(ramp.size() == 8u && ramp[7] == 7.0f);
    std::vector<float> out(8);                         // out: 8 pixels, all 0
    CHECK(out.size() == 8u && out[0] == 0.0f);
    ATrousIteration(ramp, out, 8u, 1u, 0u, nullptr);   // out: 0.545 1.133 2 3 4 5 5.867 6.455
    CHECK(Near(out[0], 6.0 / 11.0, 1e-6) && Near(out[0], 0.545, 0.0005) && Near(out[1], 1.133, 0.0005));
    CHECK(Near(out[2], 2.0, 1e-6) && Near(out[3], 3.0, 1e-6) && Near(out[4], 4.0, 1e-6) && Near(out[5], 5.0, 1e-6));
    CHECK(Near(out[6], 5.867, 0.0005) && Near(out[7], 6.455, 0.0005) && Near(out[7], 7.0 - 6.0 / 11.0, 1e-6));
    WRONG("clamped", Near(out[0], 0.375, 1e-6));
}

TRACE(step10_edge)
{
    const uint32_t w = 16u, h = 8u;                                                              //~
    std::vector<float> v(w * h, 0.0f), depth(w * h, 1.0f), gradient(w * h, 0.0f);              //~
    std::vector<Vec3> normal(w * h, Vec3{0.0f, 1.0f, 0.0f});                                    //~
    for (uint32_t y = 0; y < h; ++y) for (uint32_t x = 8; x < w; ++x) { v[y * w + x] = 1.0f; depth[y * w + x] = 2.0f; }   //~
    DenoiserGuides guides{depth, normal, gradient, 1.0f, 128.0f};   // guides: the image's depths, normals, gradients; sigmas 1 and 128
    CHECK(guides.depth.size() == 128u && guides.sigmaDepth == 1.0f && guides.sigmaNormal == 128.0f);
    std::vector<float> blurred(16 * 8), kept(16 * 8);                // two outputs, all 0
    CHECK(blurred.size() == 128u && kept.size() == 128u && kept[0] == 0.0f);
    ATrousIteration(v, blurred, 16u, 8u, 1u, nullptr);   // blurred at (7, 3): 0.3125   at (8, 3): 0.6875
    CHECK(Near(blurred[3 * 16 + 7], 0.3125, 1e-6) && Near(blurred[3 * 16 + 8], 0.6875, 1e-6));
    ATrousIteration(v, kept, 16u, 8u, 1u, &guides);      // kept at (7, 3): 0        at (8, 3): 1
    CHECK(kept[3 * 16 + 7] == 0.0f && kept[3 * 16 + 8] == 1.0f);
    WRONG("guides_ignored", Near(kept[3 * 16 + 7], 0.3125, 1e-6) && Near(kept[3 * 16 + 8], 0.6875, 1e-6));
    WRONG("self_compared", Near(kept[3 * 16 + 7], 0.3125, 1e-6) && Near(kept[3 * 16 + 8], 0.6875, 1e-6));
}

TRACE(byhand_step10)
{
    // the blurred edge, by hand: columns 3, 5, 7, 9, 11 hold 0 0 0 1 1: 1/4 + 1/16; columns 4 ... 12: 3/8 + 1/4 + 1/16
    CHECK(0.25 + 0.0625 == 0.3125 && 0.375 + 0.25 + 0.0625 == 0.6875);
    // a flat 0.42 stays 0.42 everywhere, unguided and guided, passes 0 to 3; at a corner the weights used are (11/16)^2
    const uint32_t w = 20u, h = 12u;
    std::vector<float> flat(w * h, 0.42f), depth(w * h, 1.0f), gradient(w * h, 0.0f), o(w * h);
    std::vector<Vec3> normal(w * h, Vec3{0.0f, 1.0f, 0.0f});
    const DenoiserGuides g{depth, normal, gradient, 1.0f, 128.0f};
    bool stays = true;
    for (uint32_t it = 0; it < 4u; ++it)
    {
        ATrousIteration(flat, o, w, h, it, nullptr);
        for (float x : o) stays = stays && Near(x, 0.42, 1e-6);
        ATrousIteration(flat, o, w, h, it, &g);
        for (float x : o) stays = stays && Near(x, 0.42, 1e-6);
    }
    CHECK(stays);
    WRONG("not_divided", !stays);
    float used = 0.0f;
    for (int dy = 0; dy <= 2; ++dy) for (int dx = 0; dx <= 2; ++dx) used += ATrousWeight(dx, dy);
    CHECK(Near(used, (11.0 / 16.0) * (11.0 / 16.0), 1e-7) && Near(used, 0.4727, 0.00005));
    CHECK(Near(0.42 * used, 0.199, 0.0005));
    ATrousIteration(flat, o, w, h, 0u, nullptr);
    WRONG("not_divided", Near(o[0], 0.199, 0.0005));
    // off by one: in the NaN-padded flat image, 20 x 12, pass 0, the bottom two rows read the NaN after the image
    {
        const float nan = std::numeric_limits<float>::quiet_NaN();
        std::vector<float> pad(512u + w * h + 512u, nan), po(w * h);
        for (uint32_t i = 0; i < w * h; ++i) pad[512u + i] = 0.42f;
        ATrousIteration(std::span<const float>(pad.data() + 512u, w * h), po, w, h, 0u, nullptr);
        bool rowsOk = true, lastNan = true;
        for (uint32_t y = 0; y < h; ++y) for (uint32_t x = 0; x < w; ++x)
        {
            const bool past = y >= h - 2u || (y == h - 3u && x >= w - 2u);   // a tap lands one row past the last
            if (!past) rowsOk = rowsOk && Near(po[y * w + x], 0.42, 1e-6);
            else lastNan = lastNan && std::isnan(po[y * w + x]);
        }
        bool allOk = true;                                                // the answer: every pixel 0.42, no NaN anywhere
        for (float x : po) allOk = allOk && Near(x, 0.42, 1e-6);
        CHECK(allOk && rowsOk);
        WRONG("off_by_one", rowsOk && lastNan);
    }
    // clamped, the ramp's left end: 0 counted three times: (0 x (1/16 + 1/4 + 3/8) + 1 x 1/4 + 2 x 1/16) / 1
    CHECK(0.25 + 2.0 / 16.0 == 0.375);
    // one unguided pass over unit noise, the test's own input: variance 0.0758 here, 0.0748 by the arithmetic
    const uint32_t n = 256u;
    std::vector<float> in(n * n), out(n * n);
    Rng rng{PcgHash(122u)};
    for (float& x : in) x = (NextFloat(rng) - 0.5f) * std::sqrt(12.0f);
    ATrousIteration(in, out, n, n, 0u, nullptr);
    double s = 0, q = 0; int c = 0;
    for (uint32_t y = 4; y < n - 4; ++y) for (uint32_t x = 4; x < n - 4; ++x) { const double val = out[y * n + x]; s += val; q += val * val; ++c; }
    const double var = q / c - (s / c) * (s / c);
    CHECK(Near(var, 0.0758, 0.00005) && Near(0.2734375 * 0.2734375, 0.0748, 0.00005) && std::fabs(var - 0.0748) <= 0.05 * 0.0748);
    // Deeper: an infinite gradient makes the centre's own depth weight NaN (0 x infinity), and a zero normal its normal weight 0
    CHECK(std::isnan(DepthWeight(1.0f, 1.0f, std::numeric_limits<float>::infinity(), 0.0f, 1.0f)));
    CHECK(std::isnan(DepthWeight(1.0f, 1.0f, 0.0f, 0.0f, 0.0f)));
    CHECK(NormalWeight(Vec3{0.0f, 0.0f, 0.0f}, Vec3{0.0f, 0.0f, 0.0f}, 128.0f) == 0.0f);
    // Deeper, the GPU's tolerance: 128 x 2^-21 x ln 2
    CHECK(Near(128.0 * std::ldexp(1.0, -21) * std::log(2.0), 0.000042, 0.0000005));
    // Deeper: exp2's own 3 + 2|x| ulp at x = 128 log2(cos 8 degrees) = -1.81: 6.6 ulp, under 1e-6 of the weight
    const double x8 = 128.0 * std::log2(std::cos(8.0 * 3.14159265358979 / 180.0));
    CHECK(Near(x8, -1.81, 0.005) && Near(3.0 + 2.0 * std::fabs(x8), 6.6, 0.05) && (3.0 + 2.0 * std::fabs(x8)) * std::ldexp(1.0, -23) < 1e-6);
}

// ---- Step 11
TRACE(step11)
{
    DenoiserPlan d = PlanDenoiser({1920u, 1080u}, 5u);   // d.extent: 1920 x 1080   d.iterations: 5   d.stepWidths: 1 2 4 8 16 0 0 0
    CHECK(d.extent.width == 1920u && d.extent.height == 1080u && d.iterations == 5u);
    CHECK(d.stepWidths[0] == 1u && d.stepWidths[1] == 2u && d.stepWidths[2] == 4u && d.stepWidths[3] == 8u && d.stepWidths[4] == 16u);
    CHECK(d.stepWidths[5] == 0u && d.stepWidths[6] == 0u && d.stepWidths[7] == 0u);
    WRONG("all_gaps", d.stepWidths[5] == 32u);
    uint64_t ping = d.pingPongBytes;                     // ping: 33177600, 2,073,600 pixels x 16 bytes
    CHECK(ping == 33177600u && 1920u * 1080u == 2073600u && 2073600u * 16u == 33177600u);
    uint64_t total = d.totalBytes;                       // total: 87091200, 42 bytes a pixel
    CHECK(total == 87091200u && 2073600u * 42u == 87091200u);
    uint32_t capped = PlanDenoiser({1920u, 1080u}, 12u).iterations;   // capped: 8
    CHECK(capped == 8u);
    uint64_t huge = PlanDenoiser({65536u, 65536u}, 5u).totalBytes;    // huge: 180388626432, 4,294,967,296 pixels x 42
    CHECK(huge == 180388626432ull && 65536ull * 65536ull == 4294967296ull && 4294967296ull * 42ull == 180388626432ull);
    WRONG("pixels32", huge == 0u);
}

TRACE(byhand_step11)
{
    // the rest of the plan at 1080p: 16,588,800 for the history, the moments and the guides each, 4,147,200 for the length
    const DenoiserPlan d = PlanDenoiser({1920u, 1080u}, 5u);
    CHECK(d.historyBytes == 16588800u && d.momentsBytes == 16588800u && d.guideBytes == 16588800u && d.historyLengthBytes == 4147200u);
    // 32 bits: 65,536 x 65,536 is 2^32, which wraps to 0
    const uint32_t a = 65536u;
    CHECK(uint32_t(a * a) == 0u);
    // 4K: 8,294,400 pixels x 42 bytes
    CHECK(PlanDenoiser({3840u, 2160u}, 5u).totalBytes == 348364800u && 3840u * 2160u == 8294400u);
    // a format's bytes a pixel: RGBA16F 4 x 2, RG32F 2 x 4, R16_UINT 2, R32F + RG16 4 + 4
    CHECK(4u * 2u == 8u && 2u * 4u == 8u && 1u * 2u == 2u && 4u + 2u * 2u == 8u);
    // the reminder: a default DenoiserPlan: every gap 0, 5 passes
    const DenoiserPlan fresh;
    CHECK(fresh.stepWidths[0] == 0u && fresh.stepWidths[7] == 0u && fresh.iterations == 5u && fresh.totalBytes == 0u);
}
