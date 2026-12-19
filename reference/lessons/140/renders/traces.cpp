// Lesson 140's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 140 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Pipelines::DispatchFor,
// PathTracing::NextAccumulationFrame, Descriptors::BindlessIndexAllocator, RayTracing::OffsetRayOrigin) and glm, and
// work the apps' arithmetic as the READMEs and the answer give it: the clear, the box's transforms, App A's camera ray,
// a path's throughput, one next event's weight, the average's weights, App B's view from above, the slots over three
// frames, one lamp chosen uniformly and by power. What the apps do with each mistake is measured by
// renders/appvariants.py, not here: the byhand_ traces check the arithmetic of the By-hand answers and the @question
// numbers. Lamp() is the README's formula for fixture f (Apps/140b/README.md, "The lamps").
#include <Descriptors/BindlessIndex.hpp>
#include <PathTracing/Accumulation.hpp>
#include <Pipelines/Compute.hpp>
#include <RayTracing/ShadowRays.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <vector>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static bool Near3(glm::vec3 v, double x, double y, double z, double tol = 0.0006)
{
    return Near(v.x, x, tol) && Near(v.y, y, tol) && Near(v.z, z, tol);
}

static const float     kPi = 3.14159265358979f;
static const glm::vec3 kLampLight{60.f, 54.f, 45.f};

// App B's fixture f, as its README gives it.
struct FixtureLamp { glm::vec3 centre; glm::vec3 light; float weight; };
static FixtureLamp Lamp(uint32_t f)
{
    const uint32_t c = f % 8u, r = f / 8u;
    static const glm::vec3 kColours[5] = {
        {1.0f, 0.75f, 0.45f}, {1.0f, 0.5f, 0.15f}, {1.0f, 0.35f, 0.5f}, {0.25f, 0.85f, 0.8f}, {0.6f, 0.4f, 1.0f}};
    const glm::vec3 light = kColours[(r + 2u * c) % 5u] * (f % 7u == 3u ? 120.f : 12.f);
    const glm::vec3 centre{-1.75f + 0.5f * float(c), 0.55f + 0.1f * float((3u * r + 5u * c) % 4u), -1.75f + 0.5f * float(r)};
    return {centre, light, (0.2126f * light.r + 0.7152f * light.g + 0.0722f * light.b) * 4.f * 0.05f * 0.05f};
}
// The lit fixtures after frame k (k >= 0), in order: columns k to k + 5, counted round the eight.
static std::vector<uint32_t> LitAfter(uint32_t k)
{
    std::vector<uint32_t> lit;
    for (uint32_t f = 0u; f < 64u; ++f)
        if ((f % 8u + 8u - k % 8u) % 8u < 6u)
            lit.push_back(f);
    return lit;
}

// ================================================================ Step 9
TRACE(step9)
{
    VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                         // a dark grey, until Step 11 draws
    CHECK(grey.float32[0] == 0.1f && grey.float32[1] == 0.1f && grey.float32[2] == 0.1f && grey.float32[3] == 1.f);
    VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
    CHECK(whole.baseMipLevel == 0u && whole.levelCount == 1u && whole.baseArrayLayer == 0u && whole.layerCount == 1u);
}

// ================================================================ Step 10
TRACE(step10)
{
    const glm::mat4 one{1.f};
    const float turn = glm::half_pi<float>();                      // a quarter turn
    glm::mat4 back = glm::rotate(glm::translate(one, {0.f, 1.f, -1.f}), turn, {1.f, 0.f, 0.f});  // the back wall
    glm::vec4 normal = back * glm::vec4{0.f, 1.f, 0.f, 0.f};      // (0, 0, 1): the square's +y turned to +z, into the box
    CHECK(Near3(glm::vec3(normal), 0.0, 0.0, 1.0, 1e-6));
    glm::vec4 corner = back * glm::vec4{1.f, 0.f, 1.f, 1.f};      // (1, 0, -1): a corner of the square, on the floor at the back
    CHECK(Near3(glm::vec3(corner), 1.0, 0.0, -1.0, 1e-6));
    glm::mat4 lamp = glm::scale(glm::translate(one, {0.f, 1.98f, 0.f}), glm::vec3(0.2f));
    glm::vec4 lampCorner = lamp * glm::vec4{1.f, 0.f, 1.f, 1.f};  // (0.2, 1.98, 0.2): the lamp 0.4 wide, 0.02 under the ceiling
    CHECK(Near3(glm::vec3(lampCorner), 0.2, 1.98, 0.2, 1e-6));
}
TRACE(byhand_step10)
{
    const glm::mat4 one{1.f};
    const float quarter = glm::half_pi<float>();
    const glm::vec3 xAxis{1.f, 0.f, 0.f}, zAxis{0.f, 0.f, 1.f};
    // the order swapped: turned about the origin after the move, the back wall's centre lands at (0, 1, 1), the open front
    const glm::mat4 swapped = glm::translate(glm::rotate(one, quarter, xAxis), {0.f, 1.f, -1.f});
    CHECK(Near3(glm::vec3(swapped * glm::vec4{0.f, 0.f, 0.f, 1.f}), 0.0, 1.0, 1.0, 1e-6));
    // the ceiling: half a turn about x, its normal down, -y, into the box; at height 2
    const glm::mat4 ceiling = glm::rotate(glm::translate(one, {0.f, 2.f, 0.f}), 2.f * quarter, xAxis);
    CHECK(Near3(glm::vec3(ceiling * glm::vec4{0.f, 1.f, 0.f, 0.f}), 0.0, -1.0, 0.0, 1e-6));
    CHECK(Near(glm::vec3(ceiling * glm::vec4{1.f, 0.f, 1.f, 1.f}).y, 2.0, 1e-6));
    // the left wall: minus a quarter turn about z, its normal +x, into the box (the box's inside is x from -1 to 1)
    const glm::mat4 left = glm::rotate(glm::translate(one, {-1.f, 1.f, 0.f}), -quarter, zAxis);
    CHECK(Near3(glm::vec3(left * glm::vec4{0.f, 1.f, 0.f, 0.f}), 1.0, 0.0, 0.0, 1e-6));
    // the left wall turned +quarter: its normal -x, out of the box
    const glm::mat4 leftWrong = glm::rotate(glm::translate(one, {-1.f, 1.f, 0.f}), quarter, zAxis);
    CHECK(Near3(glm::vec3(leftWrong * glm::vec4{0.f, 1.f, 0.f, 0.f}), -1.0, 0.0, 0.0, 1e-6));
    // ... yet the square lies in the same plane, x = -1, y from 0 to 2: its corners go where the right turn sends them
    CHECK(Near3(glm::vec3(leftWrong * glm::vec4{1.f, 0.f, 1.f, 1.f}), -1.0, 2.0, 1.0, 1e-6));
    CHECK(Near3(glm::vec3(leftWrong * glm::vec4{-1.f, 0.f, -1.f, 1.f}), -1.0, 0.0, -1.0, 1e-6));
    CHECK(Near3(glm::vec3(left * glm::vec4{1.f, 0.f, 1.f, 1.f}), -1.0, 0.0, 1.0, 1e-6));
    CHECK(Near3(glm::vec3(left * glm::vec4{-1.f, 0.f, -1.f, 1.f}), -1.0, 2.0, -1.0, 1e-6));
    // the lamp scaled by 0.4, not 0.2: 0.8 wide, x and z from -0.4 to 0.4
    const glm::mat4 big = glm::scale(glm::translate(one, {0.f, 1.98f, 0.f}), glm::vec3(0.4f));
    CHECK(Near(glm::vec3(big * glm::vec4{1.f, 0.f, 1.f, 1.f}).x, 0.4, 1e-6));
}

// ================================================================ Step 11
TRACE(step11)
{
    Pipelines::DispatchSize groups = Pipelines::DispatchFor({512u, 256u, 1u}, {8u, 8u, 1u});  // 64 x 32 x 1: one invocation a pixel
    CHECK(groups.x == 64u && groups.y == 32u && groups.z == 1u);
    glm::vec2 screen = (glm::vec2{165.f, 95.f} + 0.5f) / 256.f * 2.f - 1.f;   // (0.293, -0.254): pixel (421, 95), 421 mod 256 = 165
    CHECK(Near(screen.x, 0.29297, 1e-5) && Near(screen.y, -0.25391, 1e-5));
    glm::vec3 view = glm::normalize(glm::vec3{screen.x * 0.42f, -screen.y * 0.42f, -1.f});  // (0.121, 0.105, -0.987)
    CHECK(Near3(view, 0.121, 0.105, -0.987));
    float t = (-1.f - 3.5f) / view.z;                                         // 4.559: from kEye's z, 3.5, to the back wall's, -1
    CHECK(Near(t, 4.559, 0.0006));
    glm::vec3 hit = glm::vec3{0.f, 1.f, 3.5f} + t * view;                      // (0.554, 1.480, -1): on the back wall
    CHECK(Near3(hit, 0.554, 1.480, -1.0));
}
TRACE(byhand_step11)
{
    // pixel (165, 95) of the left half: 165 mod 256 is 165, the same screen position, the same ray
    CHECK(165 % 256 == 421 % 256);
    // the ray from (421, 95) meets the back wall before the left one (x = -1 never reached: x grows) and passes over the
    // big ball (its top 0.9 high) and under the lamp
    // 500 x 250: the groups rounded up, 63 x 32
    const Pipelines::DispatchSize odd = Pipelines::DispatchFor({500u, 250u, 1u}, {8u, 8u, 1u});
    CHECK(odd.x == 63u && odd.y == 32u);
    // screen.y not turned round: the ray of pixel (421, 95) leans down and meets the back wall at height 0.520, not
    // 1.480: the picture upside down
    const glm::vec2 screen = (glm::vec2{165.f, 95.f} + 0.5f) / 256.f * 2.f - 1.f;
    const glm::vec3 down = glm::normalize(glm::vec3{screen.x * 0.42f, screen.y * 0.42f, -1.f});
    const float tBack = (-1.f - 3.5f) / down.z;
    CHECK(Near(1.f + tBack * down.y, 0.520, 0.0006) && 1.f + tBack * down.y > 0.f);
}

// ================================================================ Step 12
TRACE(step12)
{
    glm::vec3 through{1.f};                                    // at the camera's point: all of what reaches it
    CHECK(through == glm::vec3(1.f));
    through *= glm::vec3{0.75f};                               // 0.75: the first bounce leaves the white floor
    CHECK(Near3(through, 0.75, 0.75, 0.75, 1e-6));
    through *= glm::vec3{0.75f};                               // 0.5625: the second leaves the white back wall
    CHECK(Near3(through, 0.5625, 0.5625, 0.5625, 1e-6));
    glm::vec3 added = through * glm::vec3{60.f, 54.f, 45.f};   // (33.75, 30.375, 25.3125): the second bounce's ray meets the lamp from below
    CHECK(Near3(added, 33.75, 30.375, 25.3125, 1e-4));
    uint32_t frameArg = 3u + 65536u * 140u;                    // 9175043: frame 3, seed 140
    CHECK(frameArg == 9175043u);
}
TRACE(byhand_step12)
{
    // the red wall, then the floor, then the lamp from below
    const glm::vec3 added = glm::vec3{0.75f, 0.15f, 0.12f} * glm::vec3{0.75f} * kLampLight;
    CHECK(Near3(added, 33.75, 6.075, 4.05, 1e-4));
    // the cosine-weighted direction of the numbers 0.25 and 0.5 about the floor's normal: (-0.5, 0.866, 0)
    const glm::vec3 n{0.f, 1.f, 0.f};
    const float s = n.z >= 0.f ? 1.f : -1.f, a = -1.f / (s + n.z), b = n.x * n.y * a;
    const glm::vec3 tangent{1.f + s * n.x * n.x * a, s * b, -s * n.x}, other{b, s + n.y * n.y * a, -n.y};
    const float r = 0.25f, phi = 2.f * kPi * 0.5f, q = std::sqrt(r);
    const glm::vec3 local{std::cos(phi) * q, std::sin(phi) * q, std::sqrt(1.f - r)};
    const glm::vec3 d = local.x * tangent + local.y * other + local.z * n;
    CHECK(Near3(d, -0.5, 0.866, 0.0, 0.0006));
    // seed 1 frame 3 and seed 0 frame 65539 share their streams: why the seed is times 65,536
    CHECK(3u + 65536u * 1u == 65539u + 65536u * 0u);
    // frame + seed instead: seed 1's frame 3 and seed 2's frame 2 share a stream
    CHECK(3u + 1u == 2u + 2u);
}

// ================================================================ Step 13
TRACE(step13)
{
    glm::vec3 p{0.5f, 0.f, 0.5f}, n{0.f, 1.f, 0.f};                          // a point of the floor, facing up
    glm::vec3 onLamp{-0.2f + 0.4f * 0.75f, 1.98f, -0.2f + 0.4f * 0.25f};      // (0.1, 1.98, -0.1): from the numbers 0.75 and 0.25
    CHECK(Near3(onLamp, 0.1, 1.98, -0.1, 1e-6));
    glm::vec3 toLamp = onLamp - p;                                             // (-0.4, 1.98, -0.6)
    CHECK(Near3(toLamp, -0.4, 1.98, -0.6, 1e-6));
    float d2 = glm::dot(toLamp, toLamp);                                       // 4.4404
    CHECK(Near(d2, 4.4404, 1e-5));
    float d = std::sqrt(d2);                                                   // 2.107
    CHECK(Near(d, 2.107, 0.0005));
    glm::vec3 w = toLamp / d;                                                  // (-0.190, 0.940, -0.285)
    CHECK(Near3(w, -0.190, 0.940, -0.285));
    float cosTheta = glm::dot(n, w);                                           // 0.940: at the floor
    CHECK(Near(cosTheta, 0.940, 0.0005));
    float cosLamp = w.y;                                                       // 0.940: at the lamp, whose normal is -y
    CHECK(Near(cosLamp, 0.940, 0.0005));
    float tmax = d * (1.f - 1e-4f);                                            // 2.1070: the shadow ray stops 0.0002 short
    CHECK(Near(tmax, 2.1070, 0.00005) && Near(d - tmax, 0.0002, 0.00003));
    glm::vec3 sample = 0.75f / kPi * kLampLight * cosTheta * cosLamp * 0.16f / d2;  // (0.456, 0.410, 0.342)
    CHECK(Near3(sample, 0.456, 0.410, 0.342));
}
TRACE(byhand_step13)
{
    // the trace leaves OffsetRayOrigin out: it lifts this point by 0.0000153, and no digit shown changes
    const RayTracing::Vec3 o = RayTracing::OffsetRayOrigin({0.5f, 0.f, 0.5f}, {0.f, 1.f, 0.f});
    CHECK(o[0] == 0.5f && o[2] == 0.5f && Near(o[1], 0.0000153, 1e-7));
    const glm::vec3 toLamp = glm::vec3{0.1f, 1.98f, -0.1f} - glm::vec3{o[0], o[1], o[2]};
    const float d2 = glm::dot(toLamp, toLamp);
    const glm::vec3 w = toLamp / std::sqrt(d2);
    const glm::vec3 sample = 0.75f / kPi * kLampLight * w.y * w.y * 0.16f / d2;
    CHECK(Near3(sample, 0.456, 0.410, 0.342));
    // @question: right under the lamp's centre, the point on the lamp its centre: red 0.585
    const float under = 0.75f / kPi * 60.f * 1.f * 1.f * 0.16f / (1.98f * 1.98f);
    CHECK(Near(under, 0.585, 0.0006));
    // @question: the pdf per unit of solid angle there: d^2 / (cos' x area) = 24.5
    CHECK(Near(1.98f * 1.98f / (1.f * 0.16f), 24.5025, 1e-4));
    // @question: the ceiling at (0, 2, 0.5), facing down, the point (0, 1.98, 0.1): cos(theta') = w.y = -0.050
    const RayTracing::Vec3 c = RayTracing::OffsetRayOrigin({0.f, 2.f, 0.5f}, {0.f, -1.f, 0.f});
    // its offset origin is 0.0000305 lower: 256 steps of the floats just below 2.0
    CHECK(Near(2.0 - double(c[1]), 0.0000305, 1e-7) && c[0] == 0.f && c[2] == 0.5f);
    const glm::vec3 toLamp2 = glm::vec3{0.f, 1.98f, 0.1f} - glm::vec3{c[0], c[1], c[2]};
    const glm::vec3 w2 = toLamp2 / std::sqrt(glm::dot(toLamp2, toLamp2));
    CHECK(Near(w2.y, -0.050, 0.0006) && glm::dot(glm::vec3{0.f, -1.f, 0.f}, w2) > 0.f);
    // @question: d where d^2 belongs: the trace's sample d = 2.107 times too large
    const glm::vec3 wrong = 0.75f / kPi * kLampLight * 0.9396f * 0.9396f * 0.16f / 2.1072f;
    CHECK(Near(wrong.r / 0.45569f, 2.107, 0.001));
    // the area left out: the sample over 0.16, 6.25 times too large
    CHECK(Near(1.f / 0.16f, 6.25, 1e-6));
}

// ================================================================ Step 14
TRACE(step14)
{
    PathTracing::AccumulationState accumulated;                                  // nothing averaged yet
    PathTracing::AccumulationKey asked;                                          // what the picture is
    asked.extent = {512u, 256u};                                                 // the target's size
    asked.maxBounces = 1u;                                                       // a preview frame: 1 bounce
    PathTracing::AccumulationStep step = PathTracing::NextAccumulationFrame(accumulated, asked, 2u);  // reset, weight 1
    CHECK(step.reset && step.weight == 1.f);
    step = PathTracing::NextAccumulationFrame(accumulated, asked, 2u);           // no reset, weight 0.5: 2 samples of 4
    CHECK(!step.reset && step.weight == 0.5f);
    asked.maxBounces = 2u;                                                       // the full paths
    step = PathTracing::NextAccumulationFrame(accumulated, asked, 2u);           // reset: the key changed; weight 1
    CHECK(step.reset && step.weight == 1.f);
}
TRACE(byhand_step14)
{
    // the 16 frames of a run: preview 0 to 3, full paths from 4; frame 15's weight 2 / 24 = 1/12
    PathTracing::AccumulationState accumulated;
    PathTracing::AccumulationKey key;
    key.extent = {512u, 256u};
    std::vector<float> weights;
    std::vector<bool> resets;
    for (uint32_t frame = 0u; frame < 16u; ++frame)
    {
        key.maxBounces = frame < 4u ? 1u : 2u;
        const PathTracing::AccumulationStep step = PathTracing::NextAccumulationFrame(accumulated, key, 2u);
        weights.push_back(step.weight);
        resets.push_back(step.reset);
    }
    CHECK(resets[0] && resets[4] && std::count(resets.begin(), resets.end(), true) == 2);
    CHECK(Near(weights[15], 1.0 / 12.0, 1e-6) && Near(weights[3], 0.25, 1e-6));
    // the key's bounces always 2 (a14): no reset at frame 4; the 4 black preview frames stay: 12/16 of the light
    PathTracing::AccumulationState kept;
    key.maxBounces = 2u;
    int keptResets = 0;
    for (uint32_t frame = 0u; frame < 16u; ++frame)
        keptResets += PathTracing::NextAccumulationFrame(kept, key, 2u).reset ? 1 : 0;
    CHECK(keptResets == 1);
    CHECK(Near(0.1209 * 12.0 / 16.0, 0.0907, 0.0001));
    // the reset ignored, the image holding 1e8: before + (estimate - before) x 1 rounds the estimate 0.5 away, to 0
    const float before = 1e8f, estimate = 0.5f;
    CHECK(before + (estimate - before) * 1.f == 0.f);
    // a NaN before: NaN after
    const float nan = std::nanf("");
    CHECK(std::isnan(nan + (estimate - nan) * 1.f));
}

// ================================================================ Step 16
TRACE(step16)
{
    glm::vec2 at = ((glm::vec2{80.f, 128.f} + 0.5f) / 256.f * 2.f - 1.f) * 2.f;  // (-0.742, 0.008): pixel (80, 128), under column 2
    CHECK(Near(at.x, -0.742, 0.0005) && Near(at.y, 0.008, 0.0005));
    glm::vec3 eye{at.x, 5.f, at.y};                                            // 5 above that point of the floor
    CHECK(eye.y == 5.f && eye.x == at.x && eye.z == at.y);
    float pixelWidth = 4.f / 256.f;                                            // 0.015625: the floor one pixel covers
    CHECK(pixelWidth == 0.015625f && 0.5f / pixelWidth == 32.f);
}
TRACE(byhand_step16)
{
    // column 2's lamps at x = -0.75, column 6's at 1.25
    CHECK(Lamp(2u).centre.x == -0.75f && Lamp(6u).centre.x == 1.25f);
    // the pixel under x = 1.25 in the left half: (1.25 / 2 + 1) / 2 x 256 = 208, the edge between pixels 207 and 208;
    // in the right half 463 and 464
    CHECK(Near((1.25 / 2.0 + 1.0) / 2.0 * 256.0, 208.0, 1e-9));
    // ball 1 at (-1, 0.5): its top's pixel in the left half, x (-1 / 2 + 1) / 2 x 256 = 64, y (0.5 / 2 + 1) / 2 x 256 = 160
    CHECK(Near((-1.0 / 2.0 + 1.0) / 2.0 * 256.0, 64.0, 1e-9) && Near((0.5 / 2.0 + 1.0) / 2.0 * 256.0, 160.0, 1e-9));
}

// ================================================================ Step 17
TRACE(step17)
{
    Descriptors::BindlessIndexAllocator slots{56u, 1u};      // 56 slots; one given back waits 1 frame
    std::vector<uint32_t> held;
    for (uint32_t i = 0u; i < 48u; ++i)
        held.push_back(*slots.Acquire());                    // frame 0: columns 0 to 5 hold slots 0 to 47
    CHECK(held.size() == 48u && held.front() == 0u && held.back() == 47u && slots.InUse() == 48u);
    slots.EndFrame();
    uint32_t givenBack = 0u;
    for (uint32_t i = 0u; i < 8u; ++i)
        givenBack += slots.Release(held[i]) ? 1u : 0u;       // frame 1: column 0 out, its 8 slots given back
    CHECK(givenBack == 8u);
    std::optional<uint32_t> next = slots.Acquire();          // 48: column 6's first lamp, a slot never used
    CHECK(next && *next == 48u);
    uint32_t waiting = slots.Pending();                      // 8: slots 0 to 7 wait until frame 1 ends
    CHECK(waiting == 8u);
}
TRACE(byhand_step17)
{
    // the whole schedule on 56 slots, frames 0 to 3: frame 2's column 7 takes slots 0 to 7; frame 3's column 0, 8 to 15
    auto run = [](uint32_t capacity, bool endFrame, uint32_t frames, uint32_t& failedLamp) {
        Descriptors::BindlessIndexAllocator slots{capacity, 1u};
        std::vector<uint32_t> slotOf(64u, ~0u);
        std::vector<std::vector<uint32_t>> takenBy(frames);
        failedLamp = ~0u;
        for (uint32_t k = 0u; k < frames; ++k)
        {
            std::vector<uint32_t> light, dark;
            if (k == 0u)
                for (uint32_t c = 0u; c < 6u; ++c) light.push_back(c);
            else
            {
                dark.push_back((k - 1u) % 8u);
                light.push_back((k + 5u) % 8u);
            }
            for (uint32_t c : dark)
                for (uint32_t f = c; f < 64u; f += 8u)
                {
                    if (!slots.Release(slotOf[f])) return takenBy;
                    slotOf[f] = ~0u;
                }
            for (uint32_t c : light)
                for (uint32_t f = c; f < 64u; f += 8u)
                {
                    const std::optional<uint32_t> s = slots.Acquire();
                    if (!s) { failedLamp = f; return takenBy; }
                    slotOf[f] = *s;
                    takenBy[k].push_back(*s);
                }
            if (endFrame)
                slots.EndFrame();
        }
        return takenBy;
    };
    uint32_t failed = 0u;
    const auto taken = run(56u, true, 4u, failed);
    CHECK(failed == ~0u);
    CHECK(taken[1].front() == 48u && taken[1].back() == 55u);
    std::vector<uint32_t> t2 = taken[2], t3 = taken[3];
    std::sort(t2.begin(), t2.end());
    std::sort(t3.begin(), t3.end());
    CHECK(t2.front() == 0u && t2.back() == 7u && t3.front() == 8u && t3.back() == 15u);
    // the list taken as slots 0 to 47 (b08): on the last frame, 3, column 2 is put out, and slots 16 to 23 are column 2's
    // (frame 0 lit columns 0 to 5 in order); column 6 holds 48 to 55, none of them below 48
    CHECK((3u - 1u) % 8u == 2u && (1u + 5u) % 8u == 6u);
    CHECK(taken[0].size() == 48u && taken[0][16] == 16u && taken[0][23] == 23u);
    CHECK(taken[1].size() == 8u && std::count_if(taken[1].begin(), taken[1].end(), [](uint32_t s) { return s >= 48u && s <= 55u; }) == 8);
    // a table of 48 (b11): frame 1 finds no slot for lamp 6
    (void)run(48u, true, 4u, failed);
    CHECK(failed == 6u);
    // no EndFrame (b10): frame 1 takes 48 to 55, frame 2 finds no slot for lamp 7
    (void)run(56u, false, 4u, failed);
    CHECK(failed == 7u);
    // the sizes: Lamp 8 floats, LightList 64 uints and 64 floats
    CHECK(8u * 4u == 32u && 64u * 4u + 64u * 4u == 512u);
    // the last frame's list: columns 3 to 7 and 0 lit, 48 lamps, total weight 8.25
    const std::vector<uint32_t> lit = LitAfter(3u);
    float total = 0.f;
    for (uint32_t f : lit) total += Lamp(f).weight;
    CHECK(lit.size() == 48u && Near(total, 8.25, 0.001));
    // lamp 45: (0.75, 0.55, 0.75), light (120, 90, 54), weight 0.938; lamp 44, a dim one: 0.086
    CHECK(Near3(Lamp(45u).centre, 0.75, 0.55, 0.75, 1e-6) && Near3(Lamp(45u).light, 120.0, 90.0, 54.0, 1e-4));
    CHECK(Near(Lamp(45u).weight, 0.938, 0.0005) && Near(Lamp(44u).weight, 0.086, 0.0005));
}

// ================================================================ Step 18
TRACE(step18)
{
    uint32_t count = 48u;                                                  // lamps in the list
    float u = 0.7f;                                                        // the sample's first number
    uint32_t entry = std::min(uint32_t(u * float(count)), count - 1u);     // 33: lamp 45, in the last frame's list
    CHECK(entry == 33u && LitAfter(3u)[entry] == 45u);
    float chance = 1.f / float(count);                                     // 0.0208: 1 in 48
    CHECK(Near(chance, 0.0208, 0.00005));
    glm::vec3 p{0.3203125f, 0.f, 1.0078125f};                              // pixel (148, 192)'s point of the floor
    CHECK(Near(((148.f + 0.5f) / 256.f * 2.f - 1.f) * 2.f, p.x, 1e-7) && Near(((192.f + 0.5f) / 256.f * 2.f - 1.f) * 2.f, p.z, 1e-7));
    glm::vec3 onLamp{0.75f, 0.55f, 0.75f};                                 // lamp 45's centre: from the numbers 0.5 and 0.5
    CHECK(onLamp == Lamp(45u).centre);
    glm::vec3 toLamp = onLamp - p;                                         // (0.430, 0.55, -0.258)
    CHECK(Near3(toLamp, 0.430, 0.55, -0.258));
    float d2 = glm::dot(toLamp, toLamp);                                   // 0.5536
    CHECK(Near(d2, 0.5536, 0.00005));
    float cosBoth = toLamp.y / std::sqrt(d2);                              // 0.739: the floor's cosine and the lamp's, alike here
    CHECK(Near(cosBoth, 0.739, 0.0005));
    glm::vec3 sample = 0.6f / kPi * glm::vec3{120.f, 90.f, 54.f} * cosBoth * cosBoth * 0.01f / d2;  // (0.226, 0.170, 0.102)
    CHECK(Near3(sample, 0.226, 0.170, 0.102));
    glm::vec3 counted = sample / chance;                                   // (10.86, 8.14, 4.89): 48 times over
    CHECK(Near3(counted, 10.86, 8.14, 4.89, 0.006));
}
TRACE(byhand_step18)
{
    // u just under 1: entry 47, the last; min() keeps u x count from reaching count
    const float top = 0.99999994f;
    CHECK(top == 1.f - 1.f / 16777216.f && top * 48.f == 47.9999962f && uint32_t(top * 48.f) == 47u);
    CHECK(std::min(uint32_t(top * 48.f), 47u) == 47u && std::min(48u, 47u) == 47u);
    // the chance left out (b04): every sample 48 times too small, 1/48 of 0.52 is 0.011
    CHECK(Near(0.5215 / 48.0, 0.0109, 0.0001));
    // the area left out (b05): 100 times too large, 1 / 0.01
    CHECK(Near(1.f / (4.f * 0.05f * 0.05f), 100.0, 1e-3));
}

// ================================================================ Step 19
TRACE(step19)
{
    float weight[4] = {1.f, 2.f, 6.f, 1.f};    // four lamps' weights, total 10
    float cdf[4] = {0.1f, 0.3f, 0.9f, 1.f};    // their running total over the total
    float u = 0.35f;                           // the sample's first number
    uint32_t lo = 0u, hi = 3u;                 // the whole list
    while (lo < hi)
    {
        uint32_t mid = (lo + hi) / 2u;         // 1, then 2
        CHECK(mid == 1u || mid == 2u);
        if (u < cdf[mid])
            hi = mid;                          // 0.35 < 0.9: hi 2
        else
            lo = mid + 1u;                     // 0.35 >= 0.3: lo 2
    }
    CHECK(lo == 2u && hi == 2u);
    float chance = weight[lo] / 10.f;          // 0.6: the third lamp, its weight over the total
    CHECK(Near(chance, 0.6, 1e-6));
}
TRACE(byhand_step19)
{
    // the last frame's list, normalised; lamp 45 is entry 33, its step from 0.6094 to 0.7231
    const std::vector<uint32_t> lit = LitAfter(3u);
    std::vector<float> cdf;
    float total = 0.f;
    for (uint32_t f : lit) { total += Lamp(f).weight; cdf.push_back(total); }
    for (float& c : cdf) c /= total;
    CHECK(lit[33] == 45u && Near(cdf[32], 0.6094, 0.0001) && Near(cdf[33], 0.7231, 0.0001) && cdf.back() == 1.f);
    auto search = [&](float u, int& steps) {
        uint32_t lo = 0u, hi = uint32_t(cdf.size()) - 1u;
        steps = 0;
        while (lo < hi)
        {
            const uint32_t mid = (lo + hi) / 2u;
            ++steps;
            if (u < cdf[mid]) hi = mid; else lo = mid + 1u;
        }
        return lo;
    };
    int steps = 0, most = 0;
    // u = 0.7 by power: entry 33 again, lamp 45
    CHECK(search(0.7f, steps) == 33u);
    for (int i = 0; i < 1000; ++i) { (void)search(float(i) / 1000.f, steps); most = std::max(most, steps); }
    CHECK(most == 6);
    // lamp 45's chance by power: 0.938 / 8.25 = 0.1137; the step's width
    CHECK(Near(Lamp(45u).weight / total, 0.1137, 0.0001) && Near(cdf[33] - cdf[32], 0.1137, 0.0001));
    // Step 18's sample from lamp 45, divided by that chance: red 1.99
    CHECK(Near(0.22621 / (Lamp(45u).weight / total), 1.99, 0.005));
    // lamp 44, a dim one: chance 0.0105 by power, about half of 1/48
    CHECK(Near(Lamp(44u).weight / total, 0.0105, 0.0001));
    // the totals not divided (b03): 0.094, 0.791, 0.877, 0.971, 1.031: every u below 1 falls in the first five entries,
    // fixtures 0, 3, 4, 5 and 6 of row 0
    float raw = 0.f;
    std::vector<float> rawCdf;
    for (uint32_t f : lit) { raw += Lamp(f).weight; rawCdf.push_back(raw); }
    CHECK(rawCdf[3] < 1.f && rawCdf[4] > 1.f && lit[0] == 0u && lit[1] == 3u && lit[4] == 6u);
    CHECK(Near(raw, 8.25, 0.001));
    // the small list: u = 0.95 finds entry 3, the last; u = 0.05 entry 0
    const float small[4] = {0.1f, 0.3f, 0.9f, 1.f};
    auto searchSmall = [&](float u) {
        uint32_t lo = 0u, hi = 3u;
        while (lo < hi) { const uint32_t mid = (lo + hi) / 2u; if (u < small[mid]) hi = mid; else lo = mid + 1u; }
        return lo;
    };
    CHECK(searchSmall(0.95f) == 3u && searchSmall(0.05f) == 0u && searchSmall(0.3f) == 2u);
}
