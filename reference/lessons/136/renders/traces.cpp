// Lesson 136's traces. The lesson's answer is two apps (answer/a, answer/b), not engine code: these traces call the
// reference engine (Common::MakePlane, Common::CpuRandom, RayTracing::OffsetRayOrigin, Pipelines::DispatchFor) and glm,
// and work the apps' arithmetic as the READMEs and the answer give it: the clear colour, the floor's mesh and the ball's
// transform, one pixel's numbers and one dart, the cone the ball hides and one ray's origin, the running mean and the
// frames' seeds, App B's seed, one pixel of a ball and its exact answer, one uniform sample's weight, the sRGB curve, the
// reduction's indices and one panel's error, and a bar's height. What the apps do with each mistake is measured by
// renders/appvariants.py, not here: the byhand_ traces check the arithmetic of the By-hand answers and the @question
// numbers. Hash and Random are the READMEs' lowbias32 and its number from 0 to just under 1, in C++ on uint32_t.
#include <Common/CpuRandom.hpp>
#include <Common/Shapes.hpp>
#include <Pipelines/Compute.hpp>
#include <RayTracing/ShadowRays.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static long Byte(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded
static const float kPi = 3.14159265358979f;

static uint32_t Hash(uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352du;
    x ^= x >> 15; x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}
static float Random(uint32_t& state)
{
    state = Hash(state);
    return static_cast<float>(state >> 8) * (1.0f / 16777216.0f);
}
static float LinearToSrgb(float l) { return l > 0.0031308f ? 1.055f * std::pow(l, 1.f / 2.4f) - 0.055f : 12.92f * l; }

// ================================================================ Step 9
TRACE(step9)
{
    VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                          // bytes 26, 26, 26: a stand-in until Step 11 draws
    CHECK(Byte(grey.float32[0]) == 26 && Byte(grey.float32[1]) == 26 && Byte(grey.float32[2]) == 26 && grey.float32[3] == 1.f);
    VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
    CHECK(whole.baseMipLevel == 0u && whole.levelCount == 1u && whole.baseArrayLayer == 0u && whole.layerCount == 1u);
}
TRACE(byhand_step9)
{
    // --samples 16: 16 frames of 16 darts are 256 darts a pixel, spread sqrt(0.785 x 0.215 / 256)
    const double p = kPi / 4.0;
    CHECK(Near(std::sqrt(p * (1 - p) / 256.0), 0.0257, 0.0001));
    CHECK(Near(std::sqrt(p * (1 - p) / 64.0), 0.0513, 0.0001));
}

// ================================================================ Step 10
TRACE(step10)
{
    Common::Mesh floor = Common::MakePlane(1000.f, 100u);   // 10201 vertices, 60000 indices: 20000 triangles, squares of 10
    CHECK(floor.vertices.size() == 10201u && floor.indices.size() == 60000u);
    CHECK(Near(floor.vertices[1].position.x - floor.vertices[0].position.x, 10.0, 1e-3) ||
          Near(floor.vertices[1].position.z - floor.vertices[0].position.z, 10.0, 1e-3));
    glm::mat4 lift = glm::translate(glm::mat4(1.f), glm::vec3{0.f, 2.f, 0.f});  // the ball's transform: up by 2
    glm::vec4 lowest = lift * glm::vec4{0.f, -1.f, 0.f, 1.f};    // (0, 1, 0): the ball's lowest point, 1 above the floor
    CHECK(lowest.x == 0.f && lowest.y == 1.f && lowest.z == 0.f);
    const float* columns = glm::value_ptr(lift);                 // columns[13] is 2: the move, in the last column
    CHECK(columns[12] == 0.f && columns[13] == 2.f && columns[14] == 0.f && columns[15] == 1.f);
}
TRACE(byhand_step10)
{
    // the floor's corners at 500: the plane is centred on the origin
    const Common::Mesh floor = Common::MakePlane(1000.f, 100u);
    float most = 0.f;
    for (const auto& v : floor.vertices)
        most = std::max({most, std::fabs(v.position.x), std::fabs(v.position.z)});
    CHECK(most == 500.f);
    // a ray from a height of 2 falling 1 in 250 meets the floor 500 away
    CHECK(2.f * 250.f == 500.f);
    // float steps: 3.05e-5 at 500, 9.5e-7 at 10, 32 times finer
    const float at500 = std::nextafter(500.f, 1000.f) - 500.f, at10 = std::nextafter(10.f, 20.f) - 10.f;
    CHECK(Near(at500, 3.05e-5, 1e-7) && Near(at10, 9.5e-7, 1e-8) && at500 / at10 == 32.f);
}

// ================================================================ Step 11
TRACE(step11)
{
    Pipelines::DispatchSize groups = Pipelines::DispatchFor({512u, 256u, 1u}, {8u, 8u, 1u});  // 64 x 32 x 1
    CHECK(groups.x == 64u && groups.y == 32u && groups.z == 1u);
    uint32_t state = Hash(200u * 512u + 100u) ^ 0u;   // 295822358: pixel (100, 200), the frame's seed 0 for now
    CHECK(state == 295822358u);
    float x = Random(state), y = Random(state);       // (0.8765, 0.3546): the pixel's first dart
    CHECK(Near(x, 0.8765, 0.00006) && Near(y, 0.3546, 0.00006));
    bool inside = x * x + y * y < 1.f;                // true: 0.894, below 1
    CHECK(inside && Near(x * x + y * y, 0.894, 0.0006));
}
TRACE(byhand_step11)
{
    // the pixel's other three darts: 0.1319, 0.0357, 0.3268, all inside: 4 of 4, estimate 1
    uint32_t state = Hash(200u * 512u + 100u);
    int in = 0;
    for (int k = 0; k < 4; ++k)
    {
        const float x = Random(state), y = Random(state);
        in += x * x + y * y < 1.f;
    }
    CHECK(in == 4);
    // the dart (0.6, 0.7): 0.85, inside
    CHECK(Near(0.6 * 0.6 + 0.7 * 0.7, 0.85, 1e-12));
    // pixel (0, 0) with the frame's seed 0: Hash(0) is 0, every number 0, every dart at the corner, inside
    uint32_t zero = Hash(0u) ^ 0u;
    const float first = Random(zero);
    CHECK(zero == 0u && first == 0.f);
    // pixel (0, 0) lies on the arc: its centre (0.5, 255.5) / 256 is within 0.75 / 256 of distance 1
    const float len = glm::length(glm::vec2{0.5f, 255.5f} / 256.f);
    CHECK(std::fabs(len - 1.f) < 0.75f / 256.f);
    // one frame of 4 darts: sqrt(p (1 - p) / 4) with p = pi / 4
    const double p = kPi / 4.0;
    CHECK(Near(std::sqrt(p * (1 - p) / 4.0), 0.205, 0.0005));
    // x + y < 1: the triangle under the diagonal, half the square
    CHECK(0.5 * 1.0 * 1.0 == 0.5);
}

// ================================================================ Step 12
TRACE(step12)
{
    float height = 2.f, radius = 1.f;          // the ball's centre above the point under it, and its radius
    float sinHalf = radius / height;           // 0.5: the ball fills a cone about the normal, half-angle 30 degrees
    CHECK(sinHalf == 0.5f && Near(std::asin(sinHalf) * 180.0 / kPi, 30.0, 1e-4));
    float hidden = sinHalf * sinHalf;          // 0.25: such a cone holds sin² of the cosine-weighted directions
    CHECK(hidden == 0.25f);
    float open = 1.f - hidden;                 // 0.75: the floor under the ball is three quarters open
    CHECK(open == 0.75f);
    RayTracing::Vec3 origin = RayTracing::OffsetRayOrigin({0.5f, 0.f, 3.f}, {0.f, 1.f, 0.f});  // (0.5, 0.0000153, 3)
    CHECK(origin[0] == 0.5f && origin[1] == 1.f / 65536.f && origin[2] == 3.f);
}
TRACE(byhand_step12)
{
    // the share of cosine-weighted directions inside a cone of half-angle a is sin² a: checked by integrating
    // cos(t) sin(t) / pi over the cone, a whole turn round
    double sum = 0.0;
    const double a = std::asin(0.5), steps = 200000.0;
    for (int i = 0; i < 200000; ++i)
    {
        const double t = (i + 0.5) / steps * a;
        sum += std::cos(t) * std::sin(t) / kPi * 2.0 * kPi * (a / steps);
    }
    CHECK(Near(sum, 0.25, 1e-6));
    // a ball of radius 1 whose centre is 4 above: 1 - (1/4)² open
    CHECK(Near(1.0 - 0.25 * 0.25, 0.9375, 1e-12));
    // r = 0.36: the direction's height sqrt(1 - r)
    CHECK(Near(std::sqrt(1.0 - 0.36), 0.8, 1e-12));
    // the floor's y, 0: moved by 1 / 65536
    CHECK(Near(1.0 / 65536.0, 0.0000153, 1e-7));
    // a point of the ball at (0.6, 2.8, 0) moved by its bits, not by 1 / 65536
    const RayTracing::Vec3 o = RayTracing::OffsetRayOrigin({0.6f, 2.8f, 0.f}, {0.6f, 0.8f, 0.f});
    CHECK(o[0] > 0.6f && o[1] > 2.8f && o[2] == 0.f);
    // each coordinate's bits move by int(256 x n): 153 steps for 0.6 and 204 for 0.8; a coordinate below 0 takes the
    // steps off its bits, so it too moves along the normal, up from -1
    const RayTracing::Vec3 q = RayTracing::OffsetRayOrigin({1.f, -1.f, 0.f}, {0.6f, 0.8f, 0.f});
    const float one = 1.f, minusOne = -1.f;
    uint32_t bitsOne, bitsMinusOne, qx, qy;
    std::memcpy(&bitsOne, &one, 4); std::memcpy(&bitsMinusOne, &minusOne, 4);
    std::memcpy(&qx, &q[0], 4); std::memcpy(&qy, &q[1], 4);
    CHECK(qx == bitsOne + 153u && qy == bitsMinusOne - 204u && q[0] > 1.f && q[1] > -1.f && q[2] == 0.f);
}

// ================================================================ Step 13
TRACE(step13)
{
    float mean = 0.75f;                      // frame 0: the mean is its estimate, 3 of 4 darts inside
    CHECK(mean == 0.75f);
    mean = mean + (0.5f - mean) / 2.f;       // frame 1 estimates 0.5: 0.625, the mean of the two
    CHECK(mean == 0.625f);
    mean = mean + (1.f - mean) / 3.f;        // frame 2 estimates 1: 0.75, the mean of the three
    CHECK(mean == 0.75f && Near(mean, (0.75 + 0.5 + 1.0) / 3.0, 1e-7));
    Common::CpuRandom random(136u);          // made once, in Setup, from --seed
    uint32_t seed0 = random.Next();          // frame 0's seed
    uint32_t seed1 = random.Next();          // frame 1's seed: another number
    CHECK(seed0 != seed1);
}
TRACE(byhand_step13)
{
    // frame 3 estimates 0.5 after a mean of 0.75 over three frames: 0.6875
    float mean = 0.75f;
    mean = mean + (0.5f - mean) / 4.f;
    CHECK(mean == 0.6875f);
    // each new frame weighing one half: the variance of the mean tends to (1/4) / (1 - 1/4) = 1/3 of one frame's
    double v = 1.0;
    for (int k = 1; k < 200; ++k)
        v = 0.25 * v + 0.25;
    CHECK(Near(v, 1.0 / 3.0, 1e-9) && Near(0.2054 / std::sqrt(3.0), 0.1186, 0.0001));
    // a generator made anew every frame: the same seed every frame
    Common::CpuRandom a(136u), b(136u);
    CHECK(a.Next() == b.Next());
    // frame k weighed 1 / k: at frame 1 the mean is frame 1's estimate alone, frame 0 dropped
    float m = 0.75f;
    m = m + (0.5f - m) / 1.f;
    CHECK(m == 0.5f);
    // frame 0 reading the average: any ordinary number cancels, a NaN stays
    const float before = 123.f, estimate = 0.75f;
    CHECK(before + (estimate - before) / 1.f == estimate);
    const float nan = std::nanf("");
    CHECK(std::isnan(nan + (estimate - nan) / 1.f));
    // a large number loses the estimate: 1e9 + (0.75 - 1e9) is 0 in float; infinity gives a NaN
    const float big = 1e9f, inf = std::numeric_limits<float>::infinity();
    CHECK(big + (estimate - big) / 1.f == 0.f);
    const float fromInf = inf + (estimate - inf) / 1.f;
    CHECK(std::isnan(fromInf));
    // a NaN stays: frame 1 averages it with its estimate, and gets a NaN again
    CHECK(std::isnan(fromInf + (0.5f - fromInf) / 2.f));
}

// ================================================================ Step 14
TRACE(step14)
{
    uint32_t seed = 0x9E3779B9u;   // 2654435769: the default of --seed, Step 4's constant
    CHECK(seed == 2654435769u);
}

// ================================================================ Step 15
TRACE(step15)
{
    uint32_t panel = 768u / 6u;                                    // 128: a panel's width, and the balls' row's height
    CHECK(panel == 128u);
    glm::vec2 uv = (glm::vec2{64.f, 20.f} + 0.5f - 64.f) / (0.4f * 128.f) * glm::vec2{1.f, -1.f};  // (0.0098, 0.8496): near the top
    CHECK(Near(uv.x, 0.0098, 0.00005) && Near(uv.y, 0.8496, 0.00005));
    glm::vec3 n{uv, std::sqrt(1.f - glm::dot(uv, uv))};            // (0.0098, 0.8496, 0.5273): of length 1
    CHECK(Near(n.z, 0.5273, 0.00005) && Near(glm::length(n), 1.0, 1e-6));
    float exact = 0.5f * (1.f + n.y) * 0.5f;                       // 0.4624: the albedo times (1 + n.y) / 2
    CHECK(Near(exact, 0.4624, 0.00005));
}
TRACE(byhand_step15)
{
    // pixel (2, 2): far off the ball
    const glm::vec2 corner = (glm::vec2{2.f, 2.f} + 0.5f - 64.f) / (0.4f * 128.f) * glm::vec2{1.f, -1.f};
    CHECK(glm::dot(corner, corner) >= 1.f);
    // the ball's centre, normal (0, 0, 1): 0.25; its top, n.y 1: 0.5; its bottom, n.y -1: 0
    CHECK(0.5f * (1.f + 0.f) * 0.5f == 0.25f && 0.5f * (1.f + 1.f) * 0.5f == 0.5f && 0.5f * (1.f - 1.f) * 0.5f == 0.f);
    // 770 wide: not six panels
    CHECK(770u % 6u == 2u && 768u % 6u == 0u && 320u > 768u / 6u);
    // pixel (64, 20) of panel 1, x = 192: the same uv, its panel's left 128 taken off first
    const glm::vec2 uv1 = (glm::vec2{192.f - 128.f, 20.f} + 0.5f - 64.f) / (0.4f * 128.f) * glm::vec2{1.f, -1.f};
    CHECK(Near(uv1.x, 0.0098, 0.00005) && Near(uv1.y, 0.8496, 0.00005));
}

// ================================================================ Step 16
TRACE(step16)
{
    uint32_t samples = 1u << (2u * 3u);                            // 64: panel 3, four times panel 2's 16
    CHECK(samples == 64u && (1u << (2u * 2u)) == 16u);
    float c = 0.6f;                                                // a direction 0.6 up the normal, above the horizon
    float sample = (0.5f / kPi) * 1.f * c / (1.f / (2.f * kPi));   // 0.6: with an albedo of 0.5, the weight is the cosine
    CHECK(Near(sample, 0.6, 1e-6));
}
TRACE(byhand_step16)
{
    // at the top, n = (0, 1, 0): every direction above the horizon, the sample is c, uniform: mean 0.5 = 0.5 (1 + 1) / 2
    CHECK(0.5f * (1.f + 1.f) * 0.5f == 0.5f);
    // its spread: sqrt(1/3 - 1/4) = 1 / sqrt(12)
    CHECK(Near(std::sqrt(1.0 / 3.0 - 0.25), 0.289, 0.0005) && Near(1.0 / std::sqrt(12.0), 0.289, 0.0005));
    // 16 samples: a quarter of it
    CHECK(Near(1.0 / std::sqrt(12.0) / 4.0, 0.0722, 0.00005));
    // the pdf written 1 / pi: the sample halved, 0.3 for c 0.6
    const float half = (0.5f / kPi) * 1.f * 0.6f / (1.f / kPi);
    CHECK(Near(half, 0.3, 1e-6));
    // without the cosine: 1 for every direction above the horizon
    CHECK(Near((0.5f / kPi) * 1.f / (1.f / (2.f * kPi)), 1.0, 1e-6));
}

// ================================================================ Step 17
TRACE(step17)
{
    float l = 0.010f;                                              // the background's red, in light
    float stored = l > 0.0031308f ? 1.055f * std::pow(l, 1.f / 2.4f) - 0.055f : 12.92f * l;  // 0.0999: byte 25
    CHECK(Near(stored, 0.0999, 0.00005) && Byte(stored) == 25);
    float shortcut = std::pow(l, 1.f / 2.2f);                      // 0.1233: byte 31, the 2.2 shortcut
    CHECK(Near(shortcut, 0.1233, 0.00005) && Byte(shortcut) == 31);
}
TRACE(byhand_step17)
{
    // the background (0.010, 0.012, 0.020): (25, 29, 39) through the curve, (31, 34, 43) by the shortcut, (3, 3, 5) as it is
    CHECK(Byte(LinearToSrgb(0.010f)) == 25 && Byte(LinearToSrgb(0.012f)) == 29 && Byte(LinearToSrgb(0.020f)) == 39);
    CHECK(Byte(std::pow(0.010f, 1.f / 2.2f)) == 31 && Byte(std::pow(0.012f, 1.f / 2.2f)) == 34 &&
          Byte(std::pow(0.020f, 1.f / 2.2f)) == 43);
    CHECK(Byte(0.010f) == 3 && Byte(0.012f) == 3 && Byte(0.020f) == 5);
    // half the light: 188, not 128
    CHECK(Byte(LinearToSrgb(0.5f)) == 188 && Byte(0.5f) == 128);
    // Step 15's pixel, 0.4624: 0.7100
    CHECK(Near(LinearToSrgb(0.4624f), 0.7100, 0.00005));
}

// ================================================================ Step 18
TRACE(step18)
{
    uint32_t panel = 128u, pixels = panel * panel;      // 16384 pixels in a panel, those off the ball 0
    CHECK(pixels == 16384u);
    uint32_t each = pixels / 256u;                      // 64: what each of the group's 256 invocations sums
    CHECK(each == 64u);
    uint32_t i = 300u, p = 2u;                          // pixel 300 of panel 2
    uint32_t x = p * panel + i % panel, y = i / panel;  // (300, 2): column 256 + 44, row 2
    CHECK(x == 300u && y == 2u && i % panel == 44u);
    float rms = std::sqrt(721.14f / float(pixels));     // 0.2098: the measured error; its squares sum to 721.14
    CHECK(Near(rms, 0.2098, 0.00005));
}
TRACE(byhand_step18)
{
    // the tree's steps for 256 entries: strides 128, 64, 32, 16, 8, 4, 2, 1
    int steps = 0;
    for (uint32_t stride = 128u; stride > 0u; stride >>= 1)
        ++steps;
    CHECK(steps == 8);
    // pixel 300 is summed by invocation 300 - 256 = 44, with pixels 44, 300, 556, ...
    CHECK(300u % 256u == 44u);
    // panel 2 by the law: panel 0's error over sqrt(16)
    CHECK(Near(0.2098 / std::sqrt(16.0), 0.05245, 0.00001));
    // the measured results (appvariants.out, reference-b), each about half the one before
    const double r[5] = {0.20979764, 0.10470922, 0.05259062, 0.026281932, 0.013216815};
    for (int k = 1; k < 5; ++k)
        CHECK(Near(r[k] / r[k - 1], 0.5, 0.01));
    CHECK(Near(r[0] * r[0] * 16384.0, 721.14, 0.01));
    // the root left out (b13): the mean square, 0.0440 for panel 0
    CHECK(Near(r[0] * r[0], 0.0440, 0.00005));
    // strides from 64: the upper half's 128 sums never added; the half kept gives sqrt(1/2) of the error, 0.71 as tall
    CHECK(Near(std::sqrt(0.5), 0.71, 0.005));
}

// ================================================================ Step 19
TRACE(step19)
{
    int bar = int(std::round(0.2098f * 800.f));                    // 168: panel 0's bar, in pixels
    CHECK(bar == 168);
    int mark = int(std::round(0.2098f / std::sqrt(16.f) * 800.f)); // 42: panel 2's marks, where 1 / √16 puts its bar
    CHECK(mark == 42);
    int top = (320 - 8) - bar;                                     // 144: the row of panel 0's bar's top
    CHECK(top == 144);
}
TRACE(byhand_step19)
{
    // the measured bars: 168, 84, 42, 21, 11; the marks 168, 84, 42, 21, 10
    const float r[5] = {0.20979764f, 0.10470922f, 0.05259062f, 0.026281932f, 0.013216815f};
    const int bars[5] = {168, 84, 42, 21, 11}, marks[5] = {168, 84, 42, 21, 10};
    for (int k = 0; k < 5; ++k)
    {
        CHECK(int(std::round(r[k] * 800.f)) == bars[k]);
        CHECK(int(std::round(r[0] / std::sqrt(float(1u << (2u * uint32_t(k)))) * 800.f)) == marks[k]);
    }
    // a mark's columns: 18 to 25 from the middle line, beside the bar's 16
    CHECK(16 + 2 == 18 && 16 + 2 + 8 == 26);
}
