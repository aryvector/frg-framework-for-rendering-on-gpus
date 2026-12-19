// Lesson 75's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 75 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Colour, FrameRing,
// DispatchFor) and work the apps' arithmetic as the READMEs give it (the pool's rounding, the chain's walk, a disc's
// corner, the trails' times, the resolve, the soup's offsets, a strand's head, the order of the points). What the apps
// do with each mistake is measured by renders/appvariants.py, not here: the byhand_ traces check the arithmetic of the
// By-hand answers that are worked, not run.
#include <Common/Colour.hpp>
#include <Pipelines/Compute.hpp>
#include <Presentation/FrameRing.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

using namespace FRG::Common;
using namespace FRG::Pipelines;
using namespace FRG::Presentation;

static bool Near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }
static long Stored(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded

// The README's packing: 0xRRGGBB as the bytes red, green, blue, 255, red the lowest.
static uint32_t PackedAsTheReadmeSays(uint32_t rgb)
{
    return ((rgb >> 16) & 0xFFu) | (rgb & 0xFF00u) | ((rgb & 0xFFu) << 16) | 0xFF000000u;
}

// Byte k of a uint32_t as it lies in memory (byte 0 the lowest address).
static unsigned ByteOf(uint32_t v, int k)
{
    unsigned char b[4];
    std::memcpy(b, &v, 4);
    return b[k];
}

// Is a point inside the sun's disc as orrery.vert draws it: 48 triangles round (256, 256), corners 34 pixels out?
static bool SunCovers(double x, double y)
{
    const double tau = 6.283185307179586, dx = x - 256.0, dy = y - 256.0;
    const double angle = std::fmod(std::atan2(dy, dx) + tau, tau);
    const double t = std::floor(angle / (tau / 48.0));
    const double mid = (t + 0.5) * tau / 48.0;   // the triangle's rim edge is straight, nearest at its middle
    return dx * std::cos(mid) + dy * std::sin(mid) <= 34.0 * std::cos(tau / 96.0);
}

// =====================================================================================================================
// Step 1: one address, by numbers
TRACE(byhand_step1)
{
    CHECK(4096 + 2 * 16 == 4128);   // colour 2 of four vec4s from 4096
}

// Step 8: the sky's colour
TRACE(step8)
{
    Colour sky = Colour::FromHex(0x0A0E1F);        // sky: r 0.039, g 0.055, b 0.122: each byte over 255
    CHECK(Near(sky.r, 0.039f, 0.0005f) && Near(sky.g, 0.055f, 0.0005f) && Near(sky.b, 0.122f, 0.0005f));
    VkClearColorValue clear = sky.AsClearColor();  // clear.float32: 0.039, 0.055, 0.122, 1: stored as 10, 14, 31
    CHECK(clear.float32[3] == 1.0f && Stored(clear.float32[0]) == 10 && Stored(clear.float32[1]) == 14 &&
          Stored(clear.float32[2]) == 31);
}

// Step 9: the pool's start, three nodes' addresses, and the sun's colour as its node holds it
TRACE(step9)
{
    VkDeviceAddress first = 4100;                  // the buffer's address, say: 4 past a multiple of 16
    CHECK(first % 16 == 4);
    VkDeviceAddress pool = (first + 15) / 16 * 16; // 4112: the first multiple of 16 from first on
    CHECK(pool == 4112 && pool % 16 == 0 && pool >= first);
    VkDeviceSize at = pool - first;                // 12: the nodes are written 12 bytes into the buffer
    CHECK(at == 12);
    VkDeviceAddress sun = pool + 5 * 32;           // 4272: slot 5, the head
    CHECK(sun == 4272);
    VkDeviceAddress planet = pool + 2 * 32;        // 4176: slot 2, what the sun's next holds
    CHECK(planet == 4176);
    VkDeviceAddress moon = pool + 7 * 32;          // 4336: slot 7, what the planet's next holds
    CHECK(moon == 4336);
    uint32_t colour = 0xFF4AC9FF;                  // the sun's FFC94A as its node holds it: bytes FF C9 4A FF
    CHECK(colour == PackedAsTheReadmeSays(0xFFC94A));
    CHECK(ByteOf(colour, 0) == 0xFF && ByteOf(colour, 1) == 0xC9 && ByteOf(colour, 2) == 0x4A && ByteOf(colour, 3) == 0xFF);
}

// Step 9's table of a node's bytes, and its By-hand answers
TRACE(byhand_step9)
{
    struct Node { VkDeviceAddress next; float orbit, size, phase, speed; uint32_t colour, unused; };
    CHECK(offsetof(Node, next) == 0 && offsetof(Node, orbit) == 8 && offsetof(Node, size) == 12 &&
          offsetof(Node, phase) == 16 && offsetof(Node, speed) == 20 && offsetof(Node, colour) == 24 &&
          offsetof(Node, unused) == 28 && sizeof(Node) == 32);
    // a buffer at a multiple of 16 already: 0 bytes skipped
    CHECK((4096u + 15u) / 16u * 16u == 4096u);
    // the rounding skips at most 15 bytes, so 256 + 15 always hold the nodes
    for (uint64_t a = 4096; a < 4112; ++a)
        CHECK((a + 15) / 16 * 16 - a <= 15 && (a + 15) / 16 * 16 + 256 <= a + 271);
    // the chain's other two: the moon's next is slot 0, the moon's moon's next slot 3, the last's 0
    CHECK(4112 + 0 * 32 == 4112 && 4112 + 3 * 32 == 4208);
    // the planet's 4FA3FF packed
    CHECK(PackedAsTheReadmeSays(0x4FA3FF) == 0xFFFFA34Fu);
    // written as it is, 0x00FFC94A: the lowest byte, read as red, is 4A, blue's
    uint32_t asWritten = 0xFFC94A;
    unsigned char b[4];
    std::memcpy(b, &asWritten, 4);
    CHECK(b[0] == 0x4A && b[1] == 0xC9 && b[2] == 0xFF && b[3] == 0x00);
}

// Step 10: the walk to the planet at time 59, a corner of the sun's disc, and the hand-off
TRACE(step10)
{
    float angle = 0.4f + 0.011f * 59;              // 1.049: the planet's angle at time 59
    CHECK(Near(angle, 1.049f, 0.0005f));
    float x = 256 + 150 * std::cos(angle);         // 330.77: the sun's centre plus the planet's orbit
    CHECK(Near(x, 330.77f, 0.005f));
    float y = 256 + 150 * std::sin(angle);         // 386.04
    CHECK(Near(y, 386.04f, 0.005f));
    uint32_t v = 7;                                // a vertex of the sun's disc
    uint32_t triangle = v / 3;                     // 2
    CHECK(triangle == 2);
    uint32_t corner = v % 3;                       // 1: on the rim, at the angle 2 pi x 2 / 48, 15 degrees
    CHECK(corner == 1 && Near(6.2831853f * (triangle + corner - 1) / 48, 0.2618f, 0.0001f));
    uint64_t node = 4272;                          // the sun's node, as a number
    uint32_t low = uint32_t(node);                 // 4272: what unpackUint2x32 puts in .x
    CHECK(low == 4272);
    uint32_t high = uint32_t(node >> 32);          // 0: and in .y; packUint2x32 joins the two again
    CHECK(high == 0 && ((uint64_t(high) << 32) | low) == node);
}

// Step 10's By-hand answers: the other bodies at time 59 (the README's chain, walked), a corner, an address's halves
TRACE(byhand_step10)
{
    float cx = 330.76572f, cy = 386.0388f;   // the planet, from the trace
    float a = 2.0f - 0.047f * 59;            // the moon
    cx += 58 * std::cos(a); cy += 58 * std::sin(a);
    CHECK(Near(cx, 372.28f, 0.005f) && Near(cy, 345.54f, 0.005f));
    a = 4.0f + 0.13f * 59;                   // the moon's moon
    cx += 24 * std::cos(a); cy += 24 * std::sin(a);
    CHECK(Near(cx, 387.27f, 0.005f) && Near(cy, 326.79f, 0.005f));
    a = 1.0f - 0.29f * 59;                   // the last
    cx += 11 * std::cos(a); cy += 11 * std::sin(a);
    CHECK(Near(cx, 377.15f, 0.005f) && Near(cy, 331.10f, 0.005f));
    // vertex 7 of the sun: (288.84, 264.80), in clip space (0.128, 0.034)
    float px = 256 + 34 * std::cos(6.2831853f * 2 / 48), py = 256 + 34 * std::sin(6.2831853f * 2 / 48);
    CHECK(Near(px, 288.84f, 0.005f) && Near(py, 264.80f, 0.005f));
    CHECK(Near(px / 512 * 2 - 1, 0.128f, 0.0005f) && Near(py / 512 * 2 - 1, 0.034f, 0.0005f));
    // vertex 0: triangle 0, corner 0, the centre
    CHECK(0u / 3u == 0u && 0u % 3u == 0u);
    // an address of 2^32 + 4272: halves 4272 and 1
    uint64_t big = (uint64_t(1) << 32) + 4272;
    CHECK(uint32_t(big) == 4272 && uint32_t(big >> 32) == 1);
}

// Step 11: what one draw of the bodies asks for
TRACE(step11)
{
    uint32_t vertices = 3 * 48;                    // 144: a disc of 48 triangles, 3 corners each
    CHECK(vertices == 144);
    uint32_t bodies = 5;                           // 5 instances: instance k is the k-th body of the chain
    CHECK(bodies == 5);
    uint32_t pushed = 8 + 8 + 4 + 4;               // 24: the head, the size, the time, the trail
    CHECK(pushed == 24);
}

// Step 11's By-hand answer: the planet at time 0, where run a11 leaves it
TRACE(byhand_step11)
{
    float x = 256 + 150 * std::cos(0.4f), y = 256 + 150 * std::sin(0.4f);
    CHECK(Near(x, 394.2f, 0.05f) && Near(y, 314.4f, 0.05f));
}

// Step 12: vertex 100 of the planet's trail, at frame 59
TRACE(step12)
{
    float time = 59 - 100.0f;                      // -41: vertex 100 of a trail, at frame 59
    CHECK(time == -41.0f);
    float angle = 0.4f + 0.011f * time;            // -0.051: the planet's angle then
    CHECK(Near(angle, -0.051f, 0.0005f));
    float x = 256 + 150 * std::cos(angle);         // 405.80: where the planet was 100 frames before
    CHECK(Near(x, 405.80f, 0.005f));
    float y = 256 + 150 * std::sin(angle);         // 248.35
    CHECK(Near(y, 248.35f, 0.005f));
    float fade = 100 / 720.0f;                     // 0.139: of the way from the planet's colour to the sky's
    CHECK(Near(fade, 0.139f, 0.0005f));
}

// Step 12's By-hand answers: the first and last vertex of a trail
TRACE(byhand_step12)
{
    CHECK(0 / 720.0f == 0.0f);                     // vertex 0: the body's own place now, its own colour
    CHECK(Near(719 / 720.0f, 0.9986f, 0.0001f));   // vertex 719: almost the sky
    CHECK(59 - 719 == -660);
}

// Step 13: pixel (222, 250) on the sun's rim, resolved
TRACE(step13)
{
    float r = (2 * 255 + 2 * 10) / 4.0f;           // 132.5: two of the pixel's samples in the sun, two in the sky
    CHECK(r == 132.5f);
    CHECK(!SunCovers(222.375, 250.125) && SunCovers(222.875, 250.375) && !SunCovers(222.125, 250.625) &&
          SunCovers(222.625, 250.875));
    float g = (2 * 201 + 2 * 14) / 4.0f;           // 107.5
    CHECK(g == 107.5f);
    float b = (2 * 74 + 2 * 31) / 4.0f;            // 52.5: the average; the spec reads (132, 108, 53)
    CHECK(b == 52.5f);
}

// Step 13's By-hand answer: at one sample, the pixel's middle decides
TRACE(byhand_step13)
{
    CHECK(!SunCovers(222.5, 250.5));               // the middle is outside: the sky, (10, 14, 31)
}

// Step 14: the bowl's colour
TRACE(step14)
{
    Colour bowl = Colour::FromHex(0x10242A);       // bowl: r 0.063, g 0.141, b 0.165: stored as 16, 36, 42
    CHECK(Near(bowl.r, 0.063f, 0.0005f) && Near(bowl.g, 0.141f, 0.0005f) && Near(bowl.b, 0.165f, 0.0005f));
    CHECK(Stored(bowl.r) == 16 && Stored(bowl.g) == 36 && Stored(bowl.b) == 42);
}

// Step 15: the soup's three arrays, its three addresses, and one particle's colour
TRACE(step15)
{
    VkDeviceSize positionBytes = 4096 * 8;         // 32768: 4096 vec2s of 8 bytes
    CHECK(positionBytes == 32768);
    VkDeviceSize colourOffset = 2 * positionBytes; // 65536: after positions 0 and positions 1
    CHECK(colourOffset == 65536);
    VkDeviceSize soupBytes = colourOffset + 4096 * 16;   // 131072: and 4096 vec4s of 16 bytes
    CHECK(soupBytes == 131072);
    VkDeviceAddress first = 4100;                  // the buffer's address, say
    VkDeviceAddress base = (first + 15) / 16 * 16; // 4112: the soup's address, and positions 0's
    CHECK(base == 4112);
    VkDeviceAddress positions1 = base + positionBytes;   // 36880
    CHECK(positions1 == 36880 && positions1 % 16 == 0);
    VkDeviceAddress colours = base + colourOffset; // 69648
    CHECK(colours == 69648 && colours % 16 == 0);
    Colour yellow = Colour::FromHex(0xF9F871);     // strand 2's colour: particle 148 is 64 x 2 + 20
    CHECK(148 / 64 == 2 && 148 % 64 == 20 && 2 % 8 == 2);
    float dim = 1 - 0.75f * 20 / 63;               // 0.762: particle 20 of its strand
    CHECK(Near(dim, 0.762f, 0.0005f));
    float r = yellow.r * dim;                      // 0.744: stored as 190
    CHECK(Near(r, 0.744f, 0.0005f) && Stored(r) == 190);
}

// Step 15's By-hand answers: particle 148's green and blue; a colour read 16 bytes apart when written 12 apart
TRACE(byhand_step15)
{
    Colour yellow = Colour::FromHex(0xF9F871);
    float dim = 1 - 0.75f * 20 / 63;
    CHECK(Stored(yellow.g * dim) == 189 && Stored(yellow.b * dim) == 86);
    // written 3 floats a colour, read 4: colour 1 is read from floats 4 to 6, colour 1's green, blue and colour 2's red
    // float k of the 12-byte writes is colour k / 3's component k % 3 (0 red, 1 green, 2 blue)
    CHECK(4 / 3 == 1 && 4 % 3 == 1 && 5 / 3 == 1 && 5 % 3 == 2 && 6 / 3 == 2 && 6 % 3 == 0 && 7 / 3 == 2 && 7 % 3 == 1);
    // a head's colour: dim 1
    CHECK(1 - 0.75f * 0 / 63 == 1.0f);
}

// Step 16: the ring at frame 149, the groups, and strand 16's head at time 150
TRACE(step16)
{
    FrameRing ring{2};                             // positions 0 and positions 1
    uint32_t read = ring.SlotFor(149);             // 1: frame 149 reads positions 1, which frame 148 wrote
    CHECK(read == 1);
    uint32_t written = ring.SlotFor(149 + 1);      // 0: and writes positions 0, the positions of time 150
    CHECK(written == 0);
    DispatchSize groups = DispatchFor({4096, 1, 1}, {64, 1, 1});   // 64, 1, 1: one invocation a particle
    CHECK(groups.x == 64 && groups.y == 1 && groups.z == 1);
    float a = 6.2831853f * 16 / 64;                // 1.571: strand 16's a
    CHECK(Near(a, 1.571f, 0.0005f));
    float x = 256 + 170 * std::cos(a + 0.021f * 150) + 50 * std::cos(3 * a - 0.053f * 150);   // 207.66
    CHECK(Near(x, 207.66f, 0.005f));
    float y = 256 + 170 * std::sin(a + 0.021f * 150) + 50 * std::sin(3 * a - 0.053f * 150);   // 90.80
    CHECK(Near(y, 90.80f, 0.005f));
}

// Step 16's By-hand answers: frame 0, strand 16's head at time 0 and at 149, one follower's step
TRACE(byhand_step16)
{
    FrameRing ring{2};
    CHECK(ring.SlotFor(0) == 0 && ring.SlotFor(1) == 1);   // frame 0 reads positions 0 and writes positions 1
    float a = 6.2831853f * 16 / 64;
    CHECK(Near(256 + 170 * std::cos(a) + 50 * std::cos(3 * a), 256.0f, 0.001f) &&
          Near(256 + 170 * std::sin(a) + 50 * std::sin(3 * a), 376.0f, 0.001f));
    CHECK(Near(256 + 170 * std::cos(a + 0.021f * 149) + 50 * std::cos(3 * a - 0.053f * 149), 203.91f, 0.005f) &&
          Near(256 + 170 * std::sin(a + 0.021f * 149) + 50 * std::sin(3 * a - 0.053f * 149), 88.16f, 0.005f));
    // mix(p, q, 0.5) of p = (100, 50) and q = (110, 54): half way, (105, 52)
    CHECK(100 + (110 - 100) * 0.5f == 105.0f && 50 + (54 - 50) * 0.5f == 52.0f);
}

// Step 17: which particle a vertex draws, and a point's corner
TRACE(step17)
{
    uint32_t v = 0;                                // the first vertex drawn
    uint32_t j = 63 - v / 64;                      // 63: the last particle of a strand
    CHECK(j == 63);
    uint32_t i = (v % 64) * 64 + j;                // 63: strand 0's last
    CHECK(i == 63);
    v = 4095;                                      // the last vertex drawn
    j = 63 - v / 64;                               // 0: a head
    CHECK(j == 0);
    i = (v % 64) * 64 + j;                         // 4032: strand 63's head
    CHECK(i == 4032);
    float corner = std::hypot(0.05f - 0.5f, 0.05f - 0.5f);   // 0.636: gl_PointCoord (0.05, 0.05), a corner: discarded
    CHECK(Near(corner, 0.636f, 0.0005f) && corner > 0.5f);
}

// Step 17's By-hand answers: vertex 64, the 64 heads are the last 64 vertices, strand 45's head
TRACE(byhand_step17)
{
    CHECK(63 - 64u / 64u == 62u && (64u % 64u) * 64u + 62u == 62u);   // vertex 64: strand 0's particle 62
    for (uint32_t v = 4032; v < 4096; ++v)
        CHECK(63 - v / 64 == 0);
    CHECK(63 - 4031u / 64u == 1u);
    float a = 6.2831853f * 45 / 64;
    CHECK(Near(256 + 170 * std::cos(a + 0.021f * 150) + 50 * std::cos(3 * a - 0.053f * 150), 331.85f, 0.005f) &&
          Near(256 + 170 * std::sin(a + 0.021f * 150) + 50 * std::sin(3 * a - 0.053f * 150), 377.58f, 0.005f));
    // (328, 377)'s middle, (328.5, 377.5), is 3.35 pixels from that head: inside 9 across, outside 4 across
    float d = std::hypot(328.5f - 331.8471f, 377.5f - 377.57553f);
    CHECK(Near(d, 3.35f, 0.005f) && d < 4.5f && d > 2.0f);
    // run b12: (203, 86)'s middle against strand 16's head at time 150, (207.66, 90.80): inside the square of a point 9
    // across (the pixel is covered without discard), outside its disc (discard would leave it out)
    float a16 = 6.2831853f * 16 / 64;
    float hx = 256 + 170 * std::cos(a16 + 0.021f * 150) + 50 * std::cos(3 * a16 - 0.053f * 150);
    float hy = 256 + 170 * std::sin(a16 + 0.021f * 150) + 50 * std::sin(3 * a16 - 0.053f * 150);
    float dx = 203.5f - hx, dy = 86.5f - hy;
    CHECK(std::fabs(dx) <= 4.5f && std::fabs(dy) <= 4.5f && std::hypot(dx, dy) > 4.5f);
}
