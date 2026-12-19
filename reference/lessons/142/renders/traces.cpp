// Lesson 142's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 142 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Pipelines::DispatchFor,
// PathTracing::NextAccumulationFrame, Profiling::ValidateTimings) and glm, and work the apps' arithmetic as the READMEs
// and the answer's shaders give it, in C++ on floats: App A's clear, a face's two triangles and the ball's transform,
// the camera's ray through pixel (396, 222), the two ways of finding the ball from the floor point it meets, a
// roulette's chance and what a survivor carries, the running average; App B's wall worked out, band A's sum, the
// roulette's averages, a standard error from four paths, and a bar's length from the kept times. The helpers below are
// the shaders' functions (mirrors.comp, poster.comp), line for line. What the apps do with each mistake is measured by
// renders/appvariants.py, not here: the byhand_ traces check the arithmetic of the By-hand answers and the @question
// numbers, and byhand_poster runs poster.comp's top rows on the CPU (the same numbers, the same order), which gives
// the reference capture's values to four places (renders/appvariants.out, reference-b) and those of runs b01, b03,
// b04 and b08. Pixel (396, 222) is inside the region of "MIS lights the floor under the ball, in the right panel"
// (Apps/142a/expected.spec: 384 205 408 240).
#include <PathTracing/Accumulation.hpp>
#include <Pipelines/Compute.hpp>
#include <Profiling/Timestamps.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static bool Near3(glm::vec3 v, double x, double y, double z, double tol = 0.0006)
{
    return Near(v.x, x, tol) && Near(v.y, y, tol) && Near(v.z, z, tol);
}
static double Stored(double of1) { return std::floor(std::min(std::max(of1, 0.0), 1.0) * 255.0 + 0.5) / 255.0; }   // as a UNORM byte, read back

constexpr float kPi = 3.14159265358979f;

// mirrors.comp's Lesson 39 model and its two pdfs.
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
static glm::vec3 Brdf(glm::vec3 n, glm::vec3 v, glm::vec3 l, glm::vec3 f0, float roughness)
{
    const glm::vec3 h = glm::normalize(v + l);
    const float nl = std::max(glm::dot(n, l), 0.f), nv = std::max(glm::dot(n, v), 0.f);
    const float nh = std::max(glm::dot(n, h), 0.f), hv = std::max(glm::dot(h, v), 0.f);
    const glm::vec3 f = f0 + (1.f - f0) * std::pow(1.f - hv, 5.f);
    return D(nh, roughness * roughness) * G1(nl, roughness) * G1(nv, roughness) * f / std::max(0.001f, 4.f * nl * nv);
}
static float PdfLobe(glm::vec3 n, glm::vec3 v, glm::vec3 l, float roughness)
{
    const glm::vec3 h = glm::normalize(v + l);
    const float nh = std::max(glm::dot(n, h), 0.f), hv = std::max(glm::dot(h, v), 0.f);
    return D(nh, roughness * roughness) * nh / std::max(1e-8f, 4.f * hv);
}
static float PdfLight(float d2, float cosLight) { return cosLight <= 0.f ? 0.f : d2 / (cosLight * 4.f * kPi * 0.18f * 0.18f); }

// App A's camera (mirrors.comp), through the centre of pixel (x, y) of a 512 x 256 picture.
static const glm::vec3 kEye{0.f, -0.1f, 0.92f};
static glm::vec3 CameraA(int x, int y)
{
    const int panel = x / 256;
    const glm::vec2 screen = (glm::vec2{float(x - panel * 256), float(y)} + 0.5f) / glm::vec2{256.f, 256.f} * 2.f - 1.f;
    return glm::normalize(glm::vec3{screen.x * 1.f, -screen.y * 1.f, -1.f});
}
// mirrors.comp's OnStrip.
static bool OnStrip(glm::vec3 p)
{
    const glm::vec3 close = glm::step(glm::vec3{1.f - 0.03f}, glm::abs(p));
    return close.x + close.y + close.z >= 2.f;
}

// Lesson 139's generator, as both shaders have it.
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

// poster.comp's Wall: from p inside the box along d, the wall reached and its normal, pointing into the box.
static glm::vec3 Wall(glm::vec3 p, glm::vec3 d, glm::vec3& n)
{
    const glm::vec3 ahead{d.x >= 0.f ? 1.f : -1.f, d.y >= 0.f ? 1.f : -1.f, d.z >= 0.f ? 1.f : -1.f};
    const glm::vec3 t = glm::abs((ahead - p) / d);
    const float nearest = std::min(t.x, std::min(t.y, t.z));
    n = t.x == nearest ? glm::vec3{-ahead.x, 0, 0} : t.y == nearest ? glm::vec3{0, -ahead.y, 0} : glm::vec3{0, 0, -ahead.z};
    return p + nearest * d;
}
// poster.comp's Path, with the mistakes of runs b01 (the survivors not divided), b03 (the test the wrong way round) and
// b04 (band D's first played wall) as switches; walls counts the walls reached.
enum class Roulette { Right, NotDivided, WrongWay };
static float Path(int ax, int ay, int band, uint32_t& rng, Roulette how, int sureD, int& walls)
{
    const int kLimit[4]{4, 64, 0, 0}, kSure[4]{0, 0, 0, sureD};
    glm::vec3 p{0.f};
    glm::vec3 d = glm::normalize(glm::vec3{(float(ax) + NextFloat(rng)) / 128.f - 0.5f, 0.5f - (float(ay) + NextFloat(rng)) / 128.f, -1.f});
    float radiance = 0.f, throughput = 1.f;
    for (int wall = 0; wall < 4096; ++wall)
    {
        glm::vec3 n;
        p = Wall(p, d, n);
        radiance += throughput * 0.1f;
        throughput *= 0.8f;
        ++walls;
        if (band < 2)
        {
            if (wall == kLimit[band])
                break;
        }
        else if (wall >= kSure[band])
        {
            const float u = NextFloat(rng);
            if (how == Roulette::WrongWay ? u < 0.8f : u >= 0.8f)
                break;
            if (how != Roulette::NotDivided)
                throughput /= 0.8f;
        }
        const float r1 = NextFloat(rng), r2 = NextFloat(rng);
        d = AboutNormal(glm::vec3{std::cos(2.f * kPi * r1) * std::sqrt(r2), std::sin(2.f * kPi * r1) * std::sqrt(r2), std::sqrt(1.f - r2)}, n);
    }
    return radiance;
}
// One band's top rows of the capture (frame 2, seed 142, 16 paths a pixel), as RunApps' checks read them: the mean
// and the spread of the stored means, the mean of the stored standard errors times 4, how many of those reach 1, and
// the walls a path.
struct BandValues { double mean, spread, errors, walls; int clipped; };
static BandValues Band(int band, Roulette how = Roulette::Right, int sureD = 3, bool overN = false)
{
    double sumMean = 0.0, sumMean2 = 0.0, sumErrors = 0.0, wallsAll = 0.0;
    int clipped = 0;
    for (int y = 0; y < 128; ++y)
        for (int x = 0; x < 128; ++x)
        {
            uint32_t rng = PixelRng(uint32_t(band * 128 + x), uint32_t(y), 512u, PcgHash(142u) + 2u);
            float sum = 0.f, squares = 0.f;
            int walls = 0;
            for (int s = 0; s < 16; ++s)
            {
                const float light = Path(x, y, band, rng, how, sureD, walls);
                sum += light;
                squares += light * light;
            }
            const float n = 16.f, mean = sum / n;
            const float variance = std::max(0.f, (squares - n * mean * mean) / (overN ? n : n - 1.f));
            const float error = std::sqrt(variance / n);
            if (4.f * error >= 1.f)
                ++clipped;
            const double m = Stored(mean);
            sumMean += m;
            sumMean2 += m * m;
            sumErrors += Stored(4.f * error);
            wallsAll += walls;
        }
    const double pixels = 128.0 * 128.0, mean = sumMean / pixels;
    return {mean, std::sqrt(std::max(0.0, sumMean2 / pixels - mean * mean)), sumErrors / pixels, wallsAll / pixels / 16.0, clipped};
}

// ================================================================ Part 1
TRACE(byhand_part1)
{
    // Step 1: 0.5 in all; after 4 bounces 0.336, a third missing; after 64, 0.4999997; the 65th wall under a millionth
    CHECK(Near(0.1 / (1.0 - 0.8), 0.5, 1e-12));
    CHECK(Near(0.1 * (1.0 - std::pow(0.8, 5.0)) / 0.2, 0.336, 0.0005) && Near((0.5 - 0.33616) / 0.5, 1.0 / 3.0, 0.006));
    CHECK(Near(0.1 * (1.0 - std::pow(0.8, 65.0)) / 0.2, 0.4999997, 0.00000006) && 0.1 * std::pow(0.8, 64.0) < 1e-6);
    // Step 2: 5 walls on average; the walls spread by sqrt(0.8) / 0.2 = 4.47; one path 0.447, 16 paths 0.112
    CHECK(Near(1.0 / (1.0 - 0.8), 5.0, 1e-12) && Near(std::sqrt(0.8) / 0.2, 4.47, 0.005));
    CHECK(Near(0.1 * std::sqrt(0.8) / 0.2, 0.447, 0.0005) && Near(0.1 * std::sqrt(0.8) / 0.2 / 4.0, 0.112, 0.0005));
    // band D: 4 sure walls 0.295; each later wall 0.0512, 0.512 of band C's 0.1; spread 0.057
    CHECK(Near(0.1 * (1.0 + 0.8 + 0.64 + 0.512), 0.295, 0.0005) && Near(0.1 * 0.512, 0.0512, 1e-9));
    CHECK(Near(0.512 * 0.1 * std::sqrt(0.8) / 0.2 / 4.0, 0.057, 0.0005));
    // Step 3: 86 and 127 of 255; band B 13 times band C's rays; the spreads fell four times
    CHECK(Near(Stored(0.33616), 0.3373, 0.00005) && Near(Stored(0.4999997), 0.4980, 0.00005));
    CHECK(Near(Stored(0.33616) * 255.0, 86.0, 1e-6) && Near(Stored(0.4999997) * 255.0, 127.0, 1e-6));
    CHECK(Near(65.00 / 5.02, 13.0, 0.06) && Near(0.1119 / 0.0279, 4.0, 0.02) && Near(0.0568 / 0.0142, 4.0, 0.001));
    // Step 4: not divided 0.278; divided by 0.2, 0.8 x 4 = 3.2 a wall; the wrong way round 0.125, 1.25 walls;
    // Step 2's figure: rays x spread squared 0.0629, 0.0485 (1 sure bounce), 0.0258, 0.0047
    CHECK(Near(0.8 * (0.8 / 0.2), 3.2, 1e-9) && Near(6.00 * 0.0899 * 0.0899, 0.0485, 0.00005));
    CHECK(Near(0.1 / (1.0 - 0.64), 0.278, 0.0005) && Near(0.1 / (1.0 - 0.2), 0.125, 1e-9) && Near(1.0 / 0.8, 1.25, 1e-12));
    CHECK(Near(5.02 * 0.1119 * 0.1119, 0.0629, 0.00005) && Near(7.99 * 0.0568 * 0.0568, 0.0258, 0.00005) &&
          Near(13.00 * 0.0190 * 0.0190, 0.0047, 0.00005));
    // Step 19's Deeper box, and At work: band C took about three and a half times band A's time, 3.5 to 3.6 (renders/times.out, frame 1 of each run)
    CHECK(Near(1.6534 / 0.4784, 3.5, 0.05) && Near(1.6686 / 0.4756, 3.5, 0.05) && Near(1.6674 / 0.4606, 3.6, 0.05));
    // Step 6: band A, 0.33616 exactly, is 85.7 levels: 86 to the nearest, 85 rounded down
    CHECK(Near(0.33616 * 255.0, 85.7, 0.05) && Near(std::floor(0.33616 * 255.0) / 255.0, 0.3333, 0.00005));
    CHECK(Near(1.0 / 255.0, 0.0040, 0.0001));
}

// ================================================================ Step 9
TRACE(step9)
{
    VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                           // the stand-in until Step 11 draws
    CHECK(grey.float32[0] == 0.1f && grey.float32[1] == 0.1f && grey.float32[2] == 0.1f && grey.float32[3] == 1.f);
    VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
    CHECK(whole.baseMipLevel == 0u && whole.levelCount == 1u && whole.baseArrayLayer == 0u && whole.layerCount == 1u);
    uint32_t samples = 16u, seed = 142u;                                       // the two options' defaults
    CHECK(samples == 16u && seed == 142u);
    uint32_t paths = 16u * samples;                                            // 256 a pixel: the checks run 16 frames
    CHECK(paths == 256u);
}

// ================================================================ Step 10
TRACE(step10)
{
    glm::vec3 c[4]{{0.f, 0.f, 0.f}, {2.f, 0.f, 0.f}, {2.f, 0.f, 2.f}, {0.f, 0.f, 2.f}};  // a square of side 2, its corners in order round it
    glm::vec3 first = glm::cross(c[1] - c[0], c[2] - c[0]);    // (0, -4, 0): corners 0, 1, 2; a triangle's area is half that length, 2
    CHECK(first == glm::vec3(0.f, -4.f, 0.f) && glm::length(first) / 2.f == 2.f);
    glm::vec3 second = glm::cross(c[2] - c[0], c[3] - c[0]);   // (0, -4, 0): corners 0, 2, 3; 2 more: the square's whole area, 4
    CHECK(second == glm::vec3(0.f, -4.f, 0.f) && glm::length(first) / 2.f + glm::length(second) / 2.f == 4.f);
    int face = 7 / 2;                                          // 3: triangle 7 is the second triangle of face 3, the right wall
    CHECK(face == 3 && 2 * 3 + 1 == 7);
    const glm::mat4 one{1.f};
    glm::mat4 ball = glm::scale(glm::translate(one, glm::vec3{0.3f, 0.45f, -0.35f}), glm::vec3{0.18f});  // the scale acts first
    glm::vec4 top = ball * glm::vec4{0.f, 1.f, 0.f, 1.f};      // (0.3, 0.63, -0.35): 0.18 above the light's centre
    CHECK(Near3(glm::vec3(top), 0.3, 0.63, -0.35, 1e-6) && top.w == 1.f);
}
TRACE(byhand_step10)
{
    // the corners across the square, (0,0), (2,0), (0,2), (2,2) in x and z, with the same indices: a quarter of the
    // square is in neither triangle and a quarter in both; what is missed is the quarter beside the edge from corner 1
    // to corner 3 (x = 2)
    const glm::vec2 c[4]{{0.f, 0.f}, {2.f, 0.f}, {0.f, 2.f}, {2.f, 2.f}};
    auto side = [](glm::vec2 p, glm::vec2 a, glm::vec2 b) { return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x); };
    auto inside = [&](glm::vec2 p, glm::vec2 a, glm::vec2 b, glm::vec2 d) {
        const float s1 = side(p, a, b), s2 = side(p, b, d), s3 = side(p, d, a);
        return !((s1 < 0.f || s2 < 0.f || s3 < 0.f) && (s1 > 0.f || s2 > 0.f || s3 > 0.f));
    };
    int neither = 0, both = 0, neitherBesideEdge = 0;
    for (int i = 0; i < 400; ++i)
        for (int j = 0; j < 400; ++j)
        {
            const glm::vec2 p{(i + 0.5f) / 200.f, (j + 0.25f) / 200.f};   // never on a diagonal
            const bool a = inside(p, c[0], c[1], c[2]), b = inside(p, c[0], c[2], c[3]);
            neither += !a && !b;
            both += a && b;
            neitherBesideEdge += !a && !b && p.x - 1.f > std::fabs(p.y - 1.f);   // nearer x = 2 than any other edge
        }
    CHECK(Near(neither / 160000.0, 0.25, 0.002) && Near(both / 160000.0, 0.25, 0.002) && neitherBesideEdge == neither);
    // the scale and the move swapped: the ball's centre lands at (0.054, 0.081, -0.063), 0.18 of where it belongs
    const glm::mat4 swapped = glm::translate(glm::scale(glm::mat4{1.f}, glm::vec3{0.18f}), glm::vec3{0.3f, 0.45f, -0.35f});
    CHECK(Near3(glm::vec3(swapped * glm::vec4{0.f, 0.f, 0.f, 1.f}), 0.054, 0.081, -0.063, 1e-6));
    // 12 triangles in the box; a vertex is 32 bytes
    CHECK(6 * 2 == 12 && 24 / 4 == 6);
}

// ================================================================ Step 11
TRACE(step11)
{
    Pipelines::DispatchSize groups = Pipelines::DispatchFor({512u, 256u, 1u}, {8u, 8u, 1u});            // 64 x 32 x 1 groups
    CHECK(groups.x == 64u && groups.y == 32u && groups.z == 1u);
    int panel = 396 / 256;                                                                               // 1: pixel (396, 222) is in the right panel
    CHECK(panel == 1);
    glm::vec2 screen = (glm::vec2{396.f - 256.f, 222.f} + 0.5f) / glm::vec2{256.f, 256.f} * 2.f - 1.f;  // (0.098, 0.738)
    CHECK(Near(screen.x, 0.098, 0.0005) && Near(screen.y, 0.738, 0.0005));
    glm::vec3 d = glm::normalize(glm::vec3{screen.x * 1.f, -screen.y * 1.f, -1.f});                     // (0.078, -0.592, -0.802): ahead and down
    CHECK(Near3(d, 0.078, -0.592, -0.802) && Near3(d, CameraA(396, 222).x, CameraA(396, 222).y, CameraA(396, 222).z, 1e-6));
    float t = (-1.f - -0.1f) / d.y;                                                                      // 1.52: to the floor, y = -1, from the eye's y, -0.1
    CHECK(Near(t, 1.52, 0.0005) && (-1.f - kEye.z) / d.z > t && (1.f - kEye.x) / d.x > t);   // the floor before the back or the right wall
    CHECK(Near((-1.f - kEye.z) / d.z, 2.39, 0.005));                                                     // the back wall, 2.39 away along the ray
    glm::vec3 p = glm::vec3{0.f, -0.1f, 0.92f} + t * d;                                                  // (0.119, -1, -0.299): on the floor, near the point under the ball
    CHECK(Near3(p, 0.119, -1.0, -0.299) && Near(p.x, 0.3, 0.2) && Near(p.z, -0.35, 0.06) && !OnStrip(p));
    glm::vec3 shown = 1.f - glm::exp(-0.25f * glm::vec3{0.9f});                                          // 0.2015 a channel: the floor, flat
    CHECK(Near3(shown, 0.2015, 0.2015, 0.2015, 0.00005));
}
TRACE(byhand_step11)
{
    // pixel (140, 222): the left panel, x 140 within it, the same ray as (396, 222)
    CHECK(140 / 256 == 0 && 396 - 256 == 140 && CameraA(140, 222) == CameraA(396, 222));
    // the flat floor stored: byte 51, 0.2000; the back wall, 0.92: byte 52, 0.2039 (renders/stepregions.out, step 11)
    CHECK(Near(Stored(1.0 - std::exp(-0.25 * 0.9)) * 255.0, 51.0, 1e-6) && Near(Stored(1.0 - std::exp(-0.25 * 0.9)), 0.2000, 0.00005));
    CHECK(Near(Stored(1.0 - std::exp(-0.25 * 0.92)) * 255.0, 52.0, 1e-6) && Near(Stored(1.0 - std::exp(-0.25 * 0.92)), 0.2039, 0.00005));
    CHECK(Near(1.0 - std::exp(-0.25 * 0.92), 0.2055, 0.00005) && Near(1.0 - std::exp(-0.25 * 0.9), 0.2015, 0.00005));
    // a panel's centre pixel looks at the back wall, at (0.008, -0.108, -1): the far end of the corridor
    const glm::vec3 centre = kEye + ((-1.f - kEye.z) / CameraA(128, 128).z) * CameraA(128, 128);
    CHECK(Near3(centre, 0.008, -0.108, -1.0, 0.0006));
    // strips: (0.98, -1, 0.5) is on one, (0.5, -1, 0.5) and (0.96, -1, 0.5) are not
    CHECK(OnStrip(glm::vec3{0.98f, -1.f, 0.5f}) && !OnStrip(glm::vec3{0.5f, -1.f, 0.5f}) && !OnStrip(glm::vec3{0.96f, -1.f, 0.5f}));
    // shown: 1 becomes 0.63; a strip (0.451, 0.699, 0.865); the ball white, byte 255 in every channel
    CHECK(Near(1.0 - std::exp(-1.0), 0.63, 0.005));
    CHECK(Near3(1.f - glm::exp(-glm::vec3{0.6f, 1.2f, 2.0f}), 0.451, 0.699, 0.865));
    const glm::vec3 ball = 1.f - glm::exp(-glm::vec3{14.f, 12.6f, 9.8f});
    CHECK(Stored(ball.x) == 1.0 && Stored(ball.y) == 1.0 && Stored(ball.z) == 1.0);
    // 16 bytes of push constants: three uint32_t and a float
    CHECK(3 * sizeof(uint32_t) + sizeof(float) == 16u);
}

// ================================================================ Step 12
TRACE(step12)
{
    glm::vec3 n{0.f, 1.f, 0.f}, f0{0.9f, 0.9f, 0.9f};                   // the floor's row of the tables; its roughness is 0.4
    glm::vec3 p{0.119f, -1.f, -0.299f}, v{-0.078f, 0.592f, 0.802f};     // Step 11's point, and the way back to the eye
    CHECK(Near3(p, (kEye + 1.52f * CameraA(396, 222)).x, -1.0, (kEye + 1.52f * CameraA(396, 222)).z, 0.0006));
    CHECK(Near3(v, -CameraA(396, 222).x, -CameraA(396, 222).y, -CameraA(396, 222).z, 0.0006));
    glm::vec3 centre{0.3f, 0.45f, -0.35f};                              // the ball, radius 0.18
    glm::vec3 outward = glm::normalize(p - centre);                     // from the centre to the point of the ball that faces p
    glm::vec3 toLight = centre + 0.18f * outward - p;
    float d2 = glm::dot(toLight, toLight);                              // 1.644: d is 1.282
    CHECK(Near(d2, 1.644, 0.0006) && Near(std::sqrt(d2), 1.282, 0.0006));
    glm::vec3 w = toLight / std::sqrt(d2);                              // (0.124, 0.992, -0.035): nearly straight up
    CHECK(Near3(w, 0.124, 0.992, -0.035));
    float cosTheta = glm::dot(n, w), cosLight = glm::dot(outward, -w);  // 0.992 at the floor, 1 at the ball
    CHECK(Near(cosTheta, 0.992, 0.0006) && Near(cosLight, 1.0, 1e-5));
    float pLight = d2 / (cosLight * 4.f * kPi * 0.18f * 0.18f);         // 4.04: d^2 over the ball's area, 0.407
    CHECK(Near(pLight, 4.04, 0.005) && Near(4.f * kPi * 0.18f * 0.18f, 0.407, 0.0005) && Near(pLight, PdfLight(d2, cosLight), 1e-5));
    float pLobe = PdfLobe(n, v, w, 0.4f);                               // 0.047: the rough floor's lobe seldom points there
    CHECK(Near(pLobe, 0.047, 0.0005));
    glm::vec3 fromLight = Brdf(n, v, w, f0, 0.4f) * glm::vec3{14.f, 12.6f, 9.8f} * cosTheta / (pLight + pLobe);  // (0.203, 0.183, 0.142)
    CHECK(Near3(fromLight, 0.203, 0.183, 0.142));
    float lightShare = pLight / (pLight + pLobe);                       // 0.989: the point on the ball carries this direction
    CHECK(Near(lightShare, 0.989, 0.0005));
    glm::vec3 throughput = Brdf(n, v, w, f0, 0.4f) * cosTheta / pLobe;  // (1.27, 1.27, 1.27): what the path carries on, had the lobe drawn w
    CHECK(Near3(throughput, 1.27, 1.27, 1.27, 0.005));
    glm::vec3 fromLobe = throughput * glm::vec3{14.f, 12.6f, 9.8f} * (pLobe / (pLobe + pLight));  // (0.203, 0.183, 0.142): the same light, by the lobe's route
    CHECK(Near3(fromLobe, 0.203, 0.183, 0.142) && Near3(fromLobe, fromLight.x, fromLight.y, fromLight.z, 1e-5));
}
TRACE(byhand_step12)
{
    // the two shares of one direction add up to 1; the lobe's is 0.011
    const glm::vec3 n{0.f, 1.f, 0.f}, p{0.119f, -1.f, -0.299f}, v{-0.078f, 0.592f, 0.802f}, centre{0.3f, 0.45f, -0.35f};
    const glm::vec3 outward = glm::normalize(p - centre), toLight = centre + 0.18f * outward - p;
    const float d2 = glm::dot(toLight, toLight);
    const glm::vec3 w = toLight / std::sqrt(d2);
    const float pLight = PdfLight(d2, glm::dot(outward, -w)), pLobe = PdfLobe(n, v, w, 0.4f);
    CHECK(Near(pLobe / (pLobe + pLight), 0.011, 0.0005) && Near(pLobe / (pLobe + pLight) + pLight / (pLobe + pLight), 1.0, 1e-6));
    // both counted in full, each over its own pdf: the direction counted twice, (0.205, 0.185, 0.144) from the light's
    // side alone where MIS gives (0.203, 0.183, 0.142) for both together
    const glm::vec3 f0{0.9f}, L{14.f, 12.6f, 9.8f};
    const glm::vec3 alone = Brdf(n, v, w, f0, 0.4f) * L * glm::dot(n, w) / pLight;
    CHECK(Near3(alone, 0.205, 0.185, 0.144));
    // the pixel that looks at the ball's image in the back wall: the wall met at (0.224, 0.311, -1); its mirror
    // direction meets the ball 0.489 away. The lobe's pdf at its peak, D(1) / (4 n.v): 24561 / (4 x 0.9715) = 6320;
    // the light's, 0.489^2 / 0.4072 = 0.587; the lobe's share 0.9999
    const glm::vec3 image{0.3f, 0.45f, -1.65f}, d = glm::normalize(image - kEye), nb{0.f, 0.f, 1.f};
    const glm::vec3 q = kEye + ((-1.f - kEye.z) / d.z) * d;
    CHECK(Near3(q, 0.224, 0.311, -1.0));
    const float t = glm::length(centre - q) - 0.18f;
    CHECK(Near(t, 0.489, 0.0005) && Near(glm::dot(-d, nb), 0.9715, 0.0001));
    CHECK(Near(24561.0 / 3.886, 6320.0, 1.0) && Near(4.0 * 0.9715, 3.886, 1e-9) && Near(0.489 * 0.489 / 0.4072, 0.587, 0.0005));
    CHECK(Near(4.0 * 3.14159265358979 * 0.18 * 0.18, 0.4072, 0.00005));
    CHECK(Near(1.0 / (3.14159265358979 * 0.0036 * 0.0036), 24561.0, 1.0));
    const double lobe = 1.0 / (3.14159265358979 * 0.0036 * 0.0036) / (4.0 * glm::dot(-d, nb)), light = t * t / (4.0 * 3.14159265358979 * 0.18 * 0.18);
    CHECK(Near(lobe, 6320.0, 1.0) && Near(light, 0.587, 0.0005) && Near(lobe / (lobe + light), 0.9999, 0.00005));
    CHECK(Near(PdfLight(t * t, 1.f), 0.587, 0.0005) && std::fabs(PdfLobe(nb, -d, glm::reflect(d, nb), 0.06f) / lobe - 1.0) < 0.025);
    // a point on the ball's far side: cos(theta') below 0, PdfLight 0
    CHECK(PdfLight(1.f, -0.2f) == 0.f && PdfLight(1.f, 0.f) == 0.f);
    // d for d^2 in the light's pdf: at d 1.282 the pdf is 1.282 times too small
    CHECK(Near(std::sqrt(1.644) , 1.282, 0.0005));
}

// ================================================================ Step 13
TRACE(step13)
{
    glm::vec3 throughput = glm::vec3{0.95f, 0.75f, 0.45f} * glm::vec3{0.5f, 0.75f, 0.95f} * glm::vec3{0.9f};  // (0.428, 0.506, 0.385): the gold wall, the blue wall, the ceiling: each kF0
    CHECK(Near3(throughput, 0.428, 0.506, 0.385));
    float survive = throughput.g;                              // 0.506: its largest channel, and below the cap, 0.95
    CHECK(Near(survive, 0.506, 0.0005) && survive == std::min(std::max(throughput.r, std::max(throughput.g, throughput.b)), 0.95f));
    glm::vec3 after = throughput / survive;                    // (0.844, 1, 0.760): what a path that goes on carries
    CHECK(Near3(after, 0.844, 1.0, 0.760));
    glm::vec3 average = survive * after;                       // (0.428, 0.506, 0.385): survivors times their chance, the throughput before
    CHECK(Near3(average, throughput.x, throughput.y, throughput.z, 1e-6));
}
TRACE(byhand_step13)
{
    // the questions: a chance, a cap, a division, the walls a path reaches
    auto chance = [](glm::vec3 t) { return std::min(std::max(t.r, std::max(t.g, t.b)), 0.95f); };
    CHECK(chance(glm::vec3{0.2f, 0.6f, 0.3f}) == 0.6f);
    CHECK(chance(glm::vec3{1.3f, 1.1f, 0.9f}) == 0.95f);
    CHECK(Near((glm::vec3{0.2f, 0.6f, 0.3f} / 0.6f).g, 1.0, 1e-6) && Near((glm::vec3{0.2f, 0.6f, 0.3f} / 0.6f).r, 0.333, 0.0005));
    CHECK(Near(3.0 + 0.9 / (1.0 - 0.9), 12.0, 1e-9));
    // three white mirrors head on, 0.92 each: 0.779
    CHECK(Near(0.92 * 0.92 * 0.92, 0.779, 0.0005));
    // the guard: 0.95^253 is about 2 in a million
    CHECK(Near(std::pow(0.95, 253.0), 2.3e-6, 0.05e-6));
    // divided by the chance of ending: at this wall, 1 - 0.506, 1.02 times too much; at the cap, 0.05, 19 times
    CHECK(Near(0.506 / (1.0 - 0.506), 1.02, 0.005) && Near(0.95 / (1.0 - 0.95), 19.0, 1e-9));
    // the cap: (1.3, 1.1, 0.9) over 0.95 is (1.37, 1.16, 0.95); 3 sure walls and a chance of 0.95: 22 walls
    CHECK(Near3(glm::vec3{1.3f, 1.1f, 0.9f} / 0.95f, 1.37, 1.16, 0.95, 0.005) && Near(3.0 + 0.95 / 0.05, 22.0, 1e-9));
}

// ================================================================ Step 14
TRACE(step14)
{
    PathTracing::AccumulationState state;
    PathTracing::AccumulationKey picture;                      // the camera, the extent, the sure walls: the same every frame
    picture.extent = {512u, 256u};
    picture.maxBounces = 3u;
    PathTracing::AccumulationStep first = PathTracing::NextAccumulationFrame(state, picture, 16u);   // a reset, weight 1: frame 0 is the average
    CHECK(first.reset && first.weight == 1.f && first.frame == 0u);
    PathTracing::AccumulationStep second = PathTracing::NextAccumulationFrame(state, picture, 16u);  // no reset, weight 0.5: 16 of 32 paths
    CHECK(!second.reset && second.weight == 0.5f && second.frame == 1u);
    PathTracing::AccumulationStep third = PathTracing::NextAccumulationFrame(state, picture, 16u);   // weight 0.3333: 16 of 48
    CHECK(!third.reset && Near(third.weight, 0.3333, 0.00005) && state.samples == 48u && state.frames == 3u);
    float average = 0.4f;                                      // a pixel after frame 0, say
    average = average + (0.8f - average) * second.weight;      // 0.6: frame 1's estimate, 0.8, counts a half
    CHECK(Near(average, 0.6, 1e-6));
    average = average + (0.3f - average) * third.weight;       // 0.5: the mean of 0.4, 0.8 and 0.3
    CHECK(Near(average, 0.5, 1e-6) && Near((0.4 + 0.8 + 0.3) / 3.0, 0.5, 1e-9));
}
TRACE(byhand_step14)
{
    // frame 15's weight: 16 of 256, 0.0625; 16 frames of 16 paths are 256, a quarter of one frame's noise
    PathTracing::AccumulationState state;
    PathTracing::AccumulationKey key;
    key.extent = {512u, 256u};
    key.maxBounces = 3u;
    PathTracing::AccumulationStep step{};
    for (int frame = 0; frame < 16; ++frame)
        step = PathTracing::NextAccumulationFrame(state, key, 16u);
    CHECK(step.weight == 0.0625f && !step.reset && state.samples == 256u && Near(1.0 / std::sqrt(16.0), 0.25, 1e-12));
    // the key's scene version set to the frame's number: every frame a reset, weight 1
    PathTracing::AccumulationState other;
    for (uint64_t frame = 0; frame < 3u; ++frame)
    {
        key.sceneVersion = frame;
        const PathTracing::AccumulationStep s = PathTracing::NextAccumulationFrame(other, key, 16u);
        CHECK(s.reset && s.weight == 1.f);
    }
    // called twice in frame 0: the second call is no reset, weight 0.5
    PathTracing::AccumulationState twice;
    key.sceneVersion = 0u;
    (void)PathTracing::NextAccumulationFrame(twice, key, 16u);
    const PathTracing::AccumulationStep used = PathTracing::NextAccumulationFrame(twice, key, 16u);
    CHECK(!used.reset && used.weight == 0.5f);
    // the update the wrong way round, at frame 15: the last frame counts 15 / 16
    CHECK(Near(1.0 - 0.0625, 15.0 / 16.0, 1e-12));
    // the spread fell from 0.1945 to 0.0766: 2.5 times, not 4
    CHECK(Near(0.1945 / 0.0766, 2.5, 0.05));
}

// ================================================================ Step 16
TRACE(step16)
{
    glm::vec3 d = glm::normalize(glm::vec3{(100.f + 0.5f) / 128.f - 0.5f, 0.5f - (20.f + 0.5f) / 128.f, -1.f});  // place (100, 20), its centre: (0.261, 0.311, -0.914)
    CHECK(Near3(d, 0.261, 0.311, -0.914));
    glm::vec3 n;
    glm::vec3 first = Wall(glm::vec3{0.f}, d, n);                    // (0.285, 0.340, -1): the back wall, 1.094 away; n is (0, 0, 1), into the box
    CHECK(Near3(first, 0.285, 0.340, -1.0) && Near(glm::length(first), 1.094, 0.0005) && n == glm::vec3(0.f, 0.f, 1.f));
    glm::vec3 second = Wall(first, glm::vec3{0.6f, 0.f, 0.8f}, n);   // (1, 0.340, -0.047): the right wall, 1.191 on; n is (-1, 0, 0)
    CHECK(Near3(second, 1.0, 0.340, -0.047) && Near(glm::length(second - first), 1.191, 0.0005) && n == glm::vec3(-1.f, 0.f, 0.f));
    float bandA = 0.1f * (1.f + 0.8f + 0.64f + 0.512f + 0.4096f);    // 0.3362: walls 0 to 4, whichever walls they are
    CHECK(Near(bandA, 0.3362, 0.00005));
    float stored = std::round(bandA * 255.f) / 255.f;                // 0.3373: 85.7 of 255, stored as 86
    CHECK(Near(stored, 0.3373, 0.00005) && Near(bandA * 255.f, 85.7, 0.05));
}
TRACE(byhand_step16)
{
    // 128 by 320 invocations a band: 16 by 40 groups; 24 bytes of push constants
    const Pipelines::DispatchSize groups = Pipelines::DispatchFor({128u, 320u, 1u}, {8u, 8u, 1u});
    CHECK(groups.x == 16u && groups.y == 40u && groups.z == 1u && 5 * sizeof(uint32_t) + sizeof(float) == 24u);
    // the 0 in d: an infinite distance on y, never the nearest
    const glm::vec3 t = glm::abs((glm::vec3{1.f} - glm::vec3{0.285f, 0.340f, -1.f}) / glm::vec3{0.6f, 0.f, 0.8f});
    CHECK(std::isinf(t.y) && Near(t.x, 1.191, 0.001) && Near(t.z, 2.5, 1e-5));
    // band B: 0.4999997, stored as 127 of 255, 0.4980; ending a wall early or late in band A: 0.2952 or 0.3689
    CHECK(Near(Stored(0.1 * (1.0 - std::pow(0.8, 65.0)) / 0.2), 0.4980, 0.00005));
    CHECK(Near(0.1 * (1.0 - std::pow(0.8, 4.0)) / 0.2, 0.2952, 0.00005) && Near(0.1 * (1.0 - std::pow(0.8, 6.0)) / 0.2, 0.3689, 0.00005));
    // 16 paths added, not averaged: 16 x 0.336 = 5.4, stored as white
    CHECK(Near(16.0 * 0.33616, 5.4, 0.03) && Stored(16.0 * 0.33616) == 1.0);
    // the rows under the paths: 0.08 is byte 20, 0.0784; Step 15's clear, 0.1, byte 26, 0.1020
    CHECK(Near(Stored(0.08), 0.0784, 0.00005) && Near(Stored(0.08) * 255.0, 20.0, 1e-6) && Near(Stored(0.1), 0.1020, 0.00005));
    // cosine-weighted: f cos / pdf is the albedo, (0.8 / pi) cos / (cos / pi)
    CHECK(Near((0.8 / 3.14159265358979) * 0.37 / (0.37 / 3.14159265358979), 0.8, 1e-12));
    // the bands as this step leaves them, on the CPU: A 0.3373 and B 0.4980, no spread; 5 and 65 walls a path
    const BandValues a = Band(0), b = Band(1);
    CHECK(Near(a.mean, 0.3373, 0.00005) && a.spread < 1e-6 && Near(a.walls, 5.0, 1e-9));
    CHECK(Near(b.mean, 0.4980, 0.00005) && b.spread < 1e-6 && Near(b.walls, 65.0, 1e-9));
}

// ================================================================ Step 17
TRACE(step17)
{
    float albedo = 0.8f, survive = 0.8f;
    float carried = albedo / survive;                          // 1: a path that goes on carries what it carried before the wall
    CHECK(carried == 1.f);
    float threeWalls = 3.f * 0.1f * carried;                   // 0.3: a band C path that ends at its third wall, 0.1 from each
    CHECK(Near(threeWalls, 0.3, 1e-6));
    float walls = 1.f / (1.f - survive);                       // 5: the first wall, then each next one with the chance 0.8
    CHECK(Near(walls, 5.0, 1e-5));
    float meanC = 0.1f * walls;                                // 0.5: right on average, with no limit
    CHECK(Near(meanC, 0.5, 1e-6));
    float sure = 0.1f * (1.f + 0.8f + 0.64f + 0.512f);         // 0.2952: band D's walls 0 to 3, the same for every path
    CHECK(Near(sure, 0.2952, 0.00005));
    float each = 0.1f * 0.512f * carried;                      // 0.0512: what each wall after them adds
    CHECK(Near(each, 0.0512, 1e-6));
    float meanD = sure + each * survive / (1.f - survive);     // 0.5: 4 more walls on average
    CHECK(Near(meanD, 0.5, 1e-5) && Near(survive / (1.f - survive), 4.0, 1e-5));
}
TRACE(byhand_step17)
{
    // the questions: 1.2 at twelve walls; band D at its sixth wall 0.3976, 8 walls on average, 0.2952 at the least;
    // then Step 4's two sums again: not divided 0.278; the wrong way round 0.125
    CHECK(Near(4.0 + 0.8 / (1.0 - 0.8), 8.0, 1e-9) && Near(0.1 * (1.0 + 0.8 + 0.64 + 0.512), 0.2952, 1e-9));
    CHECK(Near(12 * 0.1, 1.2, 1e-9) && Near(0.2952 + 2 * 0.0512, 0.3976, 1e-9));
    CHECK(Near(0.1 / (1.0 - 0.8 * 0.8), 0.278, 0.0005) && Near(0.1 / (1.0 - 0.2), 0.125, 1e-9));
    // one path's spread 0.447; 16 paths 0.112; band D 0.512 of it, 0.057
    CHECK(Near(0.1 * std::sqrt(0.8) / 0.2, 0.447, 0.0005) && Near(0.1 * std::sqrt(0.8) / 0.2 / 4.0, 0.112, 0.0005) &&
          Near(0.512 * 0.112, 0.057, 0.0005));
    // divided by 0.2: a path that goes on carries 4 times its share; each wall counts 0.8 x 4 = 3.2 times the one before
    CHECK(Near(0.8 * 0.8 / 0.2, 3.2, 1e-9) && Near(0.8 / 0.2, 4.0, 1e-9));
    // a limit of 64 kept beside the roulette cuts a path with the chance 0.8^64, about 6 in 10 million
    CHECK(Near(std::pow(0.8, 64.0), 6.3e-7, 0.05e-7));
    // band D's first roulette, were the chance taken from the throughput: 0.41, then 0.8
    CHECK(Near(std::pow(0.8, 4.0), 0.41, 0.0005));
    // the top rows on the CPU, as the capture: C 0.5001 with a spread of 0.1128 at 5.00 walls a path; D 0.5001, 0.0570, 8.00
    const BandValues c = Band(2), d = Band(3);
    CHECK(Near(c.mean, 0.5001, 0.00005) && Near(c.spread, 0.1128, 0.00005) && Near(c.walls, 5.00, 0.005));
    CHECK(Near(d.mean, 0.5001, 0.00005) && Near(d.spread, 0.0570, 0.00005) && Near(d.walls, 8.00, 0.005));
    // not divided: 0.2779 and 0.3863 (run b01); the wrong way round: 0.1248 and 0.3083 (b03); band D with 1 sure
    // bounce: spread 0.0896, standard errors 0.3398 (b04)
    const BandValues c1 = Band(2, Roulette::NotDivided), d1 = Band(3, Roulette::NotDivided);
    CHECK(Near(c1.mean, 0.2779, 0.00005) && Near(d1.mean, 0.3863, 0.00005));
    const BandValues c3 = Band(2, Roulette::WrongWay), d3 = Band(3, Roulette::WrongWay);
    CHECK(Near(c3.mean, 0.1248, 0.00005) && Near(d3.mean, 0.3083, 0.00005) && Near(c3.walls, 1.25, 0.005));
    const BandValues d4 = Band(3, Roulette::Right, 1);
    CHECK(Near(d4.spread, 0.0896, 0.00005) && Near(d4.errors, 0.3398, 0.00005));
}

// ================================================================ Step 18
TRACE(step18)
{
    float x[4]{0.1f, 0.2f, 0.6f, 0.3f};                        // four paths' light (the app takes 16)
    float sum = x[0] + x[1] + x[2] + x[3];                     // 1.2
    CHECK(Near(sum, 1.2, 1e-6));
    float squares = x[0] * x[0] + x[1] * x[1] + x[2] * x[2] + x[3] * x[3];  // 0.5
    CHECK(Near(squares, 0.5, 1e-6));
    float n = 4.f, mean = sum / n;                             // 0.3
    CHECK(Near(mean, 0.3, 1e-6));
    float variance = (squares - n * mean * mean) / (n - 1.f);  // 0.0467: 0.14 over 3
    CHECK(Near(variance, 0.0467, 0.00005) && Near(squares - n * mean * mean, 0.14, 1e-6));
    float error = std::sqrt(variance / n);                     // 0.108: how far a mean of four such paths strays
    CHECK(Near(error, 0.108, 0.0005));
    float stored = 4.f * error;                                // 0.432: the grey 128 rows below
    CHECK(Near(stored, 0.432, 0.0005));
}
TRACE(byhand_step18)
{
    // the questions: all alike, 0; 8 paths of 0.1 and 8 of 0.5: variance 0.0427, error 0.0516; over n: 0.968 of it
    CHECK(16 * 0.336 * 0.336 - 16 * 0.336 * 0.336 == 0.0);
    const double variance = (8 * 0.1 * 0.1 + 8 * 0.5 * 0.5 - 16 * 0.3 * 0.3) / 15.0;
    CHECK(Near(variance, 0.0427, 0.00005) && Near(std::sqrt(variance / 16.0), 0.0516, 0.00005));
    CHECK(Near(std::sqrt(15.0 / 16.0), 0.968, 0.0005) && Near(0.4092 / 0.4226, 0.968, 0.0005));
    // 64 paths for 16: half the error
    CHECK(Near(std::sqrt(16.0 / 64.0), 0.5, 1e-12));
    // what the middle rows read against the band's spread: 0.4226 / 4 = 0.106 and 0.2173 / 4 = 0.054
    CHECK(Near(0.4226 / 4.0, 0.106, 0.0005) && Near(0.2173 / 4.0, 0.054, 0.0005));
    // without the square root of n, 4 times as large; band A with the mean not taken off: 0.3490 as stored
    CHECK(Near(std::sqrt(16.0), 4.0, 1e-12));
    CHECK(Near(Stored(4.0 * std::sqrt(16.0 * 0.33616 * 0.33616 / 15.0 / 16.0)), 0.3490, 0.00005));
    // the middle rows on the CPU, as the capture: C 0.4226, 45 pixels of 16384 at 1 or more (renders/bars.out counts 45
    // white in the capture itself); D 0.2173; A and B 0
    const BandValues a = Band(0), b = Band(1), c = Band(2), d = Band(3);
    CHECK(a.errors == 0.0 && b.errors == 0.0);
    CHECK(Near(c.errors, 0.4226, 0.00005) && c.clipped == 45 && Near(d.errors, 0.2173, 0.00005) && d.clipped == 0);
    // the variance over n: 0.4092 (run b08)
    CHECK(Near(Band(2, Roulette::Right, 3, true).errors, 0.4092, 0.00005));
}

// ================================================================ Step 19
TRACE(step19)
{
    double whole = 478400.0 + 4582100.0 + 1653400.0 + 1821700.0;   // 8535600 ns: the four bands in frame 1; region 4 holds them all
    CHECK(whole == 8535600.0);
    std::vector<std::string> fine = Profiling::ValidateTimings({{"band C", 1653400.0}}, whole);    // empty: a time, inside region 4's
    CHECK(fine.empty());
    std::vector<std::string> none = Profiling::ValidateTimings({{"band C", 0.0}}, whole);          // one problem: 0 ns is not a time
    CHECK(none.size() == 1u);
    std::vector<std::string> over = Profiling::ValidateTimings({{"band C", 2.0 * whole}}, whole);  // one problem: longer than region 4
    CHECK(over.size() == 1u);
    float share = float(1653400.0 / 4582100.0);                    // 0.361: band C's time over band B's, the longest
    CHECK(Near(share, 0.361, 0.0005));
    float length = share * 112.f;                                  // 40.4: the bar covers x - 8 from 0 to 40, 41 pixels
    CHECK(Near(length, 40.4, 0.05) && float(40) < length && !(float(41) < length));
    bool dark = !(float(92 - 8) < share * 112.f);                  // true: x = 92, three quarters along, is past the bar's end
    CHECK(dark && Near(84.0 / 112.0, 0.75, 1e-12));
}
TRACE(byhand_step19)
{
    // band A's share 0.104, 12 pixels; band D's 0.398, 45 pixels
    CHECK(Near(478400.0 / 4582100.0, 0.104, 0.0005) && std::ceil(478400.0 / 4582100.0 * 112.0) == 12.0);
    CHECK(Near(1821700.0 / 4582100.0, 0.398, 0.0005) && std::ceil(1821700.0 / 4582100.0 * 112.0) == 45.0);
    // frame 0's times shown instead: band A 16.5274 ms the longest, band B's share 0.277, its bar 32 pixels, dark at x = 115
    CHECK(Near(4580900.0 / 16527400.0, 0.277, 0.0005) && std::ceil(4580900.0 / 16527400.0 * 112.0) == 32.0 &&
          !(float(115 - 8) < float(4580900.0 / 16527400.0) * 112.f));
    // band B's own bar: share 1, lit from x = 8 to x = 119, so pixel x = 115 of its band (243 of the picture) is lit
    CHECK(float(119 - 8) < 1.f * 112.f && !(float(120 - 8) < 1.f * 112.f) && 243 - 128 == 115 && 264 - 256 == 8 && 348 - 256 == 92);
    // over the shortest band's time: every share 1 or more, every bar to the end
    CHECK(1653400.0 / 478400.0 > 1.0 && 4582100.0 / 478400.0 > 1.0);
    // a region that ended before it began: a negative time, flagged
    CHECK(Profiling::ValidateTimings({{"band C", -1653400.0}}, 8535600.0).size() == 1u);
    // the colours as stored: orange (242, 153, 38), red (217, 26, 26), the dark grey 20
    CHECK(Stored(0.95) * 255.0 == 242.0 && Stored(0.6) * 255.0 == 153.0 && Stored(0.15) * 255.0 == 38.0);
    CHECK(Stored(0.85) * 255.0 == 217.0 && Stored(0.1) * 255.0 == 26.0 && Stored(0.08) * 255.0 == 20.0);
    // 5 regions: bands 0 to 3 and the four together
    CHECK(4 + 1 == 5);
}
