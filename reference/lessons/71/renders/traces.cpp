// Lesson 71's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 71 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Colour, SubgroupOps) and work
// the shaders' arithmetic as the answer's shaders and the READMEs give it (meter.comp's tile and tree, expose.comp's
// exposure, curve and inset, detector.comp's stamp, count and sum, rings.comp's lantern). What the apps do with each
// mistake is measured by renders/appvariants.py and renders/repeat.py, not here: the byhand_ traces check the
// arithmetic of the By-hand answers and Part 1's sums.
#include <Common/Colour.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

using namespace FRG::Common;
using namespace FRG::Devices;

static bool Near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }
static long Stored(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded
static float Encode(float l)   // expose.comp's sRGB curve, one channel
{
    return l <= 0.0031308f ? l * 12.92f : 1.055f * std::pow(l, 1.0f / 2.4f) - 0.055f;
}
static float Half(float f)   // f stored as a half float (R16G16B16A16_SFLOAT): 10 bits of mantissa, rounded
{
    int e = 0;
    const float m = std::frexp(f, &e);
    return std::ldexp(std::round(m * 2048.0f) / 2048.0f, e);
}

// =====================================================================================================================
// Part 1: the sums the measurements' counts are
TRACE(byhand_part1)
{
    CHECK(7 * 200 == 1400);                 // Step 2: 7 lanes a group, once a trial, 200 trials
    CHECK(56 * 200 == 11200);               // Step 4: the offset-8 race, 56 lanes once a trial
    CHECK(11200 / 1400 == 8);               // the plain count kept one in 8
    CHECK(200 - 1 == 199);                  // Step 4: every trial but the last
    CHECK(64 * 200 == 12800);               // Step 6: the control, every lane's every read
    CHECK(8 * 200 == 1600);                 // Step 6: one subgroup of 8 lanes' worth
    CHECK(15 * 200 == 3000);                // Step 21: subgroups of 4, 15 lanes once a trial
}

// Step 8: the night's colour
TRACE(step8)
{
    Colour night = Colour::FromHex(0x1B2033);        // night: r 0.106, g 0.125, b 0.200: each byte over 255
    CHECK(Near(night.r, 0.106f, 0.0005f) && Near(night.g, 0.125f, 0.0005f) && Near(night.b, 0.200f, 0.0005f));
    CHECK(Stored(night.r) == 27 && Stored(night.g) == 32 && Stored(night.b) == 51);
    VkClearColorValue clear = night.AsClearColor();  // clear.float32: 0.106, 0.125, 0.200, 1
    CHECK(clear.float32[0] == night.r && clear.float32[1] == night.g && clear.float32[2] == night.b && clear.float32[3] == 1.0f);
}

// Step 9: the sizes of the images and buffers
TRACE(step9)
{
    uint32_t tiles = (512 / 32) * (512 / 32);        // 256: one sum a tile of 32 x 32 pixels
    CHECK(tiles == 256u);
    size_t tileBytes = tiles * sizeof(float);        // 1024: the tiles' buffer
    CHECK(tileBytes == 1024u);
    float sun = 40.0f;                               // the sun's light, as the scene writes it
    float inHdr = Half(sun);                         // 40: a half float keeps it
    CHECK(inHdr == 40.0f && Half(0.01f) > 0.0099f && Half(0.01f) < 0.0101f);
    float inUnorm = std::min(sun, 1.0f);             // 1: what an R8G8B8A8_UNORM image would keep
    CHECK(inUnorm == 1.0f);
}

// Step 10: one invocation of level 0, and the tree
TRACE(step10)
{
    uint32_t group = 17, lane = 18;                  // level 0: tile 17, invocation 18
    int cornerX = 32 * (group % 16), cornerY = 32 * (group / 16);   // 32, 32: tile 17's top-left pixel
    CHECK(cornerX == 32 && cornerY == 32);
    int x = cornerX + 2 * (lane % 16), y = cornerY + 2 * (lane / 16);   // 36, 34: the first of its 2 x 2 pixels
    CHECK(x == 36 && y == 34);
    float grey = 0.2126f * 0.5f + 0.7152f * 0.5f + 0.0722f * 0.5f;   // 0.5: a grey pixel of 0.5, weighed by the eye
    CHECK(Near(grey, 0.5f, 1e-6f));
    float value = std::log(0.0001f + grey);          // -0.693: what that pixel adds to the tile's sum
    CHECK(Near(value, -0.693f, 0.0005f));
    float part[256];
    for (float& p : part) p = 1.0f;                  // every entry 1
    for (uint32_t stride = 128; stride > 0; stride /= 2)   // 8 rounds: 128, 64, 32, 16, 8, 4, 2, 1
        for (uint32_t i = 0; i < stride; ++i) part[i] += part[i + stride];
    float sum = part[0];                             // 256: entry 0 holds the sum of all 256
    CHECK(sum == 256.0f);
}

// Step 10, By hand: the stride from 64, and the define misspelt
TRACE(byhand_step10)
{
    float part[256];
    for (float& p : part) p = 1.0f;
    for (uint32_t stride = 64; stride > 0; stride /= 2)
        for (uint32_t i = 0; i < stride; ++i) part[i] += part[i + stride];
    CHECK(part[0] == 128.0f);                        // from 64: entries 128 to 255 never added, half the sum
    int rounds = 0;
    for (uint32_t stride = 128; stride > 0; stride /= 2) ++rounds;
    CHECK(rounds == 8);
    CHECK(std::string("DROP_TREE_BARRIERS") != std::string("DROP_TREE_BARRIER"));
    CHECK(262144 / 256 == 1024);   // a23: level 1 over the 256 tiles, not the 262144 pixels: the mean 1024 times too far below 0
    CHECK(Near(1000 * 0.01f, 10.0f, 1e-4f) && 40.0f > 1000 * 0.01f);   // a plain mean: the sun outweighs 1000 pixels of 0.01
}

// Step 11, By hand: the light 0.001 at exposure 1
TRACE(byhand_step11)
{
    const float shown = 1.0f - std::exp(-0.001f);
    CHECK(Near(shown, 0.0010f, 0.00005f) && shown <= 0.0031308f);
    CHECK(Near(Encode(shown), 0.0129f, 0.00005f) && Stored(Encode(shown)) == 3);
    CHECK(Stored(Encode(1.0f - std::exp(-1.0f))) < 255 && Stored(Encode(1.0f - std::exp(-40.0f))) == 255);
}

// Step 11: one pixel exposed at 1
TRACE(step11)
{
    float light = 0.05f;                             // a pixel of the dusk sky, in light
    float shown = 1.0f - std::exp(-1.0f * light);    // 0.0488: exposure 1, squeezed below 1
    CHECK(Near(shown, 0.0488f, 0.00005f));
    float encoded = Encode(shown);                   // 0.245: the sRGB curve
    CHECK(Near(encoded, 0.245f, 0.0005f));
    long stored = Stored(encoded);                   // 62: the byte the picture keeps
    CHECK(stored == 62);
    float sun = 1.0f - std::exp(-1.0f * 40.0f);      // 1: the sun comes out white
    CHECK(sun == 1.0f && Stored(Encode(sun)) == 255);
}

// Step 12: the dispatches of the scene and the exposure
TRACE(step12)
{
    uint32_t groups = 512 / 16;                      // 32: groups each way, of 16 x 16 invocations
    CHECK(groups == 32u);
    uint32_t invocations = groups * groups * 16 * 16;   // 262144: one a pixel of 512 x 512
    CHECK(invocations == 512u * 512u);
}

// Step 13: the exposure from the mean, and one square of the inset
TRACE(step13)
{
    float logMean = -2.4737f;                        // the meter's mean of log luminance for App A's scene
    float exposure = 0.18f / std::exp(logMean);      // 2.136: the geometric mean, 0.0843, brought to 0.18
    CHECK(Near(exposure, 2.136f, 0.0005f) && Near(std::exp(logMean), 0.0843f, 0.00005f));
    int qx = 451 - 400, qy = 439 - 400;              // 51, 39: pixel (451, 439) inside the inset
    CHECK(qx == 51 && qy == 39);
    int tx = qx / 6, ty = qy / 6;                    // 8, 6: its square, one tile
    CHECK(tx == 8 && ty == 6);
    int entry = ty * 16 + tx;                        // 104: the entry of the tiles it shows
    CHECK(entry == 104);
}

// Step 13, By hand: the frame of the inset, and 255 groups
TRACE(byhand_step13)
{
    int qx = 398 - 400;                              // pixel (398, 398): in the frame, 2 outside the squares
    CHECK(qx >= -2 && qx < 0);
    CHECK(16 * 6 == 96 && 96 + 2 == 98);             // the squares 0 to 95, the frame to 97
    CHECK(255 / 16 == 15 && 255 % 16 == 15);         // tile 255 is square (15, 15): the last group of 256
}

// Step 14: the subgroup operations asked
TRACE(step14)
{
    uint32_t supported = 0x6FF;                      // lavapipe's supportedOperations: basic, arithmetic and eight more
    CHECK(std::popcount(supported) == 10);
    SubgroupOps ops = SubgroupOps::FromMask(supported);
    bool enough = ops.Contains(SubgroupOp::Basic | SubgroupOp::Arithmetic);   // true: Setup goes on
    CHECK(enough);
    SubgroupOps basic = SubgroupOps::FromMask(VK_SUBGROUP_FEATURE_BASIC_BIT);   // a GPU with basic only
    bool refused = !basic.Contains(SubgroupOp::Basic | SubgroupOp::Arithmetic);  // true: Setup stops, NotSupported
    CHECK(refused);
}

// Step 15: what one lane publishes and reads
TRACE(step15)
{
    uint32_t lane = 7, trial = 5;                    // a lane of ring 0, a subject ring
    uint32_t published = lane + trial + 0;           // 12: lane 7's cell in trial 5
    CHECK(published == 12u);
    uint32_t other = (lane + 1) % 64;                // 8: its neighbour
    uint32_t right = other + trial;                  // 13: lane 8's value for trial 5
    CHECK(other == 8u && right == 13u);
    uint32_t early = other + (trial - 1);            // 12: lane 8's cell still from trial 4: a wrong read
    CHECK(early != right);
    uint32_t control = other + trial + 1000;         // 1013: what the control's lane 8 publishes: wrong on any GPU
    CHECK(control != right);
    uint32_t last = (63 + 1) % 64;                   // 0: lane 63's neighbour is lane 0
    CHECK(last == 0u);
}

// Step 16: the record, as both sides lay it out
TRACE(step16)
{
    struct Record { uint32_t wrong[4 * 64]; uint32_t subgroup[4 * 64]; uint32_t total[4]; };
    size_t bytes = sizeof(Record);                   // 2064: 516 uints, 4 bytes each
    CHECK(bytes == 2064u);
    size_t totalAt = offsetof(Record, total);        // 2048: where the shader's total[0] is, in std430 too
    CHECK(totalAt == 2048u);
}

// Step 17: the count, as subgroups of 8 add it
TRACE(step17)
{
    uint32_t wrong[64] = {};                         // ring 0's counts with the subject's race
    for (uint32_t l = 7; l < 56; l += 8) wrong[l] = 200;   // lanes 7, 15, ..., 55: 200 each
    CHECK(wrong[7] == 200u && wrong[55] == 200u && wrong[63] == 0u && wrong[8] == 0u);
    uint32_t total = 0;
    for (uint32_t sg = 0; sg < 8; ++sg)              // 8 subgroups of 8 lanes on the course's GPU
    {
        uint32_t sum = 0;
        for (uint32_t l = 0; l < 8; ++l) sum += wrong[sg * 8 + l];   // subgroupAdd: 200, but 0 in subgroup 7
        CHECK(sum == (sg < 7 ? 200u : 0u));
        total += sum;                                // one add a subgroup, by the lane subgroupElect chose
    }
    CHECK(total == 1400u);
    // total: 1400
}

// Step 17, By hand: the control, the count read after the first subgroup only, and every lane adding
TRACE(byhand_step17)
{
    uint32_t sum = 8 * 200;                          // the control: each subgroup of 8 lanes adds 1600
    CHECK(sum == 1600u && 8 * sum == 12800u);
    CHECK(8 * 1600u == 12800u);                      // every lane adding its subgroup's sum: 8 times too much
}

// Step 18: one pixel, and the lantern it is
TRACE(step18)
{
    int px = 186, py = 64;                           // a pixel of the picture
    uint32_t group = (py / 256) * 2 + px / 256;      // 0: the top-left square, ring 0
    CHECK(group == 0u);
    float dx = px % 256 + 0.5f - 128, dy = py % 256 + 0.5f - 128;   // 58.5, -63.5: from the ring's centre, y down
    CHECK(dx == 58.5f && dy == -63.5f);
    float r = std::sqrt(dx * dx + dy * dy);          // 86.3: between 64 and 110, a lantern
    CHECK(Near(r, 86.3f, 0.05f) && r >= 64 && r < 110);
    float turn = std::fmod(std::atan2(dx, -dy) / (2 * 3.14159265f) + 1, 1.0f);   // 0.1185: of a turn from straight up
    CHECK(Near(turn, 0.1185f, 0.00005f));
    uint32_t lane = std::min(uint32_t(turn * 64), 63u);   // 7: ring 0's lane 7
    CHECK(lane == 7u && (turn * 64 - 7) > 0.08f);
    Colour green = Colour::FromHex(0x3CC88C);        // 60, 200, 140 stored: lane 7 read nothing wrong
    CHECK(Stored(green.r) == 60 && Stored(green.g) == 200 && Stored(green.b) == 140);
}

// Step 18, By hand: the control's lantern and the ring's middle
TRACE(byhand_step18)
{
    int px = 388, py = 471;                          // the control's lane 31
    CHECK((py / 256) * 2 + px / 256 == 3);
    const float dx = px % 256 + 0.5f - 128, dy = py % 256 + 0.5f - 128;
    const float turn = std::fmod(std::atan2(dx, -dy) / (2 * 3.14159265f) + 1, 1.0f);
    CHECK(std::min(uint32_t(turn * 64), 63u) == 31u);
    const float r = std::sqrt(dx * dx + dy * dy);
    CHECK(r >= 64 && r < 110);
    const float mx = 384 % 256 + 0.5f - 128, my = 384 % 256 + 0.5f - 128;   // (384, 384): the control's middle
    CHECK(std::sqrt(mx * mx + my * my) < 44);
    Colour gold = Colour::FromHex(0xF2C14E);
    CHECK(Stored(gold.r) == 242 && Stored(gold.g) == 193 && Stored(gold.b) == 78);
}

// Step 20: which counts the report names lane by lane
TRACE(step20)
{
    uint32_t readers = 7;                            // ring 0 with the subject's race: lanes 7, 15, ..., 55
    bool named = readers > 0 && readers <= 16;       // true: the line ends with the 7 lanes' numbers
    CHECK(named);
    uint32_t control = 64;                           // the control: every lane read wrong
    bool namedToo = control > 0 && control <= 16;    // false: 64 lanes are counted, not named
    CHECK(!namedToo);
}
