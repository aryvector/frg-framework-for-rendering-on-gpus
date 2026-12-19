// Lesson 77's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 77 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Colour, FloatToUnorm,
// PackBc1Block, DecodeBc1Block, LevelBytes, DispatchFor, SharedMemoryFits) and work the apps' arithmetic as the
// READMEs give it (the gradient, the cells, the picture's places, the median, the plaid, the blurs, the tile). What
// the apps do with each mistake is measured by renders/appvariants.py, not here: the byhand_ traces check the
// arithmetic of the By-hand answers, the tables' rows and Part 1's sums.
#include <Common/Colour.hpp>
#include <Formats/Compressed.hpp>
#include <Formats/FormatTable.hpp>
#include <Formats/Formats.hpp>
#include <Pipelines/Compute.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

using namespace FRG::Common;
using namespace FRG::Formats;
using namespace FRG::Pipelines;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static long Stored(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded

// The README's gradient, texel (x, y), in floats.
static void Gradient(int x, int y, float& r, float& g, float& b)
{
    const float u = x / 2047.0f, v = y / 2047.0f;
    r = 0.5f + 0.45f * std::sin(6.28318531f * (1.5f * u + 0.3f * v));
    g = 0.5f + 0.45f * std::sin(6.28318531f * (v + 0.2f * u) + 1.0f);
    b = 0.5f + 0.45f * std::sin(6.28318531f * (0.8f * u - 0.6f * v) + 2.0f);
}

// The README's plaid, texel (x, y): the last rule that holds.
static uint32_t Plaid(int x, int y)
{
    const int u = x % 64, v = y % 64;
    uint32_t c = 0x141828;
    if (v >= 28 && v < 36) c = 0x6E3C8C;
    if (u >= 28 && u < 36) c = 0x287878;
    if (v < 4) c = 0x3C5ADC;
    if (u < 4) c = 0xC83C3C;
    if (v == 62) c = 0xF0DC50;
    if (u == 62) c = 0xFFFFFF;
    return c;
}

// The blur of texel (x, y): the 17 texels from -8 to 8 along (dx, dy), clamped to the plaid, each channel rounded.
static std::array<long, 3> Blurred(int x, int y, int dx, int dy)
{
    double sum[3] = {0, 0, 0};
    for (int k = -8; k <= 8; ++k)
    {
        const uint32_t c = Plaid(std::clamp(x + k * dx, 0, 1023), std::clamp(y + k * dy, 0, 1023));
        sum[0] += (c >> 16) & 0xFF; sum[1] += (c >> 8) & 0xFF; sum[2] += c & 0xFF;
    }
    return {std::lround(sum[0] / 17), std::lround(sum[1] / 17), std::lround(sum[2] / 17)};
}

// =====================================================================================================================
// Steps 1 to 4: the intensities of Step 1's table, and Part 1's arithmetic on renders/make.out and make-again.out
TRACE(byhand_part1)
{
    CHECK(4 * 2 / 8.0 == 1 && 64 * 2 / 8.0 == 16 && 1024 * 2 / 8.0 == 256);
    CHECK(Near(283.29 / 29.89, 9.5, 0.05) && Near(283.29 / 34.59, 8.2, 0.05) && Near(317.22 / 29.93, 10.6, 0.05));
    CHECK(Near(34.59 / 29.89, 1.16, 0.005) && Near(36.40 / 29.93, 1.22, 0.005));   // vec4 against one float
    CHECK(Near(4.64 / 4.49, 1.03, 0.005) && Near(5.05 / 4.48, 1.13, 0.005));       // 4 FLOPs a byte against 1
    // 64 and 256 FLOPs a byte, both runs: between 75 and 82
    CHECK(std::min({75.15, 81.38, 81.03, 75.92}) > 75 && std::max({75.15, 81.38, 81.03, 75.92}) < 82);
    const double first[12] = {4.49, 4.64, 7.58, 114.31, 422.19, 4.88, 8.79, 28.47, 100.26, 413.18, 15.52, 16.29};
    const double second[12] = {4.48, 5.05, 6.77, 106.01, 452.56, 7.38, 12.84, 38.06, 105.14, 483.84, 14.75, 10.81};
    double lo = 9, hi = 0;
    for (int i = 0; i < 12; ++i) { lo = std::min(lo, second[i] / first[i]); hi = std::max(hi, second[i] / first[i]); }
    CHECK(Near(lo, 0.66, 0.005) && Near(hi, 1.51, 0.005));
    // Step 3: the known count's GFLOP/s over the pushed one's, both runs, at 16 and 64 FMAs, then at 4
    CHECK(Near(115.68 / 61.11, 1.9, 0.01) && Near(283.29 / 75.43, 3.76, 0.01));
    CHECK(Near(106.24 / 41.80, 2.54, 0.01) && Near(317.22 / 56.43, 5.6, 0.03));
    CHECK(Near(29.89 / 27.52, 1.09, 0.005) && Near(29.93 / 18.19, 1.65, 0.005));
    // where both keep a loop, at 256 and 1024 FMAs: the pushed kernel's time over the known one's
    CHECK(Near(100.26 / 114.31, 0.88, 0.005) && Near(413.18 / 422.19, 0.98, 0.005) &&
          Near(105.14 / 106.01, 0.99, 0.005) && Near(483.84 / 452.56, 1.07, 0.005));
    // Step 4: the packed kernel's time over the vec4 one's
    CHECK(Near(16.29 / 15.52, 1.05, 0.005) && Near(10.81 / 14.75, 0.73, 0.005));
    // Step 5, renders/first_run.out: the first run over the median of the five after it, all nine, each above 1
    const double firstRun[9] = {51.93, 13.92, 20.28, 50.41, 14.37, 20.21, 53.31, 14.74, 19.71};
    double timed[9][5] = {{3.40, 2.60, 3.00, 2.75, 2.76}, {2.87, 2.89, 2.07, 2.02, 1.81}, {2.66, 2.24, 2.34, 2.80, 3.16},
                          {2.92, 3.22, 2.97, 2.38, 2.69}, {2.36, 2.97, 3.01, 2.43, 1.96}, {2.13, 2.43, 2.38, 2.08, 2.37},
                          {2.67, 2.84, 2.49, 2.93, 3.24}, {2.84, 2.29, 1.71, 1.67, 1.95}, {2.30, 2.16, 2.40, 2.70, 2.63}};
    double least = 99, most = 0;
    for (int i = 0; i < 9; ++i)
    {
        std::sort(timed[i], timed[i] + 5);
        least = std::min(least, firstRun[i] / timed[i][2]);
        most = std::max(most, firstRun[i] / timed[i][2]);
    }
    CHECK(least > 1 && Near(least, 5.9, 0.05) && Near(most, 18.8, 0.05));
    CHECK(timed[7][0] == 1.67 && timed[7][4] == 2.84);   // the packed image's five, the third run of the app
    // Step 5, renders/times.out: the packed and BC1 medians over the wide one's, and the tile's gain
    CHECK(Near(1.81 / 2.68, 0.68, 0.005) && Near(2.26 / 2.46, 0.92, 0.005) && Near(2.04 / 2.65, 0.77, 0.005));
    CHECK(Near(2.27 / 2.65, 0.86, 0.005) && Near(2.40 / 2.46, 0.98, 0.005) && Near(2.33 / 2.68, 0.87, 0.005));
    CHECK(2.27 > 2.04 && 2.33 > 1.81 && 2.40 > 2.26);
    CHECK(Near(17 / 1.25, 13.6, 1e-9) && Near(8.02 / 5.96, 1.35, 0.005) && Near(7.93 / 6.45, 1.23, 0.005));
    CHECK(Near(8.67 / 6.88, 1.26, 0.005) && Near(7.37 / 5.80, 1.27, 0.005) && Near(9.41 / 7.46, 1.26, 0.005));
    CHECK(7.98 > 7.82);
    // Step 5: rows against columns, the three runs, {rows, columns}: straight the columns faster twice, tiled the rows
    const double straight[3][2] = {{8.02, 7.37}, {7.93, 7.82}, {8.67, 9.41}};
    const double tiled[3][2] = {{5.96, 5.80}, {6.45, 7.98}, {6.88, 7.46}};
    int columnsStraight = 0, rowsTiled = 0;
    for (int i = 0; i < 3; ++i)
    {
        columnsStraight += straight[i][1] < straight[i][0];
        rowsTiled += tiled[i][0] < tiled[i][1];
    }
    CHECK(columnsStraight == 2 && rowsTiled == 2);
    // the time bars of the two figures: the third runs, each over its slowest
    CHECK(std::lround(448 * 2.26 / 2.46) == 412 && std::lround(448 * 2.40 / 2.46) == 437);
    CHECK(Near(8.67 / 9.41, 0.92, 0.005) && Near(6.88 / 9.41, 0.73, 0.005) && Near(7.46 / 9.41, 0.79, 0.005));
}

// Step 8: the background
TRACE(step8)
{
    Colour background = Colour::FromHex(0x1E222A);        // background: r 0.118, g 0.133, b 0.165: each byte over 255
    CHECK(Near(background.r, 0.118, 0.0005) && Near(background.g, 0.133, 0.0005) && Near(background.b, 0.165, 0.0005));
    VkClearColorValue clear = background.AsClearColor();  // clear.float32: 0.118, 0.133, 0.165, 1: stored as 30, 34, 42
    CHECK(clear.float32[3] == 1.0f && Stored(clear.float32[0]) == 30 && Stored(clear.float32[1]) == 34 &&
          Stored(clear.float32[2]) == 42);
}

// Step 9: one texel of the gradient, and its packed red
TRACE(step9)
{
    float u = 676 / 2047.0f;                                                           // 0.3302: x over 2047
    CHECK(Near(u, 0.3302, 0.00005));
    float v = 1064 / 2047.0f;                                                          // 0.5198: y over 2047
    CHECK(Near(v, 0.5198, 0.00005));
    float red = 0.5f + 0.45f * std::sin(6.28318531f * (1.5f * u + 0.3f * v));         // 0.1338
    CHECK(Near(red, 0.1338, 0.00005));
    float green = 0.5f + 0.45f * std::sin(6.28318531f * (v + 0.2f * u) + 1.0f);       // 0.0502
    CHECK(Near(green, 0.0502, 0.00005));
    float blue = 0.5f + 0.45f * std::sin(6.28318531f * (0.8f * u - 0.6f * v) + 2.0f); // 0.9462
    CHECK(Near(blue, 0.9462, 0.00005));
    uint32_t packedRed = FloatToUnorm(red, 8);                                         // 34: 0.1338 x 255 = 34.12, rounded
    CHECK(packedRed == 34 && Near(red * 255.0, 34.12, 0.005));
    float readBack = UnormToFloat(packedRed, 8);                                       // 0.1333: 34 / 255, what a shader reads
    CHECK(Near(readBack, 0.1333, 0.00005) && readBack == 34.0f / 255.0f);
    CHECK(FloatToUnorm(green, 8) == 13 && FloatToUnorm(blue, 8) == 241);
    CHECK(std::fabs(red - readBack) <= 0.5f / 255.0f);
}

// Step 9: one block packed and decoded, and BC1's bytes
TRACE(step9_block)
{
    uint16_t color0 = uint16_t(FloatToUnorm(0.9f, 5) << 11 | FloatToUnorm(0.5f, 6) << 5 | FloatToUnorm(0.2f, 5)); // 0xE406: 28, 32, 6
    CHECK(color0 == 0xE406 && FloatToUnorm(0.9f, 5) == 28 && FloatToUnorm(0.5f, 6) == 32 && FloatToUnorm(0.2f, 5) == 6);
    uint16_t color1 = uint16_t(FloatToUnorm(0.1f, 5) << 11 | FloatToUnorm(0.1f, 6) << 5 | FloatToUnorm(0.1f, 5)); // 0x18C3: 3, 6, 3
    CHECK(color1 == 0x18C3 && FloatToUnorm(0.1f, 5) == 3 && FloatToUnorm(0.1f, 6) == 6);
    std::array<uint8_t, 16> codes{0, 1, 2, 3};                       // texels 0 to 3 take codes 0 to 3, the rest 0
    CHECK(codes[3] == 3 && codes[4] == 0 && codes[15] == 0);
    std::array<std::byte, 8> block = PackBc1Block(color0, color1, codes);   // 8 bytes: color0, color1, then the codes
    CHECK(block[0] == std::byte(0x06) && block[1] == std::byte(0xE4) && block[2] == std::byte(0xC3) &&
          block[3] == std::byte(0x18) && block[4] == std::byte(0xE4) && block[5] == std::byte(0));
    std::array<TexelValue, 16> four = DecodeBc1Block(block, false);  // four[2].rgba[0]: 0.634, (2 x 28/31 + 3/31) / 3
    CHECK(Near(four[2].rgba[0], 0.634, 0.0005) && Near(four[2].rgba[0], (2.0 * 28 / 31 + 3.0 / 31) / 3, 1e-12));
    CHECK(Near(four[0].rgba[0], 28.0 / 31, 1e-12) && Near(four[1].rgba[0], 3.0 / 31, 1e-12) &&
          Near(four[3].rgba[0], (28.0 / 31 + 2 * 3.0 / 31) / 3, 1e-12));
    VkDeviceSize bytes = LevelBytes(*FindFormat(VK_FORMAT_BC1_RGB_UNORM_BLOCK), {2048, 2048, 1}); // 2097152: 512 x 512 x 8
    CHECK(bytes == 2097152 && bytes == 512u * 512u * 8u);
    double perTexel = double(bytes) / (2048.0 * 2048.0);             // 0.5
    CHECK(perTexel == 0.5);
}

// Step 9's table, the encoder's figure, and its By-hand answers
TRACE(byhand_step9)
{
    CHECK(LevelBytes(*FindFormat(VK_FORMAT_R32G32B32A32_SFLOAT), {2048, 2048, 1}) == 67108864);
    CHECK(LevelBytes(*FindFormat(VK_FORMAT_R8G8B8A8_UNORM), {2048, 2048, 1}) == 16777216);
    CHECK(67108864 / (2048.0 * 2048) == 16 && 16777216 / (2048.0 * 2048) == 4);
    float r, g, b;
    Gradient(1596, 136, r, g, b);
    CHECK(Near(r, 0.9178, 0.00005) && Near(g, 0.8049, 0.00005) && Near(b, 0.2405, 0.00005));
    CHECK(FloatToUnorm(r, 8) == 234 && FloatToUnorm(g, 8) == 205 && FloatToUnorm(b, 8) == 61);
    // the two colours the other way round: color0 0x18C3 is not above 0xE406, so code 3 decodes as black
    std::array<uint8_t, 16> codes{3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3};
    const std::array<TexelValue, 16> swapped = DecodeBc1Block(PackBc1Block(0x18C3, 0xE406, codes), false);
    CHECK(swapped[0].rgba[0] == 0.0 && swapped[0].rgba[1] == 0.0 && swapped[0].rgba[2] == 0.0);
    // the bytes a texel: a block's bytes (a04), a block's over 16 for RGBA8 (a05), whole numbers (a13)
    CHECK(448.0 * 8 / 16 == 16 * (448.0 * 0.5 / 16));
    CHECK(448.0 * (4.0 / 16) / 16 * 16 == 448.0 * 4 / 16);
    CHECK(2097152 / 4194304 == 0);
    // the copy's extent in blocks (a12): 512 by 512 texels written, a sixteenth; the cells inside and outside
    CHECK(2048 / 4 == 512 && (512 / 8) * (512 / 8) == 4096 && 4096 * 16 == 65536);
    CHECK(65536 - 4096 == 61440 && 63502 - 61440 == 2062);
}

// Step 10: one invocation of the read
TRACE(step10)
{
    DispatchSize groups = DispatchFor({256, 256, 1}, {8, 8, 1}); // 32 x 32 x 1 groups: one invocation a cell
    CHECK(groups.x == 32 && groups.y == 32 && groups.z == 1);
    uint32_t cellX = 5, cellY = 2;                               // the invocation's global id: cell (5, 2)
    CHECK(cellX == 5 && cellY == 2);
    uint32_t firstX = cellX * 8, firstY = cellY * 8;             // (40, 16): its first texel; its last is (47, 23)
    CHECK(firstX == 40 && firstY == 16 && firstX + 7 == 47 && firstY + 7 == 23);
    uint32_t place = cellY * 256 + cellX;                        // 517: where its sum goes in the buffer
    CHECK(place == 517);
    uint32_t wide = 64 * 16, packed = 64 * 4, bc1 = 64 / 2;      // 1024, 256, 32: the bytes it reads, by format
    CHECK(wide == 1024 && packed == 256 && bc1 == 32);
}

TRACE(byhand_step10)
{
    CHECK(255 * 8 == 2040 && 255 * 8 + 7 == 2047 && 255 * 256 + 255 == 65535);
    CHECK(65536 / 2 == 32768);   // half the cells, run a02
    CHECK(Near(192 * 2.0 / 255 / (192 * 1e-4), 78, 0.5));   // BC1's allowance is 78 times the others'
}

// Step 11: the checks' pixels, and two bars
TRACE(step11)
{
    int y = 360;                                  // a line of the picture: the BC1 row's texel check is at (215, 360)
    CHECK(y == 360);
    int format = (y - 16) / 168;                  // 2: row k starts at line 16 + 168 k
    CHECK(format == 2 && 16 + 168 * 2 <= 360);
    int line = (y - 16) - 168 * format;           // 8: line 8 of that row
    CHECK(line == 8);
    int texelX = 8 * (215 - 16) + 4;              // 1596: the gradient panel shows every 8th texel across
    CHECK(texelX == 1596);
    int texelY = 16 * line + 8;                   // 136: and every 16th down
    CHECK(texelY == 136);
    float rgba8Bar = 448.0f * 4.0f / 16.0f;       // 112: RGBA8's bytes bar, pixels 40 to 151
    CHECK(rgba8Bar == 112.0f && 40 + 112 - 1 == 151);
    float bc1Bar = 448.0f * 0.5f / 16.0f;         // 14: BC1's, pixels 40 to 53; pixel 54 stays background
    CHECK(bc1Bar == 14.0f && 53 - 40 < bc1Bar && !(54 - 40 < bc1Bar));
}

TRACE(byhand_step11)
{
    // the table: (100, 82) is row 0, texel (676, 1064); the tiles at line 144 of each row
    CHECK((82 - 16) / 168 == 0 && 8 * (100 - 16) + 4 == 676 && 16 * (82 - 16) + 8 == 1064);
    CHECK((323 - 16) / 168 == 1 && 151 - 40 < 112 && (491 - 16) / 168 == 2);
    CHECK(160 - 16 - 0 >= 136 && 160 - 16 < 156 && 328 - 16 - 168 >= 136 && 496 - 16 - 336 < 156);
    // y = 10: C++'s integer division rounds towards zero (the shader's was not measured)
    CHECK((10 - 16) / 168 == 0 && (10 - 16) - 168 * 0 == -6);
    // (300, 190): row 1, line 6, texel (1003, 601)
    CHECK((190 - 16) / 168 == 1 && (190 - 16) - 168 == 6 && 1000 + (300 - 288) / 4 == 1003 && 600 + 6 / 4 == 601);
    // a 640 by 640 target
    CHECK((640 - 512) / 2 == 64 && 64 + 512 == 576);
    // the loss panel, x 288 to 495: 208 pixels wide
    CHECK(496 - 288 == 208);
}

// Step 12: the median, and a NaN compared
TRACE(step12)
{
    std::vector<double> runs{9.1, 3.2, 3.1, 3.3, 3.0};                 // five timed runs, ms; the first was disturbed
    CHECK(runs.size() == 5);
    std::sort(runs.begin(), runs.end());                               // 3.0, 3.1, 3.2, 3.3, 9.1
    CHECK(runs[0] == 3.0 && runs[1] == 3.1 && runs[2] == 3.2 && runs[3] == 3.3 && runs[4] == 9.1);
    double median = runs[runs.size() / 2];                             // 3.2: the 9.1 does not move it
    CHECK(median == 3.2);
    double mean = (3.0 + 3.1 + 3.2 + 3.3 + 9.1) / 5;                   // 4.34: the 9.1 would carry it
    CHECK(Near(mean, 4.34, 1e-9));
    float unwritten = std::bit_cast<float>(0xFFFFFFFFu);               // a NaN: what the fill leaves where no run wrote
    CHECK(std::isnan(unwritten));
    bool wrongIfAbove = std::fabs(unwritten - 12.5f) > 0.0192f;        // false: written so, a NaN passes
    CHECK(!wrongIfAbove);
    bool wrongIfNotWithin = !(std::fabs(unwritten - 12.5f) <= 0.0192f); // true: written so, a NaN is wrong
    CHECK(wrongIfNotWithin);
}

TRACE(byhand_step12)
{
    CHECK(Near(192 * 1e-4, 0.0192, 1e-12) && Near(192 * 2.0 / 255, 1.506, 0.0005) && 64 * 3 == 192);
    std::vector<double> runs{3.0, 3.1, 3.2, 3.3};
    CHECK(runs[runs.size() / 2] == 3.2);
}

// Step 14: one texel's bytes, the table of the plaid, and the By-hand answers
TRACE(step14)
{
    uint32_t c = 0xC83C3C;                         // texel (386, 394): the red stripe down
    CHECK(c == Plaid(386, 394));
    std::byte red = std::byte(c >> 16);            // 0xC8: the first byte, R of R8G8B8A8
    CHECK(red == std::byte(0xC8));
    std::byte green = std::byte(c >> 8);           // 0x3C: the cast keeps the lowest 8 bits
    CHECK(green == std::byte(0x3C));
    std::byte blue = std::byte(c);                 // 0x3C; the fourth byte is 255
    CHECK(blue == std::byte(0x3C));
    size_t at = (size_t(394) * 1024 + 386) * 4;    // 1615368: where the texel starts in the bytes
    CHECK(at == 1615368);
}

TRACE(byhand_step14)
{
    CHECK(388 % 64 == 4 && 394 % 64 == 10 && Plaid(388, 394) == 0x141828);
    CHECK(Plaid(386, 394) == 0xC83C3C && Plaid(382, 394) == 0xFFFFFF && 382 % 64 == 62);
    CHECK(400 % 64 == 16 && 385 % 64 == 1 && Plaid(400, 385) == 0x3C5ADC);
    CHECK(412 % 64 == 28 && 413 % 64 == 29 && Plaid(412, 413) == 0x287878);
    CHECK(446 % 64 == 62 && Plaid(446, 446) == 0xFFFFFF);
    CHECK((1 * 1024 + 0) * 4 == 4096);
}

// Step 15: one invocation along the rows
TRACE(step15)
{
    int dirX = 1, dirY = 0;                         // the pushed direction: along the rows
    CHECK(dirX == 1 && dirY == 0);
    int groupX = 6, groupY = 394;                   // one group of the 16 x 1024
    CHECK(groupX < 16 && groupY < 1024);
    int firstX = groupX * 64, firstY = groupY;      // (384, 394): the group's first texel
    CHECK(firstX == 384 && firstY == 394);
    int x = firstX + 2 * dirX, y = firstY + 2 * dirY; // (386, 394): invocation 2's texel
    CHECK(x == 386 && y == 394);
    int from = x - 8 * dirX, to = x + 8 * dirX;     // 378 to 394: its 17 texels along the row
    CHECK(from == 378 && to == 394 && to - from + 1 == 17);
    int red = (4 * 0xC8 + 0xFF + 12 * 0x14) / 17;   // 76: four of the red stripe, the white thread, twelve of the cloth
    CHECK(red == 76);
    uint32_t reads = 17u * 1024 * 1024;             // 17825792: every texel fetched 17 times
    CHECK(reads == 17825792u);
}

TRACE(byhand_step15)
{
    // the 17 of (386, 394) along the row: 4 red, 1 white, 12 cloth; the average the check reads
    int red = 0, white = 0, cloth = 0;
    for (int k = 378; k <= 394; ++k)
    {
        const uint32_t c = Plaid(k, 394);
        red += c == 0xC83C3C; white += c == 0xFFFFFF; cloth += c == 0x141828;
    }
    CHECK(red == 4 && white == 1 && cloth == 12);
    CHECK((Blurred(386, 394, 1, 0) == std::array<long, 3>{76, 46, 57}));
    // the columns: (394, 386), 4 blue, 1 yellow, 12 cloth: (42, 51, 85)
    int blueStripe = 0, yellow = 0, cloth2 = 0;
    for (int k = 378; k <= 394; ++k)
    {
        const uint32_t c = Plaid(394, k);
        blueStripe += c == 0x3C5ADC; yellow += c == 0xF0DC50; cloth2 += c == 0x141828;
    }
    CHECK(blueStripe == 4 && yellow == 1 && cloth2 == 12 && Plaid(394, 382) == 0xF0DC50);
    CHECK((Blurred(394, 386, 0, 1) == std::array<long, 3>{42, 51, 85}));
    // the table: the columns' group (394, 6) starts at (394, 384); the rows' group (0, 0), invocation 2: x -6 to 10
    CHECK(6 * 64 == 384 && 2 - 8 == -6 && 2 + 8 == 10);
    // the panels show texels 384 to 623 across and 384 to 591 down: none within 8 of the edge
    CHECK(384 + 240 - 1 == 623 && 384 + 208 - 1 == 591 && 384 - 8 > 0 && 623 + 8 < 1023);
    // run b01: 16 columns of 1024 covered, 17 reads each
    CHECK(Near(16.0 * 1024 * 17 / (1024.0 * 1024), 0.27, 0.005));
}

// Step 16: one invocation of the tiled blur
TRACE(step16)
{
    int k = 10;                                     // invocation 10 of a group
    CHECK(k == 10);
    int first = k, second = k + 64;                 // 10 and 74: the entries it fills, 74 being below 80
    CHECK(first == 10 && second == 74 && second < 80);
    int texelOfSecond = second - 8;                 // 66: entry 74 holds the texel 66 along the line from the group's first
    CHECK(texelOfSecond == 66);
    int own = k + 8;                                // 18: its own texel's entry; it averages entries 10 to 26
    CHECK(own == 18 && own - 8 == 10 && own + 8 == 26);
    double perTexel = 80.0 / 64.0;                  // 1.25 fetches a texel, in place of 17
    CHECK(perTexel == 1.25);
    uint32_t tileBytes = 80 * 16;                   // 1280: 80 vec4s of shared memory
    CHECK(tileBytes == 1280);
}

TRACE(byhand_step16)
{
    // the table: who fills what, and what each averages
    for (int k = 0; k < 64; ++k)
        CHECK((k + 64 < 80) == (k <= 15));
    CHECK(15 + 64 == 79 && 0 + 8 == 8 && 15 + 8 == 23 && 16 + 8 == 24 && 63 + 8 == 71 && 63 + 16 == 79);
    // entry 0 and entry 79
    CHECK(0 - 8 == -8 && 79 - 8 == 71 && 71 - 63 == 8);
    // runs b05 and b06: 72 fetches for 64 texels
    CHECK(Near(72.0 / 64, 1.12, 0.005));
    // run b02: every invocation fetching all 80
    CHECK(64 * 80 / 64 == 80);
    // the tile fits this GPU's 32768 bytes, and the minimum, 16384
    ComputeLimits limits{};
    limits.maxSharedMemorySize = 32768;
    CHECK(SharedMemoryFits(1280, limits));
    limits.maxSharedMemorySize = 16384;
    CHECK(SharedMemoryFits(1280, limits));
    // 1024 texels in groups of 64: no invocation is past the edge
    CHECK(1024 % 64 == 0);
}

// Step 17: one way
TRACE(step17)
{
    uint32_t way = 3;                                         // columns, tiled
    CHECK(way == 3);
    bool rows = way % 2 == 0;                                 // false: columns
    CHECK(!rows);
    bool straight = way < 2;                                  // false: tiled.comp's pipeline
    CHECK(!straight);
    DispatchSize groups = rows ? DispatchSize{16, 1024, 1} : DispatchSize{1024, 16, 1}; // 1024 x 16 x 1
    CHECK(groups.x == 1024 && groups.y == 16 && groups.z == 1);
    int32_t dirX = rows ? 1 : 0, dirY = rows ? 0 : 1;         // (0, 1)
    CHECK(dirX == 0 && dirY == 1);
    uint32_t counted = 1024 * 16 * 80;                        // 1310720: its counter, after its one counted run
    CHECK(counted == 1310720);
    double perTexel = counted / (1024.0 * 1024.0);            // 1.25
    CHECK(perTexel == 1.25);
}

TRACE(byhand_step17)
{
    CHECK(16 * 1024 * 64 * 17 == 17825792);
    CHECK(Near(6 * 17825792.0 / (1024 * 1024), 102.0, 1e-9) && Near(6 * 1310720.0 / (1024 * 1024), 7.5, 1e-9));
    CHECK(DispatchFor({1024, 1024, 1}, {64, 1, 1}).x == 16 && DispatchFor({1024, 1024, 1}, {64, 1, 1}).y == 1024);
}

// Step 18: the pixel of Step 15's texel
TRACE(step18)
{
    int px = 10, py = 18;                           // "Along the rows, a stripe down is spread over 17 texels"
    CHECK(px == 10 && py == 18);
    int way = px / 256 + 2 * (py / 256);            // 0: rows, straight; the squares are 256 a side
    CHECK(way == 0);
    int qx = px - 256 * (px / 256) - 8;             // 2: the place in the panel, 8 pixels in from the square
    CHECK(qx == 2);
    int qy = py - 256 * (py / 256) - 8;             // 10
    CHECK(qy == 10);
    int texelX = 384 + qx, texelY = 384 + qy;       // (386, 394) of layer 0: Step 15's texel
    CHECK(texelX == 386 && texelY == 394);
    float tiledBar = 240.0f * 1.25f / 17.0f;        // 17.6: a tiled way's reads bar, places 0 to 17
    CHECK(Near(tiledBar, 17.6, 0.05) && 17 < tiledBar && !(18 < tiledBar));
}

TRACE(byhand_step18)
{
    // (274, 294): way 3, place (10, 30), texel (394, 414), the columns tiled
    CHECK(274 / 256 + 2 * (294 / 256) == 3 && 274 - 256 - 8 == 10 && 294 - 256 - 8 == 30);
    CHECK((Blurred(394, 414, 0, 1) == std::array<long, 3>{62, 41, 87}));
    // (25, 481) and (26, 481): way 2's reads bar, places 17 and 18, at panel line 217
    CHECK(25 / 256 + 2 * (481 / 256) == 2 && 25 - 8 == 17 && 26 - 8 == 18 && 481 - 256 - 8 == 217);
    CHECK(217 >= 214 && 217 < 222);
    // the other panel checks of Step 6 and the spec
    CHECK((Blurred(400, 385, 1, 0) == std::array<long, 3>{60, 90, 220}));
    CHECK((Blurred(385, 400, 0, 1) == std::array<long, 3>{200, 60, 60}));
    CHECK((Blurred(414, 394, 1, 0) == std::array<long, 3>{29, 69, 78}));
    // way 0's reads bar: 240 pixels for 17; its last pixel (247, 225) is place 239
    CHECK(240.0 * 17 / 17 == 240 && 247 - 8 == 239 && 225 - 8 == 217);
}
