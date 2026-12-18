// Lesson 129 · Traced shadow integration: shadow rays that start off their surface at any distance from the origin
#include "GpuKit.hpp"
#include "Test129Spirv.hpp"
#include "TestSupport.hpp"
#include <RayTracing/AccelerationInputs.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/ShadowRays.hpp>
#include <bit>
#include <cmath>
#include <cstring>
#include <limits>
#include <random>
#include <string>
#include <vector>

using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Descriptors;
using namespace FRG::Pipelines;
using namespace FRG::RayTracing;

namespace
{
float Dot(Vec3 a, Vec3 b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
Vec3 Sub(Vec3 a, Vec3 b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
Vec3 Cross(Vec3 a, Vec3 b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
Vec3 Norm(Vec3 a) { const float l = std::sqrt(Dot(a, a)); return {a[0] / l, a[1] / l, a[2] / l}; }
float Steps(float from, int32_t steps) { return std::bit_cast<float>(std::bit_cast<int32_t>(from) + steps); }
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
// Whether any device offers the three extensions a ray query needs, asked with plain Vulkan.
bool RayQueriesOffered()
{
    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO; app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO; info.pApplicationInfo = &app;
    VkInstance instance = VK_NULL_HANDLE;
    if (vkCreateInstance(&info, nullptr, &instance) != VK_SUCCESS) return false;
    uint32_t n = 0u;
    vkEnumeratePhysicalDevices(instance, &n, nullptr);
    std::vector<VkPhysicalDevice> devices(n);
    vkEnumeratePhysicalDevices(instance, &n, devices.data());
    bool any = false;
    for (VkPhysicalDevice d : devices)
    {
        uint32_t e = 0u;
        vkEnumerateDeviceExtensionProperties(d, nullptr, &e, nullptr);
        std::vector<VkExtensionProperties> exts(e);
        vkEnumerateDeviceExtensionProperties(d, nullptr, &e, exts.data());
        int found = 0;
        for (const auto& x : exts)
            for (const char* want : {VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME, VK_KHR_RAY_QUERY_EXTENSION_NAME,
                                     VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME})
                found += std::strcmp(x.extensionName, want) == 0;
        any = any || found == 3;
    }
    vkDestroyInstance(instance, nullptr);
    return any;
}
} // namespace

TEST_SUITE("L129") {

FRG_TEST("Near the origin, the offset is a small fixed amount",
         "Under 1/32, float steps are too fine to leave a surface, so each coordinate moves by n / 65536 instead: "
         "Wächter and Binder's constants.",
         "Where |p| < kOffsetOrigin, p + kOffsetFloatScale * n, for each coordinate.")
{
    const Vec3 o = OffsetRayOrigin({0.01f, 0.0f, -0.02f}, {1.0f, 0.0f, 0.0f});
    CHECK(o[0] == 0.01f + kOffsetFloatScale);
    CHECK(o[1] == 0.0f);
    CHECK(o[2] == -0.02f);
}

FRG_TEST("Far away, the offset is float steps: 256 per unit of the normal",
         "At 16,384 one float step is 0.002; a fixed epsilon smaller than that moves nothing. Adding to the bit "
         "pattern moves a number of steps, whatever the magnitude.",
         "int32_t of = int32_t(kOffsetIntScale * n); add it to the coordinate's bits.")
{
    const Vec3 o = OffsetRayOrigin({16384.0f, 100.0f, 65536.0f}, {0.0f, 0.0f, 1.0f});
    CHECK(o[2] == Steps(65536.0f, 256));
    CHECK(o[0] == 16384.0f);
    CHECK(o[1] == 100.0f);
    const Vec3 h = OffsetRayOrigin({1000.0f, 0.0f, 0.0f}, {0.5f, 0.0f, 0.0f});
    CHECK(h[0] == Steps(1000.0f, 128));
    // 256 x 0.6 is 153.6: the conversion to int32_t truncates it to 153 steps, where rounding would give 154.
    CHECK(OffsetRayOrigin({1000.0f, 0.0f, 0.0f}, {0.6f, 0.0f, 0.0f})[0] == Steps(1000.0f, 153));
    // kOffsetOrigin itself is not under kOffsetOrigin: from there on, float steps.
    CHECK(OffsetRayOrigin({kOffsetOrigin, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f})[0] == Steps(kOffsetOrigin, 256));
    CHECK(OffsetRayOrigin({-kOffsetOrigin, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f})[0] == Steps(-kOffsetOrigin, 256));
}

FRG_TEST("A negative coordinate moves the way the normal points",
         "For a negative number, adding to the bits moves away from zero. So the step is added "
         "when the normal points away from zero, and subtracted when it points towards it.",
         "(p < 0) ? -of : of")
{
    CHECK(OffsetRayOrigin({-16384.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f})[0] == Steps(-16384.0f, 256));
    CHECK(OffsetRayOrigin({-16384.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f})[0] == Steps(-16384.0f, -256));
    CHECK(OffsetRayOrigin({-16384.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f})[0] > -16384.0f);
}

FRG_TEST("The offset point is on the normal's side, at every magnitude",
         "From a thousandth to a hundred thousand, the origin must move off the surface in the "
         "direction of the normal.",
         "Both branches move each coordinate the way its normal component points.")
{
    std::mt19937 rng(100u);
    std::uniform_real_distribution<float> u(-1.0f, 1.0f);
    for (float mag : {0.001f, 0.02f, 1.0f, 1000.0f, 16384.0f, 100000.0f})
        for (int i = 0; i < 200; ++i) {
            const Vec3 p{mag * u(rng), mag * u(rng), mag * u(rng)};
            const Vec3 n = Norm({u(rng), u(rng), u(rng)});
            const Vec3 o = OffsetRayOrigin(p, n);
            const double moved = double(o[0] - p[0]) * n[0] + double(o[1] - p[1]) * n[1] + double(o[2] - p[2]) * n[2];
            CHECK(moved > 0.0);
        }
}

FRG_TEST("Rays from the offset origin never hit their own triangle",
         "Measured on the CPU (renders/cpu.out): rays leaving triangles far from the origin hit their own triangle "
         "again from the computed point with tmin 0.001, 20.79% of them at 16,384 and 41.05% at 65,536; from the offset "
         "origin with tmin 0, none.",
         "Trace from OffsetRayOrigin(p, n) with tmin = 0.")
{
    std::mt19937 rng(7u);
    std::uniform_real_distribution<float> U(0.0f, 1.0f);
    int selfHits = 0, rays = 0;
    for (float mag : {16384.0f, 65536.0f})
        for (int i = 0; i < 2000; ++i) {
            const Vec3 a{mag * (0.5f + U(rng)), mag * (0.5f + U(rng)), mag * (0.5f + U(rng))};
            const Vec3 b{a[0] + 1.0f, a[1] + 0.3f * U(rng), a[2] + 0.3f * U(rng)}, c{a[0] + 0.3f * U(rng), a[1] + 1.0f, a[2] + 0.3f * U(rng)};
            const Vec3 e1 = Sub(b, a), e2 = Sub(c, a), n = Norm(Cross(e1, e2));
            float s = U(rng), t = U(rng); if (s + t > 1.0f) { s = 1.0f - s; t = 1.0f - t; }
            const Vec3 p{a[0] + s * e1[0] + t * e2[0], a[1] + s * e1[1] + t * e2[1], a[2] + s * e1[2] + t * e2[2]};
            Vec3 d = Norm({U(rng) - 0.5f, U(rng) - 0.5f, U(rng) - 0.5f});
            if (Dot(d, n) < 0.0f) d = {-d[0], -d[1], -d[2]};
            if (Dot(d, n) < 0.05f) continue;                          // near-grazing: another problem
            ++rays;
            if (Hit(OffsetRayOrigin(p, n), d, a, b, c) > 0.0f) ++selfHits;
        }
    CHECK(rays > 3000);
    CHECK(selfHits == 0);
}

FRG_TEST("The offset's lift grows with the coordinate",
         "256 float steps are 0.03125 at 1,024, 0.5 at 16,384 and 2 at 65,536; on the course's GPU an arrow 0.1 above "
         "a floor at 16,384 cast no shadow, its origins 0.25 above the floor. Under 1/32 the lift is the fixed 1/65536.",
         "kOffsetFloatScale under kOffsetOrigin; otherwise the float 256 steps up from the magnitude, less the magnitude.")
{
    CHECK(OffsetLift(1024.0f) == 0.03125f);
    CHECK(OffsetLift(16383.4f) == 0.25f);
    CHECK(OffsetLift(16384.0f) == 0.5f);
    CHECK(OffsetLift(65536.0f) == 2.0f);
    CHECK(OffsetLift(0.01f) == kOffsetFloatScale);
    CHECK(OffsetLift(-16384.0f) == 0.5f);
    CHECK(OffsetLift(kOffsetOrigin) == 256.0f * std::ldexp(1.0f, -28));     // 1/32 itself: 256 steps of 2^-28, not 1/65536
}

FRG_TEST("Steps that cross a power of two lift further",
         "Just under 4,096, the 256 steps start at 2^-12 apart and cross 4,096 into steps 2^-11 apart: one step of the "
         "first and 255 of the second, 511 / 4,096. A lift taken as 256 times the spacing at the magnitude would say "
         "0.0625 there.",
         "Add 256 to the magnitude's bits and subtract: the steps are counted wherever they land.")
{
    CHECK(OffsetLift(std::nextafter(4096.0f, 0.0f)) == 511.0f / 4096.0f);
    CHECK(OffsetLift(4095.99f) > 0.1f);
    CHECK(OffsetLift(4095.99f) < 0.125f);
    CHECK(OffsetLift(2048.0f) == 0.0625f);
}

FRG_TEST("The largest magnitude keeps the lift under the contact distance",
         "For a 0.1 contact distance: every coordinate under 2,048 lifts by less; under 4,096 they do not all: 4,095.99 "
         "lifts 0.115, the float just under 4,096 lifts 511/4,096, about 0.1248, and an occluder 0.1 above a surface stops "
         "shadowing it there. A gap of 0.5 allows 16,384; of 2, 65,536. A NaN gap allows nothing.",
         "The largest power of two P with OffsetLift(m) < gap for every m under it: the lift is largest just under P.")
{
    CHECK(LargestMagnitudeFor(0.1f) == 2048.0f);
    CHECK(LargestMagnitudeFor(0.5f) == 16384.0f);
    CHECK(LargestMagnitudeFor(2.0f) == 65536.0f);
    CHECK(LargestMagnitudeFor(1e-6f) == 0.0f);
    CHECK(LargestMagnitudeFor(2e-5f) == 0.5f);                                     // where the doubling starts
    CHECK(LargestMagnitudeFor(std::numeric_limits<float>::quiet_NaN()) == 0.0f);   // not under a NaN: no magnitude keeps it
    CHECK(LargestMagnitudeFor(511.0f / 4096.0f) == 2048.0f);              // a lift equal to the gap is not under it
    for (float gap : {0.01f, 0.1f, 0.3f, 1.0f}) {
        const float P = LargestMagnitudeFor(gap);
        CHECK(OffsetLift(std::nextafter(P, 0.0f)) < gap);                   // every magnitude under P: under the gap
        CHECK(OffsetLift(std::nextafter(2.0f * P, 0.0f)) >= gap);          // under the next power of two: not
    }
}

FRG_TEST("A shadow ray points at the light and stops just short of it",
         "tmin 0 from the offset origin; tmax the light's distance times (1 - 1e-4), so geometry at the light itself, "
         "a bulb or an emissive quad, does not shadow its own light.",
         "direction = normalise(light - origin); tmax = distance * (1 - 1e-4).")
{
    const ShadowRay r = MakeShadowRay({0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 10.0f});
    CHECK(r.tmin == 0.0f);
    CHECK(std::fabs(Dot(r.direction, r.direction) - 1.0f) < 1e-5f);
    CHECK(r.direction[2] > 0.999f);
    const Vec3 toLight = Sub({0.0f, 0.0f, 10.0f}, r.origin);
    const float dist = std::sqrt(Dot(toLight, toLight));          // from the ray's own origin, not from p
    CHECK(r.tmax < dist);                                          // stops before the light
    CHECK(r.tmax > dist * 0.9998f);                                // but only just
}

FRG_TEST("The direction and the distance are taken from the offset origin",
         "At 65,536 the origin is lifted 2 off the surface. A light 10 above the surface is 8 above the origin: the ray "
         "must stop just short of 8, or it reaches past the light by the lift.",
         "Take the direction and the distance from ray.origin to the light, not from p.")
{
    const Vec3 p{65536.0f, 65536.0f, 65536.0f};
    const ShadowRay r = MakeShadowRay(p, {0.0f, 0.0f, 1.0f}, {65536.0f, 65536.0f, 65546.0f});
    CHECK(r.origin[2] == 65538.0f);
    CHECK(r.direction[2] == 1.0f);
    CHECK(r.tmax == 8.0f * (1.0f - 1e-4f));
    // A light off to the side: 6 across and 10 up from p is 6 across and 8 up from the origin, a direction (0.6, 0, 0.8),
    // not p's (0.51, 0, 0.86).
    const ShadowRay side = MakeShadowRay(p, {0.0f, 0.0f, 1.0f}, {65542.0f, 65536.0f, 65546.0f});
    CHECK(std::fabs(side.direction[0] - 0.6f) < 1e-6f);
    CHECK(std::fabs(side.direction[2] - 0.8f) < 1e-6f);
    CHECK(side.tmax == 10.0f * (1.0f - 1e-4f));
    // A light at the origin itself: no direction to it, so the normal, and a ray of length 0.
    const ShadowRay at = MakeShadowRay(p, {0.0f, 0.0f, 1.0f}, OffsetRayOrigin(p, {0.0f, 0.0f, 1.0f}));
    CHECK(at.direction == Vec3{0.0f, 0.0f, 1.0f});
    CHECK(at.tmax == 0.0f);
}

FRG_TEST("A light behind the surface gets its origin on the light's side",
         "A two-sided surface, a leaf or a sheet, lit from behind: the origin must move towards the light, or the ray "
         "starts on the wrong side of the surface and meets it at once.",
         "If dot(n, light - p) < 0, offset along -n.")
{
    const Vec3 p{0.0f, 0.0f, 0.0f};
    const ShadowRay r = MakeShadowRay(p, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, -10.0f});
    CHECK(r.origin[2] < 0.0f);
    CHECK(r.direction[2] < -0.999f);
    const ShadowRay edge = MakeShadowRay(p, {0.0f, 0.0f, 1.0f}, {10.0f, 0.0f, 0.0f});   // in the surface's plane: not behind it
    CHECK(edge.origin[2] > 0.0f);
}

FRG_TEST("The shadowed lights are those that contribute most",
         "With a budget of two shadow rays and three lights, trace the two with the largest "
         "intensity / distance squared: here 4 at distance 1 (4) and 1 at distance 1 (1), not 10 at distance 5 (0.4).",
         "Score each light, sort by score, keep the first budget.")
{
    const std::vector<LightCandidate> lights = {{{1, 0, 0}, 1.0f}, {{5, 0, 0}, 10.0f}, {{0, 1, 0}, 4.0f}};
    CHECK(ChooseShadowedLights(lights, {0, 0, 0}, 2u) == std::vector<uint32_t>{2u, 0u});
}

FRG_TEST("Equal contributions go to the lower index",
         "Equal lights go in index order, whatever the sort's own algorithm would do with them, so every platform "
         "shadows the same lights.",
         "Sort stably, or break ties by index.")
{
    const std::vector<LightCandidate> lights = {{{2, 0, 0}, 4.0f}, {{0, 2, 0}, 4.0f}, {{0, 0, 2}, 4.0f}};
    CHECK(ChooseShadowedLights(lights, {0, 0, 0}, 2u) == std::vector<uint32_t>{0u, 1u});
    const std::vector<LightCandidate> forty(40u, LightCandidate{{2.0f, 0.0f, 0.0f}, 4.0f});   // forty alike
    std::vector<uint32_t> inOrder;
    for (uint32_t i = 0; i < 40u; ++i) inOrder.push_back(i);
    CHECK(ChooseShadowedLights(forty, {0, 0, 0}, 40u) == inOrder);
    std::vector<LightCandidate> twoScores;   // forty of two scores: a sort's own order shows
    for (uint32_t i = 0; i < 40u; ++i) twoScores.push_back(LightCandidate{{2.0f, 0.0f, 0.0f}, i % 2u ? 8.0f : 4.0f});
    std::vector<uint32_t> oddsThenEvens;
    for (uint32_t i = 1; i < 40u; i += 2) oddsThenEvens.push_back(i);
    for (uint32_t i = 0; i < 40u; i += 2) oddsThenEvens.push_back(i);
    CHECK(ChooseShadowedLights(twoScores, {0, 0, 0}, 40u) == oddsThenEvens);
}

FRG_TEST("A budget larger than the lights shadows them all, largest first",
         "Nothing to choose, but the order still matters to whoever records the rays.",
         "Keep min(budget, lights.size()).")
{
    const std::vector<LightCandidate> lights = {{{3, 0, 0}, 1.0f}, {{1, 0, 0}, 1.0f}};
    CHECK(ChooseShadowedLights(lights, {0, 0, 0}, 8u) == std::vector<uint32_t>{1u, 0u});
}

FRG_TEST("A budget of zero shadows nothing",
         "Shadows switched off, or a light pass that has run out of time.",
         "An empty list.")
{
    CHECK(ChooseShadowedLights({{{1, 0, 0}, 1.0f}}, {0, 0, 0}, 0u).empty());
}

FRG_TEST("A light at the point itself counts as the largest, without dividing by zero",
         "A light exactly at the shaded point has distance 0; intensity / 0 is infinity, or NaN "
         "if the intensity is 0 too, and a NaN has no place in an order.",
         "Treat a distance squared of 0 as the largest possible score.")
{
    const std::vector<LightCandidate> lights = {{{5, 0, 0}, 100.0f}, {{0, 0, 0}, 0.0f}};
    CHECK(ChooseShadowedLights(lights, {0, 0, 0}, 1u) == std::vector<uint32_t>{1u});
}

// ------------------------------------------------------------------ the rays, on the GPU, far from the origin

FRG_TEST("Shadow rays made at 65,536 find the occluder above, and not the floor they start on",
         "A floor 2 across at (65,536, 65,536, 65,536), where floats are 0.0078 apart, and a roof 4 above its left half. "
         "Sixty-four points one float step under the floor, where a hit point computed in float can land, each with a "
         "light 100 above it: MakeShadowRay's rays, traced by a ray query, must hit the roof from the left half and "
         "nothing from the right.",
         "A ray refused before tracing: MakeShadowRay gave a NaN, an infinity, or a tmin over its tmax (the lines above "
         "say which). A hit on the right half: the ray met the floor it starts on; the origin is not lifted off it. A "
         "miss on the left: the ray is cut short or points away from the light.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(RayQueriesOffered(), "the GPU lacks VK_KHR_acceleration_structure, VK_KHR_ray_query or VK_KHR_deferred_host_operations");
    // The rays first, on the CPU, and checked before any GPU work: a ray query's origin and direction must be finite, and
    // 0 <= tmin <= tmax (VUID-RuntimeSpirv-OpRayQueryInitializeKHR-06348 to 06351). A ray that is not would be undefined
    // behaviour on the GPU, in the process that runs every lesson's tests; it fails here instead, and is never traced.
    const float far = 65536.0f;
    // Sixty-four points one float step under the floor, an 8 x 8 grid 0.25 apart, each with a light 100 straight above.
    struct GpuRay { float originTmin[4]; float directionTmax[4]; };
    std::vector<GpuRay> rays;
    for (int j = 0; j < 8; ++j)
        for (int i = 0; i < 8; ++i)
        {
            const Vec3 p{far - 0.875f + 0.25f * float(i), far - 0.875f + 0.25f * float(j), std::nextafter(far, 0.0f)};
            const ShadowRay r = MakeShadowRay(p, {0.0f, 0.0f, 1.0f}, {p[0], p[1], far + 100.0f});
            rays.push_back({{r.origin[0], r.origin[1], r.origin[2], r.tmin}, {r.direction[0], r.direction[1], r.direction[2], r.tmax}});
        }
    int invalid = 0;
    for (size_t k = 0; k < rays.size(); ++k)
    {
        const GpuRay& g = rays[k];
        bool finite = true;
        for (int c = 0; c < 4; ++c) finite = finite && std::isfinite(g.originTmin[c]) && std::isfinite(g.directionTmax[c]);
        if (!finite || !(g.originTmin[3] >= 0.0f) || !(g.originTmin[3] <= g.directionTmax[3]))
        {
            FAIL_CHECK("ray " << k << " is not a valid ray: origin (" << g.originTmin[0] << ", " << g.originTmin[1] << ", " << g.originTmin[2]
                       << "), direction (" << g.directionTmax[0] << ", " << g.directionTmax[1] << ", " << g.directionTmax[2] << "), tmin "
                       << g.originTmin[3] << ", tmax " << g.directionTmax[3]);
            ++invalid;
        }
    }
    REQUIRE_MESSAGE(invalid == 0, "the rays were not traced: a ray with a NaN, an infinity, or tmin over tmax is undefined on the GPU");
    const FRG::Test::ValidationWatch watch;
    {
        VkPhysicalDeviceAccelerationStructureFeaturesKHR asf{};
        asf.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR; asf.accelerationStructure = VK_TRUE;
        VkPhysicalDeviceRayQueryFeaturesKHR rqf{};
        rqf.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR; rqf.rayQuery = VK_TRUE;
        auto kit = FRG::Test::MakeKit([&](DeviceBuilder& b) {
            b.SetComputeRequired(true).SetBufferDeviceAddress(true).AddRequiredExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)
             .AddRequiredExtension(VK_KHR_RAY_QUERY_EXTENSION_NAME).AddRequiredExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)
             .AddExtensionStruct(&asf).AddExtensionStruct(&rqf);
        }, true);
        const Device& dev = kit->gpu.device;
        const VkDevice d = dev.Handle();
        auto P = [&](const char* n) { return vkGetDeviceProcAddr(d, n); };
        auto getSizes = reinterpret_cast<PFN_vkGetAccelerationStructureBuildSizesKHR>(P("vkGetAccelerationStructureBuildSizesKHR"));
        auto createAs = reinterpret_cast<PFN_vkCreateAccelerationStructureKHR>(P("vkCreateAccelerationStructureKHR"));
        auto destroyAs = reinterpret_cast<PFN_vkDestroyAccelerationStructureKHR>(P("vkDestroyAccelerationStructureKHR"));
        auto buildAs = reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresKHR>(P("vkCmdBuildAccelerationStructuresKHR"));
        auto asAddress = reinterpret_cast<PFN_vkGetAccelerationStructureDeviceAddressKHR>(P("vkGetAccelerationStructureDeviceAddressKHR"));
        REQUIRE((getSizes && createAs && destroyAs && buildAs && asAddress));
        std::vector<Buffer> keep;
        keep.reserve(16);
        auto hostBuffer = [&](VkDeviceSize size, VkBufferUsageFlags usage, const void* data) -> Buffer& {
            keep.push_back(FRG::Test::MakeBuffer(*kit, size, usage | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, MemoryUsage::HostVisible));
            if (data) std::memcpy(keep.back().MappedData(), data, size_t(size));
            return keep.back();
        };
        std::vector<VkAccelerationStructureKHR> structures;
        struct Made { VkAccelerationStructureKHR as; VkAccelerationStructureBuildGeometryInfoKHR info; };
        auto make = [&](VkAccelerationStructureTypeKHR type, const VkAccelerationStructureGeometryKHR& g, uint32_t primitives) {
            Made m{};
            m.info.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR; m.info.type = type;
            m.info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR; m.info.geometryCount = 1u; m.info.pGeometries = &g;
            VkAccelerationStructureBuildSizesInfoKHR sz{};
            sz.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR;
            getSizes(d, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &m.info, &primitives, &sz);
            Buffer& storage = hostBuffer(sz.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR, nullptr);
            VkAccelerationStructureCreateInfoKHR ci{};
            ci.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR; ci.buffer = storage.Handle(); ci.size = sz.accelerationStructureSize; ci.type = type;
            REQUIRE(createAs(d, &ci, nullptr, &m.as) == VK_SUCCESS);
            structures.push_back(m.as);
            m.info.dstAccelerationStructure = m.as;
            m.info.scratchData.deviceAddress = AlignUp(*hostBuffer(sz.buildScratchSize + 256u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, nullptr).DeviceAddress(), 256u);
            return m;
        };
        const VkBufferUsageFlags input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
        // One bottom level, in the instance's own coordinates: the floor, 2 across at z 0; the roof over its left half, at z 4.
        const float v[] = {-1.f, -1.f, 0.f, 1.f, -1.f, 0.f, 1.f, 1.f, 0.f, -1.f, 1.f, 0.f,
                           -1.f, -1.f, 4.f, 0.f, -1.f, 4.f, 0.f, 1.f, 4.f, -1.f, 1.f, 4.f};
        const uint32_t idx[] = {0u, 1u, 2u, 0u, 2u, 3u, 4u, 5u, 6u, 4u, 6u, 7u};
        TriangleMeshDesc mesh;
        mesh.vertexAddress = *hostBuffer(sizeof v, input, v).DeviceAddress(); mesh.vertexCount = 8u; mesh.vertexStride = 12u;
        mesh.indexAddress = *hostBuffer(sizeof idx, input, idx).DeviceAddress(); mesh.indexCount = 12u;
        const BlasGeometry bg = DescribeTriangles(mesh);
        Made blas = make(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, bg.geometry, 4u);
        VkAccelerationStructureDeviceAddressInfoKHR ai{};
        ai.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR; ai.accelerationStructure = blas.as;
        // One instance at (65,536, 65,536, 65,536).
        AsInstanceDesc id;
        id.transform = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, far, far, far, 1};
        id.blas = asAddress(d, &ai);
        const auto record = MakeInstance(id);
        REQUIRE(record);
        VkAccelerationStructureGeometryKHR tg{};
        tg.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR; tg.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
        tg.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
        tg.geometry.instances.data.deviceAddress = *hostBuffer(sizeof *record, input, &*record).DeviceAddress();
        Made tlas = make(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, tg, 1u);
        Buffer& rayBuffer = hostBuffer(rays.size() * sizeof(GpuRay), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, rays.data());
        Buffer& answers = hostBuffer(rays.size() * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, nullptr);
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_COMPUTE_BIT)
                          .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                          .AddBinding(2u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(dev);
        REQUIRE(layout);
        auto pipeline = ComputePipelineBuilder().SetShader(std::span<const uint32_t>(test129::k_probe_comp)).AddDescriptorSetLayout(*layout).Build(dev);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        auto sets = DescriptorAllocatorBuilder().SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u).Build(dev);
        REQUIRE(sets);
        auto set = sets->Allocate(*layout);
        REQUIRE(set);
        DescriptorWriter().WriteAccelerationStructure(0u, tlas.as)
            .WriteBuffer(1u, rayBuffer.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
            .WriteBuffer(2u, answers.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(dev, *set);
        const VkAccelerationStructureBuildRangeInfoKHR blasRange{4u, 0u, 0u, 0u}, tlasRange{1u, 0u, 0u, 0u};
        const auto* blasRanges = &blasRange;
        const auto* tlasRanges = &tlasRange;
        auto barrier = [](VkCommandBuffer c, VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dstStage,
                          VkAccessFlags2 dstAccess) {
            VkMemoryBarrier2 mb{};
            mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
            mb.srcStageMask = srcStage; mb.srcAccessMask = srcAccess; mb.dstStageMask = dstStage; mb.dstAccessMask = dstAccess;
            VkDependencyInfo di{};
            di.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO; di.memoryBarrierCount = 1u; di.pMemoryBarriers = &mb;
            vkCmdPipelineBarrier2(c, &di);
        };
        const VkPipelineStageFlags2 build = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;
        FRG::Test::Run(*kit, [&](VkCommandBuffer c) {
            buildAs(c, 1u, &blas.info, &blasRanges);
            barrier(c, build, VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR, build, VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
            buildAs(c, 1u, &tlas.info, &tlasRanges);
            barrier(c, build, VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                    VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
            pipeline->Bind(c);
            vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline->Layout(), 0u, 1u, &*set, 0u, nullptr);
            vkCmdDispatch(c, 1u, 1u, 1u);
            barrier(c, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_PIPELINE_STAGE_2_HOST_BIT,
                    VK_ACCESS_2_HOST_READ_BIT);
        });
        std::vector<uint32_t> hit(rays.size());
        std::memcpy(hit.data(), answers.MappedData(), hit.size() * 4u);
        int wrong = 0;
        for (size_t k = 0; k < hit.size(); ++k)
        {
            const bool underRoof = (k % 8u) < 4u;                  // x under 0: the left half
            if (hit[k] != (underRoof ? 1u : 0u))
            {
                ++wrong;
                MESSAGE("point " << k << " (column " << k % 8u << "): " << (hit[k] ? "hit" : "missed") << ", "
                        << (underRoof ? "under the roof" : "open to the light"));
            }
        }
        CHECK_MESSAGE(wrong == 0, wrong << " of 64 rays answered wrongly");
        for (VkAccelerationStructureKHR as : structures) destroyAs(d, as, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
