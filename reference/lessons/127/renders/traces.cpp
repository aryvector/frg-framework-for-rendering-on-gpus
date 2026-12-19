// Lesson 127's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 127 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (RayTracing::PlanSbt and AlignUp,
// Profiling::ValidateTimings, Devices::SubgroupOps, Pipelines::DispatchFor, Common::CpuRandom) and glm, and work the
// apps' arithmetic as the READMEs and the answer give it: the layout, the transforms, the camera, the sky, the
// sunlight, the binding table, the panel's strip, a wrapped timestamp, the lanes, the shuffle and the vote. What the
// apps do with each mistake is measured by renders/appvariants.py, not here: the byhand_ traces check the arithmetic of
// the By-hand answers and of the @question numbers. Where a number is also a check of an app's spec
// (Apps/127a/expected.spec, Apps/127b/expected.spec), the trace checks the spec's colour too.
#include <Common/CpuRandom.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Pipelines/Compute.hpp>
#include <Profiling/Timestamps.hpp>
#include <RayTracing/AccelerationInputs.hpp>
#include <RayTracing/ShaderBindingTable.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <numeric>
#include <string>
#include <vector>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static bool Near3(glm::vec3 a, glm::vec3 b, float tol) { return Near(a.x, b.x, tol) && Near(a.y, b.y, tol) && Near(a.z, b.z, tol); }
static long Byte(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded
static bool Bytes(glm::vec3 of1, long r, long g, long b, long tol)
{
    return std::labs(Byte(of1.x) - r) <= tol && std::labs(Byte(of1.y) - g) <= tol && std::labs(Byte(of1.z) - b) <= tol;
}

// Both apps' camera (Apps/127a/README.md; App B's with its own eye and tangent): the ray through pixel p of a view of side n.
static glm::vec3 Ray(glm::vec3 eye, float tan, float px, float py, float n)
{
    const glm::vec3 forward = glm::normalize(glm::vec3{0.f, 0.45f, 0.f} - eye);
    const glm::vec3 right   = glm::normalize(glm::cross(forward, glm::vec3{0.f, 1.f, 0.f}));
    const glm::vec3 up      = glm::cross(right, forward);
    const glm::vec2 screen  = (glm::vec2{px, py} + 0.5f) / n * 2.f - 1.f;
    return glm::normalize(forward + screen.x * tan * right - screen.y * tan * up);
}
const glm::vec3 kEyeA{0.f, 1.3f, 4.f}, kEyeB{0.f, 1.f, 3.6f};
static glm::vec3 ToSun(float azimuthDegrees)
{
    const float a = glm::radians(azimuthDegrees), e = glm::radians(30.f);
    return {std::cos(e) * std::sin(a), std::sin(e), -std::cos(e) * std::cos(a)};
}
// Where a ray from o along unit d meets the sphere (c, r), or -1 (the app's sphere is 48 x 24 triangles: close to it).
static float Sphere(glm::vec3 o, glm::vec3 d, glm::vec3 c, float r)
{
    const glm::vec3 oc = o - c;
    const float b = glm::dot(oc, d), disc = b * b - (glm::dot(oc, oc) - r * r);
    if (disc < 0.f) return -1.f;
    const float t = -b - std::sqrt(disc);
    return t > 0.001f ? t : -1.f;
}
struct BallDesc { glm::vec3 centre; float radius; };
const BallDesc kBallsA[3] = {{{-1.05f, 0.5f, 0.2f}, 0.5f}, {{0.25f, 0.35f, -0.7f}, 0.35f}, {{1.05f, 0.6f, 0.35f}, 0.6f}};

// ---- Step 8 ----
TRACE(step8)
{
    uint32_t width = 640u, height = 400u;                      // the checks' target: --width 640 --height 400
    uint32_t view = width / 2u;                                 // 320: each view's side, half the width
    CHECK(view == 320u);
    bool fits = width % 16u == 0u && height >= view + 74u;      // true: 640 is 40 sixteens, and 400 is at least 394
    CHECK(fits && width / 16u == 40u && view + 74u == 394u);
    VkClearColorValue strip{{0.07f, 0.08f, 0.10f, 1.f}};        // kStrip: the strip's dark grey, alpha 1
    CHECK(Near(strip.float32[0], 0.07, 1e-7) && Near(strip.float32[2], 0.10, 1e-7) && strip.float32[3] == 1.f);
}
TRACE(byhand_step8)
{
    // A width of 600: 600 = 37 x 16 + 8, not a multiple; each view 300, not a multiple of the group's 8.
    CHECK(600u % 16u == 8u && 300u % 8u == 4u);
    // 640 x 380: 380 is under 394.
    CHECK(380u < 320u + 74u);
}

// ---- Step 9 ----
TRACE(step9)
{
    glm::mat4 one(1.f);
    glm::mat4 place = glm::translate(one, {-1.05f, 0.5f, 0.2f}) * glm::scale(one, glm::vec3{0.5f});   // the red ball
    glm::vec4 top = place * glm::vec4{0.f, 1.f, 0.f, 1.f};      // (-1.05, 1, 0.2): the unit sphere's top, halved, then moved
    CHECK(Near3(glm::vec3(top), {-1.05f, 1.f, 0.2f}, 1e-6f));
    glm::vec4 centre = place[3];                                 // (-1.05, 0.5, 0.2, 1): the last column, the move alone
    CHECK(Near3(glm::vec3(centre), {-1.05f, 0.5f, 0.2f}, 1e-6f) && centre.w == 1.f);
    uint32_t customIndex = 1u, sbtOffset = 1u;                   // the red ball's two numbers
    uint32_t record = sbtOffset + 0u * 0u + 0u;                  // 1: its offset, + geometry 0 x stride 0, + the ray's 0
    CHECK(customIndex == 1u && record == 1u);
}
TRACE(byhand_step9)
{
    const glm::mat4 one(1.f);
    // The floor: the square from -0.5 to 0.5 scaled by 12: its corners at 6 and -6.
    const glm::vec4 corner = glm::scale(one, glm::vec3{12.f}) * glm::vec4{0.5f, 0.f, -0.5f, 1.f};
    CHECK(Near(corner.x, 6.0, 1e-6) && Near(corner.z, -6.0, 1e-6));
    // The gold ball's lowest point: 0.35 - 0.35 = 0, on the floor.
    const glm::mat4 gold = glm::translate(one, {0.25f, 0.35f, -0.7f}) * glm::scale(one, glm::vec3{0.35f});
    CHECK(Near((gold * glm::vec4{0.f, -1.f, 0.f, 1.f}).y, 0.0, 1e-6));
    // Moved first and scaled after, scale * translate: the centre is scaled too, (-0.525, 0.25, 0.1) for the red ball.
    const glm::mat4 wrong = glm::scale(one, glm::vec3{0.5f}) * glm::translate(one, {-1.05f, 0.5f, 0.2f});
    CHECK(Near3(glm::vec3(wrong[3]), {-0.525f, 0.25f, 0.1f}, 1e-6f));
}

// ---- Step 10: the sun, and one pixel of sky ----
TRACE(step10)
{
    float azimuth = glm::radians(-75.f), elevation = glm::radians(30.f);   // --sun_azimuth -75, the sun 30 degrees up
    glm::vec3 toSun{std::cos(elevation) * std::sin(azimuth), std::sin(elevation),
                    -std::cos(elevation) * std::cos(azimuth)};             // (-0.837, 0.5, -0.224): left, ahead, up
    CHECK(Near3(toSun, {-0.8365f, 0.5f, -0.2241f}, 1e-4f) && Near(glm::length(toSun), 1.0, 1e-6));
    glm::vec3 eye{0.f, 1.3f, 4.f}, lookAt{0.f, 0.45f, 0.f};
    glm::vec3 forward = glm::normalize(lookAt - eye);                      // (0, -0.208, -0.978): ahead, a little down
    CHECK(Near3(forward, {0.f, -0.2079f, -0.9782f}, 1e-4f));
    glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3{0.f, 1.f, 0.f}));   // (1, 0, 0)
    CHECK(Near3(right, {1.f, 0.f, 0.f}, 1e-6f));
    glm::vec3 up = glm::cross(right, forward);                             // (0, 0.978, -0.208)
    CHECK(Near3(up, {0.f, 0.9782f, -0.2079f}, 1e-4f));
    glm::vec2 screen = (glm::vec2{160.f, 20.f} + 0.5f) / 320.f * 2.f - 1.f;   // (0.003, -0.872): middle column, near the top
    CHECK(Near(screen.x, 0.003125, 1e-6) && Near(screen.y, -0.871875, 1e-6));
    glm::vec3 dir = glm::normalize(forward + screen.x * 0.6f * right - screen.y * 0.6f * up);   // (0.002, 0.269, -0.963)
    CHECK(Near3(dir, {0.0017f, 0.2692f, -0.9631f}, 1e-3f) && Near3(dir, Ray(kEyeA, 0.6f, 160.f, 20.f, 320.f), 1e-6f));
    float weight = std::clamp(dir.y * 2.f + 0.3f, 0.f, 1.f);               // 0.838: most of the way to the upper colour
    CHECK(Near(weight, 0.8385, 1e-3));
    glm::vec3 sky = glm::mix(glm::vec3{0.95f, 0.85f, 0.70f}, glm::vec3{0.35f, 0.55f, 0.85f}, weight);   // bytes 114 153 211
    CHECK(Bytes(sky, 114, 153, 211, 0));                                   // the spec's sky at (160, 20) and (480, 20)
}
TRACE(byhand_step10)
{
    // --sun_azimuth 0: straight ahead, 30 degrees up: (0, 0.5, -0.866); the shadows fall towards the camera.
    CHECK(Near3(ToSun(0.f), {0.f, 0.5f, -0.8660f}, 1e-4f));
    // The floor's normal is up: its facing is the sun's y, 0.5, whatever the azimuth.
    CHECK(Near(glm::dot(glm::vec3{0.f, 1.f, 0.f}, ToSun(-75.f)), 0.5, 1e-6) && Near(glm::dot(glm::vec3{0.f, 1.f, 0.f}, ToSun(60.f)), 0.5, 1e-6));
    // A light square in the sun: (0.80, 0.78, 0.72) x (0.25 + 0.75 x 0.5): bytes 128 124 115 (the spec's floor in the sun).
    CHECK(Bytes(glm::vec3{0.80f, 0.78f, 0.72f} * (0.25f + 0.75f * 0.5f), 128, 124, 115, 0));
    // In shadow: the ambient quarter, bytes 51 50 46 (the spec's red ball's shadow).
    CHECK(Bytes(glm::vec3{0.80f, 0.78f, 0.72f} * 0.25f, 51, 50, 46, 0));
}

// ---- Step 11: the table's plan ----
TRACE(step11)
{
    RayTracing::SbtLimits limits;                         //~
    limits.handleSize      = 32u;                         // this GPU's handles: 32 bytes
    limits.handleAlignment = 16u;                         // every stride a multiple of 16
    limits.baseAlignment   = 32u;                         // every region's address a multiple of 32
    RayTracing::SbtLayout layout = RayTracing::PlanSbt(limits, 2u, 2u, 0u);   // 2 miss records, 2 hit, no callable
    CHECK(layout.raygen.offset == 0u && layout.raygen.stride == 32u && layout.raygen.size == 32u);
    // layout.raygen: offset 0,  stride 32, size 32
    CHECK(layout.miss.offset == 32u && layout.miss.stride == 32u && layout.miss.size == 64u);
    // layout.miss:   offset 32, stride 32, size 64
    CHECK(layout.hit.offset == 96u && layout.hit.stride == 32u && layout.hit.size == 64u);
    // layout.hit:    offset 96, stride 32, size 64
    CHECK(layout.callable.size == 0u && layout.totalSize == 160u);
    // layout.totalSize: 160
    VkDeviceAddress start = RayTracing::AlignUp(0x10010u, limits.baseAlignment);   // 0x10020: 16 bytes into the buffer
    CHECK(start == 0x10020u);
}
TRACE(byhand_step11)
{
    // The table's buffer: 160 + 32 bytes, so that a start moved up by at most 31 still has room for 160.
    CHECK(RayTracing::AlignUp(0x1001Fu, 32u) - 0x1001Fu == 1u && RayTracing::AlignUp(0x10001u, 32u) - 0x10001u == 31u);
    // A start already on 32: moved by 0.
    CHECK(RayTracing::AlignUp(0x10020u, 32u) == 0x10020u);
}

// ---- Step 12: the inline view's numbers (@question) ----
TRACE(byhand_step12)
{
    const glm::vec3 toSun = ToSun(-75.f);
    // Pixel (380, 290) of the picture is (60, 290) of the inline view: its ray meets the floor at distance 2.223.
    const glm::vec3 dir = Ray(kEyeA, 0.6f, 60.f, 290.f, 320.f);
    const float t = -kEyeA.y / dir.y;
    CHECK(Near(t, 2.2234, 5e-4));
    for (const BallDesc& b : kBallsA) CHECK(Sphere(kEyeA, dir, b.centre, b.radius) < 0.f);   // no ball in front of it
    // The point, and its square: floor(2x) + floor(2z) = -2 + 4 = 2, and 2 & 1 = 0, a light square.
    const glm::vec3 point = kEyeA + dir * t;
    CHECK(Near3(point, {-0.7065f, 0.f, 2.3404f}, 1e-3f));
    CHECK(static_cast<int>(std::floor(point.x * 2.f)) == -2 && static_cast<int>(std::floor(point.z * 2.f)) == 4);
    CHECK(((static_cast<int>(std::floor(point.x * 2.f)) + static_cast<int>(std::floor(point.z * 2.f))) & 1) == 0);
    // The shadow query from the point towards the sun meets no ball: sunlight is the facing, 0.5.
    for (const BallDesc& b : kBallsA) CHECK(Sphere(point, toSun, b.centre, b.radius) < 0.f);
    // The red byte: 0.80 x (0.25 + 0.75 x 0.5) = 0.5, 127.5, rounded 128 (the spec's floor in the sun, 128 124 115).
    CHECK(Byte(0.80f * (0.25f + 0.75f * 0.5f)) == 128);
    // The blue ball, custom index 3: its object-to-world matrix's last column is its centre, y 0.6; kBalls[2].
    const glm::mat4 one(1.f);
    const glm::mat4 blue = glm::translate(one, {1.05f, 0.6f, 0.35f}) * glm::scale(one, glm::vec3{0.6f});
    CHECK(Near(blue[3].y, 0.6, 1e-6) && 3 - 1 == 2);
    // Pixel (200, 135) meets the blue ball (custom index 3) first.
    const glm::vec3 d2 = Ray(kEyeA, 0.6f, 200.f, 135.f, 320.f);
    CHECK(Sphere(kEyeA, d2, kBallsA[2].centre, kBallsA[2].radius) > 0.f && Sphere(kEyeA, d2, kBallsA[0].centre, kBallsA[0].radius) < 0.f);
    // The red ball's shadow at (136, 205): the second query from that floor point meets the red ball.
    const glm::vec3 d3 = Ray(kEyeA, 0.6f, 136.f, 205.f, 320.f);
    const glm::vec3 p3 = kEyeA + d3 * (-kEyeA.y / d3.y);
    CHECK(Sphere(p3, toSun, kBallsA[0].centre, kBallsA[0].radius) > 0.f);
}
TRACE(step12)
{
    Pipelines::DispatchSize groups = Pipelines::DispatchFor({320u, 320u, 1u}, {8u, 8u, 1u});   // 40 x 40 x 1: one lane a pixel
    CHECK(groups.x == 40u && groups.y == 40u && groups.z == 1u);
}

// ---- Step 13: the strip's numbers ----
TRACE(step13)
{
    int width = 640, view = 320;                                // the picture and one view, at the checks' size
    int length = width - 160;                                   // 480: each bar's whole length, from x = 16
    CHECK(length == 480 && view == 320);
    int coloured = std::max(4, int(0.75f * float(length)));     // 360: a share of 0.75, the first 360 pixels coloured
    CHECK(coloured == 360);
    int least = std::max(4, int(0.001f * float(length)));       // 4: a time near 0 still shows 4 pixels
    CHECK(least == 4);
    glm::vec3 same{0.20f, 0.75f, 0.35f};                        // the tile for a count of 0: bytes 51 191 89
    CHECK(Bytes(same, 51, 191, 89, 0));                         // the spec's "The two views are the same", (568, 357)
}
TRACE(byhand_step13)
{
    // The checks read the bars at (24, 345) and (24, 370): x = 24 - 16 = 8, rows 345 - 320 = 25 and 370 - 320 = 50.
    CHECK(24 - 16 == 8 && 345 - 320 >= 14 && 345 - 320 < 32 && 370 - 320 >= 42 && 370 - 320 < 60);
    // The tile at (568, 357): x from 640 - 128 = 512 to 640 - 16 = 624, row 37.
    CHECK(568 >= 512 && 568 < 624 && 357 - 320 >= 14 && 357 - 320 < 60);
    // Orange and blue bars, as the spec reads them: 242 140 38 and 64 153 242.
    CHECK(Bytes({0.95f, 0.55f, 0.15f}, 242, 140, 38, 0) && Bytes({0.25f, 0.60f, 0.95f}, 64, 153, 242, 0));
    // A share of 1, the longer way: its bar is the whole 480.
    CHECK(std::max(4, int(1.f * 480.f)) == 480);
}

// ---- Step 14: a region ended before it began ----
TRACE(step14)
{
    uint64_t begin = 1'000'000u, end = 980'082u;                // region 1's two timestamps: End written first
    uint64_t ticks = end - begin;                               // 18446744073709531698: unsigned, so it wraps
    CHECK(ticks == 18446744073709531698ull);
    std::vector<std::string> problems =
        Profiling::ValidateTimings({{"the pipeline", double(ticks)}}, 2'500'000.0);   // one problem, in a frame of 2.5 ms
    CHECK(problems.size() == 1u);
    // problems[0]: "the pipeline: longer than the frame containing it; suspect a counter wrap"
    CHECK(!problems.empty() && problems[0] == "the pipeline: longer than the frame containing it; suspect a counter wrap");
}
TRACE(byhand_step14)
{
    // 2 to the 64 nanoseconds are 18446744073709.552 ms: run a22's 18446744073704.148 ms is 5.404 ms less, wrapped.
    CHECK(Near(18446744073709.551616 - 18446744073704.148, 5.404, 0.01));   // a double near 2^44 ms steps by 1/256 ms
    // A region of 0 ns, or less: "not a duration".
    const auto none = Profiling::ValidateTimings({{"inline", 0.0}}, 2'500'000.0);
    CHECK(none.size() == 1u && none[0] == "inline: not a duration; the query was probably never written");
    // A real time inside the frame: no problem.
    CHECK(Profiling::ValidateTimings({{"inline", 800'000.0}}, 2'500'000.0).empty());
}

// ---- Step 15 ----
TRACE(step15)
{
    uint32_t mask = VK_SUBGROUP_FEATURE_BASIC_BIT | VK_SUBGROUP_FEATURE_VOTE_BIT | VK_SUBGROUP_FEATURE_BALLOT_BIT;   // 0b1011
    CHECK(mask == 0b1011u);
    Devices::SubgroupOps ops = Devices::SubgroupOps::FromMask(mask);                 // basic, vote and ballot
    bool enough = ops.Contains(Devices::SubgroupOp::Basic | Devices::SubgroupOp::Ballot);   // true: more than asked is fine
    CHECK(enough);
    bool same = ops == (Devices::SubgroupOp::Basic | Devices::SubgroupOp::Ballot);           // false: == wants the same set
    CHECK(!same);
}
TRACE(byhand_step15)
{
    // A GPU with basic and arithmetic only: no ballot, NotSupported.
    CHECK(!Devices::SubgroupOps::FromMask(VK_SUBGROUP_FEATURE_BASIC_BIT | VK_SUBGROUP_FEATURE_ARITHMETIC_BIT)
               .Contains(Devices::SubgroupOp::Basic | Devices::SubgroupOp::Ballot));
    // 512 x 512: square, 512 = 32 x 16; each picture 256, a multiple of 8.
    CHECK(512u % 16u == 0u && 256u % 8u == 0u);
    // 512 x 256 is refused: the height is not the width.
    CHECK(256u != 512u);
}

// ---- Step 16 ----
TRACE(step16)
{
    glm::mat4 one(1.f);
    glm::mat4 place = glm::translate(one, {1.f, 0.4f, 0.5f}) * glm::scale(one, glm::vec3{0.4f});   // the mirror ball
    glm::vec4 top = place * glm::vec4{0.f, 1.f, 0.f, 1.f};      // (1, 0.8, 0.5): its top, 0.8 up
    CHECK(Near3(glm::vec3(top), {1.f, 0.8f, 0.5f}, 1e-6f));
    uint32_t customIndex = 3u;                                  // the third ball
    uint32_t branch = customIndex + 1u;                         // 4: the shader's mirror case
    CHECK(branch == 4u);
}

// ---- Step 17: Fisher and Yates, by numbers ----
TRACE(step17)
{
    std::vector<uint32_t> rays{0u, 1u, 2u, 3u};                 // four rays, in order
    std::swap(rays[3], rays[1]);                                // i = 3: Below(4) gave 1             0 3 2 1
    CHECK((rays == std::vector<uint32_t>{0u, 3u, 2u, 1u}));
    std::swap(rays[2], rays[2]);                                // i = 2: Below(3) gave 2, it stays   0 3 2 1
    CHECK((rays == std::vector<uint32_t>{0u, 3u, 2u, 1u}));
    std::swap(rays[1], rays[0]);                                // i = 1: Below(2) gave 0             3 0 2 1
    CHECK((rays == std::vector<uint32_t>{3u, 0u, 2u, 1u}));
}
TRACE(byhand_step17)
{
    // The README's shuffle of 65536 rays: the first lane's ray is 17692 for seed 127 and 45162 for seed 1 (the logs),
    // and every ray is there once.
    for (const auto& [seed, first] : {std::pair<uint32_t, uint32_t>{127u, 17692u}, {1u, 45162u}})
    {
        std::vector<uint32_t> rays(256u * 256u);
        std::iota(rays.begin(), rays.end(), 0u);
        Common::CpuRandom random(seed);
        for (uint32_t i = static_cast<uint32_t>(rays.size()) - 1u; i > 0u; --i)
            std::swap(rays[i], rays[random.Below(i + 1u)]);
        CHECK(rays[0] == first);
        std::vector<uint32_t> sorted = rays;
        std::sort(sorted.begin(), sorted.end());
        bool every = true;
        for (uint32_t k = 0u; k < sorted.size(); ++k) every = every && sorted[k] == k;
        CHECK(every);
    }
}

// ---- Step 18: lanes, rays and homes (@question) ----
TRACE(byhand_step18)
{
    const int view = 256;
    // Lane (256, 0): side 1, own place (0, 0), entry 0 of the shuffle: ray 17692 (seed 127).
    const int lx = 256, ly = 0, side = lx >= view ? 1 : 0, ownx = lx - side * view, owny = ly;
    CHECK(side == 1 && ownx == 0 && owny == 0 && owny * view + ownx == 0);
    const int ray = 17692;
    // Its home: (17692 % 256, 17692 / 256) = (28, 69); stored at (28 + 256, 69) = (284, 69).
    CHECK(ray % view == 28 && ray / view == 69 && ray % view + side * view == 284);
    // Lane (60, 128), on the left: ray 128 x 256 + 60 = 32828, its home its own pixel.
    CHECK(128 * view + 60 == 32828 && 32828 % view == 60 && 32828 / view == 128);
    // The sky at (128, 20) of the left picture: the weight 0.855, bytes 104 141 206 (the spec's "In order: the sky").
    const glm::vec3 d = Ray(kEyeB, 0.55f, 128.f, 20.f, 256.f);
    const float weight = std::clamp(d.y * 2.f + 0.3f, 0.f, 1.f);
    CHECK(Near(weight, 0.8548, 1e-3));
    CHECK(Bytes(glm::mix(glm::vec3{0.93f, 0.86f, 0.74f}, glm::vec3{0.32f, 0.50f, 0.82f}, weight), 104, 141, 206, 0));
    // The dispatch: 512 x 256 lanes in groups of 8 x 8: 64 x 32 groups, 131072 lanes.
    const Pipelines::DispatchSize g = Pipelines::DispatchFor({512u, 256u, 1u}, {8u, 8u, 1u});
    CHECK(g.x == 64u && g.y == 32u && 512u * 256u == 131072u);
}

// ---- Step 19: the vote (@question) ----
TRACE(byhand_step19)
{
    // One subgroup of 8 lanes, a row of 8 pixels: the floor (branch 1) and the matte ball (branch 2).
    const uint32_t branch[8] = {1u, 1u, 1u, 2u, 2u, 2u, 1u, 1u};
    uint32_t taken = 0u, countOf2 = 0u, ballotOf2 = 0u;
    for (uint32_t b = 0u; b < 5u; ++b)
    {
        uint32_t mask = 0u;
        for (uint32_t lane = 0u; lane < 8u; ++lane)
            if (branch[lane] == b) mask |= 1u << lane;
        if (b == 2u) { ballotOf2 = mask; countOf2 = static_cast<uint32_t>(std::popcount(mask)); }
        if (mask != 0u) ++taken;
    }
    CHECK(ballotOf2 == 0b00111000u && countOf2 == 3u && taken == 2u);
    // Inclusive count for the elected lane, lane 0 (run b06): only lane 0's own bit, so 1 for its branch, 0 for others.
    uint32_t inclusive = 0u;
    for (uint32_t b = 0u; b < 5u; ++b) if (branch[0] == b) ++inclusive;
    CHECK(inclusive == 1u);
    // A half: 256 x 256 lanes in subgroups of 8: 8192 subgroups; every lane adding (run b08): 65536.
    CHECK(256u * 256u / 8u == 8192u && 8192u * 8u == 65536u);
    // The logs' means: 8496 / 8192 = 1.04 in order, 24035 / 8192 = 2.93 shuffled, 24001 / 8192 = 2.93 with seed 1.
    CHECK(Near(8496.0 / 8192.0, 1.04, 0.005) && Near(24035.0 / 8192.0, 2.93, 0.005) && Near(24001.0 / 8192.0, 2.93, 0.005));
}
