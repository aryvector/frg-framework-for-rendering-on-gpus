// Lesson 146's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 146 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Pipelines::DispatchFor,
// PathTracing::UpdateReservoir and FinalizeReservoir, PathTracing::GpuReservoir, Descriptors::BindlessIndexAllocator)
// and glm, and work the apps' arithmetic as the READMEs and the answer give it: the clear, App A's lights and a ball's
// transform, one camera ray, one light chosen uniformly, one reservoir of four candidates, App B's view from above and
// its buffers, the slots over three frames, lamp 45's target and falloff, a NaN and the tiles. What the apps do with
// each mistake is measured by renders/appvariants.py, not here: the byhand_ traces check the arithmetic of the By-hand
// answers and the @question numbers. Light, MakeLight, Lamp and FixtureLamp are the answer's (Apps/146a and 146b
// READMEs, "The lights" and "The lamps"); Target and Unshadowed are App A's lights.comp, from a point facing up.
#include <Descriptors/BindlessIndex.hpp>
#include <PathTracing/Reservoir.hpp>
#include <Pipelines/Compute.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <vector>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static bool Near3(glm::vec3 v, double x, double y, double z, double tol = 0.0006)
{
    return Near(v.x, x, tol) && Near(v.y, y, tol) && Near(v.z, z, tol);
}

static const float kPi = 3.14159265358979f;

// App A's light i, as ThousandLights.cpp makes it.
struct Light { float position[3]; float brightness; float intensity[3]; float padding; };
static Light MakeLight(uint32_t i)
{
    const float n      = static_cast<float>(i);
    const float radius = 3.0f * std::sqrt((n + 0.5f) / 1024.f);
    const float angle  = 2.39996323f * n;
    const float height = 1.0f + 0.6f * (n * 0.7548777f - std::floor(n * 0.7548777f));
    const float hue    = angle / glm::two_pi<float>() - std::floor(angle / glm::two_pi<float>());
    const glm::vec3 colour = glm::clamp(glm::vec3(std::abs(6.f * hue - 3.f) - 1.f, 2.f - std::abs(6.f * hue - 2.f),
                                                  2.f - std::abs(6.f * hue - 4.f)), 0.f, 1.f);
    const glm::vec3 intensity = 0.06f * colour;
    Light light{};
    light.position[0] = radius * std::cos(angle);
    light.position[1] = height;
    light.position[2] = radius * std::sin(angle);
    light.brightness  = 0.2126f * intensity.r + 0.7152f * intensity.g + 0.0722f * intensity.b;
    std::copy_n(&intensity.x, 3, light.intensity);
    return light;
}
static float Hue(uint32_t i)
{
    const float angle = 2.39996323f * static_cast<float>(i);
    return angle / glm::two_pi<float>() - std::floor(angle / glm::two_pi<float>());
}
// lights.comp's Target and Unshadowed, from a floor point p facing up, the floor's albedo 0.5.
static float Target(glm::vec3 p, uint32_t k)
{
    const Light l = MakeLight(k);
    const glm::vec3 toLight = glm::make_vec3(l.position) - p;
    const float d2 = glm::dot(toLight, toLight);
    return l.brightness * std::max(toLight.y / std::sqrt(d2), 0.f) / d2;
}
static glm::vec3 Unshadowed(glm::vec3 p, uint32_t k)
{
    const Light l = MakeLight(k);
    const glm::vec3 toLight = glm::make_vec3(l.position) - p;
    const float d2 = glm::dot(toLight, toLight);
    const float cosTheta = toLight.y / std::sqrt(d2);
    if (cosTheta <= 0.f)
        return glm::vec3(0.f);
    return 0.5f / kPi * glm::make_vec3(l.intensity) * cosTheta / d2;
}

// App B's lamp of fixture f, as ReservoirDebug.cpp makes it.
struct Lamp { float position[3]; float range; float intensity[3]; float brightness; };
static Lamp FixtureLamp(uint32_t f)
{
    const uint32_t c = f % 8u, r = f / 8u;
    static const glm::vec3 kColours[4] = {{1.0f, 0.85f, 0.6f}, {1.0f, 0.55f, 0.2f}, {1.0f, 0.4f, 0.55f}, {0.35f, 0.8f, 1.0f}};
    const glm::vec3 intensity = kColours[(r + 3u * c) % 4u] * (f % 7u == 3u ? 0.75f : 0.3f);
    Lamp lamp{};
    lamp.position[0] = -1.75f + 0.5f * static_cast<float>(c);
    lamp.position[1] = 0.4f + 0.05f * static_cast<float>((3u * r + 5u * c) % 4u);
    lamp.position[2] = -1.75f + 0.5f * static_cast<float>(r);
    lamp.range       = 0.8f;
    std::copy_n(&intensity.x, 3, lamp.intensity);
    lamp.brightness = 0.2126f * intensity.r + 0.7152f * intensity.g + 0.0722f * intensity.b;
    return lamp;
}
static float Falloff(float d, float range)
{
    const float x = std::clamp(1.f - std::pow(d / range, 4.f), 0.f, 1.f);
    return x * x;
}
// ReservoirDebug::Problems, as the answer writes it.
enum : uint32_t { kNotFinite = 1u, kNegative = 2u, kLampNotLit = 4u, kCountOverCap = 8u, kWeightWithoutCount = 16u };
static uint32_t Problems(const PathTracing::GpuReservoir& r, std::span<const bool> lit, uint32_t cap)
{
    uint32_t p = 0u;
    if (!std::isfinite(r.contributionWeight) || !std::isfinite(r.weightSum)) p |= kNotFinite;
    if (r.contributionWeight < 0.f || r.weightSum < 0.f) p |= kNegative;
    if (r.contributionWeight > 0.f && (r.sample >= lit.size() || !lit[r.sample])) p |= kLampNotLit;
    if (r.count > cap) p |= kCountOverCap;
    if (r.contributionWeight > 0.f && r.count == 0u) p |= kWeightWithoutCount;
    return p;
}
// The left-half pixel of App B whose centre lies over floor coordinate v: its column (or row).
static int PixelOver(float v) { return static_cast<int>(std::floor((v / 2.f + 1.f) / 2.f * 256.f - 0.5f)); }

// ================================================================ Step 9
TRACE(step9)
{
    VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                         // a dark grey, until Step 11 draws
    CHECK(grey.float32[0] == 0.1f && grey.float32[1] == 0.1f && grey.float32[2] == 0.1f && grey.float32[3] == 1.f);
    VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
    CHECK(whole.baseMipLevel == 0u && whole.levelCount == 1u && whole.baseArrayLayer == 0u && whole.layerCount == 1u);
    uint32_t samples = 4u, candidates = 32u, seed = 146u;                      // --samples, --candidates and --seed
    CHECK(samples == 4u && candidates == 32u && seed == 146u);
    uint32_t targets = samples * candidates;                                   // 128: lights a right-half pixel weighs
    CHECK(targets == 128u);
}

// ================================================================ Step 10
TRACE(step10)
{
    Light first = MakeLight(0u);       // at (0.0663, 1, 0), 0.0663 from the middle: hue 0, red; intensity (0.06, 0, 0)
    CHECK(Near3(glm::make_vec3(first.position), 0.0663, 1.0, 0.0, 0.00005) && Hue(0u) == 0.f);
    CHECK(Near3(glm::make_vec3(first.intensity), 0.06, 0.0, 0.0, 1e-7));
    float brightness = first.brightness;   // 0.012756: 0.2126 x 0.06, the intensity's luminance
    CHECK(Near(brightness, 0.012756, 0.0000005));
    Light second = MakeLight(1u);      // turned 137.5 degrees, 0.1148 out: at (-0.0847, 1.4529, 0.0776); (0, 0.06, 0.0175)
    CHECK(Near(glm::degrees(2.39996323), 137.5, 0.05) && Near(std::hypot(second.position[0], second.position[2]), 0.1148, 0.00005));
    CHECK(Near3(glm::make_vec3(second.position), -0.0847, 1.4529, 0.0776, 0.00005));
    CHECK(Near3(glm::make_vec3(second.intensity), 0.0, 0.06, 0.0175, 0.00005));
    size_t bytes = sizeof(Light);      // 32: position and brightness fill the first 16, intensity and padding the second
    CHECK(bytes == 32u && offsetof(Light, intensity) == 16u);
    glm::mat4 ball = glm::scale(glm::translate(glm::mat4{1.f}, glm::vec3{1.2f, 0.35f, -0.5f}), glm::vec3{0.35f});  // ball 2
    glm::vec4 top = ball * glm::vec4{0.f, 1.f, 0.f, 1.f};    // (1.2, 0.7, -0.5): the unit ball's top, scaled, then moved
    CHECK(Near3(glm::vec3(top), 1.2, 0.7, -0.5, 1e-6));
    glm::vec4 foot = ball * glm::vec4{0.f, -1.f, 0.f, 1.f};  // (1.2, 0, -0.5): the ball stands on the floor
    CHECK(Near3(glm::vec3(foot), 1.2, 0.0, -0.5, 1e-6));
}

TRACE(byhand_step10)
{
    // Light 2: hue 0.7639, its angle 4.7999 as a share of a turn; colour (0.5836, 0, 1).
    CHECK(Near(2.39996323f * 2.f, 4.7999, 0.0001) && Near(Hue(2u), 0.7639, 0.00005));
    CHECK(Near(6.f * Hue(2u), 4.5836, 0.0001));
    const Light l = MakeLight(2u);
    CHECK(Near3(glm::make_vec3(l.intensity) / 0.06f, 0.5836, 0.0, 1.0, 0.0001));
    // The scale and translation swapped: ball 2's top at (0.42, 0.4725, -0.175).
    const glm::mat4 swapped = glm::translate(glm::scale(glm::mat4{1.f}, glm::vec3{0.35f}), glm::vec3{1.2f, 0.35f, -0.5f});
    CHECK(Near3(glm::vec3(swapped * glm::vec4{0.f, 1.f, 0.f, 1.f}), 0.42, 0.4725, -0.175, 1e-6));
}

// ================================================================ Step 11
TRACE(step11)
{
    Pipelines::DispatchSize groups = Pipelines::DispatchFor({512u, 256u, 1u}, {8u, 8u, 1u});  // 64 x 32 x 1: one invocation a pixel
    CHECK(groups.x == 64u && groups.y == 32u && groups.z == 1u);
    glm::vec2 screen = (glm::vec2{176.f, 200.f} + 0.5f) / 256.f * 2.f - 1.f;   // (0.3789, 0.5664): 432 mod 256 = 176
    CHECK(432 % 256 == 176 && Near(screen.x, 0.3789, 0.00005) && Near(screen.y, 0.5664, 0.00005));
    glm::vec3 eye{0.f, 4.2f, 4.6f};                                              // kEye
    glm::vec3 forward = glm::normalize(glm::vec3{0.f} - eye);                    // (0, -0.6743, -0.7385): towards kLookAt
    CHECK(Near3(forward, 0.0, -0.6743, -0.7385, 0.00005));
    glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3{0.f, 1.f, 0.f}));  // (1, 0, 0)
    CHECK(Near3(right, 1.0, 0.0, 0.0, 1e-6));
    glm::vec3 up = glm::cross(right, forward);                                   // (0, 0.7385, -0.6743)
    CHECK(Near3(up, 0.0, 0.7385, -0.6743, 0.00005));
    glm::vec3 view = glm::normalize(forward + screen.x * 0.68f * right - screen.y * 0.68f * up);  // (0.2338, -0.8698, -0.4344)
    CHECK(Near3(view, 0.2338, -0.8698, -0.4344, 0.00005));
    float t = -eye.y / view.y;                                                   // 4.8284: where the ray meets the floor
    CHECK(Near(t, 4.8284, 0.00005));
    glm::vec3 p = eye + t * view;                                                // (1.1288, 0, 2.5025): the floor the pixel shows
    CHECK(Near3(p, 1.1288, 0.0, 2.5025, 0.00005));
    CHECK(432 >= 416 && 432 < 448 && 200 >= 192 && 200 < 208);
}

TRACE(byhand_step11)
{
    const glm::vec2 left = (glm::vec2{float(176 % 256), 200.f} + 0.5f) / 256.f * 2.f - 1.f;
    const glm::vec2 right = (glm::vec2{float(432 % 256), 200.f} + 0.5f) / 256.f * 2.f - 1.f;
    CHECK(left == right);
    // screen.y added: the ray reaches y = 0 at (2.776, 0, -6.154), past the floor's far edge at z = -6 (MakePlane(12)).
    const glm::vec3 eye{0.f, 4.2f, 4.6f}, f = glm::normalize(-eye), r{1.f, 0.f, 0.f}, u = glm::cross(r, f);
    const glm::vec3 v = glm::normalize(f + right.x * 0.68f * r + right.y * 0.68f * u);
    const glm::vec3 hit = eye + (-eye.y / v.y) * v;
    CHECK(Near3(hit, 2.776, 0.0, -6.154, 0.0006) && hit.z < -6.f);
    // 500 by 250: 63 by 32 groups.
    const Pipelines::DispatchSize g = Pipelines::DispatchFor({500u, 250u, 1u}, {8u, 8u, 1u});
    CHECK(g.x == 63u && g.y == 32u);
}

// ================================================================ Step 12
TRACE(step12)
{
    glm::vec3 p{1.1288f, 0.f, 2.5025f}, n{0.f, 1.f, 0.f};                  // Step 11's point of the floor, facing up
    float u = 0.7805f;                                                     // the sample's number
    uint32_t k = std::min(uint32_t(u * 1024.f), 1023u);                    // 799: 0.7805 x 1024 = 799.2
    CHECK(k == 799u && Near(u * 1024.f, 799.2, 0.05));
    Light light = MakeLight(k);                                            // at (0.9629, 1.0884, 2.4697); (0.0513, 0.06, 0)
    CHECK(Near3(glm::make_vec3(light.position), 0.9629, 1.0884, 2.4697, 0.00005));
    CHECK(Near3(glm::make_vec3(light.intensity), 0.0513, 0.06, 0.0, 0.00005));
    glm::vec3 toLight = glm::make_vec3(light.position) - p;                // (-0.1659, 1.0884, -0.0328)
    CHECK(Near3(toLight, -0.1659, 1.0884, -0.0328, 0.00006));
    float d2 = glm::dot(toLight, toLight);                                 // 1.2131
    CHECK(Near(d2, 1.2131, 0.00006));
    float cosTheta = glm::dot(n, toLight) / std::sqrt(d2);                 // 0.9881
    CHECK(Near(cosTheta, 0.9881, 0.00005));
    glm::vec3 c = 0.5f / kPi * glm::make_vec3(light.intensity) * cosTheta / d2;  // (0.00665, 0.00778, 0)
    CHECK(Near3(c, 0.00665, 0.00778, 0.0, 0.000005));
    glm::vec3 counted = c * 1024.f;                                        // (6.810, 7.965, 0): over its chance, 1 / 1024
    CHECK(Near3(counted, 6.810, 7.965, 0.0, 0.0005));
}

TRACE(byhand_step12)
{
    const float u = std::nextafter(1.f, 0.f);
    CHECK(Near(u, 0.99999994, 1e-8) && Near(u * 1024.f, 1023.99994, 0.00001) && std::min(uint32_t(u * 1024.f), 1023u) == 1023u);
    const glm::vec3 p{1.1288f, 0.f, 2.5025f};
    const Light l = MakeLight(799u);
    const glm::vec3 toLight = glm::make_vec3(l.position) - p;
    const float d = glm::length(toLight);
    CHECK(Near(toLight.y / d, 0.9881, 0.00005) && Near(d, 1.1014, 0.00005) && Near(1.088367 / 1.101422, 0.988147, 0.0000005));
    // Step 12's trace from the offset origin, 0.0000153 higher: each number moves by less than 0.0003.
    CHECK(Near(1.f / 65536.f, 0.0000153, 0.00000005));
    const glm::vec3 o = p + glm::vec3{0.f, 1.f / 65536.f, 0.f};
    const glm::vec3 to = glm::make_vec3(l.position) - o;
    const float od2 = glm::dot(to, to);
    const glm::vec3 oc = Unshadowed(o, 799u);
    CHECK(Near3(to, -0.1659, 1.0884, -0.0328, 0.00006) && Near(od2, 1.2131, 0.00005) && Near(to.y / std::sqrt(od2), 0.9881, 0.00005));
    const glm::vec3 c = Unshadowed(p, 799u);
    CHECK(Near3(oc, 0.00665, 0.00778, 0.0, 0.000005) && Near3(oc * 1024.f - c * 1024.f, 0.0, 0.0, 0.0, 0.0003));
    CHECK(Near(c.y, 0.00778, 0.000005) && Near(c.y * 1024.f, 7.965, 0.0005));
    CHECK(Near(d * (1.f - 1e-4f), 1.1013, 0.00005) && Near(d - d * (1.f - 1e-4f), 0.00011, 0.000005));
    // One sample of four, the others nothing: (1.70, 1.99, 0), clamped to (1, 1, 0).
    const glm::vec3 sum = c * 1024.f / 4.f;
    CHECK(Near3(sum, 1.70, 1.99, 0.0, 0.006) && glm::clamp(sum, 0.f, 1.f) == glm::vec3(1.f, 1.f, 0.f));
}

// ================================================================ Step 13
TRACE(step13)
{
    glm::vec3 p{1.1288f, 0.f, 2.5025f};   //~
    PathTracing::Reservoir res{};                                  // empty: nothing kept, sum 0, count 0
    CHECK(res.weightSum == 0.f && res.count == 0u && res.contributionWeight == 0.f);
    float t512 = Target(p, 512u);                                  // 0.000368: far off, at a slant
    CHECK(Near(t512, 0.000368, 0.0000005));
    PathTracing::UpdateReservoir(res, 512u, t512 * 1024.f, t512, 0.f);  // weight 0.3770, sum 0.3770: the first is always kept
    CHECK(Near(t512 * 1024.f, 0.3770, 0.00005) && Near(res.weightSum, 0.3770, 0.00005) && res.sample == 512u);
    float t799 = Target(p, 799u);                                  // 0.04384: Step 12's light, nearly straight above
    CHECK(Near(t799, 0.04384, 0.000005));
    PathTracing::UpdateReservoir(res, 799u, t799 * 1024.f, t799, 0.5f);  // weight 44.89, sum 45.27: 0.5 x 45.27 < 44.89, kept
    CHECK(Near(t799 * 1024.f, 44.89, 0.005) && Near(res.weightSum, 45.27, 0.005) && 0.5f * res.weightSum < t799 * 1024.f && res.sample == 799u);
    float t256 = Target(p, 256u);                                  // 0.000204
    CHECK(Near(t256, 0.000204, 0.0000005));
    PathTracing::UpdateReservoir(res, 256u, t256 * 1024.f, t256, 0.5f);  // weight 0.2085, sum 45.48: not kept
    CHECK(Near(t256 * 1024.f, 0.2085, 0.00005) && Near(res.weightSum, 45.48, 0.005) && res.sample == 799u);
    float t768 = Target(p, 768u);                                  // 0.002211
    CHECK(Near(t768, 0.002211, 0.0000005));
    PathTracing::UpdateReservoir(res, 768u, t768 * 1024.f, t768, 0.5f);  // weight 2.264, sum 47.74: not kept
    CHECK(Near(t768 * 1024.f, 2.264, 0.0005) && Near(res.weightSum, 47.74, 0.005) && res.sample == 799u);
    PathTracing::FinalizeReservoir(res);                           // kept 799, count 4: W = 47.74 / (4 x 0.04384) = 272.3
    CHECK(res.sample == 799u && res.count == 4u && Near(res.contributionWeight, 272.3, 0.05));
    glm::vec3 sample = Unshadowed(p, res.sample) * res.contributionWeight;  // (1.811, 2.118, 0): light 799, seen, times W
    CHECK(Near3(sample, 1.811, 2.118, 0.0, 0.0006));
}

TRACE(byhand_step13)
{
    const glm::vec3 p{1.1288f, 0.f, 2.5025f};
    const float t512 = Target(p, 512u), t799 = Target(p, 799u), t256 = Target(p, 256u), t768 = Target(p, 768u);
    const float sum = (t512 + t799 + t256 + t768) * 1024.f;
    CHECK(Near(t799 * 1024.f, 44.89, 0.005) && Near(t799 / t512, 119.0, 0.5));
    const float W = sum / (4.f * t799);
    CHECK(Near(W, 272.3, 0.05) && Near(4.f * t799, 0.17535, 0.00005));
    const glm::vec3 s = Unshadowed(p, 799u) * W;
    const float lum = 0.2126f * s.r + 0.7152f * s.g + 0.0722f * s.b;
    CHECK(Near(lum, 1.900, 0.0006) && Near(0.2126f * s.r, 0.385, 0.0005) && Near(0.7152f * s.g, 1.515, 0.0005));
    CHECK(Near(0.5f / kPi, 0.15915, 0.000005) && Near(sum / 4.f, 11.93, 0.005) && Near(0.5f / kPi * sum / 4.f, lum, 0.0002));
    // Had light 768 been kept: W 5,397, the luminance still 1.900.
    const float W768 = sum / (4.f * t768);
    const glm::vec3 s768 = Unshadowed(p, 768u) * W768;
    CHECK(Near(W768, 5397.0, 1.0) && Near(0.2126f * s768.r + 0.7152f * s768.g + 0.0722f * s768.b, 1.900, 0.0006));
    // W without the count: 1,089, four times too large.
    CHECK(Near(sum / t799, 1089.0, 0.5));
    // The target times W: the mean weight, 11.93.
    CHECK(Near(t799 * W, 11.93, 0.005));
}

// ================================================================ Step 15
TRACE(step15)
{
    glm::vec2 at = ((glm::vec2{176.f, 176.f} + 0.5f) / 256.f * 2.f - 1.f) * 2.f;  // (0.7578, 0.7578): pixel (176, 176)
    CHECK(Near(at.x, 0.7578, 0.00005) && Near(at.y, 0.7578, 0.00005));
    glm::vec3 eye{at.x, 5.f, at.y};                                            // 5 above that point of the floor
    CHECK(eye.y == 5.f && eye.x == at.x && eye.z == at.y);
    uint32_t index = 176u * 256u + 176u;                                       // 45232: its reservoir, row by row in the left half
    CHECK(index == 45232u);
    size_t reservoirs = size_t(256u) * 256u;                                   // 65536: one a pixel of the left half
    CHECK(reservoirs == 65536u);
    size_t bytes = reservoirs * sizeof(PathTracing::GpuReservoir);             // 1048576: 16 bytes each, 1 MiB
    CHECK(bytes == 1048576u && sizeof(PathTracing::GpuReservoir) == 16u);
    Descriptors::BindlessIndexAllocator slots{40u + 8u * 1u, 1u};              // 48 slots: 40 lit, 8 changed a frame, 1 in flight
    CHECK(slots.Capacity() == 48u);
    size_t tableBytes = slots.Capacity() * size_t(32u);                        // 1536: one 32-byte Lamp a slot
    CHECK(tableBytes == 1536u && sizeof(Lamp) == 32u);
}

TRACE(byhand_step15)
{
    const glm::vec2 right = ((glm::vec2{float(432 % 256), 176.f} + 0.5f) / 256.f * 2.f - 1.f) * 2.f;
    CHECK(Near(right.x, 0.7578, 0.00005) && 176u * 256u + uint32_t(432 % 256) == 45232u);
    // Block 2 at (-1, 0.1, 1), 0.3 wide: columns 54 to 73, rows 182 to 201.
    CHECK(Near((-1.15f / 2.f + 1.f) / 2.f * 256.f, 54.4, 0.0001) && Near((-0.85f / 2.f + 1.f) / 2.f * 256.f, 73.6, 0.0001));
    CHECK(PixelOver(-1.15f) + 1 == 54 && PixelOver(-0.85f) == 73 && PixelOver(0.85f) + 1 == 182 && PixelOver(1.15f) == 201);
    auto inside = [](int px, float lo, float hi) { const float v = ((px + 0.5f) / 256.f * 2.f - 1.f) * 2.f; return v >= lo && v <= hi; };
    CHECK(inside(54, -1.15f, -0.85f) && !inside(53, -1.15f, -0.85f) && inside(73, -1.15f, -0.85f) && !inside(74, -1.15f, -0.85f));
    CHECK(inside(182, 0.85f, 1.15f) && !inside(181, 0.85f, 1.15f) && inside(201, 0.85f, 1.15f) && !inside(202, 0.85f, 1.15f));
    CHECK(Near(0.3 / 4.0 * 256.0, 19.2, 1e-9));
    // The reservoirs for the whole picture: 131,072, 2 MiB.
    CHECK(size_t(512u) * 256u == 131072u && size_t(512u) * 256u * sizeof(PathTracing::GpuReservoir) == 2u * 1048576u);
}

// ================================================================ Step 16
TRACE(step16)
{
    Descriptors::BindlessIndexAllocator slots{48u, 1u};      // 48 slots; one given back waits 1 frame
    std::vector<uint32_t> held;
    for (uint32_t f = 0u; f < 40u; ++f)
        held.push_back(*slots.Acquire());                    // frame 0: rows 0 to 4 hold slots 0 to 39
    CHECK(held.size() == 40u && held.front() == 0u && held.back() == 39u && slots.InUse() == 40u);
    slots.EndFrame();
    uint32_t givenBack = 0u;
    for (uint32_t f = 0u; f < 8u; ++f)
        givenBack += slots.Release(held[f]) ? 1u : 0u;       // frame 1: row 0 out, its 8 slots given back
    CHECK(givenBack == 8u);
    std::optional<uint32_t> next = slots.Acquire();          // 40: row 5's first lamp, a slot never used
    CHECK(next && *next == 40u);
    uint32_t waiting = slots.Pending();                      // 8: slots 0 to 7 wait until frame 1 ends
    CHECK(waiting == 8u);
    Lamp bright = FixtureLamp(45u);                          // row 5, column 5: over (0.75, 0.75), (0.75, 0.6375, 0.45)
    CHECK(45u / 8u == 5u && 45u % 8u == 5u && 45u % 7u == 3u);
    CHECK(Near(bright.position[0], 0.75, 1e-6) && Near(bright.position[2], 0.75, 1e-6));
    CHECK(Near3(glm::make_vec3(bright.intensity), 0.75, 0.6375, 0.45, 1e-6));
}

TRACE(byhand_step16)
{
    // The schedule run with the reference allocator: frame 2's row 6 takes 0 to 7, frame 3's row 7 takes 8 to 15.
    Descriptors::BindlessIndexAllocator slots{48u, 1u};
    std::array<uint32_t, 64> slotOf{};
    slotOf.fill(~0u);
    auto light = [&](uint32_t row) { for (uint32_t f = 8u * row; f < 8u * row + 8u; ++f) { auto s = slots.Acquire(); if (!s) return false; slotOf[f] = *s; } return true; };
    auto darken = [&](uint32_t row) { for (uint32_t f = 8u * row; f < 8u * row + 8u; ++f) { (void)slots.Release(slotOf[f]); slotOf[f] = ~0u; } };
    for (uint32_t row = 0u; row < 5u; ++row) CHECK(light(row));
    slots.EndFrame();
    darken(0u); CHECK(light(5u)); slots.EndFrame();
    CHECK(slotOf[40] == 40u && slotOf[47] == 47u);
    darken(1u); CHECK(light(6u)); slots.EndFrame();
    std::vector<uint32_t> row6(slotOf.begin() + 48, slotOf.begin() + 56);
    std::sort(row6.begin(), row6.end());
    CHECK(row6.front() == 0u && row6.back() == 7u);
    darken(2u); CHECK(light(7u)); slots.EndFrame();
    std::vector<uint32_t> row7(slotOf.begin() + 56, slotOf.begin() + 64);
    std::sort(row7.begin(), row7.end());
    CHECK(row7.front() == 8u && row7.back() == 15u);
    // A table of 40: frame 1 has no slot for lamp 40.
    Descriptors::BindlessIndexAllocator small{40u, 1u};
    for (uint32_t f = 0u; f < 40u; ++f) CHECK(small.Acquire().has_value());
    small.EndFrame();
    for (uint32_t s = 0u; s < 8u; ++s) CHECK(small.Release(s));
    CHECK(!small.Acquire().has_value());
    // No EndFrame: frame 1 takes 40 to 47, frame 2 finds none for lamp 48.
    Descriptors::BindlessIndexAllocator never{48u, 1u};
    for (uint32_t f = 0u; f < 40u; ++f) CHECK(never.Acquire().has_value());
    for (uint32_t s = 0u; s < 8u; ++s) CHECK(never.Release(s));
    for (uint32_t i = 0u; i < 8u; ++i) { auto s = never.Acquire(); CHECK(s && *s == 40u + i); }
    for (uint32_t s = 8u; s < 16u; ++s) CHECK(never.Release(s));
    CHECK(!never.Acquire().has_value());
}

// ================================================================ Step 17
TRACE(step17)
{
    glm::vec3 origin{0.7578f, 0.f, 0.7578f};                                // Step 15's point, round fixture 45
    Lamp lamp = FixtureLamp(45u);                                           // at (0.75, 0.4, 0.75), range 0.8, brightness 0.6479
    CHECK(Near3(glm::make_vec3(lamp.position), 0.75, 0.4, 0.75, 1e-6) && lamp.range == 0.8f && Near(lamp.brightness, 0.6479, 0.00005));
    glm::vec3 toLamp = glm::make_vec3(lamp.position) - origin;              // (-0.0078, 0.4, -0.0078)
    CHECK(Near3(toLamp, -0.0078, 0.4, -0.0078, 0.00005));
    float d = glm::length(toLamp);                                          // 0.4002
    CHECK(Near(d, 0.4002, 0.00005));
    float x = std::clamp(1.f - std::pow(d / lamp.range, 4.f), 0.f, 1.f);    // 0.9374
    CHECK(Near(x, 0.9374, 0.00005));
    float falloff = x * x;                                                  // 0.8787
    CHECK(Near(falloff, 0.8787, 0.00005));
    float target = lamp.brightness * (toLamp.y / d) / (d * d) * falloff;    // 3.554
    CHECK(Near(target, 3.554, 0.0005));
    float weight = target * 40.f;                                           // 142.2: over its chance, 1 / 40
    CHECK(Near(weight, 142.2, 0.05));
    float missed = std::pow(39.f / 40.f, 32.f);                             // 0.4448: none of 32 candidates is lamp 45
    CHECK(Near(missed, 0.4448, 0.00005));
}

TRACE(byhand_step17)
{
    CHECK(Falloff(0.4f, 0.8f) == 0.87890625f && Near(1.0 - std::pow(0.5, 4.0), 0.9375, 1e-12));
    CHECK(Near(Falloff(0.6f, 0.8f), 0.4673, 0.00005) && Falloff(0.8f, 0.8f) == 0.f && Falloff(1.f, 0.8f) == 0.f);
    CHECK(Near(1.0 - std::pow(39.0 / 40.0, 32.0), 0.555, 0.0005));
    const float v = 2.f / 4.f;
    const glm::vec3 heat = glm::clamp(glm::vec3(3.f * v, 3.f * v - 1.f, 3.f * v - 2.f), 0.f, 1.f);
    CHECK(heat == glm::vec3(1.f, 0.5f, 0.f) && (heat.r + heat.g + heat.b) / 3.f == 0.5f);
}

// ================================================================ Step 18
TRACE(step18)
{
    float nan = std::numeric_limits<float>::quiet_NaN();   // 0 / 0: a W without its guard
    CHECK(nan != nan);
    bool above = nan > 0.f;                                // false: a NaN is above nothing
    CHECK(!above);
    bool below = nan < 0.f;                                // false: and below nothing
    CHECK(!below);
    bool finite = std::isfinite(nan);                      // false: only std::isfinite finds it
    CHECK(!finite);
    uint32_t bits = 0u;
    bits |= 1u << (2u * 0u);                               // tile 0 passed: bits 0 and 1 hold 1
    CHECK((bits & 3u) == 1u);
    bits |= 2u << (2u * 3u);                               // tile 3 failed: bits 6 and 7 hold 2
    CHECK(((bits >> 6u) & 3u) == 2u && bits == (1u | (2u << 6u)));
    uint32_t state = (bits >> (2u * 3u)) & 3u;            // 2: what pass 1 reads for tile 3, and draws red
    CHECK(state == 2u);
}

TRACE(byhand_step18)
{
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const uint32_t cap = 32u;
    // Frame 3's lit slots (rows 3 to 7 after frame 3): tile i of the README's six gets exactly its problem.
    std::array<bool, 48> lit{};
    for (uint32_t s = 0u; s < 40u; ++s) lit[s] = true;   // any 40 of 48: the rules only ask lit or not
    const uint32_t firstLit = 0u, firstUnlit = 40u;
    const PathTracing::GpuReservoir planted[6] = {{firstLit, nan, 1u, nan}, {firstLit, 1.f, 1u, -0.5f}, {firstUnlit, 1.f, 1u, 1.f},
                                                  {firstLit, 1.f, cap + 1u, 1.f}, {firstLit, 1.f, 0u, 1.f}, {firstUnlit, 0.f, cap, 0.f}};
    const uint32_t expected[6] = {kNotFinite, kNegative, kLampNotLit, kCountOverCap, kWeightWithoutCount, 0u};
    for (int i = 0; i < 6; ++i) CHECK(Problems(planted[i], lit, cap) == expected[i]);
    // Without isfinite, tile 1's NaN passes every other test.
    volatile float vnan = nan;   // read at run time: cl folds a constant NaN's comparisons otherwise
    const bool below = vnan < 0.f, above = vnan > 0.f;
    CHECK(!below && !above);
    // The lamp tested even when W is 0: the empty reservoir's slot is not lit, so it would be kLampNotLit.
    CHECK(!lit[planted[5].sample]);
    // Frame 0: no lamp lit, the first lit slot is std::find's end, 48: tiles 4 and 5 get kLampNotLit as well.
    std::array<bool, 48> none{};
    const uint32_t end = static_cast<uint32_t>(std::find(none.begin(), none.end(), true) - none.begin());
    CHECK(end == 48u);
    const PathTracing::GpuReservoir t4{end, 1.f, cap + 1u, 1.f}, t5{end, 1.f, 0u, 1.f};
    CHECK(Problems(t4, none, cap) == (kCountOverCap | kLampNotLit) && Problems(t5, none, cap) == (kWeightWithoutCount | kLampNotLit));
    const PathTracing::GpuReservoir t1{end, nan, 1u, nan}, t2{end, 1.f, 1u, -0.5f}, t3{0u, 1.f, 1u, 1.f};
    CHECK(Problems(t1, none, cap) == kNotFinite && Problems(t2, none, cap) == kNegative && Problems(t3, none, cap) == kLampNotLit);
}
