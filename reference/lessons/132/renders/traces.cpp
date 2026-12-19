// Lesson 132's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 132 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Common::MakeSphere,
// Common::Orthographic, RayTracing::OffsetRayOrigin, PlanHitRecords, RecordFor, PlanSbt, Rasterizer::DepthBias) and
// glm, and work the apps' arithmetic as the READMEs and the answer give it: the clear colours, the one mesh, the
// camera and the shading, triangle 80 of the right moon (its corners, flat normal, offset and Hanika's shift), its
// depth slope and bias, App B's hit records, table, the flat's normal and offset, and Schlick's share at two pixels.
// What the apps do with each mistake is measured by renders/appvariants.py, not here: the byhand_ traces check the
// arithmetic of the By-hand answers and the @question numbers.
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <Common/Vertices.hpp>
#include <Rasterizer/Rasterization.hpp>
#include <RayTracing/HitRecordPlan.hpp>
#include <RayTracing/ShaderBindingTable.hpp>
#include <RayTracing/ShadowRays.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <bit>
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
static int32_t Steps(float from, float to) { return std::bit_cast<int32_t>(to) - std::bit_cast<int32_t>(from); }
static double Degrees(double radians) { return radians * 180.0 / 3.14159265358979; }

// camera.rgen's direction for pixel (x, y) of a 512 by 256 launch.
static glm::vec3 CameraRay(int x, int y)
{
    const glm::vec3 kForward = glm::normalize(glm::vec3(0.f, -0.12f, -1.f));
    const glm::vec2 q = (glm::vec2(float(x), float(y)) + 0.5f) / glm::vec2(512.f, 256.f) * 2.f - 1.f;
    const glm::vec3 right = glm::normalize(glm::cross(kForward, glm::vec3(0.f, 1.f, 0.f)));
    const glm::vec3 up = glm::cross(right, kForward);
    return glm::normalize(kForward + (q.x * 2.f * right - q.y * up) * 0.36397023f);
}

// ================================================================ Step 5
TRACE(byhand_step5)
{
    const double step = std::ldexp(1.0, 11 - 23);          // a float's steps at 3,000 (2^11 <= 3000 < 2^12)
    CHECK(3000.0 >= 2048.0 && 3000.0 < 4096.0 && Near(step, 0.000244, 0.0000005));
    CHECK(std::nextafter(3000.f, 4000.f) - 3000.f == float(step));
    CHECK(Near(step / 2.0, 0.000122, 0.0000005));
    const double sinA = 0.000122 / 0.001;                  // tmin clears h only when sin(a) is above 0.122
    CHECK(Near(sinA, 0.122, 1e-9) && Near(Degrees(std::asin(sinA)), 7.0, 0.05));
    CHECK(Near(1.6 / std::tan(std::asin(sinA)), 13.0, 0.1));   // the camera 1.6 above the flat: about 13 away
}

// ================================================================ Step 9
TRACE(step9)
{
    VkClearColorValue kDusk{{0.07f, 0.08f, 0.13f, 1.f}};    // the sky behind the moons: bytes 18, 20, 33
    CHECK(Byte(kDusk.float32[0]) == 18 && Byte(kDusk.float32[1]) == 20 && Byte(kDusk.float32[2]) == 33 && kDusk.float32[3] == 1.f);
    VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
    CHECK(all.baseMipLevel == 0u && all.levelCount == 1u && all.baseArrayLayer == 0u && all.layerCount == 1u);
}

// ================================================================ Step 10
TRACE(step10)
{
    glm::vec3 kSun = glm::normalize(glm::vec3{1.f, 0.35f, 0.3f});   // (0.908, 0.318, 0.272): towards the sun
    CHECK(Near3(kSun, 0.908, 0.318, 0.272));
    Common::Mesh moon = Common::MakeSphere(1.f, 16u, 8u);            // 153 vertices, 672 indices: 224 triangles
    CHECK(moon.vertices.size() == 153u && moon.indices.size() == 672u && moon.indices.size() / 3u == 224u);
    CHECK(moon.vertices.size() == 17u * 9u);
    Common::Mesh pebble = Common::MakeSphere(0.22f, 32u, 16u);       // 561 vertices, 2880 indices: 960 triangles
    CHECK(pebble.vertices.size() == 561u && pebble.indices.size() == 2880u && pebble.indices.size() / 3u == 960u);
    glm::vec3 at = glm::normalize(glm::vec3{0.55f, 0.25f, 0.8f}) + 0.25f * kSun;  // (0.776, 0.329, 0.866): the pebble's centre
    CHECK(Near3(at, 0.776, 0.329, 0.866));
    uint32_t first = static_cast<uint32_t>(moon.vertices.size());   // 153: the pebble's vertex 0 in the one list
    CHECK(first == 153u);
    uint32_t corner = first + pebble.indices[0];                     // 154: the pebble's first index, 1, counted on
    CHECK(pebble.indices[0] == 1u && corner == 154u);
    CHECK(sizeof(Common::Vertex3D) == 32u && 224u + 960u == 1184u);
    CHECK(Near(glm::length(glm::normalize(glm::vec3{0.55f, 0.25f, 0.8f})), 1.0, 1e-6));   // a place on the moon, 1 from its centre
}

TRACE(byhand_step10)
{
    // The pebble as MakeSphere(0.22, 16, 8): 224 + 224 = 448 triangles, not 1,184.
    const Common::Mesh small = Common::MakeSphere(0.22f, 16u, 8u);
    CHECK(224u + small.indices.size() / 3u == 448u);
    // glm::value_ptr gives the move in floats 12 to 14, column by column.
    const glm::mat4 move = glm::translate(glm::mat4(1.f), glm::vec3{1.3f, 0.f, 0.f});
    CHECK(glm::value_ptr(move)[12] == 1.3f && glm::value_ptr(move)[13] == 0.f);
}

// ================================================================ Step 11
TRACE(step11)
{
    glm::vec3 kSun = glm::normalize(glm::vec3{1.f, 0.35f, 0.3f});    //~
    glm::mat4 vp = Common::Orthographic(-1.4f * 2.f, 1.4f * 2.f, -1.4f, 1.4f, 1.f, 20.f)
                 * Common::LookAt({0.f, 1.5f, 9.f}, {0.f, 0.f, 0.f});   // a box 5.6 wide and 2.8 tall, from (0, 1.5, 9)
    CHECK(Near(2.8 * 2.0, 5.6, 1e-9) && 512.f / 256.f == 2.f);
    glm::vec4 centre = vp * glm::vec4{1.3f, 0.f, 0.f, 1.f};             // (0.464, 0, 0.428): the right moon's centre
    CHECK(Near3(glm::vec3(centre), 0.464, 0.0, 0.428) && Near(centre.w, 1.0, 1e-6));
    float column = (centre.x + 1.f) * 0.5f * 512.f;                     // 374.9: the pixel column it lands in
    CHECK(Near(column, 374.9, 0.05));
    glm::vec3 ns{0.f, 0.f, 1.f};                                         // a smooth normal facing the camera
    float lit = std::max(glm::dot(ns, kSun), 0.f);                       // 0.272
    CHECK(Near(lit, 0.272, 0.0005));
    glm::vec3 colour = glm::vec3{0.85f, 0.8f, 0.75f} * (lit + 0.04f);    // (0.266, 0.250, 0.234): bytes 68, 64, 60
    CHECK(Near3(colour, 0.266, 0.250, 0.234));
    CHECK(Byte(colour.r) == 68 && Byte(colour.g) == 64 && Byte(colour.b) == 60);
    CHECK(sizeof(glm::vec4) + sizeof(uint32_t) == 20u);   // Draw: 16 + 4 bytes
}

TRACE(byhand_step11)
{
    const glm::vec3 kSun = glm::normalize(glm::vec3{1.f, 0.35f, 0.3f});
    const glm::mat4 vp = Common::Orthographic(-2.8f, 2.8f, -1.4f, 1.4f, 1.f, 20.f) * Common::LookAt({0.f, 1.5f, 9.f}, {0.f, 0.f, 0.f});
    const glm::vec4 left = vp * glm::vec4{-1.3f, 0.f, 0.f, 1.f};
    CHECK(Near(left.x, -0.464, 0.0005) && Near((left.x + 1.f) * 0.5f * 512.f, 137.1, 0.05));
    // A fragment facing away: lit 0, the ambient alone, bytes (9, 8, 8).
    const glm::vec3 away = glm::vec3{0.85f, 0.8f, 0.75f} * (std::max(glm::dot(-kSun, kSun), 0.f) + 0.04f);
    CHECK(Byte(away.r) == 9 && Byte(away.g) == 8 && Byte(away.b) == 8);
    // Triangle 80's three normals blended at its centre: length 0.968; lit 0.440 unnormalised, 0.455 normalised.
    const Common::Mesh moon = Common::MakeSphere(1.f, 16u, 8u);
    const glm::vec3 blend = (moon.vertices[51].normal + moon.vertices[68].normal + moon.vertices[52].normal) / 3.f;
    CHECK(Near(glm::length(blend), 0.968, 0.0005));
    CHECK(Near(glm::dot(blend, kSun), 0.440, 0.0005) && Near(glm::dot(glm::normalize(blend), kSun), 0.455, 0.0005));
}

// ================================================================ Step 12
TRACE(step12)
{
    Common::Mesh moon = Common::MakeSphere(1.f, 16u, 8u);
    uint32_t t = 80u;                                                      // gl_PrimitiveID
    CHECK(16u + 32u + 32u == t);   // ring 0 has 16 triangles, rings 1 and 2 32 each: 80 is ring 3's first
    uint32_t i0 = moon.indices[3 * t], i1 = moon.indices[3 * t + 1], i2 = moon.indices[3 * t + 2];  // 51, 68, 52
    CHECK(i0 == 51u && i1 == 68u && i2 == 52u);
    glm::vec3 place{1.3f, 0.f, 0.f};                                       // the right moon's Draw
    glm::vec3 A = moon.vertices[i0].position + place;                      // (1.3, 0.383, 0.924)
    CHECK(Near3(A, 1.3, 0.383, 0.924));
    glm::vec3 B = moon.vertices[i1].position + place;                      // (1.3, 0, 1)
    CHECK(Near3(B, 1.3, 0.0, 1.0));
    glm::vec3 C = moon.vertices[i2].position + place;                      // (1.654, 0.383, 0.854)
    CHECK(Near3(C, 1.654, 0.383, 0.854));
    glm::vec3 face = glm::cross(B - A, C - A);                             // (0.027, 0.027, 0.135): outwards already
    CHECK(Near3(face, 0.027, 0.027, 0.135, 0.0006));
    CHECK(glm::dot(face, glm::normalize(moon.vertices[i0].normal + moon.vertices[i1].normal + moon.vertices[i2].normal)) > 0.f);
    glm::vec3 ng = glm::normalize(face);                                   // (0.191, 0.191, 0.963)
    CHECK(Near3(ng, 0.191, 0.191, 0.963));
    glm::vec3 p = (A + B + C) / 3.f;                                       // (1.418, 0.255, 0.926): the triangle's centre
    CHECK(Near3(p, 1.418, 0.255, 0.926));
    RayTracing::Vec3 start = RayTracing::OffsetRayOrigin({p.x, p.y, p.z}, {ng.x, ng.y, ng.z});  // x, y, z 49, 49, 246 steps out
    CHECK(Steps(p.x, start[0]) == 49 && Steps(p.y, start[1]) == 49 && Steps(p.z, start[2]) == 246);
    CHECK(start[0] > p.x && start[1] > p.y && start[2] > p.z);
}

TRACE(byhand_step12)
{
    const Common::Mesh moon = Common::MakeSphere(1.f, 16u, 8u);
    CHECK(moon.indices[3u * 80u + 2u] == 52u && 8u * moon.indices[3u * 80u + 2u] == 416u);   // question 1
    const glm::vec3 A = moon.vertices[51].position, B = moon.vertices[68].position, C = moon.vertices[52].position;
    const glm::vec3 face = glm::cross(B - A, C - A);
    CHECK(Near(glm::length(face), 0.1406, 0.0001) && Near(glm::normalize(face).z, 0.963, 0.0005));   // question 2
    CHECK(Near(256.f * glm::normalize(face).z, 246.4, 0.05) && int(256.f * glm::normalize(face).z) == 246);   // question 3
    // Every triangle of MakeSphere is wound so that its cross product points outwards: the moon's 224, the pebble's 960.
    for (const Common::Mesh& m : {moon, Common::MakeSphere(0.22f, 32u, 16u)})
    {
        uint32_t outwards = 0u;
        for (std::size_t k = 0; k < m.indices.size(); k += 3)
        {
            const Common::Vertex3D& a = m.vertices[m.indices[k]];
            const Common::Vertex3D& b = m.vertices[m.indices[k + 1]];
            const Common::Vertex3D& c = m.vertices[m.indices[k + 2]];
            if (glm::dot(glm::cross(b.position - a.position, c.position - a.position), a.normal + b.normal + c.normal) > 0.f)
                ++outwards;
        }
        CHECK(outwards == m.indices.size() / 3u && (outwards == 224u || outwards == 960u));
    }
}

// ================================================================ Step 13
TRACE(step13)
{
    Common::Mesh moon = Common::MakeSphere(1.f, 16u, 8u);                  //~
    uint32_t i0 = 51u, i1 = 68u, i2 = 52u;                                 //~
    glm::vec3 place{1.3f, 0.f, 0.f};                                       //~
    glm::vec3 A = moon.vertices[i0].position + place, B = moon.vertices[i1].position + place;  //~
    glm::vec3 C = moon.vertices[i2].position + place;                      //~
    glm::vec3 face = glm::cross(B - A, C - A), p = (A + B + C) / 3.f;      //~
    glm::vec3 nA = moon.vertices[i0].normal;                            // (0, 0.383, 0.924): the round sphere's normal at A
    CHECK(Near3(nA, 0.0, 0.383, 0.924));
    glm::vec3 nB = moon.vertices[i1].normal, nC = moon.vertices[i2].normal;  //~
    float wA = glm::dot(glm::cross(C - B, p - B), face) / glm::dot(face, face);  // 0.333: p is the centre
    CHECK(Near(wA, 0.333, 0.0005));
    float wB = glm::dot(glm::cross(A - C, p - C), face) / glm::dot(face, face);  // 0.333
    CHECK(Near(wB, 0.333, 0.0005));
    float wC = 1.f - wA - wB;                                            // 0.333
    CHECK(Near(wC, 0.333, 0.0005));
    glm::vec3 tA = p - A;                                                // dot(tA, nA) is -0.047: below A's plane
    CHECK(Near(glm::dot(tA, nA), -0.047, 0.0005));
    tA -= std::min(glm::dot(tA, nA), 0.f) * nA;                          // lifted onto it
    CHECK(Near(glm::dot(tA, nA), 0.0, 1e-6));
    glm::vec3 tB = p - B, tC = p - C;                                    //~
    tB -= std::min(glm::dot(tB, nB), 0.f) * nB;                          //~
    tC -= std::min(glm::dot(tC, nC), 0.f) * nC;                          //~
    glm::vec3 shifted = wA * (A + tA) + wB * (B + tB) + wC * (C + tC);   // 1.029 from the moon's centre; p is 0.968 from it
    CHECK(Near(glm::length(shifted - place), 1.029, 0.0005) && Near(glm::length(p - place), 0.968, 0.0005));
    CHECK(Near(glm::length(p - place), 0.9675, 0.00005) && Near(glm::length(shifted - place), 1.0292, 0.00005));
    CHECK(Near(1.0 - glm::length(p - place), 0.032, 0.0005) && Near(glm::length(shifted - place) - 1.0, 0.029, 0.0005));
}

TRACE(byhand_step13)
{
    const Common::Mesh moon = Common::MakeSphere(1.f, 16u, 8u);
    const glm::vec3 place{1.3f, 0.f, 0.f};
    const glm::vec3 A = moon.vertices[51].position + place, B = moon.vertices[68].position + place, C = moon.vertices[52].position + place;
    const glm::vec3 nA = moon.vertices[51].normal, nB = moon.vertices[68].normal, nC = moon.vertices[52].normal;
    const glm::vec3 face = glm::cross(B - A, C - A), p = (A + B + C) / 3.f;
    CHECK(Near(glm::dot(glm::cross(C - B, p - B), face) / glm::dot(face, face), 0.333, 0.0005));   // question 1
    CHECK(Near3(B, 1.3, 0.0, 1.0) && Near3(nB, 0.0, 0.0, 1.0));
    CHECK(Near(glm::dot(p - B, nB), -0.074, 0.0005) && Near(p.z - 1.0, -0.074, 0.0005));   // question 2
    // question 3: max for min: every dot product is below 0, so nothing is lifted and the start is p.
    const float wA = 1.f / 3.f, wB = 1.f / 3.f, wC = 1.f - wA - wB;
    glm::vec3 tA = p - A, tB = p - B, tC = p - C;
    CHECK(glm::dot(tA, nA) < 0.f && glm::dot(tB, nB) < 0.f && glm::dot(tC, nC) < 0.f);
    const glm::vec3 lA = tA - std::max(glm::dot(tA, nA), 0.f) * nA, lB = tB - std::max(glm::dot(tB, nB), 0.f) * nB,
                    lC = tC - std::max(glm::dot(tC, nC), 0.f) * nC;
    const glm::vec3 withMax = wA * (A + lA) + wB * (B + lB) + wC * (C + lC);
    CHECK(Near(glm::length(withMax - place), 0.968, 0.0005) && glm::length(withMax - p) < 1e-5f);
    // a08: p plus each weight times what its lift added is the same point (the weights add up to 1).
    tA -= std::min(glm::dot(tA, nA), 0.f) * nA;
    tB -= std::min(glm::dot(tB, nB), 0.f) * nB;
    tC -= std::min(glm::dot(tC, nC), 0.f) * nC;
    const glm::vec3 shifted = wA * (A + tA) + wB * (B + tB) + wC * (C + tC);
    const glm::vec3 other = p + (wA * (tA - (p - A)) + wB * (tB - (p - B)) + wC * (tC - (p - C)));
    CHECK(glm::length(shifted - other) < 1e-5f);
}

// ================================================================ Step 14
TRACE(step14)
{
    const Common::Mesh moon = Common::MakeSphere(1.f, 16u, 8u);            //~
    const glm::mat4 vp = Common::Orthographic(-2.8f, 2.8f, -1.4f, 1.4f, 1.f, 20.f) * Common::LookAt({0.f, 1.5f, 9.f}, {0.f, 0.f, 0.f});  //~
    glm::vec3 s[3];                                                           //~
    for (int k = 0; k < 3; ++k) { const glm::vec4 c = vp * glm::vec4(moon.vertices[moon.indices[240 + k]].position + glm::vec3(1.3f, 0.f, 0.f), 1.f); s[k] = {(c.x + 1.f) * 256.f, (c.y + 1.f) * 128.f, c.z}; }  //~
    const float den = (s[1].x - s[0].x) * (s[2].y - s[0].y) - (s[2].x - s[0].x) * (s[1].y - s[0].y);  //~
    Rasterizer::DepthSlope slope{((s[1].z - s[0].z) * (s[2].y - s[0].y) - (s[2].z - s[0].z) * (s[1].y - s[0].y)) / den, ((s[1].x - s[0].x) * (s[2].z - s[0].z) - (s[2].x - s[0].x) * (s[1].z - s[0].z)) / den};  //~
    const float m = Rasterizer::MaxDepthSlope(slope);                       //~
    CHECK(Near(m, 0.000114, 0.0000005));
    CHECK(Near(std::max({s[0].z, s[1].z, s[2].z}), 0.38, 0.0005));
    uint32_t seamIndices = 224u * 3u;                                     // 672: the moon's own triangles, first in the list
    CHECK(seamIndices == 672u && moon.indices.size() == 672u);
    float r = Rasterizer::MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, 0.38f);  // 2.98e-8: 2^-25 at depth 0.38
    CHECK(r == std::ldexp(1.f, -25) && Near(r, 2.98e-8, 0.005e-8));
    float bias = Rasterizer::DepthBias(m, r, -1.f, -1.f, 0.f);            // -0.000114: towards the eye, all of it the slope's
    CHECK(Near(bias, -0.000114, 0.0000005) && Near(bias, -m - r, 1e-10));
}

TRACE(byhand_step14)
{
    // The constant factor alone: r, a 3,800th of the slope's part.
    const float r = Rasterizer::MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, 0.38f);
    CHECK(Rasterizer::DepthBias(0.000114f, r, -1.f, 0.f, 0.f) == -r);
    CHECK(Near(0.000114 / r, 3800.0, 50.0));
}

// ================================================================ Step 15
TRACE(step15)
{
    VkClearColorValue kDusk{{0.16f, 0.26f, 0.52f, 1.f}};    // the sky high up: bytes 41, 66, 133
    CHECK(Byte(kDusk.float32[0]) == 41 && Byte(kDusk.float32[1]) == 66 && Byte(kDusk.float32[2]) == 133);
}

// ================================================================ Step 16
TRACE(step16)
{
    RayTracing::InstanceHitRequest flatRequest{1u, RayTracing::kUniqueBlock};  // the flat: 1 geometry, its own block
    CHECK(flatRequest.geometryCount == 1u && flatRequest.shareKey == RayTracing::kUniqueBlock);
    RayTracing::InstanceHitRequest cairnRequest{2u, 1u};                    // a cairn: 2 geometries, share key 1
    CHECK(cairnRequest.geometryCount == 2u && cairnRequest.shareKey == 1u);
    RayTracing::HitRecordPlan plan = RayTracing::PlanHitRecords({flatRequest, cairnRequest, cairnRequest}, 2u);  // offsets 0, 2, 2; 6 records
    CHECK((plan.instanceOffsets == std::vector<uint32_t>{0u, 2u, 2u}) && plan.recordCount == 6u);
    std::vector<RayTracing::InstanceHitRequest> requests{flatRequest, cairnRequest, cairnRequest};  //~
    CHECK(RayTracing::PlanHitRecords({flatRequest, cairnRequest, cairnRequest, cairnRequest, cairnRequest, cairnRequest}, 2u).recordCount == 6u);
    uint32_t cap = RayTracing::RecordFor(plan, 1u, 1u, 0u);                // 4: offset 2, plus geometry 1 × 2, plus ray type 0
    CHECK(cap == 4u && cap == 2u + 1u * 2u + 0u);
    glm::mat4 flat = glm::translate(glm::mat4(1.f), {0.f, 3000.f, 0.f})
                   * glm::rotate(glm::mat4(1.f), glm::radians(-2.f), glm::vec3{1.f, 0.f, 0.f});  // the flat's own space
    glm::vec4 foot = flat * glm::vec4{-2.2f, 0.f, -7.f, 1.f};              // (-2.2, 2999.756, -6.996): cairn 1 on the flat
    CHECK(Near3(glm::vec3(foot), -2.2, 2999.756, -6.996, 0.0008));
    CHECK(RayTracing::RecordFor(plan, 0u, 0u, 0u) == 0u && RayTracing::ValidateHitPlan(plan, requests).empty());
}

TRACE(byhand_step16)
{
    std::vector<RayTracing::InstanceHitRequest> requests{{1u, RayTracing::kUniqueBlock}};
    for (int k = 0; k < 5; ++k)
        requests.push_back({2u, 1u});
    const RayTracing::HitRecordPlan plan = RayTracing::PlanHitRecords(requests, 2u);
    CHECK(RayTracing::RecordFor(plan, 3u, 0u, 1u) == 3u);                    // cairn 3's stone, a shadow ray
    // sbtRecordStride 1: the cap's colour ray reads 2 + 1 x 1 + 0 = 3, the stone's shadow record.
    CHECK(RayTracing::HitRecordIndex(plan.instanceOffsets[1], 1u, 1u, 0u) == 3u && RayTracing::RecordFor(plan, 1u, 0u, 1u) == 3u);
    // A block for each cairn: 2 + 5 x 4 = 22 records.
    std::vector<RayTracing::InstanceHitRequest> own{{1u, RayTracing::kUniqueBlock}};
    for (int k = 0; k < 5; ++k)
        own.push_back({2u, RayTracing::kUniqueBlock});
    CHECK(RayTracing::PlanHitRecords(own, 2u).recordCount == 22u);
}

// ================================================================ Step 17
TRACE(step17)
{
    RayTracing::SbtLimits limits{32u, 16u, 32u, 16384u};                 // handle 32, its alignment 16, base 32, stride at most 16384
    CHECK(limits.handleSize == 32u && limits.handleAlignment == 16u && limits.baseAlignment == 32u && limits.maxStride == 16384u);
    RayTracing::SbtLayout layout = RayTracing::PlanSbt(limits, 2u, 6u, 0u, 32u);  // records of 64: hit at 192; 576 bytes
    CHECK(layout.raygen.offset == 0u && layout.raygen.size == 64u && layout.miss.offset == 64u && layout.miss.stride == 64u);
    CHECK(layout.hit.offset == 192u && layout.hit.stride == 64u && layout.hit.size == 384u && layout.totalSize == 576u);
    VkDeviceSize capData = layout.hit.offset + 4u * layout.hit.stride + limits.handleSize;  // 480: the cap's material
    CHECK(capData == 480u);
    CHECK(sizeof(glm::vec4) * 2u == 32u);
}

TRACE(byhand_step17)
{
    const RayTracing::SbtLimits limits{32u, 16u, 32u, 16384u};
    const RayTracing::SbtLayout layout = RayTracing::PlanSbt(limits, 2u, 6u, 0u, 32u);
    CHECK(layout.hit.offset + 2u * layout.hit.stride + limits.handleSize == 352u);   // the stone's colour, record 2
}

// ================================================================ Step 18
TRACE(step18)
{
    std::vector<RayTracing::InstanceHitRequest> requests{{1u, RayTracing::kUniqueBlock}};  //~
    for (int k = 0; k < 5; ++k) requests.push_back({2u, 1u});                              //~
    RayTracing::HitRecordPlan plan = RayTracing::PlanHitRecords(requests, 2u);              //~
    glm::mat4 flat = glm::translate(glm::mat4(1.f), {0.f, 3000.f, 0.f}) * glm::rotate(glm::mat4(1.f), glm::radians(-2.f), glm::vec3{1.f, 0.f, 0.f});  //~
    glm::vec4 foot = flat * glm::vec4{-2.2f, 0.f, -7.f, 1.f};                               //~
    glm::vec3 n = glm::mat3(flat) * glm::vec3{0.f, 1.f, 0.f};                  // (0, 0.9994, -0.0349): the flat's normal
    CHECK(Near3(n, 0.0, 0.9994, -0.0349, 0.00006));
    RayTracing::Vec3 start = RayTracing::OffsetRayOrigin({foot.x, foot.y, foot.z}, {n.x, n.y, n.z});  // y 255 steps up
    CHECK(Steps(foot.y, start[1]) == 255 && start[0] == foot.x && Steps(foot.z, start[2]) == 8 && start[2] < foot.z);
    float lift = start[1] - foot.y;                                             // 0.0623: 255 steps of 2^-12
    CHECK(Near(lift, 0.0623, 0.00005) && lift == 255.f * std::ldexp(1.f, -12));
    uint32_t shadow = RayTracing::RecordFor(plan, 1u, 0u, 1u);                  // 3: the stone's shadow record
    CHECK(shadow == 3u);
}

TRACE(byhand_step18)
{
    const float ny = std::cos(glm::radians(-2.f));
    CHECK(Near(256.f * ny, 255.8, 0.05) && int(256.f * ny) == 255);              // question 1
    CHECK(Near(255.0 * 0.000244, 0.0623, 0.0001) && Near(255.0 * std::ldexp(1.0, -12), 0.0623, 0.0001));   // question 2
    std::vector<RayTracing::InstanceHitRequest> requests{{1u, RayTracing::kUniqueBlock}};
    for (int k = 0; k < 5; ++k)
        requests.push_back({2u, 1u});
    CHECK(RayTracing::RecordFor(RayTracing::PlanHitRecords(requests, 2u), 4u, 1u, 1u) == 5u);   // question 3
}

// ================================================================ Step 19
TRACE(step19)
{
    glm::mat4 flat = glm::translate(glm::mat4(1.f), {0.f, 3000.f, 0.f}) * glm::rotate(glm::mat4(1.f), glm::radians(-2.f), glm::vec3{1.f, 0.f, 0.f});  //~
    glm::vec3 n = glm::mat3(flat) * glm::vec3{0.f, 1.f, 0.f};       //~
    glm::vec3 nearRay = CameraRay(200, 240), farRay = CameraRay(420, 110);  //~
    CHECK(glm::dot(glm::vec3(0.f, 3000.f, 0.f) - glm::vec3(0.f, 3001.6f, 0.f), n) / glm::dot(nearRay, n) > 0.f);
    CHECK(glm::dot(glm::vec3(0.f, 3000.f, 0.f) - glm::vec3(0.f, 3001.6f, 0.f), n) / glm::dot(farRay, n) > 0.f);
    float cosNear = std::max(glm::dot(n, -nearRay), 0.f);        // 0.380: 22 degrees above the flat
    CHECK(Near(cosNear, 0.380, 0.0005) && Near(Degrees(std::asin(cosNear)), 22.0, 0.5));
    float cosFar = std::max(glm::dot(n, -farRay), 0.f);          // 0.032: 1.8 degrees, grazing
    CHECK(Near(cosFar, 0.032, 0.0005) && Near(Degrees(std::asin(cosFar)), 1.8, 0.05));
    float fNear = 0.04f + 0.96f * std::pow(1.f - cosNear, 5.f);  // 0.128: mostly the salt's own colour
    CHECK(Near(fNear, 0.128, 0.0005));
    float fFar = 0.04f + 0.96f * std::pow(1.f - cosFar, 5.f);    // 0.858: mostly the sky
    CHECK(Near(fFar, 0.858, 0.0005));
}

TRACE(byhand_step19)
{
    CHECK(Near(0.04 + 0.96 * std::pow(0.5, 5.0), 0.07, 1e-9));                     // question 1
    const glm::vec3 n{0.f, std::cos(glm::radians(-2.f)), std::sin(glm::radians(-2.f))};
    const float wrong = std::max(glm::dot(n, CameraRay(200, 240)), 0.f);           // the ray's own direction
    CHECK(wrong == 0.f && 0.04f + 0.96f * std::pow(1.f - wrong, 5.f) == 1.f);      // question 2
    const float fNear = 0.04f + 0.96f * std::pow(1.f - std::max(glm::dot(n, -CameraRay(200, 240)), 0.f), 5.f);
    CHECK(Near(1.0 - fNear, 0.872, 0.0005));                                       // question 3
}
