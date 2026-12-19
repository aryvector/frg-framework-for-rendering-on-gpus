// Lesson 153's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 153 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Formats::FloatToSmallFloat) and
// work the apps' arithmetic as the READMEs and the answer's shaders give it, in C++ on floats, in the shaders' order:
// App A's scene, terms, looks and product (the six pixels of Apps/153a/expected.spec come out as the spec has them);
// App B's truth, input, two layers, errors, tree and bars (the two pixels and three bars of Apps/153b/expected.spec).
// What the apps do with each mistake is measured by renders/appvariants.py, not here: the byhand_ traces check the
// arithmetic of the By-hand answers and of the @question numbers. Weights.hpp is the README's, read from the answer.
#include <Formats/Formats.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"
#include "reference/lessons/153/answer/b/Source/Weights.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

using namespace FRG;
using Apps::kLayer1;
using Apps::kLayer2;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static long Byte(float v) { return std::lround(std::clamp(v, 0.f, 1.f) * 255.f); }   // a UNORM byte, as the picture keeps it
static uint16_t Half(float v) { return uint16_t(Formats::FloatToSmallFloat(v, 5u, 10u, true)); }
static float Whole(uint16_t h) { return Formats::SmallFloatToFloat(h, 5u, 10u, true); }   // what float(float16_t) reads

// ---------------------------------------------------------------- App A: the README's scene
struct Rgb final
{
    float r, g, b;
};
static Rgb Mix(Rgb a, Rgb b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }
static Rgb Sky(float x, float y)
{
    Rgb c = Mix({0.06f, 0.10f, 0.32f}, {0.98f, 0.52f, 0.22f}, (y / 160.f) * (y / 160.f));
    const float d2   = (x - 176.f) * (x - 176.f) + (y - 112.f) * (y - 112.f);
    const float glow = std::exp(-d2 / 1800.f);
    c = {c.r + 0.55f * glow, c.g + 0.30f * glow, c.b + 0.10f * glow};
    if (d2 < 256.f)
        c = {1.f, 0.94f, 0.78f};
    const float ridge = 128.f + 9.f * std::sin(x * 0.05f) + 5.f * std::sin(x * 0.17f + 1.f);
    if (y > ridge)
        c = Mix({0.20f, 0.11f, 0.22f}, {0.10f, 0.06f, 0.14f}, (y - ridge) / (160.f - ridge));
    return c;
}
static Rgb Scene(uint32_t x, uint32_t y)
{
    const float fx = float(x), fy = float(y);
    Rgb c;
    if (y < 160u)
        c = Sky(fx, fy);
    else
    {
        const float ripple = 0.8f + 0.2f * std::sin(fy * 1.1f + 3.f * std::sin(fx * 0.06f));
        const Rgb   mirror = Sky(fx, float(319u - y));
        c = {0.6f * ripple * mirror.r, 0.6f * ripple * mirror.g, 0.6f * ripple * mirror.b};
    }
    auto unit = [](float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); };
    return {unit(c.r), unit(c.g), unit(c.b)};
}
// B as the README's table gives it: element (term, 4 x look + channel) at term * 16 + 4 * look + channel.
static std::array<float, 256> Looks()
{
    std::array<float, 256> b{};
    auto set = [&b](uint32_t term, uint32_t look, uint32_t channel, float weight) { b[term * 16u + look * 4u + channel] = weight; };
    for (uint32_t look = 0u; look < 4u; ++look)
        set(3u, look, 3u, 1.f);
    const float teal[3] = {-0.12f, 0.03f, 0.14f}, orange[3] = {0.18f, 0.00f, -0.16f};
    const float lift[3] = {0.10f, 0.07f, 0.12f}, gain[3] = {0.85f, 0.82f, 0.62f}, tint[3] = {0.92f, 0.97f, 1.05f};
    for (uint32_t c = 0u; c < 3u; ++c)
    {
        set(c, 0u, c, 1.f);
        set(c, 1u, c, 1.f);
        set(3u, 1u, c, teal[c]);
        set(7u, 1u, c, orange[c] - teal[c]);
        set(3u, 2u, c, lift[c]);
        set(c, 2u, c, gain[c]);
        set(8u + c, 2u, c, -0.15f);
        set(11u, 3u, c, 3.f * tint[c]);
        set(15u, 3u, c, -2.f * tint[c]);
    }
    return b;
}
static float Light(Rgb c) { return 0.2126f * c.r + 0.7152f * c.g + 0.0722f * c.b; }
// A's row of one pixel, as halves: term 4 p + k is the k-th of (r, g, b, 1) times L to the power p.
static std::array<uint16_t, 16> Terms(uint32_t x, uint32_t y)
{
    const Rgb   c = Scene(x, y);
    const float l = Light(c), colour[4] = {c.r, c.g, c.b, 1.f};
    std::array<uint16_t, 16> row{};
    float power = 1.f;
    for (uint32_t p = 0u; p < 4u; ++p, power *= l)
        for (uint32_t k = 0u; k < 4u; ++k)
            row[p * 4u + k] = Half(colour[k] * power);
    return row;
}
// One element of C as grade.comp sums it: 16 products of halves, each converted to float, added in float, k upward.
static float Graded(uint32_t x, uint32_t y, uint32_t column)
{
    const auto a = Terms(x, y);
    const auto b = Looks();
    float sum = 0.f;
    for (uint32_t k = 0u; k < 16u; ++k)
        sum += Whole(a[k]) * Whole(Half(b[k * 16u + column]));
    return sum;
}
// The picture's pixel, as show.comp stores it: three bytes.
static std::array<long, 3> PictureA(uint32_t px, uint32_t py)
{
    const uint32_t look = px / 256u + 2u * (py / 256u), x = px % 256u, y = py % 256u;
    return {Byte(Graded(x, y, look * 4u)), Byte(Graded(x, y, look * 4u + 1u)), Byte(Graded(x, y, look * 4u + 2u))};
}
static bool Is(std::array<long, 3> got, long r, long g, long b) { return got[0] == r && got[1] == g && got[2] == b; }

// ---------------------------------------------------------------- App B: the README's truth, and the network
static float Cover(float distance) { return std::clamp(0.5f - distance, 0.f, 1.f); }
static float Truth(uint32_t x, uint32_t y)
{
    const float px = float(x) + 0.5f, py = float(y) + 0.5f;
    float c = Cover(std::abs(std::hypot(px - 78.f, py - 80.f) - 48.f) - 5.f);
    c = std::max(c, Cover(std::hypot(px - 190.f, py - 66.f) - 34.f));
    c = std::max(c, Cover((std::abs(px - 186.f) + std::abs(py - 186.f) - 48.f) * 0.70710678f));
    const float t       = (px * 0.8660254f + py * 0.5f) / 14.f;
    const float stripes = std::abs(t - std::floor(t) - 0.5f) * 14.f - 3.f;
    const float patch   = std::max(std::abs(px - 64.f) - 48.f, std::abs(py - 190.f) - 48.f);
    c = std::max(c, Cover(std::max(stripes, patch)));
    return 0.12f + 0.8f * c;
}
// The input's pixel: the mean of the truth's 4 x 4 block, a sixteenth added for each truth pixel, row by row.
static float Low(uint32_t x, uint32_t y)
{
    float mean = 0.f;
    for (uint32_t ty = 4u * y; ty < 4u * y + 4u; ++ty)
        for (uint32_t tx = 4u * x; tx < 4u * x + 4u; ++tx)
            mean += Truth(tx, ty) / 16.f;
    return mean;
}
struct Block final
{
    std::array<uint16_t, 16> inputs, hidden;
    std::array<float, 16>    outputs;
};
// upscale.comp's two layers for the input's pixel (x, y), in its order of sums.
static Block Network(uint32_t x, uint32_t y, bool relu = true)
{
    Block b{};
    for (uint32_t k = 0u; k < 16u; ++k)
        b.inputs[k] = Half(Low(uint32_t(std::clamp(int(x + k % 4u) - 1, 0, 63)), uint32_t(std::clamp(int(y + k / 4u) - 1, 0, 63))));
    for (uint32_t j = 0u; j < 16u; ++j)
    {
        float sum = 0.f;
        for (uint32_t k = 0u; k < 16u; ++k)
            sum += Whole(b.inputs[k]) * Whole(kLayer1[k * 16u + j]);
        b.hidden[j] = Half(relu ? std::max(sum, 0.f) : sum);
    }
    for (uint32_t s = 0u; s < 16u; ++s)
    {
        float sum = 0.f;
        for (uint32_t j = 0u; j < 16u; ++j)
            sum += Whole(b.hidden[j]) * Whole(kLayer2[j * 16u + s]);
        b.outputs[s] = sum;
    }
    return b;
}
struct Pair final
{
    float network, nearest;
};
// One invocation's pair: its block's 16 squared errors against the truth, the network's and the input pixel's own.
static Pair Errors(uint32_t x, uint32_t y)
{
    const Block b = Network(x, y);
    const float low = Low(x, y);
    Pair e{0.f, 0.f};
    for (uint32_t s = 0u; s < 16u; ++s)
    {
        const float t = Truth(x * 4u + s % 4u, y * 4u + s / 4u);
        e.network += (b.outputs[s] - t) * (b.outputs[s] - t);
        e.nearest += (low - t) * (low - t);
    }
    return e;
}
// A row's 64 pairs, and the tree's sum of them from a first stride (32 in the app).
static std::array<Pair, 64> RowPairs(uint32_t y)
{
    std::array<Pair, 64> pairs{};
    for (uint32_t x = 0u; x < 64u; ++x)
        pairs[x] = Errors(x, y);
    return pairs;
}
static Pair TreeSum(std::array<Pair, 64> tree, uint32_t firstStride = 32u)
{
    for (uint32_t stride = firstStride; stride > 0u; stride /= 2u)
        for (uint32_t i = 0u; i < stride; ++i)
        {
            tree[i].network += tree[i + stride].network;
            tree[i].nearest += tree[i + stride].nearest;
        }
    return tree[0];
}
static float Bar(float sum, float count) { return 1000.f * std::sqrt(sum / count); }   // the first x that is not lit
static const std::array<Pair, 64>& RowErrors()   // every row's pair, as invocation 0 writes it
{
    static const std::array<Pair, 64> rows = [] {
        std::array<Pair, 64> r{};
        for (uint32_t y = 0u; y < 64u; ++y)
            r[y] = TreeSum(RowPairs(y));
        return r;
    }();
    return rows;
}
static Pair Whole64(uint32_t rows = 64u)
{
    Pair all{0.f, 0.f};
    for (uint32_t r = 0u; r < rows; ++r)
    {
        all.network += RowErrors()[r].network;
        all.nearest += RowErrors()[r].nearest;
    }
    return all;
}

// ================================================================ Steps 1 to 5: the numbers of the reading
TRACE(byhand_reading)
{
    CHECK(16u * 16u * 16u == 4096u);                                  // the multiply-adds of one tile
    CHECK(65536u / 16u == 4096u);                                     // the tiles of App A's product
    CHECK(11 + 11 == 22 && 22 <= 24);                                 // a product of two halves fits fp32's 24 bits
    CHECK(Whole(0x7BFFu) == 65504.f);                                 // the largest half (the figure)
    CHECK(Half(1.f) == 0x3C00u);
    CHECK(65536u * 16u * 2u == 2u * 1024u * 1024u);                   // A: 2 MiB
    CHECK(256u * 2u == 512u);                                         // B: 512 bytes
    CHECK(65536u * 16u * 4u == 4u * 1024u * 1024u);                   // C: 4 MiB
    CHECK(64u * 16u == 1024u && 1024u / 256u == 4u);                  // App B: a row's product is four tiles
    // the six pixels of App A's spec and the two of App B's, from this file's arithmetic
    CHECK(Is(PictureA(20u, 20u), 19, 27, 81));
    CHECK(Is(PictureA(113u, 200u), 96, 56, 42));
    CHECK(Is(PictureA(432u, 140u), 21, 31, 76));
    CHECK(Is(PictureA(406u, 112u), 240, 134, 78));
    CHECK(Is(PictureA(176u, 396u), 62, 38, 61));
    CHECK(Is(PictureA(406u, 368u), 145, 153, 166));
    CHECK(Byte(Network(6u, 20u).outputs[2]) == 221);
    CHECK(Byte(Network(11u, 47u).outputs[11]) == 84);
}

// ================================================================ Step 7
TRACE(step7)
{
    VkClearColorValue dusk{{0.05f, 0.06f, 0.10f, 1.f}};                        // the stand-in until Step 11 draws
    CHECK(dusk.float32[3] == 1.f);
    VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0 and 1 level, layer 0 and 1 layer
    CHECK(whole.baseMipLevel == 0u && whole.levelCount == 1u && whole.baseArrayLayer == 0u && whole.layerCount == 1u);
    long red = std::lround(dusk.float32[0] * 255.f);                           // 13: the byte an 8-bit target keeps for 0.05
    CHECK(red == 13);
    long green = std::lround(dusk.float32[1] * 255.f);                         // 15
    CHECK(green == 15);
    long blue = std::lround(dusk.float32[2] * 255.f);                          // 26
    CHECK(blue == 26);
}

// ================================================================ Step 8
TRACE(step8)
{
    uint32_t lanes = 8u;                         // gl_SubgroupSize on the course's GPU; another GPU may give 32 or 64
    uint32_t subgroupsAGroup = 64u / lanes;      // 8: gl_NumSubgroups, in a group of 64 whose subgroups are full
    CHECK(subgroupsAGroup == 8u);
    uint32_t row = 200u * 256u + 113u;           // 51313: the scene's pixel (113, 200) is this row of A and of C
    CHECK(row == 51313u);
    uint32_t tile = row / 16u;                   // 3207: rows 51312 to 51327
    CHECK(tile == 3207u && tile * 16u == 51312u && tile * 16u + 15u == 51327u);
    uint32_t group = tile / subgroupsAGroup;     // 400: gl_WorkGroupID.x of the group that grades it
    CHECK(group == 400u);
    uint32_t subgroup = tile % subgroupsAGroup;  // 7: gl_SubgroupID, the group's last subgroup
    CHECK(subgroup == 7u && subgroup == subgroupsAGroup - 1u && group * subgroupsAGroup + subgroup == tile);
    uint32_t first = tile * 256u;                // 820992: the tile's first element, in A and in C
    CHECK(first == 820992u && first == tile * 16u * 16u);
}
TRACE(byhand_step8)
{
    // the questions: 32 lanes, group 100's subgroup 1; its first element; the multiply-adds; the subgroups that return
    const uint32_t n = 64u / 32u;
    CHECK(100u * n + 1u == 201u);
    CHECK(201u * 256u == 51456u);
    CHECK(51456u * 2u == 102912u);                 // in bytes, were the offset counted so: it is not
    CHECK(16u * 16u * 16u == 4096u);
    CHECK(4096u * n == 8192u && 8192u - 4096u == 4096u);
    // By hand: with 64 lanes a group is one subgroup, and tile = group
    CHECK(64u / 64u == 1u && 4095u * 1u + 0u == 4095u);
    // row 51313 is its tile's second row
    CHECK(51313u - 3207u * 16u == 1u);
    // the fourth question: groups 0 to 2047 take every tile, and groups 2048 and up have 4096 subgroups
    CHECK(2047u * n + 1u == 4095u && 2048u * n == 4096u && (4096u - 2048u) * n == 4096u);
}

// ================================================================ Step 9
TRACE(step9)
{
    Rgb c = Scene(20u, 20u);                                        // (0.0744, 0.1066, 0.3184): the sky near the top
    CHECK(Near(c.r, 0.0744, 0.00005) && Near(c.g, 0.1066, 0.00005) && Near(c.b, 0.3184, 0.00005));
    float L = 0.2126f * c.r + 0.7152f * c.g + 0.0722f * c.b;        // 0.1150: the pixel's light
    CHECK(Near(L, 0.1150, 0.00005) && L == Light(c));
    float term7 = 1.f * L, term8 = c.r * (L * L);                   // 0.1150 and 0.00098: L itself, and red times L squared
    CHECK(Near(term7, 0.1150, 0.00005) && Near(term8, 0.00098, 0.000005));
    CHECK(Terms(20u, 20u)[7] == Half(term7) && Terms(20u, 20u)[8] == Half(term8) && Terms(20u, 20u)[3] == 0x3C00u);
    uint32_t one = Formats::FloatToSmallFloat(1.f, 5u, 10u, true);  // 0x3C00: sign 0, exponent 15, fraction 0
    CHECK(one == 0x3C00u && (one >> 15u) == 0u && ((one >> 10u) & 31u) == 15u && (one & 1023u) == 0u);
    uint32_t red = Formats::FloatToSmallFloat(c.r, 5u, 10u, true);  // 0x2CC3: the half 0.07440, the nearest to 0.07438
    CHECK(red == 0x2CC3u && Near(Whole(uint16_t(red)), 0.07440, 0.000005) && Near(c.r, 0.07438, 0.000005));
    CHECK(Terms(20u, 20u)[0] == red);
    uint32_t place = 7u * 16u + 4u * 1u + 2u;                       // 118: where B keeps term 7's weight for look 1's blue
    CHECK(place == 118u && Near(Looks()[place], -0.30, 1e-6));
}
TRACE(byhand_step9)
{
    // as shot, pixel (20, 20): the halves as bytes
    CHECK(Is(PictureA(20u, 20u), 19, 27, 81));
    // B: 31 elements are not 0
    const auto b = Looks();
    CHECK(std::count_if(b.begin(), b.end(), [](float w) { return w != 0.f; }) == 31);
    // Q: the half of 0.3 is not 0.3: 0x34CD, 0.30005
    CHECK(Half(0.3f) == 0x34CDu && Near(Whole(0x34CDu), 0.30005, 0.000005));
    // Q: term 13 of pixel (20, 20): green times L cubed, 0.00016
    const Rgb   c = Scene(20u, 20u);
    const float l = Light(c);
    CHECK(Near(c.g * (l * l * l), 0.00016, 0.000005) && Near(Whole(Terms(20u, 20u)[13]), 0.00016, 0.000005));
    // Q: r squared is not r times L squared
    CHECK(!Near(c.r * c.r, c.r * l * l, 0.001));
    // the element of look 3's green for term 11: 11 * 16 + 12 + 1 = 189, weight 3 * 0.97 = 2.91
    CHECK(11u * 16u + 4u * 3u + 1u == 189u && Near(b[189], 2.91, 1e-6));
    // the trap of a15: 4 x channel + look for look 1's blue would be column 9, look 2's green
    CHECK(4u * 2u + 1u == 9u && 9u / 4u == 2u && 9u % 4u == 1u);
}

// ================================================================ Step 10
TRACE(step10)
{
    uint32_t lanes = 8u, lane = 5u;                       // gl_SubgroupSize here, and one lane's gl_SubgroupInvocationID
    uint32_t share = (256u - lane + lanes - 1u) / lanes;  // 32: this lane computes elements 5, 13, 21, ..., 253
    {                                                     //~
        uint32_t count = 0u, last = 0u;                   //~
        for (uint32_t e = lane; e < 256u; e += lanes)     //~
        {                                                 //~
            ++count;                                      //~
            last = e;                                     //~
        }                                                 //~
        CHECK(share == 32u && count == share && last == 253u);
    }                                                     //~
    uint32_t e = lane + 3u * lanes;                       // 29: the fourth of them
    CHECK(e == 29u);
    uint32_t row = 3207u * 16u + e / 16u;                 // 51313: Step 8's tile, its second row
    CHECK(row == 51313u);
    uint32_t column = e % 16u;                            // 13: look 3's green, 4 x 3 + 1
    CHECK(column == 13u && column == 4u * 3u + 1u);
    uint32_t groups = 4096u / (64u / lanes);              // 512: each group of 64 grades 8 tiles
    CHECK(groups == 512u && 64u / lanes == 8u);
}
TRACE(byhand_step10)
{
    // the questions: 32 lanes, a lane's share; 64 lanes, the groups; 32 written in on 8 lanes; noir's green
    CHECK(256u / 32u == 8u);
    CHECK(4096u / (64u / 64u) == 4096u);
    uint32_t computed = 0u;
    bool onlyEvenRowsAndFirstHalf = true;
    for (uint32_t lane = 0u; lane < 8u; ++lane)
        for (uint32_t e = lane; e < 256u; e += 32u)
        {
            ++computed;
            onlyEvenRowsAndFirstHalf = onlyEvenRowsAndFirstHalf && (e / 16u) % 2u == 0u && e % 16u < 8u;
        }
    CHECK(computed == 64u && onlyEvenRowsAndFirstHalf);   // even rows of the tile, looks 0 and 1 only
    const float l = Light(Scene(150u, 112u));
    CHECK(Near(l, 0.5795, 0.00005));
    CHECK(Near(0.97 * (3.0 * l * l - 2.0 * l * l * l), 0.600, 0.001));
    CHECK(Near(Graded(150u, 112u, 13u), 0.600, 0.001) && Byte(Graded(150u, 112u, 13u)) == 153);
    CHECK(Near(3.0 * l * l - 2.0 * l * l * l, 0.618, 0.0006));
    // By hand: which of a01's pixels are computed (even row of its tile, look 0 or 1)
    CHECK((20u * 256u + 20u) % 16u == 4u && (140u * 256u + 176u) % 16u == 0u && (112u * 256u + 150u) % 16u == 6u);
    CHECK((200u * 256u + 113u) % 16u == 1u);
    // By hand: a04, 64 groups of 8 tiles: 512 tiles, rows 0 to 8191 of C: the scene's rows 0 to 31
    CHECK(4096u / 64u == 64u && 64u * 8u * 16u == 8192u && 8192u / 256u == 32u);
    // By hand: a03, gl_LocalInvocationIndex: subgroup 7's lanes are numbered 56 to 63, so its first element is 56 or later
    CHECK(7u * 8u == 56u && 56u / 16u == 3u);
    // a03, check by check: a subgroup s computes its tile's elements from 8 s on; a pixel in row r of its tile is
    // elements 16 r to 16 r + 15. (113, 200): tile 3207, subgroup 7, row 1: not computed. The hills (176, 140): tile
    // 2251, subgroup 3, row 0: not computed. The glow (150, 112): tile 1801, subgroup 1, row 6: computed. (20, 20):
    // tile 321, subgroup 1, row 4: computed.
    CHECK(3207u % 8u == 7u && 16u * 1u < 8u * 7u);
    CHECK(36016u / 16u == 2251u && 2251u % 8u == 3u && 16u * 0u < 8u * 3u);
    CHECK(28822u / 16u == 1801u && 1801u % 8u == 1u && 16u * 6u >= 8u * 1u);
    CHECK(5140u / 16u == 321u && 321u % 8u == 1u && 16u * 4u >= 8u * 1u && 5140u == 20u * 256u + 20u);
    // a02: 512 groups, the tile the group's number: tiles 0 to 511, rows 0 to 8191 of C, the scene's rows 0 to 31
    CHECK(512u * 16u == 8192u && 8192u / 256u == 32u && 20u < 32u && 140u >= 32u);
    // the rows of a01's By-hand answer
    CHECK(140u * 256u + 176u == 36016u && 112u * 256u + 150u == 28822u && 406u - 256u == 150u && 368u - 256u == 112u);
    // the fourth question's powers of L, as the hint gives them
    CHECK(Near(l * l, 0.336, 0.0005) && Near(l * l * l, 0.195, 0.0005));
    CHECK(Near(3.0 * 0.336, 1.008, 1e-9) && Near(2.0 * 0.195, 0.390, 1e-9) && Near(1.008 - 0.390, 0.618, 1e-9));
    CHECK(Near(0.97 * 0.618, 0.600, 0.0006));
    // By hand: 128 lanes: 64 is not a multiple of 128
    CHECK(64u % 128u != 0u && 64u % 8u == 0u && 64u % 16u == 0u && 64u % 32u == 0u && 64u % 64u == 0u);
    // 16 lanes: 4 subgroups a group, 1024 groups
    CHECK(4096u / (64u / 16u) == 1024u);
}

// ================================================================ Step 11
TRACE(step11)
{
    uint32_t x = 432u, y = 140u;                  // a pixel of the picture, in its top right quarter
    uint32_t look = x / 256u + 2u * (y / 256u);   // 1: teal and orange
    CHECK(look == 1u);
    uint32_t row = (y % 256u) * 256u + x % 256u;  // 36016: the scene's pixel (176, 140), in the dark hills
    CHECK(row == 36016u && row == 140u * 256u + 176u);
    uint32_t first = row * 16u + look * 4u;       // 576260: C's element with that look's red; green, blue, alpha follow
    CHECK(first == 576260u);
    CHECK(Is(PictureA(x, y), 21, 31, 76));
}
TRACE(byhand_step11)
{
    // (300, 300): look 3, the scene's (44, 44)
    CHECK(300u / 256u + 2u * (300u / 256u) == 3u && 300u % 256u == 44u);
    // the hills as shot: 43, 24, 50; their light 0.117
    CHECK(Is(PictureA(176u, 140u), 43, 24, 50) && Near(Light(Scene(176u, 140u)), 0.117, 0.0006));
    // the glow as shot: 227, 130, 87
    CHECK(Is(PictureA(150u, 112u), 227, 130, 87));
    // 512 / 16 = 32 groups a side
    CHECK(512u / 16u == 32u);
    // teal and orange's blue of the hills: b + 0.14 + L (-0.16 - 0.14) = 0.300, byte 76
    const Rgb c = Scene(176u, 140u);
    CHECK(Near(c.b + 0.14 + Light(c) * (-0.16 - 0.14), 0.2997, 0.0006));
}

// ================================================================ Step 12
TRACE(step12)
{
    VkClearColorValue grey{{0.12f, 0.12f, 0.12f, 1.f}};  // the truth's background, until Step 15 draws
    CHECK(grey.float32[1] == 0.12f && grey.float32[2] == 0.12f && grey.float32[3] == 1.f);
    long level = std::lround(grey.float32[0] * 255.f);   // 31: what every check's pixel reads until then
    CHECK(level == 31);
}

// ================================================================ Step 13
TRACE(step13)
{
    float inside = Truth(26u, 80u);          // 0.92: on the ring, byte 235
    CHECK(Near(inside, 0.92, 1e-6) && Byte(inside) == 235);
    float outside = Truth(24u, 80u);         // 0.12: just outside it, byte 31
    CHECK(Near(outside, 0.12, 1e-6) && Byte(outside) == 31);
    float mean = 0.f;
    for (uint32_t y = 80u; y < 84u; ++y)
        for (uint32_t x = 24u; x < 28u; ++x)
            mean += Truth(x, y) / 16.f;      // all 16 added: 0.710, byte 181: the input's pixel (6, 20)
    CHECK(Near(mean, 0.710, 0.0005) && Byte(mean) == 181 && mean == Low(6u, 20u));
}
TRACE(byhand_step13)
{
    // sizes: 4,096 floats, 65,536 floats, 256 halves, 4,096 x 16 floats, 64 pairs
    CHECK(64u * 64u == 4096u && 256u * 256u == 65536u && 4096u * 16u == 65536u && 64u * 2u == 128u);
    // Q: the whole value added, not a sixteenth: 16 times too large, 11.36, stored as 1 after the clamp
    CHECK(Near(Low(6u, 20u) * 16.f, 11.36, 0.005));
    // Q: the stripe's pixel (47, 190): truth 54, its input pixel (11, 47) 199
    CHECK(Byte(Truth(47u, 190u)) == 54 && Byte(Low(11u, 47u)) == 199);
    // the truth along row 80: 31 up to x = 24, 235 from x = 26
    CHECK(Byte(Truth(20u, 80u)) == 31 && Byte(Truth(25u, 80u)) == 234 && Byte(Truth(27u, 80u)) == 235);
    // kLayer1's first element, 0x2370: a half of 0.0145
    CHECK(kLayer1[0] == 0x2370u && Near(Whole(kLayer1[0]), 0.0145, 0.00005));
}

// ================================================================ Step 14
TRACE(step14)
{
    uint32_t i = 6u, row = 20u;                        // invocation 6 of group 20: the input's pixel (6, 20)
    uint32_t k = 12u;                                  // its input 12: the first of the 4 x 4's last row
    int x = std::clamp(int(i + k % 4u) - 1, 0, 63);    // 5: one pixel to the left
    CHECK(x == 5);
    int y = std::clamp(int(row + k / 4u) - 1, 0, 63);  // 22: two rows down
    CHECK(y == 22);
    CHECK(Network(i, row).inputs[k] == Half(Low(uint32_t(x), uint32_t(y))));
    uint32_t e = i + 5u * 64u;                         // 326: the sixth element invocation 6 computes of each product
    CHECK(e == 326u);
    uint32_t r = e / 16u, column = e % 16u;            // row 20, column 6: pixel 20's hidden unit 6, not pixel 6's
    CHECK(r == 20u && column == 6u && r != i);
}
TRACE(byhand_step14)
{
    // the questions: the clamp at the corner; invocation 63's last element; 16 rows an invocation; four tiles
    CHECK(std::clamp(int(0u + 0u % 4u) - 1, 0, 63) == 0 && std::clamp(int(0u + 0u / 4u) - 1, 0, 63) == 0);
    CHECK(63u + 15u * 64u == 1023u && 1023u / 16u == 63u && 1023u % 16u == 15u);
    std::vector<uint32_t> rows;
    for (uint32_t e = 6u; e < 1024u; e += 64u)
        rows.push_back(e / 16u);
    CHECK(rows.size() == 16u && rows.front() == 0u && rows.back() == 60u && rows[1] - rows[0] == 4u);
    CHECK(64u / 16u == 4u);
    // By hand: the ring's edge: output 2 of pixel (6, 20) is 0.866, byte 221; the nearest pixel's 181; the truth's 235
    const Block b = Network(6u, 20u);
    CHECK(Near(b.outputs[2], 0.866, 0.0006) && Byte(b.outputs[2]) == 221 && Byte(Low(6u, 20u)) == 181 && Byte(Truth(26u, 80u)) == 235);
    // By hand: two of pixel (6, 20)'s 16 hidden units are cut to 0 by the ReLU
    CHECK(std::count(b.hidden.begin(), b.hidden.end(), uint16_t(0u)) == 2);
    // By hand: no ReLU: the stripe's pixel (47, 190) comes out 156, not 84 (the app's run b05 reads 156 too)
    CHECK(Byte(Network(11u, 47u).outputs[11]) == 84 && Byte(Network(11u, 47u, false).outputs[11]) == 156);
    // By hand: an input at the picture's edge: pixel (63, 0), k = 3: x 65 clamped to 63, y -1 clamped to 0
    CHECK(std::clamp(int(63u + 3u % 4u) - 1, 0, 63) == 63 && std::clamp(int(0u + 3u / 4u) - 1, 0, 63) == 0);
    // a sum of -0.3 becomes 0
    CHECK(std::max(-0.3f, 0.f) == 0.f);
    // the first question's trap: in unsigned arithmetic 0 - 1 is 4,294,967,295, which the clamp turns into 63
    CHECK(0u + 0u % 4u - 1u == 4294967295u && std::clamp(0u + 0u % 4u - 1u, 0u, 63u) == 63u);
    // By hand: the inputs column by column (the app's run b04 reads 26 and 225; the arithmetic is not repeated here)
    // By hand: the input's pixel of the truth's (26, 80) is (6, 20); its block's output 2 is (26 % 4) + 4 * (80 % 4)
    CHECK(26u / 4u == 6u && 80u / 4u == 20u && (80u % 4u) * 4u + 26u % 4u == 2u);
}

// ================================================================ Step 15
TRACE(step15)
{
    uint32_t x = 282u, y = 80u;                                 // a pixel of the picture, in the top right panel: the network's
    uint32_t qx = x % 256u, qy = y % 256u;                      // (26, 80) within its panel
    CHECK(qx == 26u && qy == 80u && y < 256u && x >= 256u);
    uint32_t pixel = (qy / 4u) * 64u + qx / 4u;                 // 1286: the input's pixel (6, 20)
    CHECK(pixel == 1286u && pixel == 20u * 64u + 6u);
    uint32_t element = pixel * 16u + (qy % 4u) * 4u + qx % 4u;  // 20578: output 2 of that pixel's block
    CHECK(element == 20578u && element - pixel * 16u == 2u);
    CHECK(Byte(Network(qx / 4u, qy / 4u).outputs[element - pixel * 16u]) == 221);
}
TRACE(byhand_step15)
{
    // (303, 190): the network's panel, q (47, 190), the input's pixel (11, 47), output 2 * 4 + 3 = 11
    CHECK(303u % 256u == 47u && 190u / 4u == 47u && 47u / 4u == 11u && (190u % 4u) * 4u + 47u % 4u == 11u);
    CHECK(Byte(Network(11u, 47u).outputs[11]) == 84);
    // (26, 80) in the top left panel: the input's pixel (6, 20), 181
    CHECK(Byte(Low(26u / 4u, 80u / 4u)) == 181);
    // the errors' panel before Step 16: the background (0.06, 0.07, 0.1) is 15, 18, 26
    CHECK(Byte(0.06f) == 15 && Byte(0.07f) == 18 && Byte(0.1f) == 26);
    // the row and column swapped in the block: (q.x % 4) * 4 + q.y % 4 is output 8, not 2
    CHECK((26u % 4u) * 4u + 80u % 4u == 8u);
}

// ================================================================ Step 16
TRACE(step16)
{
    std::array<float, 64> sums{};
    for (uint32_t i = 0u; i < 64u; ++i)
        sums[i] = float(i + 1u);                       // 1, 2, ..., 64: stand-ins for the 64 invocations' errors
    for (uint32_t stride = 32u; stride > 0u; stride /= 2u)
        for (uint32_t i = 0u; i < stride; ++i)
            sums[i] += sums[i + stride];               // stride 32 leaves 1 + 33 in sums[0]; all six leave 2080
    CHECK(sums[0] == 2080.f && 64 * 65 / 2 == 2080);
    float bar = 1000.f * std::sqrt(4.8428f / 1024.f);  // 68.8: row 8's network bar is lit where x is 0 to 68
    CHECK(Near(bar, 68.8, 0.05));
    CHECK(Near(RowErrors()[8].network, 4.8428, 0.0005) && Near(Bar(RowErrors()[8].network, 1024.f), bar, 0.01));
}
TRACE(byhand_step16)
{
    // the truth pixel of output s = 6 for invocation 6 of group 20: (4 * 6 + 2, 4 * 20 + 1) = (26, 81)
    CHECK(4u * 6u + 6u % 4u == 26u && 4u * 20u + 6u / 4u == 81u);
    CHECK((20u * 4u + 6u / 4u) * 256u + 6u * 4u + 6u % 4u == 81u * 256u + 26u);
    // six steps: 32, 16, 8, 4, 2, 1
    uint32_t steps = 0u;
    for (uint32_t stride = 32u; stride > 0u; stride /= 2u)
        ++steps;
    CHECK(steps == 6u);
    // the tree started at 16 on 1, 2, ..., 64: sums[0] is 1 + 2 + ... + 32 = 528
    std::array<float, 64> sums{};
    for (uint32_t i = 0u; i < 64u; ++i)
        sums[i] = float(i + 1u);
    for (uint32_t stride = 16u; stride > 0u; stride /= 2u)
        for (uint32_t i = 0u; i < stride; ++i)
            sums[i] += sums[i + stride];
    CHECK(sums[0] == 528.f && 32 * 33 / 2 == 528);
    // and after its first step alone (stride 32): 1 + 33
    {
        std::array<float, 64> first{};
        for (uint32_t i = 0u; i < 64u; ++i)
            first[i] = float(i + 1u);
        for (uint32_t i = 0u; i < 32u; ++i)
            first[i] += first[i + 32u];
        CHECK(first[0] == 34.f);
    }
    // row 8: the network's sum 4.8428, bar 68.8 (69 pixels); the nearest pixel's 13.401, bar 114.4 (115 pixels)
    const Pair row8 = RowErrors()[8];
    CHECK(Near(row8.network, 4.8428, 0.0005) && Near(Bar(row8.network, 1024.f), 68.8, 0.05));
    CHECK(Near(row8.nearest, 13.401, 0.001) && Near(Bar(row8.nearest, 1024.f), 114.4, 0.05));
    // started at 16, row 8's network bar is the left half's only: 45.0, so pixel 60 is dark (the app's run b08)
    const Pair half = TreeSum(RowPairs(8u), 16u);
    CHECK(Near(Bar(half.network, 1024.f), 45.0, 0.05) && Bar(half.network, 1024.f) < 60.f);
    CHECK(half.network < row8.network / 2.f);       // more than half of row 8's error is in its right half
    // invocation 0's own pair: next to nothing, a bar of less than one pixel (run b10)
    CHECK(Bar(RowPairs(8u)[0].network, 1024.f) < 1.f);
    // the whole picture: the network 0.0642, lit where x is 0 to 64; the nearest pixel 0.1109, lit where x is 0 to 110
    const Pair all = Whole64();
    CHECK(Near(std::sqrt(all.network / 65536.f), 0.0642, 0.00005) && Near(Bar(all.network, 65536.f), 64.2, 0.05));
    CHECK(Near(std::sqrt(all.nearest / 65536.f), 0.1109, 0.00005) && Near(Bar(all.nearest, 65536.f), 110.9, 0.05));
    CHECK(60.f < Bar(all.network, 65536.f) && 105.f < Bar(all.nearest, 65536.f) && 60.f < Bar(row8.network, 1024.f));
    // over 32 rows only: 37.7 and 60.9, so both of the spec's pixels, 60 and 105, are dark (run b11)
    const Pair top = Whole64(32u);
    CHECK(Near(Bar(top.network, 65536.f), 37.7, 0.05) && Near(Bar(top.nearest, 65536.f), 60.9, 0.05));
    // the bars' colours as bytes: cyan (0.2, 0.85, 1.0) is 51, 217, 255; amber (1.0, 0.6, 0.15) is 255, 153, 38
    CHECK(Byte(0.2f) == 51 && Byte(0.85f) == 217 && Byte(1.0f) == 255 && Byte(0.6f) == 153 && Byte(0.15f) == 38);
    // the spec's pixels: (316, 281) is the panel's x 60, line 25 = 3 * 8 + 1; (316, 496) line 240; (361, 466) x 105, line 210
    CHECK(316u - 256u == 60u && 281u - 256u == 25u && 25u / 3u == 8u && 25u % 3u == 1u);
    CHECK(496u - 256u == 240u && 466u - 256u == 210u && 361u - 256u == 105u);
    // the panel's last 64 lines, where every pixel adds the 64 rows' pairs: 64 x 256 pixels
    CHECK((256u - 192u) * 256u == 16384u);
}

// ================================================================ Step 17
TRACE(step17)
{
    uint32_t lanes = 32u, subgroups = 64u / lanes;  // a GPU of 32 lanes: 2 subgroups in the group, gl_NumSubgroups
    CHECK(subgroups == 2u);
    uint32_t first = 1u;                            // subgroup 1 (its gl_SubgroupID) starts at tile 1
    uint32_t second = first + subgroups;            // 3: its next tile
    CHECK(second == 3u);
    uint32_t third = second + subgroups;            // 5: not below 4, so it has no third
    CHECK(third == 5u && third >= 4u);
    uint32_t element = second * 256u;               // 768: tile 3's first element in inputs, hidden and outputs
    CHECK(element == 768u && element / 16u == 48u);
}
TRACE(byhand_step17)
{
    // the questions: 8 lanes, the subgroups with no tile; 64 lanes, subgroup 0's tiles; tile 2's first element; the
    // multiply-adds of a subgroup of 64 lanes for one row, both layers
    auto tilesOf = [](uint32_t id, uint32_t subgroups) {
        uint32_t count = 0u;
        for (uint32_t t = id; t < 4u; t += subgroups)
            ++count;
        return count;
    };
    uint32_t without = 0u, taken = 0u;
    for (uint32_t id = 0u; id < 8u; ++id)
    {
        without += tilesOf(id, 8u) == 0u ? 1u : 0u;
        taken += tilesOf(id, 8u);
    }
    CHECK(without == 4u && taken == 4u);
    CHECK(tilesOf(0u, 1u) == 4u);
    CHECK(2u * 256u == 512u);
    CHECK(tilesOf(0u, 1u) * 2u == 8u);
    // every size takes each tile once: 16 lanes, 4 subgroups, one tile each; 32 lanes, two each
    CHECK(tilesOf(0u, 4u) + tilesOf(1u, 4u) + tilesOf(2u, 4u) + tilesOf(3u, 4u) == 4u && tilesOf(0u, 2u) + tilesOf(1u, 2u) == 4u);
    // 128 lanes: 64 is not a multiple
    CHECK(64u % 128u != 0u);
    // 16 lanes: subgroup 3 takes tile 3 only (its next would be 7)
    CHECK(tilesOf(3u, 4u) == 1u && 3u + 4u == 7u);
    // one layer's product for a row: 64 x 16 elements of 16 products each; tile 2 starts at the row's pixel 32
    CHECK(64u * 16u * 16u == 16384u && 512u / 16u == 32u);
}
