// Lesson 130's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 130 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (PlanSbt, AlignUp,
// HitRecordIndex, PlanHitRecords, RecordFor) and glm, and work the apps' arithmetic as the READMEs and the answer give
// it: the recursion depth, the transforms, the camera, the checkerboard, the table's offsets, Fresnel on a ball and on
// the floor, the hit records, and one lobe ray. What the apps do with each mistake is measured by
// renders/appvariants.py, not here. Where a worked pixel is also a check of the apps' specs (Apps/130a/expected.spec),
// the trace works it on the CPU from the README's numbers (true spheres in place of the 64 x 32 mesh) and checks the
// spec's colour within its 4.
#include <RayTracing/AccelerationInputs.hpp>
#include <RayTracing/HitRecordPlan.hpp>
#include <RayTracing/ShaderBindingTable.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static bool Near3(glm::vec3 a, glm::vec3 b, float tol) { return Near(a.x, b.x, tol) && Near(a.y, b.y, tol) && Near(a.z, b.z, tol); }
static long Byte(float of1) { return std::lround(std::clamp(of1, 0.f, 1.f) * 255.0f); }
static bool Bytes(glm::vec3 c, long r, long g, long b, long tol)
{
    return std::labs(Byte(c.x) - r) <= tol && std::labs(Byte(c.y) - g) <= tol && std::labs(Byte(c.z) - b) <= tol;
}

const float kPi = 3.14159265f;

// App A (Apps/130a/README.md): the camera, the sky, the balls.
const glm::vec3 kEyeA{0.f, 1.35f, 5.4f}, kLookA{0.f, 0.55f, 0.f};
static glm::vec3 CameraRay(glm::vec3 eye, glm::vec3 look, float x, float y)
{
    const glm::vec3 forward = glm::normalize(look - eye);
    const glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.f, 1.f, 0.f)));
    const glm::vec3 up = glm::cross(right, forward);
    const glm::vec2 s = (glm::vec2(x, y) + 0.5f) / glm::vec2(640.f, 360.f) * 2.f - 1.f;
    return glm::normalize(forward + s.x * 0.42f * (640.f / 360.f) * right - s.y * 0.42f * up);
}
static glm::vec3 SkyA(glm::vec3 d)
{
    if (glm::dot(d, glm::normalize(glm::vec3(-0.45f, 0.65f, 0.62f))) > 0.9992f) return {4.f, 3.7f, 3.2f};
    return glm::mix(glm::vec3(0.92f, 0.86f, 0.78f), glm::vec3(0.22f, 0.42f, 0.78f), std::sqrt(std::clamp(d.y, 0.f, 1.f)));
}
// The first hit of a ray on a true sphere, or -1.
static float HitSphere(glm::vec3 o, glm::vec3 d, glm::vec3 c, float r)
{
    const glm::vec3 oc = o - c;
    const float b = glm::dot(oc, d), cc = glm::dot(oc, oc) - r * r, disc = b * b - cc;
    return disc > 0.f ? -b - std::sqrt(disc) : -1.f;
}

// App B (Apps/130b/README.md): PCG's Hash and Lesson 39's G1.
static uint32_t Hash(uint32_t v)
{
    const uint32_t state = v * 747796405u + 2891336453u;
    const uint32_t word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}
static float G1(float c, float k) { return c / (c * (1.f - k) + k); }
static float CosH(float u, float roughness)
{
    const float a = roughness * roughness;
    return std::sqrt((1.f - u) / (1.f + (a * a - 1.f) * u));
}

TRACE(step8)
{
    uint32_t bounces = 4u;                   // --bounces: the most mirror rays one camera ray leads to
    CHECK(bounces == 4u);
    uint32_t levels = bounces + 1u;          // 5: the camera's ray, then 4 mirror rays, each one level deeper
    CHECK(levels == 5u);
    uint32_t allowed = 31u;                  // maxRayRecursionDepth: what the course's GPU allows
    CHECK(allowed == 31u);
    bool refused = levels > allowed;         // false: Setup goes on, and logs the depth
    CHECK(!refused);
}

TRACE(byhand_step8)
{
    CHECK(!(30u + 1u > 31u));   // --bounces 30: 31 levels, accepted
    CHECK(31u + 1u > 31u);      // --bounces 31: 32 levels, refused
    CHECK(0u + 1u == 1u);       // --bounces 0: one level
}

TRACE(step9)
{
    glm::mat4 one(1.f);
    glm::mat4 place = glm::translate(one, {0.f, 0.7f, 0.f}) * glm::scale(one, glm::vec3{0.7f});   // the chrome ball
    glm::vec4 top = place * glm::vec4(0.f, 1.f, 0.f, 1.f);          // (0, 1.4, 0): the unit sphere's top, scaled, then moved
    CHECK(Near3(glm::vec3(top), {0.f, 1.4f, 0.f}, 1e-6f));
    glm::vec4 bottom = place * glm::vec4(0.f, -1.f, 0.f, 1.f);      // (0, 0, 0): the ball stands on the floor
    CHECK(Near3(glm::vec3(bottom), {0.f, 0.f, 0.f}, 1e-6f));
    uint32_t record = RayTracing::HitRecordIndex(1u, 0u, 0u, 0u);   // 1: the instance's offset 1, geometry 0, stride and offset 0
    CHECK(record == 1u);
    uint32_t customIndex = 1u;                                      // chrome: the mirror shader reads its F0 by this, less 1
    const glm::vec3 kF0[4] = {{0.95f, 0.93f, 0.88f}, {1.f, 0.78f, 0.34f}, {0.95f, 0.64f, 0.54f}, glm::vec3(0.04f)};   //~
    CHECK(kF0[customIndex - 1u] == glm::vec3(0.95f, 0.93f, 0.88f));   // the README's chrome, kF0[0]
}

TRACE(byhand_step9)
{
    const glm::mat4 one(1.f);
    const glm::mat4 floorPlace = glm::scale(one, glm::vec3{40.f});
    CHECK(Near3(glm::vec3(floorPlace * glm::vec4(0.5f, 0.f, 0.5f, 1.f)), {20.f, 0.f, 20.f}, 1e-5f));
    CHECK(Near3(glm::vec3(floorPlace * glm::vec4(-0.5f, 0.f, -0.5f, 1.f)), {-20.f, 0.f, -20.f}, 1e-5f));
    CHECK(RayTracing::HitRecordIndex(1u, 0u, 0u, 0u) == 1u && 1u + 1u == 2u);   // the gold ball: custom index 2, record 1
    const glm::mat4 wrong = glm::scale(one, glm::vec3{0.7f}) * glm::translate(one, {0.f, 0.7f, 0.f});
    CHECK(Near3(glm::vec3(wrong * glm::vec4(0.f, 0.f, 0.f, 1.f)), {0.f, 0.49f, 0.f}, 1e-6f));
    CHECK(Near3(glm::vec3(wrong * glm::vec4(0.f, -1.f, 0.f, 1.f)), {0.f, -0.21f, 0.f}, 1e-6f));
    CHECK(RayTracing::HitRecordIndex(0u, 0u, 0u, 0u) == 0u);   // the balls with offset 0 run the floor's record
}

TRACE(step10)
{
    glm::vec3 eye{0.f, 1.35f, 5.4f}, look{0.f, 0.55f, 0.f};                           // the README's camera
    glm::vec3 forward = glm::normalize(look - eye);                                    // (0, -0.147, -0.989)
    CHECK(Near3(forward, {0.f, -0.147f, -0.989f}, 0.0005f));
    glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.f, 1.f, 0.f)));  // (1, 0, 0)
    CHECK(Near3(right, {1.f, 0.f, 0.f}, 1e-6f));
    glm::vec3 up = glm::cross(right, forward);                                         // (0, 0.989, -0.147)
    CHECK(Near3(up, {0.f, 0.989f, -0.147f}, 0.0005f));
    glm::vec2 screen = (glm::vec2(346.f, 359.f) + 0.5f) / glm::vec2(640.f, 360.f) * 2.f - 1.f;   // (0.083, 0.997)
    CHECK(Near(screen.x, 0.083, 0.0005) && Near(screen.y, 0.997, 0.0005));
    glm::vec3 dir = glm::normalize(forward + screen.x * 0.42f * (640.f / 360.f) * right - screen.y * 0.42f * up);   // (0.057, -0.516, -0.854)
    CHECK(Near3(dir, {0.057f, -0.516f, -0.854f}, 0.0006f));
    CHECK(Near3(dir, CameraRay(kEyeA, kLookA, 346.f, 359.f), 1e-6f));
    float t = -eye.y / dir.y;                                                          // 2.61: where it reaches y = 0
    CHECK(Near(t, 2.61, 0.005));
    glm::vec3 point = eye + dir * t;                                                   // (0.149, 0, 3.167)
    CHECK(Near3(point, {0.149f, 0.f, 3.167f}, 0.0005f));
    int square = (int(std::floor(point.x)) + int(std::floor(point.z))) & 1;            // (0 + 3) & 1 = 1: a dark square
    CHECK(int(std::floor(point.x)) == 0 && int(std::floor(point.z)) == 3 && square == 1);
}

TRACE(byhand_step10)
{
    const glm::vec3 p{2.3f, 0.f, -0.6f};
    CHECK(int(std::floor(p.x)) == 2 && int(std::floor(p.z)) == -1);
    CHECK(((int(std::floor(p.x)) + int(std::floor(p.z))) & 1) == 1);
    CHECK(4u + 1u == 5u);
}

TRACE(step11)
{
    RayTracing::SbtLimits limits;
    limits.handleSize = 32u;                                                     // this GPU's handle: 32 bytes
    limits.handleAlignment = 16u;                                                // records a multiple of 16 apart
    limits.baseAlignment = 32u;                                                  // regions on a multiple of 32
    RayTracing::SbtLayout layout = RayTracing::PlanSbt(limits, 1u, 2u, 0u);      // 128 bytes: the miss record at 32, hit records at 64 and 96
    CHECK(layout.totalSize == 128u && layout.miss.offset == 32u && layout.hit.offset == 64u && layout.hit.stride == 32u);
    CHECK(layout.hit.offset + 1u * layout.hit.stride == 96u && layout.hit.size == 64u);
    VkDeviceAddress address = 0x10010;                                           // a buffer at an address 16 past a multiple of 32
    CHECK(address % 32u == 16u);
    VkDeviceAddress start = RayTracing::AlignUp(address, limits.baseAlignment);  // 0x10020: the table starts 16 bytes in
    CHECK(start == 0x10020 && start - address == 16u);
}

TRACE(byhand_step11)
{
    RayTracing::SbtLimits big;
    big.handleSize = 64u;
    big.handleAlignment = 32u;
    big.baseAlignment = 64u;
    const RayTracing::SbtLayout layout = RayTracing::PlanSbt(big, 1u, 2u, 0u);
    CHECK(layout.raygen.size == 64u && layout.miss.offset == 64u && layout.hit.offset == 128u && layout.hit.stride == 64u);
    RayTracing::SbtLimits limits;
    limits.handleSize = 32u;
    limits.handleAlignment = 16u;
    limits.baseAlignment = 32u;
    const RayTracing::SbtLayout one = RayTracing::PlanSbt(limits, 1u, 1u, 0u);
    CHECK(one.hit.size == 32u);   // a16: one hit record, so FillSbt cannot take two groups
    CHECK(RayTracing::ValidateSbt(RayTracing::PlanSbt(limits, 1u, 2u, 0u), limits, 0x10030).size() >= 1u);   // a17
}

TRACE(step12)
{
    glm::vec3 dir{-0.0174f, -0.0275f, -0.9995f};             // the camera's ray through pixel (312, 128), as in Step 10
    CHECK(Near3(dir, CameraRay(kEyeA, kLookA, 312.f, 128.f), 0.00006f));
    glm::vec3 point{-0.0857f, 1.2144f, 0.4670f};             // where it meets the chrome ball
    const glm::vec3 exact = CameraRay(kEyeA, kLookA, 312.f, 128.f);   //~
    CHECK(Near3(point, kEyeA + exact * HitSphere(kEyeA, exact, {0.f, 0.7f, 0.f}, 0.7f), 0.00005f));
    glm::vec3 centre{0.f, 0.7f, 0.f};                        // gl_ObjectToWorldEXT[3]: the chrome ball's centre
    glm::vec3 normal = glm::normalize(point - centre);       // (-0.122, 0.735, 0.667): up and towards the camera
    CHECK(Near3(normal, {-0.122f, 0.735f, 0.667f}, 0.0006f));
    glm::vec3 mirror = glm::reflect(dir, normal);            // (-0.185, 0.979, -0.086): nearly straight up
    CHECK(Near3(mirror, {-0.185f, 0.979f, -0.086f}, 0.0006f));
    float c = std::max(glm::dot(-dir, normal), 0.f);         // 0.685
    CHECK(Near(c, 0.685, 0.0005));
    glm::vec3 f0{0.95f, 0.93f, 0.88f};                       // chrome's, kF0[0]
    glm::vec3 F = f0 + (1.f - f0) * std::pow(1.f - c, 5.f);  // (0.950, 0.930, 0.880): (1 - c)^5 is 0.003
    CHECK(Near3(F, {0.950f, 0.930f, 0.880f}, 0.0005f) && Near(std::pow(1.f - c, 5.f), 0.003, 0.0005));
    glm::vec3 seen{0.2274f, 0.4247f, 0.78f};                 // the mirror ray meets the sky: sky.rmiss's colour along mirror
    CHECK(Near3(seen, SkyA(mirror), 0.0002f));
    CHECK(HitSphere(point + normal * 0.001f, mirror, {-1.55f, 0.5f, 0.75f}, 0.5f) < 0.f && mirror.y > 0.f);   // no ball, not the floor
    glm::vec3 colour = F * seen;                             // (0.216, 0.395, 0.687): stored 55, 101, 175
    CHECK(Near3(colour, {0.216f, 0.395f, 0.687f}, 0.0006f) && Bytes(colour, 55, 101, 175, 0));
}

TRACE(byhand_step12)
{
    // @question 0.8: reflect((0.6, -0.8, 0), (0, 1, 0)).
    CHECK(Near3(glm::reflect(glm::vec3(0.6f, -0.8f, 0.f), glm::vec3(0.f, 1.f, 0.f)), {0.6f, 0.8f, 0.f}, 1e-6f));
    // @question 0.607: black glass at c = 0.1.
    CHECK(Near(0.04f + 0.96f * std::pow(0.9f, 5.f), 0.607, 0.0005) && Near(std::pow(0.9f, 5.f), 0.590, 0.0005));
    // @question 0.342: gold's blue at c = 0.685.
    CHECK(Near(0.34f + 0.66f * std::pow(1.f - 0.685f, 5.f), 0.342, 0.0005));
    // @question 5: depths 0 to 4.
    CHECK(4u + 1u == 5u);
    // Step 12: every coordinate under 20, where a float step is under 0.000002, so 0.001 is hundreds of steps.
    const float step20 = std::nextafter(20.f, 100.f) - 20.f;
    CHECK(step20 < 0.000002f && 0.001f / step20 > 200.f && 0.001f / step20 < 1000.f);
    // Step 4: Part 1's coordinates are all under 4 (a floor 6 wide, the camera at (0, -2.4, 0.6)): 0.001 is many steps.
    CHECK(0.001f / (std::nextafter(4.f, 100.f) - 4.f) > 2000.f);
    // The gold ball's check pixel, (178, 165), worked the same way: the spec's 56, 84, 68 within 4.
    const glm::vec3 d = CameraRay(kEyeA, kLookA, 178.f, 165.f);
    const glm::vec3 c{-1.55f, 0.5f, 0.75f};
    const glm::vec3 p = kEyeA + d * HitSphere(kEyeA, d, c, 0.5f);
    const glm::vec3 n = glm::normalize(p - c);
    const glm::vec3 r = glm::reflect(d, n);
    const float cs = std::max(glm::dot(-d, n), 0.f);
    const glm::vec3 f0{1.f, 0.78f, 0.34f};
    CHECK(Bytes((f0 + (1.f - f0) * std::pow(1.f - cs, 5.f)) * SkyA(r), 56, 84, 68, 4));
}

TRACE(step13)
{
    glm::vec3 dir{0.0569f, -0.5165f, -0.8544f};              // the camera's ray through pixel (346, 359), Step 10's
    CHECK(Near3(dir, CameraRay(kEyeA, kLookA, 346.f, 359.f), 0.00006f));
    glm::vec3 normal{0.f, 1.f, 0.f};                          // the floor's, everywhere
    float c = std::max(glm::dot(-dir, normal), 0.f);          // 0.5165: the ray 31 degrees above the floor
    CHECK(Near(c, 0.5165, 0.00005) && Near(std::asin(c) * 180.0 / kPi, 31.0, 0.5));
    float F = 0.04f + 0.96f * std::pow(1.f - c, 5.f);         // 0.065: a little of the reflection
    CHECK(Near(F, 0.065, 0.0005));
    glm::vec3 square{0.10f, 0.10f, 0.12f};                    // the dark square, Step 10's 1
    glm::vec3 seen{0.4169f, 0.5438f, 0.78f};                  // the mirror ray meets the sky
    CHECK(Near3(seen, SkyA(glm::reflect(dir, normal)), 0.0002f));
    glm::vec3 colour = glm::mix(square, seen, F);             // (0.121, 0.129, 0.163): stored 31, 33, 42
    CHECK(Near3(colour, {0.121f, 0.129f, 0.163f}, 0.0006f) && Bytes(colour, 31, 33, 42, 0));
}

TRACE(byhand_step13)
{
    // Row 248, the middle: 17.5 degrees, F 0.20.
    const glm::vec3 d248 = CameraRay(kEyeA, kLookA, 320.f, 248.f);
    CHECK(Near(std::asin(-d248.y) * 180.0 / kPi, 17.5, 0.05) && Near(0.04f + 0.96f * std::pow(1.f + d248.y, 5.f), 0.20, 0.005));
    // @question 0.394: (620, 212).
    const glm::vec3 d = CameraRay(kEyeA, kLookA, 620.f, 212.f);
    CHECK(Near(d.y, -0.1811, 0.00005));
    const float F = 0.04f + 0.96f * std::pow(1.f + d.y, 5.f);
    CHECK(Near(F, 0.394, 0.0005) && Near(std::asin(-d.y) * 180.0 / kPi, 10.4, 0.05));
    const glm::vec3 p = kEyeA + d * (-kEyeA.y / d.y);
    CHECK(((int(std::floor(p.x)) + int(std::floor(p.z))) & 1) == 1);   // a dark square
    const glm::vec3 seen = SkyA(glm::reflect(d, glm::vec3(0.f, 1.f, 0.f)));
    CHECK(Near3(seen, {0.622f, 0.673f, 0.780f}, 0.0005f));
    // @question 78, and the spec's 78, 83, 97.
    const glm::vec3 col = glm::mix(glm::vec3(0.10f, 0.10f, 0.12f), seen, F);
    CHECK(Byte(col.x) == 78 && Bytes(col, 78, 83, 97, 0));
    // @question 1: c from dir, kept at 0.
    CHECK(std::max(d.y, 0.f) == 0.f && 0.04f + 0.96f * std::pow(1.f - 0.f, 5.f) == 1.f);
    // @question 31: F 0.04 at every angle.
    CHECK(Byte(0.96f * 0.10f + 0.04f * seen.x) == 31);
    // The spec's other floor pixels: the light square (100, 330), 207, 210, 208.
    const glm::vec3 dl = CameraRay(kEyeA, kLookA, 100.f, 330.f);
    const glm::vec3 pl = kEyeA + dl * (-kEyeA.y / dl.y);
    CHECK(((int(std::floor(pl.x)) + int(std::floor(pl.z))) & 1) == 0);
    const float Fl = 0.04f + 0.96f * std::pow(1.f + dl.y, 5.f);
    CHECK(Bytes(glm::mix(glm::vec3(0.85f, 0.85f, 0.82f), SkyA(glm::reflect(dl, glm::vec3(0.f, 1.f, 0.f))), Fl), 207, 210, 208, 4));
}

TRACE(step14)
{
    uint32_t rays = 0u;                     // --rays 0 on the command line
    bool refused = rays == 0u;              // true: Setup ends at its first step, "rays", before any device
    CHECK(refused);
}

TRACE(step15)
{
    std::vector<RayTracing::InstanceHitRequest> requests{{4u, RayTracing::kUniqueBlock}};   // the floor: 4 geometries, its own block
    CHECK(requests.size() == 1u && requests[0].geometryCount == 4u);
    for (uint32_t k = 0u; k < 8u; ++k) requests.push_back({1u, 1u});                       // 8 bars: 1 geometry each, share key 1
    CHECK(requests.size() == 9u && requests[8].shareKey == 1u);
    RayTracing::HitRecordPlan plan = RayTracing::PlanHitRecords(requests, 2u);            // 10 records: the floor's at 0, every bar's at 8
    CHECK(plan.recordCount == 10u && plan.instanceOffsets[0] == 0u);
    CHECK(std::all_of(plan.instanceOffsets.begin() + 1, plan.instanceOffsets.end(), [](uint32_t o) { return o == 8u; }));
    CHECK(RayTracing::ValidateHitPlan(plan, requests).empty());
    uint32_t strip2 = RayTracing::RecordFor(plan, 0u, 2u, 0u);                            // 4: the floor's strip 2, a camera ray: 0 + 2 x 2 + 0
    CHECK(strip2 == 4u);
    uint32_t barLobe = RayTracing::RecordFor(plan, 5u, 0u, 1u);                           // 9: bar 4's lobe ray: 8 + 0 + 1
    CHECK(barLobe == 9u);
}

TRACE(byhand_step15)
{
    std::vector<RayTracing::InstanceHitRequest> shared{{4u, RayTracing::kUniqueBlock}}, own{{4u, RayTracing::kUniqueBlock}};
    for (uint32_t k = 0u; k < 8u; ++k)
    {
        shared.push_back({1u, 1u});
        own.push_back({1u, RayTracing::kUniqueBlock});
    }
    const RayTracing::HitRecordPlan plan = RayTracing::PlanHitRecords(shared, 2u);
    CHECK(RayTracing::RecordFor(plan, 1u, 0u, 0u) == 8u);   // bar 0's camera-ray record
    const RayTracing::HitRecordPlan apart = RayTracing::PlanHitRecords(own, 2u);
    CHECK(apart.recordCount == 24u);
    RayTracing::SbtLimits limits;
    limits.handleSize = 32u;
    limits.handleAlignment = 16u;
    limits.baseAlignment = 32u;
    CHECK(RayTracing::PlanSbt(limits, 1u, apart.recordCount, 0u, 8u).totalSize == 1280u);
    const RayTracing::HitRecordPlan oneType = RayTracing::PlanHitRecords(shared, 1u);
    CHECK(oneType.instanceOffsets[1] == 4u);   // b17: the bars' block at 4
}

TRACE(step16)
{
    float x0 = (2.f - 4.f / 2.f) * 2.f;                                 // 0: strip 2 runs from x = 0 to 2
    CHECK(x0 == 0.f && x0 + 2.f == 2.f);
    VkDeviceAddress indices = 0x20000;                                   // the index buffer's address
    VkDeviceAddress strip2 = indices + 2u * 6u * sizeof(uint32_t);       // 0x20030: 48 bytes in, its six indices
    CHECK(strip2 == 0x20030 && strip2 - indices == 48u);
    float x = (5.f + 0.5f - 8.f / 2.f) * (4.f * 2.f / 8.f);              // 1.5: bar 5, two to a strip, 1 apart
    CHECK(x == 1.5f);
    glm::mat4 one(1.f);
    glm::mat4 place = glm::translate(one, {x, 1.2f, -2.5f}) * glm::scale(one, {0.18f, 2.4f, 0.18f});
    glm::vec4 top = place * glm::vec4(0.f, 0.5f, 0.f, 1.f);              // (1.5, 2.4, -2.5): the cube's top, 2.4 up
    CHECK(Near3(glm::vec3(top), {1.5f, 2.4f, -2.5f}, 1e-6f));
    CHECK(Near3(glm::vec3(place * glm::vec4(0.f, -0.5f, 0.f, 1.f)), {1.5f, 0.f, -2.5f}, 1e-6f));   // its foot on the floor
}

TRACE(byhand_step16)
{
    CHECK((0.f - 2.f) * 2.f == -4.f && (1.f - 2.f) * 2.f == -2.f);    // strip 0: -4 to -2
    CHECK(0u * 6u * sizeof(uint32_t) == 0u && 3u * 6u * sizeof(uint32_t) == 72u);
    CHECK((3.f - 2.f) * 2.f == 2.f && (4.f - 2.f) * 2.f == 4.f);      // strip 3: 2 to 4
}

TRACE(step17)
{
    uint32_t strip1 = RayTracing::HitRecordIndex(0u, 1u, 2u, 0u);   // 2: strip 1, a camera ray, stride 2: its own record
    CHECK(strip1 == 2u);
    uint32_t wrong = RayTracing::HitRecordIndex(0u, 1u, 1u, 0u);    // 1: with stride 1, strip 0's lobe-ray record
    CHECK(wrong == 1u && wrong == RayTracing::HitRecordIndex(0u, 0u, 2u, 1u));
    glm::vec3 pink{1.f, 0.15f, 0.6f};                                // bar 0's colour, the README's first
    float across = 1.f - 2.f * std::abs(0.25f);                      // 0.5: a hit at x = 0.25, half way from the middle to the edge
    CHECK(across == 0.5f);
    glm::vec3 tube = glm::mix(pink, glm::vec3(1.f), across * across * across);   // (1, 0.256, 0.65): mostly pink
    CHECK(Near3(tube, {1.f, 0.256f, 0.65f}, 0.0006f));
    glm::vec3 glow = 4.f * pink;                                     // (4, 0.6, 2.4): what a lobe ray brings back from bar 0
    CHECK(Near3(glow, {4.f, 0.6f, 2.4f}, 1e-6f));
}

TRACE(byhand_step17)
{
    const glm::vec3 pink{1.f, 0.15f, 0.6f};
    CHECK(1.f - 2.f * std::abs(0.f) == 1.f && Near3(glm::mix(pink, glm::vec3(1.f), 1.f), {1.f, 1.f, 1.f}, 0.f));
    CHECK(1.f - 2.f * std::abs(0.5f) == 0.f && Near3(glm::mix(pink, glm::vec3(1.f), 0.f), pink, 0.f));
    CHECK(RayTracing::HitRecordIndex(0u, 3u, 2u, 0u) == 6u);   // nudge: strip 3's camera ray
}

TRACE(step18)
{
    RayTracing::SbtLimits limits;   //~
    limits.handleSize = 32u;   //~
    limits.handleAlignment = 16u;   //~
    limits.baseAlignment = 32u;   //~
    std::vector<RayTracing::InstanceHitRequest> requests{{4u, RayTracing::kUniqueBlock}};   //~
    for (uint32_t k = 0u; k < 8u; ++k) requests.push_back({1u, 1u});   //~
    RayTracing::HitRecordPlan plan = RayTracing::PlanHitRecords(requests, 2u);   //~
    RayTracing::SbtLayout layout = RayTracing::PlanSbt(limits, 1u, 10u, 0u, 8u);   // 608 bytes: hit records at 128, 48 apart
    CHECK(layout.totalSize == 608u && layout.hit.offset == 128u && layout.hit.stride == 48u);
    uint32_t record = RayTracing::RecordFor(plan, 0u, 1u, 0u);                    // 2: strip 1's camera-ray record
    CHECK(record == 2u);
    VkDeviceSize at = layout.hit.offset + record * layout.hit.stride + limits.handleSize;   // 256: 128 + 2 x 48 + 32
    CHECK(at == 256u);
}

TRACE(byhand_step18)
{
    RayTracing::SbtLimits limits;
    limits.handleSize = 32u;
    limits.handleAlignment = 16u;
    limits.baseAlignment = 32u;
    const RayTracing::SbtLayout layout = RayTracing::PlanSbt(limits, 1u, 10u, 0u, 8u);
    CHECK(layout.hit.offset + 6u * layout.hit.stride + limits.handleSize == 448u);   // strip 3, record 6
    const RayTracing::SbtLayout none = RayTracing::PlanSbt(limits, 1u, 10u, 0u, 0u);
    CHECK(none.hit.stride == 32u);
    // b16: strip g's data at record 2g's byte 32, the first bytes of record 2g + 1's handle.
    for (uint32_t g = 0u; g < 4u; ++g)
        CHECK(none.hit.offset + (2u * g) * none.hit.stride + 32u == none.hit.offset + (2u * g + 1u) * none.hit.stride);
}

TRACE(step19)
{
    glm::vec3 dir{-0.2174f, -0.1861f, -0.9582f};                        // the camera's ray through pixel (223, 243)
    CHECK(Near3(dir, CameraRay({0.f, 1.1f, 4.2f}, {0.f, 0.8f, -2.5f}, 223.f, 243.f), 0.00006f));
    uint32_t seed = Hash(223u + Hash(243u + Hash(0u)));                  // 716937888: the pixel's x and y, and ray 0
    CHECK(seed == 716937888u);
    float u = float(Hash(seed)) / 4294967296.f;                          // 0.2511
    CHECK(Near(u, 0.2511, 0.00005));
    float v = float(Hash(seed + 1u)) / 4294967296.f;                     // 0.1596
    CHECK(Near(v, 0.1596, 0.00005));
    float a = 0.12f * 0.12f;                                             // 0.0144: strip 1's roughness, squared
    CHECK(Near(a, 0.0144, 1e-7));
    float cosH = std::sqrt((1.f - u) / (1.f + (a * a - 1.f) * u));       // 0.99997: a facet barely tilted
    CHECK(Near(cosH, 0.99997, 0.000005));
    float sinH = std::sqrt(std::max(1.f - cosH * cosH, 0.f));            // 0.0083
    CHECK(Near(sinH, 0.0083, 0.00005));
    glm::vec3 h{sinH * std::cos(2.f * kPi * v), cosH, sinH * std::sin(2.f * kPi * v)};   // (0.0045, 1.0000, 0.0070)
    CHECK(Near3(h, {0.0045f, 1.f, 0.0070f}, 0.00005f));
    glm::vec3 l = glm::reflect(dir, h);                                  // (-0.216, 0.202, -0.955): up, nearly the mirror's
    CHECK(Near3(l, {-0.216f, 0.202f, -0.955f}, 0.0005f));
    float nv = -dir.y;                                                   // 0.186: n . v, the floor's normal being y
    CHECK(Near(nv, 0.186, 0.0005));
    float vh = std::max(glm::dot(-dir, h), 0.f);                         // 0.194
    CHECK(Near(vh, 0.194, 0.0005));
    float k = (0.12f + 1.f) * (0.12f + 1.f) / 8.f;                       // 0.157
    CHECK(Near(k, 0.157, 0.0005));
    float G = G1(l.y, k) * G1(nv, k);                                    // 0.366: n . l is l.y, 0.202
    CHECK(Near(G, 0.366, 0.0005) && Near(l.y, 0.202, 0.0005));
    float F = 0.06f + 0.94f * std::pow(1.f - vh, 5.f);                   // 0.380: strip 1's F0, 0.06
    CHECK(Near(F, 0.380, 0.0005));
    float weight = G * F * vh / (nv * cosH);                             // 0.1448
    CHECK(Near(weight, 0.1448, 0.00005));
}

TRACE(byhand_step19)
{
    // @question 0.300: k for 0.55.
    CHECK(Near((0.55f + 1.f) * (0.55f + 1.f) / 8.f, 0.300, 0.0005));
    // @question 0.957: strip 3, u = 0.5; strip 1 the same u, 0.9999; 17 degrees.
    CHECK(Near(CosH(0.5f, 0.55f), 0.957, 0.0005) && Near(std::acos(CosH(0.5f, 0.55f)) * 180.0 / kPi, 17.0, 0.5));
    CHECK(Near(CosH(0.5f, 0.12f), 0.9999, 0.00005));
    // @question 0.752: ray 1 of pixel (223, 243): its u is 0.99973.
    const uint32_t seed1 = Hash(223u + Hash(243u + Hash(1u)));
    const float u1 = float(Hash(seed1)) / 4294967296.f;
    CHECK(Near(u1, 0.99973, 0.000005));
    CHECK(Near(CosH(u1, 0.12f), 0.752, 0.0005) && Near(CosH(0.99973f, 0.12f), 0.752, 0.0005));
    // @question 64: every ray drawn counts.
    CHECK(64 - 10 == 54);
    // Deeper: the top 128 hash values round up to 2 to the 32, the 129th from the top does not; u = 1 gives cos h 0, a
    // facet on its edge, and its l keeps dir's downward y.
    CHECK(float(4294967168u) == 4294967296.f && float(4294967167u) < 4294967296.f);
    CHECK(CosH(float(4294967295u) / 4294967296.f, 0.12f) == 0.f);
    CHECK(glm::reflect(glm::vec3(-0.2174f, -0.1861f, -0.9582f), glm::vec3(1.f, 0.f, 0.f)).y < 0.f);
}
