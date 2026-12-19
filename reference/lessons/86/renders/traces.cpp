// Lesson 86's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 86 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Colour, Perspective and LookAt,
// DispatchFor, MipLevelCount, IsVisible, ValidatePredicate) and work the shaders' arithmetic as the READMEs give it.
// The scene's depth is made here as renders/model.py makes it (a ray through each pixel's centre against the
// occluders' boxes), and its pyramid of the farthest depths, so the By-hand answers and the questions are checked
// against the whole scene. What the apps do with each mistake is measured by renders/appvariants.py, not here.
#include <Commands/ConditionalRendering.hpp>
#include <Common/Colour.hpp>
#include <Common/Maths.hpp>
#include <Pipelines/Compute.hpp>
#include <Profiling/Queries.hpp>
#include <Resources/Image.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>

using namespace FRG::Commands;
using namespace FRG::Common;
using namespace FRG::Pipelines;
using namespace FRG::Profiling;
using namespace FRG::Resources;

static bool Near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }
static long Stored(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded

// The app's two structs, as Step 9 asks for them.
struct Box final
{
    glm::vec4 centre;
    glm::vec4 halfSize;
    glm::vec4 colour;
};
struct Draw final
{
    glm::mat4 viewProjection;
    uint32_t  mode;
};

// The README's scene (Apps/86a/README.md): the camera, the occluders for a wall of height H, the 24 buildings.
static glm::mat4 Camera() { return Perspective(glm::radians(50.f), 1.f, 4.f, 48.f) * LookAt({0.f, 2.2f, 14.f}, {0.f, 2.2f, 0.f}); }
struct Aabb { glm::vec3 lo, hi; };
static Aabb FromBox(glm::vec3 c, glm::vec3 h) { return {c - h, c + h}; }
static std::vector<Aabb> Occluders(float wall)
{
    std::vector<Aabb> o{FromBox({0.f, -0.5f, -10.f}, {40.f, 0.5f, 34.f}),
                        FromBox({-7.05f, wall / 2.f, 0.f}, {5.95f, wall / 2.f, 0.5f}),
                        FromBox({7.05f, wall / 2.f, 0.f}, {5.95f, wall / 2.f, 0.5f}),
                        FromBox({0.f, (3.2f + wall) / 2.f, 0.f}, {1.1f, (wall - 3.2f) / 2.f, 0.5f})};
    for (int m = 0; m < 9; ++m)
        o.push_back(FromBox({-8.f + 2.f * float(m), wall + 0.3f, 0.f}, {0.5f, 0.3f, 0.5f}));
    return o;
}
struct Building { float x, z, halfX, halfZ, height; uint32_t colour; };
static const std::array<Building, 24> kCity{{
    {-7.0f, -4.f, 1.2f, 1.0f, 2.4f, 0xC9B79Cu},   {-4.0f, -4.f, 1.2f, 1.0f, 3.0f, 0xA4583Fu},
    {-1.4f, -4.f, 1.0f, 1.0f, 2.6f, 0xD8C38Au},   {1.5f, -4.f, 1.0f, 1.0f, 2.2f, 0x7C8F6Au},
    {4.3f, -4.f, 0.8f, 0.8f, 8.0f, 0xE0D6C2u},    {7.0f, -4.f, 1.2f, 1.0f, 2.0f, 0xB98A8Au},
    {-7.5f, -9.f, 1.2f, 1.0f, 3.2f, 0x6F7F95u},   {-4.5f, -9.f, 0.8f, 0.8f, 9.6f, 0xD9C7A7u},
    {-2.4f, -9.f, 1.2f, 1.0f, 3.6f, 0x4FA3A5u},   {1.5f, -9.f, 1.0f, 1.0f, 3.4f, 0xC9B79Cu},
    {4.5f, -9.f, 1.2f, 1.0f, 2.6f, 0xA4583Fu},    {7.5f, -9.f, 1.2f, 1.0f, 3.0f, 0xD8C38Au},
    {-7.5f, -14.f, 0.8f, 0.8f, 11.0f, 0xCFC4B4u}, {-4.5f, -14.f, 1.2f, 1.0f, 3.0f, 0x7C8F6Au},
    {-1.5f, -14.f, 1.0f, 1.0f, 3.6f, 0xB98A8Au},  {1.5f, -14.f, 1.0f, 1.0f, 2.4f, 0x6F7F95u},
    {4.5f, -14.f, 0.6f, 0.6f, 1.4f, 0xC9B79Cu},   {7.5f, -14.f, 0.8f, 0.8f, 9.4f, 0xE0D6C2u},
    {-14.0f, -19.f, 0.6f, 0.6f, 1.6f, 0xA4583Fu},  {-4.5f, -19.f, 1.2f, 1.0f, 3.4f, 0xD8C38Au},
    {-1.5f, -19.f, 0.8f, 0.8f, 12.5f, 0xD9C7A7u}, {1.5f, -19.f, 1.0f, 1.0f, 2.8f, 0xA4583Fu},
    {0.0f, -27.f, 11.0f, 1.5f, 14.0f, 0x8A4B4Bu}, {-1.7f, 3.f, 0.5f, 0.5f, 1.7f, 0x3C6FB0u},
}};

// The occluders' depth, 512 x 512: a ray through each pixel's centre (model.py's), its nearest hit's depth, 1 for none.
static std::vector<float> DepthBuffer(float wall)
{
    const std::vector<Aabb> boxes = Occluders(wall);
    const glm::vec3 eye(0.f, 2.2f, 14.f);
    const float t = std::tan(glm::radians(25.f)), nearPlane = 4.f, farPlane = 48.f;
    std::vector<float> depth(512u * 512u, 1.f);
    for (int j = 0; j < 512; ++j)
        for (int i = 0; i < 512; ++i)
        {
            const glm::vec3 d(((i + 0.5f) / 512.f * 2.f - 1.f) * t, (1.f - (j + 0.5f) / 512.f * 2.f) * t, -1.f);
            float best = std::numeric_limits<float>::infinity();
            for (const Aabb& b : boxes)
            {
                float tn = -std::numeric_limits<float>::infinity(), tf = std::numeric_limits<float>::infinity();
                for (int a = 0; a < 3; ++a)
                {
                    if (d[a] == 0.f)
                    {
                        if (eye[a] < b.lo[a] || eye[a] > b.hi[a]) { tn = 1.f; tf = 0.f; }
                        continue;
                    }
                    const float t0 = (b.lo[a] - eye[a]) / d[a], t1 = (b.hi[a] - eye[a]) / d[a];
                    tn = std::max(tn, std::min(t0, t1));
                    tf = std::min(tf, std::max(t0, t1));
                }
                if (tn <= tf && tf > nearPlane)
                    best = std::min(best, std::max(tn, nearPlane));
            }
            if (best < farPlane)
                depth[j * 512 + i] = farPlane * (best - nearPlane) / (best * (farPlane - nearPlane));
        }
    return depth;
}
// Eight levels, 256 x 256 to 2 x 2, each texel the farthest of the four under it.
static std::vector<std::vector<float>> Pyramid(const std::vector<float>& depth)
{
    std::vector<std::vector<float>> levels;
    std::vector<float> cur = depth;
    int side = 512;
    for (int l = 0; l < 8; ++l)
    {
        const int half = side / 2;
        std::vector<float> next(half * half);
        for (int y = 0; y < half; ++y)
            for (int x = 0; x < half; ++x)
                next[y * half + x] = std::max({cur[(2 * y) * side + 2 * x], cur[(2 * y) * side + 2 * x + 1],
                                               cur[(2 * y + 1) * side + 2 * x], cur[(2 * y + 1) * side + 2 * x + 1]});
        levels.push_back(next);
        cur = next;
        side = half;
    }
    return levels;
}
static float At(const std::vector<std::vector<float>>& p, int level, int x, int y) { return p[level][y * (256 >> level) + x]; }

// cull.comp's arithmetic for one building, with a choice of reading only the first texel.
struct Verdict { glm::vec2 low, high; float nearest; glm::ivec2 first, last; int level; float farthest; bool culled; };
static Verdict Test(const std::vector<std::vector<float>>& p, int b, bool firstOnly = false)
{
    const Building& k = kCity[b];
    const glm::vec3 c(k.x, k.height * 0.5f, k.z), h(k.halfX, k.height * 0.5f, k.halfZ);
    const glm::mat4 m = Camera();
    Verdict v{glm::vec2(1e9f), glm::vec2(-1e9f), 1.f, {}, {}, 0, 0.f, false};
    for (int corner = 0; corner < 8; ++corner)
    {
        const glm::vec3 s((corner & 1) ? 1.f : -1.f, (corner & 2) ? 1.f : -1.f, (corner & 4) ? 1.f : -1.f);
        const glm::vec4 clip = m * glm::vec4(c + s * h, 1.f);
        const glm::vec3 ndc = glm::vec3(clip) / clip.w;
        const glm::vec2 pixel = (glm::vec2(ndc) * 0.5f + 0.5f) * 512.f;
        v.low = glm::min(v.low, pixel);
        v.high = glm::max(v.high, pixel);
        v.nearest = std::min(v.nearest, ndc.z);
    }
    v.first = glm::clamp(glm::ivec2(glm::floor(v.low / 2.f)), glm::ivec2(0), glm::ivec2(255));
    v.last = glm::clamp(glm::ivec2(glm::floor(v.high / 2.f)), glm::ivec2(0), glm::ivec2(255));
    while (((v.last.x >> v.level) - (v.first.x >> v.level)) > 1 || ((v.last.y >> v.level) - (v.first.y >> v.level)) > 1)
        ++v.level;
    const int x1 = firstOnly ? v.first.x >> v.level : v.last.x >> v.level;
    const int y1 = firstOnly ? v.first.y >> v.level : v.last.y >> v.level;
    for (int y = v.first.y >> v.level; y <= y1; ++y)
        for (int x = v.first.x >> v.level; x <= x1; ++x)
            v.farthest = std::max(v.farthest, At(p, v.level, x, y));
    v.culled = v.nearest > v.farthest;
    return v;
}
static const std::vector<std::vector<float>>& ScenePyramid()
{
    static const std::vector<std::vector<float>> p = Pyramid(DepthBuffer(5.f));
    return p;
}

// =====================================================================================================================
// Step 8: the sky
TRACE(step8)
{
    Colour sky = Colour::FromHex(0x1B2440);         // sky: r 0.106, g 0.141, b 0.251: each byte over 255
    CHECK(Near(sky.r, 0.106f, 0.0005f) && Near(sky.g, 0.141f, 0.0005f) && Near(sky.b, 0.251f, 0.0005f));
    VkClearColorValue clear = sky.AsClearColor();   // clear.float32: 0.106, 0.141, 0.251, 1: stored as 27, 36, 64
    CHECK(clear.float32[0] == sky.r && clear.float32[1] == sky.g && clear.float32[2] == sky.b && clear.float32[3] == 1.f);
    CHECK(Stored(clear.float32[0]) == 27 && Stored(clear.float32[1]) == 36 && Stored(clear.float32[2]) == 64);
}

// =====================================================================================================================
// Step 9: one box, and the camera
TRACE(step9)
{
    Box house{{7.5f, 1.5f, -9.f, 1.f}, {1.2f, 1.5f, 1.f, 0.f}, {0.847f, 0.765f, 0.541f, 1.f}};  // building 11: D8C38A, a 1: a building
    CHECK(house.centre.x == kCity[11].x && house.centre.y == kCity[11].height / 2.f && house.centre.z == kCity[11].z);
    CHECK(house.halfSize.x == kCity[11].halfX && house.halfSize.y == kCity[11].height / 2.f && house.halfSize.z == kCity[11].halfZ);
    CHECK(Near(house.colour.r, Colour::FromHex(0xD8C38A).r, 0.0005f) && Near(house.colour.b, Colour::FromHex(0xD8C38A).b, 0.0005f));
    CHECK(Near(house.colour.g, Colour::FromHex(0xD8C38A).g, 0.0005f) && kCity[11].colour == 0xD8C38Au);
    glm::mat4 camera = Perspective(glm::radians(50.f), 1.f, 4.f, 48.f)
                       * LookAt({0.f, 2.2f, 14.f}, {0.f, 2.2f, 0.f});                       // the README's eye and target
    glm::vec4 corner = camera * glm::vec4(6.3f, 3.f, -8.f, 1.f);   // house's front top left corner: centre - half x, + half y, + half z
    CHECK(6.3f == 7.5f - 1.2f && 3.f == 1.5f + 1.5f && -8.f == -9.f + 1.f);
    glm::vec3 ndc = glm::vec3(corner) / corner.w;                 // x 0.614, y -0.078, depth 0.8926
    CHECK(Near(ndc.x, 0.614f, 0.0005f) && Near(ndc.y, -0.078f, 0.0005f) && Near(ndc.z, 0.8926f, 0.00005f));
    glm::vec4 wall = camera * glm::vec4(0.f, 2.2f, 0.5f, 1.f);    // the wall's front face, straight ahead, 13.5 from the eye
    CHECK(Near(14.f - 0.5f, 13.5f, 0.f));
    float wallDepth = wall.z / wall.w;                            // 0.7677: less than 0.8926, nearer
    CHECK(Near(wallDepth, 0.7677f, 0.00005f) && wallDepth < ndc.z);
}

// The By-hand answers: the sizes of Box and Draw; the depth turned round; the table of boxes.
TRACE(byhand_step9)
{
    CHECK(sizeof(Box) == 48u && sizeof(glm::vec4) == 16u);
    CHECK(offsetof(Draw, mode) == 64u && sizeof(Draw) == 68u);
    CHECK(Occluders(5.f).size() == 13u && kCity.size() == 24u && 13u + 24u == 37u);
    // Cleared to 0 with LESS: no depth in 0 to 1 is less than 0.
    CHECK(!(0.f < 0.f) && !(0.7677f < 0.f));
}

// =====================================================================================================================
// Step 10: one group's piece of the gate
TRACE(step10)
{
    float under[4] = {0.7677f, 0.7677f, 1.f, 0.7677f};                      // four depth texels: three of the wall, one through the gate
    float farthest = std::max({under[0], under[1], under[2], under[3]});    // 1: the far plane, seen through the gate
    CHECK(farthest == 1.f);
    glm::ivec2 texel(100, 60);                                               // one invocation's texel of level 0
    glm::ivec2 cell(texel.x % 8, texel.y % 8);                               // (4, 4): its place in the group
    CHECK(cell == glm::ivec2(4, 4));
    int slot = cell.y * 8 + cell.x;                                          // 36
    CHECK(slot == 36);
    int stride = 1 << (2 - 1);                                               // 2: the tree's step 2
    CHECK(stride == 2);
    bool keeps = cell.x % (2 * stride) == 0 && cell.y % (2 * stride) == 0;   // true: 4 is a multiple of 4
    CHECK(keeps);
    int last = slot + 8 * stride + stride;                                   // 54: it reads slots 36, 38, 52 and 54
    CHECK(last == 54 && slot + stride == 38 && slot + 8 * stride == 52);
    glm::ivec2 above(texel.x >> 2, texel.y >> 2);                            // (25, 15): where it writes, in level 2
    CHECK(above == glm::ivec2(25, 15));
}

// The four questions, and the sizes and counts the step's text gives.
TRACE(byhand_step10)
{
    DispatchSize first = DispatchFor({256, 256, 1}, {8, 8, 1});
    CHECK(first.x == 32u && first.y == 32u && 32 * 32 * 64 == 65536 && 256 * 256 == 65536);   // question 1
    CHECK(36 + 8 * 2 + 2 == 54);                                                               // question 2
    CHECK((100 >> 2) == 25 && (60 >> 2) == 15 && 100 / 8 == 12 && 60 / 8 == 7 && (96 >> 2) == 24 && (103 >> 2) == 25);   // question 3
    DispatchSize second = DispatchFor({16, 16, 1}, {8, 8, 1});
    CHECK(second.x == 2u && second.y == 2u && second.x * second.y == 4u);                       // question 4
    CHECK((256 >> 4) == 16 && (256 >> 5) == 8 && (256 >> 6) == 4 && (256 >> 7) == 2);
    CHECK(MipLevelCount({256, 256}) == 9u);                                                    // the chain stops one short: 8
    CHECK(64 * sizeof(float) == 256u);                                                         // the tree's 256 bytes
    // The pyramid of the scene: the farthest of four keeps the gate; the nearest loses it (run a01's mistake).
    const auto& p = ScenePyramid();
    CHECK(At(p, 7, 0, 0) == 1.f && At(p, 7, 1, 1) == 1.f);
    CHECK(At(p, 4, 7, 6) == 1.f);
}

// =====================================================================================================================
// Step 11: one pixel of the second panel
TRACE(step11)
{
    glm::vec2 pixel(250.5f, 423.5f);                       // a fragment's gl_FragCoord: the check "Level 4 keeps the top of the gate"
    glm::vec2 inPanel = pixel - glm::vec2(192.f, 372.f);   // (58.5, 51.5): from the second panel's corner
    CHECK(inPanel == glm::vec2(58.5f, 51.5f));
    glm::vec2 coordinate = inPanel / 128.f;                // (0.457, 0.402)
    CHECK(Near(coordinate.x, 0.457f, 0.0005f) && Near(coordinate.y, 0.402f, 0.0005f));
    float level = 2.f + 2.f * 1.f;                         // 4: first_level plus twice the panel's number
    CHECK(level == 4.f);
    glm::ivec2 texelOfLevel(coordinate * 16.f);            // (7, 6): level 4 is 16 by 16, covering columns 224 to 255, rows 192 to 223
    CHECK(texelOfLevel == glm::ivec2(7, 6) && 7 * 32 == 224 && 6 * 32 == 192 && (256 >> 4) == 16);
    float depth = 1.f;                                     // the farthest there: the gate, under the lintel
    CHECK(At(ScenePyramid(), 4, 7, 6) == depth);
    glm::vec3 colour = glm::mix(glm::vec3(0.05f, 0.07f, 0.15f), glm::vec3(1.f, 0.93f, 0.75f),
                                depth * depth * depth * depth);   // (1, 0.93, 0.75): stored as 255, 237, 191
    CHECK(Stored(colour.r) == 255 && Stored(colour.g) == 237 && Stored(colour.b) == 191);
}

// The third panel's two checks: level 6, texels (0, 2) and (1, 2).
TRACE(byhand_step11)
{
    const auto& p = ScenePyramid();
    glm::ivec2 a(glm::vec2(382.5f - 352.f, 452.5f - 372.f) / 128.f * 4.f), b(glm::vec2(400.5f - 352.f, 452.5f - 372.f) / 128.f * 4.f);
    CHECK(a == glm::ivec2(0, 2) && b == glm::ivec2(1, 2));
    CHECK(Near(At(p, 6, 0, 2), 0.7677f, 0.00005f) && At(p, 6, 1, 2) == 1.f);
    const float d = At(p, 6, 0, 2), t = d * d * d * d;
    CHECK(Near(t, 0.347f, 0.0005f));
    glm::vec3 c = glm::mix(glm::vec3(0.05f, 0.07f, 0.15f), glm::vec3(1.f, 0.93f, 0.75f), t);
    CHECK(Stored(c.r) == 97 && Stored(c.g) == 94 && Stored(c.b) == 91);
}

// =====================================================================================================================
// Step 12: building 11
TRACE(step12)
{
    const Verdict v11 = Test(ScenePyramid(), 11);   //~
    glm::vec2 low(400.11f, 236.04f), high(473.10f, 310.90f);   // building 11's rectangle in pixels, from its eight corners
    CHECK(Near(v11.low.x, low.x, 0.005f) && Near(v11.low.y, low.y, 0.005f) && Near(v11.high.x, high.x, 0.005f) && Near(v11.high.y, high.y, 0.005f));
    float nearest = 0.8926f;                                    // the least of the eight depths
    CHECK(Near(v11.nearest, nearest, 0.00005f));
    glm::ivec2 first = glm::clamp(glm::ivec2(glm::floor(low / 2.f)), glm::ivec2(0), glm::ivec2(255));    // (200, 118)
    CHECK(first == glm::ivec2(200, 118) && first == v11.first);
    glm::ivec2 last = glm::clamp(glm::ivec2(glm::floor(high / 2.f)), glm::ivec2(0), glm::ivec2(255));    // (236, 155)
    CHECK(last == glm::ivec2(236, 155) && last == v11.last);
    int level = 0;
    while ((last.x >> level) - (first.x >> level) > 1 || (last.y >> level) - (first.y >> level) > 1)
        ++level;                                                // 5: texels (6, 3) to (7, 4), each 64 pixels wide
    CHECK(level == 5 && level == v11.level && (first.x >> 5) == 6 && (first.y >> 5) == 3 && (last.x >> 5) == 7 && (last.y >> 5) == 4);
    CHECK(512 / (256 >> 5) == 64);
    float farthest = 0.7677f;                                   // all four hold the wall alone
    CHECK(Near(v11.farthest, farthest, 0.00005f));
    CHECK(Near(At(ScenePyramid(), 5, 6, 3), farthest, 0.00005f) && Near(At(ScenePyramid(), 5, 7, 4), farthest, 0.00005f));
    bool culled = nearest > farthest;                           // true: behind everything there
    CHECK(culled && v11.culled);
}

// The questions and the By-hand answers: every verdict, the hall, the shed, the groups, the first texel alone.
TRACE(byhand_step12)
{
    const auto& p = ScenePyramid();
    std::vector<int> culled;
    for (int b = 0; b < 24; ++b)
        if (Test(p, b).culled) culled.push_back(b);
    CHECK((culled == std::vector<int>{5, 6, 10, 11, 16, 18}));   // the model's answer, and the GPU's (versus.out)
    const Verdict hall = Test(p, 1);
    CHECK(hall.first == glm::ivec2(44, 115) && hall.last == glm::ivec2(87, 163) && hall.level == 6 && !hall.culled);   // question 1
    CHECK(((87 >> 5) - (44 >> 5)) == 1 && ((163 >> 5) - (115 >> 5)) == 2 && (163 >> 6) == 2 && (115 >> 6) == 1);
    CHECK(Near(hall.low.x, 88.1f, 0.05f) && Near(hall.low.y, 230.2f, 0.05f) && Near(hall.high.x, 175.1f, 0.05f) && Near(hall.high.y, 327.0f, 0.06f));
    const Verdict shed = Test(p, 18);
    CHECK(shed.first == glm::ivec2(4, 132) && shed.last == glm::ivec2(18, 146) && shed.level == 4 && shed.culled);   // question 2
    CHECK(Near(shed.low.x, 8.6f, 0.05f) && Near(shed.low.y, 265.8f, 0.05f) && Near(shed.high.x, 37.1f, 0.05f) && Near(shed.high.y, 293.3f, 0.05f));
    CHECK((18 >> 3) == 2 && (4 >> 3) == 0 && 512 / (256 >> 4) == 32);
    DispatchSize groups = DispatchFor({24, 1, 1}, {16, 1, 1});
    CHECK(groups.x == 2u && groups.x * 16u - 24u == 8u);                                     // question 3
    // a03: the first texel alone culls building 8, seen through the gate.
    CHECK(!Test(p, 8).culled && Test(p, 8, true).culled && Test(p, 8).level == 5);
    // a05: one texel each way. A rectangle across the picture's middle (texel 128 of level 0) spans two texels at every
    // level up to 7, so the search reaches level 8, which is not there: culled on the GPU (appvariants.out, a05).
    std::vector<int> across, apart, culledA05;
    for (int b = 0; b < 24; ++b)
    {
        const Verdict v = Test(p, b);
        int l = 0;
        while (l < 8 && ((v.last.x >> l) != (v.first.x >> l) || (v.last.y >> l) != (v.first.y >> l))) ++l;
        const bool crosses = (v.first.x >> 7) != (v.last.x >> 7) || (v.first.y >> 7) != (v.last.y >> 7);
        CHECK(crosses == (l == 8));
        if (crosses) { across.push_back(b); culledA05.push_back(b); continue; }
        apart.push_back(b);
        if (v.nearest > At(p, l, v.first.x >> l, v.first.y >> l)) culledA05.push_back(b);
    }
    CHECK(across.size() == 19u && (apart == std::vector<int>{3, 5, 16, 18, 23}));
    // appvariants.out, a05: "the pyramid kept 2 of 24 buildings; culled: 0 1 2 4 5 ... 22": 3 and 23 kept.
    CHECK((culledA05 == std::vector<int>{0, 1, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22}));
    // a02: the top level keeps everything.
    for (int b = 0; b < 24; ++b) CHECK(At(p, 7, 0, 0) == 1.f && At(p, 7, 1, 0) == 1.f && At(p, 7, 0, 1) == 1.f && At(p, 7, 1, 1) == 1.f);
}

// =====================================================================================================================
// Step 13: the stripes
TRACE(step13)
{
    glm::vec2 pixel(446.5f, 250.5f);                    // "A house behind the wall is culled": building 11's place
    float along = std::fmod(pixel.x + pixel.y, 8.f);    // 1: below 3, a stripe, drawn (0.93, 0.18, 0.14): 237, 46, 36
    CHECK(along == 1.f && Stored(0.93f) == 237 && Stored(0.18f) == 46 && Stored(0.14f) == 36);
    glm::vec2 other(448.5f, 250.5f);
    float next = std::fmod(other.x + other.y, 8.f);     // 3: not below 3, discarded: the wall shows between the stripes
    CHECK(next == 3.f && !(next < 3.f));
    glm::vec4 away(0.f, 0.f, 2.f, 1.f);                 // a vertex of a building not in this draw: depth 2, beyond the far plane's 1
    CHECK(away.z / away.w == 2.f && away.z / away.w > 1.f);
}

// The shed's check at (16, 280) is on a stripe too.
TRACE(byhand_step13)
{
    CHECK(std::fmod(16.5f + 280.5f, 8.f) == 1.f);
}

// =====================================================================================================================
// Step 14: the same sky
TRACE(step14)
{
    Colour sky = Colour::FromHex(0x1B2440);   // the same sky: stored as 27, 36, 64
    CHECK(Stored(sky.r) == 27 && Stored(sky.g) == 36 && Stored(sky.b) == 64);
}

// =====================================================================================================================
// Step 15: the sentry box's front face
TRACE(step15)
{
    glm::vec3 sun(-0.4f, 0.8f, 0.45f);                                    // the README's, towards the light
    glm::vec3 front(0.f, 0.f, 1.f);                                       // the normal of a face turned to the eye
    float light = 0.55f + 0.45f * std::max(glm::dot(front, sun), 0.f);    // 0.7525
    CHECK(Near(light, 0.7525f, 0.00001f));
    glm::vec3 blue = Colour::FromHex(0x3C6FB0).AsVec3() * light;          // (0.177, 0.328, 0.519): stored as 45, 84, 132
    CHECK(Near(blue.r, 0.177f, 0.0005f) && Near(blue.g, 0.328f, 0.0005f) && Near(blue.b, 0.519f, 0.0005f));
    CHECK(Stored(blue.r) == 45 && Stored(blue.g) == 84 && Stored(blue.b) == 132 && kCity[23].colour == 0x3C6FB0u);
}

// Both faces drawn: both counts double.
TRACE(byhand_step15)
{
    CHECK(2 * 5238 == 10476 && double(10476) / 10476 == double(5238) / 5238);
}

// =====================================================================================================================
// Step 16: building 17, the faint tower
TRACE(step16)
{
    std::optional<uint64_t> seen = 411, all = 7528;              // query 34 and query 35: 2 × 17 and 2 × 17 + 1
    CHECK(2 * 17 == 34 && 2 * 17 + 1 == 35);
    bool visible = IsVisible(seen, 1);                           // true: 411 is not below the threshold, 1
    CHECK(visible);
    float share = float(*seen) / float(*all);                    // 0.0546: about a twentieth of it is seen
    CHECK(Near(share, 0.0546f, 0.00005f));
    glm::vec3 violet(0.38f, 0.12f, 0.50f), orange(0.95f, 0.45f, 0.15f);
    glm::vec3 heat = glm::mix(violet, orange, share / 0.5f);     // (0.442, 0.156, 0.462): stored as 113, 40, 118
    CHECK(Near(heat.r, 0.442f, 0.0005f) && Near(heat.g, 0.156f, 0.0005f) && Near(heat.b, 0.462f, 0.0005f));
    CHECK(Stored(heat.r) == 113 && Stored(heat.g) == 40 && Stored(heat.b) == 118);
    bool none = IsVisible(std::optional<uint64_t>(0), 1);        // false: 0 samples seen, hidden
    CHECK(!none);
}

// The table, the threshold of 500, and no answer.
TRACE(byhand_step16)
{
    const glm::vec3 violet(0.38f, 0.12f, 0.50f), orange(0.95f, 0.45f, 0.15f), yellow(1.f, 0.95f, 0.60f);
    const float s4 = 3572.f / 15450.f;
    CHECK(Near(s4, 0.2312f, 0.00005f) && Near(s4 / 0.5f, 0.462f, 0.0005f) && Near(0.0546f / 0.5f, 0.109f, 0.0005f));
    const glm::vec3 h4 = glm::mix(violet, orange, s4 / 0.5f);
    CHECK(Stored(h4.r) == 164 && Stored(h4.g) == 70 && Stored(h4.b) == 86);
    const glm::vec3 h23 = glm::mix(orange, yellow, (1.f - 0.5f) / 0.5f);
    CHECK(Stored(h23.r) == 255 && Stored(h23.g) == 242 && Stored(h23.b) == 153);
    CHECK(!IsVisible(std::optional<uint64_t>(411), 500) && IsVisible(std::nullopt, 1));
}

// =====================================================================================================================
// Step 17: tile 11
TRACE(step17)
{
    uint32_t tile = 11;                                                // gl_InstanceIndex: building 11's tile
    glm::vec2 origin(68.f + 64.f * (tile % 6), 376.f + 32.f * (tile / 6));   // (388, 408): column 5, row 1
    CHECK(origin == glm::vec2(388.f, 408.f) && tile % 6 == 5u && tile / 6 == 1u);
    glm::vec2 corner = origin + glm::vec2(1.f, 1.f) * glm::vec2(56.f, 24.f); // (444, 432): its far corner
    CHECK(corner == glm::vec2(444.f, 432.f));
    glm::vec2 clip = corner / 256.f - 1.f;                             // (0.734, 0.6875): gl_Position's x and y
    CHECK(Near(clip.x, 0.734f, 0.0005f) && clip.y == 0.6875f);
}

// The tile the check at (416, 452) reads.
TRACE(byhand_step17)
{
    CHECK(Near((416.f - 68.f) / 64.f, 5.44f, 0.005f) && (452.f - 376.f) / 32.f == 2.375f && 2 * 6 + 5 == 17);
    CHECK(416 >= 68 + 64 * 5 && 416 < 68 + 64 * 5 + 56 && 452 >= 376 + 32 * 2 && 452 < 376 + 32 * 2 + 24);
    // The board: the README's (60, 368) to (452, 504), 392 by 136, 8 pixels round the 6 by 4 tiles.
    CHECK(452 - 60 == 392 && 504 - 368 == 136 && 68 - 60 == 8 && 376 - 368 == 8);
    CHECK(452 - (68 + 64 * 5 + 56) == 8 && 504 - (376 + 32 * 3 + 24) == 8 && 24 / 6 == 4);
}

// =====================================================================================================================
// Step 18: the predicates' places
TRACE(step18)
{
    VkBufferUsageFlags usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT;
    VkDeviceSize size = 24 * 4;                                      // 96 bytes: 24 values of 32 bits
    CHECK(size == 96u);
    std::vector<std::string> fine = ValidatePredicate(usage, size, 17 * 4, true);   // empty: building 17's, at byte 68
    CHECK(fine.empty() && 17 * 4 == 68);
    std::vector<std::string> bad = ValidatePredicate(VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT, size, 68, true);
                                                                     // one problem: the copy needs transfer destination usage
    CHECK(bad.size() == 1u && bad[0].find("VK_BUFFER_USAGE_TRANSFER_DST_BIT") != std::string::npos);
}

// Every building's place passes.
TRACE(byhand_step18)
{
    const VkBufferUsageFlags usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT;
    for (uint32_t b = 0; b < 24u; ++b)
        CHECK(ValidatePredicate(usage, 96, b * 4u, true).empty());
}
