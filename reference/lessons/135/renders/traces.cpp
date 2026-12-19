// Lesson 135's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 135 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Common::MakeSphere,
// PathTracing::PlanPathTracer and FurnaceRadiance) and work the apps' and the shaders' arithmetic as the READMEs and
// the answer give it, on the CPU. What the apps do with each mistake is measured by renders/appvariants.py, not here:
// the byhand_ traces check the arithmetic of the By-hand answers and the @question numbers. The bytes are checked
// against Apps/135a and 135b's expected.spec and the kept runs (renders/play.out, renders/appvariants.out).
#include <Common/Shapes.hpp>
#include <Common/Vertices.hpp>
#include <PathTracing/PathTracer.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstddef>
#include <vector>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static bool Near3(glm::vec3 v, float x, float y, float z, float tol)
{
    return Near(v.x, x, tol) && Near(v.y, y, tol) && Near(v.z, z, tol);
}
// A value of 0 to 1 as an 8-bit UNORM byte: times 255 in float, then to the nearest whole number, a half to the even
// one, as lavapipe's conversion gave the spec's bytes (0.9 shows as 230, 0.7 as 178).
static long Byte(float of1) { return std::lrint(of1 * 255.f); }

constexpr float kPi = 3.14159265358979f;

// ---- App A's README: furnace.comp's hash, its random numbers and its sky, in uint and float arithmetic ----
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
    return static_cast<float>(state >> 8) * (1.f / 16777216.f);
}
static glm::vec3 Sky(glm::vec3 w)
{
    const glm::vec3 zenith{0.30f, 0.52f, 0.95f}, horizon{1.00f, 0.80f, 0.58f}, ground{0.16f, 0.13f, 0.11f};
    return w.y >= 0.f ? glm::mix(horizon, zenith, std::sqrt(w.y)) : glm::mix(horizon, ground, std::min(1.f, -w.y * 4.f));
}
// Where a ray from o along unit d first meets the sphere of radius r at the origin, or -1.
static float HitSphere(glm::vec3 o, glm::vec3 d, float r)
{
    const float b = glm::dot(o, d), c = glm::dot(o, o) - r * r, disc = b * b - c;
    return disc < 0.f ? -1.f : -b - std::sqrt(disc);
}
// The camera of App A's README for pixel (x, y) of a 500 x 250 picture, each half its own 250 x 250 view.
static glm::vec3 Primary(int x, int y)
{
    const glm::vec3 eye{0.f, 0.3f, 3.2f}, forward = glm::normalize(-eye);
    const glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.f, 1.f, 0.f))), up = glm::cross(right, forward);
    const glm::vec2 screen = (glm::vec2(float(x % 250), float(y)) + 0.5f) / glm::vec2(250.f, 250.f) * 2.f - 1.f;
    return glm::normalize(forward + screen.x * 0.5f * right - screen.y * 0.5f * up);
}

// ---- App B's README: the lamp, the balls and the terms at one point of a surface ----
static const glm::vec3 kWhite{0.725f, 0.71f, 0.68f}, kRedWall{0.63f, 0.065f, 0.05f};
static bool Blocked(glm::vec3 p, glm::vec3 q)
{
    const glm::vec4 balls[2] = {{-0.40f, 0.50f, -0.30f, 0.50f}, {0.45f, 0.33f, 0.35f, 0.33f}};
    const glm::vec3 d = q - p;
    for (const glm::vec4& ball : balls)
    {
        const glm::vec3 m = p - glm::vec3(ball);
        const float a = glm::dot(d, d), b = glm::dot(m, d), c = glm::dot(m, m) - ball.w * ball.w;
        const float disc = b * b - a * c;
        if (disc <= 0.f) continue;
        const float t = (-b - std::sqrt(disc)) / a;
        if (t > 1e-4f && t < 1.f) return true;
    }
    return false;
}
struct Terms { float cosMean, angle; int seen; glm::vec3 reflected; };
static Terms Sum(glm::vec3 p, glm::vec3 n, glm::vec3 albedo)
{
    Terms out{0.f, 0.f, 0, glm::vec3(0.f)};
    const glm::vec3 lamp{40.f, 36.f, 28.f}, f = albedo / kPi;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
        {
            const glm::vec2 cell = (glm::vec2(float(i), float(j)) + 0.5f) / 4.f * 2.f - 1.f;
            const glm::vec3 q = glm::vec3(0.f, 1.99f, 0.f) + 0.25f * glm::vec3(cell.x, 0.f, cell.y);
            const glm::vec3 toLamp = q - p;
            const float r2 = glm::dot(toLamp, toLamp);
            const glm::vec3 l = toLamp / std::sqrt(r2);
            const float cosTheta = std::max(glm::dot(n, l), 0.f);
            const float cosLamp = std::max(glm::dot(glm::vec3(0.f, -1.f, 0.f), -l), 0.f);
            const float dw = cosLamp * (0.25f / 16.f) / r2;
            const int visible = (glm::dot(n, l) > 0.f && !Blocked(p, q)) ? 1 : 0;
            out.cosMean += cosTheta / 16.f;
            out.angle += dw;
            out.seen += visible;
            out.reflected += f * lamp * float(visible) * cosTheta * dw;
        }
    return out;
}

TRACE(step8)
{
    uint32_t samples = 64u;                            // --samples: paths a pixel, when the command line names none
    CHECK(samples == 64u);
    uint32_t maxBounces = 4u;                          // --max_bounces: bounces after the camera's ray
    CHECK(maxBounces == 4u);
    uint32_t raysAPath = maxBounces + 1u;              // 5 at most: the camera's ray, then one a bounce
    CHECK(raysAPath == 5u);
    VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};   // the stand-in's colour, each channel from 0 to 1
    CHECK(grey.float32[0] == 0.1f && grey.float32[1] == 0.1f && grey.float32[2] == 0.1f && grey.float32[3] == 1.f);
}

TRACE(step9)
{
    Common::Mesh sphere = Common::MakeSphere(1.f, 64u, 32u);   // 2145 vertices, 11904 indices: 3968 triangles
    CHECK(sphere.vertices.size() == 2145u && sphere.indices.size() == 11904u && sphere.indices.size() / 3u == 3968u);
    glm::mat4 room = glm::scale(glm::mat4(1.f), glm::vec3(100.f));
    glm::vec3 top = glm::vec3(room * glm::vec4(0.f, 1.f, 0.f, 1.f));   // (0, 100, 0): the sphere's top, scaled by 100
    CHECK(Near3(top, 0.f, 100.f, 0.f, 1e-4f));
    bool furnaceSeesRoom = (0x03u & 0x01u) != 0u;      // true: the furnace's rays share the bit 0x01 with the room
    CHECK(furnaceSeesRoom);
    bool skySeesRoom = (0x02u & 0x01u) != 0u;          // false: the sky half's rays pass through the room
    CHECK(!skySeesRoom);
    bool skySeesBall = (0x02u & 0x02u) != 0u;          // true
    CHECK(skySeesBall);
}

TRACE(byhand_step9)
{
    // Q3: the ball seen from a wall 100 away, and 10 away: its solid angle, and the share of cosine-weighted
    // directions that meet it (density 1 / pi towards it, the wall facing it).
    const double near100 = 2.0 * 3.14159265358979 * (1.0 - std::sqrt(1.0 - 1.0 / (100.0 * 100.0)));
    const double near10 = 2.0 * 3.14159265358979 * (1.0 - std::sqrt(1.0 - 1.0 / (10.0 * 10.0)));
    CHECK(Near(near100, 3.14159265358979 / 10000.0, 1e-6));      // about pi / 100², 0.000314
    CHECK(Near(near100 / 3.14159265358979, 1.0 / 10000.0, 1e-7)); // about 1 in 10,000
    CHECK(Near(near10 / 3.14159265358979, 1.0 / 100.0, 1e-4));    // about 1 in 100
}

TRACE(step10)
{
    PathTracing::PathTracerPlan plan = PathTracing::PlanPathTracer({500u, 250u}, 64u, 4u, {8u, 8u, 1u});
    // plan.groups: 63 x 32 x 1, the size over 8 rounded up; plan.maxRaysPerFrame: 40000000
    CHECK(plan.groups.x == 63u && plan.groups.y == 32u && plan.groups.z == 1u && plan.maxRaysPerFrame == 40000000u);
    RayTracing::Vec3 answer = PathTracing::FurnaceRadiance({0.11f, 0.13f, 0.15f}, {1.f, 1.f, 1.f}, 4u);
    // answer: 0.55, 0.65, 0.75: 5 E, for the strip under the furnace
    CHECK(Near(answer[0], 0.55, 1e-6) && Near(answer[1], 0.65, 1e-6) && Near(answer[2], 0.75, 1e-6));
}

TRACE(step10b)
{
    glm::vec3 eye{0.f, 0.3f, 3.2f}, lookAt{0.f, 0.f, 0.f};                            // the README's kEye and kLookAt
    glm::vec3 forward = glm::normalize(lookAt - eye);                                 // (0, -0.093, -0.996)
    CHECK(Near3(forward, 0.f, -0.0933f, -0.9956f, 1e-4f));
    glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.f, 1.f, 0.f)));  // (1, 0, 0)
    CHECK(Near3(right, 1.f, 0.f, 0.f, 1e-6f));
    glm::vec3 up = glm::cross(right, forward);                                        // (0, 0.996, -0.093)
    CHECK(Near3(up, 0.f, 0.9956f, -0.0933f, 1e-4f));
    int column = 499 % 250;                                                           // 249: pixel 499 is in the sky half
    CHECK(column == 249);
    glm::vec2 screen = (glm::vec2(float(column), 249.f) + 0.5f) / glm::vec2(250.f, 250.f) * 2.f - 1.f;   // (0.996, 0.996)
    CHECK(Near(screen.x, 0.996, 1e-5) && Near(screen.y, 0.996, 1e-5));
    float aspect = 250.f / 250.f;                                                     // 1: each half is square
    CHECK(aspect == 1.f);
    glm::vec3 primary = glm::normalize(forward + screen.x * aspect * 0.5f * right - screen.y * 0.5f * up);
    // primary: (0.407, -0.482, -0.776): down and to the right, past the ball, to the sky's ground: (41, 33, 28)
    CHECK(Near3(primary, 0.407f, -0.482f, -0.776f, 1e-3f) && HitSphere(eye, primary, 1.f) < 0.f);
    CHECK(Near3(primary, Primary(499, 249).x, Primary(499, 249).y, Primary(499, 249).z, 1e-6f));
    CHECK(Byte(Sky(primary).x) == 41 && Byte(Sky(primary).y) == 33 && Byte(Sky(primary).z) == 28);   // spec: pixel 499 249
}

TRACE(step11)
{
    uint32_t state = Hash(125u * 9781u ^ 60u * 6271u ^ 0x9E3779B9u);   // 0xE792BF6D: pixel (125, 60), on the white top band
    CHECK(state == 0xE792BF6Du);
    CHECK(HitSphere(glm::vec3(0.f, 0.3f, 3.2f), Primary(125, 60), 1.f) > 0.f);
    CHECK(glm::normalize(glm::vec3(0.f, 0.3f, 3.2f) + HitSphere(glm::vec3(0.f, 0.3f, 3.2f), Primary(125, 60), 1.f) *
                         Primary(125, 60)).y > 0.5f);   // the camera's ray lands where the normal's y is above 0.5
    float r = Random(state);                         // 0.940: the state hashed again, its top 24 bits over 2^24
    CHECK(Near(r, 0.9399, 1e-4));
    float phi = 2.f * kPi * Random(state);           // 1.960: the angle round the normal, in radians
    CHECK(Near(phi, 1.9597, 1e-4));
    glm::vec3 local{std::cos(phi) * std::sqrt(r), std::sin(phi) * std::sqrt(r), std::sqrt(1.f - r)};
    // local: (-0.368, 0.897, 0.245): the point of the disc sqrt(r) from its centre, lifted to height sqrt(1 - r)
    CHECK(Near3(local, -0.3676f, 0.8971f, 0.2451f, 1e-4f) && Near(glm::length(local), 1.0, 1e-5));
    float cosTheta = local.z;                        // 0.245: about any normal, the height is the cosine
    CHECK(Near(cosTheta, 0.2451, 1e-4));
    float f = 1.f / kPi;                             // 0.318: white, its albedo 1 over pi
    CHECK(Near(f, 0.3183, 1e-4));
    float pdf = cosTheta / kPi;                      // 0.078: cosine-weighted
    CHECK(Near(pdf, 0.0780, 1e-4));
    float weight = f * cosTheta / pdf;               // 1: the cosine and the pi cancel
    CHECK(Near(weight, 1.0, 1e-5));
}

TRACE(byhand_step11)
{
    // Q1: cos(theta) 0.8 on white, cosine-weighted.
    const float c = 0.8f;
    CHECK(Near((1.f / kPi) * c / (c / kPi), 1.0, 1e-5));
    // Q2: --max_bounces 1: E added twice, the walls' red byte; measured (56, 66, 76) in renders/play.out.
    CHECK(Byte(2.f * 0.11f) == 56 && Byte(2.f * 0.13f) == 66 && Byte(2.f * 0.15f) == 76);
    CHECK(Byte(5.f * 0.11f) == 140 && Byte(5.f * 0.13f) == 166 && Byte(5.f * 0.15f) == 191);   // spec: pixel 20 20
    CHECK(Byte(4.f * 0.11f) == 112 && Byte(4.f * 0.13f) == 133 && Byte(4.f * 0.15f) == 153);   // 4 E: runs a02, a04
    CHECK(Byte(0.11f) == 28 && Byte(0.13f) == 33 && Byte(0.15f) == 38);                         // E: Step 10, run a17
    // Q3: the cosine left out: f / pdf = 1 / cos(theta), for the trace's sample.
    uint32_t state = Hash(125u * 9781u ^ 60u * 6271u ^ 0x9E3779B9u);
    const float r = Random(state);
    const float cosTheta = std::sqrt(1.f - r);
    CHECK(Near((1.f / kPi) / (cosTheta / kPi), 4.08, 0.005));
    // Q7 and Step 11's text: the hash sends 0 to 0, so without 0x9E3779B9 pixel (0, 0)'s state is 0; with it, not.
    CHECK(Hash(0u) == 0u && Hash(0u * 9781u ^ 0u * 6271u) == 0u);
    CHECK(Hash(0u * 9781u ^ 0u * 6271u ^ 0x9E3779B9u) != 0u);
}

TRACE(byhand_step10)
{
    // Q1: the groups the size over 8, rounded down: 62 by 31, so the last 4 columns and 2 rows have no invocation.
    CHECK(500u / 8u == 62u && 250u / 8u == 31u);
    CHECK(500u - 62u * 8u == 4u && 250u - 31u * 8u == 2u);
}

TRACE(step12)
{
    uint32_t state = Hash(125u * 9781u ^ 190u * 6271u ^ 0x9E3779B9u);   // 0x90EA169A: pixel (125, 190), the uniform band
    CHECK(state == 0x90EA169Au);
    CHECK(glm::normalize(glm::vec3(0.f, 0.3f, 3.2f) + HitSphere(glm::vec3(0.f, 0.3f, 3.2f), Primary(125, 190), 1.f) *
                         Primary(125, 190)).y < -0.5f);   // the camera's ray lands where the normal's y is below -0.5
    float c = Random(state);                         // 0.779: the height, which is the cosine
    CHECK(Near(c, 0.7794, 1e-4));
    float phi = 2.f * kPi * Random(state);           // 3.324: the angle round the normal
    CHECK(Near(phi, 3.3236, 1e-4));
    float s = std::sqrt(std::max(0.f, 1.f - c * c)); // 0.627: as far out as a direction of length 1 can be
    CHECK(Near(s, 0.6265, 1e-4));
    float f = 1.f / kPi;                             // 0.318: white
    float pdf = 1.f / (2.f * kPi);                   // 0.159: every direction of the 2 pi as likely
    CHECK(Near(f, 0.3183, 1e-4) && Near(pdf, 0.1592, 1e-4));
    float weight = f * c / pdf;                      // 1.559: 2c, from 0 to 2, 1 on average
    CHECK(Near(weight, 1.5588, 1e-4) && Near(weight, 2.f * c, 1e-5));
}

TRACE(byhand_step12)
{
    // Q1: the grey band, 3 E, its brightness the mean of its channels; Q3: the uniform band with weight c instead of 2c.
    const glm::vec3 grey = 3.f * glm::vec3(0.11f, 0.13f, 0.15f);
    CHECK(Near((grey.x + grey.y + grey.z) / 3.f, 0.39, 1e-6));
    // the mean of c over a uniform c from 0 to 1 is 0.5, as the grey band's weight
    double sum = 0.0;
    for (int k = 0; k < 100000; ++k) sum += (k + 0.5) / 100000.0;
    CHECK(Near(sum / 100000.0, 0.5, 1e-9));
    // Q2: c = 0.25.
    CHECK(Near((1.f / kPi) * 0.25f / (1.f / (2.f * kPi)), 0.5, 1e-6));
    // The cosine-weighted pdf on the uniform band (run a10): every sample weighs 1, so no grain.
    CHECK(Near((1.f / kPi) * 0.6f / (0.6f / kPi), 1.0, 1e-6));
    // Step 12's Write: for every c Random can return, k / 2^24 with k below 2^24, 1 - c² in float stays above 0.
    float least = 1.f;
    for (uint32_t k = 0; k < (1u << 24); ++k)
    {
        const float c = float(k) * (1.f / 16777216.f);
        least = std::min(least, 1.f - c * c);
    }
    CHECK(least > 0.f && Near(least, 1.1920929e-7, 1e-12));
}

TRACE(step13)
{
    float c = 0.5f;                                              // N · V: the way back 60 degrees from the normal
    CHECK(Near(std::acos(c) * 180.0 / 3.14159265358979, 60.0, 1e-3));
    float F = 0.04f + (1.f - 0.04f) * std::pow(1.f - c, 5.f);   // 0.07: Schlick's share, F0 0.04
    CHECK(Near(F, 0.07, 1e-6));
    float mirror = F / F;                                        // 1: what the mirror reflects, over the chance of taking it
    CHECK(mirror == 1.f);
    float cosTheta = 0.6f;                                       // a direction the white beneath chose
    float f = (1.f - F) / kPi;                                   // 0.296: what the coat lets through, over pi
    CHECK(Near(f, 0.2960, 1e-4));
    float pdf = (1.f - F) * cosTheta / kPi;                      // 0.178: chosen with probability 1 - F, then cosine-weighted
    CHECK(Near(pdf, 0.1776, 1e-4));
    float weight = f * cosTheta / pdf;                           // 1: either way out keeps the throughput
    CHECK(Near(weight, 1.0, 1e-5));
}

TRACE(byhand_step13)
{
    auto schlick = [](float c) { return 0.04f + (1.f - 0.04f) * std::pow(1.f - c, 5.f); };
    CHECK(Near(schlick(1.f), 0.04, 1e-7));      // Q1: straight on
    CHECK(Near(schlick(0.2f), 0.355, 0.0005));  // Q2: grazing, 0.3546
    // Q3: the white's f left at 1 / pi under the coat, F 0.07: the weight 1 / (1 - F).
    const float F = 0.07f;
    CHECK(Near((1.f / kPi) * 0.6f / ((1.f - F) * 0.6f / kPi), 1.0753, 0.0001));
}

TRACE(step14)
{
    Common::Mesh ball = Common::MakeSphere(1.f, 12u, 6u);         // 91 vertices, 360 indices: 120 triangles
    CHECK(ball.vertices.size() == 91u && ball.indices.size() == 360u);
    size_t stride = 3u * sizeof(glm::vec3) + sizeof(float);       // 40: position, normal, albedo, then the emission
    CHECK(stride == 40u);
    size_t vertices = 6u * 4u + 2u * ball.vertices.size();        // 206: five walls and the lamp, 4 corners each, two balls
    CHECK(vertices == 206u);
    size_t triangles = 6u * 2u + 2u * ball.indices.size() / 3u;   // 252: the log's "the box: 206 vertices, 252 triangles"
    CHECK(triangles == 252u);
    glm::vec3 top = glm::vec3(0.45f, 0.33f, 0.35f) + 0.33f * ball.vertices[0].position;   // (0.45, 0.66, 0.35)
    CHECK(Near3(top, 0.45f, 0.66f, 0.35f, 1e-6f) && Near3(ball.vertices[0].normal, 0.f, 1.f, 0.f, 1e-6f));
}

TRACE(byhand_step14)
{
    // Q: the small ball's first vertex in the whole list: after the 24 corners and the big ball's 91.
    const Common::Mesh ball = Common::MakeSphere(1.f, 12u, 6u);
    CHECK(24u + ball.vertices.size() == 115u);
    // Q: the rectangle's indices 0, 1, 2, 0, 2, 3 for the lamp, the sixth rectangle: first vertex 20.
    CHECK(5u * 4u == 20u);
}

TRACE(step15)
{
    uint32_t width = 768u / 3u, height = 512u / 2u;      // 256 by 256: each view
    CHECK(width == 256u && height == 256u);
    uint32_t view = 4u;                                  // the view of the solid angle
    int32_t x = int32_t(view % 3u * width), y = int32_t(view / 3u * height);   // (256, 256): the middle of the bottom row
    CHECK(x == 256 && y == 256);
    glm::vec3 red{0.63f, 0.065f, 0.05f}, white{0.725f, 0.71f, 0.68f};
    glm::vec3 edge = (red + red + white + white) / 4.f;  // (0.678, 0.388, 0.365): two samples of each, averaged
    CHECK(Near3(edge, 0.6775f, 0.3875f, 0.365f, 1e-5f));
    // edge in bytes: (173, 99, 93), the pixel on the red wall's edge with the ceiling
    CHECK(Byte(edge.x) == 173 && Byte(edge.y) == 99 && Byte(edge.z) == 93);   // spec: pixel 277 21
}

TRACE(byhand_step15)
{
    // Q: one sample, all white: (185, 181, 173), run b01.
    CHECK(Byte(kWhite.x) == 185 && Byte(kWhite.y) == 181 && Byte(kWhite.z) == 173);
}

TRACE(step16)
{
    glm::vec3 lamp{40.f, 36.f, 28.f};                // kLamp, the lamp's radiance
    glm::vec3 shown = 1.f * lamp * (1.f / 40.f);     // (1, 0.9, 0.7): L_e on the lamp, its emission 1, times kShow
    CHECK(Near3(shown, 1.f, 0.9f, 0.7f, 1e-6f));
    CHECK(Byte(shown.x) == 255 && Byte(shown.y) == 230 && Byte(shown.z) == 178);   // spec: pixel 128 30
    glm::vec3 red{0.63f, 0.065f, 0.05f};             // the red wall's albedo
    glm::vec3 f = red / kPi;                         // (0.201, 0.021, 0.016): its BRDF, which in bytes is (51, 5, 4)
    CHECK(Near3(f, 0.2005f, 0.0207f, 0.0159f, 1e-4f) && Byte(f.x) == 51 && Byte(f.y) == 5 && Byte(f.z) == 4);
    glm::vec3 fShown = f * kPi;                      // (0.63, 0.065, 0.05): f times pi is the albedo, (161, 17, 13)
    CHECK(Near3(fShown, 0.63f, 0.065f, 0.05f, 1e-6f));
    CHECK(Byte(fShown.x) == 161 && Byte(fShown.y) == 17 && Byte(fShown.z) == 13);   // spec: pixel 275 150
}

TRACE(step17)
{
    glm::vec3 p{0.f, 0.f, 0.8f}, n{0.f, 1.f, 0.f};      // a point of the floor near the front, and its normal
    float area = 4.f * 0.25f * 0.25f;                   // 0.25: the lamp, 0.5 by 0.5
    CHECK(area == 0.25f);
    glm::vec2 cell = (glm::vec2(0.f, 0.f) + 0.5f) / 4.f * 2.f - 1.f;                  // (-0.75, -0.75): cell (0, 0)'s middle
    CHECK(cell == glm::vec2(-0.75f, -0.75f));
    glm::vec3 q = glm::vec3(0.f, 1.99f, 0.f) + 0.25f * glm::vec3(cell.x, 0.f, cell.y);   // (-0.1875, 1.99, -0.1875)
    CHECK(Near3(q, -0.1875f, 1.99f, -0.1875f, 1e-6f));
    glm::vec3 toLamp = q - p;
    float r2 = glm::dot(toLamp, toLamp);                // 4.970: the distance squared
    CHECK(Near(r2, 4.9704, 1e-4));
    glm::vec3 l = toLamp / std::sqrt(r2);               // (-0.084, 0.893, -0.443): towards that point, length 1
    CHECK(Near3(l, -0.0841f, 0.8926f, -0.4429f, 1e-4f));
    float cosTheta = std::max(glm::dot(n, l), 0.f);     // 0.893: Lambert's cosine at the floor
    CHECK(Near(cosTheta, 0.8926, 1e-4));
    float cosLamp = std::max(glm::dot(glm::vec3(0.f, -1.f, 0.f), -l), 0.f);   // 0.893: the lamp's own, the same here
    CHECK(Near(cosLamp, 0.8926, 1e-4));
    float dw = cosLamp * (area / 16.f) / r2;            // 0.00281 steradians: the sixteenth of the lamp this point stands for
    CHECK(Near(dw, 0.002806, 0.000001));
}

TRACE(byhand_step17)
{
    // Q1: the floor straight under cell (0, 0)'s middle: r = 1.99, both cosines 1.
    const float dw = 1.f * (0.25f / 16.f) / (1.99f * 1.99f);
    CHECK(Near(dw, 0.00395, 0.00001));
    // Q2: two unit normals 41 degrees apart, blended half and half: the length of the blend.
    const float t = glm::radians(41.f);
    const glm::vec3 blend = 0.5f * glm::vec3(0.f, 1.f, 0.f) + 0.5f * glm::vec3(std::sin(t), std::cos(t), 0.f);
    CHECK(Near(glm::length(blend), 0.937, 0.0005));
    // Q3: the view of the solid angle at (0, 0, 0.8): the 16 dw added, times 4; and the mean cosine there.
    const Terms front = Sum({0.f, 0.f, 0.8f}, {0.f, 1.f, 0.f}, kWhite);
    CHECK(Near(front.angle * 4.f, 0.200, 0.0005) && Near(front.cosMean, 0.925, 0.0005));
}

TRACE(step18)
{
    glm::vec3 p{0.f, 0.f, 0.f}, q{-0.1875f, 1.99f, -0.1875f};   // the floor's centre, and the lamp's point of cell (0, 0)
    glm::vec3 d = q - p;
    glm::vec3 m = p - glm::vec3(-0.40f, 0.50f, -0.30f);          // from the big ball's centre to p
    float a = glm::dot(d, d);                                    // 4.030
    float b = glm::dot(m, d);                                    // -1.126
    float cq = glm::dot(m, m) - 0.50f * 0.50f;                   // c' 0.25: p is outside the ball
    CHECK(Near(a, 4.0304, 1e-4) && Near(b, -1.12625, 1e-5) && Near(cq, 0.25, 1e-6));
    float disc = b * b - a * cq;                                 // 0.261: above 0, so the line meets the ball
    CHECK(Near(disc, 0.2608, 1e-4));
    float t = (-b - std::sqrt(disc)) / a;                        // 0.153: it enters between 0.0001 and 1: blocked
    CHECK(Near(t, 0.1527, 1e-4) && Blocked(p, q));
}

TRACE(byhand_step18)
{
    // Q1: how many of the 16 points the floor's centre sees.
    const Terms centre = Sum({0.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, kWhite);
    CHECK(centre.seen == 8);
    // Q2: L_i's view there, red: kLamp x kShow x 8 / 16.
    CHECK(Near(40.f * (1.f / 40.f) * (float(centre.seen) / 16.f), 0.5, 1e-6));
    // Q3: L_o at (0, 0, 0.8), white floor, all 16 points seen: its red.
    const Terms front = Sum({0.f, 0.f, 0.8f}, {0.f, 1.f, 0.f}, kWhite);
    CHECK(front.seen == 16 && Near(front.reflected.x, 0.428, 0.0005));
    CHECK(Near(front.reflected.x / (0.725f / kPi * 40.f), 0.04632, 0.000005));   // the 16 products cos(theta) x dw
    // f = the albedo without pi, as in run b09: pi times as much.
    CHECK(Near(front.reflected.x * kPi, 1.343, 0.001));
}
