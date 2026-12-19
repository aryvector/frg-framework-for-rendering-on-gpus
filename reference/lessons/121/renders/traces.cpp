// Lesson 121's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 121 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Common::MakePlane,
// Common::MakeSphere, RayTracing::AlignUp) and glm, and work the apps' arithmetic as the READMEs and the answer give it
// (a card's transform, PaintLeaf and one mean of four, the coordinate and the level the hit shaders work out, the sky's
// colour at a checked pixel and App B's at one pixel of its capture (renders/skypixel.out), the binding tables, the ball's normals and its tangent frame, the green's light). What the
// apps do with each mistake is measured by renders/appvariants.py, not here: the byhand_ traces check the arithmetic of
// the By-hand answers and the @question numbers. The colours worked here, rgb(201, 216, 235) for the sky through the
// near card and rgb(45, 81, 40) for the ball's shadow, are the colours the apps' specs expect (Apps/121a and 121b,
// expected.spec), and the tables' 96 and 128 bytes are what the reference apps log (renders/appvariants.out).
#include <Common/Shapes.hpp>
#include <RayTracing/AccelerationInputs.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static bool Near3(glm::vec3 v, double x, double y, double z, double tol = 0.0006)
{
    return Near(v.x, x, tol) && Near(v.y, y, tol) && Near(v.z, z, tol);
}
static long Byte(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded

// Lesson 120's sRGB curve, as both apps' camera.rgen stores each channel: light, 0 to 1, to the number stored.
static float Encode(float light)
{
    light = std::clamp(light, 0.f, 1.f);
    return light <= 0.0031308f ? 12.92f * light : 1.055f * std::pow(light, 1.f / 2.4f) - 0.055f;
}

// App A's README: the leaf, level 0, in light (given, copied).
constexpr uint32_t kSide = 128u;
struct Texel
{
    float r, g, b, a;
};
static Texel PaintLeaf(uint32_t x, uint32_t y)
{
    const float u = (static_cast<float>(x) + 0.5f) / kSide, v = (static_cast<float>(y) + 0.5f) / kSide;
    const float across = std::abs(u - 0.5f);
    const float along  = (v - 0.08f) / 0.88f;
    if (along <= 0.f || along >= 1.f)
        return across < 0.018f && v < 0.08f ? Texel{0.30f, 0.20f, 0.06f, 1.f} : Texel{0.80f, 0.80f, 0.80f, 0.f};
    const float halfWidth = 0.40f * std::pow(std::sin(3.14159265f * along), 0.7f) * (1.f - 0.25f * along);
    if (across >= halfWidth)
        return {0.80f, 0.80f, 0.80f, 0.f};
    const bool vein = across < 0.014f || (std::fmod((along - across * 1.1f) * 7.f + 7.f, 1.f) < 0.09f && across < halfWidth * 0.85f);
    const float shade = ((x + y) & 1u) ? 1.12f : 0.88f;
    if (vein)
        return {0.42f * shade, 0.52f * shade, 0.14f * shade, 1.f};
    return {(0.08f + 0.14f * along) * shade, (0.30f + 0.12f * along) * shade, 0.04f * shade, 1.f};
}

// Both hit shaders' arithmetic, on the CPU: the coordinate at the point crossed, and the level.
static glm::vec2 CoordinateAt(const Common::Mesh& m, uint32_t primitive, glm::vec2 bary)
{
    const glm::vec2 uv0 = m.vertices[m.indices[3u * primitive + 0u]].uv, uv1 = m.vertices[m.indices[3u * primitive + 1u]].uv,
                    uv2 = m.vertices[m.indices[3u * primitive + 2u]].uv;
    return uv0 * (1.f - bary.x - bary.y) + uv1 * bary.x + uv2 * bary.y;
}
static float LevelAt(float distance, float height) { return std::log2(distance * (2.f * 0.40f / height) * 256.f); }

// App B's README: the dimples' map in tangent space.
static glm::vec3 DimpleNormal(glm::vec2 uv)
{
    const glm::vec2 d = glm::fract(uv * glm::vec2(24.f, 12.f)) - 0.5f;
    if (glm::length(d) >= 0.38f)
        return {0.f, 0.f, 1.f};
    return glm::normalize(glm::vec3(-d * 1.5f, 1.f));
}
static const glm::mat4 kOne(1.f);
static glm::mat4 BallPlace()
{
    return glm::translate(kOne, {0.f, 1.f, -4.5f}) * glm::rotate(kOne, glm::radians(20.f), glm::vec3{0.f, 1.f, 0.f}) *
           glm::rotate(kOne, glm::radians(30.f), glm::vec3{1.f, 0.f, 0.f});
}
static const glm::vec3 kSun{-0.5025f, 0.7035f, 0.5025f};

// ================================================================ Step 8
TRACE(step8)
{
    VkClearColorValue kHorizon{{0.70f, 0.78f, 0.86f, 1.f}};    // red, green, blue, alpha: light, 0 to 1
    CHECK(kHorizon.float32[0] == 0.70f && kHorizon.float32[1] == 0.78f && kHorizon.float32[2] == 0.86f &&
          kHorizon.float32[3] == 1.f);
    VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
    CHECK(all.baseMipLevel == 0u && all.levelCount == 1u && all.baseArrayLayer == 0u && all.layerCount == 1u);
}

// ================================================================ Step 9
TRACE(step9)
{
    const glm::mat4 one{1.f};
    glm::vec4 p{0.5f, 0.f, 0.5f, 1.f};                                         // MakePlane's corner of uv (1, 1)
    p = glm::scale(one, glm::vec3{0.5f}) * p;                                 // (0.25, 0, 0.25): scaled by 0.5
    CHECK(Near3(glm::vec3(p), 0.25, 0.0, 0.25));
    p = glm::rotate(one, glm::radians(90.f), glm::vec3{1.f, 0.f, 0.f}) * p;   // (0.25, -0.25, 0): stood up
    CHECK(Near3(glm::vec3(p), 0.25, -0.25, 0.0));
    p = glm::rotate(one, glm::radians(30.f), glm::vec3{0.f, 0.f, 1.f}) * p;   // (0.342, -0.092, 0): spin 30 about z
    CHECK(Near3(glm::vec3(p), 0.342, -0.092, 0.0));
    p = glm::rotate(one, glm::radians(10.f), glm::vec3{0.f, 1.f, 0.f}) * p;   // (0.336, -0.092, -0.059): tilt 10 about y
    CHECK(Near3(glm::vec3(p), 0.336, -0.092, -0.059));
    p = glm::translate(one, glm::vec3{-0.36f, -0.14f, -0.95f}) * p;           // (-0.024, -0.232, -1.009): moved
    CHECK(Near3(glm::vec3(p), -0.024, -0.232, -1.009));
}
TRACE(byhand_step9)
{
    const glm::mat4 one{1.f};
    const glm::mat4 place = glm::translate(one, {-0.36f, -0.14f, -0.95f}) *
                            glm::rotate(one, glm::radians(10.f), glm::vec3{0.f, 1.f, 0.f}) *
                            glm::rotate(one, glm::radians(30.f), glm::vec3{0.f, 0.f, 1.f}) *
                            glm::rotate(one, glm::radians(90.f), glm::vec3{1.f, 0.f, 0.f}) * glm::scale(one, glm::vec3{0.5f});
    // the one product, as glm writes it, does the five in the trace's order
    CHECK(Near3(glm::vec3(place * glm::vec4(0.5f, 0.f, 0.5f, 1.f)), -0.024, -0.232, -1.009));
    // the card's normal: towards the camera, 0.5 long
    const glm::vec3 n = glm::vec3(place * glm::vec4(0.f, 1.f, 0.f, 0.f));
    CHECK(Near3(n, 0.087, 0.0, 0.492) && Near(glm::length(n), 0.5, 0.0006));
    // the tilt before the spin (run a24): the centre stays, the normal changes
    const glm::mat4 other = glm::translate(one, {-0.36f, -0.14f, -0.95f}) *
                            glm::rotate(one, glm::radians(30.f), glm::vec3{0.f, 0.f, 1.f}) *
                            glm::rotate(one, glm::radians(10.f), glm::vec3{0.f, 1.f, 0.f}) *
                            glm::rotate(one, glm::radians(90.f), glm::vec3{1.f, 0.f, 0.f}) * glm::scale(one, glm::vec3{0.5f});
    CHECK(Near3(glm::vec3(other * glm::vec4(0.f, 0.f, 0.f, 1.f)), -0.36, -0.14, -0.95));
    CHECK(Near3(glm::vec3(other * glm::vec4(0.f, 1.f, 0.f, 0.f)), 0.075, 0.043, 0.492));
    // the card: 4 vertices, 6 indices
    const Common::Mesh card = Common::MakePlane(1.f, 1u);
    CHECK(card.vertices.size() == 4u && card.indices.size() == 6u);
}

// ================================================================ Step 10
TRACE(step10)
{
    Texel a = PaintLeaf(40u, 60u), b = PaintLeaf(41u, 60u);  // a.g 0.311, b.g 0.396: dark and light, 0.88 and 1.12
    CHECK(Near(a.g, 0.311, 0.0006) && Near(b.g, 0.396, 0.0006));
    Texel c = PaintLeaf(40u, 61u), d = PaintLeaf(41u, 61u);  // c.g 0.397, d.g 0.312: the chequer, the row below
    CHECK(Near(c.g, 0.397, 0.0006) && Near(d.g, 0.312, 0.0006));
    float g = (a.g + b.g + c.g + d.g) / 4.f;                 // 0.354: level 1's texel (20, 30), the chequer gone
    CHECK(Near(g, 0.354, 0.0006));
    long stored = std::lround(std::clamp(g, 0.f, 1.f) * 255.f);  // 90: its green byte
    CHECK(stored == 90);
    uint32_t bytes = (128u * 128u + 64u * 64u + 32u * 32u + 16u * 16u + 8u * 8u + 4u * 4u + 2u * 2u + 1u) * 4u;  // 87380
    CHECK(bytes == 87380u);
}
TRACE(byhand_step10)
{
    // level 3's offset: the bytes of levels 0, 1 and 2
    CHECK((128u * 128u + 64u * 64u + 32u * 32u) * 4u == 86016u);
    // a clear texel, and the stored bytes of texels (40, 60) and (41, 60)
    const Texel clear = PaintLeaf(5u, 5u);
    CHECK(clear.a == 0.f && clear.r == 0.80f);
    const Texel a = PaintLeaf(40u, 60u), b = PaintLeaf(41u, 60u);
    CHECK(Byte(a.g) == 79 && Byte(b.g) == 101);
    // the levels: 128 halved down to 1
    uint32_t levels = 0u;
    for (uint32_t size = 128u; size >= 1u; size /= 2u) ++levels;
    CHECK(levels == 8u);
}

// ================================================================ Step 11
TRACE(step11)
{
    Common::Mesh card = Common::MakePlane(1.f, 1u);    // uv (0, 0), (1, 0), (0, 1), (1, 1); indices 0 2 1, 1 2 3
    CHECK(card.vertices[0].uv == glm::vec2(0.f, 0.f) && card.vertices[1].uv == glm::vec2(1.f, 0.f) &&
          card.vertices[2].uv == glm::vec2(0.f, 1.f) && card.vertices[3].uv == glm::vec2(1.f, 1.f));
    CHECK((card.indices == std::vector<uint32_t>{0, 2, 1, 1, 2, 3}));
    uint32_t primitive = 1u;                           // gl_PrimitiveID: the card's second triangle
    glm::vec2 bary{0.25f, 0.5f};                       // the hit attribute: corner 1's weight, corner 2's
    uint32_t v0 = card.indices[3u * primitive + 0u];   // 1: corner 0 is vertex 1
    CHECK(v0 == 1u);
    uint32_t v1 = card.indices[3u * primitive + 1u];   // 2
    CHECK(v1 == 2u);
    uint32_t v2 = card.indices[3u * primitive + 2u];   // 3
    CHECK(v2 == 3u);
    const float* floats = &card.vertices[0].position.x;  // the buffer as the shader reads it: 8 floats a vertex
    CHECK(sizeof(Common::Vertex3D) == 32u);
    glm::vec2 uv0{floats[8u * v0 + 6u], floats[8u * v0 + 7u]};  // (1, 0): floats 14 and 15
    CHECK(uv0 == glm::vec2(1.f, 0.f) && 8u * v0 + 6u == 14u);
    glm::vec2 uv1{floats[8u * v1 + 6u], floats[8u * v1 + 7u]};  // (0, 1): floats 22 and 23
    CHECK(uv1 == glm::vec2(0.f, 1.f) && 8u * v1 + 6u == 22u);
    glm::vec2 uv2{floats[8u * v2 + 6u], floats[8u * v2 + 7u]};  // (1, 1): floats 30 and 31
    CHECK(uv2 == glm::vec2(1.f, 1.f) && 8u * v2 + 6u == 30u);
    glm::vec2 uv = uv0 * (1.f - bary.x - bary.y) + uv1 * bary.x + uv2 * bary.y;  // (0.75, 0.75): weights 0.25, 0.25, 0.5
    CHECK(uv == glm::vec2(0.75f, 0.75f) && uv == CoordinateAt(card, primitive, bary));
    float pixel = 2.f * 0.40f / 360.f;                 // 0.00222: the angle one pixel covers, 360 rows
    CHECK(Near(pixel, 0.00222, 0.000005));
    float level = std::log2(1.053f * pixel * 256.f);   // -0.74: the near leaf, 1.053 away, 0.599 texels a pixel
    CHECK(Near(level, -0.74, 0.005) && Near(1.053f * pixel * 256.f, 0.599, 0.0006));
}
TRACE(byhand_step11)
{
    const Common::Mesh card = Common::MakePlane(1.f, 1u);
    // @question: triangle 0 at bary (0.5, 0.25): u
    const glm::vec2 q1 = CoordinateAt(card, 0u, {0.5f, 0.25f});
    CHECK(q1 == glm::vec2(0.25f, 0.5f));
    // @question: the float of triangle 0's corner 1 (vertex 2) holding u
    CHECK(8u * card.indices[3u * 0u + 1u] + 6u == 22u);
    // @question: the far leaf, 12.109 away
    CHECK(Near(LevelAt(12.109f, 360.f), 2.78, 0.005));
    // @question: 720 rows, the near leaf
    CHECK(Near(LevelAt(1.053f, 720.f), -1.74, 0.005));
    // @question: without the pixel's angle, how much coarser at the far leaf
    CHECK(Near(std::log2(12.109f * 256.f) - LevelAt(12.109f, 360.f), 8.81, 0.005));
    // the middle leaf's level (levels.out)
    CHECK(Near(LevelAt(2.213f, 360.f), 0.33, 0.005));
    // the trace's point: texel (96, 96) is clear, so the candidate is ignored; (0.25, 0.5) is on the leaf
    CHECK(PaintLeaf(96u, 96u).a == 0.f && PaintLeaf(32u, 64u).a == 1.f);
}

// ================================================================ Step 12
TRACE(step12)
{
    glm::vec2 screen = glm::vec2(35.5f / 640.f, 230.5f / 360.f) * 2.f - 1.f;  // (-0.889, 0.281): pixel (35, 230)
    CHECK(Near(screen.x, -0.889, 0.0006) && Near(screen.y, 0.281, 0.0006));
    glm::vec3 direction = glm::normalize(glm::vec3(screen.x * (640.f / 360.f) * 0.40f, -screen.y * 0.40f, -1.f));
    CHECK(Near3(direction, -0.532, -0.094, -0.841));
    float up = std::clamp(direction.y * 2.f + 0.4f, 0.f, 1.f);                // 0.211: a little below the horizon
    CHECK(Near(up, 0.211, 0.0006));
    glm::vec3 sky = glm::mix(glm::vec3(0.70f, 0.78f, 0.86f), glm::vec3(0.16f, 0.34f, 0.72f), up);  // (0.586, 0.687, 0.830)
    CHECK(Near3(sky, 0.586, 0.687, 0.830));
    glm::vec3 stored{Encode(sky.r), Encode(sky.g), Encode(sky.b)};           // bytes 201, 216, 235: the check's colour
    CHECK(Byte(stored.r) == 201 && Byte(stored.g) == 216 && Byte(stored.b) == 235);
}

// ================================================================ Step 13
TRACE(step13)
{
    VkDeviceSize handleSize = 32u, handleAlignment = 16u, base = 32u;          // this GPU's
    VkDeviceSize stride = RayTracing::AlignUp(handleSize, handleAlignment);    // 32: one record
    CHECK(stride == 32u);
    VkDeviceSize region = RayTracing::AlignUp(stride, base);                   // 32: a region of one record
    CHECK(region == 32u);
    VkDeviceSize missAt = region, hitAt = 2u * region, bytes = 3u * region;    // 32, 64, 96: the log line's
    CHECK(missAt == 32u && hitAt == 64u && bytes == 96u);
}
TRACE(byhand_step13)
{
    // a GPU of base alignment 64
    const VkDeviceSize region = RayTracing::AlignUp(RayTracing::AlignUp(32u, 16u), 64u);
    CHECK(region == 64u && 2u * region == 128u && 3u * region == 192u);
}

// ================================================================ Step 14
TRACE(step14)
{
    VkClearColorValue kHorizon{{0.62f, 0.72f, 0.84f, 1.f}};   // App B's horizon: the capture's bytes 158, 184, 214
    CHECK(Byte(kHorizon.float32[0]) == 158 && Byte(kHorizon.float32[1]) == 184 && Byte(kHorizon.float32[2]) == 214);
}

// ================================================================ Step 15
TRACE(step15)
{
    Common::Mesh sphere = Common::MakeSphere(1.f, 16u, 8u);  // 153 vertices: 9 rings of 17
    CHECK(sphere.vertices.size() == 153u);
    size_t triangles = sphere.indices.size() / 3u;           // 224: 16 x 8 squares of two, less 16 at each pole
    CHECK(triangles == 224u && 16u * 8u * 2u - 32u == 224u);
    const glm::mat4 one{1.f};
    glm::vec4 pole{0.f, 1.f, 0.f, 0.f};                                          // the ball's own up, its top pole
    pole = glm::rotate(one, glm::radians(30.f), glm::vec3{1.f, 0.f, 0.f}) * pole;  // (0, 0.866, 0.5): tipped
    CHECK(Near3(glm::vec3(pole), 0.0, 0.866, 0.5));
    pole = glm::rotate(one, glm::radians(20.f), glm::vec3{0.f, 1.f, 0.f}) * pole;  // (0.171, 0.866, 0.470): turned
    CHECK(Near3(glm::vec3(pole), 0.171, 0.866, 0.470));
}
TRACE(byhand_step15)
{
    const glm::mat4 one{1.f};
    // the move changes no direction; the same product in one line
    CHECK(Near3(glm::vec3(BallPlace() * glm::vec4(0.f, 1.f, 0.f, 0.f)), 0.171, 0.866, 0.470));
    // the two turns the other way round (run b22)
    const glm::mat4 other = glm::rotate(one, glm::radians(30.f), glm::vec3{1.f, 0.f, 0.f}) *
                            glm::rotate(one, glm::radians(20.f), glm::vec3{0.f, 1.f, 0.f});
    CHECK(Near3(glm::vec3(other * glm::vec4(0.f, 1.f, 0.f, 0.f)), 0.0, 0.866, 0.5));
}

// ================================================================ Step 16
TRACE(step16_sky)
{
    glm::vec2 screen = glm::vec2(320.5f / 640.f, 40.5f / 480.f) * 2.f - 1.f;   // (0.002, -0.831): pixel (320, 40)
    CHECK(Near(screen.x, 0.002, 0.0006) && Near(screen.y, -0.831, 0.0006));
    glm::vec3 direction = glm::normalize(glm::vec3(screen.x * (640.f / 480.f) * 0.40f, -screen.y * 0.40f, -1.f));
    CHECK(Near3(direction, 0.001, 0.316, -0.949));
    float up = std::sqrt(std::clamp(direction.y * 2.5f, 0.f, 1.f));           // 0.888: high in the sky
    CHECK(Near(up, 0.888, 0.0006));
    glm::vec3 sky = glm::mix(glm::vec3(0.62f, 0.72f, 0.84f), glm::vec3(0.12f, 0.28f, 0.66f), up);  // (0.176, 0.329, 0.680)
    CHECK(Near3(sky, 0.176, 0.329, 0.680));
    glm::vec3 stored{Encode(sky.r), Encode(sky.g), Encode(sky.b)};             // bytes 116, 155, 215
    CHECK(Byte(stored.r) == 116 && Byte(stored.g) == 155 && Byte(stored.b) == 215);   // renders/skypixel.out: the capture's
}
TRACE(step16)
{
    Common::Mesh sphere = Common::MakeSphere(1.f, 16u, 8u);
    const glm::mat4 one{1.f};
    uint32_t primitive = 40u;                                     // a triangle near the top of the ball
    const Common::Vertex3D& c0 = sphere.vertices[sphere.indices[3u * primitive + 0u]];  // normal (-0.383, 0.924, 0)
    CHECK(sphere.indices[3u * primitive] == 29u && Near3(c0.normal, -0.383, 0.924, 0.0));
    const Common::Vertex3D& c1 = sphere.vertices[sphere.indices[3u * primitive + 1u]];  // (-0.707, 0.707, 0)
    CHECK(Near3(c1.normal, -0.707, 0.707, 0.0));
    const Common::Vertex3D& c2 = sphere.vertices[sphere.indices[3u * primitive + 2u]];  // (-0.354, 0.924, 0.146)
    CHECK(Near3(c2.normal, -0.354, 0.924, 0.146));
    glm::vec3 w{1.f / 3.f, 1.f / 3.f, 1.f / 3.f};                 // the middle of the triangle
    glm::vec3 blend = c0.normal * w.x + c1.normal * w.y + c2.normal * w.z;  // (-0.481, 0.852, 0.049): 0.979 long
    CHECK(Near3(blend, -0.481, 0.852, 0.049) && Near(glm::length(blend), 0.979, 0.0006));
    glm::vec3 n = glm::normalize(blend);                          // (-0.491, 0.870, 0.050)
    CHECK(Near3(n, -0.491, 0.870, 0.050));
    glm::vec3 flat = glm::normalize(glm::cross(c1.position - c0.position, c2.position - c0.position));  // (-0.552, 0.826, 0.110)
    CHECK(Near3(flat, -0.552, 0.826, 0.110) && Near(glm::degrees(std::acos(glm::dot(n, flat))), 5.5, 0.05));
    glm::mat3 toWorld{glm::rotate(one, glm::radians(20.f), glm::vec3{0.f, 1.f, 0.f}) *
                      glm::rotate(one, glm::radians(30.f), glm::vec3{1.f, 0.f, 0.f})};  // Step 15's two turns
    CHECK(toWorld == glm::mat3(BallPlace()));
    glm::vec3 N = glm::normalize(toWorld * n);                    // (-0.298, 0.728, 0.617): into the world
    CHECK(Near3(N, -0.298, 0.728, 0.617));
}
TRACE(byhand_step16)
{
    const Common::Mesh sphere = Common::MakeSphere(1.f, 16u, 8u);
    const Common::Vertex3D& c0 = sphere.vertices[sphere.indices[120]];
    const Common::Vertex3D& c1 = sphere.vertices[sphere.indices[121]];
    const Common::Vertex3D& c2 = sphere.vertices[sphere.indices[122]];
    const glm::vec3 n = glm::normalize((c0.normal + c1.normal + c2.normal) / 3.f);
    // @question: the blend's length at the middle
    CHECK(Near(glm::length((c0.normal + c1.normal + c2.normal) / 3.f), 0.979, 0.0006));
    // @question: bary (1, 0): the blend is corner 1's normal; its y
    const glm::vec2 bary{1.f, 0.f};
    const glm::vec3 at1 = c0.normal * (1.f - bary.x - bary.y) + c1.normal * bary.x + c2.normal * bary.y;
    CHECK(at1 == c1.normal && Near(at1.y, 0.707, 0.0006));
    // @question: N with the sun, in the world, and the normal left in the ball's space
    const glm::vec3 N = glm::normalize(glm::mat3(BallPlace()) * n);
    CHECK(Near(glm::dot(N, kSun), 0.972, 0.0006) && Near(glm::dot(n, kSun), 0.884, 0.0006));
    // the halfway point of an edge: 0.981 long
    CHECK(Near(glm::length((c0.normal + c1.normal) / 2.f), 0.981, 0.0006));
}

// ================================================================ Step 17
TRACE(step17)
{
    Common::Mesh sphere = Common::MakeSphere(1.f, 16u, 8u);   //~
    const Common::Vertex3D& c0 = sphere.vertices[29], & c1 = sphere.vertices[46], & c2 = sphere.vertices[30];   //~
    glm::vec3 n = glm::normalize(c0.normal + c1.normal + c2.normal);   //~
    glm::vec3 e1 = c1.position - c0.position, e2 = c2.position - c0.position;  // (-0.324, -0.217, 0), (0.029, 0, 0.146)
    CHECK(Near3(e1, -0.324, -0.217, 0.0) && Near3(e2, 0.029, 0.0, 0.146));
    glm::vec2 d1 = c1.uv - c0.uv, d2 = c2.uv - c0.uv;                          // (0, 0.125), (0.0625, 0)
    CHECK(d1 == glm::vec2(0.f, 0.125f) && d2 == glm::vec2(0.0625f, 0.f));
    float det = d1.x * d2.y - d2.x * d1.y;                                     // -0.0078
    CHECK(Near(det, -0.0078125, 1e-7));
    glm::vec3 dPdu = (e1 * d2.y - e2 * d1.y) / det;                            // (0.466, 0, 2.343): round the ball
    CHECK(Near3(dPdu, 0.466, 0.0, 2.343));
    glm::vec3 dPdv = (e2 * d1.x - e1 * d2.x) / det;                            // (-2.595, -1.734, 0): down the ball
    CHECK(Near3(dPdv, -2.595, -1.734, 0.0));
    glm::vec3 T = glm::normalize(dPdu - n * glm::dot(n, dPdu));                // (0.172, 0.041, 0.984)
    CHECK(Near3(T, 0.172, 0.041, 0.984) && Near(glm::dot(T, n), 0.0, 1e-6));
    glm::vec3 B = glm::cross(n, T);                                            // (0.854, 0.492, -0.170): up the ball
    CHECK(Near3(B, 0.854, 0.492, -0.170));
    float side = glm::dot(B, dPdv);                                            // -3.07: against dP/dv, so B = -B
    CHECK(Near(side, -3.07, 0.005));
}
TRACE(byhand_step17)
{
    const Common::Mesh sphere = Common::MakeSphere(1.f, 16u, 8u);
    const Common::Vertex3D &c0 = sphere.vertices[29], &c1 = sphere.vertices[46], &c2 = sphere.vertices[30];
    CHECK(sphere.indices[120] == 29u && sphere.indices[121] == 46u && sphere.indices[122] == 30u);
    // the same sign in the world: a turn changes no dot product
    const glm::mat3 toWorld = glm::mat3(BallPlace());
    const glm::vec3 n = glm::normalize(c0.normal + c1.normal + c2.normal);
    const glm::vec3 e1 = c1.position - c0.position, e2 = c2.position - c0.position;
    const glm::vec2 d1 = c1.uv - c0.uv, d2 = c2.uv - c0.uv;
    const float det = d1.x * d2.y - d2.x * d1.y;
    const glm::vec3 U = toWorld * ((e1 * d2.y - e2 * d1.y) / det), V = toWorld * ((e2 * d1.x - e1 * d2.x) / det);
    const glm::vec3 N = glm::normalize(toWorld * n);
    const glm::vec3 T = glm::normalize(U - N * glm::dot(N, U));
    CHECK(Near(glm::dot(glm::cross(N, T), V), -3.07, 0.005));
    // @question: det
    CHECK(Near(det, -0.0078, 0.00005));
    // @question: the dimple's normal at d = (0.2, 0): m.x
    CHECK(Near3(DimpleNormal(glm::vec2(0.7f / 24.f, 0.5f / 12.f)), -0.287, 0.0, 0.958));
    // @question: d = (0.38, 0): flat, m.z 1
    CHECK(DimpleNormal(glm::vec2(0.88f / 24.f, 0.5f / 12.f)) == glm::vec3(0.f, 0.f, 1.f));
    // @question: d at uv (0.52, 0.3): d.y
    const glm::vec2 d = glm::fract(glm::vec2(0.52f, 0.3f) * glm::vec2(24.f, 12.f)) - 0.5f;
    CHECK(Near(d.x, -0.02, 0.0006) && Near(d.y, 0.1, 0.0006));
    // every vertex row of a slice: v grows from the top pole down, so dP/dv points down everywhere above the equator
    CHECK(c1.uv.y > c0.uv.y && c1.position.y < c0.position.y);
}

// ================================================================ Step 18
TRACE(step18)
{
    VkDeviceSize stride = 32u, base = 32u;                                          // this GPU's, as in Step 13
    uint32_t kMissRecords = 1u;                                                     // the sky's record only
    VkDeviceSize raygenSize = RayTracing::AlignUp(stride, base);                    // 32
    VkDeviceSize missAt = raygenSize;                                               // 32
    VkDeviceSize hitAt = RayTracing::AlignUp(missAt + kMissRecords * stride, base); // 64
    VkDeviceSize bytes = hitAt + stride;                                            // 96: the log line
    CHECK(raygenSize == 32u && missAt == 32u && hitAt == 64u && bytes == 96u);
}

// ================================================================ Step 19
TRACE(step19)
{
    glm::vec3 kSkyLight{0.20f, 0.24f, 0.30f}, kSunLight{1.00f, 0.94f, 0.82f};    // the README's light
    glm::vec3 grass{0.13f, 0.34f, 0.07f};                                        // kGrass[1], the stripe the shadow falls on
    glm::vec3 shade = grass * (kSkyLight + kSunLight * 0.7035f * 0.f);           // sunSeen 0: stored 45, 81, 40
    CHECK(Byte(Encode(shade.r)) == 45 && Byte(Encode(shade.g)) == 81 && Byte(Encode(shade.b)) == 40);
    glm::vec3 lit = grass * (kSkyLight + kSunLight * 0.7035f * 1.f);             // sunSeen 1: stored 96, 150, 70
    CHECK(Byte(Encode(lit.r)) == 96 && Byte(Encode(lit.g)) == 150 && Byte(Encode(lit.b)) == 70);
    VkDeviceSize hitAt = RayTracing::AlignUp(32u + 2u * 32u, 32u);               // 96: two miss records from 32
    CHECK(hitAt == 96u && hitAt + 32u == 128u);
}
TRACE(byhand_step19)
{
    const glm::vec3 sky{0.20f, 0.24f, 0.30f}, sun{1.00f, 0.94f, 0.82f}, grass0{0.09f, 0.26f, 0.05f};
    const glm::vec3 lit = grass0 * (sky + sun * 0.7035f), dark = grass0 * sky;
    // the green in the sun, kGrass[0]: 81, 133, 59; in shadow (run b16): 36, 71, 33
    CHECK(Byte(Encode(lit.r)) == 81 && Byte(Encode(lit.g)) == 133 && Byte(Encode(lit.b)) == 59);
    CHECK(Byte(Encode(dark.r)) == 36 && Byte(Encode(dark.g)) == 71 && Byte(Encode(dark.b)) == 33);
    // the sun's height is kSunDirection.y; its direction is of length 1 to three places
    CHECK(Near(glm::length(kSun), 1.0, 0.0001));
}
