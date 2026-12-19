// Lesson 122's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 122 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (RayTracing::AlignUp) and glm,
// and work the apps' arithmetic as the READMEs and the answer give it (MakeBeads, the instance's transform, the
// quadratic, Blinn-Phong, the backdrop and the sky, the height field and its tiles, the march, the cloud layer, the
// shadow ray, the binding tables). What the apps do with each mistake is measured by renders/appvariants.py, not here:
// the byhand_ traces check the arithmetic of the By-hand answers and the @question numbers. Every colour worked here,
// stored as a byte, is the colour the apps' specs expect at that pixel (Apps/122a and 122b, expected.spec):
// rgb(225, 170, 92), (39, 58, 82), (103, 146, 200), (69, 80, 101) for App A; (146, 175, 221), (81, 106, 128),
// (231, 234, 240), (91, 104, 121) for App B; and the tables' 96, 128 and 160 bytes are what the reference apps log
// (renders/appvariants.out, renders/steplogs.out).
#include <RayTracing/AccelerationInputs.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#undef near   // the page's names; windows.h, if any header brings it, defines both empty
#undef far

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static bool Near3(glm::vec3 v, double x, double y, double z, double tol = 0.0006)
{
    return Near(v.x, x, tol) && Near(v.y, y, tol) && Near(v.z, z, tol);
}
static long Byte(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded

// Lesson 120's sRGB curve, as both apps' camera.rgen stores each channel: light, 0 to 1, to the number stored.
static float Encode(float light)
{
    light = std::clamp(light, 0.f, 1.f);
    return light <= 0.0031308f ? 12.92f * light : 1.055f * std::pow(light, 1.f / 2.4f) - 0.055f;
}
static bool Stored(glm::vec3 light, long r, long g, long b)
{
    return Byte(Encode(light.r)) == r && Byte(Encode(light.g)) == g && Byte(Encode(light.b)) == b;
}

// ---------------------------------------------------------------- App A, as its README and the answer give it
struct Bead
{
    glm::vec4 centreRadius;
    glm::vec4 colour;
};
constexpr uint32_t kRungs = 20u;
constexpr float kRise = 0.45f, kTwist = 30.f, kStrand = 1.00f, kStrandBead = 0.30f, kBase = 0.45f, kBaseBead = 0.22f;
static const glm::vec3 kStrandColour[2] = {{0.85f, 0.45f, 0.12f}, {0.20f, 0.42f, 0.85f}};
static const glm::vec3 kA{0.25f, 0.70f, 0.25f}, kT{0.80f, 0.20f, 0.20f}, kG{0.85f, 0.75f, 0.15f}, kC{0.55f, 0.25f, 0.80f};
static const glm::vec3 kPairs[4][2] = {{kA, kT}, {kT, kA}, {kG, kC}, {kC, kG}};
static std::vector<Bead> MakeBeads()
{
    std::vector<Bead> beads;
    for (uint32_t k = 0; k < kRungs; ++k)
    {
        const float angle = glm::radians(kTwist * static_cast<float>(k));
        const float y = kRise * (static_cast<float>(k) - 0.5f * static_cast<float>(kRungs - 1u));
        const glm::vec3 out{std::cos(angle), 0.f, std::sin(angle)};
        const glm::vec3 axis{0.f, y, 0.f};
        beads.push_back({glm::vec4(axis + out * kStrand, kStrandBead), glm::vec4(kStrandColour[0], 0.f)});
        beads.push_back({glm::vec4(axis - out * kStrand, kStrandBead), glm::vec4(kStrandColour[1], 0.f)});
        beads.push_back({glm::vec4(axis + out * kBase, kBaseBead), glm::vec4(kPairs[k % 4u][0], 0.f)});
        beads.push_back({glm::vec4(axis - out * kBase, kBaseBead), glm::vec4(kPairs[k % 4u][1], 0.f)});
    }
    return beads;
}
static glm::mat4 Place()
{
    const glm::mat4 one{1.f};
    return glm::translate(one, {0.f, -0.1f, -6.2f}) * glm::rotate(one, glm::radians(-75.f), glm::vec3{0.f, 0.f, 1.f}) *
           glm::scale(one, glm::vec3{0.8f});
}
static const glm::vec3 kLight{-0.4364f, 0.6547f, 0.6172f};
// bead.rint and bead.rchit on the CPU: a world ray from the camera at the origin, against one bead.
struct Hit
{
    bool met;
    float disc, t;
    glm::vec3 N;
    float NL, NH;
    glm::vec3 light;
};
static Hit Shade(const Bead& bead, glm::vec3 worldDir)
{
    const glm::mat4 place = Place(), toHelix = glm::inverse(place);
    const glm::vec3 origin = glm::vec3(toHelix * glm::vec4(0.f, 0.f, 0.f, 1.f));
    const glm::vec3 d = glm::vec3(toHelix * glm::vec4(worldDir, 0.f));
    const glm::vec3 o = origin - glm::vec3(bead.centreRadius);
    const float a = glm::dot(d, d), b = glm::dot(o, d), c = glm::dot(o, o) - bead.centreRadius.w * bead.centreRadius.w;
    Hit h{};
    h.disc = b * b - a * c;
    if (h.disc < 0.f)
        return h;
    h.met = true;
    h.t = (-b - std::sqrt(h.disc)) / a;
    h.N = glm::normalize(glm::mat3(place) * ((o + h.t * d) / bead.centreRadius.w));
    const glm::vec3 H = glm::normalize(kLight - worldDir);
    h.NL = glm::dot(h.N, kLight);
    h.NH = glm::dot(h.N, H);
    h.light = (0.10f + std::max(0.f, h.NL)) * glm::vec3(bead.colour) + glm::vec3(std::pow(std::max(0.f, h.NH), 32.f));
    return h;
}

// camera.rgen of App A (Step 11): a pixel's ray in the world, from the camera at the origin
static glm::vec3 CameraA(float px, float py)
{
    const glm::vec2 screen = glm::vec2((px + 0.5f) / 640.f, (py + 0.5f) / 360.f) * 2.f - 1.f;
    return glm::normalize(glm::vec3(screen.x * (640.f / 360.f) * 0.40f, -screen.y * 0.40f, -1.f));
}

// ---------------------------------------------------------------- App B, as its README and the answer give it
constexpr float kLeft = -36.f, kFar = -60.f, kTileWide = 6.f, kWater = -1.2f, kMargin = 0.3f;
constexpr uint32_t kSamples = 33u;
static float Height(float x, float z)
{
    return 2.2f * std::sin(0.21f * x + 0.4f) * std::cos(0.17f * z) + 1.1f * std::sin(0.43f * x - 0.31f * z + 1.3f) +
           0.45f * std::sin(0.9f * x + 0.83f * z);
}
static float Ground(float x, float z) { return std::max(Height(x, z), kWater); }
static float Above(glm::vec3 p) { return p.y - Ground(p.x, p.z); }   // terrain.rint's Above
static float Thickness(float x, float z)                              // cloud.rahit's, of the point's x and z
{
    return std::sin(0.13f * x + 0.7f * std::sin(0.09f * z)) * std::sin(0.11f * z + 0.5f) + 0.5f * std::sin(0.31f * x + 0.23f * z);
}
static float TileTop(uint32_t i, uint32_t j)   // the highest of a tile's 33 x 33 samples, as BuildScene finds it
{
    const float x0 = kLeft + kTileWide * static_cast<float>(i), z0 = kFar + kTileWide * static_cast<float>(j);
    float top = kWater;
    for (uint32_t v = 0; v < kSamples; ++v)
        for (uint32_t u = 0; u < kSamples; ++u)
            top = std::max(top, Ground(x0 + kTileWide * static_cast<float>(u) / (kSamples - 1u),
                                       z0 + kTileWide * static_cast<float>(v) / (kSamples - 1u)));
    return top;
}
static const glm::vec3 kEye{0.f, 3.6f, -1.f}, kForward{0.f, -0.1736f, -0.9848f}, kUp{0.f, 0.9848f, -0.1736f},
    kRight{1.f, 0.f, 0.f};
static const glm::vec3 kHorizon{0.62f, 0.72f, 0.84f}, kZenith{0.12f, 0.28f, 0.66f}, kHaze{0.62f, 0.72f, 0.84f};
static const glm::vec3 kSunDirection{-0.8772f, 0.4335f, -0.2064f}, kSkyLight{0.20f, 0.24f, 0.30f}, kSunLight{1.00f, 0.94f, 0.82f};
static const glm::vec3 kLake{0.05f, 0.14f, 0.24f};
static glm::vec3 CameraB(float px, float py)
{
    const glm::vec2 screen = glm::vec2((px + 0.5f) / 640.f, (py + 0.5f) / 360.f) * 2.f - 1.f;
    return glm::normalize(kRight * screen.x * (640.f / 360.f) * 0.40f - kUp * screen.y * 0.40f + kForward);
}

// ================================================================ Step 8
TRACE(step8)
{
    VkClearColorValue kBackdrop{{0.10f, 0.12f, 0.18f, 1.f}};   // red, green, blue, alpha: light, 0 to 1; stored 26, 31, 46
    CHECK(kBackdrop.float32[0] == 0.10f && kBackdrop.float32[1] == 0.12f && kBackdrop.float32[2] == 0.18f &&
          kBackdrop.float32[3] == 1.f);
    CHECK(Byte(kBackdrop.float32[0]) == 26 && Byte(kBackdrop.float32[1]) == 31 && Byte(kBackdrop.float32[2]) == 46);
    VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
    CHECK(all.baseMipLevel == 0u && all.levelCount == 1u && all.baseArrayLayer == 0u && all.layerCount == 1u);
}

// ================================================================ Step 9
TRACE(step9)
{
    std::vector<Bead> beads = MakeBeads();                    // 80: four a rung, rungs 0 to 19
    CHECK(beads.size() == 80u);
    glm::vec4 last = beads[79].centreRadius;                  // (0.390, 4.275, 0.225), radius 0.22: rung 19's second base
    CHECK(Near3(glm::vec3(last), 0.390, 4.275, 0.225) && Near(last.w, 0.22, 1e-6));
    CHECK(Near3(glm::vec3(beads[79].colour), 0.85, 0.75, 0.15, 1e-6));   // rung 19 % 4 = 3: C-G, its second base G
    VkAabbPositionsKHR box{last.x - last.w, last.y - last.w, last.z - last.w,
                           last.x + last.w, last.y + last.w, last.z + last.w};  // x 0.170 to 0.610, y 4.055 to 4.495, z 0.005 to 0.445
    CHECK(Near(box.minX, 0.170, 0.0006) && Near(box.maxX, 0.610, 0.0006) && Near(box.minY, 4.055, 0.0006) &&
          Near(box.maxY, 4.495, 0.0006) && Near(box.minZ, 0.005, 0.0006) && Near(box.maxZ, 0.445, 0.0006));
    VkDeviceSize stride = sizeof(VkAabbPositionsKHR);         // 24: six floats; box k starts 24 k bytes in
    CHECK(stride == 24u);
    const glm::mat4 one{1.f};
    glm::mat4 place = glm::translate(one, {0.f, -0.1f, -6.2f}) * glm::rotate(one, glm::radians(-75.f), glm::vec3(0.f, 0.f, 1.f)) *
                      glm::scale(one, glm::vec3{0.8f});       // scaled by 0.8, turned -75 degrees about z, moved
    CHECK(place == Place());
    glm::vec3 seen = glm::vec3(place * glm::vec4(glm::vec3(last), 1.f));  // (3.384, 0.484, -6.020): upper right, 6 in front
    CHECK(Near3(seen, 3.384, 0.484, -6.020));
}
TRACE(byhand_step9)
{
    const std::vector<Bead> beads = MakeBeads();
    const glm::vec4 b0 = beads[0].centreRadius;   // centre (1, -4.275, 0), radius 0.3
    CHECK(Near3(glm::vec3(b0), 1.0, -4.275, 0.0) && Near(b0.w, 0.3, 1e-6));
    CHECK(Near(b0.x - b0.w, 0.7, 1e-5) && Near(b0.x + b0.w, 1.3, 1e-5) && Near(b0.y - b0.w, -4.575, 1e-5) &&
          Near(b0.y + b0.w, -3.975, 1e-5) && Near(b0.z - b0.w, -0.3, 1e-5) && Near(b0.z + b0.w, 0.3, 1e-5));
    CHECK(79u * sizeof(VkAabbPositionsKHR) == 1896u);
    CHECK(sizeof(Bead) == 32u);   // the README's std430 Bead, two vec4s with no gap: 32 bytes a bead
    // the scale acts first: a bead's centre, scaled alone, is 0.8 of itself
    const glm::mat4 one{1.f};
    CHECK(Near3(glm::vec3(glm::scale(one, glm::vec3{0.8f}) * glm::vec4(1.f, 0.f, 0.f, 1.f)), 0.8, 0.0, 0.0));
    // beads 1 and 33 are blue backbone beads, bead 60 an orange one (Steps 10 and 13)
    CHECK(Near3(glm::vec3(beads[1].colour), 0.20, 0.42, 0.85, 1e-6) && Near3(glm::vec3(beads[33].colour), 0.20, 0.42, 0.85, 1e-6));
    CHECK(Near3(glm::vec3(beads[60].colour), 0.85, 0.45, 0.12, 1e-6));
}

// ================================================================ Step 10
TRACE(step10)
{
    const std::vector<Bead> beads = MakeBeads();   //~
    const glm::mat4 place = Place();               //~
    glm::mat4 toHelix = glm::inverse(place);                                        // the instance's transform undone
    glm::vec3 origin = glm::vec3(toHelix * glm::vec4(0.f, 0.f, 0.f, 1.f));          // (-0.121, 0.032, 7.750): the camera
    CHECK(Near3(origin, -0.121, 0.032, 7.750));
    glm::vec3 d = glm::vec3(toHelix * glm::vec4(0.3066f, 0.0811f, -0.9484f, 0.f));  // (0.001, 0.396, -1.186): 1.25 long
    CHECK(Near3(d, 0.001, 0.396, -1.186) && Near(glm::length(d), 1.25, 0.0002));
    glm::vec4 bead = beads[60].centreRadius;                    // (0, 2.475, 1), radius 0.3: the bead this ray meets first
    CHECK(Near3(glm::vec3(bead), 0.0, 2.475, 1.0) && Near(bead.w, 0.3, 1e-6));
    glm::vec3 o = origin - glm::vec3(bead);                     // (-0.121, -2.443, 6.750): from the bead's centre
    CHECK(Near3(o, -0.121, -2.443, 6.750));
    float a = glm::dot(d, d);                                   // 1.5625
    CHECK(Near(a, 1.5625, 0.0002));
    float b = glm::dot(o, d);                                   // -8.971
    CHECK(Near(b, -8.971, 0.0006));
    float c = glm::dot(o, o) - bead.w * bead.w;                 // 51.454
    CHECK(Near(c, 51.454, 0.001));
    float disc = b * b - a * c;                                 // 0.072: not negative, so the ray meets the bead
    CHECK(Near(disc, 0.072, 0.0006) && disc >= 0.f);
    float t = (-b - std::sqrt(disc)) / a;                       // 5.569: the nearer root
    CHECK(Near(t, 5.569, 0.0006));
    glm::vec3 normal = (o + d * t) / bead.w;                    // (-0.379, -0.783, 0.493): 1 long
    CHECK(Near3(normal, -0.379, -0.783, 0.493, 0.001) && Near(glm::length(normal), 1.0, 0.0006));
}
TRACE(byhand_step10)
{
    const std::vector<Bead> beads = MakeBeads();
    const glm::mat4 place = Place(), toHelix = glm::inverse(place);
    const glm::vec3 origin = glm::vec3(toHelix * glm::vec4(0.f, 0.f, 0.f, 1.f));
    const glm::vec3 d = glm::vec3(toHelix * glm::vec4(0.3066f, 0.0811f, -0.9484f, 0.f));
    const glm::vec3 o = origin - glm::vec3(beads[60].centreRadius);
    const float a = glm::dot(d, d), b = glm::dot(o, d), c = glm::dot(o, o) - 0.09f, disc = b * b - a * c;
    const float t = (-b - std::sqrt(disc)) / a;
    // the page: bead 60 is the bead this ray meets first: of the 80, the nearest root
    {
        float nearest = 1e9f;
        uint32_t which = 0u;
        for (uint32_t k = 0; k < 80u; ++k)
        {
            const Hit h = Shade(beads[k], {0.3066f, 0.0811f, -0.9484f});
            if (h.met && h.t > 0.001f && h.t < nearest)
                nearest = h.t, which = k;
        }
        CHECK(which == 60u);
    }
    // the three pixels' directions the page types are App A's camera's (Step 11)
    CHECK(Near3(CameraA(465.f, 141.f), 0.3066, 0.0811, -0.9484, 0.0001));
    CHECK(Near3(CameraA(80.f, 203.f), -0.4693, -0.0461, -0.8818, 0.0001));
    CHECK(Near3(CameraA(277.f, 237.f), -0.0933, -0.1262, -0.9876, 0.0001));
    // the prose: b and c as printed give disc 0.082
    CHECK(Near(8.971 * 8.971 - 1.5625 * 51.454, 0.082, 0.0006));
    // @question: pixel (80, 203)'s a, 1.5625
    const glm::vec3 d80 = glm::vec3(toHelix * glm::vec4(-0.4693f, -0.0461f, -0.8818f, 0.f));
    CHECK(Near(glm::dot(d80, d80), 1.5625, 0.0003) && Near(1.25 * 1.25, 1.5625, 1e-9));
    // @question: the far root 5.913; its root of disc 0.269
    CHECK(Near(std::sqrt(disc), 0.269, 0.0006) && Near((-b + std::sqrt(disc)) / a, 5.913, 0.0006));
    // @question: the distance in the world, 5.569: t itself
    const glm::vec3 world = glm::vec3(place * glm::vec4(origin + t * d, 1.f));
    CHECK(Near(glm::length(world), 5.569, 0.0006) && Near(glm::length(world), t, 0.0002));
    CHECK(Near3(world, 1.707, 0.452, -5.282, 0.001));
    // @question: a taken as 1: b^2 - c 29.018, its root 5.387, t 3.584
    CHECK(Near(b * b - c, 29.018, 0.002) && Near(std::sqrt(b * b - c), 5.387, 0.0006) && Near(-b - std::sqrt(b * b - c), 3.584, 0.0006));
    // By hand: pixel (277, 237) crosses bead 29's box from 5.630 to 6.116, disc -0.070; it meets bead 33 at 5.353, lit rgb(103, 146, 200)
    const glm::vec3 w277{-0.0933f, -0.1262f, -0.9876f};
    const Hit h29 = Shade(beads[29], w277), h33 = Shade(beads[33], w277);
    CHECK(!h29.met && Near(h29.disc, -0.070, 0.0006));
    CHECK(h33.met && Near(h33.t, 5.353, 0.0006) && Stored(h33.light, 103, 146, 200));
    {   // bead 29's box is crossed behind bead 33's hit, and no other bead is met nearer
        const glm::vec3 o29 = origin, d29 = glm::vec3(toHelix * glm::vec4(w277, 0.f));
        const glm::vec4 c29 = beads[29].centreRadius;
        const glm::vec3 lo = glm::vec3(c29) - c29.w, hi = glm::vec3(c29) + c29.w;
        const glm::vec3 t0 = (lo - o29) / d29, t1 = (hi - o29) / d29;
        const glm::vec3 nr = glm::min(t0, t1), fr = glm::max(t0, t1);
        const float enter = std::max({nr.x, nr.y, nr.z}), leave = std::min({fr.x, fr.y, fr.z});
        CHECK(enter < leave && Near(enter, 5.630, 0.0006) && Near(leave, 6.116, 0.0006) && enter > h33.t);
        float nearest = 1e9f;
        uint32_t which = 0u;
        for (uint32_t k = 0; k < 80u; ++k)
        {
            const Hit h = Shade(beads[k], w277);
            if (h.met && h.t > 0.001f && h.t < nearest)
                nearest = h.t, which = k;
        }
        CHECK(which == 33u);
    }
}

// ================================================================ Step 11
TRACE(step11)
{
    glm::vec2 screen = glm::vec2(20.5f / 640.f, 20.5f / 360.f) * 2.f - 1.f;   // (-0.936, -0.886): pixel (20, 20)'s centre
    CHECK(Near(screen.x, -0.936, 0.0006) && Near(screen.y, -0.886, 0.0006));
    glm::vec3 direction = glm::normalize(glm::vec3(screen.x * (640.f / 360.f) * 0.40f, -screen.y * 0.40f, -1.f));
    CHECK(Near3(direction, -0.531, 0.283, -0.798));
    float up = std::clamp(direction.y * 2.5f + 0.5f, 0.f, 1.f);             // 1: direction.y is 0.283, and 1.208 is clamped
    CHECK(up == 1.f && Near(direction.y * 2.5f + 0.5f, 1.208, 0.0006));
    glm::vec3 sky = glm::mix(glm::vec3(0.010f, 0.012f, 0.020f), glm::vec3(0.060f, 0.080f, 0.130f), up);  // kHigh, all of it
    CHECK(Near3(sky, 0.060, 0.080, 0.130, 1e-6));
    glm::vec3 stored{Encode(sky.r), Encode(sky.g), Encode(sky.b)};          // bytes 69, 80, 101: the check's colour
    CHECK(Byte(stored.r) == 69 && Byte(stored.g) == 80 && Byte(stored.b) == 101);
}
TRACE(byhand_step11)
{
    // Step 12's What you see now: bead 60's colour, flat, stored 237, 179, 97
    CHECK(Stored(glm::vec3(MakeBeads()[60].colour), 237, 179, 97));
}

// ================================================================ Step 12
TRACE(step12)
{
    VkDeviceSize handleSize = 32u, handleAlignment = 16u, base = 32u;          // this GPU's
    VkDeviceSize stride = RayTracing::AlignUp(handleSize, handleAlignment);    // 32: one record
    CHECK(stride == 32u);
    VkDeviceSize region = RayTracing::AlignUp(stride, base);                   // 32: a region of one record
    CHECK(region == 32u);
    VkDeviceSize missAt = region, hitAt = 2u * region, bytes = 3u * region;    // 32, 64, 96: the log line's
    CHECK(missAt == 32u && hitAt == 64u && bytes == 96u);
}
TRACE(byhand_step12)
{
    const VkDeviceSize region = RayTracing::AlignUp(RayTracing::AlignUp(32u, 16u), 64u);
    CHECK(region == 64u && 2u * region == 128u && 3u * region == 192u);
}

// ================================================================ Step 13
TRACE(step13)
{
    const glm::mat4 place = Place();                                                   //~
    const glm::vec3 normal = (glm::vec3(glm::inverse(place) * glm::vec4(0.f, 0.f, 0.f, 1.f)) - glm::vec3(MakeBeads()[60].centreRadius) +  //~
                              5.569f * glm::vec3(glm::inverse(place) * glm::vec4(0.3066f, 0.0811f, -0.9484f, 0.f))) / 0.3f;  //~
    CHECK(Near3(normal, -0.379, -0.783, 0.493, 0.001));
    glm::vec3 N = glm::normalize(glm::mat3(place) * normal);        // (-0.854, 0.163, 0.493): mat3(place) * normal is 0.8 long
    CHECK(Near3(N, -0.854, 0.163, 0.493, 0.001) && Near(glm::length(glm::mat3(place) * normal), 0.8, 0.0006));
    glm::vec3 L{-0.4364f, 0.6547f, 0.6172f};                        // kLightDirection: towards the light, 1 long
    CHECK(Near(glm::length(L), 1.0, 0.0006));
    glm::vec3 V = -glm::vec3(0.3066f, 0.0811f, -0.9484f);           // (-0.307, -0.081, 0.948): towards the camera
    CHECK(Near3(V, -0.307, -0.081, 0.948));
    glm::vec3 H = glm::normalize(L + V);                            // (-0.407, 0.314, 0.858): halfway
    CHECK(Near3(H, -0.407, 0.314, 0.858));
    float diffuse = std::max(0.f, glm::dot(N, L));                  // 0.784
    CHECK(Near(diffuse, 0.784, 0.0006));
    float specular = std::pow(std::max(0.f, glm::dot(N, H)), 32.f);  // 0.002: N · H is 0.822, far from the highlight
    CHECK(Near(specular, 0.002, 0.0006) && Near(glm::dot(N, H), 0.822, 0.0006));
    glm::vec3 material{0.85f, 0.45f, 0.12f};                        // bead 60's colour
    CHECK(material == glm::vec3(MakeBeads()[60].colour));
    glm::vec3 light = (0.10f + diffuse) * material + glm::vec3(specular);  // (0.753, 0.400, 0.108): stored 225, 170, 92
    CHECK(Near3(light, 0.753, 0.400, 0.108, 0.001) && Stored(light, 225, 170, 92));
    CHECK(Stored(Shade(MakeBeads()[60], {0.3066f, 0.0811f, -0.9484f}).light, 225, 170, 92));
}
TRACE(byhand_step13)
{
    const std::vector<Bead> beads = MakeBeads();
    // @question: pixel (80, 203), bead 1: N.L -0.683, N.H -0.168, light (0.020, 0.042, 0.085), stored 39, 58, 82
    const Hit h1 = Shade(beads[1], {-0.4693f, -0.0461f, -0.8818f});
    CHECK(h1.met && Near(h1.NL, -0.683, 0.0006) && Near(h1.NH, -0.168, 0.0006));
    CHECK(Near3(h1.light, 0.020, 0.042, 0.085, 1e-5) && Stored(h1.light, 39, 58, 82) && Byte(Encode(h1.light.b)) == 82);
    {   // bead 1 is what pixel (80, 203)'s ray meets first
        float nearest = 1e9f;
        uint32_t which = 0u;
        for (uint32_t k = 0; k < 80u; ++k)
        {
            const Hit h = Shade(beads[k], {-0.4693f, -0.0461f, -0.8818f});
            if (h.met && h.t > 0.001f && h.t < nearest)
                nearest = h.t, which = k;
        }
        CHECK(which == 1u);
    }
    // @question: without the max, blue (0.10 - 0.683) x 0.85 = -0.495, stored 0
    CHECK(Near((0.10f + h1.NL) * 0.85f, -0.496, 0.002) && Near((0.10 - 0.683) * 0.85, -0.496, 0.0006) && Byte(Encode((0.10f + h1.NL) * 0.85f)) == 0);
    // @question: N 0.8 long: diffuse 0.627
    const Hit h60 = Shade(beads[60], {0.3066f, 0.0811f, -0.9484f});
    CHECK(Near(0.8f * h60.NL, 0.627, 0.0006));
    // @question: H = L + V unnormalised, 1.825 long: N.(L + V) 1.501, its 32nd power about 437,000
    const glm::vec3 LV = kLight - glm::vec3(0.3066f, 0.0811f, -0.9484f);
    CHECK(Near(glm::length(LV), 1.825, 0.0006) && Near(glm::dot(h60.N, LV), 1.50, 0.002) && Near(1.825 * 0.822, 1.50, 0.002));
    CHECK(Near(std::pow(glm::dot(h60.N, LV), 32.f), 437000.0, 2000.0));
}

// ================================================================ Step 14
TRACE(step14)
{
    VkClearColorValue kHorizon{{0.62f, 0.72f, 0.84f, 1.f}};   // App B's horizon: stored 158, 184, 214
    CHECK(Byte(kHorizon.float32[0]) == 158 && Byte(kHorizon.float32[1]) == 184 && Byte(kHorizon.float32[2]) == 214);
}

// ================================================================ Step 15
TRACE(step15)
{
    float x0 = kLeft + kTileWide * 4.f, z0 = kFar;                                    // (-12, -60): tile 4's corner of least x and z
    CHECK(x0 == -12.f && z0 == -60.f);
    float top = Ground(x0 + kTileWide * 11.f / 32.f, z0 + kTileWide * 25.f / 32.f);   // 3.730: sample (11, 25), the tile's highest
    CHECK(Near(top, 3.730, 0.0006) && top == TileTop(4u, 0u));
    VkAabbPositionsKHR box{x0, kWater - 0.05f, z0, x0 + kTileWide, top + kMargin, z0 + kTileWide};  // y -1.25 to 4.030
    CHECK(Near(box.minY, -1.25, 1e-6) && Near(box.maxY, 4.030, 0.0006) && box.maxX == -6.f && box.maxZ == -54.f);
    float lake = Ground(0.744f, -11.299f);                                            // -1.2: Height there is -1.702
    CHECK(lake == kWater && Near(Height(0.744f, -11.299f), -1.702, 0.0006));
}
TRACE(byhand_step15)
{
    // tile 4 holds the highest box top of the 120: 3.73045 + 0.3, the log's 4.03045
    float highest = kWater;
    uint32_t at = 0u;
    for (uint32_t j = 0; j < 10u; ++j)
        for (uint32_t i = 0; i < 12u; ++i)
            if (const float top = TileTop(i, j); top > highest)
                highest = top, at = j * 12u + i;
    CHECK(at == 4u && Near(highest + kMargin, 4.03045, 0.00002));
    // tile 0: its box top 2.109, its highest sample 1.809, at the corner (-36, -54)
    CHECK(Near(TileTop(0u, 0u) + kMargin, 2.109, 0.0006) && Near(TileTop(0u, 0u), 1.809, 0.0006) && TileTop(0u, 0u) == Ground(-36.f, -54.f));
    // b03: tile 4's corners: the highest 2.602, the box top 2.902; the summit's snow at 3.389 is above it
    const float corners = std::max({Ground(-12.f, -60.f), Ground(-6.f, -60.f), Ground(-12.f, -54.f), Ground(-6.f, -54.f)});
    CHECK(Near(corners, 2.602, 0.0006) && Near(corners + kMargin, 2.902, 0.0006) && 3.389f > corners + kMargin);
    // the margin: the samples 0.1875 apart, the steepest slope 1.3347 (renders/boxes.out): 0.2503, under 0.3
    CHECK(Near(kTileWide / 32.f, 0.1875, 1e-6) && Near(1.3347 * 0.1875, 0.2503, 0.0001) && 1.3347 * 0.1875 < kMargin);
}

// ================================================================ Step 16
TRACE(step16)
{
    glm::vec3 o{0.f, 3.6f, -1.f}, d{-0.1799f, -0.0039f, -0.9837f};          // kEye, and pixel (236, 102)'s ray
    CHECK(o == kEye && Near3(d, CameraB(236.f, 102.f).x, CameraB(236.f, 102.f).y, CameraB(236.f, 102.f).z, 0.00006));
    glm::vec3 least{-12.f, -1.25f, -60.f}, greatest{-6.f, 4.0304f, -54.f};  // tile 4's box
    CHECK(Near(greatest.y, TileTop(4u, 0u) + kMargin, 0.0001));
    glm::vec3 t0 = (least - o) / d, t1 = (greatest - o) / d;    // (66.704, 1243.590, 59.978), (33.352, -110.359, 53.878)
    CHECK(Near3(t0, 66.704, 1243.590, 59.978, 0.002) && Near3(t1, 33.352, -110.359, 53.878, 0.002));
    glm::vec3 near = glm::min(t0, t1), far = glm::max(t0, t1);  // in: x 33.352, y -110.359, z 53.878
    CHECK(Near3(near, 33.352, -110.359, 53.878, 0.002) && Near3(far, 66.704, 1243.590, 59.978, 0.002));
    float enter = std::max({near.x, near.y, near.z, 0.001f});   // 53.878: the latest in, across z
    CHECK(Near(enter, 53.878, 0.001) && enter == near.z);
    float leave = std::min({far.x, far.y, far.z, 1000.f});      // 59.978: the earliest out, across z
    CHECK(Near(leave, 59.978, 0.001) && leave == far.z);
    float t = enter;
    float above = Above(o + t * d);                                                    // 0.137: it comes in over the ground
    CHECK(Near(above, 0.137, 0.001));
    t = std::min(t + std::max(0.4f * above, 0.05f), leave); above = Above(o + t * d);  // t 53.933, above 0.105
    CHECK(Near(t, 53.933, 0.001) && Near(above, 0.105, 0.001));
    t = std::min(t + std::max(0.4f * above, 0.05f), leave); above = Above(o + t * d);  // t 53.983: 0.042 is under 0.05; above 0.076
    CHECK(Near(t, 53.983, 0.001) && Near(above, 0.076, 0.001));
    t = std::min(t + std::max(0.4f * above, 0.05f), leave); above = Above(o + t * d);  // t 54.033, above 0.048
    CHECK(Near(t, 54.033, 0.001) && Near(above, 0.048, 0.001));
    t = std::min(t + std::max(0.4f * above, 0.05f), leave); above = Above(o + t * d);  // t 54.083, above 0.021
    CHECK(Near(t, 54.083, 0.001) && Near(above, 0.021, 0.001));
    float next = std::min(t + std::max(0.4f * above, 0.05f), leave);  // 54.133: Above -0.006 there, under the ground
    CHECK(Near(next, 54.133, 0.001) && Near(Above(o + next * d), -0.006, 0.001));
    float mid = 0.5f * (t + next);                                    // 54.108: Above 0.007, so the crossing is past it
    CHECK(Near(mid, 54.108, 0.001) && Near(Above(o + mid * d), 0.007, 0.001));
}
TRACE(byhand_step16)
{
    const glm::vec3 o{0.f, 3.6f, -1.f}, d{-0.1799f, -0.0039f, -0.9837f};
    // the prose: seven more halvings leave 54.122, the point (-9.736, 3.389, -54.239), snow (above kSnow 2.4)
    float lo = 54.0831f, hi = 54.1331f;
    {
        float t = 53.8782f, above = Above(o + t * d);
        for (int i = 0; i < 4; ++i)
            t = std::min(t + std::max(0.4f * above, 0.05f), 59.9776f), above = Above(o + t * d);
        lo = t, hi = std::min(t + std::max(0.4f * above, 0.05f), 59.9776f);
    }
    float first = 0.5f * (lo + hi);
    CHECK(Above(o + first * d) > 0.f);   // the first halving keeps 54.108 to 54.133
    for (int k = 0; k < 8; ++k)
    {
        const float m = 0.5f * (lo + hi);
        if (Above(o + m * d) > 0.f)
            lo = m;
        else
            hi = m;
    }
    CHECK(Near(hi, 54.122, 0.0006) && Near3(o + hi * d, -9.736, 3.389, -54.239, 0.001) && (o + hi * d).y > 2.4f);
    // @question: the bound 0.600; the floor below Above 0.125; 0.05 / 0.600 = 0.083
    CHECK(Near(1.0 / std::sqrt(1.0 + 1.3347 * 1.3347), 0.600, 0.0006) && Near(1.0 / std::sqrt(1.0 + 1.3347 * 1.3347), 1.0 / 1.6678, 0.0001));
    CHECK(Near(0.05 / 0.4, 0.125, 1e-9) && Near(0.05 / 0.600, 0.083, 0.0006) && 0.4f * 0.105f < 0.05f);
    // @question: across y, -110.359
    CHECK(Near((4.0304f - 3.6f) / -0.0039f, -110.359, 0.01));
    // @question: the whole height a step, still at least 0.05: first 54.015; two more (0.058, then 0.05) reach 54.124, under the ground
    {
        float t = 53.8782f, above = Above(o + t * d);
        t = t + std::max(above, 0.05f);
        CHECK(Near(t, 54.015, 0.001));
        above = Above(o + t * d);
        CHECK(Near(above, 0.058, 0.0006));
        t = t + std::max(above, 0.05f);
        above = Above(o + t * d);
        CHECK(Near(above, 0.026, 0.0006) && above < 0.05f);   // under the least step: the next step is 0.05
        t = t + std::max(above, 0.05f);
        CHECK(Near(t, 54.124, 0.001) && Above(o + t * d) <= 0.f);
    }
    // @question: the halving: 0.05 / 256
    CHECK(Near(0.05 / 256.0, 0.000195, 0.0000005));
}

// ================================================================ Step 17
TRACE(step17_sky)
{
    glm::vec2 screen = glm::vec2(300.5f / 640.f, 15.5f / 360.f) * 2.f - 1.f;    // (-0.061, -0.914): pixel (300, 15)
    CHECK(Near(screen.x, -0.061, 0.0006) && Near(screen.y, -0.914, 0.0006));
    glm::vec3 direction = glm::normalize(kRight * screen.x * (640.f / 360.f) * 0.40f - kUp * screen.y * 0.40f + kForward);
    CHECK(Near3(direction, -0.041, 0.175, -0.984, 0.0006));
    float up = std::sqrt(std::clamp(direction.y * 2.5f, 0.f, 1.f));             // 0.661: direction.y is 0.175
    CHECK(Near(up, 0.661, 0.0006));
    glm::vec3 sky = glm::mix(kHorizon, kZenith, up);                             // (0.289, 0.429, 0.721): stored 146, 175, 221
    CHECK(Near3(sky, 0.289, 0.429, 0.721, 0.0006) && Stored(sky, 146, 175, 221));
}
TRACE(step17)
{
    float t = 11.387f;                                                         // gl_HitTEXT
    glm::vec3 point = kEye + glm::vec3(0.0653f, -0.4215f, -0.9045f) * t;       // (0.744, -1.200, -11.299): at kWater, a lake
    CHECK(Near3(point, 0.744, -1.200, -11.299, 0.001) && point.y <= kWater + 0.001f);
    CHECK(Near3(CameraB(350.f, 300.f), 0.0653, -0.4215, -0.9045, 0.00006));   // pixel (350, 300)'s ray
    glm::vec3 lit = kLake * (kSkyLight + kSunLight * std::max(glm::dot(glm::vec3(0.f, 1.f, 0.f), kSunDirection), 0.f));
    CHECK(Near3(lit, 0.032, 0.091, 0.157, 0.0006));
    glm::vec3 colour = glm::mix(lit, kHaze, 1.f - std::exp(-0.008f * t));      // 0.087 of the haze: stored 81, 106, 128
    CHECK(Near(1.f - std::exp(-0.008f * t), 0.087, 0.0006) && Stored(colour, 81, 106, 128));
}
TRACE(byhand_step17)
{
    // Step 16's march finds the lake of pixel (350, 300) 11.387 away: tile 102, (0, -12) to (6, -6)
    const glm::vec3 o = kEye, d = CameraB(350.f, 300.f);
    const glm::vec3 least{0.f, kWater - 0.05f, -12.f}, greatest{6.f, TileTop(6u, 8u) + kMargin, -6.f};
    const glm::vec3 t0 = (least - o) / d, t1 = (greatest - o) / d;
    const glm::vec3 nr = glm::min(t0, t1), fr = glm::max(t0, t1);
    const float leave = std::min({fr.x, fr.y, fr.z, 1000.f});
    float t = std::max({nr.x, nr.y, nr.z, 0.001f}), above = Above(o + t * d);
    float lo = 0.f, hi = 0.f;
    for (int i = 0; i < 96 && t < leave; ++i)
    {
        const float next = std::min(t + std::max(0.4f * above, 0.05f), leave), an = Above(o + next * d);
        if (an <= 0.f)
        {
            lo = t, hi = next;
            break;
        }
        t = next, above = an;
    }
    for (int k = 0; k < 8; ++k)
    {
        const float m = 0.5f * (lo + hi);
        if (Above(o + m * d) > 0.f)
            lo = m;
        else
            hi = m;
    }
    CHECK(Near(hi, 11.387, 0.002));
    CHECK(Near(kSunDirection.y, 0.4335, 1e-6));
}

// ================================================================ Step 18
TRACE(step18)
{
    const VkDeviceSize kMissRecords = 1u, kHitRecords = 1u;   //~
    VkDeviceSize hitAt = RayTracing::AlignUp(32u + kMissRecords * 32u, 32u);   // 64: one miss record from 32
    CHECK(hitAt == 64u);
    VkDeviceSize bytes = hitAt + kHitRecords * 32u;                             // 96: the log line's
    CHECK(bytes == 96u);
}

// ================================================================ Step 19
TRACE(step19)
{
    glm::vec3 d{0.2447f, 0.1604f, -0.9562f};                  // pixel (440, 20)'s ray, upwards
    CHECK(Near3(d, CameraB(440.f, 20.f).x, CameraB(440.f, 20.f).y, CameraB(440.f, 20.f).z, 0.00006));
    float t = (10.f - kEye.y) / d.y;                          // 39.900: where it reaches height 10
    CHECK(Near(t, 39.900, 0.001));
    glm::vec3 p = kEye + d * t;                               // (9.764, 10, -39.153)
    CHECK(Near3(p, 9.764, 10.0, -39.153, 0.001));
    float thick = Thickness(p.x, p.z);                        // 0.767: above kCover, so the any hit keeps it
    CHECK(Near(thick, 0.767, 0.0006) && thick >= 0.15f);
    glm::vec3 cloud{0.80f, 0.82f, 0.87f};                     // kCloudColour, for hit kind 1: stored 231, 234, 240
    CHECK(Stored(cloud, 231, 234, 240));
    VkDeviceSize cloudRecord = 64u + 1u * 32u;                // 96: geometry 1's hit record, one stride after the ground's
    CHECK(cloudRecord == 96u && RayTracing::AlignUp(32u + 1u * 32u, 32u) + 2u * 32u == 128u);   // the table: 128 bytes
}
TRACE(byhand_step19)
{
    // pixel (300, 15): its ray crosses the plane at (-1.489, 10, -36.996), thickness -0.245: ignored, the sky
    const glm::vec3 d{-0.0407f, 0.1749f, -0.9837f};
    CHECK(Near3(d, CameraB(300.f, 15.f).x, CameraB(300.f, 15.f).y, CameraB(300.f, 15.f).z, 0.00006));
    const glm::vec3 p = kEye + d * ((10.f - kEye.y) / d.y);
    CHECK(Near3(p, -1.489, 10.0, -36.996, 0.001) && Near(Thickness(p.x, p.z), -0.245, 0.0006) && Thickness(p.x, p.z) < 0.15f);
}

// ================================================================ Step 20
TRACE(step20)
{
    glm::vec3 point{9.783f, -1.2f, -18.740f};                  // a lake, at kWater
    CHECK(Near3(point, (kEye + CameraB(560.f, 220.f) * 20.82f).x, kWater, (kEye + CameraB(560.f, 220.f) * 20.82f).z, 0.002));
    CHECK(Near((kEye + CameraB(560.f, 220.f) * 20.82f).y, -1.2, 0.002) && Ground(point.x, point.z) == kWater);
    glm::vec3 from = point + glm::vec3(0.f, 1.f, 0.f) * 0.05f;  // (9.783, -1.150, -18.740): lifted kLift along the normal
    CHECK(Near3(from, 9.783, -1.150, -18.740, 1e-4));
    float s = (10.f - from.y) / kSunDirection.y;                // 25.721: where the shadow ray reaches height 10
    CHECK(Near(s, 25.721, 0.001));
    glm::vec3 at = from + kSunDirection * s;                    // (-12.779, 10, -24.049)
    CHECK(Near3(at, -12.779, 10.0, -24.049, 0.001));
    float thick = Thickness(at.x, at.z);                        // 0.692: above kCover, a cloud (Lesson 121, Step 11)
    CHECK(Near(thick, 0.692, 0.0006) && thick >= 0.15f);
    glm::vec3 lit = kLake * kSkyLight;                          // sunSeen 0: the sky's light only
    CHECK(lit == kLake * (kSkyLight + kSunLight * 0.4335f * 0.f));
    glm::vec3 colour = glm::mix(lit, kHaze, 1.f - std::exp(-0.008f * 20.82f));  // stored 91, 104, 121
    CHECK(Stored(colour, 91, 104, 121));
    VkDeviceSize hitAt = RayTracing::AlignUp(32u + 2u * 32u, 32u);          // 96: two miss records from 32
    CHECK(hitAt == 96u && hitAt + 2u * 32u == 160u);   // the table: 160 bytes
}
TRACE(byhand_step20)
{
    // with sunSeen 1 the same lake is stored 98, 120, 140
    const glm::vec3 lit = kLake * (kSkyLight + kSunLight * 0.4335f * 1.f);
    CHECK(Stored(glm::mix(lit, kHaze, 1.f - std::exp(-0.008f * 20.82f)), 98, 120, 140));
}
