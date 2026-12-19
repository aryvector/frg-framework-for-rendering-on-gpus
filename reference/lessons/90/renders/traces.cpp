// Lesson 90's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 90 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Lesson 89's MeshShading
// functions, Common::Perspective and LookAt) and work the shaders' arithmetic as the answer's shaders and the READMEs
// give it (the bunny's spheres, GridPoint, MeshletBound, InView's sides, Tint, kLight, the map's cells; the field's
// PlotCorner, Random, the levels, the blades and the gust). What the apps do with each mistake is measured by
// renders/appvariants.py, not here: the byhand_ traces check the arithmetic of the By-hand answers and the @question
// numbers. The kept count, 157, and each task workgroup's 26 32 32 32 16 19 0 are what renders/appvariants.out and
// renders/numbers.out read from the GPU's picture; byhand_step8 checks that the CPU's test agrees.
#include <Common/Maths.hpp>
#include <MeshShading/MeshPipeline.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using namespace FRG;
using namespace FRG::MeshShading;

static bool Near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }
static long Stored(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded

// ---- App A's scene, the README's GLSL in C++ (Apps/90a/README.md) ----
static const glm::vec4 kSpheres[11] = {
    {0.20f, 0.62f, 0.00f, 0.62f}, {0.72f, 0.52f, 0.00f, 0.52f}, {-0.50f, 1.24f, 0.00f, 0.40f},
    {-0.87f, 1.13f, 0.00f, 0.18f}, {-0.36f, 1.72f, 0.17f, 0.16f}, {-0.22f, 2.00f, 0.20f, 0.14f},
    {-0.36f, 1.72f, -0.17f, 0.16f}, {-0.22f, 2.00f, -0.20f, 0.14f}, {1.26f, 0.60f, 0.00f, 0.17f},
    {-0.36f, 0.19f, 0.22f, 0.17f}, {0.60f, 0.13f, 0.36f, 0.20f}};
static glm::vec3 GridPoint(uint32_t sphere, uint32_t i, uint32_t j)
{
    const float pi = 3.14159265358979f;
    float theta = float(i) / 12.f * pi, phi = float(j) / 24.f * 2.f * pi;
    glm::vec3 n{std::sin(theta) * std::sin(phi), std::cos(theta), std::sin(theta) * std::cos(phi)};
    return glm::vec3(kSpheres[sphere]) + kSpheres[sphere].w * n;
}
static glm::vec4 MeshletBound(uint32_t m)
{
    uint32_t sphere = m / 18u, block = m % 18u, i = (block / 6u) * 4u, j = (block % 6u) * 4u;
    glm::vec3 middle = GridPoint(sphere, i + 2u, j + 2u);
    float radius = glm::distance(middle, GridPoint(sphere, i, j));
    radius = std::max(radius, glm::distance(middle, GridPoint(sphere, i, j + 4u)));
    radius = std::max(radius, glm::distance(middle, GridPoint(sphere, i + 4u, j)));
    radius = std::max(radius, glm::distance(middle, GridPoint(sphere, i + 4u, j + 4u)));
    return {middle, radius};
}
static glm::vec3 Tint(uint32_t m)
{
    return 0.55f + 0.45f * glm::cos(6.2831853f * (float(m) * 0.618034f + glm::vec3(0.f, 0.33f, 0.67f)));
}
// Bunny.cpp's MakeCamera with the defaults (pan 0, turn -15), on the 512 x 512 target.
static glm::mat4 BunnyView()
{
    const float turn = glm::radians(-15.f);
    const glm::vec3 aim{-0.80f, 1.07f, 0.f};
    const glm::vec3 eye = aim + 3.f * glm::vec3{std::sin(turn), 0.05f, std::cos(turn)};
    return Common::Perspective(glm::radians(40.f), 1.f, 0.1f, 20.f) * Common::LookAt(eye, aim);
}
// InView's side k (0 left, 1 right, 2 top, 3 bottom) at a point: the distance in the world, positive inside.
static float SideDistance(const glm::mat4& view, int k, glm::vec3 p)
{
    glm::mat4 rows = glm::transpose(view);
    glm::vec4 sides[4] = {rows[3] + rows[0], rows[3] - rows[0], rows[3] + rows[1], rows[3] - rows[1]};
    return glm::dot(sides[k], glm::vec4(p, 1.f)) / glm::length(glm::vec3(sides[k]));
}
static bool InView(const glm::mat4& view, glm::vec4 bound, float slack)
{
    for (int k = 0; k < 4; ++k)
        if (SideDistance(view, k, glm::vec3(bound)) < -slack) return false;
    return true;
}
static uint32_t KeptBy(uint32_t group, bool centreOnly = false)
{
    const glm::mat4 view = BunnyView();
    uint32_t kept = 0;
    for (uint32_t i = 0; i < 32u; ++i)
    {
        const uint32_t m = group * 32u + i;
        if (m < 198u && InView(view, MeshletBound(m), centreOnly ? 0.f : MeshletBound(m).w)) ++kept;
    }
    return kept;
}

// ---- App B's field, the README's GLSL in C++ (Apps/90b/README.md) ----
static glm::vec2 PlotCorner(uint32_t n) { return glm::vec2(-80.f, -128.f) + 0.5f * glm::vec2(n % 320u, n / 320u); }
static float Random(uint32_t n)
{
    n ^= n >> 16; n *= 0x7FEB352Du; n ^= n >> 15; n *= 0x846CA68Bu; n ^= n >> 16;
    return float(n & 0xFFFFFFu) / 16777216.f;
}
static uint32_t Level(float away) { return away < 8 ? 0u : away < 24 ? 1u : away < 56 ? 2u : 3u; }
static float Away(uint32_t plot) { return glm::distance(PlotCorner(plot) + 0.25f, glm::vec2(0.f, 1.f)); }

// The course's GPU's limits for a mesh pipeline (vulkaninfo; renders/numbers.out).
static MeshLimits CoursesGpu()
{
    MeshLimits l;
    for (int a = 0; a < 3; ++a) l.maxMeshWorkGroupCount[a] = l.maxTaskWorkGroupCount[a] = 65536u;
    l.maxMeshWorkGroupTotalCount = l.maxTaskWorkGroupTotalCount = 4194304u;
    l.maxMeshOutputVertices = l.maxMeshOutputPrimitives = 256u;
    return l;
}

// The two apps' C++ blocks, as Bunny.hpp and Meadow.hpp declare them.
struct View final
{
    glm::mat4 viewProjection;
    uint32_t  meshletCount;
};
struct Scene final
{
    glm::mat4 viewProjection;
    glm::vec4 eye;
    glm::vec2 windDirection;
    float     windStrength;
    float     time;
};
struct SceneWithVec3 final   // run b16's mistake: the camera's place three floats
{
    glm::mat4 viewProjection;
    glm::vec3 eye;
    glm::vec2 windDirection;
    float     windStrength;
    float     time;
};

// =====================================================================================================================
// Step 7: the background
TRACE(step7)
{
    VkClearColorValue background{{0.055f, 0.065f, 0.095f, 1.f}};  // the clear colour: r 0.055, g 0.065, b 0.095, alpha 1
    CHECK(background.float32[0] == 0.055f && background.float32[1] == 0.065f && background.float32[2] == 0.095f && background.float32[3] == 1.f);
    long red = std::lround(background.float32[0] * 255.f);        // 14: the target keeps a byte, the value times 255, rounded
    CHECK(red == 14 && Stored(background.float32[1]) == 17 && Stored(background.float32[2]) == 24);
}

// =====================================================================================================================
// Step 8: one invocation's meshlet, and meshlet 0 against the right side
TRACE(step8)
{
    glm::mat4 view = BunnyView();  //~
    uint32_t group = 4, invocation = 5;                         // the fifth task workgroup's sixth invocation
    uint32_t meshlet = group * 32 + invocation;                 // 133: sphere 133 / 18 = 7, the far ear's upper half
    CHECK(meshlet == 133u && meshlet / 18u == 7u);
    glm::vec4 bound = MeshletBound(0);                          // meshlet 0: centre (0.355, 1.157, 0.268), radius 0.384
    CHECK(Near(bound.x, 0.355f, 0.0005f) && Near(bound.y, 1.157f, 0.0005f) && Near(bound.z, 0.268f, 0.0005f) && Near(bound.w, 0.384f, 0.0005f));
    float right = SideDistance(view, 1, glm::vec3(bound));      // -0.074: the centre is 0.074 outside the right side
    CHECK(Near(right, -0.074f, 0.0005f));
    bool kept = right >= -bound.w;                              // true: the sphere still reaches 0.310 into the view
    CHECK(kept && Near(right + bound.w, 0.310f, 0.0005f));
    CHECK(SideDistance(view, 0, glm::vec3(bound)) > 0.f && SideDistance(view, 2, glm::vec3(bound)) > 0.f && SideDistance(view, 3, glm::vec3(bound)) > 0.f);
}

// The questions, and the counts the GPU's picture shows (renders/appvariants.out: 26 32 32 32 16 19 0, 157).
TRACE(byhand_step8)
{
    CHECK(7u * 32u - 198u == 26u);                                         // question: 26 invocations with no meshlet
    CHECK(6u * 32u + 5u == 197u);                                          // question: the last meshlet, 197
    const glm::mat4 view = BunnyView();
    glm::vec4 b150 = MeshletBound(150);
    CHECK(Near(SideDistance(view, 1, glm::vec3(b150)), -0.806f, 0.0005f) && Near(b150.w, 0.120f, 0.0005f));
    CHECK(Near(-SideDistance(view, 1, glm::vec3(b150)) - b150.w, 0.686f, 0.001f));   // question: 0.686 outside: culled
    CHECK(!InView(view, b150, b150.w));
    const uint32_t expected[7] = {26u, 32u, 32u, 32u, 16u, 19u, 0u};
    uint32_t total = 0, centre = 0;
    for (uint32_t g = 0; g < 7u; ++g) { CHECK(KeptBy(g) == expected[g]); total += KeptBy(g); centre += KeptBy(g, true); }
    CHECK(total == 157u);
    CHECK(centre == 141u);                                                 // run a04: the centre alone keeps 141
    CHECK(!InView(view, MeshletBound(0), 0.f));                            // and meshlet 0 is not among them
    // a13: the invocation's number alone: every workgroup tests meshlets 0 to 31, and keeps workgroup 0's 26.
    CHECK(KeptBy(0) == 26u);
}

// =====================================================================================================================
// Step 9: meshlet 133's block, a vertex, a square
TRACE(step9)
{
    uint32_t meshlet = 133;                                     // from the payload, at this workgroup's slot
    uint32_t sphere = meshlet / 18, block = meshlet % 18;       // sphere 7, block 7
    CHECK(sphere == 7u && block == 7u);
    uint32_t i0 = (block / 6) * 4, j0 = (block % 6) * 4;        // the block starts at stack 4 and slice 4
    CHECK(i0 == 4u && j0 == 4u);
    uint32_t triangles = (i0 == 0 || i0 + 4 == 12) ? 28 : 32;   // 32: the block touches neither pole
    CHECK(triangles == 32u);
    uint32_t v = 13;                                            // vertex 13: row 13 / 5 = 2, column 13 % 5 = 3
    CHECK(v / 5u == 2u && v % 5u == 3u);
    uint32_t a = 1 * 5 + 2, b = a + 5, c = b + 1, d = a + 1;    // the square at row 1, column 2: a 7, b 12, c 13, d 8
    CHECK(a == 7u && b == 12u && c == 13u && d == 8u);
}

TRACE(byhand_step9)
{
    // question: meshlet 0's triangles, 28; meshlet 14's first stack, 8; the square at row 3, column 3: c is 24
    CHECK((0u / 6u) * 4u == 0u);
    CHECK((14u % 18u / 6u) * 4u == 8u && 8u + 4u == 12u);
    CHECK(3u * 5u + 3u + 5u + 1u == 24u);
    // a block's top row of squares loses its (a, b, d) at a pole: 4 fewer; the bottom row its (d, b, c)
    uint32_t top = 0, bottom = 0;
    for (uint32_t qi = 0; qi < 4u; ++qi)
        for (uint32_t qj = 0; qj < 4u; ++qj) { top += (qi != 0u) + 1u; bottom += 1u + (8u + qi + 1u != 12u); }
    CHECK(top == 28u && bottom == 28u);
    // The flat output: in the top four rows, the 12 inner vertices are each the first vertex of two triangles.
    uint32_t twice = 0;
    for (uint32_t v = 0; v < 25u; ++v)
    {
        uint32_t firsts = 0;
        for (uint32_t qi = 0; qi < 4u; ++qi)
            for (uint32_t qj = 0; qj < 4u; ++qj)
            {
                uint32_t a = qi * 5u + qj, d = a + 1u;
                firsts += (a == v) + (d == v);   // (a, b, d) starts at a; (d, b, c) at d
            }
        twice += firsts == 2u;
    }
    CHECK(twice == 12u);
}

// =====================================================================================================================
// Step 10: the launch, the stages, the push
TRACE(step10)
{
    MeshLimits limits = CoursesGpu();  //~
    uint32_t groups = (198 + 32 - 1) / 32;                          // 7 task workgroups: 224 invocations for 198 meshlets
    CHECK(groups == 7u && groups * 32u == 224u);
    GroupCount launch = SplitGroupCount(groups, limits, true);      // {7, 1, 1}: one row
    CHECK(launch.x == 7u && launch.y == 1u && launch.z == 1u);
    MeshPipelineStages stages{true, true, true, false};             // task, mesh, fragment; no vertex
    std::vector<std::string> problems = ValidateMeshStages(stages); // empty: these stages go together
    CHECK(problems.empty());
    VkShaderStageFlags push = PushConstantStages(stages);           // TASK | MESH | FRAGMENT, never VERTEX
    CHECK(push == (VK_SHADER_STAGE_TASK_BIT_EXT | VK_SHADER_STAGE_MESH_BIT_EXT | VK_SHADER_STAGE_FRAGMENT_BIT));
    size_t bytes = sizeof(View);                                    // 68: the matrix's 64 bytes, then the count's 4
    CHECK(bytes == 68u && offsetof(View, meshletCount) == 64u);
}

TRACE(byhand_step10)
{
    MeshPipelineStages withVertex{true, true, true, true};   // a24
    auto problems = ValidateMeshStages(withVertex);
    CHECK(problems.size() == 1u && problems[0] == "a vertex shader beside a task or mesh shader (VUID-VkGraphicsPipelineCreateInfo-pStages-02095)");
    CHECK(PushConstantStages(withVertex) == (VK_SHADER_STAGE_TASK_BIT_EXT | VK_SHADER_STAGE_MESH_BIT_EXT | VK_SHADER_STAGE_FRAGMENT_BIT));
    GroupCount meshLimits = SplitGroupCount(7u, CoursesGpu(), false);   // a22: the same on this GPU
    CHECK(meshLimits.x == 7u && meshLimits.y == 1u);
    CHECK(CoursesGpu().maxMeshOutputVertices >= 29u && CoursesGpu().maxMeshOutputPrimitives >= 34u);
    CHECK(198u / 32u == 6u);   // rounded down: 6 workgroups, meshlets 192 to 197 never tested
}

// =====================================================================================================================
// Step 11: one facet's light
TRACE(step11)
{
    glm::vec3 a{0.f, 1.f, 0.f}, b{0.f, 0.f, 0.f}, d{1.f, 1.f, 0.f};  // a square's top left, the point below it, the one right of it
    glm::vec3 normal = glm::normalize(glm::cross(b - a, d - a));     // (0, 0, 1): towards you, out of the page
    CHECK(normal == glm::vec3(0.f, 0.f, 1.f));
    glm::vec3 light{-0.4205f, 0.7476f, 0.5140f};                     // kLight, the README's: the way to the light
    float lit = 0.25f + 0.75f * std::max(glm::dot(normal, light), 0.f);  // 0.636: the dot product is the light's z, 0.514
    CHECK(glm::dot(normal, light) == light.z && light.z == 0.5140f && Near(lit, 0.636f, 0.001f));
    glm::vec3 colour = Tint(0) * lit;                                // meshlet 0's tint (1, 0.333, 0.333) times it: rgb(162, 54, 54)
    CHECK(Near(Tint(0).x, 1.f, 0.0005f) && Near(Tint(0).y, 0.333f, 0.0005f) && Near(Tint(0).z, 0.333f, 0.0005f));
    CHECK(Stored(colour.x) == 162 && Stored(colour.y) == 54 && Stored(colour.z) == 54);
}

TRACE(byhand_step11)
{
    glm::vec3 light{-0.4205f, 0.7476f, 0.5140f};
    CHECK(Near(0.25f + 0.75f * std::max(-0.3f, 0.f), 0.25f, 0.f));               // question: turned away, 0.25
    CHECK(Near(0.25f + 0.75f * std::max(glm::dot(light, light), 0.f), 1.f, 0.001f));   // question: facing the light, 1
    glm::vec3 a{0.f, 1.f, 0.f}, b{0.f, 0.f, 0.f}, d{1.f, 1.f, 0.f};
    CHECK(glm::normalize(glm::cross(d - a, b - a)).z == -1.f);                        // question: swapped, -1 (run a33)
}

// =====================================================================================================================
// Step 12: meshlet 130's cell
TRACE(step12)
{
    uint32_t meshlet = 130;                                         // workgroup 4's third meshlet
    uint32_t column = meshlet % 32, row = meshlet / 32;             // column 2, row 4
    CHECK(column == 2u && row == 4u);
    float x = 12.f + 6.f * column, y = 12.f + 6.f * row;            // pixel (24, 36): the cell's top left corner
    CHECK(x == 24.f && y == 36.f);
    float clipX = x / 256.f - 1.f, clipY = y / 256.f - 1.f;         // (-0.906, -0.859) in clip space
    CHECK(Near(clipX, -0.906f, 0.0005f) && Near(clipY, -0.859f, 0.0005f));
    float launched = 16.f / 32.f;                                   // workgroup 4 launched 16 mesh workgroups of 32
    CHECK(KeptBy(4) == 16u);
    glm::vec3 cell = glm::mix(glm::vec3(0.30f, 0.36f, 0.50f), glm::vec3(1.00f, 0.86f, 0.35f), launched);  // rgb(166, 156, 108)
    CHECK(Stored(cell.x) == 166 && Stored(cell.y) == 156 && Stored(cell.z) == 108);
}

TRACE(byhand_step12)
{
    CHECK(12u + 6u * (40u % 32u) + 2u == 62u && 12u + 6u * (40u / 32u) + 2u == 20u);   // By hand: (62, 20), a check's pixel
    CHECK(Stored(0.86f) == 219 && Stored(1.f) == 255 && Stored(0.35f) == 89);         // By hand: rgb(255, 219, 89)
    CHECK(25u + 4u == 29u && 32u + 2u == 34u);                                         // question: 29
    CHECK(Near((12.f + 6.f * 6.f) / 256.f - 1.f, -0.8125f, 0.f));                      // By hand: row 6, -0.8125
    CHECK(Stored(glm::mix(0.36f, 0.86f, 19.f / 32.f)) == 168);                         // workgroup 5's 19: rgb(182, 168, 105)
}

// =====================================================================================================================
// Step 13: the sky
TRACE(step13)
{
    VkClearColorValue sky{{0.62f, 0.78f, 0.92f, 1.f}};  // the clear colour: stored as rgb(158, 199, 235)
    CHECK(Stored(sky.float32[0]) == 158 && Stored(sky.float32[1]) == 199 && Stored(sky.float32[2]) == 235 && sky.float32[3] == 1.f);
}

// =====================================================================================================================
// Step 14: the scene's bytes
TRACE(step14)
{
    size_t bytes = sizeof(Scene);                     // 96: as many as the shaders' std140 block
    CHECK(bytes == 96u);
    size_t wind = offsetof(Scene, windDirection);     // 80: after the matrix's 64 bytes and the eye's 16
    CHECK(wind == 80u && offsetof(Scene, eye) == 64u && offsetof(Scene, windStrength) == 88u);
    size_t time = offsetof(Scene, time);              // 92: the last 4 bytes
    CHECK(time == 92u);
    float frame10 = 10 * 0.1f;                        // frame 10's time with --step 0.1: one second
    CHECK(Near(frame10, 1.f, 0.000001f));
}

TRACE(byhand_step14)
{
    CHECK(sizeof(SceneWithVec3) == 92u && offsetof(SceneWithVec3, windDirection) == 76u);   // run b16
    CHECK(offsetof(SceneWithVec3, windStrength) == 84u && offsetof(SceneWithVec3, time) == 88u);
}

// =====================================================================================================================
// Step 15: the plot at the camera's feet
TRACE(step15)
{
    uint32_t x = 40480, y = 1, width = 40960;                       // a workgroup's place in the launch, and a row's width
    uint32_t plot = x + y * width;                                  // 81440: column 160, row 254, at the camera's feet
    CHECK(plot == 81440u && plot % 320u == 160u && plot / 320u == 254u);
    glm::vec2 middle = PlotCorner(plot) + 0.25f;                    // (0.25, -0.75): the plot's middle on the ground
    CHECK(middle == glm::vec2(0.25f, -0.75f));
    float away = glm::distance(middle, glm::vec2(0.f, 1.f));        // 1.768: metres to the camera's place, (0, 1)
    CHECK(Near(away, 1.768f, 0.0005f));
    uint32_t lod = away < 8 ? 0 : away < 24 ? 1 : away < 56 ? 2 : 3; // 0, the finest
    CHECK(lod == 0u);
    uint32_t groups = lod == 3 ? 1 : 4 >> lod;                      // 4 mesh workgroups
    CHECK(groups == 4u);
}

TRACE(byhand_step15)
{
    CHECK(222u * 320u + 160u == 71200u && 71200u - 40960u == 30240u);         // questions: 71200, x 30240
    CHECK(Near(Away(71200u), 17.752f, 0.0005f) && Level(Away(71200u)) == 1u && (4u >> 1u) == 2u);   // question: 2
    CHECK(Near(Away(178u * 320u + 160u), 39.751f, 0.0005f) && Level(Away(178u * 320u + 160u)) == 2u);   // question: level 2
    CHECK(Level(Away(76u * 320u + 160u)) == 3u);                               // 90.75 m: the ground alone, 1 workgroup
    // The Deeper box: the tallest blade, 0.58 m, leans 0.52 m in the default wind's crest, 0.96 m with --strength 2.
    CHECK(Near(0.58f * (0.15f + 0.75f * 1.f * 1.f), 0.52f, 0.005f) && Near(0.58f * (0.15f + 0.75f * 2.f * 1.f), 0.96f, 0.005f));
    // b09: levels at 8, 16, 32: the 18 m plot level 2, the 40 m plot level 3
    auto level2 = [](float a) { return a < 8 ? 0u : a < 16 ? 1u : a < 32 ? 2u : 3u; };
    CHECK(level2(Away(71200u)) == 2u && level2(Away(178u * 320u + 160u)) == 3u);
    // b20: x alone, two rows of 40 960: both rows make plots 0 to 40 959, rows 0 to 127, 65 m and more from the camera
    CHECK(40959u / 320u == 127u && Away(127u * 320u + 160u) > 65.f && Away(127u * 320u + 160u) < 65.3f);
}

// =====================================================================================================================
// Step 16: what the plot's first mesh workgroup writes
TRACE(step16)
{
    uint32_t plot = 81440, column = plot % 320, row = plot / 320;   // column 160, row 254
    CHECK(column == 160u && row == 254u);
    bool first = true;                                              // gl_WorkGroupID.x is 0: the plot's first mesh workgroup
    bool onMap = first && column % 2 == 0 && row % 2 == 0;          // true: column and row both even
    CHECK(onMap);
    uint32_t vertices = (first ? 4 : 0) + (onMap ? 4 : 0);          // 8: the ground's 4 and the map pixel's 4
    CHECK(vertices == 8u);
    uint32_t px = 16 + column / 2, py = 16 + row / 2;               // pixel (96, 143): this plot's pixel of the map
    CHECK(px == 96u && py == 143u);
    float haze = 1 - std::exp(-0.00035f * 34 * 34);                 // 0.333: a third of the sky's colour at 34 m
    CHECK(Near(haze, 0.333f, 0.0005f));
}

TRACE(byhand_step16)
{
    CHECK(16u + 222u / 2u == 127u);                                         // By hand: (96, 127), plot (160, 222)
    CHECK(Near(1.f - std::exp(-0.00035f * 128.f * 128.f), 0.997f, 0.0005f));  // question: 0.997
    CHECK((161u % 2u != 0u) && 4u + 0u == 4u);                              // question: plot 81441, 4
}

// =====================================================================================================================
// Step 18: a blade's counts and numbers
TRACE(step18)
{
    uint32_t lod = 1;                                    // a plot 18 m away
    uint32_t pieces = 3 - std::min(lod, 2u);             // 2 pieces a blade
    CHECK(pieces == 2u);
    uint32_t vertices = 16 * (2 * pieces + 1) + 8;       // 88: 16 blades of 5, and the first workgroup's ground and pixel
    CHECK(vertices == 88u);
    uint32_t seed = (81440 * 64 + 17) * 4;               // blade 17 of plot 81440: its second workgroup's second blade
    CHECK(seed == 20848708u && 17u / 16u == 1u && 17u % 16u == 1u);
    float height = 0.28f + 0.30f * Random(seed + 2);     // 0.374 m: from 0.28 to 0.58, by the third number
    CHECK(Near(height, 0.374f, 0.0005f));
}

TRACE(byhand_step18)
{
    CHECK(16u * 7u + 8u == 120u && 16u * 5u + 4u == 84u);   // questions: 120 and 84, the layout's two numbers
    CHECK(2u * 2u - 1u == 3u);                              // question: 3 triangles a blade at level 1
    CHECK(3u * 16u == 48u);                                 // question: workgroup 3's first blade, 48
    CHECK(Near(1.f + 0.8f * 2.f, 2.6f, 0.00001f));
}

// =====================================================================================================================
// Step 19: the gust
TRACE(step19)
{
    glm::vec2 wind{std::cos(glm::radians(20.f)), std::sin(glm::radians(20.f))};  // the default wind's direction
    glm::vec2 place = 3.f * wind;                                                // a place 3 m downwind of (0, 0)
    float atFrame0 = 0.5f + 0.5f * std::sin(glm::dot(wind, place) * (6.2831853f / 12.f) - 0.f * 3.14159265f);  // 1: a crest
    CHECK(Near(atFrame0, 1.f, 0.00001f));
    float atFrame10 = 0.5f + 0.5f * std::sin(glm::dot(wind, place) * (6.2831853f / 12.f) - 1.f * 3.14159265f);  // 0: a trough
    CHECK(Near(atFrame10, 0.f, 0.00001f));
}

TRACE(byhand_step19)
{
    CHECK(Near(0.5f + 0.5f * std::sin(0.f), 0.5f, 0.f));    // question: 0.5
    CHECK(Near(0.15f + 0.75f * 1.f * 1.f, 0.9f, 0.00001f)); // question: 0.9 of the height
    CHECK(Near(12.f / 2.f, 6.f, 0.f));                      // question: 6 m a second
}

// =====================================================================================================================
// Step 17: the launch of two rows
TRACE(step17)
{
    MeshLimits limits = CoursesGpu();  //~
    uint32_t axis = std::min(limits.maxTaskWorkGroupCount[0], 65535u);  // 65535: this GPU's 65536, lowered to what Vulkan promises
    CHECK(axis == 65535u);
    limits.maxTaskWorkGroupCount[0] = axis;  //~
    GroupCount launch = SplitGroupCount(81920, limits, true);            // {40960, 2, 1}: the fewest rows that hold 81 920
    CHECK(launch.x == 40960u && launch.y == 2u && launch.z == 1u);
}

TRACE(byhand_step17)
{
    GroupCount uncapped = SplitGroupCount(81920u, CoursesGpu(), true);          // b24: the same on this GPU
    CHECK(uncapped.x == 40960u && uncapped.y == 2u);
    MeshLimits amd = CoursesGpu();
    amd.maxTaskWorkGroupCount[0] = 4294967295u; amd.maxTaskWorkGroupTotalCount = 4294967295u;
    GroupCount one = SplitGroupCount(81920u, amd, true);                        // the AMD GPU's figure: one row
    CHECK(one.x == 81920u && one.y == 1u);
    CHECK(81920u - 65536u == 16384u);
}
