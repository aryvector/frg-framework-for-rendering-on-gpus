// Lesson 129's measurements on the CPU, in plain float: how far apart floats are at a few magnitudes; how often a
// shadow ray re-hits the triangle it starts on, from the computed point with tmin 0.001 and from the engine's
// OffsetRayOrigin with tmin 0; how far the offset lifts a coordinate, and so how far a scene may reach; the lift on
// both sides of 1/32; LargestMagnitudeFor's doubling with and without its stop at 1e30; and the bits of -0.0f, the
// reason Step 8 adds the steps as uint32_t; and ChooseShadowedLights against the same choice made with std::sort.
// Built and run by cpu.py (python cpu.py <your course folder> > cpu.out), with cl and your course's
// frg/src/RayTracing/ShadowRays.cpp, the file of Steps 8 to 10: cpu.out was printed with the course's answer to them,
// and yours should print the same.
#include <RayTracing/ShadowRays.hpp>

#include <algorithm>
#include <bit>
#include <cfenv>
#include <cmath>
#include <cstdio>
#include <limits>
#include <random>

using namespace FRG::RayTracing;

namespace
{
float Dot(Vec3 a, Vec3 b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
Vec3 Sub(Vec3 a, Vec3 b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
Vec3 Cross(Vec3 a, Vec3 b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
Vec3 Norm(Vec3 a) { const float l = std::sqrt(Dot(a, a)); return {a[0] / l, a[1] / l, a[2] / l}; }

// A ray against a triangle in float, Moller and Trumbore's test: the distance along the ray, or -1 for a miss.
float Hit(Vec3 o, Vec3 d, Vec3 a, Vec3 b, Vec3 c)
{
    const Vec3 e1 = Sub(b, a), e2 = Sub(c, a), p = Cross(d, e2);
    const float det = Dot(e1, p);
    if (std::fabs(det) < 1e-20f) return -1.0f;
    const float inv = 1.0f / det;
    const Vec3 t = Sub(o, a);
    const float u = Dot(t, p) * inv;
    if (u < 0.0f || u > 1.0f) return -1.0f;
    const Vec3 q = Cross(t, e1);
    const float v = Dot(d, q) * inv;
    if (v < 0.0f || u + v > 1.0f) return -1.0f;
    return Dot(e2, q) * inv;
}

// What LargestMagnitudeFor would answer without its stop at 1e30: each power of two P from 1/32 to 2^127 in turn,
// the largest under which every magnitude lifts less than the gap (the lift is largest just under P). Twice 2^127 is
// infinity, where the doubling cannot go on.
float LargestWithoutStop(float gap)
{
    float best = 0.0f;
    for (int e = -5; e <= 127; ++e)
    {
        const float P = std::ldexp(1.0f, e);
        if (!(OffsetLift(std::nextafter(P, 0.0f)) < gap)) break;
        best = P;
    }
    return best;
}
} // namespace

int main()
{
    std::printf("1. the spacing of floats, and 256 of them\n");
    for (float m : {1.0f, 1024.0f, 16384.0f, 65536.0f})
    {
        const float step = std::nextafter(m, 2.0f * m) - m;
        std::printf("    at %6.0f: one step %.9g, 256 steps %.9g\n", m, step, 256.0f * step);
    }
    std::printf("2. 20,000 shadow rays at each magnitude, leaving a random triangle about 1 across\n");
    std::printf("   that lies near it; how many hit their own triangle again\n");
    for (float mag : {1.0f, 1024.0f, 16384.0f, 65536.0f})
    {
        std::mt19937 rng(7u);
        std::uniform_real_distribution<float> U(0.0f, 1.0f);
        int rays = 0, naive = 0, offset = 0;
        while (rays < 20000)
        {
            const Vec3 a{mag * (0.5f + U(rng)), mag * (0.5f + U(rng)), mag * (0.5f + U(rng))};
            const Vec3 b{a[0] + 1.0f, a[1] + 0.3f * U(rng), a[2] + 0.3f * U(rng)};
            const Vec3 c{a[0] + 0.3f * U(rng), a[1] + 1.0f, a[2] + 0.3f * U(rng)};
            const Vec3 e1 = Sub(b, a), e2 = Sub(c, a), n = Norm(Cross(e1, e2));
            float s = U(rng), t = U(rng);
            if (s + t > 1.0f) { s = 1.0f - s; t = 1.0f - t; }
            const Vec3 p{a[0] + s * e1[0] + t * e2[0], a[1] + s * e1[1] + t * e2[1], a[2] + s * e1[2] + t * e2[2]};
            Vec3 d = Norm({U(rng) - 0.5f, U(rng) - 0.5f, U(rng) - 0.5f});
            if (Dot(d, n) < 0.0f) d = {-d[0], -d[1], -d[2]};
            if (Dot(d, n) < 0.05f) continue;                      // grazing rays left out
            ++rays;
            naive += Hit(p, d, a, b, c) > 0.001f;                 // from the point, tmin 0.001
            offset += Hit(OffsetRayOrigin(p, n), d, a, b, c) > 0.0f;   // from the offset origin, tmin 0
        }
        std::printf("    at %6.0f: tmin 0.001 %5d (%5.2f%%); the offset %d\n", mag, naive, 100.0 * naive / rays, offset);
    }
    std::printf("3. OffsetLift: how far the offset moves a coordinate, normal component 1\n");
    for (float m : {0.01f, 1.0f, 1023.4f, 1024.0f, 2048.0f, 4095.99f, 4096.0f, 16383.4f, 16384.0f, 65535.4f, 65536.0f})
        std::printf("    at %8.2f: %.9g\n", m, OffsetLift(m));
    std::printf("4. LargestMagnitudeFor: below it, every coordinate lifts less than the gap\n");
    for (float gap : {0.1f, 0.5f, 2.0f})
        std::printf("    gap %.1f: %.0f\n", gap, LargestMagnitudeFor(gap));
    std::printf("5. the lift on both sides of 1/32 (this program's float arithmetic rounds %s)\n",
                std::fegetround() == FE_TONEAREST ? "to the nearest" : "another way");
    std::printf("    just under 1/32: %.9g\n", OffsetLift(std::nextafter(kOffsetOrigin, 0.0f)));
    std::printf("    at 1/32:         %.9g\n", OffsetLift(kOffsetOrigin));
    for (float m : {0.0625f, 0.125f, 0.25f, 0.5f, 1.0f})
        std::printf("    just under %-6g %.9g\n", m, OffsetLift(std::nextafter(m, 0.0f)));
    std::printf("6. LargestMagnitudeFor, and the same loop without its stop at 1e30, as powers of two\n");
    for (float gap : {1e20f, 1e30f, 3e38f, std::numeric_limits<float>::infinity()})
        std::printf("    gap %g: 2^%d; without the stop 2^%d\n", gap, std::ilogb(LargestMagnitudeFor(gap)),
                    std::ilogb(LargestWithoutStop(gap)));
    std::printf("    the lift at the largest float, just under twice 2^127: %g\n",
                OffsetLift(std::numeric_limits<float>::max()));
    std::printf("7. the bits of -0.0f, and 256 taken from them\n");
    const int32_t bits = std::bit_cast<int32_t>(-0.0f);
    // asked without doing the sum: bits - 256 fits an int32_t only if bits is at least the smallest int32_t plus 256
    std::printf("    as an int32_t: %d, the smallest int32_t; less 256 %s an int32_t\n", bits,
                bits >= std::numeric_limits<int32_t>::min() + 256 ? "fits" : "does not fit");
    std::printf("    as a uint32_t: 0x%08X; less 256 it wraps to 0x%08X, the float %.9g\n", std::bit_cast<uint32_t>(-0.0f),
                std::bit_cast<uint32_t>(-0.0f) + uint32_t(int32_t(-256)),
                std::bit_cast<float>(std::bit_cast<uint32_t>(-0.0f) + uint32_t(int32_t(-256))));
    const Vec3 o = OffsetRayOrigin({-0.0f, 1.0f, 1.0f}, {-1.0f, 0.0f, 0.0f});
    std::printf("    OffsetRayOrigin((-0, 1, 1), (-1, 0, 0)): (%.9g, %g, %g); -kOffsetFloatScale is %.9g\n", o[0], o[1],
                o[2], -kOffsetFloatScale);
    std::printf("8. forty lights 2 from the point, a budget of 40: ChooseShadowedLights, and the same scores sorted by\n");
    std::printf("   std::sort in place of std::stable_sort; the first eight indices of each\n");
    for (const bool alternate : {false, true})
    {
        std::vector<LightCandidate> lights;
        for (uint32_t i = 0; i < 40u; ++i) lights.push_back({{2.0f, 0.0f, 0.0f}, alternate && i % 2u ? 8.0f : 4.0f});
        const std::vector<uint32_t> stable = ChooseShadowedLights(lights, {0.0f, 0.0f, 0.0f}, 40u);
        std::vector<std::pair<float, uint32_t>> bySort;
        for (uint32_t i = 0; i < 40u; ++i) bySort.push_back({lights[i].intensity / 4.0f, i});
        std::sort(bySort.begin(), bySort.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
        std::printf("    %s\n      ChooseShadowedLights:", alternate ? "intensities 4, 8, 4, 8, ...:" : "every intensity 4:");
        for (int k = 0; k < 8; ++k) std::printf(" %u", stable[k]);
        std::printf("\n      std::sort:           ");
        bool same = true;
        for (uint32_t k = 0; k < 40u; ++k) same = same && bySort[k].second == stable[k];
        for (int k = 0; k < 8; ++k) std::printf(" %u", bySort[k].second);
        std::printf("   (%s)\n", same ? "all 40 in the same order" : "not in the same order");
    }
    return 0;
}
