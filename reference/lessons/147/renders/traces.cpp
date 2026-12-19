// Lesson 147's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 147 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (FrameGraph::ResolveExtent,
// RequiredUsage, Pipelines::DispatchFor, PathTracing::NextAccumulationFrame, Common::Perspective and LookAt) and glm,
// and work the shaders' arithmetic on the CPU as the READMEs and the answer's shaders give it: App A's camera, scene,
// motion vectors and classes (scene.comp, reproject.comp), App B's random numbers, sample, depth and averages
// (accumulate.comp). What the apps do with each mistake is measured by renders/appvariants.py, not here. The byhand_
// traces check the By-hand answers' and the @question blocks' arithmetic, and the CPU's classes of App A's third frame
// against the GPU's counts in renders/counts.out.
#include <Common/Maths.hpp>
#include <FrameGraph/RenderTargets.hpp>
#include <PathTracing/Accumulation.hpp>
#include <Pipelines/Compute.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static bool Near2(glm::vec2 v, double x, double y, double tol = 0.0006) { return Near(v.x, x, tol) && Near(v.y, y, tol); }
static bool Near3(glm::vec3 v, double x, double y, double z, double tol = 0.0006)
{
    return Near(v.x, x, tol) && Near(v.y, y, tol) && Near(v.z, z, tol);
}
static long Byte(float of1) { return std::lrint(std::nearbyint(std::clamp(of1, 0.f, 1.f) * 255.0f)); }

// ================================================================ the READMEs' scene and camera, as the shaders have it
static const glm::vec3 kStart{-1.2f, 1.7f, 4.2f}, kSlide{1.0f, 0.25f, 0.0f}, kLookAt{0.0f, 0.5f, 0.0f};
static const glm::vec3 kSun = glm::normalize(glm::vec3(0.4f, 0.8f, 0.45f));
static const float kWallZ = -3.0f;
static const glm::vec4 kBalls[3] = {{-0.6f, 0.5f, 1.2f, 0.5f}, {0.8f, 0.6f, -0.4f, 0.6f}, {-0.9f, 0.45f, -1.8f, 0.45f}};
static const glm::vec3 kBallColours[3] = {{0.85f, 0.2f, 0.15f}, {0.25f, 0.75f, 0.3f}, {0.9f, 0.7f, 0.2f}};
static const glm::vec3 kFloor{0.8f, 0.77f, 0.7f};   // App B's plain floor

static glm::vec3 Eye(int frame, float step) { return kStart + float(frame) * step * kSlide; }
static glm::mat4 ViewProjection(int frame, float step)   // Hindsight.cpp's and Ghosts.cpp's matrix, aspect 1
{
    return Common::Perspective(glm::radians(50.0f), 1.0f, 0.1f, 100.0f) * Common::LookAt(Eye(frame, step), kLookAt);
}
static float HitBall(glm::vec3 o, glm::vec3 d, int i)   // scene.comp's HitBall
{
    const glm::vec3 oc = o - glm::vec3(kBalls[i]);
    const float b = glm::dot(oc, d), c = glm::dot(oc, oc) - kBalls[i].w * kBalls[i].w;
    if (b * b - c < 0.0f) return -1.0f;
    return -b - std::sqrt(b * b - c);
}
static bool Even(glm::vec2 q) { return ((int(std::floor(q.x * 2.0f)) + int(std::floor(q.y * 2.0f))) & 1) == 0; }
// scene.comp's ray through a pixel's centre of a 256 x 256 target, and Hit: what = 0 floor, 1 wall, 2 + i ball i.
static glm::vec3 Ray(int frame, float step, int x, int y)
{
    const glm::vec2 ndc = (glm::vec2(float(x), float(y)) + 0.5f) / 256.0f * 2.0f - 1.0f;
    const glm::vec4 far = glm::inverse(ViewProjection(frame, step)) * glm::vec4(ndc, 1.0f, 1.0f);
    return glm::normalize(glm::vec3(far) / far.w - Eye(frame, step));
}
static float Hit(glm::vec3 o, glm::vec3 d, int& what)
{
    float best = 1e30f;
    if (d.y < 0.0f) { best = -o.y / d.y; what = 0; }
    if (d.z < 0.0f && (kWallZ - o.z) / d.z < best) { best = (kWallZ - o.z) / d.z; what = 1; }
    for (int i = 0; i < 3; ++i)
    {
        const float t = HitBall(o, d, i);
        if (t > 0.0f && t < best) { best = t; what = 2 + i; }
    }
    return best;
}
static glm::vec3 Point(int frame, float step, int x, int y, int* what = nullptr)   // the surface a pixel sees
{
    int w = -1;
    const glm::vec3 d = Ray(frame, step, x, y);
    const glm::vec3 p = Eye(frame, step) + Hit(Eye(frame, step), d, w) * d;
    if (what) *what = w;
    return p;
}
// App A, step 0.3: the motion target's texel (motion x, motion y, p's depth in last frame's view, 0) and the depth target.
static glm::vec4 Motion(int frame, int x, int y)
{
    const glm::vec3 p = Point(frame, 0.3f, x, y);
    const glm::vec4 previous = ViewProjection(frame == 0 ? 0 : frame - 1, 0.3f) * glm::vec4(p, 1.0f);
    const glm::vec2 at = (glm::vec2(previous) / previous.w * 0.5f + 0.5f) * 256.0f;
    return {at - (glm::vec2(float(x), float(y)) + 0.5f), previous.w, 0.0f};
}
static float Depth(int frame, glm::ivec2 at) { return (ViewProjection(frame, 0.3f) * glm::vec4(Point(frame, 0.3f, at.x, at.y), 1.0f)).w; }
// App B: lowbias32, Random, RandomUnit, Blocked (accumulate.comp), the stored depth z / w, and Accumulate.
static uint32_t Hash(uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return x;
}
static float Random(uint32_t& state) { state = Hash(state); return float(state >> 8) / 16777216.0f; }
static glm::vec3 RandomUnit(uint32_t& state)
{
    const float z = 2.0f * Random(state) - 1.0f, phi = 6.28318530718f * Random(state);
    return {std::sqrt(1.0f - z * z) * std::cos(phi), std::sqrt(1.0f - z * z) * std::sin(phi), z};
}
static bool Blocked(glm::vec3 p, glm::vec3 d)
{
    if (d.z < 0.0f && p.z > kWallZ + 1e-3f) return true;
    for (int i = 0; i < 3; ++i)
        if (HitBall(p, d, i) > 0.0f) return true;
    return false;
}
static float StoredDepth(int frame, glm::ivec2 at)
{
    const glm::vec4 clip = ViewProjection(frame, 0.05f) * glm::vec4(Point(frame, 0.05f, at.x, at.y), 1.0f);
    return clip.z / clip.w;
}
static glm::vec4 Accumulate(glm::vec4 history, glm::vec3 s)
{
    const float frames = history.a + 1.0f;
    return {glm::vec3(history) + (s - glm::vec3(history)) / frames, frames};
}

// ================================================================ App A
TRACE(step8)
{
    VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                         // 26 of 255 in each channel, once captured
    CHECK(Byte(grey.float32[0]) == 26 && Byte(grey.float32[1]) == 26 && Byte(grey.float32[2]) == 26 && grey.float32[3] == 1.f);
    VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
    CHECK(whole.baseMipLevel == 0u && whole.levelCount == 1u && whole.baseArrayLayer == 0u && whole.layerCount == 1u);
}

TRACE(step9)
{
    FrameGraph::TargetSize half{FrameGraph::TargetSize::Mode::RelativeToOutput, 0u, 0u, 0.5f};   // half the output's size
    CHECK(half.scale == 0.5f && half.rounding == FrameGraph::TargetSize::Rounding::Up);
    VkExtent2D extent = FrameGraph::ResolveExtent(half, {512u, 512u});   // 256 x 256: a quarter of the poster
    CHECK(extent.width == 256u && extent.height == 256u);
    VkImageUsageFlags target = FrameGraph::RequiredUsage({FrameGraph::TargetUse::Storage});    // STORAGE
    CHECK(target == VK_IMAGE_USAGE_STORAGE_BIT);
    VkImageUsageFlags poster = FrameGraph::RequiredUsage({FrameGraph::TargetUse::Storage, FrameGraph::TargetUse::CopySource});
    CHECK(poster == (VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT));
    Pipelines::DispatchSize groups = Pipelines::DispatchFor({256u, 256u, 1u}, {8u, 8u, 1u});  // 32 x 32 x 1
    CHECK(groups.x == 32u && groups.y == 32u && groups.z == 1u);
    uint32_t writes = 5u % 2u;                                           // 1: frame 5 writes pair 1, reads pair 0
    CHECK(writes == 1u);
    glm::vec3 eye = kStart + 2.f * 0.3f * kSlide;                        // frame 2: (-0.6, 1.85, 4.2)
    CHECK(Near3(eye, -0.6, 1.85, 4.2));
    glm::mat4 vp = Common::Perspective(glm::radians(50.f), 1.f, 0.1f, 100.f) * Common::LookAt(eye, kLookAt);
    glm::vec2 ndc = (glm::vec2{90.f, 160.f} + 0.5f) / 256.f * 2.f - 1.f;  // (-0.293, 0.254): pixel (90, 160)'s centre
    CHECK(Near2(ndc, -0.293, 0.254));
    glm::vec4 far = glm::inverse(vp) * glm::vec4(ndc, 1.f, 1.f);         // a point on the far plane, before the divide
    glm::vec3 d = glm::normalize(glm::vec3(far) / far.w - eye);          // (-0.006, -0.409, -0.912): ahead and down
    CHECK(Near3(d, -0.006, -0.409, -0.912));
    glm::vec3 shown = 0.5f + 0.5f * d;                                   // bytes 127, 75, 11
    CHECK(Byte(shown.x) == 127 && Byte(shown.y) == 75 && Byte(shown.z) == 11);
}

TRACE(byhand_step9)
{
    // Camera: three mat4s, a vec4, four 4-byte members: 224 bytes, std140 with nothing padded.
    CHECK(3 * 64 + 16 + 4 * 4 == 224);
    // 128 bytes of push constants: the least Vulkan 1.3 guarantees; Camera does not fit.
    CHECK(224 > 128);
    // Pixel (0, 0)'s ray through its corner instead (run a11): ndc -1 exactly.
    CHECK((0.f / 256.f) * 2.f - 1.f == -1.f);
    // Frame 6 writes pair 0, and reads pair 1, which frame 5 wrote.
    CHECK(6u % 2u == 0u && 1u - 6u % 2u == 1u);
}

TRACE(step10)
{
    glm::vec3 eye = Eye(2, 0.3f), d = Ray(2, 0.3f, 90, 160);           // Step 9's eye and ray: pixel (90, 160), frame 2
    float toFloor = -eye.y / d.y;                                        // 4.519: the floor, y = 0, is ahead
    CHECK(Near(toFloor, 4.519, 0.001));
    float toBall = HitBall(eye, d, 0);                                   // 2.790: the red ball, nearer: the surface
    CHECK(Near(toBall, 2.790, 0.001) && toBall < toFloor);
    CHECK([&] { int what = -1; return Near(Hit(eye, d, what), toBall, 1e-6) && what == 2; }());
    glm::vec3 p = eye + toBall * d;                                      // (-0.615, 0.708, 1.654)
    CHECK(Near3(p, -0.615, 0.708, 1.654, 0.0006));
    glm::vec3 n = glm::normalize(p - glm::vec3{-0.6f, 0.5f, 1.2f});     // (-0.031, 0.415, 0.909): away from its centre
    CHECK(Near3(n, -0.031, 0.415, 0.909));
    float lit = std::max(glm::dot(n, kSun), 0.f);                        // 0.728: no ball between p and the sun
    CHECK(Near(lit, 0.728, 0.0006));
    CHECK(HitBall(p + 1e-3f * n, kSun, 0) <= 0.f && HitBall(p + 1e-3f * n, kSun, 1) <= 0.f && HitBall(p + 1e-3f * n, kSun, 2) <= 0.f);
    glm::vec3 colour = glm::vec3{0.85f, 0.2f, 0.15f} * (0.3f + 0.7f * lit);   // (0.688, 0.162, 0.122): bytes 176, 41, 31
    CHECK(Near3(colour, 0.688, 0.162, 0.122) && Byte(colour.x) == 176 && Byte(colour.y) == 41 && Byte(colour.z) == 31);
    float depth = (ViewProjection(2, 0.3f) * glm::vec4(p, 1.f)).w;      // 2.746: into the depth target
    CHECK(Near(depth, 2.746, 0.0006));
}

TRACE(byhand_step10)
{
    // Pixel (134, 143): the floor at (0.207, 0, -0.583), in a ball's shadow; an even square: 0.85 x 0.3.
    int what = -1;
    const glm::vec3 p = Point(2, 0.3f, 134, 143, &what);
    CHECK(what == 0 && Near3(p, 0.207, 0.0, -0.583, 0.001));
    CHECK(Even({p.x, p.z}));
    bool shadow = false;
    for (int i = 0; i < 3; ++i) shadow = shadow || HitBall(p + 1e-3f * glm::vec3(0, 1, 0), kSun, i) > 0.f;
    CHECK(shadow && HitBall(p + 1e-3f * glm::vec3(0, 1, 0), kSun, 1) > 0.f);   // the green ball's shadow
    CHECK(Near(0.85f * 0.3f, 0.255, 1e-6) && Byte(0.85f * 0.3f) == 65);
    // Pixel (224, 20): the wall at (2.957, 2.348, -3); floor(5.914) + floor(4.696) = 5 + 4 = 9, odd: the darker blue.
    const glm::vec3 w = Point(2, 0.3f, 224, 20, &what);
    CHECK(what == 1 && Near3(w, 2.957, 2.348, -3.0, 0.001));
    CHECK(int(std::floor(w.x * 2.f)) == 5 && int(std::floor(w.y * 2.f)) == 4 && !Even({w.x, w.y}));
    // Its colour: the darker blue times 0.3 + 0.7 x 0.449 (the wall's n . kSun): (0.184, 0.246, 0.400).
    CHECK(Near(glm::dot(glm::vec3(0, 0, 1), kSun), 0.449, 0.0006));
    CHECK(Near3(glm::vec3(0.3f, 0.4f, 0.65f) * (0.3f + 0.7f * glm::dot(glm::vec3(0, 0, 1), kSun)), 0.184, 0.246, 0.400));
    // Pixel (134, 143)'s colour: (0.85, 0.85, 0.8) x 0.3 = (0.255, 0.255, 0.240): bytes 65, 65, 61.
    CHECK(Near3(glm::vec3(0.85f, 0.85f, 0.8f) * 0.3f, 0.255, 0.255, 0.240) && Byte(0.8f * 0.3f) == 61);
    // The parity of -3: & 1 gives 1; C++'s % gives -1; neither is 0, so here both say odd.
    CHECK(((-3) & 1) == 1 && (-3) % 2 == -1);
    // The shadow ray from p itself, not lifted: the ball's own surface at t of about 0 (a hit at its own point).
    glm::vec3 eye = Eye(2, 0.3f), d = Ray(2, 0.3f, 90, 160);
    const glm::vec3 q = eye + HitBall(eye, d, 0) * d;
    CHECK(std::fabs(glm::length(q - glm::vec3(kBalls[0])) - 0.5f) < 1e-5f);
}

TRACE(step11)
{
    glm::vec3 p = Point(2, 0.3f, 90, 160);                               // Step 10's point on the red ball
    glm::vec4 previous = ViewProjection(1, 0.3f) * glm::vec4(p, 1.f);   // (-0.547, 0.639, 2.650, 2.747): frame 1's clip position
    CHECK(Near3(glm::vec3(previous), -0.547, 0.639, 2.650) && Near(previous.w, 2.747, 0.0006));
    glm::vec2 ndc = glm::vec2(previous) / previous.w;                    // (-0.199, 0.233): the divide by w
    CHECK(Near2(ndc, -0.199, 0.233));
    glm::vec2 at = (ndc * 0.5f + 0.5f) * 256.f;                          // (102.53, 157.77): the viewport transform, in pixels
    CHECK(Near2(at, 102.53, 157.77, 0.006));
    glm::vec2 motion = at - (glm::vec2{90.f, 160.f} + 0.5f);             // (12.03, -2.73): 12 right, 2.7 up
    CHECK(Near2(motion, 12.03, -2.73, 0.006));
    glm::vec3 shown{0.5f + motion.x / 32.f, 0.5f + motion.y / 32.f, 0.5f};  // bytes 223, 106, 128
    CHECK(Byte(shown.x) == 223 && Byte(shown.y) == 106 && Byte(shown.z) == 128);
}

TRACE(byhand_step11)
{
    // @question: x_d = 0 lands at 128.
    CHECK((0.f * 0.5f + 0.5f) * 256.f == 128.f);
    // @question: the near floor, pixel (194, 240): last frame's position 207.18 across; motion 12.68; red byte 229.
    const glm::vec4 m = Motion(2, 194, 240);
    CHECK(Near(m.x + 194.5f, 207.18, 0.006) && Near(m.x, 12.68, 0.006) && Byte(0.5f + m.x / 32.f) == 229);
    CHECK(Byte(0.5f + m.y / 32.f) == 70);
    // @question: 16 pixels is where the colour stops: 0.5 + 16 / 32 = 1.
    CHECK(0.5f + 16.f / 32.f == 1.f);
    // @question: pixel (4, 4)'s x_d -1.0426 is at x -5.45, left of the picture; its motion colour (48, 143, 128).
    const glm::vec4 c = Motion(2, 4, 4);
    CHECK(Near(c.x + 4.5f, -5.45, 0.006) && Byte(0.5f + c.x / 32.f) == 48 && Byte(0.5f + c.y / 32.f) == 143);
    // The wall, pixel (224, 20): 12.1 left; colour (31, 157, 128).
    const glm::vec4 w = Motion(2, 224, 20);
    CHECK(Near(w.x, -12.11, 0.006) && Byte(0.5f + w.x / 32.f) == 31 && Byte(0.5f + w.y / 32.f) == 157);
    // The motion target's z at (90, 160): 2.747, frame 1's depth of p; frame 2's own is 2.746.
    CHECK(Near(Motion(2, 90, 160).z, 2.747, 0.0006));
    // Half a pixel is 0.5 / 32 of the colour: 4 steps of 255.
    CHECK(Near(0.5 / 32.0 * 255.0, 3.98, 0.01));
}

TRACE(step12)
{
    glm::vec4 m = Motion(2, 9, 0);                       // (-9.744, 1.985, 6.194, 0): Step 11's, at pixel (9, 0), the wall
    CHECK(Near(m.x, -9.744, 0.0006) && Near(m.y, 1.985, 0.0006) && Near(m.z, 6.194, 0.0006));
    glm::vec2 at = glm::vec2{9.f, 0.f} + 0.5f + glm::vec2(m);   // (-0.244, 2.485): just left of frame 1's picture
    CHECK(Near2(at, -0.244, 2.485));
    glm::ivec2 from = glm::ivec2(glm::floor(at));        // (-1, 2): left of pixel 0, off-screen
    CHECK(from.x == -1 && from.y == 2);
    glm::ivec2 truncated = glm::ivec2(at);               // (0, 2): rounded towards 0, onto the picture
    CHECK(truncated.x == 0 && truncated.y == 2);
}

TRACE(byhand_step12)
{
    CHECK(int(std::floor(102.53f)) == 102 && int(102.53f) == 102);
    CHECK(int(std::floor(-7.614f)) == -8 && int(-7.614f) == -7);
    CHECK(int(std::floor(255.7f)) == 255 && int(std::floor(256.0f)) == 256);
    // Pixel (2, 60): position (-7.614, 63.393).
    const glm::vec4 m = Motion(2, 2, 60);
    CHECK(Near2(glm::vec2{2.5f, 60.5f} + glm::vec2(m), -7.614, 63.393, 0.001));
    // The CPU's positions of frame 2 between -1 and 0 (either axis, the other on the picture): 172, as the GPU's a04
    // gained valid pixels (counts.out: 62,362 against 62,190); and floor(pixel + motion), the corner (run a06), picks
    // another pixel than floor(pixel + 0.5 + motion) for most pixels.
    int between = 0, corner = 0;
    for (int y = 0; y < 256; ++y)
        for (int x = 0; x < 256; ++x)
        {
            const glm::vec4 v = Motion(2, x, y);
            const glm::vec2 at = glm::vec2(float(x), float(y)) + 0.5f + glm::vec2(v);
            if ((at.x > -1.f && at.x < 0.f && at.y > -1.f && at.y < 256.f) || (at.y > -1.f && at.y < 0.f && at.x > -1.f && at.x < 256.f))
                ++between;
            if (glm::ivec2(glm::floor(at)) != glm::ivec2(glm::floor(glm::vec2(float(x), float(y)) + glm::vec2(v)))) ++corner;
        }
    CHECK(between == 172 && 62362 - 62190 == 172);
    CHECK(corner > 40000);
}

TRACE(step13)
{
    glm::vec4 m = Motion(2, 134, 143);                   // (-2.261, 0.555, 5.211, 0): pixel (134, 143), the floor
    CHECK(Near(m.x, -2.261, 0.0006) && Near(m.y, 0.555, 0.0006) && Near(m.z, 5.211, 0.0006));
    glm::ivec2 from = glm::ivec2(glm::floor(glm::vec2{134.f, 143.f} + 0.5f + glm::vec2(m)));   // (132, 144)
    CHECK(from.x == 132 && from.y == 144);
    float seen = Depth(1, from);                         // 2.978: frame 1 saw the red ball there
    CHECK(Near(seen, 2.978, 0.0006));
    CHECK([&] { int what = -1; Point(1, 0.3f, from.x, from.y, &what); return what == 2; }());
    bool disoccluded = std::abs(seen - m.z) > 0.01f * m.z;   // yes: 2.233 apart, more than 0.052
    CHECK(disoccluded && Near(std::abs(seen - m.z), 2.233, 0.0006) && Near(0.01f * m.z, 0.052, 0.0006));
}

TRACE(byhand_step13)
{
    // The valid floor, pixel (54, 224): m.z 2.8601, last frame's depth at (65, 224) 2.8556: 0.0045 apart, 1% is 0.0286.
    const glm::vec4 m = Motion(2, 54, 224);
    const glm::ivec2 from = glm::ivec2(glm::floor(glm::vec2{54.5f, 224.5f} + glm::vec2(m)));
    CHECK(from.x == 65 && from.y == 224 && Near(m.z, 2.8601, 0.00006) && Near(Depth(1, from), 2.8556, 0.00006));
    CHECK(std::abs(Depth(1, from) - m.z) <= 0.01f * m.z);
    CHECK(Near(2.8601 - 2.8556, 0.0045, 1e-9) && Near(0.01 * 2.8601, 0.0286, 0.00001));
    // The CPU's classes of frame 2, exact arithmetic as the shaders do it: the GPU's counts (counts.out).
    int valid = 0, dis = 0, off = 0;
    for (int y = 0; y < 256; ++y)
        for (int x = 0; x < 256; ++x)
        {
            const glm::vec4 v = Motion(2, x, y);
            const glm::ivec2 f = glm::ivec2(glm::floor(glm::vec2(float(x), float(y)) + 0.5f + glm::vec2(v)));
            if (f.x < 0 || f.y < 0 || f.x >= 256 || f.y >= 256) { ++off; continue; }
            if (std::abs(Depth(1, f) - v.z) > 0.01f * v.z) ++dis; else ++valid;
        }
    CHECK(valid == 62190 && dis == 1422 && off == 1924);
}

// ================================================================ App B
TRACE(step14)
{
    float step = 0.05f;                                  // --step's default: a sixth of App A's 0.3
    CHECK(Near(0.3 / step, 6.0, 1e-6));
    glm::vec3 eye = kStart + 23.f * step * kSlide;       // (-0.05, 1.9875, 4.2): frame 23, the last, which the checks read
    CHECK(Near3(eye, -0.05, 1.9875, 4.2, 1e-5));
}

TRACE(step15)
{
    glm::vec3 p = Point(23, 0.05f, 25, 230);                         // (-1.104, 0, 1.817): pixel (25, 230) of frame 23, the floor
    CHECK(Near3(p, -1.104, 0.0, 1.817, 0.0006));
    glm::vec3 n{0.f, 1.f, 0.f}, o = p + 0.001f * n;                  // its normal, and the point lifted off it
    uint32_t state = Hash((230u * 256u + 25u) ^ Hash(23u * 0x9e3779b9u + 147u));   // 363152517
    CHECK(state == 363152517u);
    glm::vec3 sun = glm::normalize(kSun + 0.12f * RandomUnit(state)); // (0.305, 0.825, 0.475): inside the sun's disc
    CHECK(Near3(sun, 0.305, 0.825, 0.475));
    glm::vec3 sky = glm::normalize(n + RandomUnit(state));            // (-0.038, 0.937, -0.347): back, towards the wall
    CHECK(Near3(sky, -0.038, 0.937, -0.347));
    bool sunBlocked = Blocked(o, sun), skyBlocked = Blocked(o, sky);  // false and true: the wall rises for ever
    CHECK(!sunBlocked && skyBlocked);
    glm::vec3 s = kFloor * (0.7f * std::max(glm::dot(n, sun), 0.f));  // (0.462, 0.445, 0.404): the sun's light alone
    CHECK(Near3(s, 0.462, 0.445, 0.404));
    glm::vec4 clip = ViewProjection(23, 0.05f) * glm::vec4(p, 1.f);   // w 2.898: p's depth along the view
    CHECK(Near(clip.w, 2.898, 0.0006));
    float stored = clip.z / clip.w;                                   // 0.966: what the depth image keeps
    CHECK(Near(stored, 0.966, 0.0006));
}

TRACE(byhand_step15)
{
    // The four numbers drawn: 0.469, 0.542 (the sun's unit vector), 0.175, 0.265 (the sky's).
    uint32_t state = Hash((230u * 256u + 25u) ^ Hash(23u * 0x9e3779b9u + 147u));
    const float r0 = Random(state), r1 = Random(state), r2 = Random(state), r3 = Random(state);
    CHECK(Near(r0, 0.469, 0.0006) && Near(r1, 0.542, 0.0006) && Near(r2, 0.175, 0.0006) && Near(r3, 0.265, 0.0006));
    CHECK(230u * 256u + 25u == 58905u);
    // The panel 256 wide: the width 768 is three of them.
    CHECK(768u == 3u * 256u);
    // With the sky open the sample would be kFloor x (0.578 + 0.45).
    CHECK(Near(0.7f * 0.8252f, 0.578, 0.0006));
}

TRACE(step16)
{
    PathTracing::AccumulationState still{};
    PathTracing::AccumulationKey key{.extent = {256u, 256u}, .maxBounces = 1u};   // one panel, 1 bounce: Ghosts' key, but for the matrix
    std::memcpy(key.viewProjection.data(), glm::value_ptr(ViewProjection(0, 0.05f)), sizeof(key.viewProjection));
    float first = PathTracing::NextAccumulationFrame(still, key, 1u).weight;   // 1: nothing averaged yet
    CHECK(first == 1.f);
    float again = PathTracing::NextAccumulationFrame(still, key, 1u).weight;   // 0.5: the same key, the second frame
    CHECK(again == 0.5f);
    std::memcpy(key.viewProjection.data(), glm::value_ptr(ViewProjection(1, 0.05f)), sizeof(key.viewProjection));
    float moved = PathTracing::NextAccumulationFrame(still, key, 1u).weight;   // 1: the camera slid 0.05, start over
    CHECK(moved == 1.f && still.frames == 1u);
}

TRACE(byhand_step16)
{
    // --step 0: the same key every frame; the 24th frame's weight is 1/24.
    PathTracing::AccumulationState still{};
    PathTracing::AccumulationKey key{};
    key.extent = {256u, 256u};
    key.maxBounces = 1u;
    std::memcpy(key.viewProjection.data(), glm::value_ptr(ViewProjection(0, 0.0f)), sizeof(key.viewProjection));
    float w = 0.f;
    for (int f = 0; f < 24; ++f) w = PathTracing::NextAccumulationFrame(still, key, 1u).weight;
    CHECK(Near(w, 1.0 / 24.0, 1e-7) && still.frames == 24u && Near(w, 0.042, 0.0005));
    // 0.5 + (0.3 - 0.5) x 0.25 = 0.45.
    CHECK(Near(0.5f + (0.3f - 0.5f) * 0.25f, 0.45, 1e-6));
}

TRACE(step17)
{
    glm::vec3 p = Point(23, 0.05f, 25, 230), s{0.462f, 0.445f, 0.404f};    // Step 15's point and sample
    glm::vec4 previous = ViewProjection(22, 0.05f) * glm::vec4(p, 1.f);   // w 2.880: frame 22's clip position of p
    CHECK(Near(previous.w, 2.880, 0.0006));
    glm::ivec2 from = glm::ivec2(glm::floor((glm::vec2(previous) / previous.w * 0.5f + 0.5f) * 256.f));   // (26, 231)
    CHECK(from.x == 26 && from.y == 231);
    glm::vec4 h{0.50f, 0.48f, 0.44f, 22.f};                               // say frame 22's middle average there: 22 frames
    glm::vec4 next = Accumulate(h, s);                                    // (0.498, 0.478, 0.438, 23): the sample's share 1/23
    CHECK(Near3(glm::vec3(next), 0.498, 0.478, 0.438) && next.a == 23.f);
}

TRACE(byhand_step17)
{
    CHECK(Near(1.0 / 23.0, 0.0435, 0.00005));
    // 20 frames of the ball, then 10 of the floor, each at 1 / (frames + 1): the ball keeps 20 / 30.
    float ball = 1.f;
    for (int f = 20; f < 30; ++f) ball *= 1.f - 1.f / float(f + 1);
    CHECK(Near(ball, 20.0 / 30.0, 1e-5) && Near(ball, 0.667, 0.0005));
    // A fixed share of 1/2: after 3 frames of floor the ball keeps 1/8.
    CHECK(Near(0.5 * 0.5 * 0.5, 0.125, 1e-9));
    // Lesson 138's MovingAverageNoiseFloor of 0.171 at a share of 1/2: 0.099.
    CHECK(Near(PathTracing::MovingAverageNoiseFloor(0.171, 0.5), 0.099, 0.0005));
    // 1 / frames so far: the second frame's share 1 / 1 = 1, the first sample gone.
    CHECK(1.f / 1.f == 1.f);
}

TRACE(step18)
{
    glm::vec3 p = Point(23, 0.05f, 120, 150);                            // frame 23's pixel (120, 150): the floor, right of the red ball
    CHECK([&] { int what = -1; Point(23, 0.05f, 120, 150, &what); return what == 0 && Near(p.y, 0.0, 1e-5); }());
    glm::vec4 previous = ViewProjection(22, 0.05f) * glm::vec4(p, 1.f);  // w 4.829: p's depth in frame 22's view
    CHECK(Near(previous.w, 4.829, 0.0006));
    glm::ivec2 from = glm::ivec2(glm::floor((glm::vec2(previous) / previous.w * 0.5f + 0.5f) * 256.f));   // (120, 150)
    CHECK(from.x == 120 && from.y == 150);
    float z = StoredDepth(22, from);                                     // 0.97053: frame 22 saw the red ball there
    CHECK(Near(z, 0.97053, 0.000006));
    CHECK([&] { int what = -1; Point(22, 0.05f, from.x, from.y, &what); return what == 2; }());
    float seen = 0.1f * 100.f / (100.f - z * (100.f - 0.1f));            // 3.285: the ball's depth, turned back
    CHECK(Near(seen, 3.285, 0.0006));
    bool same = std::abs(seen - previous.w) <= 0.01f * previous.w;       // no: 1.544 apart, more than 0.048
    CHECK(!same && Near(std::abs(seen - previous.w), 1.544, 0.0006) && Near(0.01f * previous.w, 0.048, 0.0006));
    float pz = previous.z / previous.w;                                  // 0.98027: p's own z / w in frame 22
    CHECK(Near(pz, 0.98027, 0.000006));
    bool sameAsStored = std::abs(z - pz) <= 0.01f * pz;                  // yes: 0.00974 apart, under 0.00980
    CHECK(sameAsStored && Near(std::abs(z - pz), 0.00974, 0.000006) && Near(0.01f * pz, 0.00980, 0.000006));
}

TRACE(byhand_step18)
{
    const auto z = [](double d) { return 100.0 / 99.9 - 100.0 * 0.1 / (99.9 * d); };   // Lesson 43's z of a depth d
    const auto back = [](double zz) { return 0.1 * 100.0 / (100.0 - zz * 99.9); };
    CHECK(Near(z(4.0), 0.97598, 0.000006) && Near(z(5.5), 0.98280, 0.000006));
    CHECK(Near(back(z(4.0)), 4.0, 1e-9) && Near(back(z(5.5)), 5.5, 1e-9));
    CHECK(Near(z(5.5) - z(4.0), 0.0068, 0.00005) && Near(0.01 * z(5.5), 0.0098, 0.00005));
    CHECK(Near((5.5 - 4.0) / 5.5, 0.27, 0.005));
    CHECK(Near(z(10.0), 0.991, 0.0005));   // everything from about 10 on shares the last hundredth
    // b10: n + z (f - n) of the ball's 0.97053: 97.0; b11: n f / (n + z (f - n)): 0.103. Neither near 4.8.
    CHECK(Near(0.1 + 0.97053 * 99.9, 97.0, 0.06) && Near(10.0 / (0.1 + 0.97053 * 99.9), 0.103, 0.0005));
    // @question: 10 / (100 - 0.97598 x 99.9) = 4.0.
    CHECK(Near(10.0 / (100.0 - 0.97598 * 99.9), 4.0, 0.001));
    // In frame 23, the CPU throws history away at 235 pixels; at 176 of them the z's as stored are within 1%.
    int count = 0, stored = 0;
    for (int y = 0; y < 256; ++y)
        for (int x = 0; x < 256; ++x)
        {
            const glm::vec3 p = Point(23, 0.05f, x, y);
            const glm::vec4 previous = ViewProjection(22, 0.05f) * glm::vec4(p, 1.f);
            const glm::ivec2 f = glm::ivec2(glm::floor((glm::vec2(previous) / previous.w * 0.5f + 0.5f) * 256.f));
            if (f.x < 0 || f.y < 0 || f.x >= 256 || f.y >= 256) continue;
            const float zz = StoredDepth(22, f), seen = 0.1f * 100.f / (100.f - zz * (100.f - 0.1f));
            if (std::abs(seen - previous.w) <= 0.01f * previous.w) continue;
            ++count;
            const float pz = previous.z / previous.w;
            if (std::abs(zz - pz) <= 0.01f * pz) ++stored;
        }
    CHECK(count == 235 && stored == 176);
}
