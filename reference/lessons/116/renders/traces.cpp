// Lesson 116's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 116 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Common::CpuRandom,
// Common::MakeSphere, Common::LookAt, Common::Perspective, RayTracing::AlignUp, Descriptors::DescriptorSetLayoutBuilder,
// Descriptors::ValidatePushDescriptorLayout) and work the apps' arithmetic as the READMEs and the answer give it
// (PlantBlades, ShapeBlades, BladeIndices, the leaf's place, the shaders' colours, corners and bars, Lumps, the push
// constants' offsets, the query's results and the shares). What the apps do with each mistake is measured by
// renders/appvariants.py, not here. The sizes the traces take as read back (8328, 37448, 158072 bytes) are what the
// reference app logs on the course's GPU (renders/appvariants.out, lines 22 to 25).
#include <Common/CpuRandom.hpp>
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <Descriptors/DescriptorCommands.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <RayTracing/AccelerationInputs.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static long Byte(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded

// The apps' public structs, as Steps 10 and 17 ask for them.
struct Meadow
{
    struct Blade
    {
        glm::vec2 root;
        float     height;
        float     facing;
    };
};
struct Asteroids
{
    struct Frame
    {
        glm::mat4       clipToWorld;
        glm::vec4       kept;
        VkDeviceAddress points[3];
        VkDeviceAddress indices[3];
    };
};

// ---- App A: the README's meadow (Apps/116a/README.md), copied ----
constexpr uint32_t kRows = 32u;
constexpr float    kSpacing = 0.1f;
constexpr float    kHalfWidth = 0.022f;
constexpr uint32_t kLevels = 4u;
constexpr uint32_t kPointsPerBlade = 2u * kLevels + 1u;
constexpr float    kPeriod = 2.f;
constexpr float    kWave = 1.5f;

static std::vector<Meadow::Blade> PlantBlades()
{
    Common::CpuRandom          random;
    std::vector<Meadow::Blade> blades;
    for (uint32_t row = 0u; row < kRows; ++row)
        for (uint32_t column = 0u; column < kRows; ++column)
        {
            const float   x = (static_cast<float>(column) - 0.5f * static_cast<float>(kRows - 1u)) * kSpacing;
            const float   z = (static_cast<float>(row) - 0.5f * static_cast<float>(kRows - 1u)) * kSpacing;
            Meadow::Blade blade{};
            blade.root.x = x + random.Range(-0.4f, 0.4f) * kSpacing;
            blade.root.y = z + random.Range(-0.4f, 0.4f) * kSpacing;
            blade.height = random.Range(0.35f, 0.65f);
            blade.facing = random.Range(0.f, Common::kPi);
            blades.push_back(blade);
        }
    return blades;
}

static void ShapeBlades(const std::vector<Meadow::Blade>& blades, float wind, float seconds, std::vector<glm::vec3>& points)
{
    points.resize(blades.size() * kPointsPerBlade);
    for (size_t b = 0; b < blades.size(); ++b)
    {
        const Meadow::Blade& blade = blades[b];
        const float bend = wind * (0.55f + 0.45f * std::sin(2.f * Common::kPi * seconds / kPeriod - kWave * blade.root.x));
        const glm::vec3 across{std::cos(blade.facing), 0.f, std::sin(blade.facing)};
        for (uint32_t k = 0u; k <= kLevels; ++k)
        {
            const float     h = static_cast<float>(k) / static_cast<float>(kLevels);
            const glm::vec3 centre{blade.root.x + bend * h * h * blade.height, h * blade.height, blade.root.y};
            if (k == kLevels)
            {
                points[b * kPointsPerBlade + 2u * k] = centre;
                break;
            }
            const glm::vec3 side = across * (kHalfWidth * (1.f - h));
            points[b * kPointsPerBlade + 2u * k]      = centre - side;
            points[b * kPointsPerBlade + 2u * k + 1u] = centre + side;
        }
    }
}

static std::vector<uint32_t> BladeIndices(size_t blades)
{
    std::vector<uint32_t> indices;
    for (uint32_t b = 0u; b < blades; ++b)
    {
        const uint32_t first = b * kPointsPerBlade;
        for (uint32_t k = 0u; k + 1u < kLevels; ++k)
            for (uint32_t i : {2u * k, 2u * k + 1u, 2u * k + 2u, 2u * k + 1u, 2u * k + 3u, 2u * k + 2u})
                indices.push_back(first + i);
        for (uint32_t i : {2u * kLevels - 2u, 2u * kLevels - 1u, 2u * kLevels})
            indices.push_back(first + i);
    }
    return indices;
}

// The answer's LeafInstance (Meadow.cpp), without the leaf's address: the README's path at a time t.
static RayTracing::AsInstanceDesc LeafInstance(float t)
{
    const glm::vec3 at{-2.2f + 1.4f * t, 1.05f + 0.12f * std::sin(3.f * t), 0.3f * std::cos(t)};
    const glm::mat4 place = glm::translate(glm::mat4(1.f), at) * glm::rotate(glm::mat4(1.f), 2.f * t, glm::vec3(0.f, 1.f, 0.f)) *
                            glm::rotate(glm::mat4(1.f), 0.6f, glm::vec3(1.f, 0.f, 0.f));
    RayTracing::AsInstanceDesc desc;
    const float* f = glm::value_ptr(place);
    std::copy(f, f + 16, desc.transform.begin());
    desc.customIndex = 1u;
    return desc;
}

// ---- App B: the README's lumps (Apps/116b/README.md), copied ----
static float Lumps(const glm::vec3& p)
{
    return 1.f + 0.22f * std::sin(2.7f * p.x + 1.3f) * std::sin(3.1f * p.y + 0.4f) * std::sin(2.3f * p.z + 2.2f) +
           0.10f * std::sin(6.1f * p.x + 0.5f) * std::sin(5.3f * p.y) * std::sin(6.7f * p.z + 1.1f);
}

// asteroids.comp's bars on the CPU (the README's numbers): is pixel (x, y) of a 512-high picture orange?
static bool Orange(int x, int y, float share)
{
    const int base = 512 - 24, pair = (x - 20) / 40, along = (x - 20) % 40, up = base - y;
    return x >= 20 && pair < 4 && up >= 0 && along >= 14 && along < 26 && up < 100.f * std::min(share, 1.15f);
}

TRACE(step8)
{
    VkClearColorValue sky{{0.80f, 0.88f, 0.95f, 1.f}};   // the horizon's colour: bytes 204, 224, 242 in the capture
    CHECK(Byte(sky.float32[0]) == 204 && Byte(sky.float32[1]) == 224 && Byte(sky.float32[2]) == 242);
    float wind = 1.5f;                                    // --wind 1.5 on the command line
    bool drawable = wind >= 0.f && wind <= 1.f;           // false: InvalidArgument, before any device (run option-wind)
    CHECK(!drawable);
}

TRACE(step9)
{
    glm::vec3 root{0.06f, 0.22f, 0.04f}, tip{0.62f, 0.80f, 0.25f};  // a blade's colour at its foot and at its tip
    float up = std::clamp(0.325f / 0.65f, 0.f, 1.f);                // 0.5: struck at height 0.325, half of 0.65
    CHECK(up == 0.5f);
    uint32_t blade = 30u / 7u;                                       // 4: primitive 30 is one of blade 4's triangles
    CHECK(blade == 4u);
    float shade = 0.8f + 0.2f * glm::fract(blade * 0.618034f);       // 0.894: blade 4's own shade
    CHECK(Near(shade, 0.894, 0.0005));
    glm::vec3 colour = glm::mix(root, tip, up) * shade;              // bytes 78, 116, 33
    CHECK(Byte(colour.r) == 78 && Byte(colour.g) == 116 && Byte(colour.b) == 33);
}

TRACE(byhand_step9)
{
    // The ray of the picture's centre (Lesson 115's maths), and where it meets the ground.
    const glm::mat4 clipToWorld = glm::inverse(Common::Perspective(glm::radians(50.f), 1.f, 1.f, 30.f) *
                                               Common::LookAt({0.f, 1.5f, 5.2f}, {0.f, 0.2f, 0.f}));
    const glm::vec4 n = clipToWorld * glm::vec4(0.f, 0.f, 0.f, 1.f), f = clipToWorld * glm::vec4(0.f, 0.f, 1.f, 1.f);
    const glm::vec3 origin = glm::vec3(n) / n.w, end = glm::vec3(f) / f.w;
    const float reach = glm::length(end - origin);
    const glm::vec3 direction = (end - origin) / reach;
    CHECK(Near(origin.y, 1.257, 0.0005) && Near(origin.z, 4.230, 0.0005) && Near(direction.y, -0.2425, 0.0001) && Near(direction.z, -0.9701, 0.0001) && Near(reach, 29.0, 0.01));
    const float t = -origin.y / direction.y;
    CHECK(Near(t, 5.185, 0.001) && t < reach);
    const glm::vec3 ground = origin + t * direction;
    CHECK(Near(ground.y, 0.0, 1e-4) && Near(glm::length(glm::vec2(ground.x, ground.z)), 0.8, 0.001));
    // The ground's colour: near the middle and far out; the check at (11, 176) reads 84, 69, 41.
    const glm::vec3 g{0.33f, 0.27f, 0.16f};
    const glm::vec3 nearest = g * 0.7f, farthest = g * 1.f;
    CHECK(Byte(nearest.r) == 59 && Byte(nearest.g) == 48 && Byte(nearest.b) == 29);
    CHECK(Byte(farthest.r) == 84 && Byte(farthest.g) == 69 && Byte(farthest.b) == 41);
    const glm::vec3 at08 = g * (0.7f + 0.3f * std::clamp(0.8f / 8.f, 0.f, 1.f));
    CHECK(Byte(at08.r) == 61 && Byte(at08.g) == 50 && Byte(at08.b) == 30);
    // The leaf: primitive 0 at full, primitive 1 at three quarters.
    const glm::vec3 leaf{0.90f, 0.38f, 0.08f};
    CHECK(Byte(leaf.r) == 230 && Byte(leaf.g) == 97 && Byte(leaf.b) == 20);
    const glm::vec3 back = leaf * 0.75f;
    CHECK(Byte(back.r) == 172 && Byte(back.g) == 73 && Byte(back.b) == 15);
    // Blades 0 to 5's shades; blade 0 is the darkest of them.
    CHECK(Near(0.8f + 0.2f * glm::fract(0.f * 0.618034f), 0.8, 1e-6));
    CHECK(Near(0.8f + 0.2f * glm::fract(1.f * 0.618034f), 0.924, 0.0005));
}

TRACE(step10)
{
    std::vector<Meadow::Blade> blades = PlantBlades();           // 1024 blades: 32 rows of 32
    CHECK(blades.size() == 1024u);
    std::vector<glm::vec3> shape;
    ShapeBlades(blades, 0.6f, 0.f, shape);                        // 9216 points, nine a blade: the first frame's shape
    CHECK(shape.size() == 9216u);
    std::vector<uint32_t> indices = BladeIndices(blades.size());  // 21504 indices: 7168 triangles, seven a blade
    CHECK(indices.size() == 21504u && indices.size() / 3 == 7168u);
    VkBuildAccelerationStructureFlagsKHR flags = VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR;
    bool second = (flags & VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR) != 0;  // true: an update scratch too
    CHECK(second);
    flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;                  // the leaf's flags, in Step 11
    second = (flags & VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR) != 0;       // false: no update scratch
    CHECK(!second);
}

TRACE(byhand_step10)
{
    // One blade at x = 0, 0.5 tall, facing along x: its points at time 0 with the wind 0.6.
    std::vector<Meadow::Blade> one{{{0.f, 0.f}, 0.5f, 0.f}};
    std::vector<glm::vec3> p;
    ShapeBlades(one, 0.6f, 0.f, p);
    CHECK(Near(p[8].x, 0.165, 1e-4) && Near(p[8].y, 0.5, 1e-6));          // the tip: 0.6 x 0.55 x 0.5 to the side
    CHECK(Near(p[0].x, -0.022, 1e-6) && Near(p[1].x, 0.022, 1e-6) && p[0].y == 0.f);   // the root: 0.044 wide
    // The leaf's mesh: four points and two triangles.
    const std::vector<uint32_t> leaf{0u, 1u, 2u, 0u, 2u, 3u};
    CHECK(leaf.size() / 3 == 2u);
    // The scratch's address rounded up to the course's GPU's alignment, 8 (RayTracing/AccelerationInputs.hpp).
    CHECK(RayTracing::AlignUp(0x10003u, 8u) == 0x10008u && RayTracing::AlignUp(0x10008u, 8u) == 0x10008u);
}

TRACE(step11)
{
    RayTracing::AsInstanceDesc desc = LeafInstance(0.f);   // transform[12], [13], [14]: -2.2, 1.05, 0.3: the left edge
    CHECK(Near(desc.transform[12], -2.2, 1e-5) && Near(desc.transform[13], 1.05, 1e-5) && Near(desc.transform[14], 0.3, 1e-5));
    CHECK(desc.customIndex == 1u);
    desc = LeafInstance(30.f / 24.f);                     // -0.45, 0.981, 0.095: frame 30, 1.75 to the right
    CHECK(Near(desc.transform[12], -0.45, 1e-4) && Near(desc.transform[13], 0.981, 0.0005) && Near(desc.transform[14], 0.095, 0.0005));
    size_t bytes = 2 * sizeof(VkAccelerationStructureInstanceKHR) + 15;  // 143: two records of 64 bytes, and 15
    CHECK(bytes == 143u && sizeof(VkAccelerationStructureInstanceKHR) == 64u);
    VkDeviceSize at = RayTracing::AlignUp(0x10008u, 16u);  // 0x10010: the records go 8 bytes into a buffer at 0x10008
    CHECK(at == 0x10010u && at - 0x10008u == 8u);
}

TRACE(byhand_step11)
{
    // A buffer already at a multiple of 16: the records at its start, offset 0; 143 bytes leave 15 to spare.
    CHECK(RayTracing::AlignUp(0x20000u, 16u) - 0x20000u == 0u);
    // The worst start, 1 past a multiple: 15 bytes skipped, and the 128 bytes of records still fit in 143.
    CHECK(RayTracing::AlignUp(0x20001u, 16u) - 0x20001u == 15u && 15u + 128u == 143u);
}

TRACE(step12)
{
    Descriptors::DescriptorSetLayoutBuilder layout;
    layout.AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_COMPUTE_BIT);
    std::vector<std::string> problems = Descriptors::ValidatePushDescriptorLayout(layout.Desc(), 32u);  // 1: no push flag
    CHECK(problems.size() == 1u &&
          problems[0] == "the set layout lacks VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR: add it with AddFlags");
    VkDescriptorSetLayoutCreateFlags push = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR;
    problems = Descriptors::ValidatePushDescriptorLayout(layout.AddFlags(push).Desc(), 32u);  // none: 2 descriptors, 32 at most
    CHECK(problems.empty());
}

TRACE(byhand_step12)
{
    // A limit of 1 push descriptor: the two bindings are too many.
    Descriptors::DescriptorSetLayoutBuilder builder;
    builder.AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_COMPUTE_BIT)
        .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR);
    CHECK(Descriptors::ValidatePushDescriptorLayout(builder.Desc(), 1u).size() == 1u);
    CHECK(Descriptors::ValidatePushDescriptorLayout(builder.Desc(), 2u).empty());
    // The camera's push constants: one mat4.
    struct Camera { glm::mat4 clipToWorld; };
    CHECK(sizeof(Camera) == 64u);
}

TRACE(step13)
{
    uint32_t index = 30u;                                     // frame 30: the one RunApps captures
    float seconds = static_cast<float>(index) / 24.f;         // 1.25
    CHECK(seconds == 1.25f);
    std::vector<Meadow::Blade> one{{{0.f, 0.f}, 0.5f, 0.f}};  // one blade at x = 0, 0.5 tall
    std::vector<glm::vec3> shape;
    ShapeBlades(one, 0.6f, 0.f, shape);                       // its tip, shape[8], 0.165 to the side: frame 0
    CHECK(Near(shape[8].x, 0.165, 1e-4));
    ShapeBlades(one, 0.6f, seconds, shape);                   // 0.070 to the side: frame 30, the gust has passed
    CHECK(Near(shape[8].x, 0.0695, 0.0005));
}

TRACE(byhand_step13)
{
    std::vector<Meadow::Blade> one{{{0.f, 0.f}, 0.5f, 0.f}};
    std::vector<glm::vec3> p;
    ShapeBlades(one, 0.6f, 30.f, p);     // the frame's index taken as seconds: 30 s is 15 whole sways, the same as 0 s
    CHECK(Near(p[8].x, 0.165, 1e-4));
    ShapeBlades(one, 0.6f, 0.5f, p);     // a quarter of a sway, frame 12: the gust's crest at x = 0
    CHECK(Near(p[8].x, 0.3, 1e-4));
    ShapeBlades(one, 1.f, 0.5f, p);      // --wind 1 at the crest: the tip as far to the side as the blade is tall
    CHECK(Near(p[8].x, 0.5, 1e-4) && Near(p[8].y, 0.5, 1e-6));
    CHECK(Near(std::atan2(p[8].x, p[8].y), Common::kPi / 4.f, 1e-4));   // 45 degrees from upright
    // The leaf at frame 0 and at frame 30, where the checks read it.
    CHECK(Near(LeafInstance(1.25f).transform[12] - LeafInstance(0.f).transform[12], 1.75, 1e-4));
}

TRACE(step14)
{
    VkClearColorValue space{{0.01f, 0.012f, 0.03f, 1.f}};  // bytes 3, 3, 8: nearly black, a little blue
    CHECK(Byte(space.float32[0]) == 3 && Byte(space.float32[1]) == 3 && Byte(space.float32[2]) == 8);
    uint32_t count = 20u;                                  // --count 20 on the command line
    bool drawable = count >= 30u && count <= 300u;         // false: Setup returns InvalidArgument (run option-count)
    CHECK(!drawable);
}

TRACE(step15)
{
    uint32_t material = 3u;                          // the moon's custom index
    uint32_t rock = std::min(material, 2u);          // 2: the moon is made of rock 2's mesh
    CHECK(rock == 2u);
    uint32_t first = 3u * 5u;                        // 15: primitive 5's corners are indices 15, 16 and 17
    CHECK(first == 15u);
    glm::vec3 a{0.f, 0.f, 0.f}, b{1.f, 0.f, 0.f}, c{0.f, 1.f, 0.f};
    glm::vec3 normal = glm::normalize(glm::cross(b - a, c - a));  // (0, 0, 1): square to the face
    CHECK(normal == glm::vec3(0.f, 0.f, 1.f));
}

TRACE(byhand_step15)
{
    // Point 1 of a rock: byte 12 as the CPU wrote it (glm::vec3), byte 16 if read as std430's vec3.
    CHECK(sizeof(glm::vec3) == 12u && 1u * sizeof(glm::vec3) == 12u);
    // The check at (80, 380): pair 1, 20 pixels into it (the orange column), 108 up.
    CHECK((80 - 20) / 40 == 1 && (80 - 20) % 40 == 20 && (512 - 24) - 380 == 108);
    CHECK(!Orange(80, 380, 1.f));               // a share of 1: the bar stops at 100
    CHECK(!Orange(80, 380, 1.079f));            // below 1.08: the bar ends under 108
    CHECK(Orange(80, 380, 1.09f));              // a share above 1.08 reaches it
    CHECK(Orange(80, 380, 4.5f));               // b22's 4.5, drawn as 1.15: 115 pixels
    CHECK(Byte(0.05f) == 13 && Byte(0.08f) == 20);   // the panel: rgb(13, 13, 20)
    CHECK(Orange(80, 374, 4.5f) && !Orange(80, 373, 4.5f));   // capped at 1.15: rows up to 114, not 115
    // The check at (160, 485): pair 3, 3 up: orange for any share above 0.03.
    CHECK((160 - 20) / 40 == 3 && (512 - 24) - 485 == 3);
    CHECK(Orange(160, 485, 1.f) && Orange(160, 485, 0.031f) && !Orange(160, 485, 0.03f) && !Orange(160, 485, 0.f));
    // The normal turned round: a face whose normal points along the ray faces away from the eye.
    const glm::vec3 direction{0.f, 0.f, 1.f};
    glm::vec3 normal{0.f, 0.f, 1.f};
    if (glm::dot(normal, direction) > 0.f) normal = -normal;
    CHECK(normal == glm::vec3(0.f, 0.f, -1.f));
    // The light: a face square to it gets 0.06 + 0.94 = 1; a face turned away gets 0.06.
    const glm::vec3 light = glm::normalize(glm::vec3(-0.5f, 0.6f, 0.6f));
    CHECK(Near(0.06f + 0.94f * std::max(glm::dot(light, light), 0.f), 1.0, 1e-5));
    CHECK(Near(0.06f + 0.94f * std::max(glm::dot(-light, light), 0.f), 0.06, 1e-6));
}

TRACE(step16)
{
    Common::Mesh sphere = Common::MakeSphere(1.f, 10u, 5u);      // rock 0: 66 vertices, 240 indices: 80 triangles
    CHECK(sphere.vertices.size() == 66u && sphere.indices.size() == 240u);
    float lump = Lumps(glm::vec3{0.f, 1.f, 0.f});                 // 0.904: its top pulled in to 0.904 of the radius
    CHECK(Near(lump, 0.904, 0.0005));
    size_t bytes = sphere.vertices.size() * sizeof(glm::vec3);   // 792 bytes of points, 12 a point
    CHECK(bytes == 792u);
}

TRACE(byhand_step16)
{
    CHECK(Common::MakeSphere(1.f, 20u, 10u).indices.size() / 3 == 360u);
    CHECK(Common::MakeSphere(1.f, 40u, 20u).indices.size() / 3 == 1520u);
    CHECK(Common::MakeSphere(1.f, 40u, 20u).vertices.size() == 861u);
    CHECK(Near(Lumps(glm::vec3{1.f, 0.f, 0.f}), 0.948, 0.0005));
}

TRACE(step17)
{
    size_t kept = offsetof(Asteroids::Frame, kept);         // 64: after the 4 x 4 floats of clipToWorld
    size_t points = offsetof(Asteroids::Frame, points);     // 80: after the four shares
    size_t indices = offsetof(Asteroids::Frame, indices);   // 104: three addresses of 8 bytes later
    size_t whole = sizeof(Asteroids::Frame);                // 128: as std430 lays out the shader's block
    CHECK(kept == 64u && points == 80u && indices == 104u && whole == 128u);
}

TRACE(byhand_step17)
{
    CHECK(151u * sizeof(VkAccelerationStructureInstanceKHR) + 15u == 9679u);   // the moon and 150 rocks
    CHECK(0u % 3u == 0u && 1u % 3u == 1u && 149u % 3u == 2u);                  // rock 149 is of kind 2
}

TRACE(step18)
{
    uint64_t results[3][2] = {{8328u, 1u}, {37448u, 1u}, {158072u, 1u}};  // as read here: a size, then 1: available
    VkDeviceSize stride = sizeof(results[0]);                             // 16: one size and its availability
    CHECK(stride == 16u && sizeof(results) == 48u);
    float share = static_cast<float>(results[1][0]) / 37448.f;            // 1: rock 1 is as large compacted as built
    CHECK(share == 1.f);
}

TRACE(byhand_step18)
{
    // b22: every share over rock 0's built size.
    CHECK(Near(37448.0 / 8328.0, 4.497, 0.0005) && Near(158072.0 / 8328.0, 18.98, 0.005));
    // b13: the serialization size, 56 bytes more: a share just above 1, one more row of orange.
    const float s = (8328.f + 56.f) / 8328.f;
    CHECK(s > 1.f && 100.f * s > 100.f && 100.f * s < 101.f);
    int top = 0;
    for (int up = 0; up < 200; ++up) if (up < 100.f * s) top = up;
    CHECK(top == 100);   // rows 0 to 100: 101 rows, where the grey bar has 100
    // b11: 32-bit results: each value 4 bytes, its availability in the next 4: the second 64-bit word stays 0.
    CHECK(sizeof(uint32_t) * 2 == sizeof(uint64_t));
    // The sum's share, the fourth bar.
    CHECK(Near((8328.0 + 37448.0 + 158072.0) / 203848.0, 1.0, 1e-9));
}

TRACE(step19)
{
    VkDeviceSize before = 8328u + 37448u + 158072u;   // 203848: the three originals' buffers
    VkDeviceSize after = 8328u + 37448u + 158072u;    // 203848: the copies', each of its compacted size
    CHECK(before == 203848u && after == before);
}
