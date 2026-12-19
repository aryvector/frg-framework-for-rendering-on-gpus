// Lesson 152's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 152 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Pipelines::DispatchFor,
// PathTracing::PlanDenoiser and DepthWeight, Common::Perspective and LookAt) and glm, and work the apps' arithmetic as
// the READMEs and the answer's shaders give it, in C++ on floats. What the apps do with each mistake is measured by
// renders/appvariants.py, not here: the byhand_ traces check the arithmetic of the By-hand answers, Part 1's worked
// numbers and the @question answers.
#include <Common/Maths.hpp>
#include <PathTracing/Denoiser.hpp>
#include <Pipelines/Compute.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }

// The camera's ray through a pixel's centre, as trace.comp and scene.comp make it: ndc, the far point through the
// inverse, the direction from the eye.
static glm::vec3 RayThrough(const glm::mat4& viewProjection, glm::vec3 eye, glm::vec2 pixel, float size)
{
    const glm::vec2 ndc = (pixel + 0.5f) / size * 2.f - 1.f;
    const glm::vec4 far = glm::inverse(viewProjection) * glm::vec4(ndc, 1.f, 1.f);
    return glm::normalize(glm::vec3(far) / far.w - eye);
}
// Where a ray meets a ball first, or -1.
static float HitBall(glm::vec3 o, glm::vec3 d, glm::vec3 c, float r)
{
    const glm::vec3 oc = o - c;
    const float b = glm::dot(oc, d), h = b * b - (glm::dot(oc, oc) - r * r);
    if (h < 0.f) return -1.f;
    const float t = -b - std::sqrt(h);
    return t > 0.f ? t : -1.f;
}
static glm::mat4 CameraA(int frame)   // App A's camera at a frame, as Denoised.cpp makes it
{
    const float a = glm::radians(static_cast<float>(frame) * 2.f);
    const glm::vec3 eye{5.5f * std::sin(a), 2.8f, 5.5f * std::cos(a)};
    return Common::Perspective(glm::radians(50.f), 1.f, 0.1f, 100.f) * Common::LookAt(eye, {0.f, 0.5f, 0.f});
}
static glm::vec3 EyeA(int frame)
{
    const float a = glm::radians(static_cast<float>(frame) * 2.f);
    return {5.5f * std::sin(a), 2.8f, 5.5f * std::cos(a)};
}
static const glm::mat4 kViewB = Common::Perspective(glm::radians(45.f), 1.f, 0.1f, 100.f) *
                                Common::LookAt({0.f, 4.2f, 3.6f}, {0.f, 0.f, 0.2f});
static const glm::vec3 kEyeB{0.f, 4.2f, 3.6f};

// Part 1, Step 1: the weights of 8 frames' estimates with alpha max(1 / (n + 1), 0.2).
TRACE(byhand_step1)
{
    float weight[8] = {1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
    for (int f = 1; f < 8; ++f)
    {
        const float alpha = std::max(1.f / static_cast<float>(f + 1), 0.2f);
        for (int k = 0; k < f; ++k) weight[k] *= 1.f - alpha;
        weight[f] = alpha;
    }
    CHECK(Near(weight[0], 0.1024, 0.00005) && Near(weight[4], 0.1024, 0.00005));
    CHECK(Near(weight[5], 0.128, 0.00001) && Near(weight[6], 0.16, 0.00001) && Near(weight[7], 0.2, 0.00001));
    float squares = 0.f;
    for (float w : weight) squares += w * w;
    CHECK(Near(squares, 0.1344, 0.00005) && Near(1.0 / squares, 7.4, 0.05) && Near(1.0 / 8.0, 0.125, 0.0));
    CHECK(Near(0.120 * std::sqrt(squares), 0.0440, 0.00005));
}

// Part 1, Step 3: the brightness weights the page works from make.out's numbers.
TRACE(byhand_step3)
{
    CHECK(Near(std::exp(-0.05 / 0.546), 0.91, 0.005));
    CHECK(Near(0.1584 / 0.1459, 1.086, 0.0005));   // 8.6% too bright
}

TRACE(step8)
{
    VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                           // the stand-in until Step 9 draws
    CHECK(grey.float32[0] == 0.1f && grey.float32[1] == 0.1f && grey.float32[2] == 0.1f && grey.float32[3] == 1.f);
    VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
    CHECK(whole.baseMipLevel == 0u && whole.levelCount == 1u && whole.baseArrayLayer == 0u && whole.layerCount == 1u);
    float step = 2.0f;                                                         // --step: degrees round, each frame
    CHECK(step == 2.0f);
    uint32_t seed = 152u;                                                      // --seed: mixed into every pixel's numbers
    CHECK(seed == 152u);
    long stored = std::lround(0.1f * 255.f);                                   // 26: a check reads the grey as 26 / 255, 0.1020
    CHECK(stored == 26 && Near(stored / 255.0, 0.1020, 0.00005));
}

TRACE(step9)
{
    uint32_t cameraBytes = 3u * 64u + 16u + 4u * 4u;      // 224: three mat4, the eye's vec4, four uint, in std140
    CHECK(cameraBytes == 224u);
    uint32_t frameOffset = 3u * 64u + 16u;                // 208: where the uint `frame` starts in the block
    CHECK(frameOffset == 208u);
    float angle = glm::radians(11.f * 2.f);               // frame 11, the 12th, the one the checks read: 22 degrees round
    CHECK(Near(angle, 22.0 * 3.14159265358979 / 180.0, 1e-6));
    glm::vec3 eye{5.5f * std::sin(angle), 2.8f, 5.5f * std::cos(angle)};   // (2.060, 2.8, 5.100)
    CHECK(Near(eye.x, 2.060, 0.0005) && eye.y == 2.8f && Near(eye.z, 5.100, 0.0005) && Near(glm::length(glm::vec2(eye.x, eye.z)), 5.5, 1e-5));
    CHECK(eye == EyeA(11));
    Pipelines::DispatchSize groups = Pipelines::DispatchFor({256u, 256u, 1u}, {8u, 8u, 1u});   // 32 x 32 x 1: one panel
    CHECK(groups.x == 32u && groups.y == 32u && groups.z == 1u);
}

TRACE(byhand_step9)
{
    const Pipelines::DispatchSize groups = Pipelines::DispatchFor({256u, 256u, 1u}, {8u, 8u, 1u});
    const uint32_t invocations = groups.x * groups.y * 64u;
    CHECK(invocations == 65536u && invocations * 5u == 327680u && 1280u * 256u == 327680u);
    CHECK(3u * 64u + 16u + 4u == 212u);   // frame one uint later: the seed's place
    const uint32_t shaderFrame = 3u * 64u + 16u, appFrame = shaderFrame + 4u;   // the shader's frame, seed, hasHistory: 208, 212, 216
    CHECK(shaderFrame == 208u && appFrame == 212u && appFrame + 4u == 216u && appFrame + 8u == 220u);   // app's seed 216, hasHistory 220
}

TRACE(step10)
{
    float x0 = 0.40f, x1 = 0.10f, x2 = 0.25f;               // one pixel's samples in frames 0, 1 and 2, all grey: b = x
    CHECK(Near(0.2126 + 0.7152 + 0.0722, 1.0, 1e-12));
    float mean = x0, m2 = x0 * x0;                         // frame 0, n = 0: from the sample; the length becomes 1
    CHECK(mean == 0.40f && Near(m2, 0.16, 1e-6));
    float alpha1 = std::max(1.f / (1 + 1), 0.2f);          // frame 1, n = 1: 0.5
    CHECK(alpha1 == 0.5f);
    mean = mean + alpha1 * (x1 - mean);                    // 0.25: the plain mean of 0.40 and 0.10
    CHECK(Near(mean, 0.25, 1e-6));
    m2 = m2 + alpha1 * (x1 * x1 - m2);                     // 0.085: the plain mean of 0.16 and 0.01
    CHECK(Near(m2, 0.085, 1e-6));
    float alpha2 = std::max(1.f / (2 + 1), 0.2f);          // frame 2, n = 2: 0.333
    CHECK(Near(alpha2, 0.333, 0.0005));
    mean = mean + alpha2 * (x2 - mean);                    // 0.25: the mean of all three
    CHECK(Near(mean, 0.25, 1e-6) && Near(mean, (0.40 + 0.10 + 0.25) / 3.0, 1e-6));
    m2 = m2 + alpha2 * (x2 * x2 - m2);                     // 0.0775: the mean of their squares
    CHECK(Near(m2, 0.0775, 1e-6) && Near(m2, (0.16 + 0.01 + 0.0625) / 3.0, 1e-6));
    float variance = m2 - mean * mean;                     // 0.015: how far one sample strays, squared
    CHECK(Near(variance, 0.015, 1e-6));
    CHECK(std::max(1.f / (4 + 1), 0.2f) == 0.2f && std::max(1.f / (5 + 1), 0.2f) == 0.2f && std::max(1.f / (3 + 1), 0.2f) == 0.25f);
}

TRACE(step10_plan)
{
    PathTracing::DenoiserPlan plan = PathTracing::PlanDenoiser({256u, 256u}, 5u);   // one panel, five passes
    CHECK(plan.iterations == 5u);
    uint32_t lastGap = plan.stepWidths[plan.iterations - 1u];                        // 16: the gaps are 1, 2, 4, 8, 16
    CHECK(lastGap == 16u && plan.stepWidths[0] == 1u && plan.stepWidths[1] == 2u && plan.stepWidths[2] == 4u && plan.stepWidths[3] == 8u);
    uint64_t perPixel = plan.totalBytes / (256u * 256u);                             // 42 bytes: 2752512 in all
    CHECK(perPixel == 42u && plan.totalBytes == 2752512u && plan.totalBytes % (256u * 256u) == 0u);
}

TRACE(byhand_question_step10)
{
    CHECK(Near(std::max(1.f / (2 + 1), 0.2f), 0.333, 0.0005));
    const float alpha = std::max(1.f / (9 + 1), 0.2f);
    CHECK(alpha == 0.2f && Near(0.30f + alpha * (0.80f - 0.30f), 0.40, 1e-6) && Near((9 * 0.30 + 0.80) / 10.0, 0.35, 1e-9));
    CHECK(Near(0.10 - 0.30 * 0.30, 0.01, 1e-9));
    uint32_t length = 0u;
    for (int frame = 0; frame <= 3; ++frame) length = length + 1u;   // each frame reads n and stores n + 1
    CHECK(length == 4u);
    CHECK(65535u == (1u << 16) - 1u);
}

TRACE(step11)
{
    glm::mat4 projection = Common::Perspective(glm::radians(50.f), 1.f, 0.1f, 100.f);
    glm::mat4 previous = projection * Common::LookAt({0.f, 2.8f, 5.5f}, {0.f, 0.5f, 0.f});   // frame 0's camera
    CHECK(previous == CameraA(0));
    glm::vec4 last = previous * glm::vec4{0.f, 0.f, 2.f, 1.f};          // the point (0, 0, 2) in frame 0's clip space
    CHECK(Near(last.w, 4.3093, 0.00005));
    glm::vec2 at = (glm::vec2(last) / last.w * 0.5f + 0.5f) * 256.f;    // (128.0, 206.5)
    CHECK(Near(at.x, 128.0, 0.05) && Near(at.y, 206.5, 0.05));
    glm::ivec2 from{glm::floor(at)};                                    // (128, 206): last frame's pixel
    CHECK(from == glm::ivec2(128, 206));
    float stored = 4.3101f;                                             // the depth frame 0 stored at (128, 206)
    { //~
        const glm::vec3 d = RayThrough(CameraA(0), EyeA(0), glm::vec2(from), 256.f); //~
        const glm::vec3 p = EyeA(0) + (-EyeA(0).y / d.y) * d; //~
        CHECK(Near((CameraA(0) * glm::vec4(p, 1.f)).w, 4.31006, 0.0001) && Near(4.31006, stored, 0.00005)); //~
        CHECK(Near(p.x, 0.008, 0.0005) && Near(p.z, 1.999, 0.0005)); //~
        const bool missed = HitBall(EyeA(0), d, {-1.1f, 0.7f, 0.2f}, 0.7f) < 0.f && HitBall(EyeA(0), d, {0.9f, 0.5f, -0.7f}, 0.5f) < 0.f; //~
        CHECK(missed && HitBall(EyeA(0), d, {0.7f, 0.35f, 1.2f}, 0.35f) < 0.f); //~
    } //~
    bool same = std::abs(stored - last.w) <= 0.01f * last.w;            // true: last.w is 4.3093, 0.0008 away
    CHECK(same && Near(std::abs(stored - last.w), 0.0008, 0.00005) && Near(0.01 * last.w, 0.0431, 0.00005));
}

TRACE(byhand_step11)
{
    // The point (0, 0, 2) as frame 1 sees it: pixel (123, 206), 5 pixels from frame 0's.
    const glm::vec4 now = CameraA(1) * glm::vec4{0.f, 0.f, 2.f, 1.f};
    const glm::ivec2 here{glm::floor((glm::vec2(now) / now.w * 0.5f + 0.5f) * 256.f)};
    CHECK(here == glm::ivec2(123, 206));
    const glm::vec3 d = RayThrough(CameraA(1), EyeA(1), glm::vec2(here), 256.f);
    CHECK(HitBall(EyeA(1), d, {0.7f, 0.35f, 1.2f}, 0.35f) < 0.f && HitBall(EyeA(1), d, {-1.1f, 0.7f, 0.2f}, 0.7f) < 0.f);
    CHECK(glm::floor(glm::vec2(128.4f, -0.3f)) == glm::vec2(128.f, -1.f));
}

TRACE(step12)
{
    float k[5] = {1.f / 16, 1.f / 4, 3.f / 8, 1.f / 4, 1.f / 16};   // Lesson 151's B3-spline, for dx or dy from -2 to 2
    CHECK(Near(k[0] + k[1] + k[2] + k[3] + k[4], 1.0, 1e-7) && Near(k[2], PathTracing::ATrousWeight(0, 0) / k[2], 1e-6));
    float centre = k[2] * k[2];                                    // 0.1406: the tap on the pixel itself
    CHECK(Near(centre, 0.1406, 0.00005) && Near(centre, PathTracing::ATrousWeight(0, 0), 1e-7));
    float corner = k[0] * k[0];                                    // 0.0039: two gaps away across and down
    CHECK(Near(corner, 0.0039, 0.00005) && Near(corner, PathTracing::ATrousWeight(2, 2), 1e-7));
    float depth = PathTracing::DepthWeight(5.0f, 5.06f, 0.02f, 2.f * 4.f, 1.f);   // 0.687: 0.06 deeper, 2 taps of gap 4
    CHECK(Near(depth, 0.687, 0.0005) && Near(depth, std::exp(-0.375), 0.0001));
    float normal = std::pow(0.99f, 128.f);                         // 0.276: normals 8.1 degrees apart
    CHECK(Near(normal, 0.276, 0.0005) && Near(std::acos(0.99) * 180.0 / 3.14159265358979, 8.1, 0.05));
    int reach = 2 * (1 + 2 + 4 + 8 + 16);                          // 62: five passes reach 62 pixels each way, 125 across
    CHECK(reach == 62 && 2 * reach + 1 == 125);
}

TRACE(byhand_step12)
{
    // The gradient across: the smaller of the two sides' changes.
    CHECK(std::min(std::abs(5.02f - 5.0f), std::abs(4.1f - 5.0f)) < 0.0201f);
    CHECK(Near(0.06 / (8.0 * 0.02), 0.375, 1e-9));
    CHECK(2 * 5 == 10);                     // taps 1 apart, five passes
    CHECK(4 % 2 == 0 && 3 % 2 == 1);        // pass 4 reads ping and writes pong: five passes end in pong; pass 3 reads pong
}

TRACE(step13)
{
    float bP = 0.30f, bQ = 0.45f;                            // this pixel's brightness, and a tap's, 0.15 brighter
    CHECK(Near(bQ - bP, 0.15, 1e-6));
    float variance = 0.0025f;                                // this pixel's: its samples stray by about 0.05
    CHECK(Near(std::sqrt(variance), 0.05, 1e-6));
    float explained = 4.f * std::sqrt(variance) + 1e-4f;     // 0.2001: the difference its noise explains
    CHECK(Near(explained, 0.2001, 1e-6));
    float weight = std::exp(-std::abs(bP - bQ) / explained); // 0.473: the tap counts about half
    CHECK(Near(weight, 0.473, 0.0005));
}

TRACE(step13_carried)
{
    float w[4] = {0.4f, 0.3f, 0.2f, 0.1f};                   // four taps' weights; each tap's variance is 0.01
    float sum = w[0] + w[1] + w[2] + w[3];                   // 1
    CHECK(Near(sum, 1.0, 1e-6));
    float squares = w[0] * w[0] + w[1] * w[1] + w[2] * w[2] + w[3] * w[3];   // 0.30
    CHECK(Near(squares, 0.30, 1e-6));
    float carried = squares * 0.01f / (sum * sum);           // 0.003: the mean is less noisy than one tap's 0.01
    CHECK(Near(carried, 0.003, 1e-7) && carried < 0.01f);
}

TRACE(byhand_question_step13)
{
    CHECK(Near(std::max(0.0925 - 0.30 * 0.30, 0.0), 0.0025, 1e-9));
    CHECK(Near(std::exp(-0.15 / (4.0 * 0.05 + 1e-4)), 0.473, 0.0005) && Near(-0.15 / (4.0 * 0.05 + 1e-4), -0.7496, 0.00005));
    CHECK(Near(std::exp(-0.2 / (4.0 * 1.0 + 1e-4)), 0.951, 0.0005));
    CHECK(Near((0.6 * 0.6 + 0.2 * 0.2) * 0.01 / ((0.6 + 0.2) * (0.6 + 0.2)), 0.00625, 1e-9));
    const double notRoot = std::exp(-0.15 / (4.0 * 0.0025 + 1e-4));
    CHECK(notRoot < 0.0005 && Near(notRoot, 3.5e-7, 0.05e-7) && Near(4.0 * 0.0025 + 1e-4, 0.0101, 1e-12));
}

TRACE(step15)
{
    glm::vec3 d{0.0016f, -0.7783f, -0.6279f};               // the ray through pixel (128, 128), worked as App A's
    { //~
        const glm::vec3 real = RayThrough(kViewB, kEyeB, {128.f, 128.f}, 256.f); //~
        CHECK(Near(real.x, d.x, 0.00005) && Near(real.y, d.y, 0.00005) && Near(real.z, d.z, 0.00005)); //~
    } //~
    float t = -4.2f / d.y;                                  // 5.396: from the eye's height, 4.2, down to y = 0
    CHECK(Near(t, 5.396, 0.0005));
    glm::vec3 p = glm::vec3{0.f, 4.2f, 3.6f} + t * d;       // (0.009, 0, 0.212): the floor, no ball nearer
    CHECK(Near(p.x, 0.009, 0.0005) && Near(p.y, 0.0, 1e-5) && Near(p.z, 0.212, 0.0005));
    CHECK(HitBall(kEyeB, d, {-0.5f, 0.6f, 0.1f}, 0.6f) < 0.f && HitBall(kEyeB, d, {0.9f, 0.45f, 0.9f}, 0.45f) < 0.f);
    float alpha = 1.f / (7 + 1);                            // 0.125: frame 7, the last, counts an eighth
    CHECK(alpha == 0.125f);
    uint32_t frameOffset = 2u * 64u + 16u + 4u * 16u;       // 208: where each frame writes its index in the block
    CHECK(frameOffset == 208u && frameOffset + 4u * 4u == 224u);
}

TRACE(byhand_step15)
{
    // The gradient at pixel (128, 128): the w where the next pixel's ray, across and down, meets the floor's plane.
    auto floorW = [](glm::vec2 pixel) {
        const glm::vec3 d = RayThrough(kViewB, kEyeB, pixel, 256.f);
        const glm::vec3 p = kEyeB + (-kEyeB.y / d.y) * d;
        return (kViewB * glm::vec4(p, 1.f)).w;
    };
    const float w = floorW({128.f, 128.f});
    const float gradient = std::max(std::abs(floorW({129.f, 128.f}) - w), std::abs(floorW({128.f, 129.f}) - w));
    CHECK(Near(gradient, 0.0141, 0.00005));
    CHECK(1.f / (0 + 1) == 1.f);
    const glm::vec3 d = RayThrough(kViewB, kEyeB, {80.f, 175.f}, 256.f);
    const glm::vec3 p = kEyeB + (-kEyeB.y / d.y) * d;
    CHECK(Near(p.x, -0.739, 0.0005) && Near(p.z, 1.150, 0.0005) && Near((kViewB * glm::vec4(p, 1.f)).w, 4.806, 0.0005));
    CHECK(HitBall(kEyeB, d, {-0.5f, 0.6f, 0.1f}, 0.6f) < 0.f && HitBall(kEyeB, d, {0.9f, 0.45f, 0.9f}, 0.45f) < 0.f);
}

TRACE(step16)
{
    int gap = 4;                                            // the third pass
    CHECK(gap == (1 << 2));
    glm::ivec2 group{5, 0};                                 // a workgroup in the top row of the dispatch
    glm::ivec2 lattice = group % gap;                       // (1, 0): columns 1, 5, 9, ...: one more than a multiple of 4
    CHECK(lattice == glm::ivec2(1, 0));
    glm::ivec2 block = group / gap;                         // (1, 0): the second block of 8 on that lattice
    CHECK(block == glm::ivec2(1, 0));
    glm::ivec2 first = lattice + gap * (block * 8 - 2);     // (25, -8): the tile's point (0, 0), 2 gaps before the block
    CHECK(first == glm::ivec2(25, -8));
    glm::ivec2 pixel = lattice + gap * (block * 8);         // (33, 0): invocation (0, 0)'s pixel, the tile's point (2, 2)
    CHECK(pixel == glm::ivec2(33, 0) && pixel == first + gap * glm::ivec2(2, 2));
}

TRACE(byhand_question_step16)
{
    CHECK(8 * 16 == 128 && 256 % 128 == 0);
    CHECK(1 + 4 * (8 + 7) == 61);
    int loads20 = 0, all = 0;
    for (int k = 0; k < 64; ++k)
        for (int j = k; j < 144; j += 64)
        {
            ++all;
            if (k == 20) ++loads20;
        }
    CHECK(loads20 == 2 && all == 144 && 16 * 3 + 48 * 2 == 144);
    const glm::ivec2 lattice = glm::ivec2{1, 0} % 2, block = glm::ivec2{1, 0} / 2;
    CHECK((lattice + 2 * (block * 8 - 2)).x == -3);
    CHECK(144 * (16 + 16) == 4608 && 144 * (16 + 16 + 4) == 5184);
    // The panel stays 32 x 32 groups at every gap: g lattices of 32 / g blocks each way.
    for (int g : {1, 2, 4, 8, 16})
        CHECK(g * (32 / g) == 32);
}

TRACE(step17)
{
    float k[5] = {1.f / 16, 1.f / 4, 3.f / 8, 1.f / 4, 1.f / 16};   // the B3-spline
    float stays = k[2] * k[2];                                     // 0.1406: what the spark's own pixel keeps
    CHECK(Near(stays, 0.1406, 0.00005));
    float right = k[1] * k[2];                                     // 0.0938: the pixel one gap to its right, from its tap dx = -1
    CHECK(Near(right, 0.0938, 0.00005));
    float heat = std::clamp(1.f + std::log10(0.001f) / 4.f, 0.f, 1.f);   // 0.25: a thousandth is a quarter lit
    CHECK(Near(heat, 0.25, 1e-6));
}

TRACE(byhand_question_step17)
{
    const float k[5] = {1.f / 16, 1.f / 4, 3.f / 8, 1.f / 4, 1.f / 16};
    CHECK(Near(k[0] * k[0], 0.0039, 0.00005));
    float shares = 0.f;   // every pixel within 2 gaps of the spark: its tap on the spark, over its weights' sum, 1
    for (int dy = -2; dy <= 2; ++dy)
        for (int dx = -2; dx <= 2; ++dx) shares += k[dx + 2] * k[dy + 2];
    CHECK(Near(shares, 1.0, 1e-6));
    const float h = std::clamp(1.f + std::log10(0.01f) / 4.f, 0.f, 1.f);
    CHECK(Near(h, 0.5, 1e-6) && Near(h * h, 0.25, 1e-6) && Near(std::min(1.6f * h, 1.f), 0.8, 1e-6) && Near(0.6f * h * h * h, 0.075, 1e-6));
    CHECK(Near(std::log(0.001), -6.91, 0.005) && 1.0 + std::log(0.001) / 4.0 < 0.0 && Near(std::log(10.0), 2.303, 0.0005));
}

TRACE(step18)
{
    glm::ivec2 local{3, 5};                                 // an invocation of the group
    int centre = (local.y + 2) * 12 + local.x + 2;          // 89: its own point in the tile
    CHECK(centre == 89 && centre % 12 == 5 && centre / 12 == 7);
    int left = centre - 1, up = centre - 12;                // 88 and 77: its taps one gap left and one gap up
    CHECK(left == 88 && up == 77);
}

TRACE(step19)
{
    float spread = 1.f + 4.f + 16.f + 64.f + 256.f;         // 341: the five passes' variances along x, gap^2 each
    CHECK(spread == 341.f);
    float radius = 2.f * std::sqrt(spread);                 // 36.93 pixels: two standard deviations
    CHECK(Near(radius, 36.93, 0.005) && Near(std::sqrt(spread), 18.5, 0.05));
    uint32_t vertices = 64u * 6u;                           // 384: 64 segments of two triangles
    CHECK(vertices == 384u);
    int v = 7;                                              // one vertex of the draw
    int segment = v / 6, corner = v % 6;                    // segment 1, corner 1: the inner edge, at the segment's far end
    CHECK(segment == 1 && corner == 1);
    { //~
        const int along = (corner == 1 || corner == 2 || corner == 4) ? 1 : 0;   // ring.vert's choice //~
        const int outer = (corner == 2 || corner == 4 || corner == 5) ? 1 : 0; //~
        CHECK(along == 1 && outer == 0); //~
    } //~
    glm::vec2 centre = glm::vec2{44.f, 44.f} + glm::vec2{512.f, 0.f} + 0.5f;   // (556.5, 44.5): spark 0's ring, panel 3
    CHECK(centre == glm::vec2(556.5f, 44.5f));
}

TRACE(byhand_step19)
{
    // One pass's B3-spline: its variance along x, in gaps squared.
    const double k[5] = {1.0 / 16, 1.0 / 4, 3.0 / 8, 1.0 / 4, 1.0 / 16};
    double variance = 0.0;
    for (int dx = -2; dx <= 2; ++dx) variance += k[dx + 2] * dx * dx;
    CHECK(Near(variance, 1.0, 1e-12) && Near(2.0 * (0.25 * 1.0 + 1.0 / 16 * 4.0), 1.0, 1e-12));
    const int v = 11, corner = v % 6;
    const int along = (corner == 1 || corner == 2 || corner == 4) ? 1 : 0;
    const int outer = (corner == 2 || corner == 4 || corner == 5) ? 1 : 0;
    CHECK(v / 6 == 1 && corner == 5 && along == 0 && outer == 1);
}
