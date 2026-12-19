// Lesson 63's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 63 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine, and include the answer's
// Mosaic.hpp (for Mosaic::Circle and Mosaic::Circles) by its place in the bundle. The shaders' arithmetic is traced on
// the CPU: std::popcount of a mask is a ballot's bit count, Hash is ripple.comp's lowbias32 in C++. TileCount() below
// counts a tile's points in a circle as mosaic.comp does; Widths() and Exclusive() make App B's rings by the README's
// rules, as renders/model63b.py does. What each app does when one of its own lines is wrong is measured by
// renders/appvariants.py, not here: the byhand_ traces check the arithmetic of those By-hand answers.
// Lavapipe() asks this machine's only Vulkan device, lavapipe.
#include <Common/Colour.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Pipelines/Compute.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include "reference/lessons/63/answer/a/Source/Mosaic.hpp"

#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <vector>

using namespace FRG::Common;
using namespace FRG::Devices;
using namespace FRG::Pipelines;
using Apps::Mosaic;

static int Byte(float v) { return static_cast<int>(std::lround(v * 255.0f)); }   // as a UNORM byte, rounded
static bool Near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }

// This machine's only Vulkan device, lavapipe: the instance stays alive for the program.
static VkPhysicalDevice Lavapipe()
{
    static VkPhysicalDevice gpu = [] {
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pApplicationInfo = &app;
        VkInstance instance = VK_NULL_HANDLE;
        if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) return VkPhysicalDevice{VK_NULL_HANDLE};
        uint32_t n = 1u;
        VkPhysicalDevice g = VK_NULL_HANDLE;
        vkEnumeratePhysicalDevices(instance, &n, &g);
        VkPhysicalDeviceProperties p{};
        vkGetPhysicalDeviceProperties(g, &p);
        std::printf("  the device: %s\n", p.deviceName);
        return g;
    }();
    return gpu;
}

// App A: the ballot mask of row `row` of tile (tx, ty) against a circle of radius 150: bit i for the block i of the row.
static uint32_t RowMask(int tx, int ty, int row, int cx, int cy)
{
    uint32_t mask = 0u;
    for (int i = 0; i < 8; ++i)
    {
        const int x = 2 * (tx * 8 + i) + 1, y = 2 * (ty * 8 + row) + 1;
        const int dx = x - cx, dy = y - cy;
        if (dx * dx + dy * dy <= 150 * 150) mask |= 1u << i;
    }
    return mask;
}
static int TileCount(int tx, int ty, int cx, int cy)
{
    int n = 0;
    for (int row = 0; row < 8; ++row) n += std::popcount(RowMask(tx, ty, row, cx, cy));
    return n;
}

// ripple.comp's Hash (the README's lowbias32), in C++
static uint32_t Hash(uint32_t x)
{
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}

// App B: the widths in pixels, as the README makes them; the quad sums (the smoothed widths in quarter pixels).
static std::array<uint32_t, 64> Widths(uint32_t seed = 63u)
{
    std::array<uint32_t, 64> w{};
    for (uint32_t i = 0; i < 64u; ++i)
        w[i] = static_cast<uint32_t>(10 + static_cast<int>(std::round(4.0 * std::sin(6.28318530718 * i / 16.0))) +
                                     static_cast<int>(Hash(i + 64u * seed) % 9u) - 4);
    return w;
}
static std::array<uint32_t, 64> Made() { auto w = Widths(); for (auto& x : w) x *= 4u; return w; }
static std::array<uint32_t, 64> Smoothed()
{
    const auto w = Widths();
    std::array<uint32_t, 64> s{};
    for (uint32_t i = 0; i < 64u; ++i) s[i] = w[i & ~3u] + w[(i & ~3u) + 1] + w[(i & ~3u) + 2] + w[(i & ~3u) + 3];
    return s;
}
static std::array<uint32_t, 64> Exclusive(const std::array<uint32_t, 64>& a)
{
    std::array<uint32_t, 64> out{};
    uint32_t s = 0u;
    for (uint32_t i = 0; i < 64u; ++i) { out[i] = s; s += a[i]; }
    return out;
}
// Lesson 58's rounds as ripple.comp runs them: entry i adds entry i - d for d = 1, 2, 4 ... up to `last`.
static std::array<uint32_t, 64> Rounds(std::array<uint32_t, 64> e, uint32_t last = 32u)
{
    for (uint32_t d = 1u; d <= last; d *= 2u)
    {
        const auto before = e;
        for (uint32_t i = 0; i < 64u; ++i) e[i] += i >= d ? before[i - d] : 0u;
    }
    return e;
}
// A pixel of row 256 at k quarter pixels from the centre, in ring i (inner, width): its colour as ripple.frag gives it.
static std::array<int, 3> RingColour(float d, float inner, float width, uint32_t i)
{
    const float across = (d - inner) / width;
    const float crest = (0.5f - 0.5f * std::cos(6.28318530718f * across)) * (1.0f - static_cast<float>(i) / 80.0f);
    const float top[2][3] = {{0.75f, 0.95f, 1.00f}, {0.20f, 0.62f, 0.92f}};
    const float trough[3] = {0.02f, 0.10f, 0.22f};
    std::array<int, 3> c{};
    for (int k = 0; k < 3; ++k) c[k] = Byte(trough[k] + (top[i % 2u][k] - trough[k]) * crest);
    return c;
}

// =====================================================================================================================
// Step 4's "Need a reminder? XOR": 5 is 101; XOR 1, 2, 4 flip bit 0, 1, 2
TRACE(byhand_step4)
{
    CHECK((5 ^ 1) == 4 && (5 ^ 2) == 7 && (5 ^ 4) == 1);
    CHECK(5 == 0b101 && 4 == 0b100 && 7 == 0b111 && 1 == 0b001);
}

// Step 9: the GPU's subgroups, asked as App A asks
TRACE(step9)
{
    VkPhysicalDevice physical = Lavapipe();                                                                    //~
    DeviceDescription gpu = DescribePhysicalDevice(physical, VK_NULL_HANDLE);   // gpu.subgroupSize: 8 on lavapipe
    CHECK(gpu.subgroupSize == 8u);
    SubgroupOps needed = SubgroupOp::Basic | SubgroupOp::Ballot;              // two bits: basic and ballot operations
    CHECK(needed.Mask() == (VK_SUBGROUP_FEATURE_BASIC_BIT | VK_SUBGROUP_FEATURE_BALLOT_BIT) && std::popcount(needed.Mask()) == 2);
    bool can = gpu.subgroupOps.Contains(needed);                              // true: lavapipe has every subgroup operation
    CHECK(can && (gpu.subgroupOps.Mask() & 0xFFu) == 0xFFu);
    uint32_t perTile = 64 / gpu.subgroupSize;                                 // 8: subgroups in a tile of 64
    CHECK(perTile == 8u);
}

TRACE(byhand_step9)
{
    CHECK(64u / 4u == 16u && 64u / 32u == 2u);                                 // the log line at 4 and at 32
    const SubgroupOps basicOnly = SubgroupOp::Basic | SubgroupOp::Vote;        // a GPU without a ballot: refused
    CHECK(!basicOnly.Contains(SubgroupOp::Basic | SubgroupOp::Ballot));
}

// Step 10: row 4 of tile (12, 29) against the green circle of frame 3
TRACE(step10)
{
    int x = 2 * (12 * 8 + 1) + 1, y = 2 * (29 * 8 + 4) + 1;   // (195, 473): the point of invocation (1, 4) of the tile
    CHECK(x == 195 && y == 473);
    int dx = x - 256, dy = y - 336;                           // (-61, 137): from the green circle's centre
    CHECK(dx == -61 && dy == 137);
    bool hit = dx * dx + dy * dy <= 150 * 150;                // true: 3721 + 18769 = 22490, at most 22500
    CHECK(hit && dx * dx == 3721 && dy * dy == 18769 && dx * dx + dy * dy == 22490);
    uint32_t mask = 0xFE;                                     // row 4's ballot: bits 1 to 7; point 0, at x 193, is outside
    CHECK(mask == RowMask(12, 29, 4, 256, 336) && 2 * (12 * 8 + 0) + 1 == 193);
    uint32_t count = std::popcount(mask);                     // 7: subgroupBallotBitCount, the same in all 8 invocations
    CHECK(count == 7u);
    uint32_t below = std::popcount(mask & 0x07);              // 2: invocation 3's exclusive count, bits 1 and 2: a slot
    CHECK(below == 2u && (mask & 0x07u) == 0x06u);
}

TRACE(byhand_step10)
{
    // pixel (264, 248): tile (16, 15), at its middle, not grout; all 64 points inside all three circles
    CHECK(264 / 16 == 16 && 248 / 16 == 15 && 264 % 16 == 8 && 248 % 16 == 8);
    CHECK(TileCount(16, 15, 325, 216) == 64 && TileCount(16, 15, 256, 336) == 64 && TileCount(16, 15, 187, 216) == 64);
    // std::popcount and masks: 0xFE has 7 bits; & 0x07 keeps bits 0 to 2
    CHECK(std::popcount(0xFEu) == 7 && (0xFEu & 0x07u) == 0x06u);
}

// Step 11: tile (12, 29)'s green, through the shared array
TRACE(step11)
{
    uint32_t entry[8] = {8, 8, 8, 8, 7, 4, 2, 0};      // the shared entries 0 to 7: one row of the tile a subgroup, here
    for (int r = 0; r < 8; ++r) CHECK(static_cast<int>(entry[r]) == std::popcount(RowMask(12, 29, r, 256, 336)));   //~
    uint32_t tile = 0;                                 // the sum starts at 0
    for (uint32_t s = 0; s < 8; ++s) tile += entry[s]; // 45: gl_NumSubgroups is 8 here
    CHECK(tile == 45u && static_cast<int>(tile) == TileCount(12, 29, 256, 336));
    float green = tile / 64.0f;                        // 0.703: stored as 179, what the second circle's check reads
    CHECK(Near(green, 0.703f, 0.0005f) && Byte(green) == 179);
}

TRACE(byhand_step11)
{
    // a01 and a02: each subgroup (one row of 8 here) stores its elected invocation's count; the elected one is lane 0,
    // the lowest, since all 8 lanes are active. Frame 3's circles: red (325, 216), green (256, 336), blue (187, 216).
    const int cx[3] = {325, 256, 187}, cy[3] = {216, 336, 216};
    int exclusiveSum = 0;   // a01: every tile, every circle, summed over its subgroups' elected exclusive counts
    for (int tx = 0; tx < 32; ++tx)
        for (int ty = 0; ty < 32; ++ty)
            for (int c = 0; c < 3; ++c)
                for (int r = 0; r < 8; ++r) exclusiveSum += std::popcount(RowMask(tx, ty, r, cx[c], cy[c]) & ((1u << 0) - 1u));
    CHECK(exclusiveSum == 0);   // a01: every tile black
    for (int c = 0; c < 3; ++c)   // a02: in tile (16, 15) every row's mask is 0xFF, so each elected lane counts 1
    {
        int inclusive = 0;
        for (int r = 0; r < 8; ++r)
        {
            const uint32_t m = RowMask(16, 15, r, cx[c], cy[c]);
            CHECK(m == 0xFFu);
            inclusive += std::popcount(m & ((1u << 1) - 1u));
        }
        CHECK(inclusive == 8 && Byte(inclusive / 64.0f) == 32);   // the white tile reads 8 of 64, 32 of 255
    }
    CHECK(Byte(8.0f / 64.0f) == 32 && Byte(4.0f / 64.0f) == 16);   // a05: a full tile 32 of 255; at subgroups of 4, 16
    CHECK(Byte(1.0f / 64.0f) == 4 && TileCount(24, 4, 325, 216) == 1);   // a06: the one-hit tile, 4 belongs there
    CHECK(64u / 1u == 64u);                                         // at most 64 subgroups of one invocation each
    // App A's other checks, worked out the same way (expected.spec)
    CHECK(TileCount(29, 12, 325, 216) == 40 && Byte(40.0f / 64.0f) == 159);
    CHECK(TileCount(2, 12, 187, 216) == 40);
    CHECK(TileCount(15, 5, 325, 216) == 34 && TileCount(15, 5, 187, 216) == 62 && Byte(34.0f / 64.0f) == 135 && Byte(62.0f / 64.0f) == 247);
}

// Step 12: the push block's sizes, and the groups
TRACE(step12)
{
    size_t one = sizeof(Mosaic::Circle);          // 16: centre at 0, radius at 8, padding at 12; the second circle at 16
    CHECK(one == 16u && offsetof(Mosaic::Circle, radius) == 8u && offsetof(Mosaic::Circle, padding) == 12u);
    CHECK(offsetof(Mosaic::Circles, circle) == 0u && sizeof(Mosaic::Circles::circle[0]) == 16u);
    size_t all = sizeof(Mosaic::Circles);         // 48: the push range, from offset 0
    CHECK(all == 48u);
    DispatchSize groups = DispatchFor({512, 512, 1}, {16, 16, 1});   // 32 x 32 x 1: one group a tile
    CHECK(groups.x == 32u && groups.y == 32u && groups.z == 1u);
}

TRACE(byhand_step12)
{
    CHECK(3u * 12u == 36u && 2u * 16u + 12u == 44u);   // a10: 12 bytes a circle, 36; the shader reads to 44
    const DispatchSize groups = DispatchFor({512, 512, 1}, {8, 8, 1});
    CHECK(groups.x == 64u && groups.y == 64u && 64u * 64u == 4u * 32u * 32u);   // a16: four times the groups
}

// Step 13: frame 3's red circle
TRACE(step13)
{
    float degrees = 20.0f * 3 + 120.0f * 0;              // 60: --spin 20, frame 3, circle 0
    CHECK(degrees == 60.0f);
    float a = degrees * 3.14159265f / 180.0f;            // 1.047: in radians
    CHECK(Near(a, 1.047f, 0.0005f));
    float x = std::round(256 + 80 * std::sin(a));        // 325: 256 + 69.28, rounded
    CHECK(x == 325.0f && Near(80 * std::sin(a), 69.28f, 0.005f));
    float y = std::round(256 - 80 * std::cos(a));        // 216: 256 - 40
    CHECK(y == 216.0f && Near(80 * std::cos(a), 40.0f, 0.0005f));
}

TRACE(byhand_step13)
{
    const float g = (20.0f * 3 + 120.0f * 1) * 3.14159265f / 180.0f, b = (20.0f * 3 + 120.0f * 2) * 3.14159265f / 180.0f;
    CHECK(20.0f * 3 + 120.0f * 1 == 180.0f && 20.0f * 3 + 120.0f * 2 == 300.0f);
    CHECK(std::round(256 + 80 * std::sin(g)) == 256.0f && std::round(256 - 80 * std::cos(g)) == 336.0f);
    CHECK(std::round(256 + 80 * std::sin(b)) == 187.0f && std::round(256 - 80 * std::cos(b)) == 216.0f);
}

// Step 15: App B's clear, and the sizes it refuses
TRACE(step15)
{
    Colour table = Colour::FromHex(0x2E3440);      // r 0.180, g 0.204, b 0.251: stored as 46, 52, 64
    CHECK(Near(table.r, 0.180f, 0.0005f) && Near(table.g, 0.204f, 0.0005f) && Near(table.b, 0.251f, 0.0005f));
    CHECK(Byte(table.r) == 46 && Byte(table.g) == 52 && Byte(table.b) == 64);
    VkPhysicalDeviceSubgroupSizeControlProperties sizes{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_SIZE_CONTROL_PROPERTIES};   //~
    VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &sizes};                                   //~
    vkGetPhysicalDeviceProperties2(Lavapipe(), &p2);                                                                          //~
    uint32_t minSize = 8, maxSize = 8;             // lavapipe's minSubgroupSize and maxSubgroupSize
    CHECK(minSize == sizes.minSubgroupSize && maxSize == sizes.maxSubgroupSize);
    bool refused = minSize < 4 || maxSize > 64;    // false: a quad fits, and 64 is a whole number of subgroups
    CHECK(!refused && 64u % maxSize == 0u);
}

TRACE(byhand_step15)
{
    CHECK(64u / 4u == 16u);                                  // "subgroups of 4 (4 to 4): 16 for the 64 rings"
    CHECK(!(4u < 4u || 4u > 64u));                          // 4 to 4 is not refused either
}

// Step 16: the far corner, and which way round the triangle turns
TRACE(step16)
{
    float x = (508 + 0.5f) / 256 - 1, y = (508 + 0.5f) / 256 - 1;   // (0.986, 0.986): pixel (508, 508)'s middle
    CHECK(Near(x, 0.986f, 0.0005f) && x == y);
    bool covered = x + y <= 2;          // true: the triangle's long edge, from (-1, 3) to (3, -1), is x + y = 2
    CHECK(covered && -1 + 3 == 2 && 3 + -1 == 2);
    bool half = x + y <= 0;             // false: with corners at -1 and 1 that edge is x + y = 0
    CHECK(!half && -1 + 1 == 0);
    int sum = (-1 * 3 - -1 * -1) + (-1 * -1 - 3 * 3) + (3 * -1 - -1 * -1);   // -16: x_i y_(i+1) - x_(i+1) y_i, corners 0 and 1, 1 and 2, 2 and 0
    CHECK(sum == -16);
    float area = -0.5f * sum;           // 8: positive, so a front face, kept
    CHECK(area == 8.0f);
}

TRACE(byhand_step16)
{
    // the trace's three terms are corners 0 and 1, 1 and 2, 2 and 0: after the last corner, i + 1 is corner 0 again
    const int cxs[3] = {-1, -1, 3}, cys[3] = {-1, 3, -1};   // corners 0 (-1, -1), 1 (-1, 3), 2 (3, -1)
    int wrapped = 0;
    for (int i = 0; i < 3; ++i) wrapped += cxs[i] * cys[(i + 1) % 3] - cxs[(i + 1) % 3] * cys[i];
    CHECK(wrapped == -16);
    CHECK((-1 * 3 - -1 * -1) == cxs[0] * cys[1] - cxs[1] * cys[0] && (-1 * -1 - 3 * 3) == cxs[1] * cys[2] - cxs[2] * cys[1]
          && (3 * -1 - -1 * -1) == cxs[2] * cys[0] - cxs[0] * cys[2]);
    // the corners in the other order, (-1, -1), (3, -1), (-1, 3): the area is -8
    const int sum = (-1 * -1 - 3 * -1) + (3 * 3 - -1 * -1) + (-1 * -1 - -1 * 3);
    CHECK(-0.5f * sum == -8.0f);
    const Colour clear = Colour::FromHex(0x2E3440);
    CHECK(Byte(clear.r) == 46 && Byte(clear.g) == 52 && Byte(clear.b) == 64);   // b09, b10: the clear's colour
}

// Step 17: ring 1's width, and the first quad's sum
TRACE(step17)
{
    const auto widths = Widths();                                                                        //~
    uint32_t i = 0 * 8 + 1;                                                // 1: gl_SubgroupID 0, gl_SubgroupInvocationID 1
    CHECK(i == 1u);
    int swell = int(std::round(4 * std::sin(6.28318530718 * i / 16)));    // 2: 4 sin(π / 8) is 1.531
    CHECK(swell == 2 && Near(static_cast<float>(4 * std::sin(6.28318530718 / 16)), 1.531f, 0.0005f));
    int jitter = int(Hash(i + 64 * 63) % 9) - 4;                          // 4
    CHECK(jitter == 4);
    uint32_t w = 10 + swell + jitter;                                     // 16 pixels: the README's second width
    CHECK(w == 16u && widths[1] == 16u);
    uint32_t pair = 11 + 16;            // 27: after the shuffle by 1, places 0 and 1 hold it; 2 and 3 hold 17 + 13, 30
    CHECK(pair == widths[0] + widths[1] && widths[2] + widths[3] == 30u && widths[2] == 17u && widths[3] == 13u);
    uint32_t quad = pair + (17 + 13);   // 57: after the shuffle by 2, all four hold it: 14.25 pixels in quarter pixels
    CHECK(quad == 57u && Smoothed()[0] == 57u && quad / 4.0f == 14.25f);
}

TRACE(byhand_step17)
{
    const auto w = Widths();
    CHECK(w[16] == 6u && w[17] == 11u && w[18] == 13u && w[19] == 17u);
    CHECK(Smoothed()[18] == 47u && 47.0f / 4.0f == 11.75f);                  // rings 16 to 19 smoothed: 47 each
    CHECK(w[8] == 12u && w[9] == 6u && w[10] == 7u && w[11] == 8u);            // rings 8 to 11
    CHECK(Smoothed()[10] == 33u && 33.0f / 4.0f == 8.25f);                   // ring 10 smoothed: 33, 8.25 pixels
    CHECK(w[0] + w[1] + w[2] == 44u);                                          // b01: ring 0 without w[3]
    CHECK(2u * (w[0] + w[1]) == 54u && 2u * (w[2] + w[3]) == 60u);             // b02: twice each pair
    CHECK(2u * (2u * (w[0] + w[1])) + 2u * (2u * (w[2] + w[3])) == 4u * Smoothed()[0]);   // b02: the four keep their total
    // Deeper: the angle reaches 2π × 63 / 16; 4 sin(π / 8) is 0.031 above the rounding edge 1.5
    CHECK(Near(static_cast<float>(6.28318530718 * 63 / 16), 24.7f, 0.05f));
    CHECK(Near(static_cast<float>(4 * std::sin(3.14159265358979 / 8) - 1.5), 0.031f, 0.0005f));
}

// Step 18: ring 5's inner radius, as made, through the rounds
TRACE(step18)
{
    const auto made = Made();                                                                            //~
    CHECK(made[0] == 44u && made[1] == 64u && made[2] == 68u && made[3] == 52u && made[4] == 40u && made[5] == 60u);
    uint32_t sum = 60;          // ring 5's entry: its own width, written before round 1
    sum += 40;                  // 100: round d = 1 adds entry 4, ring 4's width
    CHECK(sum == 100u && sum == Rounds(made, 1u)[5]);
    sum += 68 + 52;             // 220: round d = 2 adds entry 3, which round 1 left holding rings 2 and 3
    CHECK(sum == 220u && sum == Rounds(made, 2u)[5] && Rounds(made, 1u)[3] == 68u + 52u);
    sum += 44 + 64;             // 328: round d = 4 adds entry 1, rings 0 and 1: rings 0 to 5 in all
    CHECK(sum == 328u && sum == Rounds(made, 4u)[5] && Rounds(made, 2u)[1] == 44u + 64u && sum == Rounds(made)[5]);
    uint32_t inner = sum - 60;  // 268: less its own width: ring 5's inner radius, 67 pixels
    CHECK(inner == 268u && inner == Exclusive(made)[5] && inner / 4u == 67u);
}

TRACE(byhand_step18)
{
    const auto made = Made(), smooth = Smoothed();
    CHECK(Exclusive(made)[8] == 420u && Exclusive(smooth)[8] == 420u);   // ring 8, both ways
    CHECK(Rounds(made)[0] == 44u && 44u / 4u == 11u);                     // b04: the inclusive sum starts ring 0 at 11
    // b06: five rounds reach back only 31 rings: from ring 32 on the sum misses some widths
    const auto five = Rounds(made, 16u), six = Rounds(made);
    CHECK(five[31] == six[31] && five[32] != six[32]);
}

// Step 20: pixel (251, 256), in ring 0 as made
TRACE(step20)
{
    float d = 4 * std::hypot(251.5f - 256.5f, 256.5f - 256.5f);       // 20: 5 pixels left of the centre, in quarter pixels
    CHECK(d == 20.0f);
    float across = (d - 0) / 44;                                       // 0.455: ring 0 as made, inner 0, width 44
    CHECK(Near(across, 0.455f, 0.0005f) && Made()[0] == 44u);
}

// Step 21: the same pixel's shade, 0.455 across ring 0
TRACE(step21)
{
    float across = (20.0f - 0) / 44;                                                                    //~
    CHECK(Near(across, 0.455f, 0.0005f));
    float crest = (0.5f - 0.5f * std::cos(6.28318530718f * across)) * (1 - 0 / 80.0f);   // 0.980: near the crest
    CHECK(Near(crest, 0.980f, 0.0005f));
    float r = 0.02f + (0.75f - 0.02f) * crest;                         // 0.735: stored as 187
    CHECK(Near(r, 0.735f, 0.0005f) && Byte(r) == 187);
    float g = 0.10f + (0.95f - 0.10f) * crest;                         // 0.933: stored as 238
    CHECK(Near(g, 0.933f, 0.0005f) && Byte(g) == 238);
    float b = 0.22f + (1.00f - 0.22f) * crest;                         // 0.984: stored as 251
    CHECK(Near(b, 0.984f, 0.0005f) && Byte(b) == 251);
}

// Step 21's By hand; its last check is Step 20's farthest pixel
TRACE(byhand_step21)
{
    const auto made = Made(), smooth = Smoothed(), madeIn = Exclusive(made), smoothIn = Exclusive(smooth);
    // (36, 256): 220 pixels left, 880 quarter pixels, ring 20 as made, inner 848, width 64
    CHECK(madeIn[20] == 848u && made[20] == 64u && 4.0f * (256.5f - 36.5f) == 880.0f);
    CHECK((880.0f - 848.0f) / 64.0f == 0.5f && 1.0f - 20.0f / 80.0f == 0.75f);
    const auto c36 = RingColour(880.0f, 848.0f, 64.0f, 20u);
    CHECK(c36[0] == 145 && c36[1] == 188 && c36[2] == 205);
    // (421, 256): 165 pixels right, ring 16's inner edge on both halves, the trough
    CHECK(smoothIn[16] == 660u && madeIn[16] == 660u && 4.0f * (421.5f - 256.5f) == 660.0f);
    const auto c421 = RingColour(660.0f, 660.0f, static_cast<float>(smooth[16]), 16u);
    CHECK(c421[0] == 5 && c421[1] == 26 && c421[2] == 56);
    // the widths add up to 635 pixels; the farthest pixel, (0, 0), is 362.04 from the centre: inside the last ring
    uint32_t total = 0u; for (uint32_t x : Widths()) total += x;
    CHECK(total == 635u && Near(std::hypot(256.0f, 256.0f), 362.04f, 0.005f) && 362.04f < 635.0f);
}
