// Lesson 115's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 115 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Common::Perspective,
// Common::LookAt, Common::MakeSphere, Common::MakePlane, RayTracing::ValidateTriangles, DescribeTriangles, MakeInstance,
// AlignUp, Pipelines::DispatchFor) and work the apps' and the shaders' arithmetic as the READMEs and the answer give it.
// What the apps do with each mistake is measured by renders/appvariants.py and more.py, not here: the byhand_ traces
// check the arithmetic of the By-hand answers and the @question numbers. The sizes the page quotes from a build
// (239608, 2112, 412704, 208, 712 bytes) are the reference apps' own log lines (renders/appvariants.out).
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <Pipelines/Compute.hpp>
#include <RayTracing/AccelerationInputs.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static bool Near3(glm::vec3 v, float x, float y, float z, float tol)
{
    return Near(v.x, x, tol) && Near(v.y, y, tol) && Near(v.z, z, tol);
}
static long Byte(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded

// The apps' public structs, as Steps 13 and 19 ask for them (Apps/115a and 115b's answer headers).
struct Chain
{
    struct Camera
    {
        glm::mat4 clipToWorld;
        uint32_t  links;
    };
};
struct Planet
{
    struct Light
    {
        glm::vec3 position;
        float     unused;
    };
};

// ---- App A's README: the link's mesh, copied (Apps/115a/README.md) ----
constexpr float    kMajor  = 0.5f;
constexpr float    kMinor  = 0.1f;
constexpr uint32_t kAround = 48u;
constexpr uint32_t kTube   = 24u;
static std::vector<glm::vec3> TorusVertices()
{
    std::vector<glm::vec3> points;
    for (uint32_t i = 0u; i < kAround; ++i)
        for (uint32_t j = 0u; j < kTube; ++j)
        {
            const float u = 2.f * Common::kPi * static_cast<float>(i) / static_cast<float>(kAround);
            const float v = 2.f * Common::kPi * static_cast<float>(j) / static_cast<float>(kTube);
            const float fromAxis = kMajor + kMinor * std::cos(v);
            points.push_back({fromAxis * std::cos(u), fromAxis * std::sin(u), kMinor * std::sin(v)});
        }
    return points;
}
static std::vector<uint32_t> TorusIndices()
{
    std::vector<uint32_t> indices;
    for (uint32_t i = 0u; i < kAround; ++i)
        for (uint32_t j = 0u; j < kTube; ++j)
        {
            const uint32_t i1 = (i + 1u) % kAround, j1 = (j + 1u) % kTube;
            const uint32_t a = i * kTube + j, b = i1 * kTube + j, c = i1 * kTube + j1, d = i * kTube + j1;
            for (uint32_t k : {a, b, c, a, c, d}) indices.push_back(k);
        }
    return indices;
}

// The colour wheel of chain.comp: the custom index over the number of links.
static glm::vec3 Wheel(float index, float links)
{
    return 0.5f + 0.5f * glm::cos(6.2831853f * (index / links + glm::vec3(0.f, 1.f / 3.f, 2.f / 3.f)));
}

TRACE(step8)
{
    VkClearColorValue sky{{0.035f, 0.045f, 0.085f, 1.f}};   // the README's sky, each channel from 0 to 1
    long red = std::lround(sky.float32[0] * 255.f);         // 9: the byte the capture holds; green 11, blue 22
    CHECK(red == 9 && Byte(sky.float32[1]) == 11 && Byte(sky.float32[2]) == 22);   // expected.spec: rgb 9 11 22
}

TRACE(step9)
{
    glm::mat4 worldToClip = Common::Perspective(glm::radians(45.f), 1.f, 3.5f, 7.5f)
                            * Common::LookAt(glm::vec3{0.f, 2.6f, 4.6f}, glm::vec3{0.f});
    glm::mat4 clipToWorld = glm::inverse(worldToClip);               // what the app pushes (Step 13)
    glm::vec4 nearPoint = clipToWorld * glm::vec4(0.f, 0.f, 0.f, 1.f);   // the middle at depth 0: its w is 0.286
    CHECK(Near(nearPoint.w, 0.2857, 0.0005));
    glm::vec3 origin = glm::vec3(nearPoint) / nearPoint.w;                // (0, 0.878, 1.553): 3.5 from the eye
    CHECK(Near3(origin, 0.f, 0.878f, 1.553f, 0.0005f));
    CHECK(Near(glm::length(origin - glm::vec3{0.f, 2.6f, 4.6f}), 3.5, 0.0005));
    glm::vec4 farPoint = clipToWorld * glm::vec4(0.f, 0.f, 1.f, 1.f);    // the middle at depth 1
    float reach = glm::length(glm::vec3(farPoint) / farPoint.w - origin); // 4: from the near plane to the far plane
    CHECK(Near(reach, 4.0, 0.0005));
    CHECK(Near(glm::length(glm::vec3(farPoint) / farPoint.w - glm::vec3{0.f, 2.6f, 4.6f}), 7.5, 0.0005));
    float turn = 3.f / 12.f;                                          // link 3 of 12
    glm::vec3 base = 0.5f + 0.5f * glm::cos(6.2831853f * (turn + glm::vec3(0.f, 1.f / 3.f, 2.f / 3.f)));   // purple
    CHECK(Near3(base, 0.5f, 0.067f, 0.933f, 0.0005f));
}

TRACE(byhand_step9)
{
    // @question 0.998: pixel 511's clip x, 512 wide; pixel 0's is -0.998.
    CHECK(Near((511.f + 0.5f) / 512.f * 2.f - 1.f, 0.998, 0.0005));
    CHECK(Near((0.f + 0.5f) / 512.f * 2.f - 1.f, -0.998, 0.0005));
    // @question 238: link 9's green byte; its red 127, its blue 17.
    glm::vec3 nine = Wheel(9.f, 12.f);
    CHECK(Byte(nine.y) == 238 && Byte(nine.z) == 17);
    CHECK(Near(std::cos(6.2831853 * (0.75 + 1.0 / 3.0)), 0.866, 0.0005));   // "390 degrees, whose cosine is 0.866"
    // @question 0: custom index 6 of 12, red byte; link 0's red is 255.
    CHECK(Byte(Wheel(6.f, 12.f).x) == 0 && Byte(Wheel(0.f, 12.f).x) == 255);
    // expected.spec's colours: link 3 purple, link 2 magenta, link 1 pink, link 9 yellow-green (before light and fade).
    CHECK(Byte(Wheel(2.f, 12.f).x) == 191 && Byte(Wheel(2.f, 12.f).y) == 0 && Byte(Wheel(2.f, 12.f).z) == 191);
}

TRACE(step10)
{
    std::vector<glm::vec3> points = TorusVertices();             // 1152: 48 rings of 24 points
    CHECK(points.size() == 1152u);
    std::vector<uint32_t> indices = TorusIndices();              // 6912: 2 triangles for each of 1152 quads
    CHECK(indices.size() == 6912u && indices.size() / 3u == 2304u);
    size_t vertexBytes = points.size() * sizeof(glm::vec3);      // 13824: 12 bytes a point, nothing between
    CHECK(vertexBytes == 13824u && sizeof(glm::vec3) == 12u);
}

TRACE(step11)
{
    RayTracing::TriangleMeshDesc mesh{0x10000u, 1152u, sizeof(glm::vec3)};   // the points: address, count, stride 12
    CHECK(mesh.vertexAddress == 0x10000u && mesh.vertexCount == 1152u && mesh.vertexStride == 12u);
    mesh.indexAddress = 0x20000u;
    mesh.indexCount = 6912u;
    std::vector<std::string> problems = RayTracing::ValidateTriangles(mesh);   // empty: nothing to refuse
    CHECK(problems.empty());
    RayTracing::BlasGeometry link = RayTracing::DescribeTriangles(mesh);       // link.range.primitiveCount: 2304
    CHECK(link.range.primitiveCount == 2304u);
    VkDeviceSize alignment = 128u;                                  // a scratch alignment some GPU asks for
    VkDeviceAddress scratch = 0x30008u;                             // where a scratch buffer happens to start
    VkDeviceAddress used = RayTracing::AlignUp(scratch, alignment); // 0x30080: 120 bytes in, within the 128 added
    CHECK(used == 0x30080u && used - scratch == 120u && used - scratch < alignment);
}

TRACE(step12)
{
    float ringRadius = 0.7f / (2.f * std::sin(Common::kPi / 12.f));   // 1.352: twelve links, 0.7 apart
    CHECK(Near(ringRadius, 1.352, 0.0005));
    float around = 2.f * Common::kPi * 3.f / 12.f;                      // link 3: a quarter turn round the chain
    CHECK(Near(around, Common::kPi / 2.f, 1e-6));
    glm::vec3 centre{ringRadius * std::cos(around), 0.f, ringRadius * std::sin(around)};   // (0, 0, 1.352)
    CHECK(Near3(centre, 0.f, 0.f, 1.352f, 0.0005f));
    glm::mat4 place = glm::translate(glm::mat4(1.f), centre)
                      * glm::rotate(glm::mat4(1.f), Common::kPi / 2.f - around, glm::vec3{0.f, 1.f, 0.f});   // a turn of 0
    RayTracing::AsInstanceDesc link3;
    CHECK(place[0][0] == 1.f && place[2][2] == 1.f && place[0][2] == 0.f);   // no turn left in the matrix
    std::copy_n(glm::value_ptr(place), 16, link3.transform.begin());   // column by column: floats 12 to 14 the move
    CHECK(link3.transform[12] == centre.x && link3.transform[13] == 0.f && link3.transform[14] == centre.z);
    link3.customIndex = 3u;
    link3.blas = 0x40000u;                                              // the bottom level's address, made up here
    std::optional<VkAccelerationStructureInstanceKHR> record = RayTracing::MakeInstance(link3);   // row 2 ends in 1.352
    CHECK(record.has_value() && Near(record->transform.matrix[2][3], 1.352, 0.0005));
    CHECK(record->instanceCustomIndex == 3u && record->mask == 0xFFu && record->accelerationStructureReference == 0x40000u);
    VkDeviceAddress records = RayTracing::AlignUp(0x50008u, 16u);      // 0x50010: 8 bytes into the records' buffer
    CHECK(records == 0x50010u && records - 0x50008u == 8u);
}

TRACE(byhand_step12)
{
    // --links 6: the radius 0.7. --links 16: 1.794 (the near plane cuts the chain open, Step 22).
    CHECK(Near(0.7f / (2.f * std::sin(Common::kPi / 6.f)), 0.7, 0.0005));
    CHECK(Near(0.7f / (2.f * std::sin(Common::kPi / 16.f)), 1.794, 0.0005));
    // The rounding adds at most 15 bytes: from a 16-aligned address it adds 0, one past it 15.
    CHECK(RayTracing::AlignUp(0x50000u, 16u) == 0x50000u && RayTracing::AlignUp(0x50001u, 16u) - 0x50001u == 15u);
    // Link 0: an even link, laid flat, then turned by a quarter turn about y, then moved to (1.352, 0, 0).
    const float     r = 0.7f / (2.f * std::sin(Common::kPi / 12.f));
    const glm::mat4 flat = glm::translate(glm::mat4(1.f), glm::vec3{r, 0.f, 0.f}) *
                           glm::rotate(glm::mat4(1.f), Common::kPi / 2.f, glm::vec3{0.f, 1.f, 0.f}) *
                           glm::rotate(glm::mat4(1.f), Common::kPi / 2.f, glm::vec3{1.f, 0.f, 0.f});
    // its own z axis (the torus's axis) ends up along the world's y: the link lies in the chain's plane.
    const glm::vec3 axis = glm::vec3(flat * glm::vec4(0.f, 0.f, 1.f, 0.f));
    CHECK(Near3(axis, 0.f, 1.f, 0.f, 0.0005f) || Near3(axis, 0.f, -1.f, 0.f, 0.0005f));
}

TRACE(step13)
{
    glm::vec3 eye{4.6f * std::sin(0.f), 2.6f, 4.6f * std::cos(0.f)};     // --eye_angle 0: (0, 2.6, 4.6)
    CHECK(Near3(eye, 0.f, 2.6f, 4.6f, 1e-6f));
    glm::mat4 worldToClip = Common::Perspective(glm::radians(45.f), 512.f / 512.f, 3.5f, 7.5f)
                            * Common::LookAt(eye, glm::vec3{0.f});         // projection times view
    glm::vec4 middle = worldToClip * glm::vec4(0.f, 0.f, 0.f, 1.f);      // the chain's middle: depth 0.633, once over w
    CHECK(Near(middle.z / middle.w, 0.633, 0.0005) && Near(middle.x, 0.0, 1e-5) && Near(middle.y / middle.w, 0.0, 1e-5));
    CHECK(Near(std::abs((worldToClip * glm::vec4(1.f, 0.f, 0.f, 1.f)).x / (worldToClip * glm::vec4(1.f, 0.f, 0.f, 1.f)).w), 0.457, 0.0005));   // aspect 1: x scaled as y
    uint32_t pushBytes = sizeof(Chain::Camera);                          // 68: a mat4, 64 bytes, then a uint32_t
    CHECK(pushBytes == 68u && sizeof(glm::mat4) == 64u);
    Pipelines::DispatchSize groups = Pipelines::DispatchFor({512u, 512u, 1u}, {8u, 8u, 1u});   // 64 x 64 x 1: exact
    CHECK(groups.x == 64u && groups.y == 64u && groups.z == 1u && groups.x * 8u == 512u);
}

TRACE(step14)
{
    glm::vec3 hit{0.6f, 0.f, 0.f};                                          // a hit in the link's own space: the outer rim
    glm::vec3 onRing = 0.5f * glm::normalize(glm::vec3(hit.x, hit.y, 0.f)); // (0.5, 0, 0): the circle's nearest point
    CHECK(Near3(onRing, 0.5f, 0.f, 0.f, 1e-6f));
    glm::vec3 normal = glm::normalize(hit - onRing);                        // (1, 0, 0): straight out of the tube
    CHECK(Near3(normal, 1.f, 0.f, 0.f, 1e-6f));
    glm::vec3 light = glm::normalize(glm::vec3(0.3f, 0.9f, 0.5f));          // (0.280, 0.839, 0.466)
    CHECK(Near3(light, 0.280f, 0.839f, 0.466f, 0.0005f));
    float lit = 0.2f + 0.8f * std::max(glm::dot(glm::vec3(0.f, 1.f, 0.f), light), 0.f);   // 0.871 for a normal straight up
    CHECK(Near(lit, 0.871, 0.0005));
    glm::vec3 litPurple = glm::vec3(0.5f, 0.067f, 0.933f) * lit;            // (0.436, 0.058, 0.813): link 3's colour, lit so
    CHECK(Near3(litPurple, 0.436f, 0.058f, 0.813f, 0.0005f));
    float fade = 0.85f * 0.071f;                                            // 0.060: the near check is 0.071 of the way
    CHECK(Near(fade, 0.060, 0.0005));
}

TRACE(byhand_step14)
{
    // @question -1: the normal at (0, 0.45, 0) points to the middle.
    const glm::vec3 hit{0.f, 0.45f, 0.f};
    const glm::vec3 onRing = 0.5f * glm::normalize(glm::vec3(hit.x, hit.y, 0.f));
    const glm::vec3 n = glm::normalize(hit - onRing);
    CHECK(Near3(n, 0.f, -1.f, 0.f, 1e-6f) && Near3(hit - onRing, 0.f, -0.05f, 0.f, 1e-6f));
    // @question 0.2: a normal facing away from the light.
    const glm::vec3 light = glm::normalize(glm::vec3(0.3f, 0.9f, 0.5f));
    CHECK(Near(0.2f + 0.8f * std::max(glm::dot(n, light), 0.f), 0.2, 1e-6));
    // @question 0.597: the far check's fade.
    CHECK(Near(0.85 * 0.702, 0.597, 0.0005));
    // more.out's a-depth: 179 / 255 and 18 / 255.
    CHECK(Near(179.0 / 255.0, 0.702, 0.0005) && Near(18.0 / 255.0, 0.071, 0.0005));
}

TRACE(step15)
{
    VkClearColorValue horizon{{0.56f, 0.68f, 0.86f, 1.f}};   // the README's sky at the horizon
    long red = std::lround(horizon.float32[0] * 255.f);       // 143; green 173, blue 219: the check at the right edge
    CHECK(red == 143 && Byte(horizon.float32[1]) == 173 && Byte(horizon.float32[2]) == 219);
}

TRACE(step16)
{
    glm::vec3 eye{0.f, 1.6f, 5.4f}, lookAt{0.f, 0.2f, 0.f};
    glm::vec3 forward = glm::normalize(lookAt - eye);                                  // (0, -0.251, -0.968)
    CHECK(Near3(forward, 0.f, -0.251f, -0.968f, 0.0005f));
    glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.f, 1.f, 0.f)));   // (1, 0, 0)
    CHECK(Near3(right, 1.f, 0.f, 0.f, 1e-6f));
    glm::vec3 up = glm::cross(right, forward);                                         // (0, 0.968, -0.251)
    CHECK(Near3(up, 0.f, 0.968f, -0.251f, 0.0005f));
    glm::vec2 screen = (glm::vec2(498.f, 123.f) + 0.5f) / glm::vec2(500.f, 300.f) * 2.f - 1.f;   // (0.994, -0.177)
    CHECK(Near(screen.x, 0.994, 0.0005) && Near(screen.y, -0.177, 0.0005));
    glm::vec3 direction = glm::normalize(forward + screen.x * (500.f / 300.f) * 0.4f * right
                                         - screen.y * 0.4f * up);                     // (0.551, -0.152, -0.820)
    CHECK(Near3(direction, 0.551f, -0.152f, -0.820f, 0.0006f));
    float zenith = glm::clamp(direction.y * 2.5f + 0.25f, 0.f, 1.f);                   // 0: all horizon, rgb(143, 173, 219)
    CHECK(zenith == 0.f);
}

TRACE(byhand_step16)
{
    // @question 0.563: pixel (250, 0); its direction's y 0.1254.
    const glm::vec3 eye{0.f, 1.6f, 5.4f}, lookAt{0.f, 0.2f, 0.f};
    const glm::vec3 forward = glm::normalize(lookAt - eye);
    const glm::vec3 right   = glm::normalize(glm::cross(forward, glm::vec3(0.f, 1.f, 0.f)));
    const glm::vec3 up      = glm::cross(right, forward);
    const glm::vec2 s = (glm::vec2(250.f, 0.f) + 0.5f) / glm::vec2(500.f, 300.f) * 2.f - 1.f;
    const glm::vec3 d = glm::normalize(forward + s.x * (500.f / 300.f) * 0.4f * right - s.y * 0.4f * up);
    CHECK(Near(d.y, 0.1254, 0.00005));
    CHECK(Near(glm::clamp(d.y * 2.5f + 0.25f, 0.f, 1.f), 0.563, 0.001));
    // @question 1: 0x01 & 0x03, and the lamp's 0x01 & 0x01.
    CHECK((0x01u & 0x03u) == 0x01u && (0x01u & 0x01u) == 0x01u);
    // b-no-aspect: 500 / 300 is 5 thirds.
    CHECK(Near(500.0 / 300.0, 5.0 / 3.0, 1e-12));
}

TRACE(step17)
{
    Common::Mesh sphere = Common::MakeSphere(1.f, 64u, 32u);   // radius 1 around the origin, 64 slices, 32 stacks
    size_t triangles = sphere.indices.size() / 3;             // 3968: 64 x 32 x 2, less 64 at each pole
    CHECK(triangles == 3968u && triangles == 64u * 32u * 2u - 2u * 64u);
    uint32_t stride = sizeof(Common::Vertex3D);               // 32: a position, a normal, a uv
    CHECK(stride == 32u);
    Common::Mesh plane = Common::MakePlane(1.f, 1u);          // a square of side 1 in the xz plane: 4 vertices, 6 indices
    CHECK(plane.vertices.size() == 4u && plane.indices.size() == 6u && plane.vertices[0].position.y == 0.f);
    CHECK(plane.vertices[0].position.x == -0.5f && plane.vertices[3].position.z == 0.5f);
}

TRACE(step18)
{
    uint8_t eyeRays = 0x01u, shadowRays = 0x02u;            // the shader's two cull masks (Steps 16 and 21)
    uint8_t lamp = 0x01u, planet = 0x03u;                   // two of the four masks
    bool lampSeen = (eyeRays & lamp) != 0;                  // true: the eye's rays may hit the lamp
    CHECK(lampSeen);
    bool lampInTheWay = (shadowRays & lamp) != 0;           // false: rays towards the lamp pass through it
    CHECK(!lampInTheWay);
    bool planetInTheWay = (shadowRays & planet) != 0;       // true: the planet casts a shadow
    CHECK(planetInTheWay);
    RayTracing::AsInstanceDesc tooLarge;
    tooLarge.customIndex = 1u << 24;                            // 16777216: one bit past the 24-bit field
    CHECK(tooLarge.customIndex == 16777216u);
    tooLarge.blas = 0x40000u;
    bool refused = !RayTracing::MakeInstance(tooLarge).has_value();   // true: MakeInstance refuses it
    CHECK(refused);
    glm::vec3 lampAt{2.6f * std::cos(glm::radians(35.f)), 1.9f, 2.6f * std::sin(glm::radians(35.f))};   // (2.130, 1.9, 1.491)
    CHECK(Near3(lampAt, 2.130f, 1.9f, 1.491f, 0.0005f));
}

TRACE(byhand_step18)
{
    // The description's mask is 0xFF when not set; the lamp with 0xFF or 0x03 shares bit 0x02 with the rays towards it.
    RayTracing::AsInstanceDesc plain;
    CHECK(plain.mask == 0xFFu && (0xFFu & 0x02u) != 0u && (0x03u & 0x02u) != 0u);
    // The lamp's mask 0x02: the eye's rays skip it. Every mask 0x01: the rays towards the lamp hit nothing.
    CHECK((0x02u & 0x01u) == 0u && (0x01u & 0x02u) == 0u);
    // The largest custom index that fits: 2^24 - 1 is accepted.
    RayTracing::AsInstanceDesc fits;
    fits.customIndex = (1u << 24) - 1u;
    fits.blas        = 0x40000u;
    CHECK(RayTracing::MakeInstance(fits).has_value());
}

TRACE(step19)
{
    Pipelines::DispatchSize groups = Pipelines::DispatchFor({500u, 300u, 1u}, {8u, 8u, 1u});   // 63 x 38 x 1
    CHECK(groups.x == 63u && groups.y == 38u && groups.z == 1u);
    uint32_t across = groups.x * 8u;                        // 504: four invocations past column 499
    CHECK(across == 504u && across - 500u == 4u);
    uint32_t lightBytes = sizeof(Planet::Light);            // 16: a glm::vec3, then one unused float
    CHECK(lightBytes == 16u && sizeof(glm::vec3) == 12u);
}

TRACE(byhand_step19)
{
    // 504 by 304 invocations for 500 by 300 pixels: 3216 return at once. Rounded down: 62 groups stop at column 495.
    const Pipelines::DispatchSize g = Pipelines::DispatchFor({500u, 300u, 1u}, {8u, 8u, 1u});
    CHECK(g.x * 8u * g.y * 8u == 153216u && g.x * 8u * g.y * 8u - 500u * 300u == 3216u);
    CHECK(500u / 8u == 62u && 62u * 8u - 1u == 495u && 300u / 8u == 37u && 37u * 8u - 1u == 295u);
    // Groups for 16 by 16: half as many each way.
    const Pipelines::DispatchSize h = Pipelines::DispatchFor({500u, 300u, 1u}, {16u, 16u, 1u});
    CHECK(h.x == 32u && h.y == 19u);
}

TRACE(step20)
{
    glm::vec3 p{0.f, 0.f, 1.f};                                        // a sphere's own +z: its equator, facing out
    int longitude = int(std::floor(std::atan2(p.x, p.z) / 6.2831853f * 12.f + 6.f));   // 6
    CHECK(longitude == 6);
    int latitude = int(std::floor(std::acos(p.y) / 3.1415927f * 6.f));                  // 3: half way down
    CHECK(latitude == 3);
    bool first = ((longitude + latitude) & 1) == 0;                     // false: 9 is odd, the second colour
    CHECK(!first && longitude + latitude == 9);
    glm::ivec2 floorSquare{int(std::floor(-0.5f)), int(std::floor(2.3f))};   // (-1, 2): the floor at x -0.5, z 2.3
    CHECK(floorSquare.x == -1 && floorSquare.y == 2);
    glm::vec3 litSquare = glm::vec3(0.82f, 0.82f, 0.78f) * (0.18f + 0.82f * 1.f);   // facing 1: a light square keeps its colour
    CHECK(Near3(litSquare, 0.82f, 0.82f, 0.78f, 0.0005f));
}

TRACE(byhand_step20)
{
    // @question 12: p = (1, 0, 0): 9 and 3.
    const glm::vec3 p{1.f, 0.f, 0.f};
    const int lon = int(std::floor(std::atan2(p.x, p.z) / 6.2831853f * 12.f + 6.f));
    const int lat = int(std::floor(std::acos(p.y) / 3.1415927f * 6.f));
    CHECK(lon == 9 && lat == 3 && lon + lat == 12 && ((lon + lat) & 1) == 0);
    // @question 1: (-1 + 2) & 1.
    CHECK(((-1 + 2) & 1) == 1);
    // @question 0.18: facing 0.
    CHECK(Near(0.18f + 0.82f * 0.f, 0.18, 1e-6));
    // The lamp's check: 255, 242.25, 178.5.
    CHECK(Near(1.00 * 255.0, 255.0, 1e-9) && Near(0.95 * 255.0, 242.25, 1e-9) && Near(0.70 * 255.0, 178.5, 1e-9));
}

TRACE(step21)
{
    glm::vec3 lightSquare{0.82f, 0.82f, 0.78f};                 // a light square of the floor, kFirst[0]
    glm::vec3 shadowed = lightSquare * 0.18f;                   // (0.148, 0.148, 0.140): bytes 38, 38, 36
    CHECK(Near3(shadowed, 0.148f, 0.148f, 0.140f, 0.0005f));
    CHECK(Byte(shadowed.x) == 38 && Byte(shadowed.y) == 38 && Byte(shadowed.z) == 36);   // expected.spec: 38 38 36
}

TRACE(byhand_step21)
{
    // @question 36: 0.78 x 0.18 x 255 = 35.8.
    CHECK(Near(0.78 * 0.18 * 255.0, 35.8, 0.05) && Byte(0.78f * 0.18f) == 36);
}
