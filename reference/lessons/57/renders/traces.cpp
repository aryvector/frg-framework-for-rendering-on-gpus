// Lesson 57's traces, each with a check for every state its comments claim (frgtools/traces.py 57 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine, and include the answer's
// Starfield.hpp (for Settings) and Poster.cpp (for Poster::Count, a public static function) by their place in the
// bundle. The shaders' arithmetic is traced on the CPU: Hash is the README's hash in C++, and GlowAt below works a
// pixel of App A's picture out from the README's rules (the sky, the sampler, the 13 x 13 average, the night), the way
// renders/model57a.py does with numpy. What each app does when one of its own lines is wrong is measured by
// renders/appvariants.py, not here: the byhand_ traces check the arithmetic of those By-hand answers.
// LavapipeLimits() asks this machine's only Vulkan device, lavapipe.
#include <Common/Colour.hpp>
#include <Pipelines/Compute.hpp>
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include "C:/tmp/bundle/lessons/57/answer/a/Source/Starfield.hpp"
#include "C:/tmp/bundle/lessons/57/answer/b/Source/Poster.cpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using namespace FRG::Common;
using namespace FRG::Pipelines;
using namespace FRG::Resources;
using Apps::Poster;
using Apps::Starfield;

static bool Near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }
static int Byte(float v) { return static_cast<int>(std::lround(v * 255.0f)); }   // as a UNORM byte, rounded

// The README's hash (sky.comp's and paint.comp's Hash), in C++: uint32_t wraps at 2^32 as GLSL's uint does.
static uint32_t Hash(uint32_t v)
{
    const uint32_t state = v * 747796405u + 2891336453u;
    const uint32_t word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

// The compute limits of this machine's only device, lavapipe, as QueryComputeLimits reads them (Lesson 55, Step 10).
static ComputeLimits LavapipeLimits()
{
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    VkInstance instance = VK_NULL_HANDLE;
    if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) return {};
    uint32_t n = 1u;
    VkPhysicalDevice gpu = VK_NULL_HANDLE;
    vkEnumeratePhysicalDevices(instance, &n, &gpu);
    VkPhysicalDeviceProperties p{};
    vkGetPhysicalDeviceProperties(gpu, &p);
    std::printf("  the device: %s\n", p.deviceName);
    const ComputeLimits limits = QueryComputeLimits(gpu);
    vkDestroyInstance(instance, nullptr);
    return limits;
}

// ---- App A's picture on the CPU, from the README's rules: sky.comp's sky, quantised to bytes as the R8G8B8A8_UNORM
// sky stores it; a sampler (linear or nearest, clamp to edge or repeat); glow.comp's tile entry, blur and night.
struct Rgb { float r, g, b; };
static Rgb gSky[128][128];
static void MakeSky(uint32_t seed, uint32_t stars)
{
    const int fx[4] = {14, 15, 19, 127}, fy[4] = {50, 70, 83, 76};
    const Rgb fixedColour[4] = {{1.f, 1.f, 1.f}, {1.f, 0.85f, 0.6f}, {0.6f, 0.8f, 1.f}, {1.f, 1.f, 1.f}};
    const Rgb tint[4] = {{0.7f, 0.8f, 1.f}, {1.f, 1.f, 1.f}, {1.f, 0.92f, 0.7f}, {1.f, 0.7f, 0.45f}};
    auto q = [](float v) { return std::round(std::clamp(v, 0.f, 1.f) * 255.f) / 255.f; };
    for (int y = 0; y < 128; ++y)
        for (int x = 0; x < 128; ++x)
        {
            const uint32_t h = Hash(uint32_t(x) + 128u * uint32_t(y) + 16384u * seed);
            Rgb c{0.f, 0.f, 0.f};
            if (h % 1000u < stars)
            {
                const float u = float((h >> 10) & 255u) / 255.f, b = 0.2f + 0.8f * u * u;
                const Rgb t = tint[(h >> 18) & 3u];
                c = {t.r * b, t.g * b, t.b * b};
            }
            for (int i = 0; i < 4; ++i)
                if (x == fx[i] && y == fy[i]) c = fixedColour[i];
            gSky[y][x] = {q(c.r), q(c.g), q(c.b)};
        }
}
struct How { bool nearest = false, repeat = false, corner = false; float glow = 4.f; };
static Rgb Texel(int x, int y, const How& how)
{
    if (how.repeat) { x = ((x % 128) + 128) % 128; y = ((y % 128) + 128) % 128; }
    else { x = std::clamp(x, 0, 127); y = std::clamp(y, 0, 127); }
    return gSky[y][x];
}
static Rgb Entry(int px, int py, const How& how)   // the tile's entry for pixel (px, py): the sky sampled once
{
    const float o = how.corner ? 0.f : 0.5f;
    const float s = (px + o) / 512.f, t = (py + o) / 512.f;
    if (how.nearest) return Texel(int(std::floor(s * 128.f)), int(std::floor(t * 128.f)), how);
    const float u = s * 128.f - 0.5f, v = t * 128.f - 0.5f;
    const int i = int(std::floor(u)), j = int(std::floor(v));
    const float a = u - i, b = v - j;
    const Rgb c00 = Texel(i, j, how), c10 = Texel(i + 1, j, how), c01 = Texel(i, j + 1, how), c11 = Texel(i + 1, j + 1, how);
    auto mix = [&](float p, float q, float r, float w) { return (p * (1 - a) + q * a) * (1 - b) + (r * (1 - a) + w * a) * b; };
    return {mix(c00.r, c10.r, c01.r, c11.r), mix(c00.g, c10.g, c01.g, c11.g), mix(c00.b, c10.b, c01.b, c11.b)};
}
struct Px { int r, g, b; };
static Px GlowAt(int px, int py, const How& how = {})   // the picture's bytes at (px, py), at 512 x 512
{
    Rgb sum{0.f, 0.f, 0.f};
    for (int dy = -6; dy <= 6; ++dy)
        for (int dx = -6; dx <= 6; ++dx)
        {
            const Rgb e = Entry(px + dx, py + dy, how);
            sum.r += e.r; sum.g += e.g; sum.b += e.b;
        }
    const float t = float(py) / 511.f;
    const Rgb night{(4 + 20 * t) / 255.f, (6 + 6 * t) / 255.f, (20 + 24 * t) / 255.f};
    const Rgb own = Entry(px, py, how);
    auto out = [&](float n, float o, float s) { return Byte(std::clamp(n + o + how.glow * s / 169.f, 0.f, 1.f)); };
    return {out(night.r, own.r, sum.r), out(night.g, own.g, sum.g), out(night.b, own.b, sum.b)};
}
static bool Is(Px p, int r, int g, int b, int tol) { return std::abs(p.r - r) <= tol && std::abs(p.g - g) <= tol && std::abs(p.b - b) <= tol; }

// =====================================================================================================================
// Step 11: the night's colour
TRACE(step11)
{
    Colour night = Colour::FromHex(0x040614);         // night: 4, 6, 20 over 255, the top row of the finished sky
    CHECK(Byte(night.r) == 4 && Byte(night.g) == 6 && Byte(night.b) == 20 && night.a == 1.0f);
    CHECK(Byte(4.0f / 255.0f) == 4 && Byte(20.0f / 255.0f) == 20);   // glow.comp's Night at row 0: (4, 6, 20) / 255
    VkClearColorValue clear = night.AsClearColor();   // clear.float32: 0.016, 0.024, 0.078, 1
    CHECK(Near(clear.float32[0], 0.016f, 0.0005f) && Near(clear.float32[1], 0.024f, 0.0005f) && Near(clear.float32[2], 0.078f, 0.0005f) && clear.float32[3] == 1.0f);
}

// Step 12: one texel of the sky, worked as sky.comp works it
TRACE(step12)
{
    uint32_t h = Hash(61u + 128u * 0u + 16384u * 57u);      // h: 3931497005; h % 1000 is 5, below 12: a star
    CHECK(h == 3931497005u && h % 1000u == 5u);
    uint32_t bits = (h >> 10) & 255u;                       // 120
    CHECK(bits == 120u);
    float u = bits / 255.0f;                                // 0.471
    CHECK(Near(u, 0.471f, 0.0005f));
    float brightness = 0.2f + 0.8f * u * u;                 // 0.377
    CHECK(Near(brightness, 0.377f, 0.0005f));
    uint32_t kind = (h >> 18) & 3u;                         // 1: white, so texel (61, 0) is 0.377 in every channel
    CHECK(kind == 1u);
    uint32_t fixed = Hash(14u + 128u * 50u + 16384u * 57u) % 1000u;   // 163: no random star at (14, 50)
    CHECK(fixed == 163u);
}

TRACE(byhand_step12)
{
    int stars = 0, first = -1;
    for (uint32_t i = 0; i < 16384u; ++i)
        if (Hash(i + 16384u * 57u) % 1000u < 12u) { ++stars; if (first < 0) first = int(i); }
    CHECK(stars == 213 && first == 61);                     // 213 stars at seed 57; texel (61, 0) is the first
    CHECK(Near(0.2f + 0.8f * 0.f * 0.f, 0.2f, 0.f) && Near(0.2f + 0.8f * 1.f * 1.f, 1.0f, 0.00001f));   // u = 0 and 1
    CHECK(Near(0.2f + 0.8f * 0.5f * 0.5f, 0.4f, 0.00001f));                 // u = 0.5
    const int fx[4] = {14, 15, 19, 127}, fy[4] = {50, 70, 83, 76};
    for (int i = 0; i < 4; ++i) CHECK(Hash(uint32_t(fx[i]) + 128u * uint32_t(fy[i]) + 16384u * 57u) % 1000u >= 12u);
    CHECK(Hash(0u + 16384u * 57u) == 2025652619u);        // texel (0, 0): 16384 x 57 = 933888
    CHECK(16384u * 57u == 933888u);
}

// Step 13: what the C++ pushes, and the sky's groups
TRACE(step13)
{
    size_t bytes = sizeof(Starfield::Settings);                 // 12: seed at byte 0, stars at 4, glow at 8
    CHECK(bytes == 12u && offsetof(Starfield::Settings, seed) == 0u && offsetof(Starfield::Settings, stars) == 4u);
    size_t glow = offsetof(Starfield::Settings, glow);          // 8
    CHECK(glow == 8u);
    DispatchSize sky = DispatchFor({128, 128, 1}, {8, 8, 1});   // sky: 16 x 16 x 1, one invocation a texel
    CHECK(sky.x == 16u && sky.y == 16u && sky.z == 1u && sky.x * 8u == 128u);
    int32_t first = 14 * 4, last = 14 * 4 + 3;                  // 56 and 59: at 4 times, texel 14 is columns 56 to 59
    CHECK(first == 56 && last == 59 && 512 / 128 == 4);
}

TRACE(byhand_step13)
{
    // Settings with glow first: sky.comp reads glow's bits as the seed.
    CHECK(std::bit_cast<uint32_t>(4.0f) == 1082130432u);
    CHECK(57 / 4 == 14 && 202 / 4 == 50);                       // pixel (57, 202) shows texel (14, 50)
}

// Step 14: group (4, 17)'s tile
TRACE(step14)
{
    int first = 4 * 16 - 6;          // 58: group (4, 17) covers columns 64 to 79; its tile starts 6 before
    CHECK(first == 58 && 4 * 16 == 64 && 4 * 16 + 15 == 79);
    int top = 17 * 16 - 6;           // 266: and at row 266, 6 above the group's first row, 272
    CHECK(top == 266 && 17 * 16 == 272);
    int entries = 28 * 28;           // 784: 3 x 256 + 16
    CHECK(entries == 784 && entries == 3 * 256 + 16);
    int own = (9 + 6) * 28 + (2 + 6);   // 428: pixel (66, 281) is invocation (2, 9); its entry is (8, 15)
    CHECK(own == 428 && 66 - 64 == 2 && 281 - 272 == 9 && first + own % 28 == 66 && top + own / 28 == 281);
}

TRACE(byhand_step14)
{
    // The loop of invocation 5 and of invocation 20: i from k while below 784, adding 256.
    std::vector<int> five, twenty;
    for (int i = 5; i < 784; i += 256) five.push_back(i);
    for (int i = 20; i < 784; i += 256) twenty.push_back(i);
    CHECK((five == std::vector<int>{5, 261, 517, 773}) && (twenty == std::vector<int>{20, 276, 532}));
    // Entry 773 is tile (17, 27): pixel (58 + 17, 266 + 27) = (75, 293), in the bottom halo row.
    CHECK(773 % 28 == 17 && 773 / 28 == 27 && 58 + 17 == 75 && 266 + 27 == 293);
    // The blur of (66, 281) reads tile columns 2 to 14: pixels 60 to 72, 60 to 63 in the halo.
    CHECK(8 - 6 == 2 && 8 + 6 == 14 && 58 + 2 == 60 && 58 + 14 == 72);
    // The pixel's sample: the white star's weight in entry (55, 201) (Step 7's figure)
    const float across = (55 + 0.5f) / 512 * 128 - 0.5f, down = (201 + 0.5f) / 512 * 128 - 0.5f;
    CHECK(across == 13.375f && down == 49.875f && (across - 13.f) * (down - 49.f) == 0.328125f);
    // The README's picture at the checks' pixels, worked on the CPU: what the spec expects, within its 3 levels.
    MakeSky(57u, 12u);
    CHECK(Is(GlowAt(55, 201), 192, 189, 210, 3) && Is(GlowAt(50, 201), 39, 36, 57, 3) && Is(GlowAt(66, 281), 99, 81, 84, 3));
    CHECK(Is(GlowAt(82, 338), 62, 69, 110, 3) && Is(GlowAt(0, 305), 16, 10, 34, 3));
    How noGlow; noGlow.glow = 0.f;
    CHECK(Is(GlowAt(50, 201, noGlow), 12, 8, 29, 0));         // --glow 0: the night alone at (50, 201)
    How corner; corner.corner = true;                          // the pixel's corner (run a08: 157, 153, 174)
    CHECK(Is(GlowAt(55, 201, corner), 157, 153, 174, 1));
    // Divided by 13, not 169: the glow at (50, 201) is the spec's pixel less the night (--glow 0 above): in red
    // 39 - 12 = 27 levels, 0.106 of full, 4 x 0.0265; 13 times that is 1.38, past 1, and green and blue more: white.
    const float glowRed = (39.f - 12.f) / 255.f;
    CHECK(Near(glowRed, 0.106f, 0.0005f) && Near(glowRed / 4.f, 0.0265f, 0.0001f) && Near(glowRed * 13.f, 1.38f, 0.005f));
    CHECK(glowRed * 13.f > 1.f && (36.f - 8.f) / 255.f > glowRed && (57.f - 29.f) / 255.f > glowRed);
}

// Step 15: the sampler's defaults, the tile's bytes, the picture's groups
TRACE(step15)
{
    SamplerDesc defaults;                                        // defaults: magFilter Linear, addressU Repeat
    CHECK(defaults.magFilter == Filter::Linear && defaults.minFilter == Filter::Linear && defaults.addressU == AddressMode::Repeat && defaults.addressV == AddressMode::Repeat);
    ComputeLimits limits = LavapipeLimits();                                         //~
    CHECK(limits.maxSharedMemorySize == 32768u);
    bool fits = SharedMemoryFits(28 * 28 * 16, limits);          // true: 12544 bytes, inside lavapipe's 32768
    CHECK(fits && 28 * 28 * 16 == 12544);
    DispatchSize glow = DispatchFor({512, 512, 1}, {16, 16, 1});   // glow: 32 x 32 x 1
    CHECK(glow.x == 32u && glow.y == 32u && glow.z == 1u);
    std::vector<std::string> problems = ValidateDispatch(glow, {16, 16, 1}, limits);   // empty: inside every limit
    CHECK(problems.empty());
}

TRACE(byhand_step15)
{
    MakeSky(57u, 12u);
    How nearest; nearest.nearest = true;                        // run a07: 108, 105, 126
    CHECK(Is(GlowAt(55, 201, nearest), 108, 105, 126, 0));
    How repeat; repeat.repeat = true;                           // run a09: 197, 190, 215
    CHECK(Is(GlowAt(0, 305, repeat), 197, 190, 215, 1));
    CHECK(16384u > 12544u);                                     // every device's least, and the tile
}

// Step 16: the barriers the layout changes record
TRACE(step16)
{
    VkImageLayout sampled = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;   // where the glow pass samples the sky
    VkImageLayout copied = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;        // where the blit reads the picture
    BarrierMasks sky = ComputeBarrierMasks(VK_IMAGE_LAYOUT_GENERAL, sampled);
    // sky: from ALL_COMMANDS and MEMORY_WRITE, to the vertex, fragment and compute shaders and SHADER_READ
    CHECK(sky.valid && sky.srcStage == VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT && sky.srcAccess == VK_ACCESS_2_MEMORY_WRITE_BIT);
    CHECK(sky.dstStage == (VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT) && sky.dstAccess == VK_ACCESS_2_SHADER_READ_BIT);
    BarrierMasks picture = ComputeBarrierMasks(VK_IMAGE_LAYOUT_GENERAL, copied);
    // picture: from ALL_COMMANDS and MEMORY_WRITE, to TRANSFER and TRANSFER_READ
    CHECK(picture.valid && picture.srcStage == VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT && picture.srcAccess == VK_ACCESS_2_MEMORY_WRITE_BIT);
    CHECK(picture.dstStage == VK_PIPELINE_STAGE_2_TRANSFER_BIT && picture.dstAccess == VK_ACCESS_2_TRANSFER_READ_BIT);
}

TRACE(byhand_step16)
{
    const BarrierMasks fromUndefined = ComputeBarrierMasks(VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    CHECK(fromUndefined.valid && fromUndefined.srcStage == VK_PIPELINE_STAGE_2_NONE && fromUndefined.srcAccess == VK_ACCESS_2_NONE);
}

// Step 17: the paper
TRACE(step17)
{
    Colour paper = Colour::FromHex(0xEDE3D0);          // paper: 237, 227, 208 over 255
    CHECK(Byte(paper.r) == 237 && Byte(paper.g) == 227 && Byte(paper.b) == 208);
}

// Step 18: the sun's pixel
TRACE(step18)
{
    float x = (319 + 0.5f) / 470;                                 // 0.680: picture pixel (319, 125), across
    CHECK(Near(x, 0.680f, 0.0005f));
    float y = (125 + 0.5f) / 250;                                 // 0.502: and down
    CHECK(Near(y, 0.502f, 0.0005f));
    float d = std::hypot((x - 0.68f) * 470 / 250, y - 0.50f);     // 0.002: inside the sun, under 0.085
    CHECK(Near(d, 0.002f, 0.0005f) && d < 0.085f);
    float green = 0.96f * 255;                                    // 244.8: the sun's green, stored as 245
    CHECK(Near(green, 244.8f, 0.0005f) && Byte(0.96f) == 245 && Byte(1.0f) == 255 && Byte(0.80f) == 204);
}

TRACE(byhand_step18)
{
    CHECK(470 / 16 == 29 && 470 % 16 == 6 && 250 / 16 == 15 && 250 % 16 == 10);
    CHECK(30 * 16 - 470 == 10 && 16 * 16 - 250 == 6);
    // The grain at (319, 125): (h & 255) / 255 - 0.5, times 6 levels: within 3 either way.
    const float grain = (float(Hash(319u + 4096u * 125u) & 255u) / 255.f - 0.5f) * 6.f;
    CHECK(std::fabs(grain) <= 3.f);
}

// Step 19: the picture's groups, and where it lands
TRACE(step19)
{
    DispatchSize groups = DispatchFor({470, 250, 1}, {16, 16, 1});   // groups: 30 x 16 x 1
    CHECK(groups.x == 30u && groups.y == 16u && groups.z == 1u);
    uint32_t idle = groups.x * 16 * groups.y * 16 - 470 * 250;      // 5380: invocations with no pixel
    CHECK(idle == 5380u);
    int32_t px = 21 + 319, py = 16 + 125;                            // (340, 141): picture pixel (319, 125) on the poster
    CHECK(px == 340 && py == 141);
}

TRACE(byhand_step19)
{
    CHECK(21 + 470 == 491 && 16 + 250 == 266);
    CHECK(30u * 16u * 16u * 16u == 122880u && 122880u - 117500u == 5380u);
}

// Step 20: a pixel's bin
TRACE(step20)
{
    float loaded = 245.0f / 255.0f;                           // 0.961: what imageLoad gives for a stored 245
    CHECK(Near(loaded, 0.961f, 0.0005f));
    uint32_t byte = uint32_t(std::round(loaded * 255.0f));    // 245: the byte again, exactly
    CHECK(byte == 245u);
    uint32_t bin = (255u + byte + 204u) / 12u;                // 58: the sun's bin
    CHECK(bin == 58u);
    uint32_t last = (255u + 255u + 255u) / 12u;               // 63: white, the last of the 64
    CHECK(last == 63u);
}

TRACE(byhand_step20)
{
    for (int b = 0; b < 256; ++b) CHECK(uint32_t(std::round((float(b) / 255.0f) * 255.0f)) == uint32_t(b));   // every byte
    CHECK(16u * 16u - 1u == 255u);                            // case 1 x 1: one group, 255 invocations with no pixel
    CHECK((0u + 0u + 0u) / 12u == 0u && (11u) / 12u == 0u && 12u / 12u == 1u);
}

// Step 21: the groups of three cases, and the buffer
TRACE(step21)
{
    DispatchSize one = DispatchFor({1, 1, 1}, {16, 16, 1});       // one: 1 x 1 x 1, 255 invocations with no pixel
    CHECK(one.x == 1u && one.y == 1u && one.z == 1u);
    DispatchSize less = DispatchFor({15, 15, 1}, {16, 16, 1});    // less: 1 x 1 x 1; rounded down it would be 0
    CHECK(less.x == 1u && less.y == 1u);
    WRONG("dispatch_rounds_down", less.x == 0u && less.y == 0u);
    DispatchSize odd = DispatchFor({33, 47, 1}, {16, 16, 1});     // odd: 3 x 3 x 1
    CHECK(odd.x == 3u && odd.y == 3u);
    size_t bytes = 64 * sizeof(uint32_t);                         // 256: the counts buffer
    CHECK(bytes == 256u);
}

TRACE(byhand_step21)
{
    const DispatchSize column = DispatchFor({1, 250, 1}, {16, 16, 1});
    CHECK(column.x == 1u && column.y == 16u);
    const DispatchSize p17 = DispatchFor({17, 17, 1}, {16, 16, 1});
    CHECK(p17.x == 2u && p17.y == 2u && 4u * 256u - 289u == 735u);
    WRONG("dispatch_rounds_down", DispatchFor({17, 17, 1}, {16, 16, 1}).x == 1u);
}

// Step 22: bin 15's bar, as bars.vert works it
TRACE(step22)
{
    float up = std::min(std::sqrt(12394.0f) / 128.0f, 1.0f);   // 0.870: bin 15's 12394 pixels, of the chart's height
    CHECK(Near(up, 0.870f, 0.0005f));
    float rows = up * 150.0f;                                   // 130.5: the bar is rows 305 to 434
    CHECK(Near(rows, 130.5f, 0.05f) && Near(285.0f + 150.0f - rows, 304.5f, 0.05f));
    float across = 15.0f / 64.0f;                               // 0.234: its left edge, of the chart's width
    CHECK(Near(across, 0.234f, 0.0005f));
    float t = 15.0f / 63.0f;                                    // 0.238: its colour, from violet toward amber
    CHECK(Near(t, 0.238f, 0.0005f));
    float red = 0.42f + (1.0f - 0.42f) * t;                     // 0.558: 142 as a byte
    CHECK(Near(red, 0.558f, 0.0005f) && Byte(red) == 142);
}

TRACE(byhand_step22)
{
    const float t15 = 15.0f / 63.0f, t58 = 58.0f / 63.0f;
    CHECK(Byte(0.36f + (0.82f - 0.36f) * t15) == 120 && Byte(0.85f + (0.35f - 0.85f) * t15) == 186);   // 142, 120, 186
    CHECK(Byte(0.42f + 0.58f * t58) == 243 && Byte(0.36f + 0.46f * t58) == 200 && Byte(0.85f - 0.5f * t58) == 99);
    const float sun = std::min(std::sqrt(866.0f) / 128.0f, 1.0f) * 150.0f;    // 34.5 rows: rows 401 to 434
    CHECK(Near(sun, 34.5f, 0.05f) && 32 + 7 * 58 == 438 && 32 + 7 * 58 + 5 == 443);
    CHECK(448 / 64 == 7 && 32 + 7 * 15 == 137 && 32 + 7 * 15 + 5 == 142);
    CHECK(std::sqrt(16384.0f) / 128.0f == 1.0f);                 // a count of 16384 fills the chart
}

// Step 23: bar 15's edge, through two viewports
TRACE(step23)
{
    float clip = 0.234375f * 2.0f - 1.0f;                  // -0.531: bar 15's left edge in clip space
    CHECK(clip == -0.53125f);
    float chart = 32.0f + (clip + 1.0f) / 2.0f * 448.0f;   // 137: on the poster, with the chart's viewport
    CHECK(chart == 137.0f);
    float whole = 0.0f + (clip + 1.0f) / 2.0f * 512.0f;    // 120: with the whole target's viewport
    CHECK(whole == 120.0f);
}

// Step 24: Poster::Count on a picture of 2 x 2
TRACE(step24)
{
    std::vector<std::byte> rgba(2 * 2 * 4, std::byte{0});          // 2 x 2 pixels, every byte 0: black
    rgba[4] = rgba[5] = rgba[6] = std::byte{255};                    // pixel (1, 0) white
    std::array<uint32_t, 64> all = Poster::Count(rgba, 2, 2, 2);     // all[0]: 3, all[63]: 1
    CHECK(all[0] == 3u && all[63] == 1u);
    std::array<uint32_t, 64> left = Poster::Count(rgba, 2, 1, 2);    // left[0]: 2, left[63]: 0: column 0 only
    CHECK(left[0] == 2u && left[63] == 0u);
    int32_t tile = 21 + 60 * 7;                                      // 441: tile 7, the whole picture's, starts at 441
    CHECK(tile == 441 && tile + 25 == 466);
}

TRACE(byhand_step24)
{
    std::vector<std::byte> rgba(2 * 2 * 4, std::byte{0});
    rgba[4] = rgba[5] = rgba[6] = std::byte{255};
    const auto top = Poster::Count(rgba, 2, 2, 1);                   // row 0 only: one black, one white
    CHECK(top[0] == 1u && top[63] == 1u);
    CHECK(21 + 60 * 0 + 25 == 46 && 452 + 18 == 470);                // tile 0's middle, (46, 470)
}
