// Lesson 85's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 85 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Colour, the Common shapes and
// matrices, Lesson 82's ValidateIndirectDraw, Lesson 41's BindlessIndexAllocator, Lesson 55's DispatchFor), and work
// the shaders' arithmetic as the answers' shaders and the READMEs give it (MakeBelt, MakeForest, MakeTree and
// MakeLandMesh copied from Apps/85a and 85b's README.md; Plane as the answers' Belt.cpp and Forest.cpp write it). What
// the apps do with each mistake is measured by renders/appvariants.py, not here: the byhand_ traces check the
// arithmetic of the page's tables, By-hand answers and @question numbers.
#include <Commands/IndirectCommands.hpp>
#include <Common/Colour.hpp>
#include <Common/CpuRandom.hpp>
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <Common/Vertices.hpp>
#include <Descriptors/BindlessIndex.hpp>
#include <Pipelines/Compute.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

using namespace FRG::Commands;
using namespace FRG::Common;
using namespace FRG::Descriptors;
using namespace FRG::Pipelines;

static bool Near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }
static long Stored(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte

// The structures of the READMEs (Belt::Rock, Belt::Shape, Forest::Tree), 32, 16 and 32 bytes.
struct Rock { glm::vec3 centre; float radius; glm::vec3 colour; uint32_t shape; };
struct Shape { uint32_t indexCount; uint32_t firstIndex; int32_t vertexOffset; uint32_t unused; };
struct Tree { glm::vec3 foot; float height; float spread; uint32_t species; std::array<uint32_t, 2> unused; };
static_assert(sizeof(Rock) == 32 && sizeof(Shape) == 16 && sizeof(Tree) == 32);
constexpr uint32_t kRocks = 512u, kTrees = 512u;
constexpr float kHalf = 150.f;
const glm::vec3 kEye{0.f, 14.f, 70.f};   // App B's eye (MakeForest's clearing is round it)

// Apps/85a/README.md, "The scene (given)": MakeBelt, as it is.
static std::vector<Rock> MakeBelt(uint32_t seed)
{
    constexpr std::array<uint32_t, 4> tints{0x9A8F80u, 0x7B746Du, 0xB09A7Eu, 0x66757Fu};
    std::vector<Rock> rocks;
    rocks.push_back({{4.79f, 3.076f, 21.048f}, 0.14f, Colour::FromHex(0xC46A4Au).AsVec3(), 0u});
    rocks.push_back({{4.623f, 3.279f, 20.43f}, 0.22f, Colour::FromHex(0x5F8FB0u).AsVec3(), 1u});
    rocks.push_back({{-46.002f, 13.64f, -12.518f}, 0.6f, Colour::FromHex(0xE8E8E8u).AsVec3(), 2u});
    CpuRandom random(seed);
    while (rocks.size() < kRocks)
    {
        const float    angle  = random.Range(0.f, 2.f * kPi);
        const float    ring   = random.Range(13.f, 21.f);
        const float    y      = random.Range(-0.7f, 0.7f);
        const float    radius = random.Range(0.12f, 0.5f);
        const uint32_t shape  = random.Below(3u);
        const uint32_t tint   = tints[random.Below(4u)];
        rocks.push_back({{ring * std::cos(angle), y, ring * std::sin(angle)}, radius, Colour::FromHex(tint).AsVec3(), shape});
    }
    rocks.push_back({{0.f, 0.f, 0.f}, 7.f, Colour::FromHex(0xD9A066u).AsVec3(), 3u});
    return rocks;
}

// Apps/85b/README.md, "The scene (given)": MakeForest, MakeTree and MakeLandMesh, as they are.
static std::vector<Tree> MakeForest(uint32_t seed)
{
    std::vector<Tree> trees;
    CpuRandom random(seed);
    while (trees.size() < kTrees)
    {
        const float    x       = random.Range(-kHalf, kHalf);
        const float    z       = random.Range(-kHalf, kHalf);
        const float    height  = random.Range(7.f, 15.f);
        const float    spread  = random.Range(0.6f, 1.1f);
        const uint32_t species = random.Below(3u);
        if (x * x + (z - kEye.z) * (z - kEye.z) < 12.f * 12.f)
            continue;
        trees.push_back({{x, 0.f, z}, height, spread, species, {0u, 0u}});
    }
    trees.push_back({{0.f, 0.f, 0.f}, 1.f, 1.f, 0u, {0u, 0u}});
    return trees;
}
static Mesh MakeTree()
{
    Mesh tree = MakeCube(1.f);
    for (Vertex3D& v : tree.vertices)
        v = {{v.position.x * 0.07f, (v.position.y + 0.5f) * 0.3f, v.position.z * 0.07f}, v.normal, {0.f, v.position.y + 0.5f}};
    const glm::vec3 top{0.f, 1.f, 0.f};
    for (int side = 0; side < 6; ++side)
    {
        const float a = static_cast<float>(side) * kPi / 3.f, b = a + kPi / 3.f;
        const glm::vec3 first{0.3f * std::cos(b), 0.22f, 0.3f * std::sin(b)};
        const glm::vec3 second{0.3f * std::cos(a), 0.22f, 0.3f * std::sin(a)};
        const glm::vec3 normal = glm::normalize(glm::cross(second - first, top - first));
        for (const glm::vec3& corner : {first, second, top})
        {
            tree.indices.push_back(static_cast<uint32_t>(tree.vertices.size()));
            tree.vertices.push_back({corner, normal, {1.f, corner.y > 0.5f ? 1.f : 0.f}});
        }
    }
    return tree;
}
static Mesh MakeLandMesh()
{
    Mesh land;
    const auto triangle = [&](std::array<glm::vec3, 3> corners, float what, std::array<float, 3> up) {
        const glm::vec3 normal = what == 2.f ? glm::vec3(0.f, 1.f, 0.f) : glm::vec3(0.f, 0.f, 1.f);
        for (size_t k = 0; k < 3u; ++k)
        {
            land.indices.push_back(static_cast<uint32_t>(land.vertices.size()));
            land.vertices.push_back({corners[k], normal, {what, up[k]}});
        }
    };
    triangle({{{-600.f, 0.f, 600.f}, {600.f, 0.f, 600.f}, {600.f, 0.f, -600.f}}}, 2.f, {0.f, 0.f, 1.f});
    triangle({{{-600.f, 0.f, 600.f}, {600.f, 0.f, -600.f}, {-600.f, 0.f, -600.f}}}, 2.f, {0.f, 1.f, 1.f});
    CpuRandom random(7u);
    std::vector<glm::vec4> peaks;
    for (int k = 0; k < 12; ++k)
    {
        const float x      = -330.f + 60.f * static_cast<float>(k) + random.Range(-20.f, 20.f);
        const float height = random.Range(60.f, 130.f);
        const float half   = random.Range(60.f, 110.f);
        peaks.push_back({x, height, half, -330.f - random.Range(0.f, 60.f)});
    }
    for (const glm::vec4& p : peaks)
        triangle({{{p.x - 0.35f * p.z, 0.65f * p.y, p.w + 0.03f}, {p.x + 0.35f * p.z, 0.65f * p.y, p.w + 0.03f},
                   {p.x, p.y, p.w + 0.03f}}}, 4.f, {0.f, 0.f, 1.f});
    for (const glm::vec4& p : peaks)
        triangle({{{p.x - p.z, 0.f, p.w}, {p.x + p.z, 0.f, p.w}, {p.x, p.y, p.w}}}, 3.f, {0.f, 0.f, 1.f});
    return land;
}

// The answers' Plane (Belt.cpp, Forest.cpp): a row scaled so that its normal has length 1.
static glm::vec4 Plane(const glm::vec4& row) { return row / glm::length(glm::vec3(row)); }
static float Inside(const glm::vec4& plane, const glm::vec3& p) { return glm::dot(glm::vec3(plane), p) + plane.w; }

// The two cameras (the answers' MakeRocks and MakeTrees), and their planes as each app's culling has them.
static glm::mat4 CameraA()
{
    return Perspective(glm::radians(50.f), 512.f / 480.f, 2.f, 48.f) * LookAt({6.f, 3.f, 22.f}, {-9.f, -1.5f, 2.f});
}
static glm::mat4 CameraB() { return Perspective(glm::radians(50.f), 1.f, 500.f, 0.1f) * LookAt(kEye, {0.f, 9.f, 10.f}); }
static std::vector<glm::vec4> PlanesA(bool scaled = true, bool nearToo = false, bool farToo = true)
{
    const glm::mat4 r = glm::transpose(CameraA());
    std::vector<glm::vec4> raw{r[3] + r[0], r[3] - r[0], r[3] + r[1], r[3] - r[1]};
    if (farToo) raw.push_back(r[3] - r[2]);
    if (nearToo) raw.push_back(r[2]);
    if (scaled) for (glm::vec4& p : raw) p = Plane(p);
    return raw;
}
static std::vector<glm::vec4> PlanesB()
{
    const glm::mat4 r = glm::transpose(CameraB());
    return {Plane(r[3] + r[0]), Plane(r[3] - r[0]), Plane(r[3] + r[1]), Plane(r[3] - r[1]), Plane(r[2]), Plane(r[3] - r[2])};
}
// cull.comp's test: kept unless, for some plane, the sum is below minus the radius.
static bool Kept(const std::vector<glm::vec4>& planes, const glm::vec3& centre, float radius)
{
    for (const glm::vec4& p : planes)
        if (Inside(p, centre) < -radius) return false;
    return true;
}
static uint32_t KeptRocks(const std::vector<glm::vec4>& planes, float radiusTimes = 1.f)
{
    const std::vector<Rock> belt = MakeBelt(85u);
    uint32_t n = 0;
    for (uint32_t r = 0; r < kRocks; ++r) n += Kept(planes, belt[r].centre, radiusTimes * belt[r].radius) ? 1u : 0u;
    return n;
}
static glm::vec3 TreeCentre(const Tree& t) { return t.foot + glm::vec3(0.f, 0.5f * t.height, 0.f); }

// ---- Step 9: App A's clear colour
TRACE(step9)
{
    Colour space = Colour::FromHex(0x05070D);         // space: r 0.020, g 0.027, b 0.051: each byte over 255
    CHECK(Near(space.r, 0.020f, 0.0005f) && Near(space.g, 0.027f, 0.0005f) && Near(space.b, 0.051f, 0.0005f));
    VkClearColorValue clear = space.AsClearColor();   // clear.float32: 0.020, 0.027, 0.051, 1: stored as 5, 7, 13
    CHECK(clear.float32[0] == space.r && clear.float32[1] == space.g && clear.float32[2] == space.b && clear.float32[3] == 1.f);
    CHECK(Stored(clear.float32[0]) == 5 && Stored(clear.float32[1]) == 7 && Stored(clear.float32[2]) == 13);
}

// ---- Step 10: the pool
TRACE(step10)
{
    Mesh boulder = MakeSphere(1.f, 8u, 5u);         // 54 vertices, 192 indices: shape 0
    CHECK(boulder.vertices.size() == 54 && boulder.indices.size() == 192);
    Mesh block = MakeCube(2.f / std::sqrt(3.f));    // 24 vertices, 36 indices: shape 1, after the boulder
    CHECK(block.vertices.size() == 24 && block.indices.size() == 36);
    Shape blockShape{36u, 192u, 54, 0u};            // 36 indices from the pool's index 192, each plus 54
    CHECK(blockShape.indexCount == block.indices.size() && blockShape.firstIndex == boulder.indices.size()
          && blockShape.vertexOffset == static_cast<int32_t>(boulder.vertices.size()));
    float aspect = 512.f / 480.f;                   // 1.067: the scene's viewport, not the 512 by 512 target
    CHECK(Near(aspect, 1.067f, 0.0005f));
}
// The table of the four shapes, as the answer's MakePool counts them; and the planet's draw.
TRACE(byhand_step10)
{
    const std::array<Mesh, 4> meshes{MakeSphere(1.f, 8u, 5u), MakeCube(2.f / std::sqrt(3.f)), MakeSphere(1.f, 4u, 2u),
                                     MakeSphere(1.f, 48u, 24u)};
    std::array<Shape, 4> shapes{};
    uint32_t indices = 0, vertices = 0;
    for (size_t k = 0; k < 4; ++k)
    {
        shapes[k] = {static_cast<uint32_t>(meshes[k].indices.size()), indices, static_cast<int32_t>(vertices), 0u};
        indices += static_cast<uint32_t>(meshes[k].indices.size());
        vertices += static_cast<uint32_t>(meshes[k].vertices.size());
    }
    CHECK(shapes[0].indexCount == 192 && shapes[0].firstIndex == 0 && shapes[0].vertexOffset == 0);
    CHECK(shapes[1].indexCount == 36 && shapes[1].firstIndex == 192 && shapes[1].vertexOffset == 54);
    CHECK(shapes[2].indexCount == 24 && shapes[2].firstIndex == 228 && shapes[2].vertexOffset == 78);
    CHECK(shapes[3].indexCount == 6624 && shapes[3].firstIndex == 252 && shapes[3].vertexOffset == 93);
    CHECK(MakeBelt(85u).size() == 513 && MakeBelt(85u)[512].shape == 3u);   // object 512, the planet
    CHECK(KeptRocks([] {   // run a23's 224: the planes of a projection with the target's aspect, 1
              const glm::mat4 r = glm::transpose(Perspective(glm::radians(50.f), 1.f, 2.f, 48.f)
                                                 * LookAt({6.f, 3.f, 22.f}, {-9.f, -1.5f, 2.f}));
              return std::vector<glm::vec4>{Plane(r[3] + r[0]), Plane(r[3] - r[0]), Plane(r[3] + r[1]),
                                            Plane(r[3] - r[1]), Plane(r[3] - r[2])};
          }()) == 224u);
}

// ---- Step 11: rocks 0 and 1 in clip coordinates
TRACE(step11)
{
    const glm::mat4 viewProjection = CameraA();   //~
    glm::vec4 clip0 = viewProjection * glm::vec4(4.79f, 3.076f, 21.048f, 1.f);   // rock 0: z -0.573, w 1.451: z below 0
    CHECK(Near(clip0.z, -0.573f, 0.0005f) && Near(clip0.w, 1.451f, 0.0005f));
    glm::vec4 clip1 = viewProjection * glm::vec4(4.623f, 3.279f, 20.43f, 1.f);   // rock 1: z 0.000, w 2.000: on the near plane
    CHECK(Near(clip1.z, 0.f, 0.0005f) && Near(clip1.w, 2.f, 0.0005f));
    float depth0 = std::clamp(clip0.z / clip0.w, 0.f, 1.f);                       // 0: rock 0's depth, once clamped
    CHECK(depth0 == 0.f);
}
// "its radius, 0.14, is less than its distance from that plane": the whole of rock 0 is nearer than the near plane.
TRACE(byhand_step11)
{
    const glm::mat4 r = glm::transpose(CameraA());
    const Rock rock0 = MakeBelt(85u)[0];
    CHECK(Inside(Plane(r[2]), rock0.centre) < -rock0.radius);   // outside the near plane by more than its radius
    CHECK(Near(Inside(Plane(r[2]), MakeBelt(85u)[1].centre), 0.f, 0.001f));   // rock 1's centre on it
}

// ---- Step 12: one rock against the bottom plane, and the questions
TRACE(step12)
{
    const glm::mat4 viewProjection = CameraA();   //~
    glm::mat4 rows = glm::transpose(viewProjection);                      // rows[k] is row k of the camera's matrix
    CHECK(rows[3] == glm::vec4(viewProjection[0][3], viewProjection[1][3], viewProjection[2][3], viewProjection[3][3]));
    glm::vec4 bottom = Plane(rows[3] - rows[1]);                          // (-0.346, 0.817, -0.461, 9.770): xyz of length 1
    CHECK(Near(bottom.x, -0.346f, 0.0005f) && Near(bottom.y, 0.817f, 0.0005f) && Near(bottom.z, -0.461f, 0.0005f)
          && Near(bottom.w, 9.770f, 0.0005f) && Near(glm::length(glm::vec3(bottom)), 1.f, 1e-5f));
    Rock rock = MakeBelt(85u)[400];                                       // centre (4.428, 0.253, 18.540), radius 0.462
    CHECK(Near(rock.centre.x, 4.428f, 0.0005f) && Near(rock.centre.y, 0.253f, 0.0005f)
          && Near(rock.centre.z, 18.540f, 0.0005f) && Near(rock.radius, 0.462f, 0.0005f) && rock.shape == 0u);
    float inside = glm::dot(glm::vec3(bottom), rock.centre) + bottom.w;   // -0.105: the centre is 0.105 below the picture
    CHECK(Near(inside, -0.105f, 0.0005f));
    bool culled = inside < -rock.radius;                                  // false: part of the rock is in the picture
    CHECK(!culled && Kept(PlanesA(), rock.centre, rock.radius) && !Kept(PlanesA(), rock.centre, 0.f));
    VkDrawIndexedIndirectCommand command{192u, 1u, 0u, 0, 400u};          // what it writes at its slot: a boulder, rock 400
    CHECK(command.indexCount == 192u && command.firstIndex == 0u && command.vertexOffset == 0 && command.firstInstance == 400u);
}
TRACE(byhand_step12)
{
    // "The same test over all 512 rocks keeps 236", and the counts the By-hand answers give for each wrong test.
    CHECK(KeptRocks(PlanesA()) == 236u);
    CHECK(KeptRocks(PlanesA(), 0.f) == 229u);                        // the centre alone (run a01)
    CHECK(KeptRocks(PlanesA(), 2.f) == 249u);                        // twice the radius (run a03)
    CHECK(KeptRocks(PlanesA(true, true)) == 235u);                   // the near plane too (run a20)
    CHECK(KeptRocks(PlanesA(false)) == 234u);                        // not scaled (run a04)
    CHECK(KeptRocks(PlanesA(true, false, false)) == 237u);           // no far plane (run a14)
    // The questions: 8 groups; rock 224's 0.039; rock 2's 7.4; the last command's byte, 4700.
    const DispatchSize groups = DispatchFor({512u, 1u, 1u}, {64u, 1u, 1u});
    CHECK(groups.x == 8u && groups.y == 1u && groups.z == 1u);
    const std::vector<glm::vec4> planes = PlanesA();
    const Rock r224 = MakeBelt(85u)[224], r2 = MakeBelt(85u)[2];
    CHECK(Near(Inside(planes[1], r224.centre), -0.158f, 0.0005f) && Near(r224.radius, 0.197f, 0.0005f));
    CHECK(Near(Inside(planes[1], r224.centre) + r224.radius, 0.039f, 0.001f) && !Kept(planes, r224.centre, 0.f));
    CHECK(Near(Inside(planes[4], r2.centre), -8.000f, 0.0005f) && Near(r2.radius, 0.6f, 1e-6f));
    CHECK(Near(-Inside(planes[4], r2.centre) - r2.radius, 7.4f, 0.01f) && !Kept(planes, r2.centre, r2.radius));
    CHECK(235u * sizeof(VkDrawIndexedIndirectCommand) == 4700u && 512u * sizeof(VkDrawIndexedIndirectCommand) == 10240u);
    CHECK(sizeof(glm::vec4) * 5 == 80u);   // the push block, vec4 planes[5]
}

// ---- Step 13: the call's checks
TRACE(step13)
{
    IndirectLimits limits{true, true, 4294967295u};      // this device: multiDrawIndirect, first instances, the count's limit
    VkBufferUsageFlags usage = VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    std::vector<std::string> fine = ValidateIndirectDraw(10240, usage, 0, 512, 20, 20, limits);   // empty
    CHECK(fine.empty());
    limits.multiDrawIndirect = false;                     // a device made without the feature
    std::vector<std::string> one = ValidateIndirectDraw(10240, usage, 0, 512, 20, 20, limits);    // one problem: "512 draws without the multiDrawIndirect feature (VUID-vkCmdDrawIndexedIndirect-drawCount-02718)"
    CHECK(one.size() == 1u && one[0] == "512 draws without the multiDrawIndirect feature (VUID-vkCmdDrawIndexedIndirect-drawCount-02718)");
}
TRACE(byhand_step13)
{
    // Run a35's words: the commands' buffer without the indirect usage.
    IndirectLimits limits{true, true, 4294967295u};
    const std::vector<std::string> p = ValidateIndirectDraw(10240, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 0, 512, 20, 20, limits);
    CHECK(p.size() == 1u && p[0] == "the buffer was made without VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT (VUID-vkCmdDrawIndexedIndirect-buffer-02709)");
    CHECK(sizeof(VkDrawIndexedIndirectCommand) == 20u);
}

// ---- Step 14: the tally's bar
TRACE(step14)
{
    glm::vec2 from{0.f, 488.f}, size{236.f, 16.f};       // the bar: from (0, 488), the count long, 16 high
    glm::vec2 corner = from + glm::vec2(1.f, 1.f) * size;  // (236, 504): the unit square's corner (1, 1), scaled
    CHECK(corner == glm::vec2(236.f, 504.f));
    glm::vec2 clip = corner / 256.f - 1.f;                 // (-0.078, 0.969): a pixel over 256, less 1
    CHECK(Near(clip.x, -0.078f, 0.0005f) && Near(clip.y, 0.969f, 0.0005f));
}
// The checks' pixels: the bar covers x 0 to 235, so (235, 496) is its last pixel and (236, 496) the strip's.
TRACE(byhand_step14)
{
    const float barEnd = 0.f + 236.f;   // the bar's right edge, in pixels
    CHECK(235.5f < barEnd && 236.5f > barEnd && 496.5f > 488.f && 496.5f < 504.f);
}

// ---- Step 15: App B's clear colour
TRACE(step15)
{
    Colour sky = Colour::FromHex(0xB7D4EC);         // sky: r 0.718, g 0.831, b 0.925
    CHECK(Near(sky.r, 0.718f, 0.0005f) && Near(sky.g, 0.831f, 0.0005f) && Near(sky.b, 0.925f, 0.0005f));
    VkClearColorValue clear = sky.AsClearColor();   // clear.float32: 0.718, 0.831, 0.925, 1: stored as 183, 212, 236
    CHECK(clear.float32[3] == 1.f && Stored(clear.float32[0]) == 183 && Stored(clear.float32[1]) == 212
          && Stored(clear.float32[2]) == 236);
}

// ---- Step 16: depth, reversed and standard
TRACE(step16)
{
    glm::mat4 reversed = Perspective(glm::radians(50.f), 1.f, 500.f, 0.1f);   // the far plane given first, then the near
    glm::vec4 nearest = reversed * glm::vec4(0.f, 0.f, -0.1f, 1.f);           // depth nearest.z / nearest.w: 1, the near plane
    CHECK(Near(nearest.z / nearest.w, 1.f, 1e-6f));
    glm::vec4 farthest = reversed * glm::vec4(0.f, 0.f, -500.f, 1.f);         // depth 0, the far plane
    CHECK(Near(farthest.z / farthest.w, 0.f, 1e-6f));
    glm::mat4 standard = Perspective(glm::radians(50.f), 1.f, 0.1f, 500.f);   // depth 0 at the near plane, 1 at the far
    glm::vec4 rock = standard * glm::vec4(0.f, 0.f, -400.f, 1.f);             // depth 0.99995005
    CHECK(Near(rock.z / rock.w, 0.99995005f, 1e-8f));
    glm::vec4 snow = standard * glm::vec4(0.f, 0.f, -399.97f, 1.f);           // 0.03 nearer: the same float, 0.99995005
    CHECK(snow.z / snow.w == rock.z / rock.w);
}
TRACE(byhand_step16)
{
    // Reversed, the two differ: 5.001e-05 and 5.003e-05.
    const glm::mat4 reversed = Perspective(glm::radians(50.f), 1.f, 500.f, 0.1f);
    const glm::vec4 rock = reversed * glm::vec4(0.f, 0.f, -400.f, 1.f), snow = reversed * glm::vec4(0.f, 0.f, -399.97f, 1.f);
    CHECK(Near(rock.z / rock.w, 5.001e-05f, 0.0005e-05f) && Near(snow.z / snow.w, 5.003e-05f, 0.0005e-05f));
    CHECK(snow.z / snow.w > rock.z / rock.w);   // nearer, greater: GREATER lets the snow win
    // The land after the tree in the pool: first index 54, vertex offset 42.
    const Mesh tree = MakeTree(), land = MakeLandMesh();
    CHECK(tree.indices.size() == 54 && tree.vertices.size() == 42 && land.indices.size() == 78);
    CHECK(MakeForest(85u).size() == 513 && MakeForest(85u)[512].height == 1.f && MakeForest(85u)[512].spread == 1.f);
}

// ---- Step 17: the allocator, while frame 0 is drawn
TRACE(step17)
{
    BindlessIndexAllocator slots(12u, 1u);                // 12 rows, 1 frame in flight; slots 0 to 7 then taken
    for (uint32_t k = 0; k < 8u; ++k) CHECK(slots.Acquire() == k);   //~
    bool given = slots.Release(5u);                       // true: spring's birch row; frame 0 may still read it
    CHECK(given && slots.Pending() == 1u);
    std::optional<uint32_t> summer = slots.Acquire();     // 8: not 5, which waits
    CHECK(summer == 8u);
    slots.EndFrame();                                     // frame 1 begins: frame 0 is over
    CHECK(slots.Pending() == 0u);
    std::optional<uint32_t> later = slots.Acquire();      // 5: free again
    CHECK(later == 5u);
}
TRACE(byhand_step17)
{
    // Run b25: with 0 frames in flight a slot given back is handed out again at once.
    BindlessIndexAllocator zero(12u, 0u);
    for (uint32_t k = 0; k < 8u; ++k) CHECK(zero.Acquire() == k);
    const bool given = zero.Release(5u);
    const std::optional<uint32_t> again = zero.Acquire();
    CHECK(given && again == 5u);
    // Run b21: a slot given back twice is refused.
    BindlessIndexAllocator one(12u, 1u);
    for (uint32_t k = 0; k < 8u; ++k) CHECK(one.Acquire() == k);
    const bool first = one.Release(5u);
    const bool second = one.Release(5u);
    CHECK(first && !second);
    // "12 rows are enough: 8 in use, and up to 3 waiting": eight turns of the season (--frames 9), each giving back
    // and taking anew the birch's, the maple's and the ground's rows, as TurnSeason does after EndFrame. With 12 rows
    // no Acquire comes back empty and at most 3 rows wait; with 10 the first turn runs out.
    for (const uint32_t rows : {12u, 10u})
    {
        BindlessIndexAllocator table(rows, 1u);
        std::array<uint32_t, 8> slotOf{};
        for (uint32_t k = 0; k < 8u; ++k) slotOf[k] = table.Acquire().value_or(99u);
        bool full = false, refused = false;
        uint32_t waitingMost = 0;
        for (int turn = 0; turn < 8 && !full; ++turn)
        {
            table.EndFrame();
            for (uint32_t use = 5; use < 8u && !full; ++use)
            {
                refused = refused || !table.Release(slotOf[use]);
                const std::optional<uint32_t> next = table.Acquire();
                full = !next.has_value();
                slotOf[use] = next.value_or(99u);
                waitingMost = std::max(waitingMost, static_cast<uint32_t>(table.Pending()));
            }
        }
        CHECK(!refused && (rows == 12u ? !full && waitingMost == 3u : full));
    }
}

// ---- Step 18: one tree against the right plane, and the questions
TRACE(step18)
{
    const glm::mat4 rows = glm::transpose(CameraB());   //~
    Tree tree = MakeForest(85u)[29];                                     // foot (34.85, 0, 6.51), height 13.772
    CHECK(Near(tree.foot.x, 34.85f, 0.005f) && tree.foot.y == 0.f && Near(tree.foot.z, 6.51f, 0.005f)
          && Near(tree.height, 13.772f, 0.0005f));
    glm::vec3 centre = tree.foot + glm::vec3(0.f, 0.5f * tree.height, 0.f);   // (34.85, 6.886, 6.51): halfway up
    CHECK(Near(centre.y, 6.886f, 0.0005f) && centre.x == tree.foot.x && centre.z == tree.foot.z);
    float radius = 0.6f * tree.height;                                   // 8.263
    CHECK(Near(radius, 8.263f, 0.0005f));
    glm::vec4 right = Plane(rows[3] - rows[0]);                          // (-0.906, -0.035, -0.421, 29.972)
    CHECK(Near(right.x, -0.906f, 0.0005f) && Near(right.y, -0.035f, 0.0005f) && Near(right.z, -0.421f, 0.0005f)
          && Near(right.w, 29.972f, 0.0005f));
    float inside = glm::dot(glm::vec3(right), centre) + right.w;         // -4.595: its middle is off the right side
    CHECK(Near(inside, -4.595f, 0.0005f));
    bool culled = inside < -radius;                                      // false: the sphere still reaches into the wedge
    CHECK(!culled && Kept(PlanesB(), centre, radius) && !Kept(PlanesB(), centre, 0.f));
}
TRACE(byhand_step18)
{
    const std::vector<Tree> forest = MakeForest(85u);
    const std::vector<glm::vec4> planes = PlanesB();
    uint32_t kept = 0, centreOnly = 0, foot = 0;
    for (uint32_t t = 0; t < kTrees; ++t)
    {
        const float r = 0.6f * forest[t].height;
        kept += Kept(planes, TreeCentre(forest[t]), r) ? 1u : 0u;
        centreOnly += Kept(planes, TreeCentre(forest[t]), 0.f) ? 1u : 0u;
        foot += Kept(planes, forest[t].foot, r) ? 1u : 0u;
    }
    CHECK(kept == 142u && centreOnly == 124u && kept - centreOnly == 18u && foot == 143u);
    // The questions: a tree 10 high, radius 6; tree 0, 0.042 outside the right plane; 96 bytes of planes.
    CHECK(Near(0.6f * 10.f, 6.f, 1e-6f));
    const float d0 = Inside(planes[1], TreeCentre(forest[0])), r0 = 0.6f * forest[0].height;
    CHECK(Near(d0, -6.302f, 0.0005f) && Near(r0, 6.260f, 0.0005f) && Near(-d0 - r0, 0.042f, 0.001f));
    CHECK(6u * sizeof(glm::vec4) == 96u);
    // "the push block is 96 bytes already (the matrix and eight slots) ...; six vec4 more would make at least 192"
    CHECK(sizeof(glm::mat4) + 8u * sizeof(uint32_t) == 96u && 96u + 6u * sizeof(glm::vec4) == 192u && 192u > 128u);
    // The sphere, 0.6 of the height round a centre half the height up, holds every vertex of the README's tree at
    // every spread MakeForest gives (0.6 to 1.1; land.vert scales x and z by height x spread, y by height); half the
    // height would not (the trunk's foot corners).
    const Mesh treeMesh = MakeTree();
    float worst = 0.f;
    for (const float spread : {0.6f, 0.85f, 1.1f})
        for (const Vertex3D& v : treeMesh.vertices)
            worst = std::max(worst, glm::length(glm::vec3(v.position.x * spread, v.position.y - 0.5f, v.position.z * spread)));
    CHECK(worst > 0.5f && worst <= 0.6f);
}

// ---- Step 19: the map's camera
TRACE(step19)
{
    glm::mat4 overhead = Orthographic(-150.f, 150.f, -150.f, 150.f, 200.f, 1.f) * LookAt({0.f, 100.f, 0.f}, {0.f, 0.f, 0.f}, {0.f, 0.f, -1.f});
    glm::vec4 eye = overhead * glm::vec4(0.f, 0.f, 70.f, 1.f);   // x 0, y 0.467: the main camera's spot, below the middle
    CHECK(Near(eye.x, 0.f, 1e-5f) && Near(eye.y, 0.467f, 0.0005f));
    float row = 8.f + (eye.y + 1.f) * 100.f;                     // 154.7: the map's 200 rows start at row 8
    CHECK(Near(row, 154.7f, 0.05f));
    float crown = 0.3f * (5.5f / 0.3f) * 200.f / 300.f;          // 3.67: a crown's radius in pixels, a dot about 7 across
    CHECK(Near(crown, 3.67f, 0.005f));
}
TRACE(byhand_step19)
{
    // -z up the map: a point farther along -z is higher on it (a smaller row); the map is reversed like the picture.
    const glm::mat4 overhead = Orthographic(-150.f, 150.f, -150.f, 150.f, 200.f, 1.f) * LookAt({0.f, 100.f, 0.f}, {0.f, 0.f, 0.f}, {0.f, 0.f, -1.f});
    const glm::vec4 ahead = overhead * glm::vec4(0.f, 0.f, -100.f, 1.f), top = overhead * glm::vec4(0.f, 15.f, 0.f, 1.f);
    const glm::vec4 ground = overhead * glm::vec4(0.f, 0.f, 0.f, 1.f);
    CHECK(ahead.y < 0.f && top.z > ground.z);   // a treetop is nearer the map's camera: the greater depth
}
