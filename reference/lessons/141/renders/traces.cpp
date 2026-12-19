// Lesson 141's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 141 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Pipelines::DispatchFor) and glm,
// and work the apps' arithmetic as the READMEs and the answer's shaders give it, in C++ on floats: App A's clear, a
// plate's and a light's transform, the camera's ray through pixel (192, 109), one lobe sample there and what it brings,
// the light strategy's pdf from the near plate, the two shares under MIS; App B's texel of the sun, the ball met, the
// panels' streams and one cosine direction, the search and the map's pdf, and the shares towards the sun. The helpers
// below are the shaders' functions (plates.comp, weights.comp), line for line. What the apps do with each mistake is
// measured by renders/appvariants.py, not here: the byhand_ and question_ traces check the arithmetic of the By-hand
// answers and the @question numbers. Pixel (192, 109) is inside the region of "BRDF sampling finds the large light in
// the sharpest plate" (Apps/141a/expected.spec: 178 102 206 117), whose value in the reference capture is 0.4800
// (renders/appvariants.out).
#include <Pipelines/Compute.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static bool Near3(glm::vec3 v, double x, double y, double z, double tol = 0.0006)
{
    return Near(v.x, x, tol) && Near(v.y, y, tol) && Near(v.z, z, tol);
}
static long Byte(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded
static double Brightness(glm::vec3 c) { return (c.x + c.y + c.z) / 3.0; }

constexpr float kPi = 3.14159265358979f;

// plates.comp's Lesson 39 model.
static const glm::vec3 kF0{0.85f, 0.85f, 0.8f};
static float D(float nh, float a)
{
    const float d = nh * nh * (a * a - 1.f) + 1.f;
    return a * a / (kPi * d * d);
}
static float G1(float c, float roughness)
{
    const float k = (roughness + 1.f) * (roughness + 1.f) / 8.f;
    return c / (c * (1.f - k) + k);
}
static glm::vec3 BrdfWith(glm::vec3 n, glm::vec3 v, glm::vec3 l, float roughness, float piInD)
{
    const glm::vec3 h = glm::normalize(v + l);
    const float nl = std::max(glm::dot(n, l), 0.f), nv = std::max(glm::dot(n, v), 0.f);
    const float nh = std::max(glm::dot(n, h), 0.f), hv = std::max(glm::dot(h, v), 0.f);
    const glm::vec3 f = kF0 + (1.f - kF0) * std::pow(1.f - hv, 5.f);
    return D(nh, roughness * roughness) * kPi / piInD * G1(nl, roughness) * G1(nv, roughness) * f / std::max(0.001f, 4.f * nl * nv);
}
static glm::vec3 Brdf(glm::vec3 n, glm::vec3 v, glm::vec3 l, float roughness) { return BrdfWith(n, v, l, roughness, kPi); }
static float PdfLobeWith(glm::vec3 n, glm::vec3 v, glm::vec3 l, float roughness, float piInD)
{
    const glm::vec3 h = glm::normalize(v + l);
    const float nh = std::max(glm::dot(n, h), 0.f), hv = std::max(glm::dot(h, v), 0.f);
    return D(nh, roughness * roughness) * kPi / piInD * nh / std::max(1e-8f, 4.f * hv);
}

// App A's camera (plates.comp), for pixel (x, y) of a 768 x 256 picture.
static glm::vec3 CameraA(int x, int y)
{
    const glm::vec3 eye{0.f, 7.f, 18.f}, target{0.f, 1.9f, 0.8f};
    const int panel = x / 256;
    const glm::vec2 screen = (glm::vec2{float(x - panel * 256), float(y)} + 0.5f) / glm::vec2{256.f, 256.f} * 2.f - 1.f;
    const glm::vec3 forward = glm::normalize(target - eye), right{1.f, 0.f, 0.f}, up = glm::cross(right, forward);
    return glm::normalize(forward + screen.x * 0.25f * right - screen.y * 0.25f * up);
}
// The README's plates: centre and tilt. Where a ray from o along d meets plate k (its rectangle), or -1.
static const glm::vec3 kPlateAt[4]{{0.f, 2.f, -1.4f}, {0.f, 1.55f, 0.6f}, {0.f, 1.1f, 2.6f}, {0.f, 0.65f, 4.6f}};
static const float kPlateTilt[4]{20.3f, 11.3f, 5.8f, 1.4f};
static float MeetPlate(glm::vec3 o, glm::vec3 d, int k)
{
    const float t = glm::radians(kPlateTilt[k]);
    const glm::vec3 n{0.f, std::cos(t), std::sin(t)}, along{0.f, -std::sin(t), std::cos(t)};
    const float s = glm::dot(kPlateAt[k] - o, n) / glm::dot(d, n);
    const glm::vec3 q = o + s * d - kPlateAt[k];
    return (s > 0.f && std::fabs(q.x) <= 3.2f && std::fabs(glm::dot(q, along)) <= 0.6f) ? s : -1.f;
}
// Where a ray from o along d meets a sphere, or -1.
static float MeetSphere(glm::vec3 o, glm::vec3 d, glm::vec3 c, float r)
{
    const glm::vec3 oc = o - c;
    const float b = glm::dot(oc, d), q = glm::dot(oc, oc) - r * r, disc = b * b - q;
    return disc < 0.f ? -1.f : -b - std::sqrt(disc);
}

// weights.comp's generator: Lesson 139's PCG.
static uint32_t PcgHash(uint32_t v)
{
    const uint32_t state = v * 747796405u + 2891336453u;
    const uint32_t word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}
static uint32_t NextUint(uint32_t& rng)
{
    rng = rng * 747796405u + 2891336453u;
    const uint32_t word = ((rng >> ((rng >> 28u) + 4u)) ^ rng) * 277803737u;
    return (word >> 22u) ^ word;
}
static float NextFloat(uint32_t& rng) { return float(NextUint(rng) >> 8u) * (1.f / 16777216.f); }
static uint32_t PixelRng(uint32_t x, uint32_t y, uint32_t width, uint32_t frame) { return PcgHash((y * width + x) ^ PcgHash(frame)); }
static glm::vec3 AboutNormal(glm::vec3 local, glm::vec3 n)
{
    const float s = n.z >= 0.f ? 1.f : -1.f, a = -1.f / (s + n.z), b = n.x * n.y * a;
    const glm::vec3 tangent{1.f + s * n.x * n.x * a, s * b, -s * n.x}, other{b, s + n.y * n.y * a, -n.y};
    return local.x * tangent + local.y * other + local.z * n;
}
static glm::vec3 CosineDirection(glm::vec3 n, uint32_t& rng)
{
    const float r = NextFloat(rng), phi = 2.f * kPi * NextFloat(rng), q = std::sqrt(r);
    return AboutNormal(glm::vec3{std::cos(phi) * q, std::sin(phi) * q, std::sqrt(1.f - r)}, n);
}
// App B's sky (SkyWeights.cpp, the README's).
static glm::vec3 Sky(glm::vec3 d)
{
    const glm::vec3 ground{0.20f, 0.17f, 0.14f}, horizon{1.00f, 0.62f, 0.35f}, zenith{0.10f, 0.20f, 0.50f};
    const glm::vec3 sun = glm::normalize(glm::vec3{-0.90f, 0.20f, 0.30f});
    glm::vec3 light = d.y < 0.f ? ground : glm::mix(horizon, zenith, std::sqrt(d.y));
    if (glm::dot(d, sun) > 0.9962f)
        light += glm::vec3{100.f, 75.f, 45.f};
    return light;
}
// The search of weights.comp's FindRow and FindColumn, on the CPU: the first entry above u.
template <size_t N>
static uint32_t FirstAbove(const std::array<float, N>& cdf, float u)
{
    uint32_t low = 0u;
    for (uint32_t step = N / 2u; step > 0u; step /= 2u)
        if (cdf[low + step - 1u] <= u)
            low += step;
    return low;
}

// ================================================================ Step 9
TRACE(step9)
{
    VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                           // the stand-in until Step 11 draws
    CHECK(grey.float32[0] == 0.1f && grey.float32[1] == 0.1f && grey.float32[2] == 0.1f && grey.float32[3] == 1.f);
    VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
    CHECK(whole.baseMipLevel == 0u && whole.levelCount == 1u && whole.baseArrayLayer == 0u && whole.layerCount == 1u);
    uint32_t samples = 32u, seed = 141u;                                       // the two options' defaults
    CHECK(samples == 32u && seed == 141u);
    uint32_t rays = 2u * samples;                                              // 64: each pair is two rays from a plate
    CHECK(rays == 64u);
}

// ================================================================ Step 10
TRACE(step10)
{
    const glm::mat4 one{1.f};
    glm::mat4 plate = glm::scale(glm::rotate(glm::translate(one, glm::vec3{0.f, 2.f, -1.4f}), glm::radians(20.3f),
                                             glm::vec3{1.f, 0.f, 0.f}), glm::vec3{3.2f, 1.f, 0.6f});  // the far plate
    glm::vec4 corner = plate * glm::vec4{1.f, 0.f, 1.f, 1.f};  // (3.2, 1.79, -0.837): the square's corner on the camera's side
    CHECK(Near3(glm::vec3(corner), 3.2, 1.79, -0.837, 0.003) && corner.z > -1.4f);
    glm::vec4 normal = plate * glm::vec4{0.f, 1.f, 0.f, 0.f};  // (0, 0.938, 0.347): (0, cos, sin) of 20.3 degrees
    CHECK(Near3(glm::vec3(normal), 0.0, 0.938, 0.347, 0.0006) && Near(normal.y, std::cos(glm::radians(20.3)), 1e-6) &&
          Near(normal.z, std::sin(glm::radians(20.3)), 1e-6));
    glm::mat4 light = glm::scale(glm::translate(one, glm::vec3{3.f, 5.f, -3.5f}), glm::vec3{0.9f});  // the largest light
    glm::vec4 top = light * glm::vec4{0.f, 1.f, 0.f, 1.f};     // (3, 5.9, -3.5): the ball's top, 0.9 above its centre
    CHECK(Near3(glm::vec3(top), 3.0, 5.9, -3.5, 1e-5));
}
TRACE(byhand_step10)
{
    const glm::mat4 one{1.f};
    const glm::vec3 centre{0.f, 2.f, -1.4f}, size{3.2f, 1.f, 0.6f}, x{1.f, 0.f, 0.f};
    const float angle = glm::radians(20.3f);
    const glm::mat4 plate = glm::scale(glm::rotate(glm::translate(one, centre), angle, x), size);
    // the other corner (-1, 0, -1): (-3.2, 2.21, -1.96); the far edge 0.21 above the centre, the near edge 0.21 below
    const glm::vec4 other = plate * glm::vec4{-1.f, 0.f, -1.f, 1.f};
    CHECK(Near3(glm::vec3(other), -3.2, 2.21, -1.96, 0.005));
    CHECK(Near(other.y - 2.f, 0.21, 0.003) && Near(2.f - (plate * glm::vec4{1.f, 0.f, 1.f, 1.f}).y, 0.21, 0.003));
    // turned first, then scaled: the corner (3.2, 1.65, -0.837), 0.14 lower; its surface faces 31.7 degrees, not 20.3
    const glm::mat4 swapped = glm::rotate(glm::scale(glm::translate(one, centre), size), angle, x);
    const glm::vec4 c2 = swapped * glm::vec4{1.f, 0.f, 1.f, 1.f};
    CHECK(Near3(glm::vec3(c2), 3.2, 1.65, -0.837, 0.004));
    CHECK(Near((plate * glm::vec4{1.f, 0.f, 1.f, 1.f}).y - c2.y, 0.14, 0.005));
    const glm::vec3 faces = glm::normalize(glm::transpose(glm::inverse(glm::mat3(swapped))) * glm::vec3{0.f, 1.f, 0.f});
    CHECK(Near(glm::degrees(std::atan2(faces.z, faces.y)), 31.7, 0.05) && Near(faces.x, 0.0, 1e-6));
    const glm::vec3 right = glm::normalize(glm::transpose(glm::inverse(glm::mat3(plate))) * glm::vec3{0.f, 1.f, 0.f});
    CHECK(Near(glm::degrees(std::atan2(right.z, right.y)), 20.3, 0.01));
}

// ================================================================ Step 11
TRACE(step11)
{
    Pipelines::DispatchSize groups = Pipelines::DispatchFor({768u, 256u, 1u}, {8u, 8u, 1u});      // 96 x 32 x 1 groups
    CHECK(groups.x == 96u && groups.y == 32u && groups.z == 1u);
    glm::vec3 forward = glm::normalize(glm::vec3{0.f, 1.9f, 0.8f} - glm::vec3{0.f, 7.f, 18.f});  // (0, -0.284, -0.959)
    CHECK(Near3(forward, 0.0, -0.284, -0.959));
    glm::vec3 up = glm::cross(glm::vec3{1.f, 0.f, 0.f}, forward);                                // (0, 0.959, -0.284)
    CHECK(Near3(up, 0.0, 0.959, -0.284));
    glm::vec2 screen = (glm::vec2{192.f, 109.f} + 0.5f) / glm::vec2{256.f, 256.f} * 2.f - 1.f;  // (0.504, -0.145)
    CHECK(Near(screen.x, 0.504, 0.0005) && Near(screen.y, -0.145, 0.0006));
    glm::vec3 view = glm::normalize(forward + screen.x * 0.25f * glm::vec3{1.f, 0.f, 0.f} - screen.y * 0.25f * up);  // (0.125, -0.248, -0.961)
    CHECK(Near3(view, 0.125, -0.248, -0.961) && Near3(view, CameraA(192, 109).x, CameraA(192, 109).y, CameraA(192, 109).z, 1e-6));
}
TRACE(byhand_step11)
{
    // pixel (704, 109): panel 2, x 192 within it: the same ray
    CHECK(704 / 256 == 2 && 704 - 2 * 256 == 192);
    CHECK(CameraA(704, 109) == CameraA(192, 109));
    // that ray meets the far plate first, at 20.2, at (2.52, 2.00, -1.40)
    const glm::vec3 eye{0.f, 7.f, 18.f}, view = CameraA(192, 109);
    const float t = MeetPlate(eye, view, 0);
    CHECK(Near(t, 20.2, 0.05));
    CHECK(MeetPlate(eye, view, 1) < 0.f || MeetPlate(eye, view, 1) > t);
    const glm::vec3 p = eye + t * view;
    CHECK(Near3(p, 2.52, 2.00, -1.40, 0.005) && p.x < 3.f);
    // the flat grey: bytes 54, 54, 51; the brightness a check reads, 159 / 765 = 0.2078
    const glm::vec3 flat = kF0 * 0.25f;
    CHECK(Near3(flat, 0.2125, 0.2125, 0.2, 1e-6));
    CHECK(Byte(flat.x) == 54 && Byte(flat.y) == 54 && Byte(flat.z) == 51);
    CHECK(Near((54 + 54 + 51) / 3.0 / 255.0, 0.2078, 0.00005) && 54 + 54 + 51 == 159);
    // the largest light seen straight on: (1, 0.56, 0.42); the three smaller lights white
    const glm::vec3 lights[4]{{1071.f, 630.f, 189.f}, {34.02f, 102.06f, 34.02f}, {3.78f, 5.67f, 9.45f}, {1.12f, 0.56f, 0.42f}};
    CHECK(glm::min(lights[3], glm::vec3{1.f}) == glm::vec3(1.f, 0.56f, 0.42f));
    for (int j = 0; j < 3; ++j)
        CHECK(glm::min(lights[j], glm::vec3{1.f}) == glm::vec3{1.f});
}

// ================================================================ Step 12
TRACE(step12)
{
    float roughness = 0.06f, a = roughness * roughness;   // the far plate: a = 0.0036
    CHECK(Near(a, 0.0036, 1e-8));
    glm::vec3 n{0.f, std::cos(glm::radians(20.3f)), std::sin(glm::radians(20.3f))};  // (0, 0.938, 0.347)
    CHECK(Near3(n, 0.0, 0.938, 0.347));
    glm::vec3 v = -glm::normalize(glm::vec3{0.1249f, -0.2475f, -0.9608f});          // the way back to the eye: Step 11's ray, reversed
    CHECK(Near3(-v, CameraA(192, 109).x, CameraA(192, 109).y, CameraA(192, 109).z, 0.0001));
    glm::vec3 l = glm::reflect(-v, n);                     // (0.125, 0.813, -0.568): u = 0 gives h = n
    CHECK(Near3(l, 0.125, 0.813, -0.568, 0.001));
    CHECK(Near(std::sqrt((1.f - 0.f) / (1.f + (a * a - 1.f) * 0.f)), 1.0, 0.0));
    glm::vec3 h = glm::normalize(v + l);                   // n again, to a float's step
    CHECK(Near3(h, n.x, n.y, n.z, 1e-6) && glm::dot(n, h) <= 1.f && glm::dot(n, h) > 0.9999998f);
    float pdf = D(glm::dot(n, h), a) * glm::dot(n, h) / (4.f * glm::dot(h, v));  // 10858 worked exactly: D(1) is 24561, v . h is 0.565
    CHECK(Near(1.0 / (3.14159265358979 * 0.0036 * 0.0036), 24561.0, 1.0) && Near(glm::dot(h, v), 0.565, 0.0006));  // exactly
    CHECK(Near(1.0 / (3.14159265358979 * 0.0036 * 0.0036) / (4.0 * glm::dot(n, v)), 10858.0, 1.5));
    // in floats (the page's paragraph): 24659 at n.h 1, 24211 at 0.99999994, the float just below 1  //~
    CHECK(Near(D(1.f, a), 24659.0, 1.0) && Near(D(0.99999994f, a), 24211.0, 1.0) && std::nextafter(1.f, 0.f) == 0.99999994f);
    CHECK(Near(D(glm::dot(n, h), a), 24659.0, 1.0) || Near(D(glm::dot(n, h), a), 24211.0, 1.0));
    CHECK(std::fabs(pdf / 10858.0 - 1.0) < 0.025);
    glm::vec3 g = Brdf(n, v, l, roughness) * glm::vec3{1.12f, 0.56f, 0.42f} * glm::dot(n, l);  // it meets the largest light
    {                                                                                                   //~
        const glm::vec3 eye{0.f, 7.f, 18.f}, p = eye + MeetPlate(eye, CameraA(192, 109), 0) * CameraA(192, 109);  //~
        CHECK(MeetSphere(p, l, glm::vec3{3.f, 5.f, -3.5f}, 0.9f) > 0.f);
        for (int k = 0; k < 3; ++k)                                                                     //~
            CHECK(MeetSphere(p, l, glm::vec3{-3.f + 2.f * k, 5.f, -3.5f}, std::array<float, 3>{0.03f, 0.1f, 0.3f}[k]) < 0.f);
        CHECK(glm::length(glm::cross(glm::vec3{3.f, 5.f, -3.5f} - p, l)) < 0.05f);   // near its centre
    }                                                                                                   //~
    glm::vec3 brought = g / pdf;                           // (0.778, 0.389, 0.275): brightness 0.481
    CHECK(Near3(brought, 0.778, 0.389, 0.275, 0.001) && Near(Brightness(brought), 0.481, 0.0006));
    CHECK(Near(Brightness(brought), 0.4800, 0.002));
}
TRACE(byhand_step12)
{
    // the peak of D: 1 / (pi a^2) = 24561
    CHECK(Near(1.0 / (3.14159265358979 * 0.0036 * 0.0036), 24561.0, 1.0));
    // a draw on the near plate, u = 0.5: 0.987; the far plate's: 0.99999
    const float a = 0.4f * 0.4f;
    CHECK(Near(std::sqrt((1.f - 0.5f) / (1.f + (a * a - 1.f) * 0.5f)), 0.987, 0.0005));
    CHECK(Near(std::sqrt(0.5 / 0.5128), 0.987, 0.0005) && Near(glm::degrees(std::acos(0.98744)), 9.1, 0.1));
    const float af = 0.06f * 0.06f;
    CHECK(Near(std::sqrt((1.f - 0.5f) / (1.f + (af * af - 1.f) * 0.5f)), 0.99999, 0.000005));
    // D twice: with D's pi gone from both, brought changes by a factor of 1
    const glm::vec3 n{0.f, std::cos(glm::radians(20.3f)), std::sin(glm::radians(20.3f))};
    const glm::vec3 v = -CameraA(192, 109), l = glm::reflect(-v, n);
    const glm::vec3 with = BrdfWith(n, v, l, 0.06f, kPi) * glm::dot(n, l) / PdfLobeWith(n, v, l, 0.06f, kPi);
    const glm::vec3 without = BrdfWith(n, v, l, 0.06f, 1.f) * glm::dot(n, l) / PdfLobeWith(n, v, l, 0.06f, 1.f);
    CHECK(Near(without.x / with.x, 1.0, 1e-5) && Near(without.z / with.z, 1.0, 1e-5));
    // Smith's k for roughness 0.4: 0.245
    CHECK(Near((0.4 + 1.0) * (0.4 + 1.0) / 8.0, 0.245, 1e-9));
}

// ================================================================ Step 13
TRACE(step13)
{
    glm::vec3 origin{0.f, 0.65f, 4.6f};                    // the near plate's centre
    CHECK(origin == kPlateAt[3]);
    glm::vec3 centre{-3.f, 5.f, -3.5f};                    // the smallest light, radius 0.03
    glm::vec3 outward = -glm::normalize(centre - origin);  // the point of its sphere that faces the plate
    glm::vec3 q = centre + 0.03f * outward;
    glm::vec3 toLight = q - origin;
    float d2 = glm::dot(toLight, toLight);                 // 92.95: d is 9.64
    CHECK(Near(d2, 92.95, 0.01) && Near(std::sqrt(d2), 9.64, 0.005));
    glm::vec3 w = toLight / std::sqrt(d2);
    float cosLight = glm::dot(outward, -w);                // 1: the point faces the plate straight on
    CHECK(Near(cosLight, 1.0, 1e-5));
    float pdf = 0.25f * d2 / (cosLight * 4.f * kPi * 0.03f * 0.03f);  // 2055: a quarter of d^2 over the light's area, 0.0113
    CHECK(Near(pdf, 2055.0, 0.5) && Near(4.f * kPi * 0.03f * 0.03f, 0.0113, 0.00005));
}
TRACE(byhand_step13)
{
    // u = 0.6: light 2
    CHECK(std::min(int(0.6f * 4.f), 3) == 2);
    // the largest light's facing point, 8.77 away: 1.89; d^2 76.93
    const glm::vec3 origin{0.f, 0.65f, 4.6f}, centre{3.f, 5.f, -3.5f};
    const glm::vec3 q = centre - 0.9f * glm::normalize(centre - origin);
    const float d2 = glm::dot(q - origin, q - origin);
    CHECK(Near(std::sqrt(d2), 8.77, 0.005) && Near(d2, 76.93, 0.01));
    CHECK(Near(0.25f * d2 / (4.f * kPi * 0.81f), 1.89, 0.005) && Near(0.25 * 76.93, 19.23, 0.005) &&
          Near(4.0 * 3.14159265358979 * 0.81, 10.18, 0.005));
    CHECK(Near(2055.0 / 1.89, 1087.0, 5.0) && Near(0.81 / 0.0009, 900.0, 1e-9));
    // z = 1 - 2u above 0.5: u below 0.25, a quarter
    CHECK(1.f - 2.f * 0.2499f > 0.5f && !(1.f - 2.f * 0.25f > 0.5f));
    // the same power: r + g + b times area, 21.4 for each light
    const glm::vec3 lights[4]{{1071.f, 630.f, 189.f}, {34.02f, 102.06f, 34.02f}, {3.78f, 5.67f, 9.45f}, {1.12f, 0.56f, 0.42f}};
    const float radius[4]{0.03f, 0.1f, 0.3f, 0.9f};
    for (int j = 0; j < 4; ++j)
        CHECK(Near((lights[j].x + lights[j].y + lights[j].z) * 4.f * kPi * radius[j] * radius[j], 21.4, 0.05));
    CHECK(Near(4.0 * 3.14159265358979 * 0.0009, 0.01131, 0.000005) && Near(1.12 + 0.56 + 0.42, 2.1, 1e-9));
}

// ================================================================ Step 14
TRACE(step14)
{
    float pLobe = 10858.f;                                            // Step 12: the far plate's lobe, at its peak
    float t = 2.79f;                                                  // where that direction meets the largest light
    {                                                                                                         //~
        const glm::vec3 eye{0.f, 7.f, 18.f}, view = CameraA(192, 109), p = eye + MeetPlate(eye, view, 0) * view;  //~
        const glm::vec3 n{0.f, std::cos(glm::radians(20.3f)), std::sin(glm::radians(20.3f))}, l = glm::reflect(view, n);  //~
        const float met = MeetSphere(p, l, glm::vec3{3.f, 5.f, -3.5f}, 0.9f);                               //~
        CHECK(Near(met, 2.79, 0.005));
        CHECK(Near(glm::dot(glm::normalize(p + met * l - glm::vec3{3.f, 5.f, -3.5f}), -l), 1.0, 0.0005));   // the cosine there
        CHECK(std::fabs(PdfLobeWith(n, -view, l, 0.06f, kPi) / pLobe - 1.f) < 0.025f);   // in floats, Step 12's percent or two
    }                                                                                                         //~
    float pLight = 0.25f * t * t / (1.f * 4.f * kPi * 0.9f * 0.9f);   // 0.191: the light strategy's pdf of it
    CHECK(Near(pLight, 0.191, 0.0005));
    float lobeShare = pLobe / (pLobe + pLight);                       // 0.99998: the lobe carries it
    CHECK(Near(lobeShare, 0.99998, 0.000005));
    float pLightNear = 2055.f, pLobeNear = 0.224f;                    // Step 13: the near plate to the smallest light
    {                                                                                                         //~
        const glm::vec3 eye{0.f, 7.f, 18.f}, o{0.f, 0.65f, 4.6f}, n{0.f, std::cos(glm::radians(1.4f)), std::sin(glm::radians(1.4f))};  //~
        const glm::vec3 w = glm::normalize(glm::vec3{-3.f, 5.f, -3.5f} - o), v = glm::normalize(eye - o);  //~
        CHECK(Near(PdfLobeWith(n, v, w, 0.4f, kPi), pLobeNear, 0.0005));
    }                                                                                                         //~
    float lightShare = pLightNear / (pLightNear + pLobeNear);         // 0.99989: the light strategy carries it
    CHECK(Near(lightShare, 0.99989, 0.000005));
}
TRACE(byhand_step14)
{
    // the figure's numbers quoted in Step 14: on the near plate the light strategy carries 72% of the third light, the
    // lobe 80% of the largest (diagrams.plate_shares: at the centre of each light's mirror image, p_lobe from D at
    // n . h = 1, p_light from the near point of the light)
    const glm::vec3 eye{0.f, 7.f, 18.f}, centre = kPlateAt[3];
    const float tilt = glm::radians(1.4f);
    const glm::vec3 n{0.f, std::cos(tilt), std::sin(tilt)};
    const glm::vec3 mirrored = eye - 2.f * glm::dot(eye - centre, n) * n;
    const glm::vec3 lightsAt[4]{{-3.f, 5.f, -3.5f}, {-1.f, 5.f, -3.5f}, {1.f, 5.f, -3.5f}, {3.f, 5.f, -3.5f}};
    const float radius[4]{0.03f, 0.1f, 0.3f, 0.9f};
    float share[4]{};
    for (int j = 0; j < 4; ++j)
    {
        const float dm = glm::dot(mirrored - centre, n), dl = glm::dot(lightsAt[j] - centre, n), f = dm / (dm - dl);
        const glm::vec3 p = mirrored + f * (lightsAt[j] - mirrored), v = glm::normalize(eye - p);
        const float pLobe = (1.f / (kPi * 0.0256f)) / (4.f * glm::dot(v, n));
        const float d = glm::length(lightsAt[j] - p) - radius[j];
        const float pLight = 0.25f * d * d / (4.f * kPi * radius[j] * radius[j]);
        share[j] = pLobe / (pLobe + pLight);
    }
    CHECK(share[0] < 0.1f && share[1] < 0.1f);
    CHECK(Near(1.f - share[2], 0.72, 0.005) && Near(share[3], 0.80, 0.005));
    // the far plate (roughness 0.06, a = 0.0036, turned 20.3 degrees): the lobe carries every light, 97% of the
    // smallest (diagrams.plate_shares: 0.973, 0.998, 1.000, 1.000)
    const float farTilt = glm::radians(20.3f), farA = 0.0036f;
    const glm::vec3 nFar{0.f, std::cos(farTilt), std::sin(farTilt)};
    const glm::vec3 mirroredFar = eye - 2.f * glm::dot(eye - kPlateAt[0], nFar) * nFar;
    float farShare[4]{};
    for (int j = 0; j < 4; ++j)
    {
        const float dm = glm::dot(mirroredFar - kPlateAt[0], nFar), dl = glm::dot(lightsAt[j] - kPlateAt[0], nFar);
        const glm::vec3 p = mirroredFar + dm / (dm - dl) * (lightsAt[j] - mirroredFar), v = glm::normalize(eye - p);
        const float pLobe = (1.f / (kPi * farA * farA)) / (4.f * glm::dot(v, nFar));
        const float d = glm::length(lightsAt[j] - p) - radius[j];
        const float pLight = 0.25f * d * d / (4.f * kPi * radius[j] * radius[j]);
        farShare[j] = pLobe / (pLobe + pLight);
    }
    CHECK(Near(farShare[0], 0.973, 0.0005) && Near(farShare[1], 0.998, 0.0005));
    CHECK(farShare[2] > 0.9995f && farShare[3] > 0.9995f);
    // the questions: a share, an estimate, the power heuristic
    const float g = 2.f, own = 3.f, other = 1.f;
    CHECK(Near((g / (own + other)) / (g / own), 0.75, 1e-6));
    CHECK(Near(g / (own + other), 0.5, 1e-6));
    CHECK(Near(own * own / (own * own + other * other), 0.9, 1e-6));
}

// ================================================================ Step 16
TRACE(step16)
{
    float theta = kPi * (55.f + 0.5f) / 128.f;             // row 55: 78.0 degrees from the zenith
    CHECK(Near(glm::degrees(theta), 78.0, 0.05));
    float phi = 2.f * kPi * (114.f + 0.5f) / 256.f;        // column 114: 161.0 degrees around
    CHECK(Near(glm::degrees(phi), 161.0, 0.05));
    glm::vec3 d{std::sin(theta) * std::cos(phi), std::cos(theta), std::sin(theta) * std::sin(phi)};  // (-0.925, 0.207, 0.318)
    CHECK(Near3(d, -0.925, 0.207, 0.318));
    glm::vec3 light = Sky(d);                              // (100.6, 75.4, 45.4): the sun's (100, 75, 45) and the sky's
    CHECK(Near3(light, 100.6, 75.4, 45.4, 0.05) && glm::dot(d, glm::normalize(glm::vec3{-0.9f, 0.2f, 0.3f})) > 0.9962f);
    float weight = glm::dot(light, glm::vec3{0.2126f, 0.7152f, 0.0722f}) * std::sin(theta);  // 76.9
    CHECK(Near(weight, 76.9, 0.05));
    glm::vec3 eye{0.f, 0.f, 4.f}, ray{0.f, 0.f, -1.f};
    float b = glm::dot(eye, ray), c = glm::dot(eye, eye) - 1.f;  // b -4, c 15: b^2 - c is 1, at least 0, so the ray meets
    CHECK(b == -4.f && c == 15.f && b * b - c == 1.f);
    glm::vec3 point = eye + (-b - std::sqrt(b * b - c)) * ray;   // (0, 0, 1): 3 along the ray, also the normal there
    CHECK(point == glm::vec3(0.f, 0.f, 1.f) && -b - std::sqrt(b * b - c) == 3.f && glm::length(point) == 1.f);
    CHECK(Near(glm::degrees(std::acos(0.9962)), 5.0, 0.005));   // the sun is 5 degrees in radius: kSunCos
}
TRACE(byhand_step16)
{
    // a row of weights 1, 3, 0, 4: its running sums over its total, 0.125, 0.5, 0.5, 1
    const double w[4]{1.0, 3.0, 0.0, 4.0};
    double running = 0.0, sums[4]{};
    for (int i = 0; i < 4; ++i)
        sums[i] = running += w[i];
    CHECK(sums[0] / running == 0.125 && sums[1] / running == 0.5 && sums[2] / running == 0.5 && sums[3] / running == 1.0);
    // pixel (64, 120) of a panel: the ball's normal (-0.498, 0.059, 0.865); the sun at x -0.93
    const glm::vec2 screen = (glm::vec2{64.f, 120.f} + 0.5f) / glm::vec2{256.f, 256.f} * 2.f - 1.f;
    const glm::vec3 eye{0.f, 0.f, 4.f}, ray = glm::normalize(glm::vec3{screen.x * 0.32f, -screen.y * 0.32f, -1.f});
    const float b = glm::dot(eye, ray), c = glm::dot(eye, eye) - 1.f;
    CHECK(b * b - c >= 0.f);
    const glm::vec3 n = eye + (-b - std::sqrt(b * b - c)) * ray;
    CHECK(Near3(n, -0.498, 0.059, 0.865));
    CHECK(Near(glm::normalize(glm::vec3{-0.9f, 0.2f, 0.3f}).x, -0.93, 0.005));
}

// ================================================================ Step 17
TRACE(step17)
{
    uint32_t left = PixelRng(64u, 120u, 256u, 141u);            // 1522181264: x 64 in its panel, y 120, the panel's width, the seed
    CHECK(left == 1522181264u);
    uint32_t middle = PixelRng(320u - 256u, 120u, 256u, 141u);  // 1522181264: x 320 less its panel's start, the same stream
    CHECK(middle == left && PixelRng(320u, 120u, 768u, 141u) != left);
    glm::vec3 n{-0.498f, 0.059f, 0.865f};                       // the ball's normal there (Step 16)
    uint32_t copy = left;                                                                       //~
    CHECK(Near(NextFloat(copy), 0.936, 0.0005) && Near(NextFloat(copy), 0.096, 0.0005));
    glm::vec3 l1 = CosineDirection(n, left);                    // (0.573, 0.577, 0.582): from the numbers 0.936 and 0.096
    CHECK(Near3(l1, 0.573, 0.577, 0.582, 0.001));
    glm::vec3 l2 = CosineDirection(n, middle);                  // (0.573, 0.577, 0.582): the same direction
    CHECK(l2 == l1 && left == middle);
    float pdf = std::max(glm::dot(n, l1), 0.f) / kPi;          // 0.080: its cosine, 0.253, over pi
    CHECK(Near(pdf, 0.080, 0.0005) && Near(glm::dot(n, l1), 0.253, 0.001));
}
TRACE(byhand_step17)
{
    // g1 over its pdf: 0.8 times the light along it, for any light L and cosine
    const float L = 3.7f, cosine = 0.253f;
    CHECK(Near((0.8f / kPi * L * cosine) / (cosine / kPi), 0.8 * L, 1e-5));
}

// ================================================================ Step 18
TRACE(step18)
{
    std::array<float, 8> cdf{0.1f, 0.2f, 0.2f, 0.7f, 0.75f, 0.8f, 0.9f, 1.f};  // eight texels' running sums, over their total
    uint32_t first = FirstAbove(cdf, 0.5f);   // 3: entries 0 to 2 are 0.2 or less, entry 3 is 0.7
    CHECK(first == 3u && cdf[2] <= 0.2f && cdf[3] == 0.7f);
    uint32_t never = FirstAbove(cdf, 0.2f);   // 3: texel 2, of chance 0, is never drawn
    CHECK(never == 3u);
    for (float u = 0.f; u < 1.f; u += 0.001f)                                                  //~
        CHECK(FirstAbove(cdf, u) != 2u);
    float chance = 76.91f / 8786.2f;          // the sun's centre texel, (114, 55): its weight over the map's total
    CHECK(Near(chance, 0.00875, 0.000005));
    float pdf = chance * 256.f * 128.f / (2.f * kPi * kPi * std::sin(glm::radians(78.1f)));  // 14.85 per steradian
    CHECK(Near(pdf, 14.85, 0.005));
    CHECK(Near(glm::degrees(std::acos(glm::normalize(glm::vec3{-0.9f, 0.2f, 0.3f}).y)), 78.1, 0.005));
}
TRACE(byhand_step18)
{
    const std::array<float, 8> cdf{0.1f, 0.2f, 0.2f, 0.7f, 0.75f, 0.8f, 0.9f, 1.f};
    CHECK(FirstAbove(cdf, 0.75f) == 5u);
    CHECK(Near(1.0 / 32768.0 * 32768.0 / (2.0 * 3.14159265358979 * 3.14159265358979), 0.0507, 0.00005));
    uint32_t steps = 0u;
    for (uint32_t step = 128u / 2u; step > 0u; step /= 2u)
        ++steps;
    CHECK(steps == 7u && 64u + 32u + 16u + 8u + 4u + 2u + 1u == 127u);
    // every u below 1 finds the last entry at most: 0.999999 finds 7 of 8
    CHECK(FirstAbove(cdf, 0.999999f) == 7u);
}

// ================================================================ Step 19
TRACE(step19)
{
    glm::vec3 n{-0.498f, 0.059f, 0.865f};                  // pixel (64, 120)'s normal
    glm::vec3 sun = glm::normalize(glm::vec3{-0.9f, 0.2f, 0.3f});
    float pCos = std::max(glm::dot(n, sun), 0.f) / kPi;    // 0.236: the cosine strategy's pdf towards the sun
    CHECK(Near(pCos, 0.236, 0.0005));
    float pMap = 14.85f;                                   // the map's, Step 18
    float mapShare = pMap / (pMap + pCos);                 // 0.984: a map direction to the sun counts nearly in full
    CHECK(Near(mapShare, 0.984, 0.0005));
    float cosShare = pCos / (pMap + pCos);                 // 0.016: a cosine direction that finds the sun, hardly at all
    CHECK(Near(cosShare, 0.016, 0.0005));
}
TRACE(byhand_step19)
{
    CHECK(Near(0.1852 + 0.3991, 0.5843, 1e-9));
    const glm::vec3 n{-0.498f, 0.059f, 0.865f}, sun = glm::normalize(glm::vec3{-0.9f, 0.2f, 0.3f});
    const float pCos = glm::dot(n, sun) / kPi, pMap = 14.85f;
    CHECK(Near(pMap / (pMap + pCos) + pCos / (pMap + pCos), 1.0, 1e-6));
    CHECK(Near(pMap / pCos, 63.0, 0.5));
}
