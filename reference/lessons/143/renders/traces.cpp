// Lesson 143's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 143 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Pipelines::DispatchFor,
// RayTracing::AlignUp) and glm, and work the apps' arithmetic as the READMEs and the answer's shaders give it, in C++ on
// floats: App A's clear, the camera's rays through pixels (160, 195) and (234, 112), the floor point lit two ways, the
// ray bent into the ball and out of it, Schlick's F at both sides; App B's box round the white ball, the pool from
// inside for pixel (260, 18), the white ball for pixel (264, 275), the binding table, the exact Fresnel at the surface,
// and the roulette's chance. The helpers below are the shaders' functions (glass.comp, paths.rgen, shapes.rint), line
// for line. What the apps do with each mistake is measured by renders/appvariants.py, not here: the byhand_ traces
// check the arithmetic of Step 1, Step 3's three paths (byhand_step3, with Part 1's camera and cube), the By-hand
// answers and the @question numbers. The pixels are inside the
// regions of the specs' checks (Apps/143a/expected.spec: 146 190 174 200, 228 108 240 116, 282 248 300 262;
// Apps/143b/expected.spec: 240 8 280 28, 232 70 280 84, 352 72 392 96, 240 266 288 284).
#include <Pipelines/Compute.hpp>
#include <RayTracing/AccelerationInputs.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static bool Near3(glm::vec3 v, double x, double y, double z, double tol = 0.0006)
{
    return Near(v.x, x, tol) && Near(v.y, y, tol) && Near(v.z, z, tol);
}
static long Byte(float of1) { return std::lround(double(of1) * 255.0); }   // a value of 0 to 1 as a UNORM byte, rounded
static glm::vec3 Stored(glm::vec3 x) { return 1.f - glm::exp(-x); }  // what both apps store of a radiance
static double Degrees(double cosine) { return glm::degrees(std::acos(cosine)); }

constexpr float kPi = 3.14159265358979f;

// glass.comp's constants (the README's).
static const glm::vec3 kEye{0.f, 2.4f, 4.4f}, kLookAt{0.f, 0.55f, 0.f};
static const glm::vec3 kBallAt{0.f, 0.9f, 0.f};
static const float kBallRadius = 0.6f;
static const glm::vec3 kLightAt{-1.3f, 3.3f, -1.0f};
static const float kLightRadius = 0.8f;
static const glm::vec3 kLightLight{19.f, 16.f, 11.8f};
static const glm::vec3 kTileA{0.80f, 0.78f, 0.74f}, kTileB{0.40f, 0.44f, 0.52f};

// glass.comp's Sphere: where a ray from o along d (length 1) meets a sphere: the nearer root ahead of it, or, from
// inside, the farther; -1 for nowhere.
static float Sphere(glm::vec3 o, glm::vec3 d, glm::vec3 centre, float radius, bool inside)
{
    const glm::vec3 oc = o - centre;
    const float b = glm::dot(oc, d);
    const float disc = b * b - (glm::dot(oc, oc) - radius * radius);
    if (disc < 0.f)
        return -1.f;
    const float root = std::sqrt(disc);
    const float t = inside ? -b + root : -b - root;
    return t > 0.f ? t : -1.f;
}
// glass.comp's camera, for the centre of pixel (x, y) of a 512 x 384 picture.
static glm::vec3 CameraA(int x, int y)
{
    const glm::vec3 forward = glm::normalize(kLookAt - kEye);
    const glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3{0.f, 1.f, 0.f})), up = glm::cross(right, forward);
    const glm::vec2 screen = (glm::vec2{float(x), float(y)} + 0.5f) / glm::vec2{512.f, 384.f} * 2.f - 1.f;
    return glm::normalize(forward + screen.x * (512.f / 384.f) * 0.40f * right - screen.y * 0.40f * up);
}
// glass.comp's Tile: true for kTileA.
static bool TileIsA(glm::vec3 p)
{
    const glm::ivec2 cell = glm::ivec2(glm::floor(glm::vec2{p.x, p.z} / 0.5f));
    return ((cell.x + cell.y) & 1) == 0;
}
static float PdfLight(float d2, float cosLight)
{
    return cosLight <= 0.f ? 0.f : d2 / (cosLight * 4.f * kPi * kLightRadius * kLightRadius);
}
// glass.comp's Fresnel: Schlick's, at the angle on the air side.
static float Schlick(float cosi, float cost, bool inside)
{
    const float c = inside ? cost : cosi;
    return 0.04f + (1.f - 0.04f) * std::pow(1.f - c, 5.f);
}
// The exact Fresnel reflectance (paths.rgen's Fresnel), or 1 where no refracted ray exists; in doubles.
static double Exact(double cosi, double eta)
{
    const double sint2 = eta * eta * (1.0 - cosi * cosi);
    if (sint2 >= 1.0)
        return 1.0;
    const double cost = std::sqrt(1.0 - sint2);
    const double rs = (eta * cosi - cost) / (eta * cosi + cost), rp = (cosi - eta * cost) / (cosi + eta * cost);
    return 0.5 * (rs * rs + rp * rp);
}

// App B: paths.rgen's and shapes.rint's constants (the README's). kEyeB is paths.rgen's kEye.
static const glm::vec3 kEyeB{0.f, -2.6f, 3.f}, kLookAtB{0.f, -0.4f, -1.f};
static const glm::vec3 kPoolMin{-4.f, -3.f, -4.f}, kPoolMax{4.f, 0.f, 4.f};
static const glm::vec3 kAbsorb{0.22f, 0.06f, 0.04f};
struct Ball
{
    glm::vec4 centreRadius;
    glm::vec4 colour;
};
static const Ball kBalls[4]{
    {{-1.3f, -2.45f, -0.9f, 0.55f}, {0.85f, 0.18f, 0.12f, 0.f}},
    {{1.0f, -2.6f, -1.8f, 0.40f}, {0.92f, 0.78f, 0.15f, 0.f}},
    {{0.2f, -2.5f, -0.3f, 0.50f}, {0.90f, 0.90f, 0.88f, 0.f}},
    {{1.5f, -0.9f, -0.6f, 0.45f}, {0.95f, 0.45f, 0.10f, 0.f}},
};
// paths.rgen's camera, for the centre of pixel (x, y) of a 512 x 288 picture.
static glm::vec3 CameraB(int x, int y)
{
    const glm::vec3 forward = glm::normalize(kLookAtB - kEyeB);
    const glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3{0.f, 1.f, 0.f})), up = glm::cross(right, forward);
    const glm::vec2 screen = (glm::vec2{float(x), float(y)} + 0.5f) / glm::vec2{512.f, 288.f} * 2.f - 1.f;
    return glm::normalize(forward + screen.x * (512.f / 288.f) * 0.62f * right - screen.y * 0.62f * up);
}
static glm::vec3 Sky(glm::vec3 d)
{
    const glm::vec3 horizon{1.60f, 1.70f, 1.90f}, zenith{0.70f, 1.10f, 2.20f}, sun{0.3487f, 0.8137f, -0.4650f};
    return glm::mix(horizon, zenith, std::max(d.y, 0.f)) + glm::vec3{5.0f, 4.6f, 3.8f} * std::pow(std::max(glm::dot(d, sun), 0.f), 32.f);
}
// shapes.rint's pool, from inside: the distance the ray leaves it at, and the axis of the face.
static float LeavePool(glm::vec3 o, glm::vec3 d, int& axis)
{
    const glm::vec3 f = glm::max((kPoolMin - o) / d, (kPoolMax - o) / d);
    const float t = std::min(f.x, std::min(f.y, f.z));
    axis = f.x == t ? 0 : (f.y == t ? 1 : 2);
    return t;
}

// ================================================================ Step 1 (and Step 4's lost share)
TRACE(byhand_step1)
{
    // 45 degrees going in: sin(t) = 0.707 / 1.5 = 0.471, t 28.1 degrees; F 0.050
    const double sini = std::sin(glm::radians(45.0));
    CHECK(Near(sini, 0.707, 0.0005) && Near(sini / 1.5, 0.471, 0.0005));
    CHECK(Near(glm::degrees(std::asin(sini / 1.5)), 28.1, 0.05));
    CHECK(Near(Exact(std::cos(glm::radians(45.0)), 1.0 / 1.5), 0.050, 0.0005));
    // the critical angle, 41.8 degrees; past it F is 1
    CHECK(Near(glm::degrees(std::asin(1.0 / 1.5)), 41.8, 0.05));
    CHECK(Exact(std::cos(glm::radians(42.0)), 1.5) == 1.0 && Exact(std::cos(glm::radians(41.0)), 1.5) < 1.0);
    // Step 4: 1 - (0.950^2 + 0.050^2) = 9.5%
    CHECK(Near(1.0 - (0.950 * 0.950 + 0.050 * 0.050), 0.095, 1e-9));
    // Step 5: water's critical angle, 48.8 degrees
    CHECK(Near(glm::degrees(std::asin(1.0 / 1.33)), 48.8, 0.06));
    // Step 1's Deeper box: at 45 degrees going in, r_s -0.303, r_p 0.092, F 0.050
    const double ci45 = std::cos(glm::radians(45.0)), ct45 = std::sqrt(1.0 - (1.0 - ci45 * ci45) / 2.25), eta45 = 1.0 / 1.5;
    const double rs45 = (eta45 * ci45 - ct45) / (eta45 * ci45 + ct45), rp45 = (ci45 - eta45 * ct45) / (ci45 + eta45 * ct45);
    CHECK(Near(rs45, -0.303, 0.0005) && Near(rp45, 0.092, 0.0005));
    CHECK(Near(0.5 * (rs45 * rs45 + rp45 * rp45), 0.050, 0.0005));
}

// ================================================================ Step 3 (and Step 4's 4.8%)
// Part 1's shader.comp in doubles, as renders/measure143.cpp's Expect and diagrams.py's _likeliest have it: the
// camera's ray through the centre of pixel (px, py), the slab test against the cube [-0.5, 0.5]^3, and at each surface
// the likelier branch. Each surface met: the face's axis (0 x, 1 y, 2 z), whether it is the face at +0.5, whether the
// ray met it from inside, the angle from the normal in degrees, and F.
struct Met
{
    int axis;
    bool plusHalf, inside;
    double degrees, F;
};
struct Followed
{
    std::vector<Met> met;
    double firstY, lastY;   // the y of the camera's ray, and of the ray that leaves for the sky
};
static Followed Likeliest(int px, int py)
{
    const glm::dvec3 eye{1.8, 0.45, 2.2}, fwd = glm::normalize(-eye);
    const glm::dvec3 right = glm::normalize(glm::cross(fwd, glm::dvec3{0.0, 1.0, 0.0})), up = glm::cross(right, fwd);
    const double u = ((px % 128 + 0.5) / 128.0 * 2.0 - 1.0) * 0.45, v = (1.0 - (py + 0.5) / 128.0 * 2.0) * 0.45;
    glm::dvec3 o = eye, d = glm::normalize(fwd + u * right + v * up);
    Followed f{{}, d.y, d.y};
    bool inside = false;
    for (int k = 0; k < 64; ++k)
    {
        const glm::dvec3 t0 = (glm::dvec3(-0.5) - o) / d, t1 = (glm::dvec3(0.5) - o) / d;
        const glm::dvec3 lo = glm::min(t0, t1), hi = glm::max(t0, t1);
        const double tn = std::max(lo.x, std::max(lo.y, lo.z)), tf = std::min(hi.x, std::min(hi.y, hi.z));
        if (!inside && (tn > tf || tf < 1e-6))
            break;   // left the glass for good: the sky
        const int axis = inside ? (tf == hi.x ? 0 : tf == hi.y ? 1 : 2) : (tn == lo.x ? 0 : tn == lo.y ? 1 : 2);
        glm::dvec3 n{0.0, 0.0, 0.0};   // the face's outward normal
        n[axis] = (d[axis] > 0.0) == inside ? 1.0 : -1.0;
        const glm::dvec3 p = o + (inside ? tf : tn) * d, facing = inside ? -n : n;
        const double cosi = -glm::dot(d, facing), eta = inside ? 1.5 : 1.0 / 1.5, F = Exact(cosi, eta);
        f.met.push_back({axis, n[axis] > 0.0, inside, Degrees(cosi), F});
        if (F >= 0.5)
        {
            d = d + 2.0 * cosi * facing;
            o = p + 1e-4 * facing;
        }
        else
        {
            const double cost = std::sqrt(1.0 - eta * eta * (1.0 - cosi * cosi));
            d = glm::normalize(eta * d + (eta * cosi - cost) * facing);
            o = p - 1e-4 * facing;
            inside = !inside;
        }
    }
    f.lastY = d.y;
    return f;
}
TRACE(byhand_step3)
{
    // pixel (193, 92): in at the front, z = 0.5, going down; the bottom from inside at 76.6 degrees, F 1; out at the
    // back, z = -0.5, going up. At the front and at the back 4.8% reflects (Step 4's last bullet)
    const Followed chevron = Likeliest(193, 92);
    CHECK(chevron.met.size() == 3u && chevron.firstY < 0.0 && chevron.lastY > 0.0);
    CHECK(chevron.met[0].axis == 2 && chevron.met[0].plusHalf && !chevron.met[0].inside);
    CHECK(chevron.met[1].axis == 1 && !chevron.met[1].plusHalf && chevron.met[1].inside && chevron.met[1].F == 1.0);
    CHECK(Near(chevron.met[1].degrees, 76.6, 0.05));
    CHECK(chevron.met[2].axis == 2 && !chevron.met[2].plusHalf && chevron.met[2].inside);
    CHECK(Near(chevron.met[0].F, 0.048, 0.0005) && Near(chevron.met[2].F, 0.048, 0.0005));
    // pixel (43, 61): the same off the side x = -0.5, at 60.8 degrees, and it leaves going down
    const Followed side = Likeliest(43, 61);
    CHECK(side.met.size() == 3u && side.lastY < 0.0);
    CHECK(side.met[0].axis == 2 && side.met[0].plusHalf && !side.met[0].inside);
    CHECK(side.met[1].axis == 0 && !side.met[1].plusHalf && side.met[1].inside && side.met[1].F == 1.0);
    CHECK(Near(side.met[1].degrees, 60.8, 0.05));
    CHECK(side.met[2].axis == 2 && !side.met[2].plusHalf && side.met[2].inside);
    // pixel (208, 95), in the chevron's rectangle (177, 88) to (209, 96), enters by the side x = 0.5
    const Followed other = Likeliest(208, 95);
    CHECK(!other.met.empty() && other.met[0].axis == 0 && other.met[0].plusHalf && !other.met[0].inside);
}

// ================================================================ Step 9
TRACE(step9)
{
    VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                           // the stand-in until Step 10 draws
    CHECK(grey.float32[0] == 0.1f && grey.float32[1] == 0.1f && grey.float32[2] == 0.1f && grey.float32[3] == 1.f);
    VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
    CHECK(whole.baseMipLevel == 0u && whole.levelCount == 1u && whole.baseArrayLayer == 0u && whole.layerCount == 1u);
    uint32_t samples = 1024u, seed = 143u;                                     // the two options' defaults
    CHECK(samples == 1024u && seed == 143u);
    uint64_t paths = 512ull * 384ull * samples;                                // 201,326,592: the paths of one frame of the checks' size
    CHECK(paths == 201326592ull);
}
TRACE(byhand_step9)
{
    // 0.1 is stored as the byte 26, and 26 / 255 is 0.1020: above the shadow check's 0.10
    CHECK(Byte(0.1f) == 26);
    CHECK(Near(26.0 / 255.0, 0.1020, 0.00005) && 26.0 / 255.0 > 0.10);
}

// ================================================================ Step 10
TRACE(step10)
{
    Pipelines::DispatchSize groups = Pipelines::DispatchFor({512u, 384u, 1u}, {8u, 8u, 1u});      // 64 x 48 x 1 groups
    CHECK(groups.x == 64u && groups.y == 48u && groups.z == 1u);
    glm::vec3 forward = glm::normalize(glm::vec3{0.f, 0.55f, 0.f} - glm::vec3{0.f, 2.4f, 4.4f});  // (0, -0.388, -0.922)
    CHECK(Near3(forward, 0.0, -0.388, -0.922));
    glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3{0.f, 1.f, 0.f}));              // (1, 0, 0)
    CHECK(Near3(right, 1.0, 0.0, 0.0, 1e-6));
    glm::vec3 up = glm::cross(right, forward);                                                    // (0, 0.922, -0.388)
    CHECK(Near3(up, 0.0, 0.922, -0.388));
    glm::vec2 screen = (glm::vec2{160.f, 195.f} + 0.5f) / glm::vec2{512.f, 384.f} * 2.f - 1.f;    // (-0.373, 0.018)
    CHECK(Near(screen.x, -0.373, 0.0005) && Near(screen.y, 0.018, 0.0005));
    glm::vec3 d = glm::normalize(forward + screen.x * (512.f / 384.f) * 0.4f * right - screen.y * 0.4f * up);  // (-0.195, -0.387, -0.901)
    CHECK(Near3(d, -0.195, -0.387, -0.901) && Near3(d, CameraA(160, 195).x, CameraA(160, 195).y, CameraA(160, 195).z, 1e-6));
    float floorT = -2.4f / d.y;                                             // 6.21: how far the floor, y = 0, is from the eye
    CHECK(Near(floorT, 6.21, 0.005));
    CHECK(Sphere(kEye, d, kBallAt, kBallRadius, false) < 0.f && Sphere(kEye, d, kLightAt, kLightRadius, false) < 0.f);
    glm::vec3 p = glm::vec3{0.f, 2.4f, 4.4f} + floorT * d;                  // (-1.211, 0, -1.194)
    CHECK(Near3(p, -1.211, 0.0, -1.194, 0.001));
    glm::ivec2 cell = glm::ivec2(glm::floor(glm::vec2{p.x, p.z} / 0.5f));   // (-3, -3): an even sum, so kTileA
    CHECK(cell == glm::ivec2(-3, -3) && ((cell.x + cell.y) & 1) == 0 && TileIsA(p));
}
TRACE(step10_ball)
{
    const glm::vec3 b = CameraA(234, 112);   //~
    CHECK(Near3(b, -0.044, -0.232, -0.972));
    float t = Sphere(kEye, b, kBallAt, kBallRadius, false);                // 4.27: the nearer root, where the ray enters the ball
    CHECK(Near(t, 4.27, 0.005));
    glm::vec3 q = kEye + t * b;                                            // (-0.188, 1.411, 0.251): on the ball's top, the camera's side
    CHECK(Near3(q, -0.188, 1.411, 0.251) && q.y > kBallAt.y && q.z > kBallAt.z);
    float behind = Sphere(q + 1e-4f * b, b, kBallAt, kBallRadius, false);  // -1: from just inside, the nearer root is behind the ray
    CHECK(behind == -1.f);
    float across = Sphere(q + 1e-4f * b, b, kBallAt, kBallRadius, true);   // 0.707: the farther root, the way out
    CHECK(Near(across, 0.707, 0.0006));
}
TRACE(byhand_step10)
{
    // the lit floor's region, 146 190 174 200, lies inside the kTileA tile of cell (-3, -3)
    for (int x : {146, 174})
        for (int y : {190, 200})
        {
            const glm::vec3 d = CameraA(x, y), p = kEye - 2.4f / d.y * d;
            CHECK(glm::ivec2(glm::floor(glm::vec2{p.x, p.z} / 0.5f)) == glm::ivec2(-3, -3));
            CHECK(Sphere(kEye, d, kBallAt, kBallRadius, false) < 0.f);
        }
    // a quarter of kTileA is (0.2, 0.195, 0.185); stored (0.181, 0.177, 0.169), bytes 46, 45, 43; 134 / 765 = 0.1752
    const glm::vec3 flat = 0.25f * kTileA, stored = Stored(flat);
    CHECK(Near3(flat, 0.2, 0.195, 0.185, 1e-6) && Near3(stored, 0.181, 0.177, 0.169));
    CHECK(Byte(stored.x) == 46 && Byte(stored.y) == 45 && Byte(stored.z) == 43 && 46 + 45 + 43 == 134);
    CHECK(Near(134.0 / 765.0, 0.1752, 0.00005));
    // the ball: 1 - exp(-0.1) = 0.0952, the byte 24, 0.0941; both regions on the ball see the ball first
    CHECK(Near(1.0 - std::exp(-0.1), 0.0952, 0.00005) && Byte(1.f - std::exp(-0.1f)) == 24 && Near(24.0 / 255.0, 0.0941, 0.00005));
    for (glm::ivec2 at : {glm::ivec2{234, 112}, glm::ivec2{276, 208}, glm::ivec2{228, 108}, glm::ivec2{239, 115}, glm::ivec2{264, 204}, glm::ivec2{287, 211}})
    {
        const glm::vec3 d = CameraA(at.x, at.y);
        const float ball = Sphere(kEye, d, kBallAt, kBallRadius, false);
        CHECK(ball > 0.f && (d.y >= 0.f || ball < -2.4f / d.y) && Sphere(kEye, d, kLightAt, kLightRadius, false) < 0.f);
    }
    // 500 by 380: 63 by 48 groups, 504 by 384 invocations
    const Pipelines::DispatchSize odd = Pipelines::DispatchFor({500u, 380u, 1u}, {8u, 8u, 1u});
    CHECK(odd.x == 63u && odd.y == 48u && odd.x * 8u == 504u && odd.y * 8u == 384u);
    // kTileB flat: 0.1072
    const glm::vec3 b = Stored(0.25f * kTileB);
    CHECK(Near((Byte(b.x) + Byte(b.y) + Byte(b.z)) / 765.0, 0.1072, 0.00005));
    // What you see now: no pixel sees the light (it is above the picture), and every ray of the top row goes down, to
    // the floor
    bool lightSeen = false, topDown = true;
    for (int y = 0; y < 384; ++y)
        for (int x = 0; x < 512; ++x)
            lightSeen = lightSeen || Sphere(kEye, CameraA(x, y), kLightAt, kLightRadius, false) > 0.f;
    for (int x = 0; x < 512; ++x)
        topDown = topDown && CameraA(x, 0).y < 0.f;
    CHECK(!lightSeen && topDown);
}

// ================================================================ Step 11
TRACE(step11)
{
    glm::vec3 p{-1.211f, 0.f, -1.194f}, n{0.f, 1.f, 0.f};      // Step 10's floor point, and the floor's normal
    glm::vec3 outward = glm::normalize(p - kLightAt);          // the light's normal at the point that faces p
    glm::vec3 onLight = kLightAt + kLightRadius * outward;     // (-1.278, 2.502, -1.047)
    CHECK(Near3(onLight, -1.278, 2.502, -1.047));
    glm::vec3 toLight = onLight - p;
    float d2 = glm::dot(toLight, toLight);                     // 6.28: the point is 2.51 away
    CHECK(Near(d2, 6.28, 0.005) && Near(std::sqrt(d2), 2.51, 0.005));
    glm::vec3 w = toLight / std::sqrt(d2);                     // (-0.027, 0.998, 0.059): almost straight up
    CHECK(Near3(w, -0.027, 0.998, 0.059));
    float cosTheta = glm::dot(n, w);                           // 0.998: at the floor
    CHECK(Near(cosTheta, 0.998, 0.0005));
    float cosLight = glm::dot(outward, -w);                    // 1: at the light, which faces p there
    CHECK(Near(cosLight, 1.0, 1e-6));
    float pdfLight = d2 / (cosLight * 4.f * kPi * kLightRadius * kLightRadius);  // 0.781: d^2 over the light's area, 8.04
    CHECK(Near(pdfLight, 0.781, 0.0006) && Near(4.0 * kPi * kLightRadius * kLightRadius, 8.04, 0.005) &&
          Near(pdfLight, PdfLight(d2, cosLight), 1e-6));
    float pdfFloor = cosTheta / kPi;                           // 0.318: the floor's own pdf of the same direction
    CHECK(Near(pdfFloor, 0.318, 0.0005));
    glm::vec3 brought = kTileA / kPi * kLightLight * cosTheta / (pdfLight + pdfFloor);  // (4.39, 3.61, 2.52)
    CHECK(Near3(brought, 4.39, 3.61, 2.52, 0.006));
    float lightShare = pdfLight / (pdfLight + pdfFloor);       // 0.711: of the times w is found, the point on the light found it
    CHECK(Near(lightShare, 0.711, 0.0006));
    const glm::vec3 byFloor = kTileA * kLightLight * pdfFloor / (pdfFloor + pdfLight);   // the floor's own direction, meeting the light there //~
    CHECK(Near3(byFloor, brought.x, brought.y, brought.z, 1e-4) && Near3(byFloor, 4.39, 3.61, 2.52, 0.006));
    CHECK(Near(pdfFloor / (pdfFloor + pdfLight), 0.289, 0.0006) && Near(lightShare + pdfFloor / (pdfFloor + pdfLight), 1.0, 1e-6));
    CHECK(Sphere(p + n * 1e-4f, w, kBallAt, kBallRadius, false) < 0.f);
}
TRACE(byhand_step11)
{
    // the caustic's middle: pixel (291, 255) sees the floor at (0.348, 0, 0.300); towards the light's centre the glass
    // is met 0.41 away, the centre 3.91 away
    const glm::vec3 d = CameraA(291, 255), n{0.f, 1.f, 0.f};
    CHECK(Sphere(kEye, d, kBallAt, kBallRadius, false) < 0.f);
    const glm::vec3 p = kEye - 2.4f / d.y * d;
    CHECK(Near3(p, 0.348, 0.0, 0.300, 0.002));
    const glm::vec3 to = kLightAt - p;
    const float glassT = Sphere(p + n * 1e-4f, glm::normalize(to), kBallAt, kBallRadius, false);
    CHECK(Near(glassT, 0.41, 0.006) && Near(glm::length(to), 3.91, 0.006) && glassT < glm::length(to));
    // and of every point of the light: the ball's shadow covers the whole light seen from there (the light's angular
    // radius about its centre is less than the ball's about the same line)
    const glm::vec3 toBall = kBallAt - p;
    const double between = std::acos(glm::dot(glm::normalize(to), glm::normalize(toBall)));
    CHECK(between + std::asin(kLightRadius / glm::length(to)) < std::asin(kBallRadius / glm::length(toBall)));
    // a point on the light's far side: the cosine at the light is 0 or below, the pdf 0
    CHECK(PdfLight(6.28f, -0.2f) == 0.f && PdfLight(6.28f, 0.f) == 0.f);
}

// ================================================================ Step 12
TRACE(step12)
{
    const glm::vec3 b = CameraA(234, 112);   //~
    const glm::vec3 q = kEye + Sphere(kEye, b, kBallAt, kBallRadius, false) * b;   //~
    glm::vec3 outward = (q - kBallAt) / kBallRadius;        // (-0.314, 0.852, 0.418): the normal, out of the ball
    CHECK(Near3(outward, -0.314, 0.852, 0.418) && Near(glm::length(outward), 1.0, 1e-5));
    float cosi = -glm::dot(b, outward);                     // 0.590: the ray meets the glass at 53.9 degrees
    CHECK(Near(cosi, 0.590, 0.0006) && Near(Degrees(cosi), 53.9, 0.06));
    float eta = 1.f / 1.5f;                                 // going in: air over glass
    float sint2 = eta * eta * (1.f - cosi * cosi);          // 0.290: below 1, a refracted ray exists
    CHECK(Near(sint2, 0.290, 0.0006) && sint2 < 1.f);
    float cost = std::sqrt(1.f - sint2);                    // 0.843: 32.6 degrees, nearer the normal
    CHECK(Near(cost, 0.843, 0.0006) && Near(Degrees(cost), 32.6, 0.06));
    glm::vec3 in = glm::normalize(eta * b + (eta * cosi - cost) * outward);       // (0.112, -0.538, -0.836)
    CHECK(Near3(in, 0.112, -0.538, -0.836) && Near(-glm::dot(in, outward), cost, 1e-5));
    glm::vec3 start = q - 1e-4f * outward;                  // just inside the glass
    CHECK(glm::length(start - kBallAt) < kBallRadius);
    float across = Sphere(start, in, kBallAt, kBallRadius, true);                 // 1.011: to the far side
    CHECK(Near(across, 1.011, 0.0006));
    glm::vec3 q2 = start + across * in;                     // (-0.075, 0.868, -0.594)
    CHECK(Near3(q2, -0.075, 0.868, -0.594));
    glm::vec3 n2 = -(q2 - kBallAt) / kBallRadius;           // turned round: inside, the normal faces the ray
    CHECK(glm::dot(in, n2) < 0.f);
    float cosi2 = -glm::dot(in, n2);                        // 0.843: it meets the far side at 32.6 degrees
    CHECK(Near(cosi2, 0.843, 0.0006) && Near(Degrees(cosi2), 32.6, 0.06) && Near(cosi2, cost, 2e-4));
    CHECK(Near(-glm::dot(in, (q2 - kBallAt) / kBallRadius), -0.843, 0.0006));
    float sint22 = 1.5f * 1.5f * (1.f - cosi2 * cosi2);     // 0.652: below 1 again, so it leaves
    CHECK(Near(sint22, 0.652, 0.0008) && sint22 < 1.f);
    float cost2 = std::sqrt(1.f - sint22);                  // 0.590: out at 53.9 degrees, the angle it came in at
    CHECK(Near(cost2, 0.590, 0.0008) && Near(Degrees(cost2), 53.9, 0.06) && Near(cost2, cosi, 5e-4));
    glm::vec3 out = glm::normalize(1.5f * in + (1.5f * cosi2 - cost2) * n2);      // (0.252, -0.770, -0.586): down, to the floor
    CHECK(Near3(out, 0.252, -0.770, -0.586, 0.001) && out.y < 0.f);
    CHECK(Sphere(q2 - 1e-4f * n2, out, kLightAt, kLightRadius, false) < 0.f);
}
TRACE(byhand_step12)
{
    // the questions: 41.8; 35.3 (0.866 / 1.5 = 0.577), and a skimming ray 41.8; cos^2(50) 0.413, 2.25 x 0.587 = 1.32
    CHECK(Near(glm::degrees(std::asin(1.0 / 1.5)), 41.8, 0.05) && Near(1.0 / 1.5, 0.667, 0.0005));
    const double s60 = std::sin(glm::radians(60.0));
    CHECK(Near(s60, 0.866, 0.0005) && Near(s60 / 1.5, 0.577, 0.0005) && Near(glm::degrees(std::asin(s60 / 1.5)), 35.3, 0.05));
    const double c50 = std::cos(glm::radians(50.0));
    CHECK(Near(c50 * c50, 0.413, 0.0005) && Near(1.0 - 0.413, 0.587, 1e-9) && Near(2.25 * (1.0 - c50 * c50), 1.32, 0.005));
    // a diamond, index 2.42: asin(1 / 2.42) = asin(0.413) = 24.4 degrees
    CHECK(Near(1.0 / 2.42, 0.413, 0.0005) && Near(glm::degrees(std::asin(1.0 / 2.42)), 24.4, 0.05));
    // run a01's reasons, the index ratio upside down: going in with 1.5, sin^2(t) reaches 1 at 41.8 degrees; the
    // trace's ray, cos(i) 0.590 (53.9 degrees), has sin^2(t) 1.47; a ray at 30 degrees bends away, to 48.6
    const double s419 = std::sin(glm::radians(41.9)), s417 = std::sin(glm::radians(41.7));
    CHECK(2.25 * s419 * s419 >= 1.0 && 2.25 * s417 * s417 < 1.0);
    const glm::vec3 top = CameraA(234, 112), topAt = kEye + Sphere(kEye, top, kBallAt, kBallRadius, false) * top;
    const double topCos = -glm::dot(top, (topAt - kBallAt) / kBallRadius);
    CHECK(Near(topCos, 0.590, 0.0006) && Near(2.25 * (1.0 - topCos * topCos), 1.47, 0.005));
    CHECK(Near(glm::degrees(std::asin(1.5 * std::sin(glm::radians(30.0)))), 48.6, 0.05));
    // a chord meets a sphere at the same angle at both ends, for any ray that entered from outside: at most 41.8
    for (int x = 222; x <= 300; x += 6)
        for (int y = 100; y <= 230; y += 5)
        {
            const glm::vec3 d = CameraA(x, y);
            const float t = Sphere(kEye, d, kBallAt, kBallRadius, false);
            if (t < 0.f)
                continue;
            const glm::vec3 q = kEye + t * d, outward = (q - kBallAt) / kBallRadius;
            const float cosi = -glm::dot(d, outward), sint2 = (1.f - cosi * cosi) / 2.25f, cost = std::sqrt(1.f - sint2);
            const glm::vec3 in = glm::normalize(d / 1.5f + (cosi / 1.5f - cost) * outward), start = q - 1e-4f * outward;
            const glm::vec3 q2 = start + Sphere(start, in, kBallAt, kBallRadius, true) * in;
            const float cosi2 = glm::dot(in, (q2 - kBallAt) / kBallRadius);
            CHECK(Near(cosi2, cost, 1e-3) && 2.25f * (1.f - cosi2 * cosi2) < 1.f);
        }
}

// ================================================================ Step 13
TRACE(step13)
{
    const glm::vec3 b = CameraA(234, 112);   //~
    const glm::vec3 q = kEye + Sphere(kEye, b, kBallAt, kBallRadius, false) * b;   //~
    const glm::vec3 outward = (q - kBallAt) / kBallRadius;   //~
    const float cosi = -glm::dot(b, outward), cost = std::sqrt(1.f - (1.f - cosi * cosi) / 2.25f);   //~
    const float cosi2 = cost, cost2 = std::sqrt(1.f - 2.25f * (1.f - cosi2 * cosi2));   //~
    float F0 = ((1.5f - 1.f) / (1.5f + 1.f)) * ((1.5f - 1.f) / (1.5f + 1.f));   // 0.04
    CHECK(Near(F0, 0.04, 1e-6));
    float goingIn = F0 + (1.f - F0) * std::pow(1.f - cosi, 5.f);       // 0.051: at 53.9 degrees, one path in twenty reflects
    CHECK(Near(goingIn, 0.051, 0.0005) && Near(goingIn, Schlick(cosi, cost, false), 1e-6) && Near(1.0 / goingIn, 20.0, 0.6));
    glm::vec3 mirror = b + 2.f * cosi * outward;                        // (-0.415, 0.774, -0.479): up and to the left
    CHECK(Near3(mirror, -0.415, 0.774, -0.479) && Near(glm::length(mirror), 1.0, 1e-5) && mirror.y > 0.f && mirror.x < 0.f);
    float lightT = Sphere(q + 1e-4f * outward, mirror, kLightAt, kLightRadius, false);   // 1.73: the reflected ray meets the light
    CHECK(Near(lightT, 1.73, 0.005));
    glm::vec3 onAverage = goingIn * kLightLight;                        // (0.97, 0.82, 0.60): the light, (19, 16, 11.8), a twentieth of the time
    CHECK(Near3(onAverage, 0.97, 0.82, 0.60, 0.006));
    float comingOut = F0 + (1.f - F0) * std::pow(1.f - cost2, 5.f);     // 0.051: at the far side, the air's cosine is cost2
    CHECK(Near(comingOut, 0.051, 0.0005) && Near(comingOut, Schlick(cosi2, cost2, true), 1e-6));
    float glassSide = F0 + (1.f - F0) * std::pow(1.f - cosi2, 5.f);     // 0.040: the glass side's cosine there: too small
    CHECK(Near(glassSide, 0.040, 0.0005) && glassSide < comingOut);
}
TRACE(byhand_step13)
{
    // the exact Fresnel is the same from both sides of one pair of angles: inside at 35 degrees, 0.0861 both ways
    const double ci = std::cos(glm::radians(35.0)), ct = std::sqrt(1.0 - 2.25 * (1.0 - ci * ci));
    CHECK(Near(Exact(ci, 1.5), 0.0861, 0.00005) && Near(Exact(ct, 1.0 / 1.5), 0.0861, 0.00005));
    // water's F0: (0.33 / 2.33)^2 = 0.1416^2 = 0.020
    CHECK(Near(0.33 / 2.33, 0.1416, 0.00005) && Near(0.1416 * 0.1416, 0.020, 0.0005));
    // a diamond's F0: (1.42 / 3.42)^2 = 0.4152^2 = 0.172, more than four times glass's 0.04
    CHECK(Near(1.42 / 3.42, 0.4152, 0.00005) && Near(0.4152 * 0.4152, 0.172, 0.0005) && 0.172 / 0.04 > 4.0 && 0.172 / 0.04 < 5.0);
    // Schlick at 60 degrees: 0.04 + 0.96 x 0.03125 = 0.07; the exact one 0.089
    CHECK(Near(std::pow(0.5, 5.0), 0.03125, 1e-12) && Near(0.04 + 0.96 * 0.03125, 0.07, 1e-9));
    CHECK(Near(Schlick(0.5f, 0.f, false), 0.07, 1e-6) && Near(Exact(0.5, 1.0 / 1.5), 0.089, 0.0005));
    // inside at 40 degrees: t 74.6 degrees, cos(t) 0.2652; Schlick there 0.04 + 0.96 x 0.2142 = 0.246, the exact 0.245;
    // at cos(40) = 0.766: 0.041
    const double c40 = std::cos(glm::radians(40.0)), t40 = std::sqrt(1.0 - 2.25 * (1.0 - c40 * c40));
    CHECK(Near(t40, 0.2652, 0.00005) && Near(Degrees(t40), 74.6, 0.05) && Near(c40, 0.766, 0.0005));
    CHECK(Near(std::pow(1.0 - 0.2652, 5.0), 0.2142, 0.00005) && Near(0.04 + 0.96 * 0.2142, 0.246, 0.0005));
    CHECK(Near(Schlick(float(c40), float(t40), true), 0.246, 0.0005) && Near(Exact(c40, 1.5), 0.245, 0.0005));
    CHECK(Near(0.04 + 0.96 * std::pow(0.234, 5.0), 0.041, 0.0005));
    // weighted as well as chosen, F 0.5: 0.5 x 0.5 + 0.5 x 0.5 = 0.5, and no F leaves less; F 0.05: 0.0025 + 0.9025 = 0.905
    CHECK(Near(0.5 * 0.5 + 0.5 * 0.5, 0.5, 1e-12));
    for (int k = 0; k <= 100; ++k)
        CHECK(0.01 * k * 0.01 * k + (1.0 - 0.01 * k) * (1.0 - 0.01 * k) >= 0.5 - 1e-12);
    CHECK(Near(0.05 * 0.05, 0.0025, 1e-12) && Near(0.95 * 0.95, 0.9025, 1e-12) && Near(0.0025 + 0.9025, 0.905, 1e-12));
    // F0 not squared: 0.2, five times 0.04
    CHECK(Near((1.5 - 1.0) / (1.5 + 1.0), 0.2, 1e-12) && Near(0.2 / 0.04, 5.0, 1e-9));
}

// ================================================================ Step 15
TRACE(step15)
{
    Ball white{{0.2f, -2.5f, -0.3f, 0.50f}, {0.90f, 0.90f, 0.88f, 0.f}};   // centre and radius, then colour and one unused float
    CHECK(white.centreRadius == kBalls[2].centreRadius && white.colour == kBalls[2].colour);
    glm::vec3 c = glm::vec3(white.centreRadius);
    float r = white.centreRadius.w;
    VkAabbPositionsKHR box{c.x - r, c.y - r, c.z - r, c.x + r, c.y + r, c.z + r};   // (-0.3, -3, -0.8) to (0.7, -2, 0.2)
    CHECK(Near3({box.minX, box.minY, box.minZ}, -0.3, -3.0, -0.8, 1e-6) && Near3({box.maxX, box.maxY, box.maxZ}, 0.7, -2.0, 0.2, 1e-6));
    size_t ballBytes = 4u * sizeof(Ball);                  // 128: four balls of 32 bytes, two vec4 each
    CHECK(ballBytes == 128u && sizeof(Ball) == 32u);
    size_t boxBytes = 5u * sizeof(VkAabbPositionsKHR);     // 120: the pool's box and four more, six floats each
    CHECK(boxBytes == 120u && sizeof(VkAabbPositionsKHR) == 6u * sizeof(float));
}
TRACE(byhand_step15)
{
    // the ball rests on the floor, y = -3; boxes of 60%: (-0.1, -2.8, -0.6) to (0.5, -2.2, 0)
    const glm::vec3 c = glm::vec3(kBalls[2].centreRadius);
    const float r = kBalls[2].centreRadius.w;
    CHECK(c.y - r == kPoolMin.y);
    CHECK(Near3(c - 0.6f * r, -0.1, -2.8, -0.6, 1e-6) && Near3(c + 0.6f * r, 0.5, -2.2, 0.0, 1e-6));
}

// ================================================================ Step 16
TRACE(step16_pool)
{
    const glm::vec3 d = CameraB(260, 18);   //~
    CHECK(Near3(d, 0.017, 0.840, -0.542));
    glm::vec3 farT = glm::max((kPoolMin - kEyeB) / d, (kPoolMax - kEyeB) / d);   // (234.7, 3.09, 12.9): the plane it leaves by, on each axis
    CHECK(Near(farT.x, 234.7, 0.06) && Near(farT.y, 3.09, 0.005) && Near(farT.z, 12.9, 0.05));
    float t = std::min(farT.x, std::min(farT.y, farT.z));                        // 3.09: y's is the nearest
    CHECK(Near(t, 3.09, 0.005) && t == farT.y);
    glm::vec3 p = kEyeB + t * d;                                                 // (0.053, 0, 1.324): on y = 0, going up: the surface
    CHECK(Near3(p, 0.053, 0.0, 1.324) && d.y > 0.f);
    glm::vec3 nearT = glm::min((kPoolMin - kEyeB) / d, (kPoolMax - kEyeB) / d);  // (-234.7, -0.48, -1.85): the other three are behind the ray
    CHECK(Near(nearT.x, -234.7, 0.06) && Near(nearT.y, -0.48, 0.005) && Near(nearT.z, -1.85, 0.005));
    CHECK(std::max(nearT.x, std::max(nearT.y, nearT.z)) < 0.f);
    int axis = -1;   //~
    CHECK(LeavePool(kEyeB, d, axis) == t && axis == 1);
}
TRACE(step16_ball)
{
    const glm::vec3 e = CameraB(264, 275);   //~
    CHECK(Near3(e, 0.032, -0.012, -0.999));
    float ballT = Sphere(kEyeB, e, glm::vec3{0.2f, -2.5f, -0.3f}, 0.5f, false);   // 2.83: the white ball's near side
    CHECK(Near(ballT, 2.83, 0.005));
    glm::vec3 poolFar = glm::max((kPoolMin - kEyeB) / e, (kPoolMax - kEyeB) / e);
    float wallT = std::min(poolFar.x, std::min(poolFar.y, poolFar.z));            // 7.00: the wall z = -4, behind the ball
    CHECK(Near(wallT, 7.00, 0.005) && wallT == poolFar.z && Near((kEyeB + wallT * e).z, -4.0, 1e-5) && wallT > ballT);
}
TRACE(step16_table)
{
    VkDeviceSize handleSize = 32u, handleAlignment = 16u, base = 32u;          // lavapipe's
    VkDeviceSize stride = RayTracing::AlignUp(handleSize, handleAlignment);    // 32: one record
    CHECK(stride == 32u);
    VkDeviceSize raygenSize = RayTracing::AlignUp(stride, base);               // 32: the ray generation region
    CHECK(raygenSize == 32u);
    VkDeviceSize missAt = raygenSize;                                          // 32
    CHECK(missAt == 32u);
    VkDeviceSize hitAt = RayTracing::AlignUp(missAt + stride, base);           // 64
    CHECK(hitAt == 64u);
    VkDeviceSize bytes = hitAt + stride;                                       // 96: the buffer is one base alignment larger, 128
    CHECK(bytes == 96u && bytes + base == 128u);
}
TRACE(byhand_step16)
{
    // the white ball's farther root for the trace's ray, 3.77; its normal there faces away from the ray
    const glm::vec3 e = CameraB(264, 275), c = glm::vec3(kBalls[2].centreRadius);
    const glm::vec3 oc = kEyeB - c;
    const float b = glm::dot(oc, e), disc = b * b - (glm::dot(oc, oc) - 0.25f), farRoot = -b + std::sqrt(disc);
    CHECK(Near(farRoot, 3.77, 0.006));
    CHECK(glm::dot(oc + farRoot * e, e) > 0.f && glm::dot(oc + (-b - std::sqrt(disc)) * e, e) < 0.f);
    // the normal not divided by the radius: half as long on the white ball
    CHECK(Near(glm::length(oc + (-b - std::sqrt(disc)) * e), 0.5, 1e-4));
    // the pool's nearer planes for pixel (260, 18): the farthest of them is -0.48
    const glm::vec3 d = CameraB(260, 18), nearT = glm::min((kPoolMin - kEyeB) / d, (kPoolMax - kEyeB) / d);
    CHECK(Near(std::max(nearT.x, std::max(nearT.y, nearT.z)), -0.48, 0.005));
    // a base alignment of 64: the ray generation region 64, the miss record at 64, the hit record at 128, 160 bytes
    const VkDeviceSize stride = RayTracing::AlignUp(32u, 16u), raygenSize = RayTracing::AlignUp(stride, 64u);
    const VkDeviceSize hitAt = RayTracing::AlignUp(raygenSize + stride, 64u);
    CHECK(raygenSize == 64u && hitAt == 128u && hitAt + stride == 160u);
    // What you see now: the surface's flat blue, bytes 178, 217, 255, 0.8497; half the white ball's colour, 0.4471
    CHECK(Byte(0.7f) == 178 && Byte(0.85f) == 217 && Byte(1.0f) == 255 && Near((178 + 217 + 255) / 765.0, 0.8497, 0.00005));
    const glm::vec3 half = 0.5f * glm::vec3(kBalls[2].colour);
    CHECK(Near((Byte(half.x) + Byte(half.y) + Byte(half.z)) / 765.0, 0.4471, 0.00005));
    // the four regions on the surface see the surface (a y face, going up); the ball's two regions see the white ball
    for (glm::ivec2 at : {glm::ivec2{260, 18}, glm::ivec2{256, 77}, glm::ivec2{372, 84}, glm::ivec2{368, 28}})
    {
        int axis = -1;
        const glm::vec3 ray = CameraB(at.x, at.y);
        const float leave = LeavePool(kEyeB, ray, axis);
        CHECK(axis == 1 && ray.y > 0.f);
        for (const Ball& ball : kBalls)
        {
            const float met = Sphere(kEyeB, ray, glm::vec3(ball.centreRadius), ball.centreRadius.w, false);
            CHECK(met < 0.f || met > leave);
        }
    }
    for (glm::ivec2 at : {glm::ivec2{264, 275}, glm::ivec2{268, 227}})
    {
        int axis = -1;
        const glm::vec3 ray = CameraB(at.x, at.y);
        const float met = Sphere(kEyeB, ray, c, 0.5f, false);
        CHECK(met > 0.f && met < LeavePool(kEyeB, ray, axis));
    }
}

// ================================================================ Step 17
TRACE(step17)
{
    const glm::vec3 d = CameraB(260, 18);   //~
    int axis = -1;   //~
    const float t = LeavePool(kEyeB, d, axis);   //~
    glm::vec3 n{0.f, -1.f, 0.f};                           // Step 16's normal at the surface: down, into the water
    float cosi = -glm::dot(d, n);                          // 0.840: 32.8 degrees from straight up
    CHECK(Near(cosi, 0.840, 0.0006) && Near(Degrees(cosi), 32.8, 0.06));
    float eta = 1.33f;                                     // water over air
    float sint2 = eta * eta * (1.f - cosi * cosi);         // 0.520: below 1, inside the window
    CHECK(Near(sint2, 0.520, 0.0006) && sint2 < 1.f);
    float cost = std::sqrt(1.f - sint2);                   // 0.693: 46.1 degrees in the air
    CHECK(Near(cost, 0.693, 0.0006) && Near(Degrees(cost), 46.1, 0.06));
    float rs = (eta * cosi - cost) / (eta * cosi + cost);  // 0.235
    CHECK(Near(rs, 0.235, 0.0006));
    float rp = (cosi - eta * cost) / (cosi + eta * cost);  // -0.046
    CHECK(Near(rp, -0.046, 0.0006));
    float F = 0.5f * (rs * rs + rp * rp);                  // 0.029: 3 paths in 100 reflect back down
    CHECK(Near(F, 0.029, 0.0006) && Near(F, Exact(cosi, 1.33), 1e-5));
    glm::vec3 above = glm::normalize(eta * d + (eta * cosi - cost) * n);   // (0.023, 0.693, -0.720): bent away from the normal
    CHECK(Near3(above, 0.023, 0.693, -0.720) && Near(above.y, cost, 1e-5));
    glm::vec3 kept = glm::exp(-kAbsorb * t);               // (0.506, 0.831, 0.884): what 3.09 metres of water leave
    CHECK(Near3(kept, 0.506, 0.831, 0.884) && Near(t, 3.09, 0.005));
    glm::vec3 brings = kept * Sky(above);                  // (0.605, 1.234, 2.010): what a path that leaves adds
    CHECK(Near3(brings, 0.605, 1.234, 2.010, 0.002));
    const glm::vec3 stored = Stored(brings);   // stored alone, a brightness of 0.677; 97 paths in 100 leave //~
    CHECK(Near((stored.x + stored.y + stored.z) / 3.0, 0.677, 0.001) && Near(1.0 - F, 0.97, 0.005));
}
TRACE(byhand_step17)
{
    // the questions: 48.8 (48.753) degrees; 2.6 x tan(48.753) = 2.6 x 1.1404 = 2.97; 0.1416^2 = 0.020; 1.769 x 0.75 = 1.33;
    // exp(-0.66) = 0.52, exp(-0.12) = 0.89
    const double critical = glm::degrees(std::asin(1.0 / 1.33));
    CHECK(Near(critical, 48.753, 0.001) && Near(critical, 48.8, 0.06) && Near(1.0 / 1.33, 0.752, 0.0005));
    CHECK(Near(std::tan(glm::radians(48.753)), 1.1404, 0.00005) && Near(2.6 * 1.1404, 2.97, 0.006));
    CHECK(2.0 * 2.6 * std::tan(glm::radians(critical)) < 6.0 && 2.0 * 2.6 * std::tan(glm::radians(critical)) > 5.9);
    CHECK(Near((1.33 - 1.0) / (1.33 + 1.0), 0.1416, 0.00005) && Near(Exact(1.0, 1.33), 0.020, 0.0005));
    CHECK(Near(1.33 * 1.33, 1.769, 0.0005) && Near(1.33 * 1.33 * 0.75, 1.33, 0.005) && Near(std::pow(std::sin(glm::radians(60.0)), 2.0), 0.75, 1e-9));
    CHECK(Near(std::exp(-0.22 * 3.0), 0.52, 0.005) && Near(std::exp(-0.04 * 3.0), 0.89, 0.005) && Near(0.22 * 3.0, 0.66, 1e-9));
    // the mirror's region (pixel (372, 84)): past the critical angle; the edge's region (pixel (256, 77)): inside the
    // window, F above the sky's region's, and past 41.8 degrees, glass's critical angle
    const glm::vec3 mirror = CameraB(372, 84), edge = CameraB(256, 77), sky = CameraB(260, 18);
    CHECK(1.33 * 1.33 * (1.0 - mirror.y * mirror.y) >= 1.0 && Exact(mirror.y, 1.33) == 1.0);
    CHECK(Degrees(edge.y) < critical && Degrees(edge.y) > 41.8 && Exact(edge.y, 1.33) > Exact(sky.y, 1.33));
    for (int x : {232, 280})
        for (int y : {70, 84})
            CHECK(Degrees(CameraB(x, y).y) < critical && Degrees(CameraB(x, y).y) > glm::degrees(std::asin(1.0 / 1.5)));
    // near the critical angle F climbs to 1
    CHECK(Exact(std::cos(glm::radians(48.7)), 1.33) > 0.6 && Exact(std::cos(glm::radians(45.0)), 1.33) < 0.2);
}

// ================================================================ Step 18
TRACE(step18)
{
    glm::vec3 tp = glm::pow(glm::vec3{0.60f, 0.80f, 0.88f}, glm::vec3{3.f}) * glm::exp(-kAbsorb * 6.f);  // (0.058, 0.357, 0.536)
    CHECK(Near3(tp, 0.058, 0.357, 0.536));
    float p = std::min(std::max(tp.r, std::max(tp.g, tp.b)), 0.95f);   // 0.536: its largest channel
    CHECK(Near(p, 0.536, 0.0006) && p == tp.b);
    bool ends = 0.7f >= p;                                             // true: a number of 0.7 ends the path
    CHECK(ends);
    glm::vec3 on = tp / p;                                             // (0.108, 0.666, 1): what a path that goes on carries
    CHECK(Near3(on, 0.108, 0.666, 1.0));
}
TRACE(byhand_step18)
{
    // (0.97, 0.99, 1.0): p is 0.95, one path in twenty ends
    const glm::vec3 white{0.97f, 0.99f, 1.0f};
    const float p = std::min(std::max(white.r, std::max(white.g, white.b)), 0.95f);
    CHECK(p == 0.95f && Near(1.0 / (1.0 - p), 20.0, 1e-4));
    // run b19's reason: a path that goes on with chance c and is divided by c brings what it would have, on average
    for (double chance : {0.2, 0.536, 0.95})
        CHECK(Near(chance * (0.357 / chance) + (1.0 - chance) * 0.0, 0.357, 1e-12));
}
