// Lesson 62's traces, each with a check for every state its comments claim (frgtools/traces.py 62 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine, and include the answers'
// Sparkle.hpp and Heatmap.hpp (for the public structs Sparkle::Lanes and Heatmap::Ramp) by their place in the bundle.
// The sky's brightness and the field's cells are made here as the READMEs say (Hash, Brightness, Chance below), so every
// number the page quotes from them is checked against the data. What the apps do with each mistake is measured by
// renders/appvariants.py (appvariants.out), not here: the byhand_ traces check the arithmetic of those By-hand answers.
// LavapipeSubgroups() and Lavapipe() ask this machine's only Vulkan device, lavapipe.
#include <Common/Colour.hpp>
#include <Core/Flags.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Rasterizer/Multisample.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include "C:/tmp/bundle/lessons/62/answer/a/Source/Sparkle.hpp"
#include "C:/tmp/bundle/lessons/62/answer/b/Source/Heatmap.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

using namespace FRG::Common;
using namespace FRG::Devices;
using namespace FRG::Rasterizer;
using Apps::Heatmap;
using Apps::Sparkle;

static bool Near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }
static long Stored(float of255) { return std::lround(of255); }   // a value of 0 to 255 as a UNORM byte, rounded

// The READMEs' hash, in 32-bit unsigned arithmetic (both apps' shaders have it).
static uint32_t Hash(uint32_t x, uint32_t y, uint32_t z)
{
    uint32_t h = x * 0x8da6b343u ^ y * 0xd8163841u ^ z * 0xcb1ab31fu;
    h ^= h >> 16; h *= 0x7feb352du;
    h ^= h >> 15; h *= 0x846ca68bu;
    h ^= h >> 16;
    return h;
}
// App A's star at cell (cx, cy), as Apps/62a/README.md gives it.
static float Brightness(int cx, int cy, uint32_t seed)
{
    const float u = float(Hash(uint32_t(cx), uint32_t(cy), seed) >> 8) / 16777216.0f;
    const float across = (float(cy) + 0.6f * float(cx) - 44.0f) / 9.0f;
    return u * (0.2f + 0.8f * std::exp(-across * across));
}
// The 64 values of tile (tx, ty), by place, with places in order (this GPU: place = subgroup * 8 + lane).
static std::array<float, 64> TileValues(int tx, int ty)
{
    std::array<float, 64> v{};
    for (int p = 0; p < 64; ++p) v[p] = Brightness(tx * 8 + p % 8, ty * 8 + p / 8, 62u);
    return v;
}
// The largest of n consecutive places from first: one subgroup's subgroupMax when its lanes hold those places.
static float MaxOf(const std::array<float, 64>& v, int first, int n)
{
    return *std::max_element(v.begin() + first, v.begin() + first + n);
}
// The page's 8 maxima, each within 0.0005 of its row's (subgroup's) largest.
static bool RowsMatch(const float* maxima, const std::array<float, 64>& v)
{
    for (int r = 0; r < 8; ++r)
        if (!Near(maxima[r], MaxOf(v, r * 8, 8), 0.0005f)) return false;
    return true;
}
// App B's Chance, as Apps/62b/README.md gives it: whole numbers only.
static uint32_t Chance(int x, int y)
{
    const int spots[3][3] = {{120, 140, 150}, {390, 110, 110}, {300, 340, 170}};
    uint32_t c = 2048u;
    for (const auto& s : spots)
    {
        const int inside = s[2] * s[2] - ((x - s[0]) * (x - s[0]) + (y - s[1]) * (y - s[1]));
        if (inside > 0) c += uint32_t(inside * 256 / (s[2] * s[2])) * 240u;
    }
    return std::min(c, 65535u);
}
static bool Full(int x, int y) { return (Hash(uint32_t(x), uint32_t(y), 62u) & 0xFFFFu) < Chance(x, y); }
static uint32_t CountTile(int i)
{
    uint32_t n = 0;
    for (int y = (i / 8) * 64; y < (i / 8) * 64 + 64; ++y)
        for (int x = (i % 8) * 64; x < (i % 8) * 64 + 64; ++x) n += Full(x, y) ? 1u : 0u;
    return n;
}
// The ramp of App B at t, mixed in light, as the stored bytes an _SRGB image keeps (before rounding).
static void Ramp(float t, bool inLight, float out[3])
{
    const uint32_t hex[5] = {0x1B1A3Au, 0x5E2A7Eu, 0xC23B5Bu, 0xF2903Eu, 0xF9E88Bu};
    const float x = std::clamp(t, 0.0f, 1.0f) * 4.0f;
    const int i = std::min(int(x), 3);
    const float f = x - float(i);
    for (int c = 0; c < 3; ++c)
    {
        const float a = float((hex[i] >> (16 - 8 * c)) & 255u) / 255.0f, b = float((hex[i + 1] >> (16 - 8 * c)) & 255u) / 255.0f;
        out[c] = inLight ? LinearToSrgb(SrgbToLinear(a) * (1.0f - f) + SrgbToLinear(b) * f) * 255.0f
                         : (a * (1.0f - f) + b * f) * 255.0f;
    }
}

static VkPhysicalDevice Lavapipe(VkInstance& instance)
{
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) return VK_NULL_HANDLE;
    uint32_t n = 1u;
    VkPhysicalDevice gpu = VK_NULL_HANDLE;
    vkEnumeratePhysicalDevices(instance, &n, &gpu);
    VkPhysicalDeviceProperties p{};
    vkGetPhysicalDeviceProperties(gpu, &p);
    std::printf("  the device: %s\n", p.deviceName);
    return gpu;
}
struct Subgroups { uint32_t size, minSize, maxSize, operations, stages; };
static Subgroups LavapipeSubgroups()
{
    VkInstance instance = VK_NULL_HANDLE;
    const VkPhysicalDevice gpu = Lavapipe(instance);
    VkPhysicalDeviceSubgroupSizeControlProperties sizes{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_SIZE_CONTROL_PROPERTIES};
    VkPhysicalDeviceSubgroupProperties sg{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES, &sizes};
    VkPhysicalDeviceProperties2 p{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &sg};
    vkGetPhysicalDeviceProperties2(gpu, &p);
    vkDestroyInstance(instance, nullptr);
    return {sg.subgroupSize, sizes.minSubgroupSize, sizes.maxSubgroupSize, sg.supportedOperations, sg.supportedStages};
}

// =====================================================================================================================
// Step 9: the night
TRACE(step9)
{
    Colour night = Colour::FromHex(0x050814);          // night: r 0.020, g 0.031, b 0.078: each byte over 255
    CHECK(Near(night.r, 0.020f, 0.0005f) && Near(night.g, 0.031f, 0.0005f) && Near(night.b, 0.078f, 0.0005f));
    CHECK(Stored(night.r * 255.0f) == 5 && Stored(night.g * 255.0f) == 8 && Stored(night.b * 255.0f) == 20);
    VkClearColorValue clear = night.AsClearColor();    // clear.float32: 0.020, 0.031, 0.078, 1
    CHECK(clear.float32[0] == night.r && clear.float32[1] == night.g && clear.float32[2] == night.b && clear.float32[3] == 1.0f);
}

// Step 10: the sizes before the call, the operations as a set, and the push constants
TRACE(step10)
{
    const Subgroups lp = LavapipeSubgroups();                                   //~
    VkPhysicalDeviceSubgroupSizeControlProperties range{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_SIZE_CONTROL_PROPERTIES};
                                                       // range.minSubgroupSize 0, maxSubgroupSize 0: not filled yet
    CHECK(range.minSubgroupSize == 0u && range.maxSubgroupSize == 0u && range.pNext == nullptr);
    CHECK(lp.minSize == 8u && lp.maxSize == 8u && lp.size == 8u && (lp.stages & VK_SHADER_STAGE_COMPUTE_BIT) != 0u);
    uint32_t supported = 0x6FF;                        // lavapipe's supportedOperations: 10 bits, basic to rotate clustered
    CHECK(supported == lp.operations && supported == (0xFFu | VK_SUBGROUP_FEATURE_ROTATE_BIT | VK_SUBGROUP_FEATURE_ROTATE_CLUSTERED_BIT));
    SubgroupOps ops = SubgroupOps::FromMask(supported);
    CHECK(ops.Mask() == 0x6FFu);
    bool enough = ops.Contains(SubgroupOp::Basic | SubgroupOp::Vote | SubgroupOp::Arithmetic);   // true
    CHECK(enough);
    bool exact = ops == (SubgroupOp::Basic | SubgroupOp::Vote | SubgroupOp::Arithmetic);        // false: 7 more
    CHECK(!exact && std::popcount(0x6FFu & ~uint32_t(VK_SUBGROUP_FEATURE_BASIC_BIT | VK_SUBGROUP_FEATURE_VOTE_BIT | VK_SUBGROUP_FEATURE_ARITHMETIC_BIT)) == 7);
    Sparkle::Lanes lanes{8, 8, 62};                    // 12 bytes: fewest at 0, most at 4, seed at 8
    CHECK(sizeof(lanes) == 12u && offsetof(Sparkle::Lanes, fewest) == 0u && offsetof(Sparkle::Lanes, most) == 4u && offsetof(Sparkle::Lanes, seed) == 8u);
    CHECK(lanes.fewest == 8u && lanes.most == 8u && lanes.seed == 62u);
}

// Step 11: the sky's bytes, and the push-constant range
TRACE(step11)
{
    VkDeviceSize skyBytes = 512 * 512 * 4;             // 1048576: R8G8B8A8_UNORM, 4 bytes a pixel, the shader's rgba8
    CHECK(skyBytes == 1048576u);
    uint32_t range = sizeof(Sparkle::Lanes);           // 12: the push-constant range, compute stage, from offset 0
    CHECK(range == 12u);
}

// Step 12: tile (3, 2), worked on the CPU as the shader works it
TRACE(step12)
{
    const std::array<float, 64> tile = TileValues(3, 2);                        //~
    uint32_t place = 5 * 8 + 7;                        // 47: subgroup 5's lane 7, on this GPU
    CHECK(place == 47u);
    int cx = 3 * 8 + 47 % 8, cy = 2 * 8 + 47 / 8;      // (31, 21): cell (7, 5) of tile (3, 2)
    CHECK(cx == 31 && cy == 21 && 47 % 8 == 7 && 47 / 8 == 5);
    float u = float(Hash(31, 21, 62) >> 8) / 16777216.0f;      // 0.968: the hash's top 24 bits, from 0 to 1
    CHECK(Near(u, 0.968f, 0.0005f) && u >= 0.0f && u < 1.0f);
    float across = (21 + 0.6f * 31 - 44) / 9;          // -0.489: how far the cell is from the band's middle
    CHECK(Near(across, -0.489f, 0.0005f));
    float b = u * (0.2f + 0.8f * std::exp(-across * across));  // 0.803: this cell's star
    CHECK(Near(b, 0.803f, 0.0005f) && b == tile[47]);
    float maxima[8] = {0.449f, 0.349f, 0.440f, 0.581f, 0.437f, 0.803f, 0.754f, 0.618f};   // rows 0 to 7's brightest
    CHECK(RowsMatch(maxima, tile));
    float brightest = *std::max_element(maxima, maxima + 8);   // 0.803: subgroup 5's, the tile's brightest
    CHECK(brightest == maxima[5] && Near(MaxOf(tile, 0, 64), b, 0.0f));
    CHECK(std::count(tile.begin(), tile.end(), MaxOf(tile, 0, 64)) == 1 && std::max_element(tile.begin(), tile.end()) - tile.begin() == 47);
    float red = 0.02f + 0.10f * brightest * brightest; // 0.085: the glow's red, stored as 22 of 255
    CHECK(Near(red, 0.085f, 0.0006f) && Stored(red * 255.0f) == 22);
    CHECK(Stored((0.03f + 0.18f * b * b) * 255.0f) == 37 && Stored((0.08f + 0.42f * b * b) * 255.0f) == 90);
    CHECK(46 / 8 == 47 / 8);   // the glow (22, 37, 90); cell (6, 5), place 46, is in subgroup 5 too
}

TRACE(byhand_step12)
{
    const std::array<float, 64> tile = TileValues(3, 2);
    // a01: row 1's own brightest, 0.349, not 0.803
    CHECK(Near(MaxOf(tile, 8, 8), 0.349f, 0.0005f));
    // a02: 2 entries read: the larger of rows 0 and 1, 0.449
    CHECK(Near(std::max(MaxOf(tile, 0, 8), MaxOf(tile, 8, 8)), 0.449f, 0.0005f) && 64 / 32 == 2);
    // a05: cell (6, 6), place 54, 0.754, is row 6's brightest
    CHECK(Near(tile[54], 0.754f, 0.0005f) && MaxOf(tile, 48, 8) == tile[54] && 54 % 8 == 6 && 54 / 8 == 6);
    // a10: at 4 lanes a tile has 16 subgroups
    CHECK(64 / 4 == 16 && 64 / 8 == 8);
    // Step 2: subgroup 2's lane 5
    CHECK(2 * 8 + 5 == 21);
}

// Step 13: the legend at the lamp's check
TRACE(step13)
{
    int x = 4 * 64 + 44;                               // 300: group 4's place 44
    CHECK(x == 300);
    uint32_t fewest = 8, most = 8, size = 8;           // the device's two sizes, pushed, and gl_SubgroupSize, here
    CHECK(fewest == LavapipeSubgroups().minSize && most == LavapipeSubgroups().maxSize && size == LavapipeSubgroups().size);
    bool green = fewest <= size && size <= most;       // true: the lamp is green
    CHECK(green);
    int slot = 300 / 8, inSlot = 300 % 8;              // 37 and 4: slot 37 of the ruler's 64, past the first 8
    CHECK(slot == 37 && inSlot == 4 && slot >= 8 && slot < 64);
    long g = std::lround(0.24f * 255);                 // 61: the lamp's green, 0.06, 0.24, 0.10, stored as 15, 61, 26
    CHECK(g == 61 && std::lround(0.06f * 255) == 15 && std::lround(0.10f * 255) == 26);
}

// Step 14: the groups and the blit's corners
TRACE(step14)
{
    uint32_t groupsX = 512 / 64, groupsY = 512 / 64;   // 8 and 8: 8 x 7 tiles, then the legend's row of 8 groups
    CHECK(groupsX == 8u && groupsY == 8u && 448u / 64u == 7u);
    VkOffset3D skyEnd{512, 512, 1};                    // the blit's source: from (0, 0, 0) to the sky's far corner
    CHECK(skyEnd.x == 512 && skyEnd.y == 512 && skyEnd.z == 1);
    VkOffset3D targetEnd{512, 512, 1};                 // its destination: TargetWidth(), TargetHeight(), 1, here the same
    CHECK(targetEnd.x == skyEnd.x && targetEnd.y == skyEnd.y && targetEnd.z == 1);
}

// Step 15: the brightest star of tile (3, 2) through the tree
TRACE(step15)
{
    std::array<float, 64> tree = TileValues(3, 2);                              //~
    auto round = [&](uint32_t s) { for (uint32_t p = 0; p < s; ++p) tree[p] = std::max(tree[p], tree[p + s]); };  //~
    const float star = tree[47];                                                //~
    uint32_t lane = 47;                                // the star's place: tree[47] holds 0.803
    CHECK(lane == 47u && Near(star, 0.803f, 0.0005f));
    round(32u);                                                                 //~
    lane = lane % 32;                                  // 15: stride 32: lane 15 keeps the larger of tree[15] and tree[47]
    CHECK(lane == 15u && tree[lane] == star);
    round(16u);                                                                 //~
    lane = lane % 16;                                  // 15: stride 16: lane 15 is below it, keeps its value
    CHECK(lane == 15u && tree[lane] == star && 15u < 16u);
    round(8u);                                                                  //~
    lane = lane % 8;                                   // 7: stride 8
    CHECK(lane == 7u && tree[lane] == star);
    round(4u);                                                                  //~
    lane = lane % 4;                                   // 3: stride 4
    CHECK(lane == 3u && tree[lane] == star);
    round(2u);                                                                  //~
    lane = lane % 2;                                   // 1: stride 2
    CHECK(lane == 1u && tree[lane] == star);
    round(1u);                                                                  //~
    lane = lane % 1;                                   // 0: stride 1: tree[0] is 0.803, the subgroups' answer
    CHECK(lane == 0u && tree[0] == star && tree[0] == MaxOf(TileValues(3, 2), 0, 64));
}

TRACE(byhand_step15)
{
    // r02: from stride 16, lanes 32 to 63 are never compared, and the star sits in lane 47
    std::array<float, 64> t = TileValues(3, 2);
    for (uint32_t s = 16u; s > 0u; s /= 2u)
        for (uint32_t p = 0; p < s; ++p) t[p] = std::max(t[p], t[p + s]);
    CHECK(t[0] != TileValues(3, 2)[47] && 47u >= 32u);
    // r03: adding gives the tile's sum, not its largest
    std::array<float, 64> a = TileValues(3, 2);
    for (uint32_t s = 32u; s > 0u; s /= 2u)
        for (uint32_t p = 0; p < s; ++p) a[p] = a[p] + a[p + s];
    CHECK(a[0] != TileValues(3, 2)[47]);
    // every tile's tree, run as the shader runs it, gives that tile's largest, bit for bit
    bool all = true;
    for (int ty = 0; ty < 7; ++ty)
        for (int tx = 0; tx < 8; ++tx)
        {
            std::array<float, 64> v = TileValues(tx, ty);
            const float largest = MaxOf(v, 0, 64);
            for (uint32_t s = 32u; s > 0u; s /= 2u)
                for (uint32_t p = 0; p < s; ++p) v[p] = std::max(v[p], v[p + s]);
            if (v[0] != largest) all = false;
        }
    CHECK(all);
}

// Step 16: App B's background
TRACE(step16)
{
    Colour background = Colour::FromHex(0x0E1018);     // r 0.055, g 0.063, b 0.094: stored as 14, 16, 24
    CHECK(Near(background.r, 0.055f, 0.0005f) && Near(background.g, 0.063f, 0.0005f) && Near(background.b, 0.094f, 0.0005f));
    CHECK(Stored(background.r * 255.0f) == 14 && Stored(background.g * 255.0f) == 16 && Stored(background.b * 255.0f) == 24);
}

// Step 17: the format and the count of samples on lavapipe
TRACE(step17)
{
    VkInstance instance = VK_NULL_HANDLE;                                       //~
    const VkPhysicalDevice gpu = Lavapipe(instance);                            //~
    VkFormat format = VK_FORMAT_R8G8B8A8_SRGB;         // the twin of the target's R8G8B8A8_UNORM: the same 4 bytes
    CHECK(format == VK_FORMAT_R8G8B8A8_SRGB);
    std::array<VkFormat, 1> formats{format};
    auto chosen = ChooseSampleCount(gpu, formats, VK_SAMPLE_COUNT_4_BIT);   // VK_SAMPLE_COUNT_4_BIT: lavapipe allows 4
    CHECK(chosen.HasValue() && chosen.Value() == VK_SAMPLE_COUNT_4_BIT);
    vkDestroyInstance(instance, nullptr);                                       //~
}

// Step 18: the second stop as light, the push constants and the buffer
TRACE(step18)
{
    Colour stop = Colour::FromHex(0x5E2A7E);           // the second stop: 94, 42, 126 over 255
    CHECK(Stored(stop.r * 255.0f) == 94 && Stored(stop.g * 255.0f) == 42 && Stored(stop.b * 255.0f) == 126);
    float r = SrgbToLinear(stop.r);                    // 0.112: the light that red byte stands for
    CHECK(Near(r, 0.112f, 0.0005f));
    size_t ramp = sizeof(Heatmap::Ramp);               // 80: five glm::vec4, one every 16 bytes
    CHECK(ramp == 80u && sizeof(glm::vec4) == 16u);
    VkDeviceSize counts = 56 * sizeof(uint32_t);       // 224: one count a tile, 8 x 7 tiles
    CHECK(counts == 224u && 8u * 7u == 56u);
}

// Step 19: one cell of the first warm spot, and tile 0
TRACE(step19)
{
    uint32_t chance = Chance(120, 140);                // 63488 of 65536: 2048, plus 256 * 240 at the spot's middle
    CHECK(chance == 63488u && 2048u + 256u * 240u == 63488u);
    uint32_t low = Hash(120, 140, 62) & 0xFFFF;        // 27577: below the chance, so cell (120, 140) is full
    CHECK(low == 27577u && low < chance && Full(120, 140));
    uint32_t tile = (140 / 64) * 8 + 120 / 64;         // 17: the cell's tile, row 2, column 1
    CHECK(tile == 17u);
    uint32_t adds = 64 * 64 / 8;                       // 512: subgroups of 8 in a tile, each adding once, not 4096 cells
    CHECK(adds == 512u);
    uint32_t count0 = CountTile(0);                    // 709: tile 0's full cells, counted here on the CPU
    CHECK(count0 == 709u && CountTile(44) == 3828u);
}

TRACE(byhand_step6)
{
    // 28672 adds for the field with subgroups of 8, not 229376 (one a cell)
    CHECK(512u * 448u == 229376u && 512u * 448u / 8u == 28672u);
    // Step 3: 16 is one value of each subgroup, elected at places 0, 8, ..., 56; 15 one subgroup's 8 values; 31 two subgroups'
    uint32_t elected = 0, first = 0, two = 0;
    for (uint32_t p = 0; p < 64u; p += 8u) elected += 1u + p % 3u;
    for (uint32_t p = 0; p < 8u; ++p) first += 1u + p % 3u;
    for (uint32_t p = 0; p < 16u; ++p) two += 1u + p % 3u;
    CHECK(elected == 16u && first == 15u && two == 31u);
}

TRACE(byhand_step5)
{
    // renders/make.out 12-16 (the no-barrier run kept on this machine): group g's place 0 read totals[0..7]; each
    // subgroup s of group g writes the sum of its 8 values 1 + (64 g + 8 s + i) % 3. Sums wrap at 2^32, as uint does.
    auto total = [](uint32_t g, uint32_t s) { uint32_t t = 0; for (uint32_t i = 0; i < 8u; ++i) t += 1u + (64u * g + 8u * s + i) % 3u; return t; };
    const uint32_t read[4][8] = {{15, 17, 15, 16, 17, 15, 16, 17}, {17, 15, 16, 17, 15, 16, 17, 15},
                                 {16, 397, 3729875496u, 397, 3729875592u, 397, 3729875400u, 397}, {15, 16, 17, 15, 16, 17, 15, 16}};
    const uint32_t sums[4] = {128, 128, 2599693500u, 127}, right[4] = {127, 128, 129, 127};
    for (uint32_t g = 0; g < 4u; ++g)
    {
        uint32_t s = 0, r = 0;
        for (uint32_t k = 0; k < 8u; ++k) { s += read[g][k]; r += total(g, k); }
        CHECK(s == sums[g] && r == right[g] && read[g][0] == total(g, 0));
    }
    // group 0's entries 1 to 7 are what group 2's subgroups 1 to 7 write, not its own; group 2's no subgroup writes
    bool from2 = true, own0 = true, none = true, own1 = true, own3 = true;
    for (uint32_t k = 1; k < 8u; ++k)
    {
        from2 = from2 && read[0][k] == total(2, k);
        own0 = own0 && read[0][k] == total(0, k);
        none = none && read[2][k] > 17u;
        own1 = own1 && read[1][k] == total(1, k);
        own3 = own3 && read[3][k] == total(3, k) && total(3, k) == total(0, k);
    }
    CHECK(from2 && !own0 && none && own1 && own3);
    CHECK(total(0, 0) == 15u && total(2, 0) == 16u && sums[0] != right[0] && sums[2] != right[2] && sums[1] == right[1] && sums[3] == right[3]);
}

// Step 20: the counting groups
TRACE(step20)
{
    uint32_t groupsX = 512 / 8, groupsY = 448 / 8;     // 64 and 56: the field, exactly, in groups of 8 x 8
    CHECK(groupsX == 64u && groupsY == 56u && 512u % 8u == 0u && 448u % 8u == 0u);
}

// Step 21: tile 0's diamond, its count on the ramp, and the first triangle's area
TRACE(step21)
{
    float cx = 0 % 8 * 64 + 32, cy = 0 / 8 * 64 + 32;  // (32, 32): tile 0's centre, in pixels of the 512 x 512 picture
    CHECK(cx == 32.0f && cy == 32.0f);
    float top = cy - 28;                               // 4: its first corner (32, 4); clip y = 4 / 256 - 1 = -0.984
    CHECK(top == 4.0f && Near(top / 256.0f - 1.0f, -0.984f, 0.0005f) && cx / 256.0f - 1.0f == -0.875f);
    float t = 709.0f / 4096.0f;                        // 0.173: tile 0's count over 4096
    CHECK(Near(t, 0.173f, 0.0005f) && CountTile(0) == 709u);
    float x = std::clamp(t, 0.0f, 1.0f) * 4;           // 0.692: past stop 0, before stop 1
    CHECK(Near(x, 0.692f, 0.0005f));
    int piece = std::min(int(x), 3);                   // 0: mix stops 0 and 1 by 0.692, in light
    CHECK(piece == 0 && Near(x - float(piece), 0.692f, 0.0005f));
    float area = -0.5f * (0 * 0 - 28 * -28 + 28 * 28 - 0 * 0 + 0 * -28 - 0 * 28);   // -784: a back face
    CHECK(area == -784.0f && area < 0.0f);
    float c[3];                                                                 //~
    Ramp(t, true, c);                                                           //~
    CHECK(Stored(c[0]) == 80 && Stored(c[1]) == 38 && Stored(c[2]) == 111);   // the quiet tile's colour at (32, 32)
}

TRACE(byhand_step21)
{
    // the bar's column 144 is t = 0.25, exactly the second stop, 94, 42, 126; 256 the third, 194, 59, 91
    const float t144 = (144.5f - 32.5f) / 448.0f, t256 = (256.5f - 32.5f) / 448.0f;
    float c[3];
    Ramp(t144, true, c);
    CHECK(t144 == 0.25f && Stored(c[0]) == 94 && Stored(c[1]) == 42 && Stored(c[2]) == 126);
    Ramp(t256, true, c);
    CHECK(t256 == 0.5f && Stored(c[0]) == 194 && Stored(c[1]) == 59 && Stored(c[2]) == 91);
    // at t = 1 the piece would be 4: past the last stop, without the min
    CHECK(int(std::clamp(1.0f, 0.0f, 1.0f) * 4.0f) == 4 && std::min(4, 3) == 3);
    // the fullest tile, 44, at (288, 352): 3828 of 4096, 247, 213, 124
    Ramp(3828.0f / 4096.0f, true, c);
    CHECK(Stored(c[0]) == 247 && Stored(c[1]) == 213 && Stored(c[2]) == 124 && 44 % 8 * 64 + 32 == 288 && 44 / 8 * 64 + 32 == 352);
}

// Step 22: the clear as light, and pixel (46, 18) on tile 0's edge
TRACE(step22)
{
    float bg = SrgbToLinear(14.0f / 255.0f);           // 0.0044: the background's red as light, the clear value
    CHECK(Near(bg, 0.0044f, 0.00005f));
    float back = LinearToSrgb(bg) * 255.0f;            // 14: what the _SRGB image stores for it
    CHECK(Stored(back) == 14);
    float diamond = SrgbToLinear(80.0f / 255.0f);      // 0.080: tile 0's red as light, 80 stored
    CHECK(Near(diamond, 0.080f, 0.0005f));
    float edge = LinearToSrgb((diamond + bg) / 2) * 255.0f;   // 58: 2 samples of each, averaged as light, encoded
    CHECK(Stored(edge) == 58);
    const float g = LinearToSrgb((SrgbToLinear(38.0f / 255.0f) + SrgbToLinear(16.0f / 255.0f)) / 2) * 255.0f;   //~
    const float b = LinearToSrgb((SrgbToLinear(111.0f / 255.0f) + SrgbToLinear(24.0f / 255.0f)) / 2) * 255.0f;  //~
    CHECK(Stored(g) == 29 && Stored(b) == 82);
    CHECK(std::abs(58 - 53) <= 8 && std::abs(29 - 28) <= 8 && std::abs(82 - 75) <= 8);
    CHECK(std::abs(47 - 53) <= 8 && std::abs(27 - 28) <= 8 && std::abs(68 - 75) <= 8);
    CHECK(46.5f - 18.5f == 28.0f);   // the pixel's middle is on the edge from (32, 4) to (60, 32), the line x - y = 28
}

TRACE(byhand_step22)
{
    // g05: the stored numbers averaged, (80 + 14) / 2 and so on: 47, 27, 68
    CHECK(Stored((80.0f + 14.0f) / 2.0f) == 47 && Stored((38.0f + 16.0f) / 2.0f) == 27 && Stored((111.0f + 24.0f) / 2.0f) == 68);
    // g03: at t = 0.625, mixed as stored numbers 218, 102, 76; in light 220, 112, 78
    float c[3];
    Ramp(0.625f, false, c);
    CHECK(Near(c[0], 218.0f, 0.01f) && Near(c[1], 101.5f, 0.01f) && Near(c[2], 76.5f, 0.01f));   // the GPU stored 218, 102, 76
    Ramp(0.625f, true, c);
    CHECK(Stored(c[0]) == 220 && Stored(c[1]) == 112 && Stored(c[2]) == 78);
    // g04: the bytes encoded again come out lighter: 14 becomes 66
    CHECK(Stored(LinearToSrgb(14.0f / 255.0f) * 255.0f) == 66);
}
