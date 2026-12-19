// Lesson 97's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 97 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Lesson 49's conversions and
// FindFormat, Lesson 94's ResolveExtent, Common::MakeSphere, Common::Colour) and work the apps' arithmetic as the
// READMEs and the answer give it (BuildGems, Shade, IdColour, the bars, OctEncode and OctDecode, Hammered, the frame,
// the measurement). What the apps do with each mistake is measured by renders/appvariants.py, not here: the byhand_
// traces check the arithmetic of the By-hand answers and the @question numbers. The worst angles, 0.0215, 0.3777,
// 0.9269 and 0.0036 degrees, are what the reference app logs (renders/appvariants.out); byhand_step18 works the same
// measurement here and checks that it agrees.
#include <Common/Colour.hpp>
#include <Common/CpuRandom.hpp>
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <Formats/FormatTable.hpp>
#include <Formats/Formats.hpp>
#include <FrameGraph/RenderTargets.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static long Byte(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded

// The apps' public structs, as Steps 9, 10 and 14 ask for them.
struct Gems
{
    struct Facet
    {
        glm::vec4 normal;
        glm::vec4 albedo;
    };
    struct Counts
    {
        uint32_t samples;
        uint32_t bytesPerSample;
    };
};
struct Copper
{
    struct Scene
    {
        glm::mat4 viewProjection;
        float     dimples;
    };
};

// ---- App A: the README's tray (Apps/97a/README.md), copied ----
static void AppendTriangle(glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 centre, glm::vec3 colour,
                           std::vector<glm::vec3>& corners, std::vector<Gems::Facet>& facets)
{
    glm::vec3 normal = glm::normalize(glm::cross(b - a, c - a));
    if (glm::dot(normal, (a + b + c) / 3.f - centre) < 0.f)
    {
        std::swap(b, c);
        normal = -normal;
    }
    corners.insert(corners.end(), {a, b, c});
    facets.push_back({glm::vec4{normal, 0.f}, glm::vec4{colour, 1.f}});
}

static void AppendGem(glm::vec3 centre, float radius, const glm::mat3& turn, glm::vec3 colour, uint32_t sides,
                      std::vector<glm::vec3>& corners, std::vector<Gems::Facet>& facets)
{
    const auto ring = [&](uint32_t i, float r, float y) {
        const float angle = 2.f * Common::kPi * static_cast<float>(i % sides) / static_cast<float>(sides);
        return centre + turn * (radius * glm::vec3{r * std::cos(angle), y, r * std::sin(angle)});
    };
    const auto table  = [&](uint32_t i) { return ring(i, 0.55f, 0.42f); };
    const auto girdle = [&](uint32_t i) { return ring(i, 1.00f, 0.12f); };
    const glm::vec3 point = centre + turn * (radius * glm::vec3{0.f, -0.90f, 0.f});
    for (uint32_t i = 0u; i < sides; ++i)
    {
        if (i >= 1u && i + 1u < sides)
            AppendTriangle(table(0u), table(i), table(i + 1u), centre, colour, corners, facets);
        AppendTriangle(table(i), girdle(i), girdle(i + 1u), centre, colour, corners, facets);
        AppendTriangle(table(i), girdle(i + 1u), table(i + 1u), centre, colour, corners, facets);
        AppendTriangle(girdle(i), point, girdle(i + 1u), centre, colour, corners, facets);
    }
}

static void BuildGems(uint32_t seed, std::vector<glm::vec3>& corners, std::vector<Gems::Facet>& facets)
{
    constexpr std::array<glm::vec3, 7> kColours{{
        {0.85f, 0.92f, 1.00f},
        {0.86f, 0.10f, 0.22f}, {0.98f, 0.62f, 0.12f}, {0.10f, 0.72f, 0.38f},
        {0.13f, 0.33f, 0.92f}, {0.62f, 0.30f, 0.88f}, {0.15f, 0.80f, 0.85f},
    }};
    Common::CpuRandom random(seed);
    for (uint32_t gem = 0u; gem < 7u; ++gem)
    {
        const float yaw   = random.Range(-0.45f, 0.45f);
        const float pitch = 0.5f * Common::kPi + random.Range(-0.45f, 0.45f);
        const float spin  = random.Range(0.f, 2.f * Common::kPi);
        glm::mat4 turn{1.f};
        turn = glm::rotate(turn, yaw, glm::vec3{0.f, 1.f, 0.f});
        turn = glm::rotate(turn, pitch, glm::vec3{1.f, 0.f, 0.f});
        turn = glm::rotate(turn, spin, glm::vec3{0.f, 1.f, 0.f});
        if (gem == 0u)
        {
            AppendGem({0.f, 0.f, 0.f}, 0.95f, glm::mat3{turn}, kColours[gem], 10u, corners, facets);
            continue;
        }
        const float around = Common::kPi / 6.f + Common::kPi / 3.f * static_cast<float>(gem - 1u);
        AppendGem({1.55f * std::cos(around), 1.55f * std::sin(around), -0.5f}, 0.62f, glm::mat3{turn}, kColours[gem], 8u,
                  corners, facets);
    }
}

// ---- App A's shaders' arithmetic, in C++ (the README's Shade and IdColour) ----
static const Common::Colour kVelvet{0.035f, 0.020f, 0.070f, 1.f};
static const glm::vec3 kVelvetRgb{0.035f, 0.020f, 0.070f};
static glm::vec3 Shade(glm::vec3 albedo, glm::vec3 n)
{
    const glm::vec3 light = glm::normalize(glm::vec3(0.35f, 0.55f, 0.75f));
    const glm::vec3 half  = glm::normalize(light + glm::vec3(0.f, 0.f, 1.f));
    const float diffuse = std::max(glm::dot(n, light), 0.f);
    const float glint   = std::pow(std::max(glm::dot(n, half), 0.f), 48.f);
    return albedo * (0.10f + 0.90f * diffuse) + glm::vec3(1.00f, 0.97f, 0.90f) * 0.8f * glint;
}
static glm::vec3 IdColour(uint32_t id)
{
    const uint32_t h = id * 2654435761u;
    return glm::vec3(float((h >> 8) & 255u), float((h >> 16) & 255u), float((h >> 24) & 255u)) / 255.f;
}
// The bar of lighting.frag and resolve.frag: is the texel at x on the bar's colour?
static bool OnBar(uint32_t x, uint32_t samples, uint32_t bytesPerSample)
{
    const uint32_t along = x - 8u, perSample = 4u * bytesPerSample;
    return along < perSample * samples && along % perSample != 0u;
}

// ---- App B: the ways, and the answer's CPU functions (Copper.cpp), in doubles ----
struct Way final
{
    const char* name;
    VkFormat    format;
    bool        octahedral;
    uint32_t    bits;
};
static constexpr std::array<Way, 4> kWays{{
    {"x, y, z in 16-bit floats", VK_FORMAT_R16G16B16A16_SFLOAT, false, 0u},
    {"x, y, z in 8 bits", VK_FORMAT_R8G8B8A8_UNORM, false, 8u},
    {"octahedral in 8 bits", VK_FORMAT_R8G8_UNORM, true, 8u},
    {"octahedral in 16 bits", VK_FORMAT_R16G16_UNORM, true, 16u},
}};
static glm::dvec2 OctEncode(glm::dvec3 n)
{
    n /= std::abs(n.x) + std::abs(n.y) + std::abs(n.z);
    if (n.z < 0.0)
        return {(1.0 - std::abs(n.y)) * (n.x >= 0.0 ? 1.0 : -1.0), (1.0 - std::abs(n.x)) * (n.y >= 0.0 ? 1.0 : -1.0)};
    return {n.x, n.y};
}
static glm::dvec2 OctEncodeNoFold(glm::dvec3 n) { n /= std::abs(n.x) + std::abs(n.y) + std::abs(n.z); return {n.x, n.y}; }
static glm::dvec3 OctDecode(glm::dvec2 e)
{
    glm::dvec3 n{e.x, e.y, 1.0 - std::abs(e.x) - std::abs(e.y)};
    if (n.z < 0.0)
        n = {(1.0 - std::abs(e.y)) * (e.x >= 0.0 ? 1.0 : -1.0), (1.0 - std::abs(e.x)) * (e.y >= 0.0 ? 1.0 : -1.0), n.z};
    return glm::normalize(n);
}
static double ThroughUnorm(double value, uint32_t bits)
{
    const uint32_t stored = Formats::FloatToUnorm(static_cast<float>(value * 0.5 + 0.5), bits);
    return static_cast<double>(Formats::UnormToFloat(stored, bits)) * 2.0 - 1.0;
}
static double ThroughHalf(double value)
{
    const uint32_t stored = Formats::FloatToSmallFloat(static_cast<float>(value), 5u, 10u, true);
    return static_cast<double>(Formats::SmallFloatToFloat(stored, 5u, 10u, true));
}
static glm::dvec3 Stored(glm::dvec3 n, const Way& way)
{
    if (way.octahedral)
    {
        const glm::dvec2 e = OctEncode(n);
        return OctDecode({ThroughUnorm(e.x, way.bits), ThroughUnorm(e.y, way.bits)});
    }
    if (way.bits == 0u)
        return glm::normalize(glm::dvec3{ThroughHalf(n.x), ThroughHalf(n.y), ThroughHalf(n.z)});
    return glm::normalize(glm::dvec3{ThroughUnorm(n.x, way.bits), ThroughUnorm(n.y, way.bits), ThroughUnorm(n.z, way.bits)});
}
static double AngleBetween(glm::dvec3 a, glm::dvec3 b)
{
    return glm::degrees(std::atan2(glm::length(glm::cross(a, b)), glm::dot(a, b)));
}
// The README's Hammered, in C++ (GLSL's fract, smoothstep), with the push block's dimples.
static float Smooth(float e0, float e1, float x) { const float t = std::clamp((x - e0) / (e1 - e0), 0.f, 1.f); return t * t * (3.f - 2.f * t); }
static glm::vec3 Hammered(glm::vec2 uv, float dimples)
{
    const glm::vec2 cell   = uv * glm::vec2(dimples, 0.5f * dimples);
    const glm::vec2 inCell = cell - glm::floor(cell) - 0.5f;
    const float r = glm::length(inCell) / 0.42f;
    if (r >= 1.f || r == 0.f)
        return {0.f, 0.f, 1.f};
    const float fade  = Smooth(0.10f, 0.25f, uv.y) * Smooth(0.90f, 0.75f, uv.y);
    const float slope = 1.6f * fade * r * (1.f - r * r);
    return glm::normalize(glm::vec3(-slope * inCell / glm::length(inCell), 1.f));
}
// The measurement of Step 18 (Copper::Measure), over n directions of the README's spiral.
static std::array<double, 4> Measure(uint32_t directions, bool acosInFloats = false)
{
    const double golden = Common::kPi * (3.0 - std::sqrt(5.0));
    std::array<double, 4> worst{};
    for (uint32_t i = 0u; i < directions; ++i)
    {
        const double z = 1.0 - (2.0 * i + 1.0) / directions;
        const double r = std::sqrt(1.0 - z * z);
        const glm::dvec3 n{r * std::cos(golden * i), r * std::sin(golden * i), z};
        for (size_t w = 0u; w < kWays.size(); ++w)
        {
            const glm::dvec3 back = Stored(n, kWays[w]);
            const double angle = acosInFloats
                ? glm::degrees(static_cast<double>(std::acos(std::min(1.f, static_cast<float>(glm::dot(n, back))))))
                : AngleBetween(n, back);
            worst[w] = std::max(worst[w], angle);
        }
    }
    return worst;
}

// ================= Step 2: the rectangles' normals in an RGBA8 UNORM target =================
TRACE(byhand_step2)
{
    // renders/make.out's third case: the old single app's gbuffer.frag gives grey, red, green and blue these normals
    // (reference/reference_apps/lesson97/gbuffer.frag, kNormal), made unit length, then stored in RGBA8 UNORM.
    // Lesson 49's conversions stand in for the GPU's store (Lesson 49, Step 5: the same for 8-bit UNORM).
    const glm::vec3 given[4] = {{0.f, 0.f, -1.f}, {0.5f, 0.f, -0.866f}, {-0.5f, 0.3f, -0.812f}, {0.f, -0.6f, -0.8f}};
    glm::vec3 kept[4];
    for (int i = 0; i < 4; ++i)
    {
        const glm::vec3 n = glm::normalize(given[i]);
        for (int c = 0; c < 3; ++c)
            kept[i][c] = Formats::UnormToFloat(Formats::FloatToUnorm(n[c], 8u), 8u);   // a negative number kept as 0
    }
    CHECK(kept[0] == glm::vec3(0.f) && kept[3] == glm::vec3(0.f));                  // grey's and blue's: (0, 0, 0)
    CHECK(kept[2].x == 0.f && Near(kept[2].y, 0.3, 0.005) && kept[2].z == 0.f);      // green's: (0, 0.3, 0)
    CHECK(Near(kept[1].x, 0.5, 0.005) && kept[1].y == 0.f && kept[1].z == 0.f);      // red's: (0.5, 0, 0)
    // the lighting pass's test, a length squared below 0.25 (shorter than 0.5): nothing drawn; red's just passes it
    CHECK(glm::dot(kept[0], kept[0]) < 0.25f && glm::dot(kept[2], kept[2]) < 0.25f && glm::dot(kept[1], kept[1]) >= 0.25f);
}

// ================= Step 5: the octahedral encoding, one direction =================
TRACE(byhand_step5)
{
    const glm::dvec3 n{0.6, 0.0, -0.8};
    const double sum = std::abs(n.x) + std::abs(n.y) + std::abs(n.z);                // 1.4
    const glm::dvec3 on = n / sum;                                                    // (0.429, 0, -0.571)
    CHECK(Near(sum, 1.4, 1e-12) && Near(on.x, 0.4286, 0.0001) && on.y == 0.0 && Near(on.z, -0.5714, 0.0001));
    const glm::dvec2 e = OctEncode(n);                                                // folded: (1, 0.571)
    CHECK(Near(e.x, 1.0, 1e-12) && Near(e.y, 0.5714, 0.0001) && std::abs(e.x) + std::abs(e.y) > 1.0);
    const double z = 1.0 - std::abs(e.x) - std::abs(e.y);                             // -0.571: the fold again
    CHECK(Near(z, -0.5714, 0.0001));
    const glm::dvec3 back = OctDecode(e);                                             // (0.6, 0, -0.8), unit length
    CHECK(Near(back.x, 0.6, 1e-9) && Near(back.y, 0.0, 1e-9) && Near(back.z, -0.8, 1e-9));
}

// ================= Step 9: App A, the gems =================
TRACE(step9)
{
    std::vector<glm::vec3> tray;
    std::vector<Gems::Facet> faces;
    BuildGems(97, tray, faces);                          // faces: 218, one a triangle; tray: 654 corners, three a triangle
    CHECK(faces.size() == 218u && tray.size() == 654u);
    size_t facetBytes = sizeof(Gems::Facet);            // 32: two glm::vec4, as the shaders' std430 Facet reads it
    CHECK(facetBytes == 32u);
    VkClearColorValue velvet = kVelvet.AsClearColor();  // 0.035, 0.020, 0.070, 1
    CHECK(velvet.float32[0] == 0.035f && velvet.float32[1] == 0.020f && velvet.float32[2] == 0.070f && velvet.float32[3] == 1.f);
    long red = std::lround(velvet.float32[0] * 255.f);  // 9: the target keeps a byte; green 5, blue 18
    CHECK(red == 9 && Byte(velvet.float32[1]) == 5 && Byte(velvet.float32[2]) == 18);
}
TRACE(byhand_step9)
{
    // Q: another seed: still 218 triangles (the tray's shape does not depend on the seed, only its turns)
    std::vector<glm::vec3> corners;
    std::vector<Gems::Facet> facets;
    BuildGems(5, corners, facets);
    CHECK(facets.size() == 218u);
    // 4 x sides - 2: the diamond 10 sides, 38; the six others 8 sides, 30 each
    CHECK(4u * 10u - 2u + 6u * (4u * 8u - 2u) == 218u);
    // the corners' buffer: 654 corners of 12 bytes; the facets' 218 of 32
    CHECK(654u * sizeof(glm::vec3) == 7848u && 218u * sizeof(Gems::Facet) == 6976u);
}

// ================= Step 10: the targets =================
TRACE(step10)
{
    FrameGraph::TargetSize relative{FrameGraph::TargetSize::Mode::RelativeToOutput};
    relative.scale = 0.5f;                                                // half the output, on each axis
    VkExtent2D extent = FrameGraph::ResolveExtent(relative, {512, 512});  // 256 x 256
    CHECK(extent.width == 256u && extent.height == 256u);
    uint32_t albedo = Formats::FindFormat(VK_FORMAT_R8G8B8A8_UNORM)->blockBytes;       // 4
    uint32_t normal = Formats::FindFormat(VK_FORMAT_R16G16B16A16_SFLOAT)->blockBytes;  // 8
    uint32_t id = Formats::FindFormat(VK_FORMAT_R32_UINT)->blockBytes;                 // 4
    CHECK(albedo == 4u && normal == 8u && id == 4u);
    Gems::Counts g{4, albedo + normal};                                   // 12 bytes a sample, 4 samples: 48 a pixel
    Gems::Counts v{4, id};                                                // 4 bytes a sample: 16 a pixel
    CHECK(g.samples * g.bytesPerSample == 48u && v.samples * v.bytesPerSample == 16u);
    uint32_t all = g.samples * g.bytesPerSample * extent.width * extent.height;  // 3145728: the G-buffer, in all
    CHECK(all == 3145728u && v.samples * v.bytesPerSample * extent.width * extent.height == 1048576u);
}
TRACE(byhand_step10)
{
    // the output 600 x 400: the targets 300 x 200
    FrameGraph::TargetSize half;
    half.mode = FrameGraph::TargetSize::Mode::RelativeToOutput;
    half.scale = 0.5f;
    VkExtent2D e = FrameGraph::ResolveExtent(half, {600, 400});
    CHECK(e.width == 300u && e.height == 200u);
    // the depth target's 4 bytes counted into the G-buffer: 16 a sample, 64 a pixel (run a08)
    CHECK(Formats::FindFormat(VK_FORMAT_D32_SFLOAT)->blockBytes == 4u && (4u + 8u + 4u) * 4u == 64u);
    // --samples 3: not a power of two; 8: 12 x 8 = 96 bytes a pixel
    CHECK((3u & (3u - 1u)) != 0u && 12u * 8u == 96u);
    CHECK(sizeof(Gems::Counts) == 8u);
}

// ================= Step 11: the two first passes =================
TRACE(step11)
{
    uint32_t primitive = 0;                       // gl_PrimitiveID of the draw's first triangle
    uint32_t written = primitive + 1;             // 1: what vis.frag writes; 0 stays "nothing here"
    CHECK(written == 1u);
    uint32_t last = 217 + 1;                      // 218: the last triangle's id
    CHECK(last == 218u);
    size_t offset = 217 * sizeof(Gems::Facet);    // 6944: where gbuffer.frag reads the last triangle's facet
    CHECK(offset == 6944u);
    uint32_t vertices = 3 * 218;                  // 654: one vkCmdDraw of every corner
    CHECK(vertices == 654u);
}
TRACE(byhand_step11)
{
    // two first passes, each the same 654 vertices; the push block one matrix, 64 bytes
    CHECK(sizeof(glm::mat4) == 64u);
    // the G-buffer's attachments: location 0 albedo (4 bytes), location 1 normal (8)
    CHECK(Formats::FindFormat(VK_FORMAT_R8G8B8A8_UNORM)->blockBytes == 4u && Formats::FindFormat(VK_FORMAT_R16G16B16A16_SFLOAT)->blockBytes == 8u);
}

// ================= Step 12: the G-buffer's second pass =================
TRACE(step12)
{
    glm::ivec2 size{256, 256};                                       // textureSize of a target
    glm::ivec2 pixel{300, 400};                                      // a pixel of the right column's lower half
    glm::ivec2 texel = pixel % size;                                 // (44, 144): the same texel in either column
    CHECK(texel.x == 44 && texel.y == 144);
    bool upper = pixel.y < size.y;                                   // false: the lower half shows what is stored
    CHECK(!upper);
    glm::vec3 lit = Shade({0.85f, 0.92f, 1.00f}, {0.f, 0.f, 1.f});   // 0.697, 0.751, 0.810: the diamond facing you
    CHECK(Near(lit.x, 0.697, 0.0005) && Near(lit.y, 0.751, 0.0005) && Near(lit.z, 0.810, 0.0005));
    glm::vec3 edge = (lit + lit + kVelvetRgb + kVelvetRgb) / 4.f;    // 0.366, 0.385, 0.440: two samples on it, two not
    CHECK(Near(edge.x, 0.366, 0.0005) && Near(edge.y, 0.385, 0.0005) && Near(edge.z, 0.440, 0.0005));
    bool bar = OnBar(52, 4, 12);                                     // true: texel x 52 is in sample 0's part
    CHECK(bar);
    bool gap = OnBar(56, 4, 12);                                     // false: x 56 starts sample 1's part
    CHECK(!gap);
}
TRACE(byhand_step12)
{
    // @question 44: the texel x of pixel (300, 100)
    CHECK(300 % 256 == 44);
    // @question 199: the G-buffer bar's last pixel; 200 is the track
    CHECK(OnBar(199, 4, 12) && !OnBar(200, 4, 12));
    // @question 4: the gaps, at x 8, 56, 104 and 152
    int gaps = 0;
    for (uint32_t x = 8; x < 200; ++x) gaps += OnBar(x, 4, 12) ? 0 : 1;
    CHECK(gaps == 4 && !OnBar(8, 4, 12) && !OnBar(104, 4, 12) && !OnBar(152, 4, 12));
    // @question 0.366: the edge's red
    const glm::vec3 lit = Shade({0.85f, 0.92f, 1.00f}, {0.f, 0.f, 1.f});
    CHECK(Near((2.f * lit.x + 2.f * 0.035f) / 4.f, 0.366, 0.0005));
    // with --samples counted as 1 (run a15): the bar 48 pixels, its last at x 55
    CHECK(OnBar(55, 1, 12) && !OnBar(56, 1, 12));
    // the lit colour as bytes: 178 191 207
    CHECK(Byte(lit.x) == 178 && Byte(lit.y) == 191 && Byte(lit.z) == 207);
    // a cleared sample's normal: length squared 0, below 0.25; a facet's normal 1
    CHECK(0.f < 0.25f && glm::dot(glm::vec3(0.f, 0.f, 1.f), glm::vec3(0.f, 0.f, 1.f)) >= 0.25f);
}

// ================= Step 13: the visibility buffer's second pass =================
TRACE(step13)
{
    uint32_t id = 0u;                        // a sample where no triangle was drawn
    bool nothing = id == 0u;                 // true: the velvet, and no facet is read
    CHECK(nothing);
    uint32_t wrapped = id - 1u;              // 4294967295: the facet the 1 taken off first would name
    CHECK(wrapped == 4294967295u);
    uint32_t drawn = 5u;                     // a sample of triangle 4
    uint32_t facet = drawn - 1u;             // 4: the facet gbuffer.frag wrote from
    CHECK(facet == 4u);
    glm::vec3 first = IdColour(1u);          // (121, 55, 158) / 255: triangle 0's colour below
    CHECK(Byte(first.x) == 121 && Byte(first.y) == 55 && Byte(first.z) == 158);
    glm::vec3 next = IdColour(2u);           // (243, 110, 60) / 255: triangle 1's, nothing like it
    CHECK(Byte(next.x) == 243 && Byte(next.y) == 110 && Byte(next.z) == 60);
}
TRACE(byhand_step13)
{
    // @question 4294967295
    CHECK(0u - 1u == 4294967295u);
    // @question 109: IdColour(3)'s red byte
    CHECK(Byte(IdColour(3u).x) == 109);
    // @question 71: the visibility buffer bar's last pixel (16 a sample, 4 samples: 64 pixels from x 8)
    CHECK(OnBar(71, 4, 4) && !OnBar(72, 4, 4));
    // @question 218: the last triangle's id
    CHECK(217u + 1u == 218u);
    // the bar a third of the G-buffer's: 64 against 192 pixels
    CHECK(16u * 4u * 3u == 4u * 12u * 4u);
}

// ================= Step 14: App B, the ball and the targets =================
TRACE(step14)
{
    Common::Mesh ball = Common::MakeSphere(1.f, 64, 32);   // vertices: 33 rows of 65; indices: no triangle at a pole
    CHECK(ball.vertices.size() == 2145u && ball.indices.size() == 11904u);
    size_t scene = sizeof(Copper::Scene);                  // 68: a mat4, 64 bytes, then the float
    CHECK(scene == 68u);
    uint32_t floats = Formats::FindFormat(kWays[0].format)->blockBytes;  // 8: x, y, z in 16-bit floats
    uint32_t bytes = Formats::FindFormat(kWays[1].format)->blockBytes;   // 4: x, y, z in 8 bits, and a byte unused
    uint32_t oct8 = Formats::FindFormat(kWays[2].format)->blockBytes;    // 2: two 8-bit numbers
    uint32_t oct16 = Formats::FindFormat(kWays[3].format)->blockBytes;   // 4: two 16-bit numbers
    CHECK(floats == 8u && bytes == 4u && oct8 == 2u && oct16 == 4u);
}
TRACE(byhand_step14)
{
    // 64 slices, 32 stacks: 64 x 31 triangles from the top's rows, 64 x 31 from the bottom's
    CHECK(64u * 31u * 2u * 3u == 11904u);
    // a turn about the line to the camera keeps a normal unit length
    glm::vec3 eye{3.6f, 1.1f, 0.9f};
    glm::mat3 tilt{glm::rotate(glm::mat4{1.f}, 0.6f, glm::normalize(eye))};
    CHECK(Near(glm::length(tilt * glm::vec3(0.f, 1.f, 0.f)), 1.0, 1e-5));
    // the line to the camera itself does not move
    CHECK(Near(glm::length(tilt * glm::normalize(eye) - glm::normalize(eye)), 0.0, 1e-5));
}

// ================= Step 15: the frame =================
TRACE(step15)
{
    glm::vec3 dpdx{0.f, -0.00314f, -0.01256f}, dpdy{0.f, -0.00628f, 0.00628f};  // the world position's change
    glm::vec2 duvdx{0.002f, 0.001f}, duvdy{-0.001f, 0.002f};                    // uv's change: aslant on the screen
    float det = duvdx.x * duvdy.y - duvdx.y * duvdy.x;                         // 0.000005
    CHECK(Near(det, 0.000005, 1e-9));
    glm::vec3 dpdu = (dpdx * duvdy.y - dpdy * duvdx.y) / det;                  // (0, 0, -6.28): a unit of u, in the world
    glm::vec3 dpdv = (dpdy * duvdx.x - dpdx * duvdy.x) / det;                  // (0, -3.14, 0): a unit of v
    CHECK(Near(dpdu.x, 0.0, 1e-3) && Near(dpdu.y, 0.0, 1e-3) && Near(dpdu.z, -6.28, 1e-3));
    CHECK(Near(dpdv.x, 0.0, 1e-3) && Near(dpdv.y, -3.14, 1e-3) && Near(dpdv.z, 0.0, 1e-3));
    glm::vec3 N{1.f, 0.f, 0.f};                                                // the interpolated normal, unit length
    glm::vec3 T = glm::normalize(dpdu - N * glm::dot(N, dpdu));                // (0, 0, -1)
    CHECK(Near(T.z, -1.0, 1e-6) && Near(T.x, 0.0, 1e-6) && Near(T.y, 0.0, 1e-6));
    float handedness = glm::dot(glm::cross(N, T), dpdv) < 0.f ? -1.f : 1.f;   // -1: cross(N, T) is (0, 1, 0), v goes down
    CHECK(handedness == -1.f && Near(glm::cross(N, T).y, 1.0, 1e-6));
    glm::vec3 B = glm::cross(N, T) * handedness;                               // (0, -1, 0): where v grows
    CHECK(Near(B.y, -1.0, 1e-6));
    glm::vec3 tn = Hammered({0.025f, 7.5f / 14.f}, 28.f);                      // (-0.508, 0, 0.862): a dent's wall
    CHECK(Near(tn.x, -0.508, 0.0005) && Near(tn.y, 0.0, 1e-6) && Near(tn.z, 0.862, 0.0005));
    glm::vec3 n = glm::normalize(tn.x * T + tn.y * B + tn.z * N);              // (0.862, 0, 0.508): in the world
    CHECK(Near(n.x, 0.862, 0.0005) && Near(n.y, 0.0, 1e-6) && Near(n.z, 0.508, 0.0005));
}
TRACE(byhand_step15)
{
    const glm::vec3 dpdx{0.f, -0.00314f, -0.01256f};
    // T from the step across alone: (0, -0.243, -0.970), 14 degrees off (0, 0, -1)
    const glm::vec3 across = glm::normalize(dpdx);
    CHECK(Near(across.y, -0.243, 0.0005) && Near(across.z, -0.970, 0.0005));
    CHECK(Near(glm::degrees(std::acos(glm::dot(across, glm::vec3(0.f, 0.f, -1.f)))), 14.0, 0.05));
    // the sign left out: B = (0, 1, 0), and the dent's wall is lit as a bump's: the same n, here (tn.y is 0)
    // the dent's middle, inCell (0, 0): r 0, "straight out"
    const glm::vec3 middle = Hammered({0.5f / 28.f, 7.5f / 14.f}, 28.f);
    CHECK(middle.x == 0.f && middle.y == 0.f && middle.z == 1.f);
    // near a pole, uv.y 0.05: no dent (fade 0)
    const glm::vec3 pole = Hammered({0.025f, 0.05f}, 28.f);
    CHECK(Near(pole.z, 1.0, 1e-6));
    // the dents' cells: 28 around, 14 from pole to pole
    CHECK(Near(0.025f * 28.f, 0.7, 1e-6) && Near(7.5f / 14.f * 14.f, 7.5, 1e-5));
}

// ================= Step 16: the octahedral encoding =================
TRACE(step16)
{
    glm::dvec3 n{0.6, 0.0, -0.8};                               // a unit normal of the lower half: z below 0
    glm::dvec2 e = OctEncode(n);                                // (1, 0.571): on the octahedron (0.429, 0, -0.571), folded
    CHECK(Near(e.x, 1.0, 1e-12) && Near(e.y, 0.5714, 0.0001));
    glm::dvec2 stored = e * 0.5 + 0.5;                          // (1, 0.786): taken to 0..1 for a UNORM target
    CHECK(Near(stored.x, 1.0, 1e-12) && Near(stored.y, 0.7857, 0.0001));
    uint32_t x8 = Formats::FloatToUnorm(float(stored.x), 8);    // 255
    uint32_t y8 = Formats::FloatToUnorm(float(stored.y), 8);    // 200: what the 8-bit target keeps of 0.786
    CHECK(x8 == 255u && y8 == 200u);
    uint32_t y16 = Formats::FloatToUnorm(float(stored.y), 16);  // 51492 of 65535: the 16-bit target, 257 times finer
    CHECK(y16 == 51492u);
}
TRACE(byhand_step16)
{
    // @question 128: (0, 0, 1) encodes to (0, 0), stored as 0.5, kept as 128 of 255
    const glm::dvec2 up = OctEncode({0.0, 0.0, 1.0});
    CHECK(up.x == 0.0 && up.y == 0.0 && Formats::FloatToUnorm(0.5f, 8) == 128u);
    // @question -1: (0, -0.6, -0.8)'s second number
    const glm::dvec2 b = OctEncode({0.0, -0.6, -0.8});
    CHECK(Near(b.x, 0.5714, 0.0001) && Near(b.y, -1.0, 1e-12));
    // @question 0.279: (0.48, 0.6, 0.64)'s first number, upper half, no fold
    const glm::dvec2 c = OctEncode({0.48, 0.6, 0.64});
    CHECK(Near(c.x, 0.279, 0.0005) && Near(c.y, 0.349, 0.0005));
    // @question 1: (0, 0, -1)'s first number, a sign of 0 counted as plus; GLSL's sign() would give 0
    const glm::dvec2 down = OctEncode({0.0, 0.0, -1.0});
    CHECK(down.x == 1.0 && down.y == 1.0);
    // the fold left out (run b01): (0.6, 0, -0.8) is stored as (0.429, 0), the same as (0.6, 0, 0.8)
    const glm::dvec2 nf = OctEncodeNoFold({0.6, 0.0, -0.8});
    CHECK(Near(nf.x, 0.4286, 0.0001) && Near(OctEncode({0.6, 0.0, 0.8}).x, 0.4286, 0.0001));
    // no division (run b04): (0.6, 0, -0.8) folds to (0.2, 0.4): not a point of the square's corner
    // the pair written without * 0.5 + 0.5 (run b12): -1 kept as 0
    CHECK(Formats::FloatToUnorm(-1.f, 8) == 0u);
}

// ================= Step 17: the decoding, and the panels =================
TRACE(step17)
{
    glm::dvec2 read = glm::dvec2(255.0, 200.0) / 255.0 * 2.0 - 1.0;   // (1, 0.569): the 8-bit pair, back to -1..1
    CHECK(Near(read.x, 1.0, 1e-12) && Near(read.y, 0.5686, 0.0001));
    glm::dvec3 n = OctDecode(read);                                   // (0.604, 0, -0.797): z below 0, folded back
    CHECK(Near(n.x, 0.604, 0.0005) && Near(n.y, 0.0, 1e-12) && Near(n.z, -0.797, 0.0005));
    int way = 300 / 256 + 2 * (400 / 256);                            // 3: pixel (300, 400), the bottom right panel
    CHECK(way == 3);
}
TRACE(byhand_step17)
{
    // @question 0.25: (0.5, 0.25)'s z before unit length; the result (0.816, 0.408, 0.408)
    const glm::dvec3 a = OctDecode({0.5, 0.25});
    CHECK(Near(1.0 - 0.5 - 0.25, 0.25, 1e-12) && Near(a.x, 0.816, 0.0005) && Near(a.z, 0.408, 0.0005));
    // @question -1: (1, 1) decodes to (0, 0, -1)
    const glm::dvec3 b = OctDecode({1.0, 1.0});
    CHECK(Near(b.z, -1.0, 1e-12) && b.x == 0.0 && b.y == 0.0);
    // @question 1: pixel (300, 100)
    CHECK(300 / 256 + 2 * (100 / 256) == 1);
    // @question 0.0039: byte 128 read back
    CHECK(Near(128.0 / 255.0 * 2.0 - 1.0, 0.0039, 0.00005));
    // the decoded (0.6, 0, -0.8) is 0.315 degrees off: this one direction through 8 bits
    CHECK(Near(AngleBetween({0.6, 0.0, -0.8}, OctDecode(glm::dvec2(255.0, 200.0) / 255.0 * 2.0 - 1.0)), 0.315, 0.0005));
    // not made unit length (run b05): (0.5, 0.25) decodes to a point 0.612 long
    CHECK(Near(glm::length(glm::dvec3(0.5, 0.25, 0.25)), 0.612, 0.0005));
}

// ================= Step 18: the measurement =================
TRACE(step18)
{
    double back = ThroughUnorm(0.3, 8);                                  // 0.302: 0.65 kept as 166 of 255
    CHECK(Near(back, 0.30196, 0.00001) && Formats::FloatToUnorm(0.65f, 8) == 166u);
    double half = ThroughHalf(0.1);                                      // 0.0999756: the nearest 16-bit float
    CHECK(Near(half, 0.0999755859375, 1e-13));
    double right = AngleBetween({1.0, 0.0, 0.0}, {0.0, 1.0, 0.0});       // 90 degrees
    CHECK(Near(right, 90.0, 1e-12));
    glm::dvec3 n{0.6, 0.0, -0.8};
    double cost = AngleBetween(n, Stored(n, kWays[2]));                  // 0.315 degrees: octahedral in 8 bits
    CHECK(Near(cost, 0.315, 0.0005));
}
TRACE(byhand_step18)
{
    // the worst over 100000 directions: 0.0215, 0.3777, 0.9269, 0.0036 degrees, the app's log
    const std::array<double, 4> worst = Measure(100000u);
    CHECK(Near(worst[0], 0.0215, 0.00005) && Near(worst[1], 0.3777, 0.00005) && Near(worst[2], 0.9269, 0.00005) &&
          Near(worst[3], 0.0036, 0.00005));
    // 100 directions: 0.7115 for the third way
    const std::array<double, 4> few = Measure(100u);
    CHECK(Near(few[2], 0.7115, 0.00005));
    // acos of a float dot product: 0 for the 16-bit octahedral way (run b09)
    const std::array<double, 4> coarse = Measure(100000u, true);
    CHECK(coarse[3] < 0.00005);
    // the bars: 16 pixels a byte, 200 a degree; 0.3777 degrees: 76 pixels (along 0 to 75); 0.0036: one pixel
    CHECK(16u * 8u == 128u && 200.0 * 0.3777 > 75.0 && 200.0 * 0.3777 < 76.0 && 200.0 * 0.0036 < 1.0);
    // the cosine of 0.0036 degrees: 1 less 2 parts in a thousand million
    CHECK(Near(1.0 - std::cos(glm::radians(0.0036)), 2.0e-9, 0.05e-9));
    // a float's step just below 1: 6 parts in a hundred million
    CHECK(Near(1.0 - static_cast<double>(std::nextafter(1.f, 0.f)), 6.0e-8, 0.05e-8));
}
