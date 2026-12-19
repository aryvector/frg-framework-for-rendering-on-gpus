// Lesson 137's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 137 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Pipelines::DispatchFor) and
// glm, and work the apps' arithmetic as the READMEs and the answer's shaders give it, in C++: App A's hash, numbers,
// basis, sky and BRDF (glossy.comp), its camera ray and hit, one uniform and one lobe sample; App B's sky, the map's
// texels and weights, the prefix sums and the two searches (rows.comp, marginal.comp, picture.comp), in doubles as
// renders/share.py works them. What the apps do with each mistake is measured by renders/appvariants.py, not here:
// the byhand_ traces check the arithmetic of the By-hand answers, the @question numbers and Part 1's numbers.
#include <Pipelines/Compute.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

using namespace FRG;

static const float kPi = 3.14159265358979f;
static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static bool Near3(glm::vec3 v, double x, double y, double z, double tol = 0.0006)
{
    return Near(v.x, x, tol) && Near(v.y, y, tol) && Near(v.z, z, tol);
}
static long Byte(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded
static double Deg(double radians) { return radians * 180.0 / 3.14159265358979; }

// ---------------------------------------------------------------- App A's shader, in C++ (glossy.comp, the README)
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
    return float(state >> 8) * (1.0f / 16777216.0f);
}
static glm::vec3 AboutNormal(glm::vec3 local, glm::vec3 n)
{
    const float s = n.z >= 0.f ? 1.f : -1.f, a = -1.f / (s + n.z), b = n.x * n.y * a;
    const glm::vec3 tangent{1.f + s * n.x * n.x * a, s * b, -s * n.x}, other{b, s + n.y * n.y * a, -n.y};
    return local.x * tangent + local.y * other + local.z * n;
}
static glm::vec3 Around(float cosTheta, float phi, glm::vec3 n)
{
    const float sinTheta = std::sqrt(std::max(0.f, 1.f - cosTheta * cosTheta));
    return AboutNormal({std::cos(phi) * sinTheta, std::sin(phi) * sinTheta, cosTheta}, n);
}
static const float kRoughness = 0.35f;
static const glm::vec3 kF0{1.00f, 0.71f, 0.29f};
static glm::vec3 Sky(glm::vec3 d)
{
    const glm::vec3 ground{0.30f, 0.24f, 0.18f}, horizon{1.00f, 0.97f, 0.90f}, zenith{0.35f, 0.55f, 0.95f};
    glm::vec3 light = d.y < 0.f ? ground : glm::mix(horizon, zenith, std::sqrt(d.y));
    if (glm::dot(d, glm::normalize(glm::vec3{-0.45f, 0.55f, 0.70f})) > 0.985f)
        light += glm::vec3{6.0f, 5.6f, 4.8f};
    return light;
}
static float D(float nh)
{
    const float a = kRoughness * kRoughness, d = nh * nh * (a * a - 1.f) + 1.f;
    return a * a / (kPi * d * d);
}
static float G1(float c)
{
    const float k = (kRoughness + 1.f) * (kRoughness + 1.f) / 8.f;
    return c / (c * (1.f - k) + k);
}
static glm::vec3 Brdf(glm::vec3 n, glm::vec3 v, glm::vec3 l)
{
    const glm::vec3 h = glm::normalize(v + l);
    const float nl = std::max(glm::dot(n, l), 0.f), nv = std::max(glm::dot(n, v), 0.f);
    const float nh = std::max(glm::dot(n, h), 0.f), hv = std::max(glm::dot(h, v), 0.f);
    const glm::vec3 f = kF0 + (1.f - kF0) * std::pow(1.f - hv, 5.f);
    return D(nh) * G1(nl) * G1(nv) * f / std::max(0.001f, 4.f * nl * nv);
}
// App A's camera (glossy.comp) for pixel (x, y) of 768 x 256: the ray, and on a hit the normal and v.
struct Hit { glm::vec3 ray, n, v; float disc; };
static Hit Camera(int x, int y)
{
    const int panel = x / 256;
    const glm::vec2 screen = (glm::vec2{float(x - panel * 256), float(y)} + 0.5f) / 256.f * 2.f - 1.f;
    const glm::vec3 ray = glm::normalize(glm::vec3{screen.x * 0.32f, -screen.y * 0.32f, -1.f});
    const glm::vec3 eye{0.f, 0.f, 4.f};
    const float b = glm::dot(eye, ray), c = glm::dot(eye, eye) - 1.f;
    Hit h{ray, {}, -ray, b * b - c};
    if (h.disc >= 0.f)
        h.n = glm::normalize(eye + (-b - std::sqrt(b * b - c)) * ray);
    return h;
}

// ---------------------------------------------------------------- App B's map, in C++ (rows.comp, marginal.comp)
static glm::vec3 Sunset(glm::vec3 d)
{
    const glm::vec3 ground{0.20f, 0.17f, 0.14f}, horizon{1.00f, 0.62f, 0.35f}, zenith{0.10f, 0.20f, 0.50f};
    glm::vec3 light = d.y < 0.f ? ground : glm::mix(horizon, zenith, std::sqrt(d.y));
    if (glm::dot(d, glm::normalize(glm::vec3{-0.90f, 0.20f, 0.30f})) > 0.9962f)
        light += glm::vec3{100.0f, 75.0f, 45.0f};
    return light;
}
// The map's weights, the rows' sums over each row's total and the marginal's over the map's, in doubles.
static std::vector<float> weights(256u * 128u), rowsCdf(256u * 128u), marginalCdf(128u);
static float total = 0.f;
static int sunTexels = 0;
static double sunWeight = 0.0, sunSolid = 0.0;
static bool MakeMap()
{
    const double pi = 3.14159265358979, sun[3] = {-0.90, 0.20, 0.30};
    const double sl = std::sqrt(sun[0] * sun[0] + sun[1] * sun[1] + sun[2] * sun[2]);
    std::vector<double> w(256u * 128u), rowTotal(128u);
    double all = 0.0;
    for (uint32_t r = 0; r < 128u; ++r)
        for (uint32_t c = 0; c < 256u; ++c)
        {
            const double theta = pi * (r + 0.5) / 128.0, phi = 2.0 * pi * (c + 0.5) / 256.0;
            const double d[3] = {std::sin(theta) * std::cos(phi), std::cos(theta), std::sin(theta) * std::sin(phi)};
            double light[3];
            const double g[3] = {0.20, 0.17, 0.14}, ho[3] = {1.00, 0.62, 0.35}, z[3] = {0.10, 0.20, 0.50};
            const double t = d[1] < 0.0 ? 0.0 : std::sqrt(d[1]);
            for (int i = 0; i < 3; ++i)
                light[i] = d[1] < 0.0 ? g[i] : ho[i] * (1.0 - t) + z[i] * t;
            const bool inSun = (d[0] * sun[0] + d[1] * sun[1] + d[2] * sun[2]) / sl > 0.9962;
            if (inSun)
            {
                light[0] += 100.0; light[1] += 75.0; light[2] += 45.0;
            }
            const double weight = (light[0] * 0.2126 + light[1] * 0.7152 + light[2] * 0.0722) * std::sin(theta);
            w[r * 256u + c] = weight;
            rowTotal[r] += weight;
            all += weight;
            if (inSun)
            {
                ++sunTexels;
                sunWeight += weight;
                sunSolid += (2.0 * pi / 256.0) * (std::cos(pi * r / 128.0) - std::cos(pi * (r + 1) / 128.0));
            }
        }
    double rows = 0.0;
    for (uint32_t r = 0; r < 128u; ++r)
    {
        double running = 0.0;
        for (uint32_t c = 0; c < 256u; ++c)
        {
            running += w[r * 256u + c];
            weights[r * 256u + c] = float(w[r * 256u + c]);
            rowsCdf[r * 256u + c] = float(running / rowTotal[r]);
        }
        rows += rowTotal[r];
        marginalCdf[r] = float(rows / all);
    }
    total = float(all);
    return true;
}
static const bool kMapMade = MakeMap();
// picture.comp's two binary searches.
static uint32_t FindRow(float u)
{
    uint32_t low = 0u, high = 127u;
    while (low < high)
    {
        const uint32_t middle = (low + high) / 2u;
        if (marginalCdf[middle] > u) high = middle; else low = middle + 1u;
    }
    return low;
}
static uint32_t FindColumn(uint32_t row, float u)
{
    uint32_t low = 0u, high = 255u;
    while (low < high)
    {
        const uint32_t middle = (low + high) / 2u;
        if (rowsCdf[row * 256u + middle] > u) high = middle; else low = middle + 1u;
    }
    return low;
}
// One round of Lesson 58's prefix sum: each entry adds the one d to its left as it was before the round.
template <size_t N>
static void Round(std::array<float, N>& running, size_t d)
{
    const std::array<float, N> before = running;
    for (size_t i = 0; i < N; ++i)
        running[i] += i >= d ? before[i - d] : 0.f;
}

// ================================================================ Part 1 (Steps 1 to 4, Step 5's numbers)
TRACE(byhand_part1)
{
    const double rho = 0.25, n = 64.0, exact = rho * (n + 2.0) / (n + 3.0);
    CHECK(Near(exact, 0.2463, 0.00005) && Near(exact * 255.0, 62.8, 0.05));
    // one sample's spread: cosine-weighted, rho (n + 2) / 2 cos^65; the lobe's, rho (n + 2) / (n + 1) cos^2
    const double varCos = std::pow(rho * (n + 2.0) / 2.0, 2) * 2.0 / (2.0 * n + 4.0) - exact * exact;
    const double varLobe = std::pow(rho * (n + 2.0) / (n + 1.0), 2) * (n + 1.0) / (n + 5.0) - exact * exact;
    CHECK(Near(std::sqrt(varCos), 0.985, 0.0005) && Near(std::sqrt(varLobe), 0.0074, 0.00005));
    CHECK(Near(std::sqrt(varCos / varLobe), 134.0, 0.5) && Near(varCos / varLobe, 18000.0, 100.0));
    CHECK(Near(std::sqrt(varCos) / 16.0, 0.0616, 0.00005) && Near(std::sqrt(varLobe) / 16.0, 0.00046, 0.000005));
    CHECK(Near(0.00046 * 255.0, 0.12, 0.005));
    // half the integrand's peak, cos^66 = 0.5, and the share within 15 degrees, 1 - cos(15)^67
    CHECK(Near(Deg(std::acos(std::pow(0.5, 1.0 / 66.0))), 8.3, 0.05));
    CHECK(Near(1.0 - std::pow(std::cos(15.0 * 3.14159265358979 / 180.0), 67.0), 0.90, 0.005));
    int within = 0;   // 16 evenly spaced cosine-weighted directions: sin^2(theta) = u
    for (int i = 0; i < 16; ++i)
        within += (i + 0.5) / 16.0 < std::pow(std::sin(15.0 * 3.14159265358979 / 180.0), 2) ? 1 : 0;
    CHECK(within == 1);
    // the figures: 8.25 cos(20 degrees)^65; a lobe sample, rho (n + 2) / (n + 1) cos^2, nine in ten with cos^65 > 0.1
    CHECK(Near(8.25 * std::pow(std::cos(20.0 * 3.14159265358979 / 180.0), 65.0), 0.14, 0.005));
    const double top = rho * (n + 2.0) / (n + 1.0);
    CHECK(Near(top, 0.254, 0.0005) && Near(top * std::pow(0.1, 2.0 / (n + 1.0)), 0.236, 0.001));
    int fromLobe = 0;   // 16 evenly spaced lobe directions: cos(theta)^(n + 1) = u
    for (int i = 0; i < 16; ++i)
        fromLobe += (i + 0.5) / 16.0 > std::pow(std::cos(15.0 * 3.14159265358979 / 180.0), n + 1.0) ? 1 : 0;
    CHECK(fromLobe == 14);
    // Step 4: a lobe direction divided by the cosine pdf averages 8.25 x 65 / 130; the pdf without (n + 1) / (2 pi)
    CHECK(Near(8.25 * 65.0 / 130.0, 4.125, 1e-9) && Near(4.125 / exact, 17.0, 0.5));
    CHECK(Near(65.0 / (2.0 * 3.14159265358979), 10.0, 0.5) && Near(65.0 / 64.0, 1.016, 0.0005));
    CHECK(Near(rho * (n + 2.0) / (n + 1.0) * (n + 1.0) / (n + 2.0), 0.25, 1e-12) && Near(64.0 / 255.0, 0.2510, 0.00005));
    CHECK(Near(8.25 * 2.0 / 66.0, 0.25, 1e-12));
    // Step 3: the rounded-down mean, 12.2 standard deviations inside
    CHECK(Near((0.2441 - 0.238) / 0.0005, 12.2, 1e-9));
}
TRACE(byhand_step5)
{
    const glm::vec3 sun = glm::normalize(glm::vec3{-0.90f, 0.20f, 0.30f});
    CHECK(Near(Deg(std::asin(sun.y)), 12.0, 0.15) && Near(Deg(std::acos(sun.y)), 78.1, 0.05));
    CHECK(Near(Deg(std::atan2(sun.z, sun.x)), 161.6, 0.05));
    CHECK(kMapMade && sunTexels == 42 && Near(sunWeight / total, 0.367, 0.0005));
    CHECK(Near(sunSolid, 0.0247, 0.00005) && Near(sunSolid / 3.14159265358979, 0.0079, 0.00005));
    CHECK(Near(3.14159265358979 / sunSolid, 127.0, 0.5));
    // the share of a shaded pixel's samples that count: arithmetic on run b07's mean and the app's
    CHECK(Near(0.2345 / 0.7376, 0.32, 0.005));
}

// ================================================================ Step 9
TRACE(step9)
{
    VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};                         // 26 of 255 in each channel, once captured
    CHECK(Byte(grey.float32[0]) == 26 && Byte(grey.float32[1]) == 26 && Byte(grey.float32[2]) == 26 &&
          grey.float32[3] == 1.f);
    VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
    CHECK(whole.baseMipLevel == 0u && whole.levelCount == 1u && whole.baseArrayLayer == 0u && whole.layerCount == 1u);
}

// ================================================================ Step 10
TRACE(step10)
{
    Pipelines::DispatchSize groups = Pipelines::DispatchFor({768u, 256u, 1u}, {8u, 8u, 1u});  // 96 x 32 x 1
    CHECK(groups.x == 96u && groups.y == 32u && groups.z == 1u);
    int panel = 612 / 256;                                                    // 2: a panel is a third of 768
    CHECK(panel == 2 && 768 / 3 == 256);
    glm::vec2 screen = (glm::vec2{612.f - panel * 256.f, 92.f} + 0.5f) / 256.f * 2.f - 1.f;  // (-0.215, -0.277)
    CHECK(Near(screen.x, -0.215, 0.0006) && Near(screen.y, -0.277, 0.0006));
    glm::vec3 ray = glm::normalize(glm::vec3{screen.x * 0.32f, -screen.y * 0.32f, -1.f});    // (-0.068, 0.088, -0.994)
    CHECK(Near3(ray, -0.068, 0.088, -0.994));
    glm::vec3 eye{0.f, 0.f, 4.f};                                             // kEye
    float b = glm::dot(eye, ray), c = glm::dot(eye, eye) - 1.f;               // -3.975 and 15: b * b - c is 0.801, a hit
    CHECK(Near(b, -3.975, 0.0006) && c == 15.f && Near(b * b - c, 0.801, 0.0006));
    glm::vec3 n = glm::normalize(eye + (-b - std::sqrt(b * b - c)) * ray);    // (-0.210, 0.272, 0.939): up and to the left
    CHECK(Near3(n, -0.210, 0.272, 0.939) && n.x < 0.f && n.y > 0.f);
    glm::vec3 mirror = glm::reflect(ray, n);                                  // (-0.445, 0.574, 0.687)
    CHECK(Near3(mirror, -0.445, 0.574, 0.687));
    float toSun = glm::dot(mirror, glm::normalize(glm::vec3{-0.45f, 0.55f, 0.70f}));  // 0.9996: above kSunCos, 0.985
    CHECK(Near(toSun, 0.9996, 0.00006) && toSun > 0.985f);
    CHECK(612 >= 604 && 612 < 620 && 92 >= 84 && 92 < 100);
}
TRACE(byhand_step10)
{
    // pixel (700, 10): a miss, the sky in the ray's direction, about halfway up the gradient
    const Hit miss = Camera(700, 10);
    CHECK(Near3(miss.ray, 0.144, 0.279, -0.950) && Near(miss.disc, -0.575, 0.0006));
    const glm::vec3 sky = glm::min(Sky(miss.ray), glm::vec3{1.f});
    CHECK(Near3(sky, 0.657, 0.748, 0.926) && Near(std::sqrt(miss.ray.y), 0.53, 0.01));
    // pixel (640, 178): the mirror sees the ground, times F0
    const Hit below = Camera(640, 178);
    const glm::vec3 m = glm::reflect(below.ray, below.n);
    CHECK(Near3(m, 0.008, -0.798, 0.603));
    const glm::vec3 gold = glm::min(Sky(m) * kF0, glm::vec3{1.f});
    CHECK(Near3(gold, 0.300, 0.170, 0.052));
    const float brightness = (gold.x + gold.y + gold.z) / 3.f;   // inside both means' ranges
    CHECK(brightness > 0.145f && brightness < 0.18f);
    // reflect(v, n) at pixel (612, 92): the mirror direction turned round, into the ball, the ground
    const Hit high = Camera(612, 92);
    const glm::vec3 wrong = glm::reflect(high.v, high.n);
    CHECK(Near3(wrong, 0.445, -0.574, -0.687) && glm::dot(wrong, high.n) < 0.f && Sky(wrong) == glm::vec3(0.30f, 0.24f, 0.18f));
}

// ================================================================ Step 11
TRACE(step11)
{
    glm::vec3 n{0.0038f, -0.3887f, 0.9214f}, v{-0.0012f, 0.1253f, 0.9921f};  // the pixel's normal and v, as Step 10 finds them
    const Hit at = Camera(128, 178);                                         //~
    CHECK(Near3(at.n, 0.0038, -0.3887, 0.9214, 0.00006) && Near3(at.v, -0.0012, 0.1253, 0.9921, 0.00006));
    uint32_t state = Hash(178u * 768u + 128u) ^ 137u;     // 3723628730: pixel 136832's own start
    CHECK(state == 3723628730u && 178u * 768u + 128u == 136832u);
    float u1 = Random(state), u2 = Random(state);         // 0.5058 and 0.4914
    CHECK(Near(u1, 0.5058, 0.00006) && Near(u2, 0.4914, 0.00006));
    glm::vec3 l = Around(u1, 2.f * kPi * u2, n);          // (-0.859, -0.155, 0.487): cos(theta) 0.506, far from the mirror direction
    CHECK(Near3(l, -0.859, -0.155, 0.487) && Near(glm::dot(n, l), 0.506, 0.0006));
    float pdf = 1.f / (2.f * kPi);                        // 0.159
    CHECK(Near(pdf, 0.159, 0.0006));
    glm::vec3 f = Brdf(n, v, l);                          // (0.016, 0.011, 0.005): the lobe sends little this way
    CHECK(Near3(f, 0.016, 0.011, 0.005));
    glm::vec3 sample = f * Sky(l) * glm::dot(n, l) / pdf; // (0.015, 0.009, 0.003): the ground's light, faintly
    CHECK(Near3(sample, 0.015, 0.009, 0.003) && Sky(l) == glm::vec3(0.30f, 0.24f, 0.18f));
}
TRACE(byhand_step11)
{
    CHECK(Near(1.0 / (2.0 * 3.14159265358979), 0.159, 0.0005));
    CHECK(Near(0.8 / 3.14159265358979, 0.255, 0.0005));
    CHECK(Near(D(1.f), 21.2, 0.05) && Near(1.0 / (3.14159265358979 * 0.1225 * 0.1225), 21.2, 0.05));
    CHECK(Near(G1(0.5f), 0.814, 0.0005) && Near(1.35 * 1.35 / 8.0, 0.2278, 0.00005));
    CHECK(178 * 768 + 128 == 136832);
    // the light this pixel estimates, from many uniform samples: close to (0.28, 0.16, 0.05)
    const Hit at = Camera(128, 178);
    uint32_t state = Hash(178u * 768u + 128u) ^ 137u;
    glm::dvec3 sum{0.0};
    const int many = 400000;
    for (int s = 0; s < many; ++s)
    {
        const float a = Random(state), b = Random(state);
        const glm::vec3 l = Around(a, 2.f * kPi * b, at.n);
        const float c = glm::dot(at.n, l);
        if (c > 0.f)
            sum += glm::dvec3(Brdf(at.n, at.v, l) * Sky(l) * c * (2.f * kPi));
    }
    const glm::dvec3 estimate = sum / double(many);
    std::printf("  byhand_step11: the estimate of pixel (128, 178) from %d uniform samples: %.4f %.4f %.4f\n", many,
                estimate.x, estimate.y, estimate.z);
    CHECK(Near(estimate.x, 0.28, 0.005) && Near(estimate.y, 0.16, 0.005) && Near(estimate.z, 0.05, 0.005));
}

// ================================================================ Step 12
TRACE(step12)
{
    const Hit at = Camera(640, 178);                                         //~
    const glm::vec3 n = at.n, v = at.v;                                      //~
    CHECK(Near3(n, 0.0038, -0.3887, 0.9214, 0.00006) && Near3(v, -0.0012, 0.1253, 0.9921, 0.00006));
    uint32_t state = Hash(178u * 768u + 640u) ^ 137u;    // 202628102
    CHECK(state == 202628102u);
    float u = Random(state), u2 = Random(state);         // 0.2096 and 0.3711
    CHECK(Near(u, 0.2096, 0.00006) && Near(u2, 0.3711, 0.00006));
    float a = 0.35f * 0.35f;                             // 0.1225: kRoughness squared
    CHECK(Near(a, 0.1225, 1e-6));
    glm::vec3 h = Around(std::sqrt((1.f - u) / (1.f + (a * a - 1.f) * u)), 2.f * kPi * u2, n);  // cos(theta_h) 0.9980
    CHECK(Near(glm::dot(n, h), 0.9980, 0.00006));
    glm::vec3 l = glm::reflect(-v, h);                   // (-0.069, -0.739, 0.670): n . l 0.905
    CHECK(Near3(l, -0.069, -0.739, 0.670) && Near(glm::dot(n, l), 0.905, 0.0006));
    float nh = glm::dot(n, h), hv = glm::dot(h, v);      // 0.9980 and 0.8868
    CHECK(Near(nh, 0.9980, 0.00006) && Near(hv, 0.8868, 0.00006));
    float pdf = D(nh) * nh / std::max(1e-8f, 4.f * hv);  // 3.758: D is 13.36
    CHECK(Near(pdf, 3.758, 0.0006) && Near(D(nh), 13.36, 0.006));
    glm::vec3 sample = Brdf(n, v, l) * Sky(l) * glm::dot(n, l) / pdf;  // (0.290, 0.165, 0.051)
    CHECK(Near3(sample, 0.290, 0.165, 0.051));
}
TRACE(byhand_step12)
{
    const float a = 0.35f * 0.35f;
    auto cosH = [&](float u) { return std::sqrt((1.f - u) / (1.f + (a * a - 1.f) * u)); };
    CHECK(cosH(0.f) == 1.f);
    CHECK(Near(cosH(0.5f), 0.993, 0.0005) && Near(Deg(std::acos(cosH(0.5f))), 7.0, 0.05));
    // v = n: l reflected about h is twice theta_h from n
    const glm::vec3 n{0.f, 0.f, 1.f};
    const glm::vec3 h = Around(cosH(0.5f), 0.f, n), l = glm::reflect(-n, h);
    CHECK(Near(Deg(std::acos(glm::dot(n, l))), 13.97, 0.01));
    CHECK(Near(1.0 / (4.0 * 1.0), 0.25, 0.0));
    // the same pixel's sample, cosine-weighted with the same two numbers, and the factor left of the lobe's sample
    const Hit at = Camera(640, 178);
    uint32_t state = Hash(178u * 768u + 640u) ^ 137u;
    const float u = Random(state), u2 = Random(state);
    const glm::vec3 lc = Around(std::sqrt(1.f - u), 2.f * kPi * u2, at.n);
    const float pc = std::max(glm::dot(at.n, lc), 0.f) / kPi;
    CHECK(Near3(Brdf(at.n, at.v, lc) * Sky(lc) * glm::dot(at.n, lc) / pc, 0.029, 0.017, 0.005));
    const glm::vec3 hl = Around(cosH(u), 2.f * kPi * u2, at.n), ll = glm::reflect(-at.v, hl);
    const float nh = glm::dot(at.n, hl), hv = glm::dot(hl, at.v), nv = glm::dot(at.n, at.v);
    const glm::vec3 F = kF0 + (1.f - kF0) * std::pow(1.f - hv, 5.f);
    const glm::vec3 left = F * G1(glm::dot(at.n, ll)) * G1(nv) * hv / (nv * nh);
    CHECK(Near3(left, 0.968, 0.688, 0.281));
    const float pdf = D(nh) * nh / (4.f * hv);
    CHECK(Near3(Brdf(at.n, at.v, ll) * glm::dot(at.n, ll) / pdf, left.x, left.y, left.z, 0.0005));
    CHECK(Near(0.290 / 0.30, 0.97, 0.005) && Sky(ll) == glm::vec3(0.30f, 0.24f, 0.18f));
}

// ================================================================ Step 13
TRACE(step13)
{
    VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};   // Step 9's grey: the stand-in until there is a picture
    CHECK(Byte(grey.float32[0]) == 26 && grey.float32[3] == 1.f);
}

// ================================================================ Step 14
TRACE(step14)
{
    VkDeviceSize texels = VkDeviceSize{256u} * 128u;                    // 32768
    CHECK(texels == 32768u);
    VkDeviceSize mapBytes = texels * 4u * sizeof(float);                // 524288: one vec4 a texel
    CHECK(mapBytes == 524288u);
    VkDeviceSize rowsBytes = texels * sizeof(float);                    // 131072: one float a texel
    CHECK(rowsBytes == 131072u);
    VkDeviceSize marginalBytes = (2u * 128u + 1u) * sizeof(float);      // 1028: 128 totals, 128 sums, the total
    CHECK(marginalBytes == 1028u);
    float theta = kPi * (55 + 0.5f) / 128.f, phi = 2.f * kPi * (115 + 0.5f) / 256.f;  // 78.0 and 162.4 degrees
    CHECK(Near(Deg(theta), 78.0, 0.05) && Near(Deg(phi), 162.4, 0.05));
    glm::vec3 d{std::sin(theta) * std::cos(phi), std::cos(theta), std::sin(theta) * std::sin(phi)};  // (-0.933, 0.207, 0.295)
    CHECK(Near3(d, -0.933, 0.207, 0.295));
    glm::vec3 light = Sunset(d);                                        // (100.6, 75.4, 45.4): inside the sun
    CHECK(Near3(light, 100.6, 75.4, 45.4, 0.05) && light.x > 100.f);
    float weight = glm::dot(light, glm::vec3{0.2126f, 0.7152f, 0.0722f}) * std::sin(theta);  // 76.9
    CHECK(Near(weight, 76.9, 0.05) && Near(weight, weights[55u * 256u + 115u], 0.001));
}
TRACE(byhand_step14)
{
    const float theta = kPi * 0.5f / 128.f, phi = 2.f * kPi * 0.5f / 256.f;
    const glm::vec3 d{std::sin(theta) * std::cos(phi), std::cos(theta), std::sin(theta) * std::sin(phi)};
    const glm::vec3 light = Sunset(d);
    CHECK(Near3(light, 0.100, 0.200, 0.500));
    const float brightness = glm::dot(light, glm::vec3{0.2126f, 0.7152f, 0.0722f});
    CHECK(Near(brightness, 0.200, 0.0006) && Near(std::sin(theta), 0.0123, 0.00005) && Near(brightness * std::sin(theta), 0.0025, 0.00005));
    // pixel (230, 111) shows texel (115, 55), inside the sun's disc: white once each channel is at most 1
    CHECK(230 / 2 == 115 && 111 / 2 == 55 && (111u / 2u) * 256u + 230u / 2u == 14195u);
    CHECK(Near3(glm::min(Sunset({-0.933f, 0.207f, 0.295f}), glm::vec3{1.f}), 1.0, 1.0, 1.0, 0.0));
}

// ================================================================ Step 15
TRACE(step15)
{
    std::array<float, 8> running{1.f, 1.f, 1.f, 1.f, 9.f, 1.f, 1.f, 1.f};  // eight texels' weights
    Round(running, 1);                // 1 2 2 2 10 10 2 2: each plus its left neighbour
    CHECK((running == std::array<float, 8>{1.f, 2.f, 2.f, 2.f, 10.f, 10.f, 2.f, 2.f}));
    Round(running, 2);                // 1 2 3 4 12 12 12 12
    CHECK((running == std::array<float, 8>{1.f, 2.f, 3.f, 4.f, 12.f, 12.f, 12.f, 12.f}));
    Round(running, 4);                // 1 2 3 4 13 14 15 16: entry k is the sum of texels 0 to k
    CHECK((running == std::array<float, 8>{1.f, 2.f, 3.f, 4.f, 13.f, 14.f, 15.f, 16.f}));
    float total = running[7];         // 16
    CHECK(total == 16.f);
    float step4 = running[4] / total; // 0.8125: texel 4 owns the step from 0.25 to 0.8125, 9 of 16
    CHECK(step4 == 0.8125f && running[3] / total == 0.25f && step4 - 0.25f == 9.f / 16.f);
}
TRACE(byhand_step15)
{
    int rounds256 = 0, rounds128 = 0;
    for (uint32_t d = 1u; d < 256u; d <<= 1) ++rounds256;
    for (uint32_t d = 1u; d < 128u; d <<= 1) ++rounds128;
    CHECK(rounds256 == 8 && rounds128 == 7);
    const std::array<float, 8> table{1.f / 16, 2.f / 16, 3.f / 16, 4.f / 16, 13.f / 16, 14.f / 16, 15.f / 16, 1.f};
    int first = 0;
    while (!(table[first] > 0.5f)) ++first;
    CHECK(first == 4 && table[4] - table[3] == 0.5625f);
}

// ================================================================ Step 16
TRACE(step16)
{
    glm::vec3 d = glm::normalize(glm::vec3{-0.90f, 0.20f, 0.30f});  // towards the sun: (-0.928, 0.206, 0.309)
    CHECK(Near3(d, -0.928, 0.206, 0.309));
    float theta = std::acos(d.y);                                    // 1.363: 78.1 degrees from the zenith
    CHECK(Near(theta, 1.363, 0.0006) && Near(Deg(theta), 78.1, 0.05));
    float phi = std::atan2(d.z, d.x);                                // 2.820: 161.6 degrees, already above 0
    CHECK(Near(phi, 2.820, 0.0006) && Near(Deg(phi), 161.6, 0.05) && phi > 0.f);
    uint32_t column = std::min(uint32_t(phi / (2.f * kPi) * 256.f), 255u);  // 114
    CHECK(column == 114u);
    uint32_t row = std::min(uint32_t(theta / kPi * 128.f), 127u);           // 55: texel 55 x 256 + 114 = 14194
    CHECK(row == 55u && row * 256u + column == 14194u);
    glm::vec3 ground{0.20f, 0.17f, 0.14f};                           // the light of a texel below the horizon
    CHECK(Sunset({0.f, -0.5f, 0.866f}) == ground);
    glm::vec3 sample = glm::vec3{0.8f} / kPi * ground * 0.5f / (0.5f / kPi);  // (0.16, 0.136, 0.112): albedo x L
    CHECK(Near3(sample, 0.16, 0.136, 0.112, 0.00001));
}
TRACE(byhand_step16)
{
    const glm::vec3 d{0.f, 0.f, 1.f};
    const float theta = std::acos(d.y), phi = std::atan2(d.z, d.x);
    const uint32_t column = std::min(uint32_t(phi / (2.f * kPi) * 256.f), 255u), row = std::min(uint32_t(theta / kPi * 128.f), 127u);
    CHECK(row == 64u && column == 64u && row * 256u + column == 16448u);
    CHECK(Near(0.8 * 0.2, 0.16, 1e-12) && Near(256.0 / 224.0, 1.143, 0.0005));
}

// ================================================================ Step 17
TRACE(step17)
{
    uint32_t row = FindRow(0.5f);               // 55: the marginal's sum passes 0.5 there, 0.436 at row 54, 0.519 at 55
    CHECK(row == 55u && Near(marginalCdf[54], 0.436, 0.0005) && Near(marginalCdf[55], 0.519, 0.0005));
    uint32_t column = FindColumn(row, 0.5f);    // 115: row 55's sum passes 0.5 there, 0.492 at 114, 0.598 at 115
    CHECK(column == 115u && Near(rowsCdf[55u * 256u + 114u], 0.492, 0.0005) && Near(rowsCdf[55u * 256u + 115u], 0.598, 0.0005));
    float theta = kPi * (row + 0.5f) / 128.f;   // 1.362: the texel's centre, inside the sun
    CHECK(Near(theta, 1.362, 0.0006));
    float weight = weights[row * 256u + column];  // 76.9
    CHECK(Near(weight, 76.9, 0.05) && Near(total, 8786.0, 0.5));
    float pdf = weight / total * 256.f * 128.f / (2.f * kPi * kPi * std::sin(theta));  // 14.85
    CHECK(Near(pdf, 14.85, 0.006));
}
TRACE(byhand_step17)
{
    int looks = 0;   // FindRow's loop among 128 rows, for any u
    for (float u : {0.0f, 0.3f, 0.5f, 0.99f})
    {
        uint32_t low = 0u, high = 127u;
        int n = 0;
        while (low < high)
        {
            const uint32_t middle = (low + high) / 2u;
            if (marginalCdf[middle] > u) high = middle; else low = middle + 1u;
            ++n;
        }
        looks = std::max(looks, n);
        CHECK(n == 7);
    }
    CHECK(looks == 7);
    const float sunPdf = weights[55u * 256u + 115u] / total * 32768.f / (2.f * kPi * kPi * std::sin(kPi * 55.5f / 128.f));
    CHECK(Near(weights[55u * 256u + 115u] / total, 0.00875, 0.000005) && Near(sunPdf, 14.85, 0.006));
    CHECK(Near(2.0 * 3.14159265358979 * 3.14159265358979 * std::sin(3.14159265358979 * 55.5 / 128.0), 19.31, 0.005));
    CHECK(Near(std::sin(kPi * 55.5f / 128.f), 0.978, 0.0005) && Near(76.9 / 8786.0 * 32768.0, 286.8, 0.05));
    const float plain = weights[64u * 256u + 64u] / total * 32768.f / (2.f * kPi * kPi * std::sin(kPi * 64.5f / 128.f));
    CHECK(Near(weights[64u * 256u + 64u], 0.174, 0.0005) && Near(plain, 0.033, 0.0005) && std::sin(kPi * 64.5f / 128.f) > 0.9999f);
    CHECK(sunPdf / (1.f / kPi) > 46.f && sunPdf / (1.f / kPi) < 47.f);
}
