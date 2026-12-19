// Lesson 58's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 58 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine, and include the answer's
// Starfinder.hpp (for Starfinder::Key, a public static function) by its place in the bundle. The sky and the heights
// are made here as the README says (Sky and Heights below), to check the numbers the page quotes from them; what the
// apps do with each mistake is measured by renders/appvariants.py, not here: the byhand_ traces check the arithmetic
// of those By-hand answers. The wrong version of DispatchFor is renders/variants.py's, one change to refimpl.cpp.
// LavapipeLimits() and LavapipeSubgroups() ask this machine's only Vulkan device, lavapipe.
#include <Common/Colour.hpp>
#include <Common/CpuRandom.hpp>
#include <Pipelines/Compute.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include "reference/lessons/58/answer/a/Source/Starfinder.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

using namespace FRG::Common;
using namespace FRG::Pipelines;
using Apps::Starfinder;

static bool Near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }
static long Stored(float of255) { return std::lround(of255); }   // a value of 0 to 255 as a UNORM byte, rounded

// The sky as Apps/58a/README.md gives it (the answer's MakeSky does the same): row after row, 484 x 484.
static std::vector<uint32_t> Sky()
{
    const uint32_t n = 484u;
    std::vector<uint32_t> sky(n * n, 0u);
    for (uint32_t y = 0; y < n; ++y)
        for (uint32_t x = 0; x < n; ++x)
        {
            const uint32_t s = x + y, d = s > 483u ? s - 483u : 483u - s;
            sky[y * n + x] = d < 150u ? (150u - d) * 6u : 0u;
        }
    auto star = [&](uint32_t x, uint32_t y, uint32_t peak) {
        for (int dy = -3; dy <= 3; ++dy)
            for (int dx = -3; dx <= 3; ++dx)
            {
                const int px = static_cast<int>(x) + dx, py = static_cast<int>(y) + dy;
                const uint32_t d2 = static_cast<uint32_t>(dx * dx + dy * dy);
                if (d2 > 9u || px < 0 || py < 0 || px >= 484 || py >= 484) continue;
                uint32_t& v = sky[static_cast<uint32_t>(py) * n + static_cast<uint32_t>(px)];
                v = std::max(v, peak * 4u / (4u + 3u * d2));
            }
    };
    CpuRandom random(58u);
    for (uint32_t s = 0; s < 1200u; ++s)
    {
        const uint32_t x = random.Below(n), y = random.Below(n), u = random.Below(1000u);
        star(x, y, 400u + u * u * u / 80000u);
    }
    star(97u, 352u, 15000u);
    star(482u, 141u, 16383u);
    return sky;
}

// The 256 keys of group (gx, gy) as brightest.comp's invocations write them into best: lane = local y * 16 + local x;
// an invocation past the sky's edge brings 0.
static std::vector<uint32_t> GroupKeys(uint32_t gx, uint32_t gy)
{
    static const std::vector<uint32_t> sky = Sky();
    std::vector<uint32_t> best(256u, 0u);
    for (uint32_t ly = 0; ly < 16u; ++ly)
        for (uint32_t lx = 0; lx < 16u; ++lx)
        {
            const uint32_t x = gx * 16u + lx, y = gy * 16u + ly;
            if (x < 484u && y < 484u) best[ly * 16u + lx] = Starfinder::Key(sky[y * 484u + x], y * 484u + x);
        }
    return best;
}
static void TreeStep(std::vector<uint32_t>& best, uint32_t stride)
{
    for (uint32_t lane = 0; lane < stride; ++lane) best[lane] = std::max(best[lane], best[lane + stride]);
}

// App B's heights as Apps/58b/README.md gives them (the answer's MakeHeights does the same): index c * 64 + k.
static std::vector<uint32_t> Heights()
{
    CpuRandom random(58u);
    std::vector<uint32_t> heights(121u * 64u, 0u);
    for (uint32_t band = 0; band < 64u; ++band)
    {
        uint32_t h = 1u + random.Below(11u);
        for (uint32_t column = 0; column < 121u; ++column)
        {
            if (column > 0u) h = std::clamp(h + random.Below(3u), 2u, 12u) - 1u;
            heights[column * 64u + band] = h;
        }
    }
    return heights;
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
// The compute limits of this machine's only device, lavapipe, as QueryComputeLimits reads them (Lesson 55, Step 10).
static ComputeLimits LavapipeLimits()
{
    VkInstance instance = VK_NULL_HANDLE;
    const VkPhysicalDevice gpu = Lavapipe(instance);
    const ComputeLimits limits = QueryComputeLimits(gpu);
    vkDestroyInstance(instance, nullptr);
    return limits;
}
struct Subgroups { uint32_t size, minSize, maxSize; VkSubgroupFeatureFlags operations; VkShaderStageFlags stages; };
static Subgroups LavapipeSubgroups()
{
    VkInstance instance = VK_NULL_HANDLE;
    const VkPhysicalDevice gpu = Lavapipe(instance);
    VkPhysicalDeviceVulkan13Properties v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_PROPERTIES};
    VkPhysicalDeviceSubgroupProperties sg{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES, &v13};
    VkPhysicalDeviceProperties2 p{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &sg};
    vkGetPhysicalDeviceProperties2(gpu, &p);
    vkDestroyInstance(instance, nullptr);
    return {sg.subgroupSize, v13.minSubgroupSize, v13.maxSubgroupSize, sg.supportedOperations, sg.supportedStages};
}

// =====================================================================================================================
// Step 9: the frame's grey
TRACE(step9)
{
    Colour grey = Colour::FromHex(0x4C566A);          // grey: r 0.298, g 0.337, b 0.416: each byte over 255
    CHECK(Near(grey.r, 0.298f, 0.0005f) && Near(grey.g, 0.337f, 0.0005f) && Near(grey.b, 0.416f, 0.0005f));
    CHECK(Stored(grey.r * 255.0f) == 76 && Stored(grey.g * 255.0f) == 86 && Stored(grey.b * 255.0f) == 106);
    VkClearColorValue clear = grey.AsClearColor();    // clear.float32: 0.298, 0.337, 0.416, 1
    CHECK(clear.float32[0] == grey.r && clear.float32[1] == grey.g && clear.float32[2] == grey.b && clear.float32[3] == 1.0f);
}

// Step 10: the brightest star's key, and two brightnesses of the sky
TRACE(step10)
{
    const std::vector<uint32_t> sky = Sky();                                    //~
    uint32_t index = 141 * 484 + 482;                 // 68726: pixel (482, 141), row after row
    CHECK(index == 68726u);
    uint32_t key = Starfinder::Key(16383, index);     // 0xFFFD0C76: 16383 in bits 31 to 18, 68726 in bits 17 to 0
    CHECK(key == 0xFFFD0C76u);
    uint32_t brightness = key >> 18;                  // 16383
    CHECK(brightness == 16383u && sky[index] == 16383u);
    uint32_t place = key & 0x3FFFF;                   // 68726: (68726 % 484, 68726 / 484) is (482, 141)
    CHECK(place == 68726u && place % 484u == 482u && place / 484u == 141u);
    uint32_t glow = 16383 * 4 / (4 + 3 * 1);          // 9361: one pixel from the star's centre, d2 = 1
    CHECK(glow == 9361u && sky[141u * 484u + 483u] == 9361u && sky[140u * 484u + 482u] == 9361u);
    uint32_t milky = (150 - (483 - (85 + 352))) * 6;  // 624: the Milky Way at (85, 352), 46 from its middle line
    CHECK(milky == 624u && sky[352u * 484u + 85u] == 624u);
}

TRACE(byhand_step10)
{
    const std::vector<uint32_t> sky = Sky();
    uint32_t expected = 0u;
    for (uint32_t i = 0; i < sky.size(); ++i) expected = std::max(expected, Starfinder::Key(sky[i], i));
    CHECK(expected == 0xFFFD0C76u);                                                   // the CPU's answer is the star's key
    CHECK(400u + 999u * 999u * 999u / 80000u == 12862u);                              // the brightest a random star can be
    CHECK(Starfinder::Key(15000u, 352u * 484u + 97u) < Starfinder::Key(16383u, 0u));  // any 16383 beats the decoy
    CHECK(Starfinder::Key(5u, 10u) > Starfinder::Key(5u, 9u));                        // equal brightness: the later index
    CHECK((16383u << 18) == 0xFFFC0000u && 234255u == 0x3930Fu && 234255u < 262144u); // 14 bits and 18 bits
    CHECK((141u * 484u + 482u) != (482u * 484u + 141u) && (482u * 484u + 141u) % 484u == 141u && (482u * 484u + 141u) / 484u == 482u);                                    // x * 484 + y names (141, 482)
}

// Step 11: the buffers' sizes, and the result's first value
TRACE(step11)
{
    size_t skyBytes = 484 * 484 * sizeof(uint32_t);   // 937024: one brightness of 4 bytes a pixel
    CHECK(skyBytes == 937024u);
    uint32_t unset = 0xFFFFFFFF;                      // above every key: a pixel's largest is 0xFFFF930F
    CHECK(unset > Starfinder::Key(16383u, 234255u) && Starfinder::Key(16383u, 234255u) == 0xFFFF930Fu);
    uint32_t place = unset & 0x3FFFF;                 // 262143: (299, 541), below the sky's last row, 483
    CHECK(place == 262143u && place % 484u == 299u && place / 484u == 541u);
}

// Step 12: the brightest star's key through the tree of its group
TRACE(step12)
{
    std::vector<uint32_t> best = GroupKeys(30, 8);                              //~
    const uint32_t star = Starfinder::Key(16383u, 68726u);                      //~
    uint32_t lane = 13 * 16 + 2;   // 210: pixel (482, 141) is (2, 13) in group (30, 8), whose corner is (480, 128)
    CHECK(lane == 210u && best[lane] == star && 30u * 16u + 2u == 482u && 8u * 16u + 13u == 141u);
    uint32_t inside = 4 * 16;      // 64: only x 480 to 483 are in the sky; the other 192 lanes bring the key 0
    CHECK(inside == 64u && std::count_if(best.begin(), best.end(), [](uint32_t k) { return k != 0u; }) == 64);
    CHECK(best[82] < best[210]);                       // before stride 128, best[82] is the smaller of the two
    TreeStep(best, 128u);                                                       //~
    lane = lane % 128;             // 82: stride 128: lane 82 keeps the larger of best[82] and best[210]
    CHECK(lane == 82u && best[lane] == star);
    TreeStep(best, 64u);                                                        //~
    lane = lane % 64;              // 18: stride 64
    CHECK(lane == 18u && best[lane] == star);
    CHECK(18u < 32u && 18u + 32u == 50u && best[50] < best[18]);   // before stride 32: lane 18 is below 32, its partner smaller
    TreeStep(best, 32u);                                                        //~
    lane = lane % 32;              // 18: stride 32: lane 18 is below it, keeps its key, and reads best[50]
    CHECK(lane == 18u && best[lane] == star);
    TreeStep(best, 16u);                                                        //~
    lane = lane % 16;              // 2: stride 16
    CHECK(lane == 2u && best[lane] == star);
    TreeStep(best, 8u);                                                         //~
    TreeStep(best, 4u);                                                         //~
    lane = lane % 4;               // 2: strides 8 and 4 leave it where it is
    CHECK(lane == 2u && best[lane] == star);
    TreeStep(best, 2u);                                                         //~
    TreeStep(best, 1u);                                                         //~
    lane = lane % 1;               // 0: stride 2 moves it to best[0], and stride 1 leaves it there
    CHECK(lane == 0u && best[0] == star);
}

TRACE(byhand_step12)
{
    // From stride 64: lanes 0 to 127 are compared, lane 210's key never is (run a16 measures the picture).
    std::vector<uint32_t> best = GroupKeys(30u, 8u);
    for (uint32_t s = 64u; s > 0u; s /= 2u) TreeStep(best, s);
    CHECK(best[0] != Starfinder::Key(16383u, 68726u) && 210u >= 128u);
    // A lane past the edge bringing 0xFFFFFFFF: the group's best is that, and its low 18 bits name (299, 541).
    CHECK((0xFFFFFFFFu & 0x3FFFFu) % 484u == 299u && (0xFFFFFFFFu & 0x3FFFFu) / 484u == 541u);
    // The key without the index (run a07): 16383 read as an index names (411, 33), brightness 0.
    CHECK(16383u % 484u == 411u && 16383u / 484u == 33u && (16383u >> 18) == 0u);
    // Six steps for 64 values, eight for 256.
    CHECK(std::bit_width(256u) - 1 == 8 && std::bit_width(64u) - 1 == 6);
    // Every group's tree, as the shader runs it, gives that group's largest key; the largest of those is the star's.
    uint32_t result = 0u;
    for (uint32_t gy = 0; gy < 31u; ++gy)
        for (uint32_t gx = 0; gx < 31u; ++gx)
        {
            std::vector<uint32_t> g = GroupKeys(gx, gy);
            const uint32_t largest = *std::max_element(g.begin(), g.end());
            for (uint32_t s = 128u; s > 0u; s /= 2u) TreeStep(g, s);
            if (g[0] != largest) result = 1u;
        }
    CHECK(result == 0u && 31u * 31u == 961u);
}

// Step 13: the colour of one pixel of the Milky Way, and a pixel of the ring
TRACE(step13)
{
    float t = std::sqrt(624.0f / 16383.0f);            // 0.195: the Milky Way at (85, 352), left of the decoy
    CHECK(Near(t, 0.195f, 0.0005f));
    float f = t / 0.5f;                                // 0.390: below 0.5, so night to glow, 0.390 of the way
    CHECK(Near(f, 0.390f, 0.0005f));
    float r = 11.0f + (74.0f - 11.0f) * f;             // 35.6: stored as 36
    CHECK(Near(r, 35.6f, 0.05f) && Stored(r) == 36);
    float g = 16.0f + (111.0f - 16.0f) * f;            // 53.1: stored as 53
    CHECK(Near(g, 53.1f, 0.05f) && Stored(g) == 53);
    float b = 38.0f + (165.0f - 38.0f) * f;            // 87.6: stored as 88
    CHECK(Near(b, 87.6f, 0.05f) && Stored(b) == 88);
    float d = std::hypot(470.0f - 482.0f, 141.0f - 141.0f);   // 12: pixel (470, 141) is on the ring, so gold
    CHECK(d == 12.0f && d >= 10.0f && d <= 13.0f);
}

TRACE(byhand_step13)
{
    const float t = std::sqrt(16383.0f / 16383.0f);
    CHECK(t == 1.0f && (t - 0.85f) / 0.15f >= 0.9999f);                         // the brightest: warm, FFE6B3
    CHECK(Colour::FromHex(0xFFE6B3).g * 255.0f == 230.0f && Colour::FromHex(0xFFE6B3).b * 255.0f == 179.0f);
    CHECK(Near(std::sqrt(4096.0f / 16383.0f), 0.5f, 0.0001f));                   // brightness 4096: t is 0.5
    CHECK(std::hypot(9.0f, 0.0f) < 10.0f && std::hypot(10.0f, 10.0f) > 13.0f);    // not ring pixels
    CHECK(Near(std::hypot(9.0f, 5.0f), 10.30f, 0.005f));                         // (9, 5) away: on the ring
    CHECK(541u - 483u == 58u && 58u > 13u);           // (299, 541): 58 rows below the sky's last, 483; the ring is 13
}

// Step 14: the groups, and where the picture lands
TRACE(step14)
{
    ComputeLimits limits = LavapipeLimits();                                                  //~
    CHECK(limits.maxWorkGroupCount[0] == 65535u && limits.maxWorkGroupInvocations == 1024u);
    DispatchSize groups = DispatchFor({484, 484, 1}, {16, 16, 1});                      // groups: 31 x 31 x 1
    CHECK(groups.x == 31u && groups.y == 31u && groups.z == 1u);
    WRONG("dispatch_rounds_down", groups.x == 30u && groups.y == 30u);
    std::vector<std::string> problems = ValidateDispatch(groups, {16, 16, 1}, limits);  // empty: inside every limit
    CHECK(problems.empty());
    int32_t x0 = (512 - 484) / 2;                     // 14: the picture's left edge on the target, and its top
    CHECK(x0 == 14);
    int32_t sx = x0 + 482, sy = x0 + 141;             // (496, 155): the brightest star on the target
    CHECK(sx == 496 && sy == 155 && x0 + 470 == 484);
}

// Step 15: the tree's shared memory, and how far the groups reach
TRACE(step15)
{
    ComputeLimits limits = LavapipeLimits();                                                  //~
    DispatchSize groups = DispatchFor({484, 484, 1}, {16, 16, 1});                            //~
    bool fits = SharedMemoryFits(16 * 16 * 4, limits);   // true: 1024 bytes, of lavapipe's 32768
    CHECK(fits && limits.maxSharedMemorySize == 32768u);
    uint32_t reach = groups.x * 16 - 1;                  // 495: the last invocation's x; the star's 482 is inside
    CHECK(reach == 495u);
    WRONG("dispatch_rounds_down", reach == 479u);
}

// Step 16: the verdict's colours, and a check made in frame 0
TRACE(step16)
{
    Colour green = Colour::FromHex(0x2E9E5B);         // green: 46, 158, 91 over 255
    CHECK(green.r * 255.0f == 46.0f && green.g * 255.0f == 158.0f && green.b * 255.0f == 91.0f);
    Colour red = Colour::FromHex(0xD62828);           // red: 214, 40, 40 over 255
    CHECK(red.r * 255.0f == 214.0f && red.g * 255.0f == 40.0f && red.b * 255.0f == 40.0f);
    uint32_t unset = 0xFFFFFFFF;                      // the result in frame 0, before any reduction has run
    bool same = unset == Starfinder::Key(16383, 68726);   // false: a check in frame 0 would be red
    CHECK(!same);
}

// Step 17: the background
TRACE(step17)
{
    Colour background = Colour::FromHex(0x12141C);    // background: 18, 20, 28 over 255
    CHECK(background.r * 255.0f == 18.0f && background.g * 255.0f == 20.0f && background.b * 255.0f == 28.0f);
    VkClearValue clear = background.AsClearValue();   // clear.color.float32: 0.071, 0.078, 0.110, 1
    CHECK(Near(clear.color.float32[0], 0.071f, 0.0005f) && Near(clear.color.float32[1], 0.078f, 0.0005f) && Near(clear.color.float32[2], 0.110f, 0.0005f) && clear.color.float32[3] == 1.0f);
}

// Step 18: band 0's first two heights
TRACE(step18)
{
    const std::vector<uint32_t> heights = Heights();                           //~
    CpuRandom random(58);                               // the README's generator, seeded with --seed's default
    uint32_t h = 1 + random.Below(11);                  // 10: band 0 in column 0 (Below(11) gave 9)
    CHECK(h == 10u && heights[0u * 64u + 0u] == 10u);
    h = std::clamp(h + random.Below(3), 2u, 12u) - 1;   // 9: band 0 in column 1 (Below(3) gave 0: a step down)
    CHECK(h == 9u && heights[1u * 64u + 0u] == 9u);
}

TRACE(byhand_step18)
{
    CHECK(std::clamp(1u + 0u, 2u, 12u) - 1u == 1u);      // at 1, a step down: still 1
    CHECK(std::clamp(11u + 2u, 2u, 12u) - 1u == 11u);    // at 11, a step up: still 11
    CHECK(std::clamp(5u + 1u, 2u, 12u) - 1u == 5u);      // Below(3) gave 1: no change
    const std::vector<uint32_t> heights = Heights();
    uint32_t low = 100000u, high = 0u;
    for (uint32_t c = 0; c < 121u; ++c)
    {
        uint32_t t = 0u;
        for (uint32_t k = 0; k < 64u; ++k) t += heights[c * 64u + k];
        low = std::min(low, t); high = std::max(high, t);
    }
    CHECK(low == 312u && high == 404u);
    const Subgroups sg = LavapipeSubgroups();
    CHECK(sg.size == 8u && sg.minSize == 8u && sg.maxSize == 8u && 64u / sg.size == 8u);
    CHECK((sg.operations & VK_SUBGROUP_FEATURE_ARITHMETIC_BIT) != 0u && (sg.stages & VK_SHADER_STAGE_COMPUTE_BIT) != 0u);
}

// Step 19: one quad's four vertices, and the two buffers' sizes
TRACE(step19)
{
    uint32_t b0 = 52 * 65 + 40;      // 3420: column 52, band 40's lower edge
    CHECK(b0 == 3420u);
    uint32_t t0 = b0 + 1;            // 3421: its upper edge, which is band 41's lower edge
    CHECK(t0 == 3421u);
    uint32_t b1 = b0 + 65;           // 3485: the same lower edge, in column 53
    CHECK(b1 == 3485u && b1 == 53u * 65u + 40u);
    uint32_t t1 = b1 + 1;            // 3486
    CHECK(t1 == 3486u);
    size_t vertices = 121 * 65;      // 7865: 65 a column
    CHECK(vertices == 7865u && 7864u <= 65535u);
    size_t indices = 120 * 64 * 6;   // 46080: 6 a quad, 64 quads between each two neighbouring columns
    CHECK(indices == 46080u && 120u * 64u * 2u * 3u == indices);
}

TRACE(byhand_step19)
{
    CHECK(46080u * 2u == 92160u && 120u * 64u * 2u * 3u == 46080u);     // 16-bit indices: 92160 bytes
    CHECK(7865u * 2u * 4u == 62920u);                                   // the vertex buffer: two floats a vertex
}

// Step 20: band 9 of column 0, where its lower edge goes
TRACE(step20)
{
    const std::vector<uint32_t> heights = Heights();                                          //~
    uint32_t band = 1 * 8 + 1;                            // 9: lane 1 of subgroup 1, with subgroups of 8
    CHECK(band == 9u && heights[8] == 4u && heights[9] == 8u);
    uint32_t upToHere = 4 + 8;                            // 12: bands 8 and 9, subgroup 1's running total at lane 1
    CHECK(upToHere == heights[8] + heights[9]);
    uint32_t before = 10 + 3 + 2 + 8 + 1 + 10 + 6 + 5;    // 45: subgroup 0's total, bands 0 to 7
    uint32_t s0 = 0u; for (uint32_t k = 0; k < 8u; ++k) s0 += heights[k];                     //~
    CHECK(before == 45u && s0 == 45u);
    uint32_t lower = before + upToHere - 8;               // 49: band 9's own height, 8, taken off
    uint32_t under = 0u; for (uint32_t k = 0; k < 9u; ++k) under += heights[k];               //~
    CHECK(lower == 49u && under == 49u);
    float x = (16 + 4 * 0) / 256.0f - 1.0f;               // -0.9375: column 0, 16 pixels from the left
    CHECK(x == -0.9375f);
    float y = (488 - 49) / 256.0f - 1.0f;                 // 0.715: 439 pixels down
    CHECK(Near(y, 0.715f, 0.0005f));
}

TRACE(byhand_step20)
{
    const std::vector<uint32_t> h = Heights();
    auto under = [&](uint32_t c, uint32_t k) { uint32_t s = 0u; for (uint32_t i = 0; i < k; ++i) s += h[c * 64u + i]; return s; };
    CHECK(under(52u, 40u) == 219u && h[52u * 64u + 40u] == 11u && 488u - 219u == 269u && 488u - 230u == 258u);
    CHECK(under(3u, 64u) == 393u && 488u - 393u == 95u);
    CHECK(16u + 4u * 52u == 224u);
    // The inclusive total as the lower edge (run b01): band 0 starts at its own height, the baseline is bare.
    CHECK(488u - h[65u * 64u] == 477u && h[65u * 64u] == 11u);
}

TRACE(byhand_step21)
{
    // Run b22: column 120 keeps its zeros, clip (0, 0), the middle (256, 256); column 119 is at x = 492, y 488 and up.
    CHECK(16u + 4u * 119u == 492u && 16u + 4u * 120u == 496u && (0.0f + 1.0f) * 256.0f == 256.0f);
    // The last quads lie between x = 256 and 492; at x = 276 their lowest point is on (256, 256) to (492, 488).
    const float lowest = 256.0f + (276.0f - 256.0f) * (488.0f - 256.0f) / (492.0f - 256.0f);
    CHECK(lowest < 276.0f && lowest < 482.0f);
    // The other checked pixels are at x = 28 and 224 to 228: left of 256, outside those quads.
    CHECK(28u < 256u && 228u < 256u);
}

// Step 22: the colour of band 40
TRACE(step22)
{
    uint32_t band = std::min(3420u % 65u, 63u);   // 40: vertex 3420 is column 52's edge 40
    CHECK(band == 40u);
    float t = band / 63.0f * 3.0f;                // 1.905: between stop 1 (C2357F) and stop 2 (F28C28)
    CHECK(Near(t, 1.905f, 0.0005f));
    uint32_t i = std::min(uint32_t(t), 2u);       // 1
    CHECK(i == 1u);
    float r = 194 + (242 - 194) * (t - i);        // 237.4: stored as 237
    CHECK(Near(r, 237.4f, 0.05f) && Stored(r) == 237);
    float g = 53 + (140 - 53) * (t - i);          // 131.7: stored as 132
    CHECK(Near(g, 131.7f, 0.05f) && Stored(g) == 132);
    float b = 127 + (40 - 127) * (t - i);         // 48.3: stored as 48; band 40 is even, so not darkened
    CHECK(Near(b, 48.3f, 0.05f) && Stored(b) == 48);
}

TRACE(byhand_step22)
{
    // Band 63: t = 3, i = 2, the fraction 1: stop 3, FFE8A3, times 0.8 (63 is odd).
    CHECK(Stored(255.0f * 0.8f) == 204 && Stored(232.0f * 0.8f) == 186 && Stored(163.0f * 0.8f) == 130);
    CHECK(std::min(uint32_t(63.0f / 63.0f * 3.0f), 2u) == 2u);
    // Edge 64, the top: band 63's colour.
    CHECK(std::min(64u % 65u, 63u) == 63u && std::min(3444u % 65u, 63u) == 63u && 52u * 65u + 64u == 3444u);
    // Band 0: stop 0, 5A2A82.
    CHECK(Colour::FromHex(0x5A2A82).r * 255.0f == 90.0f && Colour::FromHex(0x5A2A82).b * 255.0f == 130.0f);
}

// Step 23: the index buffer, read as 16-bit and as 32-bit indices
TRACE(step23)
{
    size_t indexBytes = 46080 * sizeof(uint16_t);   // 92160: the index buffer
    CHECK(indexBytes == 92160u);
    size_t asUint32 = 46080 * 4;                    // 184320: what a draw of 32-bit indices would read
    CHECK(asUint32 == 184320u);
}
