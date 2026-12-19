// Lesson 120's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 120 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine's headers (RayTracing::AlignUp)
// and glm, and work the apps' arithmetic as the READMEs and the answer give it: the camera rays, the sky, the light,
// the sRGB curve, the binding table's offsets, the stones' and the pillars' transforms, the camera block, the pinhole
// and the fisheye. What the apps do with each mistake is measured by renders/appvariants.py, not here: the byhand_
// traces check the arithmetic of the By-hand answers and the @question numbers. Where a number is also a check of the
// apps' specs (Apps/120a/expected.spec, Apps/120b/expected.spec), the trace checks the spec's colour too.
#include <RayTracing/AccelerationInputs.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static bool Near3(glm::vec3 a, glm::vec3 b, float tol) { return Near(a.x, b.x, tol) && Near(a.y, b.y, tol) && Near(a.z, b.z, tol); }
static long Byte(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded

// App A's constants (Apps/120a/README.md).
const glm::vec3 kHorizon{1.00f, 0.42f, 0.12f};
const glm::vec3 kZenith{0.04f, 0.10f, 0.32f};
const glm::vec3 kSunDirection{0.2074f, 0.0698f, -0.9758f};
const float     kSunCosRadius = 0.99926f;
const glm::vec3 kSunColour{0.90f, 0.75f, 0.45f};
const glm::vec3 kSkyLight{0.06f, 0.08f, 0.14f};
const glm::vec3 kSunLight{0.95f, 0.62f, 0.34f};

// camera.rgen's Encode, on the CPU (the README's curve).
static float Encode(float light)
{
    light = std::clamp(light, 0.f, 1.f);
    return light <= 0.0031308f ? 12.92f * light : 1.055f * std::pow(light, 1.f / 2.4f) - 0.055f;
}
static glm::vec3 Encode3(glm::vec3 l) { return {Encode(l.x), Encode(l.y), Encode(l.z)}; }
static bool Bytes(glm::vec3 of1, long r, long g, long b, long tol)
{
    return std::labs(Byte(of1.x) - r) <= tol && std::labs(Byte(of1.y) - g) <= tol && std::labs(Byte(of1.z) - b) <= tol;
}

// camera.rgen's ray, and sky.rmiss, on the CPU.
static glm::vec3 CameraRay(float x, float y, float w, float h)
{
    const glm::vec2 s = (glm::vec2(x, y) + 0.5f) / glm::vec2(w, h) * 2.f - 1.f;
    return glm::normalize(glm::vec3(s.x * (w / h) * 0.40f, -s.y * 0.40f, -1.f));
}
static glm::vec3 Sky(glm::vec3 d)
{
    d = glm::normalize(d);
    const float toSun = glm::dot(d, kSunDirection);
    if (toSun > kSunCosRadius) return kSunColour;
    const float up = std::sqrt(std::clamp(d.y * 2.5f, 0.f, 1.f));
    return glm::mix(kHorizon, kZenith, up) + kSunColour * 0.6f * std::pow(std::max(toSun, 0.f), 400.f);
}

// App B (Apps/120b/README.md): the block as Step 14 asks for it, the constants, the pillars.
struct Lens
{
    struct CameraBlock final
    {
        glm::vec3 eye;
        float     pinholeTan;
        glm::vec3 forward;
        float     fisheyeHalf;
        glm::vec3 right;
        float     unused0;
        glm::vec3 up;
        float     unused1;
    };
};
const glm::vec3 kHorizonB{0.80f, 0.86f, 0.92f};
const glm::vec3 kPillar[8] = {{0.90f, 0.20f, 0.20f}, {0.95f, 0.55f, 0.15f}, {0.95f, 0.85f, 0.20f}, {0.35f, 0.80f, 0.25f},
                              {0.15f, 0.70f, 0.70f}, {0.20f, 0.40f, 0.90f}, {0.55f, 0.30f, 0.85f}, {0.90f, 0.35f, 0.65f}};
static glm::vec3 PillarAt(uint32_t k)
{
    const float a = glm::radians(45.f * static_cast<float>(k));
    return {5.f * std::sin(a), 1.5f, -5.f * std::cos(a)};
}
// Where a ray from the eye meets pillar k (an upright box 0.6 by 3 by 0.6), or -1: the closest hit, worked by slabs.
static float PillarDistance(glm::vec3 d, uint32_t k)
{
    const glm::vec3 o{0.f, 1.5f, 0.f}, lo = PillarAt(k) - glm::vec3(0.3f, 1.5f, 0.3f), hi = PillarAt(k) + glm::vec3(0.3f, 1.5f, 0.3f);
    float tn = 0.f, tf = 1e9f;
    for (int i = 0; i < 3; ++i)
    {
        if (std::fabs(d[i]) < 1e-9f) { if (o[i] < lo[i] || o[i] > hi[i]) return -1.f; continue; }
        const float t1 = (lo[i] - o[i]) / d[i], t2 = (hi[i] - o[i]) / d[i];
        tn = std::max(tn, std::min(t1, t2));
        tf = std::min(tf, std::max(t1, t2));
    }
    return tn <= tf && tn > 0.f ? tn * glm::length(d) : -1.f;
}
// The nearest pillar a ray meets, as its custom index (8 - k), or 0 for none.
static uint32_t PillarHit(glm::vec3 d, float* distance)
{
    uint32_t best = 0u;
    float    near = 1e9f;
    for (uint32_t k = 0; k < 8u; ++k)
        if (const float t = PillarDistance(d, k); t > 0.f && t < near) { near = t; best = 8u - k; }
    if (distance) *distance = near;
    return best;
}
struct BCamera
{
    glm::vec3 forward, right, up;
    float     pinholeTan, fisheyeHalf;
};
static BCamera CameraB(float yaw, float pinhole, float fisheye)
{
    const float a = glm::radians(yaw);
    return {{std::sin(a), 0.f, -std::cos(a)}, {std::cos(a), 0.f, std::sin(a)}, {0.f, 1.f, 0.f},
            std::tan(glm::radians(pinhole) * 0.5f), glm::radians(fisheye) * 0.5f};
}
// lens.rgen on the CPU: false where the fisheye stores black and traces nothing.
static bool LensRay(const BCamera& c, uint32_t x, uint32_t y, uint32_t w, uint32_t h, glm::vec3* direction)
{
    const uint32_t halfWidth = w / 2u;
    const bool     fisheye   = x >= halfWidth;
    const glm::vec2 local    = glm::vec2(static_cast<float>(x - (fisheye ? halfWidth : 0u)), static_cast<float>(y)) + 0.5f;
    const glm::vec2 view     = glm::vec2(static_cast<float>(halfWidth), static_cast<float>(h));
    const glm::vec2 q        = (local / view * 2.f - 1.f) * glm::vec2(view.x / view.y, 1.f);
    if (!fisheye)
    {
        *direction = glm::normalize(c.forward + q.x * c.pinholeTan * c.right - q.y * c.pinholeTan * c.up);
        return true;
    }
    const float r = glm::length(q);
    if (r > 1.f) return false;
    const float     theta  = r * c.fisheyeHalf;
    const glm::vec2 around = r > 0.f ? q / r : glm::vec2(0.f);
    *direction = std::cos(theta) * c.forward + std::sin(theta) * (around.x * c.right - around.y * c.up);
    return true;
}
// scene.rchit's colour for what a ray from the eye meets first, stored as it is (App B does not encode).
static glm::vec3 SceneB(glm::vec3 d)
{
    float pillar = 1e9f;
    const uint32_t index = PillarHit(d, &pillar);
    const float floorT = d.y < 0.f ? 1.5f / -d.y * glm::length(d) : 1e9f;
    glm::vec3 base;
    float distance;
    if (index != 0u && pillar < floorT) { base = kPillar[index - 1u]; distance = pillar; }
    else if (d.y < 0.f)
    {
        const glm::vec3 p = glm::vec3(0.f, 1.5f, 0.f) + d * (1.5f / -d.y);
        const int k = static_cast<int>(std::floor(p.x)) + static_cast<int>(std::floor(p.z));
        base = k % 2 == 0 ? glm::vec3(0.85f, 0.85f, 0.80f) : glm::vec3(0.25f, 0.27f, 0.30f);
        distance = floorT;
    }
    else return glm::mix(kHorizonB, glm::vec3(0.20f, 0.38f, 0.70f), std::clamp(glm::normalize(d).y, 0.f, 1.f));
    return glm::mix(base, kHorizonB, std::clamp(distance / 30.f, 0.f, 1.f));
}

// ---- Step 8 ----
TRACE(step8)
{
    VkClearColorValue horizon{{1.00f, 0.42f, 0.12f, 1.f}};                 // kHorizon: red 1, green 0.42, blue 0.12, alpha 1
    CHECK(horizon.float32[0] == 1.f && Near(horizon.float32[1], 0.42, 1e-6) && Near(horizon.float32[2], 0.12, 1e-6));
    VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};   // colour, level 0 and 1 level, layer 0 and 1 layer
    CHECK(all.aspectMask == VK_IMAGE_ASPECT_COLOR_BIT && all.baseMipLevel == 0u && all.levelCount == 1u);
    CHECK(all.baseArrayLayer == 0u && all.layerCount == 1u);
}

// ---- Step 9 ----
TRACE(step9)
{
    glm::mat4 one(1.f);
    glm::mat4 scaled = glm::scale(one, {0.8f, 2.2f, 0.6f});                        // the cube, 1 across, now 0.8 by 2.2 by 0.6
    CHECK(Near3(glm::vec3(scaled * glm::vec4(0.5f, 0.5f, 0.5f, 1.f)), {0.4f, 1.1f, 0.3f}, 1e-5f));
    glm::mat4 turned = glm::rotate(one, glm::radians(30.f), {0.f, 1.f, 0.f}) * scaled;   // then turned 30 degrees about y
    CHECK(Near3(glm::vec3(turned * glm::vec4(0.5f, 0.f, 0.f, 1.f)), {0.3464f, 0.f, -0.2f}, 1e-4f));
    glm::mat4 place = glm::translate(one, {-6.5f, 1.1f, -12.f}) * turned;          // then moved: its centre 1.1 up
    CHECK(Near3(glm::vec3(place * glm::vec4(0.f, 0.f, 0.f, 1.f)), {-6.5f, 1.1f, -12.f}, 1e-5f));
    glm::vec4 foot = place * glm::vec4(0.f, -0.5f, 0.f, 1.f);                       // (-6.5, 0, -12): its base on the plain
    CHECK(Near3(glm::vec3(foot), {-6.5f, 0.f, -12.f}, 1e-5f));
    glm::vec4 side = place * glm::vec4(0.5f, 0.f, 0.f, 1.f);                        // (-6.154, 1.1, -12.2): 0.4 out, turned
    CHECK(Near3(glm::vec3(side), {-6.154f, 1.1f, -12.2f}, 1e-3f));
}
TRACE(byhand_step9)
{
    const glm::mat4 one(1.f);
    // The plain: a scale by 4,000 of the square from -0.5 to 0.5: its corners at 2,000.
    CHECK(Near((glm::scale(one, glm::vec3(4000.f)) * glm::vec4(0.5f, 0.f, 0.5f, 1.f)).x, 2000.0, 1e-3));
    // Stone 1 moved first and turned after (run a30): its centre turned about the plain's centre, to (-11.63, 1.1, -7.14).
    const glm::mat4 wrong = glm::rotate(one, glm::radians(30.f), {0.f, 1.f, 0.f}) * glm::translate(one, {-6.5f, 1.1f, -12.f}) *
                            glm::scale(one, {0.8f, 2.2f, 0.6f});
    CHECK(Near3(glm::vec3(wrong * glm::vec4(0.f, 0.f, 0.f, 1.f)), {-11.63f, 1.1f, -7.14f}, 0.01f));
    // The top of stone 1: 2.2 up, the stone's height.
    const glm::mat4 place = glm::translate(one, {-6.5f, 1.1f, -12.f}) * glm::rotate(one, glm::radians(30.f), {0.f, 1.f, 0.f}) *
                            glm::scale(one, {0.8f, 2.2f, 0.6f});
    CHECK(Near((place * glm::vec4(0.f, 0.5f, 0.f, 1.f)).y, 2.2, 1e-5));
    // The centre not raised (at y 0): the stone half sunk, its base at -1.1.
    const glm::mat4 sunk = glm::translate(one, {-6.5f, 0.f, -12.f}) * glm::rotate(one, glm::radians(30.f), {0.f, 1.f, 0.f}) *
                           glm::scale(one, {0.8f, 2.2f, 0.6f});
    CHECK(Near((sunk * glm::vec4(0.f, -0.5f, 0.f, 1.f)).y, -1.1, 1e-5));
}

// ---- Step 10: the camera's ray and the sky, one pixel ----
TRACE(step10)
{
    glm::vec2 size{640.f, 360.f};                                      // the launch: the picture's width and height
    glm::vec2 pixel{320.f, 2.f};                                       // one invocation's launch ID: the top row, the middle
    glm::vec2 screen = (pixel + 0.5f) / size * 2.f - 1.f;              // (0.002, -0.986): its centre, -1 to 1, y down
    CHECK(Near(screen.x, 0.0016, 1e-4) && Near(screen.y, -0.9861, 1e-4));
    glm::vec3 ray{screen.x * (size.x / size.y) * 0.40f, -screen.y * 0.40f, -1.f};   // (0.001, 0.394, -1): y turned up
    CHECK(Near3(ray, {0.0011f, 0.3944f, -1.f}, 1e-4f));
    glm::vec3 direction = glm::normalize(ray);                         // (0.001, 0.367, -0.930): 21.5 degrees up
    CHECK(Near3(direction, {0.001f, 0.3669f, -0.9302f}, 1e-3f) && Near(glm::degrees(std::asin(direction.y)), 21.5, 0.05));
    CHECK(Near3(direction, CameraRay(320.f, 2.f, 640.f, 360.f), 1e-6f));
    float toSun = glm::dot(direction, kSunDirection);                  // 0.934: the cosine of 21 degrees, far from the disc
    CHECK(Near(toSun, 0.9336, 1e-3) && Near(glm::degrees(std::acos(toSun)), 21.0, 0.05) && toSun < kSunCosRadius);
    float up = std::sqrt(std::clamp(direction.y * 2.5f, 0.f, 1.f));    // 0.958: most of the way to the zenith
    CHECK(Near(up, 0.9578, 1e-3));
    glm::vec3 sky = glm::mix(kHorizon, kZenith, up);                   // (0.081, 0.114, 0.312), in light
    CHECK(Near3(sky, {0.0805f, 0.1135f, 0.3116f}, 1e-3f));
    CHECK(Near3(Sky(direction), sky, 1e-6f));                          // the glow, 0.934 to the power 400, adds nothing
    CHECK(Bytes(Encode3(Sky(direction)), 80, 95, 151, 0));            // the spec's "Looking up, the sky is deep blue"
}
TRACE(byhand_step10)
{
    // @question: the cosine of 2.2 degrees.
    CHECK(Near(std::cos(glm::radians(2.2f)), 0.99926, 5e-6));
    // @question: pixel (20, 176), four rows above the horizon: its y 0.0065, up 0.127; the spec's warm horizon.
    const glm::vec3 d20 = CameraRay(20.f, 176.f, 640.f, 360.f);
    CHECK(Near(d20.y, 0.0065, 1e-4));
    CHECK(Near(std::sqrt(std::clamp(d20.y * 2.5f, 0.f, 1.f)), 0.127, 0.001));
    CHECK(Bytes(Encode3(Sky(d20)), 241, 166, 106, 0));
    // @question: the column the sun is in: 415.1, so pixel 415; and its row 147.3.
    const glm::vec3 s = kSunDirection / -kSunDirection.z;
    const float column = (s.x / (640.f / 360.f * 0.40f) + 1.f) / 2.f * 640.f - 0.5f;
    CHECK(Near(s.x, 0.2125, 1e-4) && Near(column, 415.1, 0.05));
    CHECK(Near((-s.y / 0.40f + 1.f) / 2.f * 360.f - 0.5f, 147.3, 0.05));
    CHECK(Bytes(Encode3(Sky(CameraRay(415.f, 148.f, 640.f, 360.f))), 243, 225, 179, 0));   // the spec's disc: kSunColour
    // @question: pixel (415, 126): 2.59 degrees from the sun, outside the disc; the glow's factor 0.665.
    const glm::vec3 d126 = CameraRay(415.f, 126.f, 640.f, 360.f);
    const float to126 = glm::dot(d126, kSunDirection);
    CHECK(to126 < kSunCosRadius && Near(glm::degrees(std::acos(to126)), 2.59, 0.01));
    CHECK(Near(std::pow(to126, 400.f), 0.665, 0.002));
    CHECK(Bytes(Encode3(Sky(d126)), 237, 195, 171, 0));   // the spec's glow
    // By hand: the sky's red without the square root at (320, 2): up = 0.917, not 0.958.
    CHECK(Near(std::clamp(CameraRay(320.f, 2.f, 640.f, 360.f).y * 2.5f, 0.f, 1.f), 0.917, 0.001));
    // By hand: the radius given in degrees, 2.2: no dot product of unit vectors is more than 1.
    CHECK(glm::dot(glm::normalize(d126), kSunDirection) <= 1.0001f);
    // By hand: kSunDirection has length 1.
    CHECK(Near(glm::length(kSunDirection), 1.0, 1e-4));
    // By hand: the bottom row's ray points down, y -0.37, so up is clamped to 0: the horizon's colour.
    CHECK(CameraRay(320.f, 359.f, 640.f, 360.f).y < 0.f && Sky(CameraRay(320.f, 359.f, 640.f, 360.f)) == kHorizon);
}

// ---- Step 11: the binding table's offsets ----
TRACE(step11)
{
    VkDeviceSize handleSize = 32, handleAlignment = 16, base = 32;           // this GPU's numbers (Lesson 119, Step 2)
    VkDeviceSize stride = RayTracing::AlignUp(handleSize, handleAlignment);  // 32: one handle a record
    CHECK(stride == 32);
    VkDeviceSize raygenSize = RayTracing::AlignUp(stride, base);             // 32: the ray generation region, one record
    CHECK(raygenSize == 32);
    VkDeviceSize missAt = raygenSize;                                        // 32: the miss region starts after it
    CHECK(missAt == 32);
    VkDeviceSize hitAt = RayTracing::AlignUp(missAt + 1 * stride, base);     // 64: one miss record, on a multiple of 32
    CHECK(hitAt == 64);
    VkDeviceSize bytes = hitAt + stride;                                     // 96: the log's "96 bytes"
    CHECK(bytes == 96);
    VkDeviceAddress address = 0x10010;                                       // a buffer at an address 16 past a multiple of 32
    VkDeviceAddress start = RayTracing::AlignUp(address, base);              // 0x10020: the table starts 16 bytes in
    CHECK(start == 0x10020 && start - address == 16);
}
TRACE(byhand_step11)
{
    // A handle size of 48 with the same alignments: stride 48, ray generation region 64, hit at 128, 176 bytes.
    const VkDeviceSize stride = RayTracing::AlignUp(48, 16), raygen = RayTracing::AlignUp(stride, 32);
    CHECK(stride == 48 && raygen == 64 && RayTracing::AlignUp(raygen + stride, 32) == 128 && 128 + stride == 176);
    // The buffer's address already a multiple of 32: start is the address, 0 bytes in.
    CHECK(RayTracing::AlignUp(0x10040, 32) == 0x10040);
    // The buffer is base (32) bytes larger than the table: the start moves at most 31 bytes, so 96 bytes still fit.
    CHECK(RayTracing::AlignUp(0x10001, 32) - 0x10001 == 31 && 31 + 96 <= 96 + 32);
}

// ---- Step 12: the curve ----
TRACE(step12)
{
    float face = 0.0252f;                                 // the stone's dark face, its red in light: 0.42 x 0.06
    CHECK(Near(face, 0.42 * 0.06, 1e-6));
    float stored = Encode(face);                          // 0.172: 1.055 x 0.0252 to the power 1/2.4, less 0.055
    CHECK(Near(stored, 0.172, 0.001));
    long byte = std::lround(stored * 255.f);              // 44: the check's red
    CHECK(byte == 44);
    float shortcut = std::pow(face, 1.f / 2.2f);          // 0.188: byte 48, four too many
    CHECK(Near(shortcut, 0.188, 0.001) && Byte(shortcut) == 48);
}
TRACE(byhand_step12)
{
    // The face, whole: (0.0252, 0.032, 0.0532) in light, stored 44, 50, 65; by the power 1/2.2, 48, 53, 67 (run a19).
    const glm::vec3 face = glm::vec3(0.42f, 0.40f, 0.38f) * kSkyLight;
    CHECK(Near3(face, {0.0252f, 0.032f, 0.0532f}, 1e-5f) && Bytes(Encode3(face), 44, 50, 65, 0));
    CHECK(Byte(std::pow(face.x, 1.f / 2.2f)) == 48 && Byte(std::pow(face.y, 1.f / 2.2f)) == 53 && Byte(std::pow(face.z, 1.f / 2.2f)) == 67);
    // Half the light stored as 0.735 (188); a stored 0.5 is 0.214 of the light (Lesson 46).
    CHECK(Near(Encode(0.5f), 0.735, 0.001) && Byte(Encode(0.5f)) == 188);
    // Below 0.0031308 the straight line: 0.002 is stored as 0.026, byte 7.
    CHECK(Near(Encode(0.002f), 0.0258, 1e-4) && Byte(Encode(0.002f)) == 7);
    // Light above 1 (the glow added to the sky) is clamped first: 1.3 is stored as 1.
    CHECK(Near(Encode(1.3f), 1.0, 1e-6));
    // The sand in the sun, stored: 197, 137, 87 (the spec's "Sand in the sun").
    CHECK(Bytes(Encode3(glm::vec3(0.55f, 0.36f, 0.20f) * (kSkyLight + kSunLight)), 197, 137, 87, 0));
}

// ---- Step 13: the shadow ray ----
TRACE(step13)
{
    VkDeviceSize stride = 32, missAt = 32;                                   // Step 11's
    VkDeviceSize shadowAt = missAt + 1 * stride;                             // 64: miss index 1, the second record
    CHECK(shadowAt == 64);
    VkDeviceSize hitAt = RayTracing::AlignUp(missAt + 2 * stride, 32);       // 96: after two miss records
    CHECK(hitAt == 96 && hitAt + stride == 128);
    glm::vec3 sand{0.55f, 0.36f, 0.20f};                                     // kMaterial[0], the custom index 0
    glm::vec3 seen = sand * (kSkyLight + kSunLight * 1.f);                   // (0.556, 0.252, 0.096): the shadow miss ran
    CHECK(Near3(seen, {0.5555f, 0.252f, 0.096f}, 1e-4f));
    glm::vec3 hidden = sand * (kSkyLight + kSunLight * 0.f);                 // (0.033, 0.029, 0.028): sunSeen kept its 0
    CHECK(Near3(hidden, {0.033f, 0.0288f, 0.028f}, 1e-4f));
}
TRACE(byhand_step13)
{
    // @question: the bytes the log names: 128.
    CHECK(RayTracing::AlignUp(32 + 2 * 32, 32) + 32 == 128);
    // @question: the sand in shadow, stored: 51, 47, 47 (the spec's "A stone's shadow on the sand").
    CHECK(Bytes(Encode3(glm::vec3(0.55f, 0.36f, 0.20f) * kSkyLight), 51, 47, 47, 0));
    // @question: the shadow ray sent to the sky's miss shader, aimed at the disc: its float gets kSunColour's red, 0.90.
    CHECK(Bytes(Encode3(glm::vec3(0.55f, 0.36f, 0.20f) * (kSkyLight + kSunLight * 0.90f)), 188, 132, 84, 0));
    // The shadow ray goes along kSunDirection, inside the disc: the sky gives kSunColour for it.
    CHECK(Sky(kSunDirection) == kSunColour);
    // @question: a stone of height 3 casts a shadow 3 / tan(4 degrees) = 42.9 long.
    CHECK(Near(glm::degrees(std::asin(kSunDirection.y)), 4.0, 0.01) && Near(3.0 / std::tan(std::asin(kSunDirection.y)), 42.9, 0.05));
    // Run a09, worked back: a stone's red as a closest-hit shader writes it, 0.42 x (0.06 + 0.95 s).
    CHECK(Near(0.42 * (0.06 + 0.95 * 1.0), 0.42, 0.005) && Near(0.42 * (0.06 + 0.95 * 0.42), 0.19, 0.005));
}

// ---- Step 14: the camera block ----
TRACE(step14)
{
    Lens::CameraBlock sample{};                                         // 64 bytes: four times 16
    CHECK(sizeof(sample) == 64);
    size_t pinholeTanAt = offsetof(Lens::CameraBlock, pinholeTan);      // 12: right after eye's three floats
    CHECK(pinholeTanAt == 12);
    size_t forwardAt = offsetof(Lens::CameraBlock, forward);            // 16: a vec3 starts on a multiple of 16
    CHECK(forwardAt == 16 && offsetof(Lens::CameraBlock, fisheyeHalf) == 28 && offsetof(Lens::CameraBlock, right) == 32);
    size_t upAt = offsetof(Lens::CameraBlock, up);                      // 48: after right and an unused float
    CHECK(upAt == 48);
    float turn = glm::radians(20.f);                                    // --yaw 20: 0.349 radians
    CHECK(Near(turn, 0.349, 0.001));
    glm::vec3 forward{std::sin(turn), 0.f, -std::cos(turn)};            // (0.342, 0, -0.940): 20 degrees right of -z
    CHECK(Near3(forward, {0.342f, 0.f, -0.9397f}, 1e-3f));
    glm::vec3 right{std::cos(turn), 0.f, std::sin(turn)};               // (0.940, 0, 0.342): at right angles to it
    CHECK(Near3(right, {0.9397f, 0.f, 0.342f}, 1e-3f) && Near(glm::dot(forward, right), 0.0, 1e-6));
    float pinholeTan = std::tan(glm::radians(70.f) * 0.5f);             // 0.700: the tangent of 35 degrees
    CHECK(Near(pinholeTan, 0.7002, 1e-4));
    float fisheyeHalf = glm::radians(200.f) * 0.5f;                     // 1.745: 100 degrees, in radians
    CHECK(Near(fisheyeHalf, 1.7453, 1e-4));
}
TRACE(byhand_step14)
{
    // The four vec3s first, then the two floats (run b08): C++ puts forward at 12, right at 24, up at 36; the shader reads
    // forward from 16 and right from 32.
    struct Tight { glm::vec3 eye, forward, right, up; float pinholeTan, fisheyeHalf; };
    CHECK(offsetof(Tight, forward) == 12 && offsetof(Tight, right) == 24 && offsetof(Tight, up) == 36);
    CHECK(offsetof(Tight, pinholeTan) == 48 && sizeof(Tight) == 56);
    // An unturned camera: forward (0, 0, -1), right (1, 0, 0).
    const BCamera c0 = CameraB(0.f, 70.f, 200.f);
    CHECK(Near3(c0.forward, {0.f, 0.f, -1.f}, 1e-6f) && Near3(c0.right, {1.f, 0.f, 0.f}, 1e-6f));
    // --yaw 90: forward (1, 0, 0), right (0, 0, 1).
    const BCamera c90 = CameraB(90.f, 70.f, 200.f);
    CHECK(Near3(c90.forward, {1.f, 0.f, 0.f}, 1e-6f) && Near3(c90.right, {0.f, 0.f, 1.f}, 1e-6f));
    // A pinhole of 179 degrees: the tangent of 89.5 degrees, 114.6.
    CHECK(Near(std::tan(glm::radians(179.f) * 0.5f), 114.6, 0.1));
    // The fisheye at 360: fisheyeHalf is pi, 180 degrees.
    CHECK(Near(glm::radians(360.f) * 0.5f, 3.14159, 1e-4));
}

// ---- Step 15: a pillar ----
TRACE(step15)
{
    uint32_t k = 2;                                                       // pillar 2
    float around = glm::radians(45.f * static_cast<float>(k));            // 1.571: 90 degrees to the right of straight ahead
    CHECK(Near(around, 1.5708, 1e-4));
    glm::vec3 at{5.f * std::sin(around), 1.5f, -5.f * std::cos(around)};  // (5, 1.5, 0): to the camera's right
    CHECK(Near3(at, {5.f, 1.5f, 0.f}, 1e-5f));
    uint32_t customIndex = 8u - k;                                        // 6: its colour, kPillar[5]
    CHECK(customIndex == 6u);
    uint32_t record = 1u + k;                                             // 3: its place in the top level, after the floor
    CHECK(record == 3u && record != customIndex);
}
TRACE(byhand_step15)
{
    // Pillar 0: straight ahead, (0, 1.5, -5), custom index 8; pillar 4 behind, (0, 1.5, 5), custom index 4; no pillar
    // has its record number for its custom index.
    CHECK(Near3(PillarAt(0), {0.f, 1.5f, -5.f}, 1e-5f) && Near3(PillarAt(4), {0.f, 1.5f, 5.f}, 1e-5f));
    for (uint32_t k = 0; k < 8u; ++k) CHECK(1u + k != 8u - k);
    // Pillar k's base: its centre 1.5 up, the cube scaled to 3 tall, so its base at 0, on the floor.
    CHECK(Near(1.5 - 0.5 * 3.0, 0.0, 1e-9));
}

// ---- Step 16: the pinhole ----
TRACE(step16)
{
    BCamera camera = CameraB(20.f, 70.f, 200.f);   // Step 14's block, --yaw 20 //~
    glm::vec3 forward = camera.forward, right = camera.right, up = camera.up;   //~
    float pinholeTan = camera.pinholeTan;                                 //~
    uint32_t width = 768, height = 384, halfWidth = width / 2;            // 384: each view 384 by 384
    CHECK(halfWidth == 384u);
    glm::vec2 local{92.f + 0.5f, 200.f + 0.5f};                           // pixel (92, 200), in the left view: the pinhole's
    glm::vec2 view{static_cast<float>(halfWidth), static_cast<float>(height)};   // (384, 384)
    glm::vec2 q = local / view * 2.f - 1.f;                               // (-0.518, 0.044): left of centre, a little below
    CHECK(Near(q.x, -0.5182, 1e-4) && Near(q.y, 0.0443, 1e-4));
    glm::vec3 direction = glm::normalize(forward + q.x * pinholeTan * right - q.y * pinholeTan * up);   // 19.9 degrees left
    CHECK(Near(glm::degrees(std::atan2(glm::dot(direction, right), glm::dot(direction, forward))), -19.94, 0.01));
    CHECK(Near(glm::degrees(std::atan(0.5182 * 0.7002)), 19.94, 0.01));
    glm::vec3 lens;   //~
    CHECK(LensRay(camera, 92u, 200u, 768u, 384u, &lens) && Near3(lens, direction, 1e-6f));
    CHECK(PillarHit(direction, nullptr) == 8u);                           // it meets pillar 0, straight ahead of the ring
}
TRACE(byhand_step16)
{
    const BCamera c = CameraB(20.f, 70.f, 200.f);
    glm::vec3 d;
    // The spec's pillar ahead: pillar 0, custom index 8, 4.70 away; faded 4.70 / 30: 226, 110, 177.
    LensRay(c, 92u, 200u, 768u, 384u, &d);
    float dist = 0.f;
    CHECK(PillarHit(d, &dist) == 8u && Near(dist, 4.70, 0.005));
    CHECK(Bytes(SceneB(d), 226, 110, 177, 1));
    // @question: pixel (320, 200): q.x 0.669, 25.1 degrees right; pillar 1, custom index 7, not instance 2's place.
    const float qx = (320.5f / 384.f) * 2.f - 1.f;
    CHECK(Near(qx, 0.669, 0.001) && Near(glm::degrees(std::atan(qx * c.pinholeTan)), 25.1, 0.05));
    LensRay(c, 320u, 200u, 768u, 384u, &d);
    CHECK(PillarHit(d, &dist) == 7u && Bytes(SceneB(d), 150, 98, 219, 1));
    // @question: pixel (230, 370): 32.8 degrees down; it meets the floor at (1.092, -2.055): floor(x) + floor(z) = -2.
    LensRay(c, 230u, 370u, 768u, 384u, &d);
    CHECK(Near(glm::degrees(std::asin(d.y)), -32.8, 0.05));
    const glm::vec3 p = glm::vec3(0.f, 1.5f, 0.f) + d * (1.5f / -d.y);
    CHECK(Near(p.x, 1.092, 0.0005) && Near(p.z, -2.055, 0.0005));
    CHECK(static_cast<int>(std::floor(p.x)) + static_cast<int>(std::floor(p.z)) == -2);
    CHECK(Bytes(SceneB(d), 216, 217, 207, 1));   // the spec's floor near the feet: a light square, 2.77 away
    // The pinhole's edge: a pixel at q.x = 1 is 35 degrees from forward; nothing at 90 or more can be seen.
    CHECK(Near(glm::degrees(std::atan(1.f * c.pinholeTan)), 35.0, 0.01));
    // q.y not turned over (run b02): the ray through (230, 370) goes 32.8 degrees up, into the sky.
    const glm::vec2 qq((230.5f / 384.f) * 2.f - 1.f, (370.5f / 384.f) * 2.f - 1.f);
    const glm::vec3 flipped = glm::normalize(c.forward + qq.x * c.pinholeTan * c.right + qq.y * c.pinholeTan * c.up);
    CHECK(flipped.y > 0.f && Near(glm::degrees(std::asin(flipped.y)), 32.8, 0.05));
    // Not normalised (run b07): gl_HitTEXT counts lengths of the direction; distance = t x length is the same.
    const glm::vec3 raw = c.forward + qx * c.pinholeTan * c.right;
    CHECK(Near(glm::length(raw), 1.1, 0.05));
}

// ---- Step 17: the fisheye ----
TRACE(step17)
{
    BCamera camera = CameraB(20.f, 70.f, 200.f);   // Step 14's block, --yaw 20 //~
    glm::vec3 forward = camera.forward, right = camera.right, up = camera.up;   //~
    float fisheyeHalf = camera.fisheyeHalf;                               //~
    glm::vec2 local{710.f - 384.f + 0.5f, 192.f + 0.5f};                  // pixel (710, 192), in the right view: the fisheye's
    glm::vec2 q = local / 384.f * 2.f - 1.f;                              // (0.701, 0.003): right of the circle's centre
    CHECK(Near(q.x, 0.7005, 1e-4) && Near(q.y, 0.0026, 1e-4));
    float r = glm::length(q);                                             // 0.701: 0 at the centre, 1 at the rim
    CHECK(Near(r, 0.7005, 1e-4));
    float theta = r * fisheyeHalf;                                        // 1.223 radians: 70 degrees from forward
    CHECK(Near(theta, 1.2226, 1e-3) && Near(glm::degrees(theta), 70.05, 0.01));
    glm::vec2 around = q / r;                                             // (1.000, 0.004): towards the pixel, y down
    CHECK(Near(around.x, 1.0, 1e-4) && Near(around.y, 0.0037, 1e-4));
    glm::vec3 direction = std::cos(theta) * forward + std::sin(theta) * (around.x * right - around.y * up);   // length 1
    CHECK(Near(glm::length(direction), 1.0, 1e-5));
    CHECK(Near(glm::degrees(std::atan2(glm::dot(direction, right), glm::dot(direction, forward))), 70.05, 0.01));
    CHECK(PillarHit(direction, nullptr) == 6u);                           // pillar 2, 90 degrees right of the ring's front
    glm::vec3 lens;   //~
    CHECK(LensRay(camera, 710u, 192u, 768u, 384u, &lens) && Near3(lens, direction, 1e-6f));
}
TRACE(byhand_step17)
{
    const BCamera c = CameraB(20.f, 70.f, 200.f);
    glm::vec3 d;
    // The spec's 70 degrees right: pillar 2, custom index 6: 75, 120, 230.
    LensRay(c, 710u, 192u, 768u, 384u, &d);
    CHECK(Bytes(SceneB(d), 75, 120, 230, 1));
    // @question: pixel (451, 192): r 0.648, 64.8 degrees left; pillar 7, custom index 1: 226, 77, 79.
    const glm::vec2 q451 = glm::vec2(451.f - 384.f + 0.5f, 192.5f) / 384.f * 2.f - 1.f;
    CHECK(Near(glm::length(q451), 0.648, 0.001) && Near(glm::degrees(glm::length(q451) * c.fisheyeHalf), 64.8, 0.05));
    LensRay(c, 451u, 192u, 768u, 384u, &d);
    CHECK(PillarHit(d, nullptr) == 1u && Bytes(SceneB(d), 226, 77, 79, 1));
    // @question: pixel (576, 350): r 0.826, theta 82.6 degrees, down: the floor 1.51 away, a dark square: 71, 76, 84.
    const glm::vec2 q576 = glm::vec2(576.f - 384.f + 0.5f, 350.5f) / 384.f * 2.f - 1.f;
    CHECK(Near(glm::length(q576), 0.8255, 1e-3) && Near(glm::degrees(glm::length(q576) * c.fisheyeHalf), 82.6, 0.05));
    LensRay(c, 576u, 350u, 768u, 384u, &d);
    CHECK(d.y < 0.f && Near(glm::degrees(std::asin(d.y)), -82.55, 0.05) && Bytes(SceneB(d), 71, 76, 84, 1));
    // @question: the corner (767, 0): r = 1.41, outside the circle: black, no ray.
    const glm::vec2 qc = glm::vec2(767.f - 384.f + 0.5f, 0.5f) / 384.f * 2.f - 1.f;
    CHECK(Near(glm::length(qc), 1.41, 0.005) && !LensRay(c, 767u, 0u, 768u, 384u, &d));
    // The whole angle in the block (run b03): theta at r 0.70 is 140 degrees, behind the camera.
    CHECK(Near(glm::degrees(0.7005f * glm::radians(200.f)), 140.1, 0.05));
    // Sine and cosine the other way round (run b06): at the centre (r near 0) the ray points across, 90 degrees out.
    CHECK(Near(std::sin(0.f), 0.0, 1e-9) && Near(std::cos(0.f), 1.0, 1e-9));
    // The ray at r = 1 in a 360 fisheye: theta = pi, straight behind: -forward.
    const glm::vec3 behind = std::cos(3.14159265f) * c.forward + std::sin(3.14159265f) * c.right;
    CHECK(Near3(behind, -c.forward, 1e-5f));
    // The circle's centre falls between pixels 575 and 576: no pixel has r exactly 0; the nearest r is 0.0037.
    const glm::vec2 q575 = glm::vec2(575.f - 384.f + 0.5f, 191.5f) / 384.f * 2.f - 1.f;
    CHECK(Near(glm::length(q575), 0.0037, 1e-4));
    // Why no normalize: cos^2 + sin^2 = 1 along three vectors at right angles.
    CHECK(Near(glm::length(std::cos(1.f) * c.forward + std::sin(1.f) * c.up), 1.0, 1e-6));
}
