// Lesson 64's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 64 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine, and include the answer's
// Sparks.hpp (for Spark and Step) by its place in the bundle. The shaders' arithmetic is traced on the CPU: Hash is
// sparks.comp's lowbias32 in C++, std::popcount of a mask is a ballot's bit count, std::atomic's fetch_add is
// atomicAdd, and std::stable_partition by one bit is one pass of bars.comp. Fountain() below moves the sparks of App A
// frame after frame by the README's rules, as renders/model64a.py does with numpy; Pass() below is bars.comp's pass,
// ballots and all, at a chosen subgroup size. What each app does when one of its own lines is wrong is measured by
// renders/appvariants.py, not here: the byhand_ traces check the arithmetic of those By-hand answers.
// Lavapipe() asks this machine's only Vulkan device, lavapipe.
#include <Common/Colour.hpp>
#include <Common/CpuRandom.hpp>
#include <Devices/DeviceFeatureSet.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Pipelines/Compute.hpp>
#include <Presentation/FrameRing.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include "reference/lessons/64/answer/a/Source/Sparks.hpp"

#include <algorithm>
#include <atomic>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <string>
#include <vector>

using namespace FRG::Common;
using namespace FRG::Devices;
using namespace FRG::Pipelines;
using namespace FRG::Presentation;
using Apps::Sparks;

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

// sparks.comp's Hash: lowbias32. uint32_t wraps at 2^32 as GLSL's uint does.
static uint32_t Hash(uint32_t x)
{
    x ^= x >> 16u; x *= 0x7feb352du;
    x ^= x >> 15u; x *= 0x846ca68bu;
    x ^= x >> 16u;
    return x;
}

// ---- App A's sparks on the CPU, by the README's rules (sparks.comp's Spawn and step): which live after each frame.
struct Cpu { int32_t px, py, vx, vy; uint32_t age, life, number; };
static Cpu Spawn(uint32_t number, uint32_t seed)
{
    const uint32_t h = Hash(number ^ (seed * 0x9e3779b9u));
    return {256 * 16, 448 * 16, int32_t(h % 81u) - 40, -144 - int32_t((h >> 8u) % 56u), 0u, 64u + (h >> 16u) % 48u, number};
}
static bool Move(Cpu& s)   // one frame of an old spark; true while it lives
{
    s.age += 1u; s.vy += 4; s.px += s.vx; s.py += s.vy;
    return s.age < s.life && s.py < 480 * 16;
}
struct Run { std::vector<Cpu> list; size_t most = 0; int mostAfter = -1; std::vector<size_t> counts; };
static Run Fountain(uint32_t frames, uint32_t seed, bool keepDead = false)
{
    Run r;
    for (uint32_t f = 0; f < frames; ++f)
    {
        std::vector<Cpu> next;
        for (Cpu s : r.list)
            if (Move(s) || keepDead) next.push_back(s);
        for (uint32_t k = 0; k < 32u; ++k) next.push_back(Spawn(f * 32u + k, seed));
        if (next.size() > 4096u) next.resize(4096u);
        r.list = next;
        r.counts.push_back(r.list.size());
        if (r.list.size() > r.most) { r.most = r.list.size(); r.mostAfter = int(f); }
    }
    return r;
}

// ---- bars.comp's pass on the CPU, at a subgroup size: a ballot of "bit b is 0" in each subgroup, its exclusive and
// whole bit counts, each subgroup's count summed over the subgroups before. Returns the new order of (key, from).
struct Bar { uint32_t key, from; };
static std::vector<Bar> Pass(const std::vector<Bar>& in, uint32_t b, uint32_t size)
{
    const uint32_t n = uint32_t(in.size()), groups = n / size;
    std::vector<uint64_t> masks(groups, 0u);
    for (uint32_t p = 0; p < n; ++p)
        if (((in[p].key >> b) & 1u) == 0u) masks[p / size] |= uint64_t(1) << (p % size);
    std::vector<uint32_t> zeros(groups);
    for (uint32_t g = 0; g < groups; ++g) zeros[g] = uint32_t(std::popcount(masks[g]));
    const uint32_t all = std::accumulate(zeros.begin(), zeros.end(), 0u);
    std::vector<Bar> out(n);
    for (uint32_t p = 0; p < n; ++p)
    {
        const uint32_t g = p / size, i = p % size;
        uint32_t before = uint32_t(std::popcount(masks[g] & ((uint64_t(1) << i) - 1u)));
        for (uint32_t k = 0; k < g; ++k) before += zeros[k];
        const bool zero = ((in[p].key >> b) & 1u) == 0u;
        out[zero ? before : all + (p - before)] = in[p];
    }
    return out;
}
static std::vector<Bar> Given(const std::vector<uint32_t>& keys)
{
    std::vector<Bar> bars;
    for (uint32_t p = 0; p < keys.size(); ++p) bars.push_back({keys[p], p});
    return bars;
}
static std::vector<uint32_t> Keys64()   // App B's keys at seed 64
{
    CpuRandom random(64u);
    std::vector<uint32_t> keys(256u);
    for (uint32_t& key : keys) key = random.Below(256u);
    return keys;
}
static std::vector<Bar> Reference(const std::vector<uint32_t>& keys)   // std::stable_sort of the places by key
{
    std::vector<uint32_t> order(keys.size());
    std::iota(order.begin(), order.end(), 0u);
    std::stable_sort(order.begin(), order.end(), [&](uint32_t a, uint32_t b) { return keys[a] < keys[b]; });
    std::vector<Bar> out;
    for (uint32_t from : order) out.push_back({keys[from], from});
    return out;
}
static int Differ(const std::vector<Bar>& a, const std::vector<Bar>& b, bool keys)
{
    int n = 0;
    for (size_t i = 0; i < a.size(); ++i) n += keys ? a[i].key != b[i].key : a[i].from != b[i].from;
    return n;
}
// bars.comp's Colour, as bytes: red the key, green 255 - |2 key - 255|, blue 255 - key.
struct Rgb { int r, g, b; };
static Rgb BarColour(uint32_t key) { const int k = int(key); return {k, 255 - std::abs(2 * k - 255), 255 - k}; }

// =====================================================================================================================
// Part 1's arithmetic: Step 1's split of the figure's eight keys, Step 2's passes, Step 5's adds
TRACE(byhand_part1)
{
    std::vector<uint32_t> keys = {0, 4, 1, 5, 2, 6, 3, 0};
    for (uint32_t p = 0; p < 8u; ++p) CHECK(keys[p] == (p * 11u + 0u * 5u) % 7u);   // group 0's first eight keys
    const std::vector<Bar> out = Pass(Given(keys), 0u, 8u);
    CHECK(out[6].from == 3u && out[6].key == 5u);           // the 5 at place 3 goes to place 5 + 1 = 6
    CHECK(std::count_if(keys.begin(), keys.end(), [](uint32_t k) { return k % 2u == 0u; }) == 5);   // five zeros
    // Step 2: the highest bit first orders by the bits read backwards (the fixit's 0, 4, 2, 6, 1, 5, 3)
    std::vector<uint32_t> all = {0, 1, 2, 3, 4, 5, 6};
    for (int b = 2; b >= 0; --b)
        std::stable_partition(all.begin(), all.end(), [b](uint32_t k) { return ((k >> b) & 1u) == 0u; });
    CHECK(all == std::vector<uint32_t>({0, 4, 2, 6, 1, 5, 3}));
    // Step 5: 4096 + 32 = 4128 invocations, 65 groups of 64; 520 subgroups of 8
    CHECK(4096u + 32u == 4128u && (4128u + 63u) / 64u == 65u && 65u * 64u / 8u == 520u);
    // Step 5's table: invocations 0, 2, 3, 6 kept; kept before each; the kept ones' slots from base 10
    const uint32_t kept = 0b01001101u;
    const uint32_t before[8] = {0, 1, 1, 2, 3, 3, 3, 4};
    for (uint32_t i = 0; i < 8u; ++i) CHECK(uint32_t(std::popcount(kept & ((1u << i) - 1u))) == before[i]);
    const uint32_t slot[8] = {10, 0, 11, 12, 0, 0, 13, 0};   // the table's last row, as the page gives it (0: empty)
    for (uint32_t i = 0; i < 8u; ++i) CHECK((kept >> i) & 1u ? 10u + before[i] == slot[i] : slot[i] == 0u);
    CHECK(std::popcount(kept) == 4);                          // the subgroup's total
    // Step 7: the exit codes, as the 32-bit codes Windows names
    CHECK(int32_t(0xC0000005u) == -1073741819 && int32_t(0xC0000409u) == -1073740791 && int32_t(0xC0000374u) == -1073740940);
}

// Step 9: the device App A asks for, the GPU's answer, the sky
TRACE(step9)
{
    VkPhysicalDevice physical = Lavapipe();                                          //~
    DeviceFeatureSet needs;
    needs.ComputeOperations().Require(&VkPhysicalDeviceFeatures::largePoints);      // one feature asked for, required
    CHECK(needs.NeedsCompute() && needs.Features().size() == 1u && needs.Features()[0].required);
    CHECK(needs.Features()[0].offset == offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, largePoints));
    DeviceDescription gpu = DescribePhysicalDevice(physical, VK_NULL_HANDLE);       // gpu.subgroupSize: 8
    CHECK(gpu.subgroupSize == 8u);
    bool ballot = gpu.subgroupOps.Contains(SubgroupOp::Basic | SubgroupOp::Ballot);   // true: lavapipe has both
    CHECK(ballot);
    Colour sky = Colour::FromHex(0x0B0E1A);                                          // sky: 11, 14, 26 over 255
    CHECK(Byte(sky.r) == 11 && Byte(sky.g) == 14 && Byte(sky.b) == 26 && sky.a == 1.0f);
}

TRACE(byhand_step9)
{
    // A GPU with basic subgroup operations but no ballot: Contains is false, and Setup refuses.
    const SubgroupOps basicOnly = SubgroupOps::FromMask(VK_SUBGROUP_FEATURE_BASIC_BIT | VK_SUBGROUP_FEATURE_VOTE_BIT);
    CHECK(!basicOnly.Contains(SubgroupOp::Basic | SubgroupOp::Ballot));
    CHECK(basicOnly.Contains(SubgroupOp::Basic));
    // largePoints: lavapipe has it, with points of 0 to 256 pixels (renders/limits.out)
    VkPhysicalDeviceFeatures f{};
    vkGetPhysicalDeviceFeatures(Lavapipe(), &f);
    VkPhysicalDeviceProperties p{};
    vkGetPhysicalDeviceProperties(Lavapipe(), &p);
    CHECK(f.largePoints == VK_TRUE && p.limits.pointSizeRange[0] == 0.0f && p.limits.pointSizeRange[1] == 256.0f);
}

// Step 10: a list's bytes, and the ring that picks the lists
TRACE(step10)
{
    size_t spark = sizeof(Sparks::Spark);                   // 32: four int32_t, then age, life and two unused uint32_t
    CHECK(spark == 32u && offsetof(Sparks::Spark, age) == 16u && offsetof(Sparks::Spark, life) == 20u);
    VkDeviceSize list = 16u + 4096u * spark;                // 131088: the count and three unused words, then the sparks
    CHECK(list == 131088u);
    FrameRing ring{2u};
    uint32_t written0 = ring.SlotFor(0u + 1u);              // 1: set 0 reads list 0 and writes list 1
    CHECK(written0 == 1u);
    uint32_t written1 = ring.SlotFor(1u + 1u);              // 0: set 1 reads list 1 and writes list 0
    CHECK(written1 == 0u);
}

TRACE(byhand_step10)
{
    FrameRing ring{2u};
    CHECK(ring.SlotFor(0u) == 0u && ring.SlotFor(1u) == 1u && ring.SlotFor(2u) == 0u);    // frames 0, 1, 2 read 0, 1, 0
    CHECK(ring.SlotFor(1u) == 1u && ring.SlotFor(2u) == 0u && ring.SlotFor(3u) == 1u);    // and write 1, 0, 1
    FrameRing one{1u};
    CHECK(one.SlotFor(0u) == 0u && one.SlotFor(0u + 1u) == 0u && one.SlotFor(1u + 1u) == 0u);   // a ring of 1: list 0 only
    CHECK(sizeof(Sparks::Spark) % 8u == 0u && 16u % 8u == 0u);   // the array at byte 16 is aligned for ivec2's 8
}

// Step 11: new spark 0, its first move, and one subgroup's compaction
TRACE(step11)
{
    uint32_t h = Hash(0u ^ (64u * 0x9e3779b9u));            // 3921818817: new spark 0 of frame 0, at seed 64
    CHECK(h == 3921818817u);
    int32_t vx = int32_t(h % 81u) - 40;                      // -19: h % 81 is 21
    CHECK(vx == -19 && h % 81u == 21u);
    int32_t vy = -144 - int32_t((h >> 8u) % 56u);            // -164: up, 10.25 pixels a frame
    CHECK(vy == -164 && Near(-vy / 16.0f, 10.25f, 0.0f));
    uint32_t life = 64u + (h >> 16u) % 48u;                  // 98 frames
    CHECK(life == 98u);
    vy += 4;                                                 // -160: its first frame, gravity
    CHECK(vy == -160);
    int32_t y = 448 * 16 + vy;                               // 7008: pixel row 438, 10 rows above the fountain
    CHECK(y == 7008 && y / 16 == 438);
    uint32_t mask = 0b01001101u;                             // kept: invocations 0, 2, 3 and 6 of a subgroup of 8
    CHECK(((mask >> 0) & 1u) && ((mask >> 2) & 1u) && ((mask >> 3) & 1u) && ((mask >> 6) & 1u) && !((mask >> 1) & 1u));
    uint32_t place = std::popcount(mask & ((1u << 3u) - 1u));   // 2: invocation 3 has two kept before it
    CHECK(place == 2u);
    uint32_t total = std::popcount(mask);                    // 4
    CHECK(total == 4u);
    std::atomic<uint32_t> count{10u};                        // 10 sparks already in the written list
    uint32_t base = count.fetch_add(total);                  // base 10, count 14: places 10 to 13 are this subgroup's
    CHECK(base == 10u && count.load() == 14u);
    uint32_t slot = base + place;                            // 12: invocation 3's spark
    CHECK(slot == 12u);
    DispatchSize groups = DispatchFor({4096u + 32u, 1u, 1u}, {64u, 1u, 1u});   // 65 x 1 x 1: 4160 invocations
    CHECK(groups.x == 65u && groups.y == 1u && groups.z == 1u && groups.x * 64u == 4160u);
    size_t pushed = sizeof(Sparks::Step);                   // 8: frame and seed
    CHECK(pushed == 8u && offsetof(Sparks::Step, seed) == 4u);
}

TRACE(byhand_step11)
{
    const uint32_t mask = 0b01001101u;
    // inclusive: its own bit counted too, one place late
    CHECK(std::popcount(mask & ((1u << 4u) - 1u)) == 3);
    // invocation 0's place is 0: the first kept spark of the subgroup takes the base itself
    CHECK(std::popcount(mask & ((1u << 0u) - 1u)) == 0);
    // every invocation adds the total: 8 adds of 4, 32 places taken for 4 sparks
    std::atomic<uint32_t> count{10u};
    for (int i = 0; i < 8; ++i) (void)count.fetch_add(4u);
    CHECK(count.load() == 42u);
    // the subgroups of 8 and 4: 520 and 1040 adds at most
    CHECK(65u * 64u / 8u == 520u && 65u * 64u / 4u == 1040u);
    // the mask's .x alone: 32 bits; a 64-wide subgroup's upper 32 are in .y
    const uint64_t wide = (uint64_t(0xFFFFFFFFu) << 32) | 0xFFFFFFFFu;
    CHECK(std::popcount(uint32_t(wide)) == 32 && std::popcount(wide) == 64);
    // the last group: invocations 4096 to 4159, of which 4128 to 4159 neither move nor make a spark
    CHECK(4096u + 32u == 4128u && 4160u - 4128u == 32u);
    // new spark k of frame f is number 32 f + k: frame 1's first is 32
    CHECK(Spawn(32u, 64u).number == 32u && Spawn(0u, 64u).life == 98u);
}

// Step 12: the ring each frame, and what is pushed
TRACE(step12)
{
    FrameRing ring{2u};
    uint64_t index = 119u;                                  // the frame RunApps captures
    uint32_t read = ring.SlotFor(index);                     // 1: frame 119 reads list 1, which frame 118 wrote
    CHECK(read == 1u && ring.SlotFor(118u + 1u) == 1u);
    uint32_t written = ring.SlotFor(index + 1u);             // 0
    CHECK(written == 0u);
    Sparks::Step step{static_cast<uint32_t>(index), 64u};   // step: frame 119, seed 64, 8 bytes
    CHECK(step.frame == 119u && step.seed == 64u && sizeof(step) == 8u);
    uint32_t first = step.frame * 32u;                       // 3808: this frame's new sparks are numbers 3808 to 3839
    CHECK(first == 3808u && first + 31u == 3839u);
}

TRACE(byhand_step12)
{
    const Run run = Fountain(120u, 64u);
    CHECK(run.counts[0] == 32u && run.counts[1] == 64u && run.counts[2] == 96u);   // 32 a frame at first
    CHECK(run.counts[119] == 2577u && run.counts[118] == 2578u);                   // 2577 after frame 119
    CHECK(run.most == 2591u && run.mostAfter == 114);                              // the most: 2591, after frame 114
    CHECK(32u * 111u == 3552u && 3552u < 4096u);                                   // never more than 3552
    // Frame 0 reads list 0, emptied by Setup: count 0, so only the 32 new sparks.
    CHECK(Fountain(1u, 64u).list.size() == 32u);
}

// Step 13: slot 2576's pixel of the strip, and where its point lands
TRACE(step13)
{
    uint32_t W = 512u, H = 512u, t = 2576u;                 //~
    uint32_t rows = (4096u + W - 1u) / W;                    // 8: rows 504 to 511
    CHECK(rows == 8u && H - rows == 504u);
    uint32_t x = t % W;                                      // 16
    CHECK(x == 16u);
    uint32_t y = H - rows + t / W;                           // 509: slot 2576 is pixel (16, 509)
    CHECK(y == 509u);
    float cx = (x + 0.5f) / W * 2.0f - 1.0f;                 // -0.9355: in clip coordinates
    CHECK(Near(cx, -0.9355f, 0.00005f));
    float cy = (y + 0.5f) / H * 2.0f - 1.0f;                 // 0.9902
    CHECK(Near(cy, 0.9902f, 0.00005f));
    float back = (cx + 1.0f) / 2.0f * W;                     // 16.5: the viewport puts it at pixel 16's middle
    CHECK(Near(back, 16.5f, 0.0001f));
}

TRACE(byhand_step13)
{
    CHECK(0u % 512u == 0u && 512u - 8u + 0u / 512u == 504u);      // slot 0: (0, 504)
    CHECK(2577u % 512u == 17u && 504u + 2577u / 512u == 509u);    // slot 2577: (17, 509)
    CHECK(4095u % 512u == 511u && 504u + 4095u / 512u == 511u);   // the last slot: (511, 511)
    CHECK((4096u + 640u - 1u) / 640u == 7u);                      // at 640 wide, 7 rows
    // (-2, -2) is outside the clip volume, whose x and y run from -1 to 1
    CHECK(-2.0f < -1.0f);
    // white on the sky stops at 255; red on the sky is 255, 14, 26
    CHECK(std::min(255 + 11, 255) == 255 && std::min(255 + 26, 255) == 255);
}

// Step 14: the spark at (320, 288) in frame 119, its colour and its corner
TRACE(step14)
{
    Sparks::Spark s{{5132, 4620}, {37, -37}, 28u, 111u, {0u, 0u}};   //~
    int32_t px = s.position[0] >> 4, py = s.position[1] >> 4;   // (320, 288): 5132 / 16 is 320.75, rounded down
    CHECK(px == 320 && py == 288);
    uint32_t entry = std::min(s.age * 8u / s.life, 7u);      // 2: 224 / 111, the third eighth of its life
    CHECK(entry == 2u);
    int red = std::min(250 + 11, 255), green = 160 + 14, blue = 60 + 26;   // 255, 174, 86: entry 2 added onto the sky
    CHECK(red == 255 && green == 174 && blue == 86);
    float u = (322.5f - (320.5f - 2.5f)) / 5.0f;             // 0.9: gl_PointCoord of pixel (322, 290), each way
    CHECK(Near(u, 0.9f, 0.00001f));
    float d = std::sqrt((u - 0.5f) * (u - 0.5f) * 2.0f);     // 0.566: more than 0.5, so it is discarded
    CHECK(Near(d, 0.566f, 0.0005f) && d > 0.5f);
}

TRACE(byhand_step14)
{
    // The spark of the trace is the fountain's: number 2919, age 28 of 111, at sixteenths (5132, 4620).
    const Run run = Fountain(120u, 64u);
    int found = 0;
    for (const Cpu& s : run.list)
        if ((s.px >> 4) == 320 && (s.py >> 4) == 288)
        {
            ++found;
            CHECK(s.number == 2919u && s.age == 28u && s.life == 111u && s.px == 5132 && s.py == 4620 && s.vx == 37 && s.vy == -37);
        }
    CHECK(found == 1);
    // (322, 288): u 0.9, v 0.5: 0.4 from the middle, kept
    CHECK(0.4f <= 0.5f);
    // a point of size 5 at 320.5 covers the pixels whose middles are in 318 to 323: 318.5 to 322.5
    CHECK(320.5f - 2.5f < 318.5f && 322.5f < 320.5f + 2.5f && !(323.5f < 320.5f + 2.5f));
    // a pixel 1 off its middle each way, (321, 289): u = v = 0.7, 0.28 from the middle: kept
    CHECK(Near(std::sqrt(0.2f * 0.2f * 2.0f), 0.283f, 0.0005f));
    // a 5 x 5 square loses its four corners: 21 pixels; the next ring in (u, v = 0.1 or 0.9 with 0.3 or 0.7) stays
    int kept = 0;
    for (int i = 0; i < 5; ++i)
        for (int j = 0; j < 5; ++j)
        {
            const float u = (i + 0.5f) / 5.0f, v = (j + 0.5f) / 5.0f;
            kept += std::sqrt((u - 0.5f) * (u - 0.5f) + (v - 0.5f) * (v - 0.5f)) <= 0.5f ? 1 : 0;
        }
    CHECK(kept == 21);
    // the age's eighths: the last entry at 7, never 8 (age < life)
    CHECK(110u * 8u / 111u == 7u && 0u * 8u / 111u == 0u);
    // an integer division in GLSL rounds down, as in C++: 224 / 111 is 2
    CHECK(224u / 111u == 2u);
    // >> 4 of a negative position rounds down: -1 sixteenth is pixel -1
    CHECK((-1 >> 4) == -1 && (-17 >> 4) == -2);
}

// Step 15: App B's keys
TRACE(step15)
{
    CpuRandom random(64u);
    std::vector<uint32_t> keys(256u);
    for (uint32_t& k : keys)
        k = random.Below(256u);                              // keys: 123, 108, 209, 148, ...
    CHECK(keys[0] == 123u && keys[1] == 108u && keys[2] == 209u && keys[3] == 148u);
    uint32_t smallest = *std::min_element(keys.begin(), keys.end());   // 1
    CHECK(smallest == 1u);
    uint32_t largest = *std::max_element(keys.begin(), keys.end());    // 253
    CHECK(largest == 253u);
    Colour grey = Colour::FromHex(0x4C566A);                // grey: 76, 86, 106 over 255, "not checked"
    CHECK(Byte(grey.r) == 76 && Byte(grey.g) == 86 && Byte(grey.b) == 106);
}

TRACE(byhand_step15)
{
    const std::vector<uint32_t> keys = Keys64();
    CHECK(std::count_if(keys.begin(), keys.end(), [](uint32_t k) { return k % 2u == 0u; }) == 126);   // 126 even
    std::vector<uint32_t> c = keys;
    std::sort(c.begin(), c.end());
    CHECK(std::unique(c.begin(), c.end()) - c.begin() == 161);   // 161 different keys: equal keys are many
    CpuRandom again(64u);
    CHECK(again.Below(256u) == 123u);                            // the same seed, the same first key
    CpuRandom other(65u);
    std::vector<uint32_t> k65(256u);
    for (uint32_t& k : k65) k = other.Below(256u);
    CHECK(k65 != keys);
}

// Step 16: one group of 256 on lavapipe, and the picture's size
TRACE(step16)
{
    VkPhysicalDevice physical = Lavapipe();                  //~
    ComputeLimits limits = QueryComputeLimits(physical);     // limits.maxWorkGroupInvocations: 1024
    CHECK(limits.maxWorkGroupInvocations == 1024u);
    std::vector<std::string> problems = ValidateDispatch({1u, 1u, 1u}, {256u, 1u, 1u}, limits);   // empty
    CHECK(problems.empty());
    uint32_t width = 2u * 256u, height = 9u * 52u;           // 512 x 468: two columns a bar, nine bands of 52 rows
    CHECK(width == 512u && height == 468u);
    VkDeviceSize sorted = 256u * 2u * sizeof(uint32_t);      // 2048 bytes: a key and a place for each of 256
    CHECK(sorted == 2048u);
}

TRACE(byhand_step16)
{
    ComputeLimits small = QueryComputeLimits(Lavapipe());
    small.maxWorkGroupInvocations = 128u;
    const std::vector<std::string> problems = ValidateDispatch({1u, 1u, 1u}, {256u, 1u, 1u}, small);
    CHECK(problems.size() == 1u && problems[0] == "local size 256 x 1 x 1 is 256 invocations, more than maxComputeWorkGroupInvocations, 128 (VUID-RuntimeSpirv-x-06432)");
    if (!problems.empty()) std::printf("  128: %s\n", problems[0].c_str());
    // the picture at (0, 22) on a 512 x 512 target; a target of 512 x 400 is refused
    CHECK((512u - 512u) / 2u == 0u && (512u - 468u) / 2u == 22u && 400u < 468u);
}

// Step 17: one bar, as given
TRACE(step17)
{
    uint32_t key = 123u, place = 0u;                         //~
    CHECK(Keys64()[place] == key);                           // place 0 holds key 123 as given (seed 64)
    int height = 4 + int(key) * 44 / 255;                     // 25: rows 23 to 47 of its band
    CHECK(height == 25 && 48 - height == 23);
    int red = int(key), green = 255 - std::abs(2 * int(key) - 255), blue = 255 - int(key);   // 123, 246, 132
    CHECK(red == 123 && green == 246 && blue == 132);
    uint32_t left = 2u * place;                              // 0: columns 0 and 1
    CHECK(left == 0u);
    int top = (512 - 468) / 2;                               // 22: the picture's first row on the target
    CHECK(top == 22);
}

TRACE(byhand_step17)
{
    // key 0: 4 pixels, blue; key 255: 48 pixels, red; key 128: green 254
    CHECK(4 + 0 * 44 / 255 == 4 && 4 + 255 * 44 / 255 == 48);
    CHECK(BarColour(0).r == 0 && BarColour(0).g == 0 && BarColour(0).b == 255);           // key 0: (0, 0, 255)
    CHECK(BarColour(255).r == 255 && BarColour(255).g == 0 && BarColour(255).b == 0);     // key 255: (255, 0, 0)
    CHECK(BarColour(128).g == 254 && BarColour(127).g == 254);
    // band 0's rows on the target: 22 to 73; band 1's: 74 to 125, its bars' bottom row 121
    CHECK(22 + 52 * 1 == 74 && 22 + 52 * 1 + 47 == 121 && 22 + 51 == 73);
    // the place: subgroup 3, invocation 5, of 8: place 29
    CHECK(3u * 8u + 5u == 29u);
    // the grey of place 95: 95 / 255 as a byte is 95
    CHECK(Byte(95.0f / 255.0f) == 95);
    // band 0 of seed 64, place 126: key 223 (as given, before any pass)
    CHECK(Keys64()[126] == 223u);
}

// Step 18: one pass by bit 0, on 16 keys in two subgroups of 8
TRACE(step18)
{
    uint32_t mask0 = 0b11010110u, mask1 = 0b11100110u;      // the two subgroups' ballots of "bit 0 is 0"
    std::vector<uint32_t> k16 = {3, 0, 6, 5, 2, 1, 4, 4, 1, 6, 0, 3, 5, 2, 2, 0};   //~
    CHECK(Pass(Given(k16), 0u, 8u)[0].from == 1u && mask0 == 0xD6u && mask1 == 0xE6u);
    uint32_t zeros[2] = {5u, 5u};                            // each subgroup's count, written by its elected invocation
    CHECK(std::popcount(mask0) == 5 && std::popcount(mask1) == 5);
    uint32_t all = zeros[0] + zeros[1];                      // 10: the ones start at place 10
    CHECK(all == 10u);
    uint32_t place = 11u;                                    // key 3, odd: subgroup 1, invocation 3
    uint32_t before = std::popcount(mask1 & ((1u << 3u) - 1u)) + zeros[0];   // 7: 2 in its subgroup, 5 in subgroup 0
    CHECK(before == 7u);
    uint32_t to = all + (place - before);                    // 14: after the 10 zeros and the 4 ones before it
    CHECK(to == 14u);
    std::vector<Bar> out = Pass(Given(k16), 0u, 8u);         //~
    CHECK(out[14].from == 11u && out[14].key == 3u);
}

TRACE(byhand_step18)
{
    const std::vector<uint32_t> k16 = {3, 0, 6, 5, 2, 1, 4, 4, 1, 6, 0, 3, 5, 2, 2, 0};
    const std::vector<Bar> out = Pass(Given(k16), 0u, 8u);
    // place 13 (key 2, even): 2 zeros before it in subgroup 1, 5 in subgroup 0: place 7
    CHECK(out[7].from == 13u);
    // place 0 (key 3, odd): no zeros before it, so it goes to 10 + 0 = 10
    CHECK(out[10].from == 0u);
    // the pass is a stable split: the same as std::stable_partition
    std::vector<Bar> st = Given(k16);
    std::stable_partition(st.begin(), st.end(), [](const Bar& b) { return b.key % 2u == 0u; });
    CHECK(Differ(out, st, true) == 0 && Differ(out, st, false) == 0);
    // the inclusive count: a zero one place late; place 1 (key 0) goes to 1, not 0
    CHECK(std::popcount(0b11010110u & ((1u << 2u) - 1u)) == 1);
    // the subgroups before left out: place 11 would go to 10 + (11 - 2) = 19, past 16 (past 256 in the group)
    CHECK(10u + (11u - 2u) == 19u && 19u >= 16u);
    // seed 64, after the first pass, place 126: key 123 (the check at (252, 121))
    const std::vector<Bar> p1 = Pass(Given(Keys64()), 0u, 8u);
    CHECK(p1[126].key == 123u);
    // a group of 256 in subgroups of 8 has 32, of 4 has 64
    CHECK(256u / 8u == 32u && 256u / 4u == 64u);
}

// Step 19: Step 2's keys, three passes, the lowest bit first
TRACE(step19)
{
    std::vector<uint32_t> keys = {5, 2, 6, 3};
    std::stable_partition(keys.begin(), keys.end(), [](uint32_t k) { return (k & 1u) == 0u; });        // 2, 6, 5, 3
    CHECK(keys == std::vector<uint32_t>({2, 6, 5, 3}));
    std::stable_partition(keys.begin(), keys.end(), [](uint32_t k) { return ((k >> 1) & 1u) == 0u; }); // 5, 2, 6, 3
    CHECK(keys == std::vector<uint32_t>({5, 2, 6, 3}));
    std::stable_partition(keys.begin(), keys.end(), [](uint32_t k) { return ((k >> 2) & 1u) == 0u; }); // 2, 3, 5, 6: sorted
    CHECK(keys == std::vector<uint32_t>({2, 3, 5, 6}));
}

TRACE(byhand_step19)
{
    std::vector<uint32_t> a = {5, 2, 6, 3};
    std::stable_partition(a.begin(), a.end(), [](uint32_t k) { return (k & 1u) == 0u; });
    CHECK(a == std::vector<uint32_t>({2, 6, 5, 3}));
    std::stable_partition(a.begin(), a.end(), [](uint32_t k) { return ((k >> 1) & 1u) == 0u; });
    CHECK(a == std::vector<uint32_t>({5, 2, 6, 3}));
    // the highest bit first: 5 2 6 3 by bit 2, 1, 0 gives 2 6 5 3, not sorted
    std::vector<uint32_t> h = {5, 2, 6, 3};
    for (int b = 2; b >= 0; --b)
        std::stable_partition(h.begin(), h.end(), [b](uint32_t k) { return ((k >> b) & 1u) == 0u; });
    CHECK(h == std::vector<uint32_t>({2, 6, 5, 3}));
    // eight passes of seed 64's keys, at subgroups of 8 and of 4: the CPU's stable sort, keys and places
    const std::vector<uint32_t> keys = Keys64();
    for (uint32_t size : {8u, 4u})
    {
        std::vector<Bar> bars = Given(keys);
        for (uint32_t b = 0; b < 8u; ++b) bars = Pass(bars, b, size);
        CHECK(Differ(bars, Reference(keys), true) == 0 && Differ(bars, Reference(keys), false) == 0);
    }
    // one pass only: band 8 is band 1, so not sorted
    CHECK(Differ(Pass(Given(keys), 0u, 8u), Reference(keys), true) > 0);
}

// Step 20: the reference, on four keys
TRACE(step20)
{
    std::vector<uint32_t> keys = {3, 1, 3, 0};
    std::vector<uint32_t> places(4u);
    std::iota(places.begin(), places.end(), 0u);            // places: 0, 1, 2, 3
    CHECK(places == std::vector<uint32_t>({0, 1, 2, 3}));
    std::stable_sort(places.begin(), places.end(), [&](uint32_t a, uint32_t b) { return keys[a] < keys[b]; }); // 3, 1, 0, 2
    CHECK(places == std::vector<uint32_t>({3, 1, 0, 2}));
    std::vector<uint32_t> expected;
    for (uint32_t from : places)
    {
        expected.push_back(keys[from]);
        expected.push_back(from);
    }                                                        // expected: 0, 3, 1, 1, 3, 0, 3, 2
    CHECK(expected == std::vector<uint32_t>({0, 3, 1, 1, 3, 0, 3, 2}));
    Colour match = Colour::FromHex(0x2E9E5B);               // match: 46, 158, 91 over 255, green
    CHECK(Byte(match.r) == 46 && Byte(match.g) == 158 && Byte(match.b) == 91);
}

TRACE(byhand_step20)
{
    // the two 3s swapped: keys all right, places 2 of 4 wrong
    const std::vector<Bar> right = {{0, 3}, {1, 1}, {3, 0}, {3, 2}}, swapped = {{0, 3}, {1, 1}, {3, 2}, {3, 0}};
    CHECK(Differ(swapped, right, true) == 0 && Differ(swapped, right, false) == 2);
    // seed 64: 161 different keys among 256, so std::sort may reorder 95 places' worth of ties
    const std::vector<uint32_t> keys = Keys64();
    const std::vector<Bar> ref = Reference(keys);
    CHECK(ref[128].key == 130u && ref[128].from == 30u);                       // place 128 holds the key 130
    CHECK(ref[170].key == 171u && ref[170].from == 95u && ref[174].key == 171u && ref[174].from == 229u);   // the 171s
    CHECK((ref[169].key != 171u) && (ref[175].key != 171u));
    Colour bad = Colour::FromHex(0xD62828);
    CHECK(Byte(bad.r) == 214 && Byte(bad.g) == 40 && Byte(bad.b) == 40);
}
