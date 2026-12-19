// Lesson 134's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 134 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/PathTracing/PathTracer.cpp), which is linked first, so the answer's
// definitions are what runs. Nothing here needs a GPU: the four functions are arithmetic.
#include <PathTracing/PathTracer.hpp>
#include "trace_support.hpp"

#include <cmath>
#include <cstdint>
#include <vector>

using namespace FRG::PathTracing;
using namespace FRG::RayTracing;

namespace
{
bool Near(Vec3 a, Vec3 b, float eps = 5e-4f)
{
    return std::fabs(a[0] - b[0]) <= eps && std::fabs(a[1] - b[1]) <= eps && std::fabs(a[2] - b[2]) <= eps;
}
float Degrees(Vec3 a, Vec3 b)   // the angle between two unit vectors
{
    return std::acos(std::fmin(1.0f, a[0] * b[0] + a[1] * b[1] + a[2] * b[2])) * 180.0f / 3.14159265358979f;
}
} // namespace

// Step 2: forward (0, 0, -1) and up (0, 1, 0) give right (1, 0, 0), and the true up is up again.
TRACE(byhand_step2)
{
    const PathCamera camera;
    const Ray r = CameraRay(camera, 1u, 0u, {2u, 2u}, 1.0f, 1.0f);   // the right edge, on the centre line: along right
    CHECK(r.direction[0] > 0.0f && std::fabs(r.direction[1]) < 1e-6f);
    // One pixel by numbers: pixel (2, 0) of 4 by 2, through its centre, at a field of 90: u 0.25 x 2, v 0.5
    PathCamera ninety; ninety.verticalFovDegrees = 90.0f;
    CHECK(Near(CameraRay(ninety, 2u, 0u, {4u, 2u}).direction, {0.40825f, 0.40825f, -0.81650f}, 1e-5f));
}

TRACE(step8)
{
    PathCamera camera;                                         // at (0, 0, 0), looking along (0, 0, -1), up (0, 1, 0)
    camera.verticalFovDegrees = 90.0f;                         // tan(90 / 2) is 1: the image reaches 1 up and 1 down
    CHECK(std::fabs(std::tan(camera.verticalFovDegrees * 3.14159265358979f / 360.0f) - 1.0f) < 1e-6f);
    Ray a = CameraRay(camera, 1u, 1u, {3u, 3u});               // a: from (0, 0, 0) along (0, 0, -1): the centre pixel
    CHECK(Near(a.origin, {0.0f, 0.0f, 0.0f}, 0.0f) && Near(a.direction, {0.0f, 0.0f, -1.0f}, 1e-6f));
    Ray b = CameraRay(camera, 1u, 0u, {3u, 3u}, 0.5f, 0.0f);   // b: along (0, 0.707, -0.707): the top edge, u 0, v 1
    CHECK(Near(b.direction, {0.0f, 0.70711f, -0.70711f}));
    WRONG("right_swapped", Near(b.direction, {0.0f, -0.70711f, -0.70711f}));   // By hand 1: b points down
    Ray c = CameraRay(camera, 3u, 0u, {4u, 2u}, 1.0f, 1.0f);   // c: along (0.894, 0, -0.447): u 1 x tan 1 x aspect 2 = 2, v 0
    CHECK(Near(c.direction, {0.89443f, 0.0f, -0.44721f}));
    WRONG("right_swapped", Near(c.direction, {-0.89443f, 0.0f, -0.44721f}));  // By hand 1: c points left
}

// Step 8's table and By hand: the tests' cases.
TRACE(byhand_step8)
{
    // the camera at (1, 2, 3), the centre pixel of 101 by 61
    const PathCamera at{{1.0f, 2.0f, 3.0f}, {0.0f, 0.0f, -1.0f}, {0.0f, 1.0f, 0.0f}, 60.0f};
    const Ray o = CameraRay(at, 50u, 30u, {101u, 61u});
    CHECK(Near(o.origin, {1.0f, 2.0f, 3.0f}, 0.0f) && Near(o.direction, {0.0f, 0.0f, -1.0f}, 1e-5f));
    // a field of 50: the top edge, on the centre line of a 2 by 2 image, is 25 degrees above forward
    const PathCamera f50{{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}, {0.0f, 1.0f, 0.0f}, 50.0f};
    const float top = Degrees(CameraRay(f50, 1u, 0u, {2u, 2u}, 0.0f, 0.0f).direction, f50.forward);
    CHECK(std::fabs(top - 25.0f) < 0.01f);
    WRONG("tan_whole", std::fabs(top - 50.0f) < 0.01f);                       // By hand 2: 50 degrees
    // looking 45 degrees down with the world's up, a field of 60: the top edge 30 degrees from forward
    const float s = std::sqrt(0.5f);
    const PathCamera down{{0.0f, 0.0f, 0.0f}, {0.0f, -s, -s}, {0.0f, 1.0f, 0.0f}, 60.0f};
    CHECK(std::fabs(Degrees(CameraRay(down, 1u, 0u, {2u, 2u}, 0.0f, 0.0f).direction, down.forward) - 30.0f) < 0.01f);
    // ... the centre of 101 by 101 along forward; pixel (0, 1) of 2 by 2 at y forward's y / sqrt(1 + tan^2 30), -0.612
    CHECK(Near(CameraRay(down, 50u, 50u, {101u, 101u}).direction, down.forward, 1e-5f));
    const float leftY = CameraRay(down, 0u, 1u, {2u, 2u}, 0.0f, 0.0f).direction[1];
    CHECK(std::fabs(leftY - (-0.61237f)) < 1e-4f);
    WRONG("right_unnorm", std::fabs(leftY - (-0.65465f)) < 1e-4f);           // By hand 4: y -0.655
    // By hand 4: Step 2's formula, Cross(forward, up) of the leaning camera, is (0.707, 0, 0)
    const Vec3 fw = down.forward, wu = down.up;
    const Vec3 rx{fw[1] * wu[2] - fw[2] * wu[1], fw[2] * wu[0] - fw[0] * wu[2], fw[0] * wu[1] - fw[1] * wu[0]};
    CHECK(Near(rx, {0.70711f, 0.0f, 0.0f}, 1e-5f));
    // row 0 looks up, the last row down, column 0 left
    const PathCamera d;
    CHECK(CameraRay(d, 5u, 0u, {10u, 10u}).direction[1] > 0.0f && CameraRay(d, 5u, 9u, {10u, 10u}).direction[1] < 0.0f);
    CHECK(CameraRay(d, 0u, 5u, {10u, 10u}).direction[0] < 0.0f);
    // every direction unit length
    const Vec3 u = CameraRay(down, 0u, 1u, {13u, 7u}, 0.25f, 0.75f).direction;
    CHECK(std::fabs(u[0] * u[0] + u[1] * u[1] + u[2] * u[2] - 1.0f) < 1e-5f);
    // By hand 3: 1920 by 1080 in integers is 1; the right edge of the centre row, field 90, sees u = 1920 / 1080
    CHECK(1920u / 1080u == 1u);
    PathCamera wide; wide.verticalFovDegrees = 90.0f;
    const Vec3 e = CameraRay(wide, 1919u, 540u, {1920u, 1080u}, 1.0f, 0.0f).direction;
    CHECK(std::fabs(e[0] / -e[2] - 1920.0f / 1080.0f) < 1e-4f);
    WRONG("aspect_int", std::fabs(e[0] / -e[2] - 1.0f) < 1e-4f);              // as wide as tall
}

TRACE(step9)
{
    std::vector<Bounce> path{{true, {1.0f, 1.0f, 1.0f}, {0.5f, 0.5f, 0.5f}},   // step 0: a wall, emits 1, reflects half
                             {false, {}, {}}};                                 // step 1: a miss
    Vec3 a = PathRadiance(path, {0.2f, 0.4f, 0.8f}, 4u);               // a: (1.1, 1.2, 1.4): 1, then the sky times 0.5
    CHECK(Near(a, {1.1f, 1.2f, 1.4f}, 1e-6f));
    Vec3 b = PathRadiance(path, {0.2f, 0.4f, 0.8f}, 0u);               // b: (1, 1, 1): 0 bounces, step 0 alone
    CHECK(Near(b, {1.0f, 1.0f, 1.0f}, 0.0f));
    WRONG("emission_after", Near(b, {0.5f, 0.5f, 0.5f}, 0.0f));        // By hand 1
    Vec3 f = FurnaceRadiance({0.2f, 0.2f, 0.2f}, {0.8f, 0.5f, 0.2f}, 4u);   // f: (0.6723, 0.3875, 0.2499): Step 4's
    CHECK(Near(f, {0.67232f, 0.3875f, 0.24992f}, 1e-5f));
    Vec3 g = FurnaceRadiance({0.5f, 0.5f, 0.5f}, {1.0f, 1.0f, 0.5f}, 3u);   // g: (2, 2, 0.9375): albedo 1, E (n + 1)
    CHECK(Near(g, {2.0f, 2.0f, 0.9375f}, 1e-6f));
    WRONG("no_one_case", std::isnan(g[0]) && std::isnan(g[1]) && g[2] == 0.9375f);   // By hand 3: 0 / 0
}

// Step 9's table and By hand: the tests' cases.
TRACE(byhand_step9)
{
    const Bounce wall{true, {1.0f, 1.0f, 1.0f}, {0.5f, 0.5f, 0.5f}}, miss{false, {}, {}};
    // no steps at all: nothing, not even the sky
    CHECK(Near(PathRadiance(std::span<const Bounce>{}, {1.0f, 1.0f, 1.0f}, 4u), {0.0f, 0.0f, 0.0f}, 0.0f));
    // a miss at step 0: the sky, undimmed
    const std::vector<Bounce> skyOnly{miss};
    CHECK(Near(PathRadiance(skyOnly, {0.2f, 0.4f, 0.8f}, 4u), {0.2f, 0.4f, 0.8f}, 0.0f));
    // a dark white wall, a miss, then a wall emitting 100: the sky alone
    const std::vector<Bounce> after{{true, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}}, miss, {true, {100.0f, 100.0f, 100.0f}, {1.0f, 1.0f, 1.0f}}};
    CHECK(Near(PathRadiance(after, {0.5f, 0.5f, 0.5f}, 8u), {0.5f, 0.5f, 0.5f}, 0.0f));
    // three walls, sky 9: 1, 1.5, 1.75 at 0, 1, 2 bounces; the sky never reached
    const std::vector<Bounce> three{wall, wall, wall};
    CHECK(PathRadiance(three, {9.0f, 9.0f, 9.0f}, 0u)[0] == 1.0f && PathRadiance(three, {9.0f, 9.0f, 9.0f}, 1u)[0] == 1.5f);
    CHECK(PathRadiance(three, {9.0f, 9.0f, 9.0f}, 2u)[0] == 1.75f && PathRadiance(three, {9.0f, 9.0f, 9.0f}, 8u)[0] == 1.75f);
    // a wall reflecting (1, 0.5, 0), then a miss, sky 2: (2, 1, 0)
    const std::vector<Bounce> tint{{true, {0.0f, 0.0f, 0.0f}, {1.0f, 0.5f, 0.0f}}, miss};
    CHECK(Near(PathRadiance(tint, {2.0f, 2.0f, 2.0f}, 3u), {2.0f, 1.0f, 0.0f}, 0.0f));
    // the furnace at the most bounces a uint32_t holds: E / (1 - a), 2
    CHECK(Near(FurnaceRadiance({1.0f, 1.0f, 1.0f}, {0.5f, 0.5f, 0.5f}, 4294967295u), {2.0f, 2.0f, 2.0f}, 0.0f));
    // By hand 4: the path's count in 32 bits at 4,294,967,295 bounces: 0 steps, nothing
    const std::vector<Bounce> path{wall, miss};
    const Vec3 most = PathRadiance(path, {0.2f, 0.4f, 0.8f}, 4294967295u);
    CHECK(Near(most, {1.1f, 1.2f, 1.4f}, 1e-6f));
    WRONG("count32", Near(most, {0.0f, 0.0f, 0.0f}, 0.0f));
    // the loop agrees with the furnace: 3 walls emitting 0.7, reflecting 0.5, 2 bounces
    const std::vector<Bounce> f3(3u, Bounce{true, {0.7f, 0.7f, 0.7f}, {0.5f, 0.5f, 0.5f}});
    CHECK(std::fabs(PathRadiance(f3, {0.0f, 0.0f, 0.0f}, 2u)[0] - FurnaceRadiance({0.7f, 0.7f, 0.7f}, {0.5f, 0.5f, 0.5f}, 2u)[0]) < 1e-6f);
}

TRACE(step10)
{
    PathTracerPlan p = PlanPathTracer({256u, 128u}, 64u, 4u, {8u, 8u, 1u});
    // p.maxRaysPerFrame 10,485,760: 256 x 128 x 64 x 5; p.accumulationBytes 524,288: 16 a pixel
    CHECK(p.maxRaysPerFrame == 10485760ull && p.accumulationBytes == 524288ull);
    // p.groups 32 x 16 x 1: 256 / 8 by 128 / 8
    CHECK(p.groups.x == 32u && p.groups.y == 16u && p.groups.z == 1u);
    CHECK(p.extent.width == 256u && p.extent.height == 128u && p.samplesPerPixel == 64u && p.maxBounces == 4u);
    PathTracerPlan big = PlanPathTracer({7680u, 4320u}, 64u, 8u, {8u, 8u, 1u});
    // big.maxRaysPerFrame 19,110,297,600: more than four times 2^32
    CHECK(big.maxRaysPerFrame == 19110297600ull && big.maxRaysPerFrame > 4ull * 4294967296ull);
    WRONG("rays32", big.maxRaysPerFrame == 1930428416ull);                    // By hand 1
}

// Step 10's table and By hand: the tests' cases.
TRACE(byhand_step10)
{
    const PathTracerPlan hd = PlanPathTracer({1920u, 1080u}, 4u, 3u, {8u, 8u, 1u});
    CHECK(hd.maxRaysPerFrame == 33177600ull && hd.accumulationBytes == 33177600ull);
    CHECK(hd.groups.x == 240u && hd.groups.y == 135u && hd.groups.z == 1u);
    const PathTracerPlan odd = PlanPathTracer({1001u, 7u}, 1u, 0u, {16u, 16u, 1u});
    CHECK(odd.groups.x == 63u && odd.groups.y == 1u && odd.maxRaysPerFrame == 7007ull);
    CHECK(PlanPathTracer({7680u, 4320u}, 64u, 8u, {8u, 8u, 1u}).accumulationBytes == 530841600ull);
    CHECK(19110297600ull - 4ull * 4294967296ull == 1930428416ull);
    // By hand 2: 16,384 by 16,384 is 4 GiB to accumulate into, 0 in 32 bits
    const uint64_t bytes = PlanPathTracer({16384u, 16384u}, 1u, 0u, {8u, 8u, 1u}).accumulationBytes;
    CHECK(bytes == 4294967296ull);
    WRONG("bytes32", bytes == 0ull);
    // By hand 3: maxBounces + 1 in 32 bits at 4,294,967,295 bounces: 0 rays
    const uint64_t rays = PlanPathTracer({2u, 1u}, 1u, 4294967295u, {8u, 8u, 1u}).maxRaysPerFrame;
    CHECK(rays == 2ull * 4294967296ull);
    WRONG("bounces32", rays == 0ull);
}
