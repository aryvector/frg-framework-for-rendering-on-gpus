// Lesson 96's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 96 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (MipLevelCount,
// BindlessIndexAllocator, CpuRandom, FindFormat, LevelBytes, Common::Perspective and LookAt) and work the apps'
// arithmetic as the answer and the READMEs give it (App A's PaintMaterial and NextLevel, App B's floor, StoneOf,
// IdColour, CornerUV, UVAt, To565 and From565, the inset). FloorAt is the trace's own: the floor point a pixel's centre
// shows, by the camera's inverse. What the apps do with each mistake is measured by renders/appvariants.py, not here.
// The ids the CPU finds at four pixels are checked against the colours the GPU drew in sim/step-14.txt (IdColour).
// byhand_step5 makes a device the way the framework makes App A's (DeviceFeatureSet::ApplyTo, DeviceBuilder) on
// lavapipe and gives it to Lesson 42's BindlessTable::Create.
#include <Common/CpuRandom.hpp>
#include <Common/Maths.hpp>
#include <Descriptors/BindlessIndex.hpp>
#include <Descriptors/BindlessTable.hpp>
#include <Devices/Device.hpp>
#include <Devices/DeviceFeatureSet.hpp>
#include <Devices/Instance.hpp>
#include <Formats/Compressed.hpp>
#include <Formats/FormatTable.hpp>
#include <Resources/Image.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <vector>

using namespace FRG;

static bool Near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }
static bool Near2(glm::vec2 a, float x, float y, float tol) { return Near(a.x, x, tol) && Near(a.y, y, tol); }
static long Byte(float of1) { return std::lround(of1 * 255.f); }   // a value of 0 to 1 as a UNORM byte, rounded
static bool Rgb(glm::vec3 c, long r, long g, long b) { return Byte(c.r) == r && Byte(c.g) == g && Byte(c.b) == b; }
static bool Rgb8(uint32_t t, uint32_t r, uint32_t g, uint32_t b)
{
    return (t & 255u) == r && ((t >> 8u) & 255u) == g && ((t >> 16u) & 255u) == b && (t >> 24u) == 255u;
}

// ---- App A (Apps/96a/README.md) ----
static glm::vec3 MaterialColour(uint32_t material, uint32_t x, uint32_t y)
{
    switch (material)
    {
    case 0u: return ((x / 4u + y / 4u) % 2u) ? glm::vec3{0.10f, 0.20f, 0.45f} : glm::vec3{0.55f, 0.70f, 0.90f};
    case 5u: return ((x + y) % 2u) ? glm::vec3{0.05f, 0.45f, 0.45f} : glm::vec3{0.95f, 0.92f, 0.80f};
    default: return {0.f, 0.f, 0.f};   // the traces use only the slate and the teal
    }
}
static std::vector<uint32_t> PaintMaterial(uint32_t material)
{
    std::vector<uint32_t> texels(64u * 64u);
    for (uint32_t y = 0u; y < 64u; ++y)
        for (uint32_t x = 0u; x < 64u; ++x)
        {
            const glm::vec3 c = MaterialColour(material, x, y);
            const auto byte = [](float value) { return static_cast<uint32_t>(value * 255.f + 0.5f); };
            texels[y * 64u + x] = byte(c.r) | (byte(c.g) << 8u) | (byte(c.b) << 16u) | 0xff000000u;
        }
    return texels;
}
static std::vector<uint32_t> NextLevel(const std::vector<uint32_t>& level, uint32_t size)
{
    const uint32_t half = size / 2u;
    std::vector<uint32_t> next(half * half);
    for (uint32_t y = 0u; y < half; ++y)
        for (uint32_t x = 0u; x < half; ++x)
        {
            uint32_t out = 0u;
            for (uint32_t channel = 0u; channel < 32u; channel += 8u)
            {
                uint32_t sum = 0u;
                for (uint32_t k = 0u; k < 4u; ++k)
                    sum += (level[(2u * y + k / 2u) * size + 2u * x + k % 2u] >> channel) & 255u;
                out |= ((sum + 2u) / 4u) << channel;
            }
            next[y * half + x] = out;
        }
    return next;
}
static glm::mat4 CorridorCamera()
{
    return Common::Perspective(glm::radians(60.f), 1.f, 0.1f, 100.f) *
           Common::LookAt({0.f, 1.f, 1.5f}, {0.f, 0.8f, -10.f});
}
// The floor point (y = 0) the pixel position p shows on the 512 x 512 target, as (x + 2, -z): tiles across from the
// left wall, tiles deep from the first row; its fractions are the floor tile's coordinate.
static glm::vec2 FloorAt(const glm::mat4& camera, glm::vec2 p)
{
    const glm::mat4 inverse = glm::inverse(camera);
    const glm::vec2 ndc = p / 512.f * 2.f - 1.f;
    const glm::vec4 a = inverse * glm::vec4(ndc, 0.f, 1.f), b = inverse * glm::vec4(ndc, 1.f, 1.f);
    const glm::vec3 near = glm::vec3(a) / a.w, far = glm::vec3(b) / b.w;
    const glm::vec3 floor = near + near.y / (near.y - far.y) * (far - near);
    return {floor.x + 2.f, -floor.z};
}

// ---- App B (Apps/96b/README.md) ----
static uint32_t StoneOf(uint32_t i, uint32_t j)
{
    constexpr std::array<uint32_t, 7> kWarm{7u, 3u, 2u, 13u, 6u, 10u, 4u};
    constexpr std::array<uint32_t, 7> kCool{12u, 14u, 9u, 5u, 11u, 8u, 15u};
    if (i == 0u || j == 0u || i == 39u || j == 39u) return 0u;
    if (i == 1u || j == 1u || i == 38u || j == 38u) return 1u;
    const float x = static_cast<float>(i) - 19.5f, y = static_cast<float>(j) - 19.5f;
    const uint32_t ring = static_cast<uint32_t>(std::sqrt(x * x + y * y) / 2.f) % 7u;
    const uint32_t ray  = static_cast<uint32_t>((std::atan2(y, x) + Common::kPi) / (2.f * Common::kPi) * 12.f) % 2u;
    return ray == 0u ? kWarm[ring] : kCool[ring];
}
struct Corner { glm::vec3 position; uint32_t stone; };
struct Floor { std::vector<Corner> corners; std::vector<uint32_t> indices; };
static Floor MakeFloor()   // Mosaic.cpp's MakeScene, on the CPU
{
    Floor f;
    Common::CpuRandom random{96u};
    for (uint32_t j = 0u; j < 40u; ++j)
        for (uint32_t i = 0u; i < 40u; ++i)
        {
            const glm::vec2 middle{static_cast<float>(i) - 19.5f, static_cast<float>(j) - 19.5f};
            const float     turn = glm::radians(random.Range(-8.f, 8.f));
            const glm::vec2 across{std::cos(turn), std::sin(turn)}, down{-std::sin(turn), std::cos(turn)};
            const uint32_t  first = static_cast<uint32_t>(f.corners.size()), stone = StoneOf(i, j);
            for (uint32_t k = 0u; k < 4u; ++k)
            {
                const glm::vec2 at = middle + 0.86f * ((static_cast<float>(k & 1u) - 0.5f) * across +
                                                       (static_cast<float>(k >> 1u) - 0.5f) * down);
                f.corners.push_back({{at.x, 0.f, at.y}, stone});
            }
            for (const uint32_t k : {0u, 1u, 2u, 2u, 1u, 3u})
                f.indices.push_back(first + k);
        }
    return f;
}
static glm::mat4 MosaicCamera()
{
    return Common::Perspective(glm::radians(50.f), 1.f, 0.5f, 100.f) *
           Common::LookAt({0.f, 10.f, 22.f}, {0.f, 0.f, 2.f});
}
static glm::vec3 IdColour(uint32_t id)
{
    const uint32_t h = id * 2654435761u;
    return glm::vec3(float((h >> 8) & 255u), float((h >> 16) & 255u), float((h >> 24) & 255u)) / 255.f;
}
static float Cross2(glm::vec2 a, glm::vec2 b) { return a.x * b.y - b.x * a.y; }
static glm::vec2 CornerUV(uint32_t vertex)
{
    const uint32_t k = vertex % 4u;
    return {float(k & 1u), float(k >> 1u)};
}
static glm::vec2 UVAt(glm::vec2 p, const glm::vec2 s[3], const glm::vec4 c[3], const glm::vec2 uv[3])
{
    const glm::vec2 e1 = s[1] - s[0], e2 = s[2] - s[0], d = p - s[0];
    const float den = Cross2(e1, e2), b1 = Cross2(d, e2) / den, b2 = Cross2(e1, d) / den;
    glm::vec3 w = glm::vec3(1.f - b1 - b2, b1, b2) / glm::vec3(c[0].w, c[1].w, c[2].w);
    w /= w.x + w.y + w.z;
    return w.x * uv[0] + w.y * uv[1] + w.z * uv[2];
}
// The triangle whose screen triangle holds the pixel centre p (the first pass's id less 1), or 3200 for the grout.
static uint32_t TriangleAt(const Floor& f, const glm::mat4& camera, glm::vec2 p)
{
    for (uint32_t t = 0u; t < 3200u; ++t)
    {
        glm::vec2 s[3];
        for (uint32_t k = 0u; k < 3u; ++k)
        {
            const glm::vec4 c = camera * glm::vec4(f.corners[f.indices[3u * t + k]].position, 1.f);
            s[k] = (glm::vec2(c) / c.w * 0.5f + 0.5f) * 512.f;
        }
        const float den = Cross2(s[1] - s[0], s[2] - s[0]);
        const float b1 = Cross2(p - s[0], s[2] - s[0]) / den, b2 = Cross2(s[1] - s[0], p - s[0]) / den;
        if (b1 >= 0.f && b2 >= 0.f && b1 + b2 <= 1.f) return t;
    }
    return 3200u;
}
static uint16_t To565(glm::uvec3 c)
{
    return static_cast<uint16_t>(((c.r >> 3u) << 11u) | ((c.g >> 2u) << 5u) | (c.b >> 3u));
}
static glm::ivec3 From565(uint16_t c)
{
    const int r = (c >> 11u) & 31, g = (c >> 5u) & 63, b = c & 31;
    return {(r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2)};
}

// ================================================================ App A

TRACE(step8)
{
    VkClearColorValue horizon{{0.80f, 0.88f, 0.97f, 1.f}};  // the sky at the picture's bottom: r 0.80, g 0.88, b 0.97, alpha 1
    CHECK(horizon.float32[0] == 0.80f && horizon.float32[1] == 0.88f && horizon.float32[2] == 0.97f && horizon.float32[3] == 1.f);
    long red = std::lround(horizon.float32[0] * 255.f);     // 204: the target keeps a byte, the value times 255, rounded
    CHECK(red == 204);
}
TRACE(byhand_step8)
{
    CHECK(Byte(0.80f) == 204 && Byte(0.88f) == 224 && Byte(0.97f) == 247);   // rgb(204, 224, 247)
}

TRACE(step9)
{
    uint32_t bytes = 8 + 8 + 4;                       // 20 a pixel: R32G32_SFLOAT, R16G16B16A16_SFLOAT, R32_UINT
    CHECK(bytes == 20u);
    uint32_t gbuffer = 512 * 512 * bytes;             // 5242880 bytes: the three targets of a 512 by 512 frame
    CHECK(gbuffer == 5242880u);
    int vertex = 2;                                   // fullscreen.vert's third vertex
    int x = ((vertex << 1) & 2) * 2 - 1;              // -1: the left edge
    CHECK(x == -1);
    int y = (vertex & 2) * 2 - 1;                     // 3: a whole screen's height below its bottom edge
    CHECK(y == 3 && y - 1 == 1 - (-1));               // the screen runs from -1 to 1: 2 high, and 3 is 2 below 1
    CHECK(((0 << 1) & 2) * 2 - 1 == -1 && (0 & 2) * 2 - 1 == -1 && ((1 << 1) & 2) * 2 - 1 == 3 && (1 & 2) * 2 - 1 == -1);
    glm::vec3 zenith{0.20f, 0.38f, 0.75f}, horizon{0.80f, 0.88f, 0.97f};   // the sky at the top, and at the bottom
    float down = 40.5f / 512.f;                       // 0.079: pixel (256, 40)'s centre, counted from the top
    CHECK(Near(down, 0.079f, 0.0005f));
    glm::vec3 sky = glm::mix(zenith, horizon, down);  // (0.247, 0.420, 0.767): stored rgb(63, 107, 196), the check's sky
    CHECK(Near(sky.r, 0.247f, 0.0006f) && Near(sky.g, 0.420f, 0.0005f) && Near(sky.b, 0.767f, 0.0005f));
    CHECK(Rgb(sky, 63, 107, 196));
}

TRACE(step10)
{
    uint32_t tiles = 24 * (4 + 3 + 3);                     // 240: each row, 4 floor tiles and 3 on each wall
    CHECK(tiles == 240u);
    uint32_t triangles = 2 * tiles;                        // 480: the README's line, "240 tiles, 480 triangles"
    CHECK(triangles == 480u);
    glm::vec3 eye{0.f, 1.f, 1.5f}, aim{0.f, 0.8f, -10.f};  // the README's camera: from eye, looking at aim
    glm::mat4 camera = Common::Perspective(glm::radians(60.f), 1.f, 0.1f, 100.f) *
                       Common::LookAt(eye, aim);           // aspect 1: the target is 512 by 512
    CHECK(camera == CorridorCamera());
    glm::vec2 at = FloorAt(camera, {400.5f, 480.5f});      // (2.622, 0.393): row 0, column 2, a slate tile, uv (0.622, 0.393)
    CHECK(Near2(at, 2.622f, 0.393f, 0.0005f) && int(at.x) == 2 && int(at.y) == 0 && (2 + 0) % 2 == 0);
    glm::vec2 dx = FloorAt(camera, {401.5f, 480.5f}) - at; // (0.0043, 0.0000): one pixel right, u grows a little
    CHECK(Near2(dx, 0.0043f, 0.f, 0.00005f));
    glm::vec2 dy = FloorAt(camera, {400.5f, 481.5f}) - at; // (-0.0027, -0.0082): one pixel down, nearer the camera
    CHECK(Near2(dy, -0.0027f, -0.0082f, 0.00005f));
}
TRACE(byhand_step10)
{
    const glm::mat4 camera = CorridorCamera();
    const glm::vec2 at = FloorAt(camera, {400.5f, 480.5f});
    const glm::vec2 dx = FloorAt(camera, {401.5f, 480.5f}) - at, dy = FloorAt(camera, {400.5f, 481.5f}) - at;
    CHECK(Near(dx.x * 64.f, 0.28f, 0.01f));                                          // question (Step 10): 0.28 texels
    // question (Step 11): the longer rate is dy, 0.0086 of the tile, 0.55 texels; log2 is -0.86, below 0: level 0.
    CHECK(glm::dot(dy, dy) > glm::dot(dx, dx) && Near(glm::length(dy), 0.0086f, 0.0001f));
    CHECK(Near(glm::length(dy) * 64.f, 0.55f, 0.01f) && Near(std::log2(glm::length(dy) * 64.f), -0.86f, 0.03f));
}

TRACE(step11)
{
    uint32_t levels = Resources::MipLevelCount({64u, 64u});   // 7: 64, 32, 16, 8, 4, 2 and 1 texels across
    CHECK(levels == 7u);
    VkDeviceSize level1 = 64 * 64 * 4;                        // 16384: level 1 starts where level 0's bytes end
    CHECK(level1 == 16384u);
    VkDeviceSize level2 = level1 + 32 * 32 * 4;               // 20480
    CHECK(level2 == 20480u);
    std::vector<uint32_t> teal = PaintMaterial(5);            // texel 0 cream rgb(242, 235, 204), texel 1 teal rgb(13, 115, 115)
    CHECK(Rgb8(teal[0], 242u, 235u, 204u) && Rgb8(teal[1], 13u, 115u, 115u));
    std::vector<uint32_t> next = NextLevel(teal, 64);         // level 1: every texel rgb(128, 175, 160), two of each averaged
    CHECK(next.size() == 32u * 32u && std::all_of(next.begin(), next.end(), [](uint32_t t) { return Rgb8(t, 128u, 175u, 160u); }));
    Descriptors::BindlessIndexAllocator slots{16u, 1u};       // 16 places, 1 frame in flight
    std::optional<uint32_t> missing = slots.Acquire();        // 0: the missing material goes in first
    CHECK(missing && *missing == 0u);
    std::optional<uint32_t> slate = slots.Acquire();          // 1: material 0, the slate
    CHECK(slate && *slate == 1u);
    uint32_t stored = *slate + 1;                             // 2: what the first pass stores for a slate tile
    CHECK(stored == 2u);
}
TRACE(byhand_step11)
{
    // a25: a table of 4 places: the fifth Acquire gives nothing.
    Descriptors::BindlessIndexAllocator four{4u, 1u};
    for (int k = 0; k < 4; ++k)
        CHECK(four.Acquire().has_value());
    CHECK(!four.Acquire().has_value());
    // Seven levels at 4 bytes a texel: offsets 0, 16384, 20480, ... and 21844 bytes in all.
    VkDeviceSize bytes = 0;
    for (uint32_t size = 64u; size >= 1u; size /= 2u) bytes += VkDeviceSize(size) * size * 4u;
    CHECK(bytes == 21844u);
}

TRACE(step12)
{
    const glm::mat4 camera = CorridorCamera();   //~
    glm::vec2 at = FloorAt(camera, {216.5f, 332.5f});        // (1.531, 3.750): row 3, column 1, a slate tile
    CHECK(Near2(at, 1.531f, 3.750f, 0.0005f) && int(at.x) == 1 && int(at.y) == 3 && (1 + 3) % 2 == 0);
    glm::vec2 dx = FloorAt(camera, {217.5f, 332.5f}) - at;   // (0.0119, 0.0000): 0.76 of a texel across
    CHECK(Near2(dx, 0.0119f, 0.f, 0.00005f) && Near(glm::length(dx) * 64.f, 0.76f, 0.005f));
    glm::vec2 dy = FloorAt(camera, {216.5f, 333.5f}) - at;   // (0.0055, -0.0618): 3.97 texels down the corridor
    CHECK(Near2(dy, 0.0055f, -0.0618f, 0.00005f) && Near(glm::length(dy) * 64.f, 3.97f, 0.005f));
    bool xLonger = glm::dot(dx, dx) >= glm::dot(dy, dy);     // false: the long side is dy
    CHECK(!xLonger);
    float ratio = glm::length(dy) / glm::length(dx);         // 5.22
    CHECK(Near(ratio, 5.22f, 0.005f));
    uint32_t count = uint32_t(std::clamp(std::ceil(ratio), 1.f, 16.f));   // 6 samples, with --taps 16
    CHECK(count == 6u);
    glm::vec2 step = dy / float(count);                      // (0.0009, -0.0103): a sixth of the long side
    CHECK(Near2(step, 0.0009f, -0.0103f, 0.00005f));
    float first = 0.f + 0.5f - 0.5f * float(count);          // -2.5: sample 0 sits 2.5 steps before the coordinate
    CHECK(first == -2.5f);
}
TRACE(byhand_step12)
{
    const glm::mat4 camera = CorridorCamera();
    const glm::vec2 at = FloorAt(camera, {216.5f, 332.5f});
    const glm::vec2 dx = FloorAt(camera, {217.5f, 332.5f}) - at, dy = FloorAt(camera, {216.5f, 333.5f}) - at;
    const float ratio = glm::length(dy) / glm::length(dx);
    CHECK(uint32_t(std::clamp(std::ceil(ratio), 1.f, 4.f)) == 4u);                   // question: --taps 4
    CHECK(5.f + 0.5f - 0.5f * 6.f == 2.5f);                                          // question: sample 5 of 6
    CHECK(Near(std::log2(glm::length(dy) * 64.f), 1.99f, 0.005f));                  // question: one sample's level
    const glm::vec2 step = dy / 6.f;
    CHECK(Near(glm::length(step) * 64.f, 0.66f, 0.005f));                            // a step of 0.66 texels
    CHECK(std::log2(std::max(glm::length(step), glm::length(dx)) * 64.f) < 0.f);     // each sample: level 0
}

// ================================================================ App B

TRACE(step13)
{
    glm::vec3 grout{0.16f, 0.14f, 0.12f};   // stored rgb(41, 36, 31): what every pixel shows until Step 14 draws
    CHECK(Rgb(grout, 41, 36, 31));
    glm::vec3 first = IdColour(1);          // rgb(121, 55, 158): the id of triangle 0, its number plus 1
    CHECK(Rgb(first, 121, 55, 158));
    glm::vec3 second = IdColour(2);         // rgb(243, 110, 60): the next number, an unrelated colour
    CHECK(Rgb(second, 243, 110, 60));
}

TRACE(step14)
{
    Common::CpuRandom sequence{96u};                // the README's one sequence
    float turn = sequence.Range(-8.f, 8.f);         // -1.276 degrees: tessera 0's turn, cell (0, 0)
    CHECK(Near(turn, -1.276f, 0.0005f));
    uint32_t tessera = 33 * 40 + 19;                // 1339: cell (19, 33), the cells taken row by row
    CHECK(tessera == 1339u);
    uint32_t triangle = 2 * tessera;                // 2678: its first triangle; the second is 2679
    CHECK(triangle == 2678u);
    uint32_t id = triangle + 1;                     // 2679: what ids.frag writes over triangle 2678
    CHECK(id == 2679u);
    uint32_t stone = StoneOf(19, 33);               // 15: copper
    CHECK(stone == 15u);
    glm::vec3 shown = IdColour(id);                 // rgb(123, 138, 182): (214, 481) in Step 14's picture
    CHECK(Rgb(shown, 123, 138, 182));
}
TRACE(byhand_step14)
{
    // The CPU's triangle at four pixels the checks read, against the colours the GPU drew (sim/step-14.txt).
    const Floor f = MakeFloor();
    const glm::mat4 camera = MosaicCamera();
    CHECK(f.corners.size() == 6400u && f.indices.size() == 9600u);   // 1600 tesserae, 3200 triangles
    CHECK(TriangleAt(f, camera, {214.5f, 481.5f}) == 2678u);
    CHECK(Rgb(IdColour(2690u), 181, 236, 130) && TriangleAt(f, camera, {482.5f, 504.5f}) == 2689u);
    CHECK(Rgb(IdColour(775u), 102, 241, 249) && TriangleAt(f, camera, {380.5f, 162.5f}) == 774u);
    CHECK(Rgb(IdColour(522u), 34, 30, 157) && TriangleAt(f, camera, {270.5f, 152.5f}) == 521u);
    CHECK(f.corners[4u * 1339u].stone == 15u && f.corners[4u * 1344u].stone == 7u && f.corners[4u * 387u].stone == 4u);
}

TRACE(step15)
{
    const Floor floor = MakeFloor();                                   //~
    const std::vector<uint32_t>& indices = floor.indices;              //~
    const std::vector<Corner>& corners = floor.corners;                //~
    const glm::mat4 camera = MosaicCamera();                           //~
    uint32_t id = 2679;                                    // what the first pass wrote at pixel (214, 481)
    uint32_t triangle = id - 1;                            // 2678: tessera 1339's first triangle
    CHECK(triangle == 2678u && triangle / 2u == 1339u && triangle % 2u == 0u);
    uint32_t vertex = indices[3 * triangle + 2];           // 5358: the triangle's third corner
    CHECK(vertex == 5358u);
    glm::vec2 uv = CornerUV(vertex);                       // (0, 1): 5358 % 4 = 2, the tessera's corner 2
    CHECK(uv == glm::vec2(0.f, 1.f) && vertex % 4u == 2u);
    glm::vec4 c = camera * glm::vec4(corners[vertex].position, 1.f);   // w 11.689
    CHECK(Near(c.w, 11.689f, 0.0005f));
    glm::vec2 s = (glm::vec2(c) / c.w * 0.5f + 0.5f) * 512.f;          // (212.36, 506.59): where the first pass put it
    CHECK(Near2(s, 212.36f, 506.59f, 0.005f));
    glm::vec2 screen[3], uvs[3];                                       //~
    glm::vec4 clip[3];                                                 //~
    for (uint32_t k = 0u; k < 3u; ++k)                                 //~
    {                                                                  //~
        const uint32_t v = indices[3u * triangle + k];                 //~
        clip[k] = camera * glm::vec4(corners[v].position, 1.f);        //~
        screen[k] = (glm::vec2(clip[k]) / clip[k].w * 0.5f + 0.5f) * 512.f;   //~
        uvs[k] = CornerUV(v);                                          //~
    }                                                                  //~
    CHECK(screen[2] == s && uvs[2] == uv);
    glm::vec2 here = UVAt({214.5f, 481.5f}, screen, clip, uvs);       // (0.003, 0.238): just inside the left edge
    CHECK(Near2(here, 0.003f, 0.238f, 0.0005f) && here.x > 0.f && here.x < 0.01f);
    glm::vec2 dx = UVAt({215.5f, 481.5f}, screen, clip, uvs) - here;  // (0.026, 0.000): 1.66 texels of the stone
    CHECK(Near2(dx, 0.026f, 0.f, 0.0005f) && Near(dx.x * 64.f, 1.66f, 0.005f));
    glm::vec2 dy = UVAt({214.5f, 482.5f}, screen, clip, uvs) - here;  // (0.002, 0.032)
    CHECK(Near2(dy, 0.002f, 0.032f, 0.0005f));
    CHECK(TriangleAt(floor, camera, {213.5f, 481.5f}) != 2678u && TriangleAt(floor, camera, {213.5f, 481.5f}) != 2679u);
}
TRACE(byhand_step15)
{
    const Floor f = MakeFloor();
    CHECK((2690u - 1u) / 2u == 1344u && 1344u % 40u == 24u && 1344u / 40u == 33u);         // question: tessera 1344
    CHECK(f.indices[3u * 2689u + 2u] == 5379u && 5379u % 4u == 3u && CornerUV(5379u) == glm::vec2(1.f, 1.f));
    CHECK(f.indices[3u * 2689u] == 5378u && f.indices[3u * 2689u + 1u] == 5377u);           // (2, 1, 3)
    CHECK(Near(0.0260f * 64.f, 1.66f, 0.005f) && Near(0.0260f * 0.25f * 256.f, 1.66f, 0.005f));
}

TRACE(step16)
{
    const Formats::FormatInfo& bc1 = *Formats::FindFormat(VK_FORMAT_BC1_RGB_UNORM_BLOCK);
    VkDeviceSize level0 = Formats::LevelBytes(bc1, {256u, 256u, 1u});  // 32768: 64 by 64 blocks of 8 bytes
    CHECK(level0 == 32768u);
    VkDeviceSize all = level0 + 8192 + 2048 + 512 + 128;             // 43648: five levels, the staging buffer's size
    CHECK(Formats::LevelBytes(bc1, {128u, 128u, 1u}) == 8192u && Formats::LevelBytes(bc1, {64u, 64u, 1u}) == 2048u &&
          Formats::LevelBytes(bc1, {32u, 32u, 1u}) == 512u && Formats::LevelBytes(bc1, {16u, 16u, 1u}) == 128u);
    CHECK(all == 43648u);
    uint16_t gold = To565({247u, 209u, 77u});                        // 0xF689: red 30 of 31, green 52 of 63, blue 9 of 31
    CHECK(gold == 0xF689u && (gold >> 11) == 30 && ((gold >> 5) & 63) == 52 && (gold & 31) == 9);
    glm::ivec3 back = From565(gold);                                 // (247, 211, 74): near the colour, not exact
    CHECK(back == glm::ivec3(247, 211, 74));
    uint32_t stone = 15;                                             // copper
    glm::vec2 origin = glm::vec2(stone % 4, stone / 4) * 0.25f;      // (0.75, 0.75): the atlas's bottom right quarter
    CHECK(origin == glm::vec2(0.75f, 0.75f));
}
TRACE(byhand_step16)
{
    // gold's first colour, from the README's stone 7: (0.97, 0.82, 0.30) as bytes.
    CHECK(uint32_t(0.97f * 255.f + 0.5f) == 247u && uint32_t(0.82f * 255.f + 0.5f) == 209u && uint32_t(0.30f * 255.f + 0.5f) == 77u);
    // b24: level 1 at 4 bytes a texel starts at 262144; the region asks for that plus level 1's 8192.
    CHECK(VkDeviceSize(256u) * 256u * 4u == 262144u && 262144u + 8192u == 270336u);
    CHECK(Formats::FindFormat(VK_FORMAT_BC1_RGB_UNORM_BLOCK) != nullptr);
}

TRACE(step17)
{
    const Floor floor = MakeFloor();                                   //~
    const glm::mat4 camera = MosaicCamera();                           //~
    const uint32_t triangle = 774u;                                    //~
    glm::vec2 screen[3], uvs[3];                                       //~
    glm::vec4 clip[3];                                                 //~
    for (uint32_t k = 0u; k < 3u; ++k)                                 //~
    {                                                                  //~
        const uint32_t v = floor.indices[3u * triangle + k];           //~
        clip[k] = camera * glm::vec4(floor.corners[v].position, 1.f);  //~
        screen[k] = (glm::vec2(clip[k]) / clip[k].w * 0.5f + 0.5f) * 512.f;   //~
        uvs[k] = CornerUV(v);                                          //~
    }                                                                  //~
    const glm::vec2 here = UVAt({380.5f, 162.5f}, screen, clip, uvs);  //~
    const glm::vec2 dx = UVAt({381.5f, 162.5f}, screen, clip, uvs) - here;   //~
    const glm::vec2 dy = UVAt({380.5f, 163.5f}, screen, clip, uvs) - here;   //~
    CHECK(floor.corners[floor.indices[3u * triangle]].stone == 4u && TriangleAt(floor, camera, {380.5f, 162.5f}) == triangle);
    glm::vec2 ddx = dx * 0.25f, ddy = dy * 0.25f;          // pixel (380, 162): (0.0179, -0.0006) and (-0.0104, 0.0609)
    CHECK(Near2(ddx, 0.0179f, -0.0006f, 0.00005f) && Near2(ddy, -0.0104f, 0.0609f, 0.00005f));
    float lambda = std::log2(std::max(glm::length(ddx), glm::length(ddy)) * 256.f);    // 3.98: between levels 3 and 4
    CHECK(Near(lambda, 3.98f, 0.005f));
    float inset = 0.5f * std::exp2(std::clamp(std::ceil(lambda), 0.f, 4.f)) / 256.f;   // 0.03125: half a texel of level 4
    CHECK(inset == 0.03125f);
    glm::vec2 origin = glm::vec2(4 % 4, 4 / 4) * 0.25f;     // (0, 0.25): lapis, stone 4
    CHECK(origin == glm::vec2(0.f, 0.25f));
    glm::vec2 want = origin + here * 0.25f;                 // (0.177, 0.253): 0.003 inside the stone's top edge
    CHECK(Near2(want, 0.177f, 0.253f, 0.0005f) && Near(want.y - origin.y, 0.003f, 0.0005f));
    glm::vec2 at = glm::clamp(want, origin + inset, origin + 0.25f - inset);   // (0.177, 0.281): v held 0.03125 inside
    CHECK(at.x == want.x && at.y == 0.28125f && Near(at.x, 0.177f, 0.0005f));
}
TRACE(byhand_step17)
{
    // question: (214, 481), lambda 1.03, ceil 2, inset half a texel of level 2: 2 texels of level 0.
    const Floor f = MakeFloor();
    const glm::mat4 camera = MosaicCamera();
    glm::vec2 s[3], uv[3];
    glm::vec4 c[3];
    for (uint32_t k = 0u; k < 3u; ++k)
    {
        const uint32_t v = f.indices[3u * 2678u + k];
        c[k] = camera * glm::vec4(f.corners[v].position, 1.f);
        s[k] = (glm::vec2(c[k]) / c[k].w * 0.5f + 0.5f) * 512.f;
        uv[k] = CornerUV(v);
    }
    const glm::vec2 here = UVAt({214.5f, 481.5f}, s, c, uv);
    const glm::vec2 ddx = (UVAt({215.5f, 481.5f}, s, c, uv) - here) * 0.25f, ddy = (UVAt({214.5f, 482.5f}, s, c, uv) - here) * 0.25f;
    const float lambda = std::log2(std::max(glm::length(ddx), glm::length(ddy)) * 256.f);
    CHECK(Near(lambda, 1.03f, 0.005f) && std::ceil(lambda) == 2.f);
    const float inset = 0.5f * std::exp2(std::clamp(std::ceil(lambda), 0.f, 4.f)) / 256.f;
    CHECK(inset * 256.f == 2.f && Near(inset, 0.0078f, 0.00005f));
    // question: a lambda below 0: half a texel of level 0.
    CHECK(0.5f * std::exp2(std::clamp(std::ceil(-0.6f), 0.f, 4.f)) == 0.5f);
    // b05: rounded down at (380, 162): floor(3.98) = 3, half a texel of level 3 = 4 texels of level 0.
    CHECK(0.5f * std::exp2(std::floor(3.98f)) == 4.f);
}

// ================================================================ Step 5: Lesson 42's BindlessTable on App A's device

TRACE(byhand_step5)
{
    auto instance = Devices::InstanceBuilder().SetApplicationName("lesson 96 traces").SetValidation(true).Build();
    CHECK(instance.HasValue());
    if (!instance)
        return;
    const VkPhysicalDevice gpu = instance->EnumeratePhysicalDevices().at(0);
    Devices::DeviceFeatureSet features;   // Tiles::MakeDevice's set
    features.GraphicsOperations();
    features.Require(&VkPhysicalDeviceVulkan12Features::runtimeDescriptorArray)
        .Require(&VkPhysicalDeviceVulkan12Features::shaderSampledImageArrayNonUniformIndexing)
        .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingPartiallyBound)
        .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingSampledImageUpdateAfterBind)
        .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingUpdateUnusedWhilePending)
        .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingVariableDescriptorCount);
    Devices::DeviceBuilder builder;       // as the framework's App::State::MakeDevice, offscreen
    builder.SetPresentRequired(false);
    const bool applied = features.ApplyTo(builder, gpu).HasValue();
    CHECK(applied);
    auto device = builder.Build(*instance);
    CHECK(device.HasValue());
    if (!device)
        return;
    auto table = Descriptors::BindlessTable::Create(*device, 16u, 1u);
    CHECK(table.HasValue());   // Create accepts it: a table of 16 places
}
