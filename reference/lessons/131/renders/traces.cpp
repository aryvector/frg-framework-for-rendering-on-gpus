// Lesson 131's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 131 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Pipelines::DispatchFor,
// RayTracing::ToTransformMatrix) and glm, and work the apps' arithmetic as the READMEs and the answer give it: the
// clear colours, a building's and a ball's transform, the buffers' sizes, App A's camera ray to the tower, the face and
// its normal, the basis and one occlusion direction, the filter's weights, the cobble's texel and its normal read back,
// four of App B's sixteen directions and their bent sum, the lamp's light, the tiles and a needle. What the apps do with
// each mistake is measured by renders/appvariants.py, not here: the byhand_ traces check the arithmetic of the By-hand
// answers and the @question numbers. The colour worked here for open ground, rgb(229, 219, 205), is what App A's spec
// expects (Apps/131a/expected.spec, and renders/refvalues.out reads it in the reference capture), and the camera's
// pixels are the spec's check pixels: (370, 120) the tower, (229, 202) the roof's edge.
#include <Pipelines/Compute.hpp>
#include <RayTracing/AccelerationInputs.hpp>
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

// The READMEs' lowbias32 hash and Lesson 126's radical inverse, in C++ on uint32_t, as the shaders compute them.
static uint32_t Hash(uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352du;
    x ^= x >> 15; x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}
static float Radical(uint32_t i)
{
    uint32_t r = 0u;
    for (int b = 0; b < 32; ++b)
        r |= ((i >> b) & 1u) << (31 - b);
    return static_cast<float>(r) * 2.3283064365386963e-10f;
}

// App A's camera (trace.comp), for any pixel of 480 x 320.
static glm::vec3 CameraA(float x, float y)
{
    const glm::vec3 eye{5.5f, 6.5f, 8.5f}, lookAt{0.f, 0.8f, 0.f};
    const glm::vec3 forward = glm::normalize(lookAt - eye);
    const glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3{0.f, 1.f, 0.f}));
    const glm::vec3 up = glm::cross(right, forward);
    const glm::vec2 screen = (glm::vec2{x, y} + 0.5f) / glm::vec2{480.f, 320.f} * 2.f - 1.f;
    return glm::normalize(forward + screen.x * 1.5f * 0.5f * right - screen.y * 0.5f * up);
}
// trace.comp's face rule on a point in the box's own space.
static glm::vec3 Face(glm::vec3 local)
{
    const glm::vec3 a = glm::abs(local);
    if (a.x >= a.y && a.x >= a.z)
        return {std::copysign(1.f, local.x), 0.f, 0.f};
    if (a.y >= a.z)
        return {0.f, std::copysign(1.f, local.y), 0.f};
    return {0.f, 0.f, std::copysign(1.f, local.z)};
}
// The basis about a normal and one cosine-weighted direction (trace.comp, ao.comp).
static glm::vec3 Direction(glm::vec3 n, glm::vec2 u)
{
    const float s = n.z >= 0.f ? 1.f : -1.f, a = -1.f / (s + n.z), b = n.x * n.y * a;
    const glm::vec3 tangent{1.f + s * n.x * n.x * a, s * b, -s * n.x}, other{b, s + n.y * n.y * a, -n.y};
    const float r = std::sqrt(u.x), phi = 6.2831853f * u.y;
    return r * std::cos(phi) * tangent + r * std::sin(phi) * other + std::sqrt(1.f - u.x) * n;
}

// ================================================================ Step 8
TRACE(step8)
{
    VkClearColorValue kClay{{0.95f, 0.91f, 0.85f, 1.f}};    // the clay where every ray gets out: bytes 242, 232, 217
    CHECK(Byte(kClay.float32[0]) == 242 && Byte(kClay.float32[1]) == 232 && Byte(kClay.float32[2]) == 217 &&
          kClay.float32[3] == 1.f);
    VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
    CHECK(all.baseMipLevel == 0u && all.levelCount == 1u && all.baseArrayLayer == 0u && all.layerCount == 1u);
}

// ================================================================ Step 9
TRACE(step9)
{
    const glm::mat4 one{1.f};
    glm::mat4 place = glm::translate(one, {3.6f, 2.5f, -1.2f}) * glm::scale(one, {1.f, 5.f, 1.f});  // building 7, the tower
    glm::vec4 corner = place * glm::vec4{0.5f, -0.5f, 0.5f, 1.f};  // (4.1, 0, -0.7): the cube's corner, on the ground
    CHECK(Near3(glm::vec3(corner), 4.1, 0.0, -0.7));
    glm::vec4 roof = place * glm::vec4{0.f, 0.5f, 0.f, 1.f};       // (3.6, 5, -1.2): the middle of its roof, 5 high
    CHECK(Near3(glm::vec3(roof), 3.6, 5.0, -1.2));
    const float* columns = glm::value_ptr(place);                  // columns[12], [13], [14]: 3.6, 2.5, -1.2, the move
    CHECK(columns[12] == 3.6f && columns[13] == 2.5f && columns[14] == -1.2f);
}
TRACE(byhand_step9)
{
    const glm::mat4 one{1.f};
    const glm::mat4 place = glm::translate(one, {3.6f, 2.5f, -1.2f}) * glm::scale(one, {1.f, 5.f, 1.f});
    // copied row by row: the record's move (its fourth column) is 0, and 3.6, 2.5, -1.2 sit in floats 3, 7, 11
    const glm::mat4 rows = glm::transpose(place);
    std::array<float, 16> asRows{};
    std::copy_n(glm::value_ptr(rows), 16, asRows.begin());
    const VkTransformMatrixKHR record = RayTracing::ToTransformMatrix(asRows);
    CHECK(record.matrix[0][3] == 0.f && record.matrix[1][3] == 0.f && record.matrix[2][3] == 0.f);
    CHECK(asRows[3] == 3.6f && asRows[7] == 2.5f && asRows[11] == -1.2f);
    std::array<float, 16> asColumns{};
    std::copy_n(glm::value_ptr(place), 16, asColumns.begin());
    const VkTransformMatrixKHR right = RayTracing::ToTransformMatrix(asColumns);
    CHECK(right.matrix[0][3] == 3.6f && right.matrix[1][3] == 2.5f && right.matrix[2][3] == -1.2f);
    // building 1 moved first and scaled after: its centre (-3.6, 1.1, -3.6) scaled by (1.6, 2.2, 1.6)
    const glm::mat4 swapped = glm::scale(one, {1.6f, 2.2f, 1.6f}) * glm::translate(one, {-3.6f, 1.1f, -3.6f});
    CHECK(Near3(glm::vec3(swapped * glm::vec4{0.f, 0.f, 0.f, 1.f}), -5.76, 2.42, -5.76));
    // moved to (x, 0, z): the tower's foot at -2.5, half of it under the ground
    const glm::mat4 sunk = glm::translate(one, {3.6f, 0.f, -1.2f}) * glm::scale(one, {1.f, 5.f, 1.f});
    CHECK(Near((sunk * glm::vec4{0.f, -0.5f, 0.f, 1.f}).y, -2.5, 1e-5) && Near((sunk * glm::vec4{0.f, 0.5f, 0.f, 1.f}).y, 2.5, 1e-5));
}

// ================================================================ Step 10
TRACE(step10)
{
    VkDeviceSize bytes = VkDeviceSize{480u} * 320u * 32u;   // 4915200: 153600 records of 32 bytes, one a pixel
    CHECK(bytes == 4915200u && bytes / 32u == 153600u);
}

// ================================================================ Step 11
TRACE(step11)
{
    glm::vec3 eye{5.5f, 6.5f, 8.5f}, lookAt{0.f, 0.8f, 0.f};                         // kEye, kLookAt
    glm::vec3 forward = glm::normalize(lookAt - eye);                                // (-0.473, -0.491, -0.732)
    CHECK(Near3(forward, -0.473, -0.491, -0.732));
    glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3{0.f, 1.f, 0.f}));  // (0.840, 0, -0.543)
    CHECK(Near3(right, 0.840, 0.0, -0.543));
    glm::vec3 up = glm::cross(right, forward);                                       // (-0.267, 0.871, -0.412)
    CHECK(Near3(up, -0.267, 0.871, -0.412));
    glm::vec2 screen = (glm::vec2{370.f, 120.f} + 0.5f) / glm::vec2{480.f, 320.f} * 2.f - 1.f;  // (0.544, -0.247): pixel (370, 120)
    CHECK(Near(screen.x, 0.544, 0.0006) && Near(screen.y, -0.247, 0.0006));
    glm::vec3 direction = glm::normalize(forward + screen.x * 1.5f * 0.5f * right - screen.y * 0.5f * up);  // (-0.151, -0.352, -0.924)
    CHECK(Near3(direction, -0.151, -0.352, -0.924));
    float t = (-0.7f - eye.z) / direction.z;                                         // 9.961: where the ray reaches z = -0.7
    CHECK(Near(t, 9.961, 0.0006));
    glm::vec3 hit = eye + t * direction;                                             // (3.998, 2.990, -0.700): the tower's south wall
    CHECK(Near3(hit, 3.998, 2.990, -0.700));
    glm::vec3 local = (hit - glm::vec3{3.6f, 2.5f, -1.2f}) / glm::vec3{1.f, 5.f, 1.f};  // (0.398, 0.098, 0.500): z is farthest out
    CHECK(Near3(local, 0.398, 0.098, 0.500) && std::fabs(local.x) < 0.5f && std::fabs(local.y) < 0.5f);
    glm::vec3 normal{0.f, 0.f, 1.f};                                                 // z's axis, with z's sign: the wall faces south
    CHECK(normal == Face(local));
}
TRACE(byhand_step11)
{
    // the roof's edge, pixel (229, 202), meets building 10 (1.2, 1.2), 1.8 by 0.6 by 1.8, on its roof, y = 0.6
    const glm::vec3 eye{5.5f, 6.5f, 8.5f}, d = CameraA(229.f, 202.f);
    const float t = (0.6f - eye.y) / d.y;
    const glm::vec3 local = (eye + t * d - glm::vec3{1.2f, 0.3f, 1.2f}) / glm::vec3{1.8f, 0.6f, 1.8f};
    CHECK(Near3(local, -0.128, 0.500, 0.493, 0.001));
    CHECK(Face(local) == glm::vec3(0.f, 1.f, 0.f));
    // the record's index of pixel (370, 120), 480 wide
    CHECK(120u * 480u + 370u == 57970u);
    // open on frames 0, 1 and 3, not on 2: after frame 3 the sum is 3, over 4 frames
    float sum = 0.f;
    const float opens[4] = {1.f, 1.f, 0.f, 1.f};
    for (uint32_t f = 0u; f < 4u; ++f)
        sum = (f == 0u ? 0.f : sum) + opens[f];
    CHECK(sum == 3.f && sum / float(3u + 1u) == 0.75f);
    // no running sum (a06): frame 15 writes its own 1, divided by 16: open ground
    const glm::vec3 shade{0.16f, 0.13f, 0.12f}, clay{0.95f, 0.91f, 0.85f};
    const glm::vec3 c = glm::mix(shade, clay, 1.f / 16.f) * 0.944f;
    CHECK(Byte(c.r) == 50 && Byte(c.g) == 43 && Byte(c.b) == 40);
}

// ================================================================ Step 12
TRACE(step12)
{
    Pipelines::DispatchSize groups = Pipelines::DispatchFor({480u, 320u, 1u}, {8u, 8u, 1u});  // 60 x 40 x 1
    CHECK(groups.x == 60u && groups.y == 40u && groups.z == 1u);
    glm::vec3 kShade{0.16f, 0.13f, 0.12f}, kClay{0.95f, 0.91f, 0.85f}, kSun{0.48f, 0.80f, 0.36f};  // the README's
    float face = 0.72f + 0.28f * std::max(glm::dot(glm::vec3{0.f, 1.f, 0.f}, kSun), 0.f);  // 0.944: the ground faces up
    CHECK(Near(face, 0.944, 1e-6));
    glm::vec3 open = glm::mix(kShade, kClay, 1.f) * face;                                   // bytes 229, 219, 205: open ground
    CHECK(Byte(open.r) == 229 && Byte(open.g) == 219 && Byte(open.b) == 205);
}
TRACE(byhand_step12)
{
    const glm::vec3 clay{0.95f, 0.91f, 0.85f}, sun{0.48f, 0.80f, 0.36f};
    const float east = 0.72f + 0.28f * std::max(glm::dot(glm::vec3{1.f, 0.f, 0.f}, sun), 0.f);
    CHECK(Near(east, 0.8544, 1e-5));
    const glm::vec3 c = clay * east;
    CHECK(Byte(c.r) == 207 && Byte(c.g) == 198 && Byte(c.b) == 185);
    const float west = 0.72f + 0.28f * std::max(glm::dot(glm::vec3{-1.f, 0.f, 0.f}, sun), 0.f);
    CHECK(west == 0.72f);
    const Pipelines::DispatchSize g = Pipelines::DispatchFor({481u, 320u, 1u}, {8u, 8u, 1u});
    CHECK(g.x == 61u && g.y == 40u);
    // the sky's top row: kZenith as bytes
    CHECK(Byte(0.45f) == 115 && Byte(0.58f) == 148 && Byte(0.78f) == 199);
}

// ================================================================ Step 13
TRACE(step13)
{
    glm::vec3 normal{0.f, 0.f, 1.f};                                             // the tower's south wall, Step 11's pixel
    float s = normal.z >= 0.f ? 1.f : -1.f;                                      // 1
    CHECK(s == 1.f);
    float a = -1.f / (s + normal.z);                                             // -0.5
    CHECK(a == -0.5f);
    float b = normal.x * normal.y * a;                                           // 0
    CHECK(b == 0.f);
    glm::vec3 tangent{1.f + s * normal.x * normal.x * a, s * b, -s * normal.x};  // (1, 0, 0): east
    CHECK(tangent == glm::vec3(1.f, 0.f, 0.f));
    glm::vec3 other{b, s + normal.y * normal.y * a, -normal.y};                  // (0, 1, 0): up
    CHECK(other == glm::vec3(0.f, 1.f, 0.f));
    uint32_t x = 370u, y = 120u, f = 0u;                                         // the pixel, frame 0
    glm::vec2 u = glm::vec2(Hash(x * 1973u + y * 9277u + f * 26699u), Hash(x * 26699u + y * 3181u + f * 1973u)) * 2.3283064365386963e-10f;  // (0.492, 0.906)
    CHECK(Near(u.x, 0.492, 0.0006) && Near(u.y, 0.906, 0.0006));
    float r = std::sqrt(u.x);                                                    // 0.701
    CHECK(Near(r, 0.701, 0.0006));
    float phi = 6.2831853f * u.y;                                                // 5.690: 326 degrees round
    CHECK(Near(phi, 5.690, 0.0006) && Near(phi * 180.0 / 3.14159265, 326.0, 0.5));
    glm::vec3 d = r * std::cos(phi) * tangent + r * std::sin(phi) * other + std::sqrt(1.f - u.x) * normal;  // (0.581, -0.392, 0.713)
    CHECK(Near3(d, 0.581, -0.392, 0.713) && Near(glm::length(d), 1.0, 1e-5));
}
TRACE(byhand_step13)
{
    // the ground's normal, up: tangent (1, 0, 0), other (0, 0, -1)
    {
        const glm::vec3 n{0.f, 1.f, 0.f};
        const float s = n.z >= 0.f ? 1.f : -1.f, a = -1.f / (s + n.z), b = n.x * n.y * a;
        const glm::vec3 tangent{1.f + s * n.x * n.x * a, s * b, -s * n.x}, other{b, s + n.y * n.y * a, -n.y};
        CHECK(tangent == glm::vec3(1.f, 0.f, 0.f) && other.x == 0.f && other.y == 0.f && other.z == -1.f);
    }
    // u = (0.25, 0.5) about up: (-0.5, 0.866, 0)
    const glm::vec3 d = Direction({0.f, 1.f, 0.f}, {0.25f, 0.5f});
    CHECK(Near3(d, -0.5, 0.866, 0.0));
    // the share of cosine-weighted directions higher than 0.5 above the surface: u.x below 0.75; uniform: 0.5
    int high = 0, uniformHigh = 0;
    const int n = 100000;
    for (int i = 0; i < n; ++i)
    {
        const float ux = (i + 0.5f) / n;
        high += std::sqrt(1.f - ux) > 0.5f;
        uniformHigh += (1.f - ux) > 0.5f;
    }
    CHECK(Near(double(high) / n, 0.75, 1e-4) && Near(double(uniformHigh) / n, 0.5, 1e-4));
    // frame 1 at the same pixel: other inputs, u.x 0.324
    const uint32_t x = 370u, y = 120u, f = 1u;
    CHECK(x * 1973u + y * 9277u + f * 26699u == 1869949u);
    CHECK(Near(Hash(x * 1973u + y * 9277u + f * 26699u) * 2.3283064365386963e-10, 0.324, 0.0006));
}

// ================================================================ Step 14
TRACE(step14)
{
    int radius = 3;                                                            // the default
    float sigma = std::max(radius * 0.5f, 0.5f);                               // 1.5
    CHECK(sigma == 1.5f);
    float w1 = std::exp(-(1.f * 1.f + 0.f * 0.f) / (2.f * sigma * sigma));     // 0.801: a neighbour 1 across
    CHECK(Near(w1, 0.801, 0.0006));
    float w3 = std::exp(-(3.f * 3.f + 0.f * 0.f) / (2.f * sigma * sigma));     // 0.135: 3 across, the window's edge
    CHECK(Near(w3, 0.135, 0.0006));
    float wCorner = std::exp(-(3.f * 3.f + 3.f * 3.f) / (2.f * sigma * sigma));  // 0.018: the window's corner
    CHECK(Near(wCorner, 0.018, 0.0006));
    float faces = glm::dot(glm::vec3{0.f, 1.f, 0.f}, glm::vec3{0.f, 0.f, 1.f});  // 0: a roof and a wall, below 0.9
    CHECK(faces == 0.f && faces < 0.9f);
}
TRACE(byhand_step14)
{
    CHECK(std::max(8 * 0.5f, 0.5f) == 4.f && std::max(1 * 0.5f, 0.5f) == 0.5f && std::max(0 * 0.5f, 0.5f) == 0.5f);
    CHECK(Near(std::exp(-(2.f * 2.f + 1.f * 1.f) / (2.f * 1.5f * 1.5f)), 0.329, 0.0006));
    // three pixels in a row, radius 1 (sigma 0.5), frame 15: this pixel's sum 16, its left neighbour 12 on the same
    // face, its right neighbour 4 on another building
    const float w = std::exp(-1.f / (2.f * 0.5f * 0.5f));
    CHECK(Near(w, 0.135, 0.0006));
    const float edgeAware = (16.f * 1.f + 12.f * w) / (1.f + w) / 16.f;
    const float plain = (16.f * 1.f + 12.f * w + 4.f * w) / (1.f + 2.f * w) / 16.f;
    CHECK(Near(edgeAware, 0.970, 0.0006) && Near(plain, 0.893, 0.0006));
}

// ================================================================ Step 15
TRACE(step15)
{
    VkClearColorValue kStoneColour{{0.80f, 0.76f, 0.70f, 1.f}};   // the floor's stone: red 0.80, green 0.76, blue 0.70
    CHECK(kStoneColour.float32[0] == 0.80f && kStoneColour.float32[1] == 0.76f && kStoneColour.float32[2] == 0.70f);
}

// ================================================================ Step 16
TRACE(step16)
{
    const glm::mat4 one{1.f};
    glm::mat4 place = glm::translate(one, {-1.7f, 0.75f, -0.6f}) * glm::scale(one, glm::vec3{0.75f});  // the big ball, r 0.75
    glm::vec4 bottom = place * glm::vec4{0.f, -1.f, 0.f, 1.f};   // (-1.7, 0, -0.6): it rests on the floor
    CHECK(Near3(glm::vec3(bottom), -1.7, 0.0, -0.6, 1e-5));
    glm::vec4 top = place * glm::vec4{0.f, 1.f, 0.f, 1.f};       // (-1.7, 1.5, -0.6)
    CHECK(Near3(glm::vec3(top), -1.7, 1.5, -0.6, 1e-5));
}

// ================================================================ Step 17
TRACE(step17)
{
    float dx = (40.f + 0.5f) / 64.f - 0.5f, dy = (32.f + 0.5f) / 64.f - 0.5f;   // 0.133, 0.008: texel (40, 32)
    CHECK(Near(dx, 0.133, 0.0006) && Near(dy, 0.008, 0.0006));
    float r = std::sqrt(dx * dx + dy * dy);                                     // 0.133: under 0.42, on the dome
    CHECK(Near(r, 0.133, 0.0006) && r < 0.42f);
    float lean = 0.75f * r / 0.42f;                                             // 0.237
    CHECK(Near(lean, 0.237, 0.0006));
    glm::vec3 n{dx / r * lean, dy / r * lean, std::sqrt(1.f - lean * lean)};    // (0.237, 0.014, 0.971): leans towards +x
    CHECK(Near3(n, 0.237, 0.014, 0.971));
    long red = std::lround((n.x + 1.f) / 2.f * 255.f);                          // 158
    CHECK(red == 158);
    long green = std::lround((n.y + 1.f) / 2.f * 255.f);                        // 129
    CHECK(green == 129);
    long blue = std::lround((n.z + 1.f) / 2.f * 255.f);                         // 251
    CHECK(blue == 251);
    uint32_t texel = uint32_t(red) | uint32_t(green) << 8 | uint32_t(blue) << 16 | 255u << 24;  // 0xFFFB819E: red the lowest byte
    CHECK(texel == 0xFFFB819Eu);
}
TRACE(byhand_step17)
{
    // texel (0, 0): r 0.696, the mortar, (0, 0, 1): bytes 128, 128, 255
    const float dx = 0.5f / 64.f - 0.5f;
    CHECK(std::sqrt(2.f) * std::fabs(dx) >= 0.42f && Near(std::sqrt(2.f) * std::fabs(dx), 0.696, 0.0006));
    CHECK(std::lround((0.f + 1.f) / 2.f * 255.f) == 128 && std::lround((1.f + 1.f) / 2.f * 255.f) == 255);
    // texel (16, 32): red 72, leaning towards -x
    const float ex = (16.f + 0.5f) / 64.f - 0.5f, ey = (32.f + 0.5f) / 64.f - 0.5f, er = std::sqrt(ex * ex + ey * ey);
    const float lean = 0.75f * er / 0.42f;
    CHECK(std::lround((ex / er * lean + 1.f) / 2.f * 255.f) == 72);
}

// ================================================================ Step 18
TRACE(step18)
{
    glm::vec3 tn = glm::vec3{158.f, 129.f, 251.f} / 255.f * 2.f - 1.f;          // (0.239, 0.012, 0.969): Step 17's texel read back
    CHECK(Near3(tn, 0.239, 0.012, 0.969));
    CHECK(Near(glm::length(tn), 0.998, 0.0006));   // of length 0.998 before it is made 1
    glm::vec3 normal = glm::normalize(tn.x * glm::vec3{1.f, 0.f, 0.f} + tn.y * glm::vec3{0.f, 0.f, 1.f} + tn.z * glm::vec3{0.f, 1.f, 0.f});  // (0.240, 0.971, 0.012)
    CHECK(Near3(normal, 0.240, 0.971, 0.012));
    glm::vec3 up{0.f, 1.f, 0.f}, tangent{1.f, 0.f, 0.f}, other{0.f, 0.f, -1.f};  // the basis about up (Step 13's By hand)
    auto ray = [&](uint32_t i) {                                                 // ray i of 16 about up, rotation 0
        glm::vec2 u{(i + 0.5f) / 16.f, Radical(i)};
        float r = std::sqrt(u.x), phi = 6.2831853f * u.y;
        return r * std::cos(phi) * tangent + r * std::sin(phi) * other + std::sqrt(1.f - u.x) * up;
    };
    glm::vec3 d0 = ray(0u), d1 = ray(1u), d2 = ray(2u), d3 = ray(3u);           // the first four of the sixteen
    CHECK(Near3(d0, 0.177, 0.984, 0.0) && Near3(d1, -0.306, 0.952, 0.0) && Near3(d2, 0.0, 0.919, -0.395) &&
          Near3(d3, 0.0, 0.884, 0.468));
    glm::vec3 bent = d0 + d2 + d3;                                               // (0.177, 2.787, 0.072): d1, to the left, blocked
    CHECK(Near3(bent, 0.177, 2.787, 0.072));
    glm::vec3 lean = glm::normalize(bent);                                       // (0.063, 0.998, 0.026): leans right, away
    CHECK(Near3(lean, 0.063, 0.998, 0.026));
}
TRACE(byhand_step18)
{
    CHECK(Radical(2u) == 0.25f && Radical(1u) == 0.5f && Radical(3u) == 0.75f);
    const glm::vec3 up{0.f, 1.f, 0.f}, tangent{1.f, 0.f, 0.f}, other{0.f, 0.f, -1.f};
    auto ray = [&](uint32_t i) {
        glm::vec2 u{(i + 0.5f) / 16.f, Radical(i)};
        float r = std::sqrt(u.x), phi = 6.2831853f * u.y;
        return r * std::cos(phi) * tangent + r * std::sin(phi) * other + std::sqrt(1.f - u.x) * up;
    };
    // d0, to the right, blocked in its place: the sum leans left
    const glm::vec3 lean = glm::normalize(ray(1u) + ray(2u) + ray(3u));
    CHECK(Near(lean.x, -0.110, 0.0006));
    // all sixteen open: the sum's direction is nearly the normal
    glm::vec3 sum{0.f};
    for (uint32_t i = 0u; i < 16u; ++i)
        sum += ray(i);
    CHECK(Near3(glm::normalize(sum), -0.013, 1.000, 0.023, 0.001));
}

// ================================================================ Step 19
TRACE(step19)
{
    glm::vec3 lamp = glm::normalize(glm::vec3{-0.55f, 0.65f, 0.52f});          // (-0.551, 0.651, 0.521)
    CHECK(Near3(lamp, -0.551, 0.651, 0.521));
    float light = 0.55f * (16.f / 16.f) + 0.45f * std::max(glm::dot(glm::vec3{0.f, 1.f, 0.f}, lamp), 0.f);  // 0.843: open floor, normal up
    CHECK(Near(light, 0.843, 0.0006));
    glm::vec3 colour = glm::vec3{0.80f, 0.76f, 0.70f} * light;                  // (0.675, 0.641, 0.590)
    CHECK(Near3(colour, 0.675, 0.641, 0.590));
}
TRACE(byhand_step19)
{
    const glm::vec3 lamp = glm::normalize(glm::vec3{-0.55f, 0.65f, 0.52f});
    // Step 18's mapped normal, leaning to +x, away from the lamp: 0.778
    const glm::vec3 n = glm::normalize(glm::vec3{0.2392f, 0.9686f, 0.0118f});
    CHECK(Near(0.55f + 0.45f * std::max(glm::dot(n, lamp), 0.f), 0.778, 0.001));
    // the mirror one, leaning to -x, towards it: 0.897
    const glm::vec3 m = glm::normalize(glm::vec3{-0.2392f, 0.9686f, 0.0118f});
    CHECK(Near(0.55f + 0.45f * std::max(glm::dot(m, lamp), 0.f), 0.897, 0.001));
    CHECK(Near(std::sqrt(0.55 * 0.55 + 0.65 * 0.65 + 0.52 * 0.52), 0.998, 0.0006));
}

// ================================================================ Step 20
TRACE(step20)
{
    uint32_t across = (528u + 31u) / 32u, down = (336u + 31u) / 32u;            // 17 x 11 tiles: the last of each cut short
    CHECK(across == 17u && down == 11u);
    VkDeviceSize tileBytes = VkDeviceSize{across} * down * 16u;                 // 2992: one vec4 a tile
    CHECK(tileBytes == 2992u);
    glm::uvec2 p = glm::uvec2{263u, 87u} * 2u + glm::uvec2{3u & 1u, 3u >> 1};   // (527, 175): invocation (263, 87)'s fourth pixel
    CHECK(p == glm::uvec2(527u, 175u) && 263u / 16u == 16u && 87u / 16u == 5u);
    uint32_t count = std::min(32u, 528u - 16u * 32u) * std::min(32u, 336u - 5u * 32u);  // 512: tile (16, 5) has 16 by 32
    CHECK(count == 512u);
    glm::vec3 forward = glm::normalize(glm::vec3{0.f, 0.2f, -0.4f} - glm::vec3{0.f, 4.f, 4.6f});  // (0, -0.605, -0.796)
    CHECK(Near3(forward, 0.0, -0.605, -0.796));
    glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3{0.f, 1.f, 0.f}));               // (1, 0, 0)
    CHECK(Near3(right, 1.0, 0.0, 0.0));
    glm::vec3 up = glm::cross(right, forward);                                                     // (0, 0.796, -0.605)
    CHECK(Near3(up, 0.0, 0.796, -0.605));
    glm::vec3 m{0.f, 1.f, 0.f};                                                                    // a tile's mean, straight up
    glm::vec2 tip = glm::vec2{16.f, 16.f} + 14.f * glm::vec2{glm::dot(m, right), -glm::dot(m, up)};  // (16, 4.854): 11.1 above
    CHECK(Near(tip.x, 16.0, 1e-5) && Near(tip.y, 4.854, 0.0006));
}
TRACE(byhand_step20)
{
    CHECK((1024u + 31u) / 32u == 32u);
    int steps = 0;
    for (uint32_t stride = 128u; stride > 0u; stride >>= 1)
        ++steps;
    CHECK(steps == 8);
    CHECK(std::min(32u, 528u - 16u * 32u) * std::min(32u, 336u - 10u * 32u) == 256u);
    CHECK(Near(7000.0 / (512.0 * 16.0), 0.854, 0.0006));
    CHECK(Near(7000.0 / (1024.0 * 16.0), 0.427, 0.0006));   // over a whole tile's 1024: halved
    const glm::vec3 forward = glm::normalize(glm::vec3{0.f, 0.2f, -0.4f} - glm::vec3{0.f, 4.f, 4.6f});
    const glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3{0.f, 1.f, 0.f})), up = glm::cross(right, forward);
    const glm::vec3 m{0.6f, 0.8f, 0.f};
    const glm::vec2 tip = glm::vec2{16.f, 16.f} + 14.f * glm::vec2{glm::dot(m, right), -glm::dot(m, up)};
    CHECK(Near(tip.x, 24.4, 1e-4) && Near(tip.y, 7.083, 0.001));
    // 16 x 16 invocations of one vec4 each: 4096 bytes of shared memory; a whole tile's 256 invocations, 1024 pixels
    CHECK(16u * 16u * 16u == 4096u && 16u * 16u * 4u == 1024u);
    // one pixel an invocation (b23): a quarter of a tile counted; a 64 stride (b19): half
    CHECK(16u * 16u * 1u * 4u == 1024u);
}
