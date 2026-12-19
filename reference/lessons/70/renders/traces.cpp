// Lesson 70's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 70 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Colour, QueueFamily and
// FindSeparateComputeFamily, EventStep and CheckEventSteps), and work the shaders' arithmetic as the answer's shaders
// and the READMEs give it (sky.frag's sea, relay.comp's curve and tint, clouds.comp's lattice). What the apps do with
// each mistake is measured by renders/appvariants.py, not here: the byhand_ traces check the arithmetic of the By-hand
// answers that are worked, not run.
#include <Common/Colour.hpp>
#include <Devices/Queues.hpp>
#include <Sync/Events.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

using namespace FRG::Common;
using namespace FRG::Devices;
using namespace FRG::Sync;

static bool Near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }
static long Stored(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded

// =====================================================================================================================
// Step 7: the deep sea's colour
TRACE(step7)
{
    Colour deep = Colour::FromHex(0x0D1F40);        // deep: r 0.051, g 0.122, b 0.251: each byte over 255
    CHECK(Near(deep.r, 0.051f, 0.0005f) && Near(deep.g, 0.122f, 0.0005f) && Near(deep.b, 0.251f, 0.0005f));
    CHECK(Stored(deep.r) == 13 && Stored(deep.g) == 31 && Stored(deep.b) == 64);
    VkClearColorValue clear = deep.AsClearColor();  // clear.float32: 0.051, 0.122, 0.251, 1
    CHECK(clear.float32[0] == deep.r && clear.float32[1] == deep.g && clear.float32[2] == deep.b && clear.float32[3] == 1.0f);
}

// Step 8: the compute side's family, on the learner's GPU and here
TRACE(step8)
{
    std::vector<QueueFamily> rx9070 = {                  // your GPU's first two families, from your report
        {0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT | VK_QUEUE_SPARSE_BINDING_BIT, 8u, true},
        {1u, VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT | VK_QUEUE_SPARSE_BINDING_BIT, 8u, false}};
    std::optional<uint32_t> clouds = FindSeparateComputeFamily(rx9070, 0u);   // 1: the clouds' family there, the sky's 0
    CHECK(clouds.has_value() && *clouds == 1u);
    std::vector<QueueFamily> here = {{0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 1u, true}};
    std::optional<uint32_t> none = FindSeparateComputeFamily(here, 0u);     // std::nullopt: both sides on family 0
    CHECK(!none.has_value());
}

// Step 9: the noise's numbers
TRACE(step9)
{
    int cells = 4;                                    // octave 0: 4 lattice cells across the 256 texels, 64 each
    CHECK(cells == 4 && 256 / cells == 64);
    int right = ((4 % cells) + cells) % cells;        // 0: the point right of the last cell is point 0, so the image tiles
    CHECK(right == 0 && ((-1 % cells) + cells) % cells == 3);
    float most = 0.5f + 0.25f + 0.125f + 0.0625f + 0.03125f;   // 0.96875: five octaves, the densest a texel can be
    CHECK(most == 0.96875f);
    int finest = cells * 2 * 2 * 2 * 2;               // 64: octave 4's cells across, 4 texels each
    CHECK(finest == 64 && 256 / finest == 4);
    float time = 0.35f * 2;                           // 0.7: frame 2's place on the noise's third axis
    CHECK(Near(time, 0.7f, 1e-6f));
    uint32_t groups = 256 / 8;                        // 32: groups each way, of 8 x 8 invocations
    CHECK(groups == 32u && groups * 8u == 256u);
    uint64_t written = 2 * 2 + 1;                     // 5: frame 2's signal, 2k + 1
    CHECK(written == 5u);
}

// Step 10: one pixel of the sea, as sky.frag works it
TRACE(step10)
{
    float u = (60 + 0.5f) / 512;                     // 0.118: pixel (60, 480)'s middle, across the target
    CHECK(Near(u, 0.118f, 0.0005f));
    float v = (480 + 0.5f) / 512;                    // 0.938: below the horizon, 0.68, so the sea
    CHECK(Near(v, 0.938f, 0.0005f) && v > 0.68f);
    float g = (v - 0.68f) / (1 - 0.68f);             // 0.808: from the horizon, 0, to the bottom edge, 1
    CHECK(Near(g, 0.808f, 0.0005f));
    float s = std::sqrt(g);                          // 0.899: how far from the horizon's colour to the deep sea's
    CHECK(Near(s, 0.899f, 0.0005f));
    float r = 0.98f * 0.55f + (0.05f - 0.98f * 0.55f) * s;   // 0.0995: stored as 25
    CHECK(Near(r, 0.0995f, 0.00005f) && Stored(r) == 25);
    float gr = 0.74f * 0.55f + (0.12f - 0.74f * 0.55f) * s;  // 0.149: stored as 38
    CHECK(Near(gr, 0.149f, 0.0005f) && Stored(gr) == 38);
    float b = 0.52f * 0.55f + (0.25f - 0.52f * 0.55f) * s;   // 0.254: stored as 65
    CHECK(Near(b, 0.254f, 0.0005f) && Stored(b) == 65);
    float path = std::exp(-std::fabs(u - 0.72f) * 30) * (1 - g) * 0.5f;   // 0.0000000014: the sun's path is far right
    CHECK(path > 1.35e-9f && path < 1.45e-9f && Stored(r + path) == 25 && Stored(b + 0.5f * path) == 65);
}

// Step 11: the values the host waits for
TRACE(step11)
{
    uint64_t k = 1;                                  // frame 1
    uint64_t last = 2 * (k - 1) + 2;                 // 2: frame 0's sky has drawn, after its clouds
    CHECK(last == 2u && last > 2u * (k - 1) + 1u);
    k = 2;                                           // frame 2, the last of the spec's three
    last = 2 * (k - 1) + 2;                          // 4
    CHECK(last == 4u);
    uint64_t end = 2 * k + 2;                        // 6: what Cleanup logs after frame 2
    CHECK(end == 6u);
}

// Step 12: the night's colour
TRACE(step12)
{
    Colour night = Colour::FromHex(0x0B1026);        // night: r 0.043, g 0.063, b 0.149
    CHECK(Near(night.r, 0.043f, 0.0005f) && Near(night.g, 0.063f, 0.0005f) && Near(night.b, 0.149f, 0.0005f));
    VkClearColorValue clear = night.AsClearColor();  // clear.float32: 0.043, 0.063, 0.149, 1: stored as 11, 16, 38
    CHECK(clear.float32[3] == 1.0f && Stored(clear.float32[0]) == 11 && Stored(clear.float32[1]) == 16 && Stored(clear.float32[2]) == 38);
}

// Step 13: the baton's four parts
TRACE(step13)
{
    VkDeviceSize positions = 512 * 2 * sizeof(float);       // 4096: 512 vec2, the trail's at bytes 0 to 4095
    CHECK(positions == 4096u);
    VkDeviceSize colours = 512 * 4 * sizeof(float);         // 8192: 512 vec4
    CHECK(colours == 8192u);
    VkDeviceSize echoPositions = 0 + positions;             // 4096
    CHECK(echoPositions == 4096u);
    VkDeviceSize trailColours = echoPositions + positions;  // 8192
    CHECK(trailColours == 8192u);
    VkDeviceSize echoColours = trailColours + colours;      // 16384
    CHECK(echoColours == 16384u);
    VkDeviceSize baton = echoColours + colours;             // 24576: every part's offset a multiple of 256
    CHECK(baton == 24576u && echoPositions % 256u == 0u && trailColours % 256u == 0u && echoColours % 256u == 0u);
}

// Step 14: one point of lap 0's curve, the sizes and the dimmest tint
TRACE(step14)
{
    float size = 0.42f * (1 - 0.13f * 0);           // 0.42: lap 0's rosette, the outer ring
    CHECK(Near(size, 0.42f, 1e-6f));
    float a = 6.28318530718f * 0.5f;                // 3.14: point t = 0.5, half way round
    CHECK(Near(a, 3.14159f, 0.0001f));
    float qx = 0.75f * std::cos(a) + 0.25f * std::cos(7 * a);   // -1: both circles at their left
    CHECK(Near(qx, -1.0f, 0.0001f));
    CHECK(Near(0.75f * std::sin(a) + 0.25f * std::sin(7 * a), 0.0f, 0.0001f));   // qy 0: y is 0.5, 256 pixels
    float x = 0.5f + size * qx;                     // 0.08: 41 pixels from the left of 512, at y 256
    CHECK(Near(x, 0.08f, 0.0001f) && std::lround(x * 512) == 41);
    float inner = 0.42f * (1 - 0.13f * 5);          // 0.147: lap 5's rosette, the innermost ring
    CHECK(Near(inner, 0.147f, 0.0005f));
    float dimmest = 1 / 2.5f;                       // 0.4: the tint where a loop turns, |0.75 - 1.75| over 2.5
    CHECK(dimmest == 0.4f && std::fabs(0.75f - 1.75f) / 2.5f == dimmest && (0.75f + 1.75f) / 2.5f == 1.0f && dimmest > 0.25f);
}

// Step 14's By-hand answers: the tint at its dimmest on lap 5's colour, and lap 0's echo
TRACE(byhand_step14)
{
    CHECK(std::lround(242 * 0.4) == 97 && std::lround(138 * 0.4) == 55 && std::lround(192 * 0.4) == 77);
    CHECK(std::lround(255 * 0.35) == 89 && std::lround(107 * 0.35) == 37);
    CHECK(Near(242 * 0.4f, 96.8f, 0.001f) && Near(138 * 0.4f, 55.2f, 0.001f) && Near(192 * 0.4f, 76.8f, 0.001f));
    CHECK(Near(255 * 0.35f, 89.25f, 0.001f) && Near(107 * 0.35f, 37.45f, 0.001f));
}

// Step 14's curve over its 512 points, as relay.comp's Curve and TINT work it: a rosette of six loops (the speed has six
// minima a turn), the speed from size x 2 pi x 1 to size x 2 pi x 2.5, so a brightness from 0.4 to 1, above the
// shader's lower clamp of 0.25; and a line strip of 512 points has 511 segments
TRACE(byhand_step14_curve)
{
    const double tau = 6.28318530718, size = 0.42;
    const int points = 512;
    std::vector<double> qx(points), qy(points), speed(points);
    for (int i = 0; i < points; ++i)
    {
        double a = tau * i / (points - 1);
        qx[i] = 0.75 * std::cos(a) + 0.25 * std::cos(7 * a);
        qy[i] = 0.75 * std::sin(a) + 0.25 * std::sin(7 * a);
    }
    for (int i = 0; i < points; ++i)
    {
        int before = i > 0 ? i - 1 : 0, after = i < points - 1 ? i + 1 : points - 1;
        speed[i] = size * std::hypot(qx[after] - qx[before], qy[after] - qy[before]) * (points - 1) * 0.5;
    }
    double lo = 1e9, hi = 0;
    int loops = 0, segments = 0;
    for (int i = 1; i < points - 1; ++i)   // the ends have a one-sided difference: half the speed
    {
        lo = std::min(lo, speed[i]);
        hi = std::max(hi, speed[i]);
        if (speed[i] < speed[i - 1] && speed[i] <= speed[i + 1]) ++loops;
    }
    for (int i = 0; i + 1 < points; ++i) ++segments;
    CHECK(loops == 6);
    CHECK(std::fabs(lo / (tau * size) - std::fabs(0.75 - 1.75)) < 0.01 && std::fabs(hi / (tau * size) - 2.5) < 0.01);
    CHECK(std::fabs(lo / (2.5 * tau * size) - 0.4) < 0.01 && lo / (2.5 * tau * size) > 0.25 && std::fabs(hi / (2.5 * tau * size) - 1.0) < 0.01);
    CHECK(segments == 511);
}

// Step 15: the compute leg's event commands, checked as data
TRACE(step15)
{
    std::vector<EventStep> leg = {{EventCommand::Set, 0u, 0u}, {EventCommand::Wait, 0u, 0u},
                                  {EventCommand::Reset, 0u, 0u}};   // event 0, info 0: set, wait, reset
    std::vector<std::string> problems = CheckEventSteps(leg, true); // empty: ready to be submitted again
    CHECK(problems.empty());
    leg.pop_back();                                                 // set, wait: no reset
    problems = CheckEventSteps(leg, true);
        // 1: "event 0 is still set at the end: the next submission's wait finds it set, and waits for nothing"
    CHECK(problems.size() == 1u && problems[0] == "event 0 is still set at the end: the next submission's wait finds it set, and waits for nothing");
}

// Step 16: where a draw reads its vertices
TRACE(step16)
{
    VkDeviceSize trailVertex = 0 + 300 * 8;         // 2400: vertex 300's position, in the trail's part (0 to 4095)
    CHECK(trailVertex == 2400u && trailVertex < 4096u);
    VkDeviceSize echoVertex = 0 + 812 * 8;          // 6496: vertex 812, the echo's point 300, in the echo's (4096 to 8191)
    CHECK(echoVertex == 6496u && echoVertex >= 4096u && echoVertex < 8192u && 812 - 512 == 300);
    VkDeviceSize echoColour = 8192 + 812 * 16;      // 21184: its colour, in the echo's colours (16384 to 24575)
    CHECK(echoColour == 21184u && echoColour >= 16384u && echoColour < 24576u);
}

// Step 17: the timeline's values around one lap
TRACE(step17)
{
    uint64_t k = 1, lap = 0;                         // frame 1, lap 0
    uint64_t before = 12 * (k - 1) + 2 * 5 + 2;      // 12: Drawn of frame 0's last lap, what this compute leg waits for
    CHECK(before == 12u);
    uint64_t traced = 12 * k + 2 * lap + 1;          // 13: Traced, what this graphics leg waits for
    CHECK(traced == 13u);
    uint64_t drawn = 12 * k + 2 * lap + 2;           // 14: Drawn, what lap 1's compute leg waits for
    CHECK(drawn == 14u && drawn + 1u == 12u * k + 2u * 1u + 1u);
}

// Step 17's By-hand answer: frame 0, lap 0 waits for 0 (Relay.cpp's `before`), and nothing is signalled before that
// wait: the first signal is the same leg's Traced, 1. That the wait is met at a counter of 0 is the run's (reference-b
// and window.out pass), not this trace's.
TRACE(byhand_step17)
{
    uint64_t k = 0, lap = 0;
    uint64_t before = lap == 0 ? (k == 0 ? 0 : 12 * (k - 1) + 2 * 5 + 2) : 12 * k + 2 * (lap - 1) + 2;
    uint64_t firstSignal = 12 * k + 2 * lap + 1;
    CHECK(before == 0u && firstSignal == 1u);
}
