// Lesson 56's traces, each with a check for every state its comments claim (frgtools/traces.py 56 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine, and include the answer's
// Postcard.hpp (for View) and Life.cpp (for Life::Step, a public static function) by their place in the bundle.
// Life.cpp's //@@ step markers keep two forms of one line, so the include is renders/answer-b/, the answer as after
// Step 20: `python3 C:/home/you/frgtools/unmark.py answer/b <dir>`, then Source/Life.cpp and Life.hpp copied there.
// The wrong versions of DispatchFor are renders/variants.py's, each one change to refimpl.cpp. What each app does when
// one of its own lines is wrong is measured by renders/appvariants.py, not here: the byhand_ traces check the
// arithmetic of those By-hand answers. LavapipeLimits() asks this machine's only Vulkan device, lavapipe.
#include <Common/Colour.hpp>
#include <Devices/Device.hpp>
#include <Pipelines/Compute.hpp>
#include <Presentation/FrameRing.hpp>
#include <Resources/Image.hpp>
#include <Resources/ImageView.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include "C:/tmp/bundle/lessons/56/answer/a/Source/Postcard.hpp"
#include "C:/tmp/bundle/lessons/56/renders/answer-b/Life.cpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using namespace FRG::Common;
using namespace FRG::Pipelines;
using namespace FRG::Presentation;
using namespace FRG::Resources;
using Apps::Life;
using Apps::Postcard;

static bool Near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }
static int Byte(float v) { return static_cast<int>(std::lround(v * 255.0f)); }   // as a UNORM byte, rounded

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

// The description App B's "images" step builds for the state.
static ImageDesc StateDesc()
{
    ImageDesc d;
    d.extent = {121u, 121u};
    d.format = VK_FORMAT_R32_UINT;
    d.arrayLayers = 2u;
    d.usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    return d;
}

static bool Alive(const std::vector<uint32_t>& b, uint32_t size, std::initializer_list<std::pair<uint32_t, uint32_t>> rc)
{
    size_t count = 0;
    for (uint32_t v : b) count += v != 0u;
    if (count != rc.size()) return false;
    for (auto [r, c] : rc) if (b[r * size + c] == 0u) return false;
    return true;
}

// =====================================================================================================================
// Step 8: the table's colour
TRACE(step8)
{
    Colour table = Colour::FromHex(0x2E3440);         // table: r 0.180, g 0.204, b 0.251, a 1: each byte over 255
    CHECK(Near(table.r, 0.180f, 0.0005f) && Near(table.g, 0.204f, 0.0005f) && Near(table.b, 0.251f, 0.0005f) && table.a == 1.0f);
    CHECK(Byte(table.r) == 46 && Byte(table.g) == 52 && Byte(table.b) == 64);
    VkClearColorValue clear = table.AsClearColor();   // clear.float32: 0.180, 0.204, 0.251, 1
    CHECK(clear.float32[0] == table.r && clear.float32[1] == table.g && clear.float32[2] == table.b && clear.float32[3] == 1.0f);
}

// Step 9: the View, as C++ lays it out
TRACE(step9)
{
    size_t bytes = sizeof(Postcard::View);                  // 96: the shader's block, byte for byte
    CHECK(bytes == 96u);
    CHECK(offsetof(Postcard::View, scale) == 8u && offsetof(Postcard::View, iterations) == 12u);
    size_t stops = offsetof(Postcard::View, stops);         // 16: where std430 puts the first vec4
    CHECK(stops == 16u);
    float scale = 3.2f / (1.0f * 480.0f);                   // 0.00667: plane units a pixel at --zoom 1
    CHECK(Near(scale, 0.00667f, 0.000005f));
    Colour second = Colour::FromHex(0x1F6E8C);              // second.g: 0.431, as stored (110 over 255)
    CHECK(Near(second.g, 0.431f, 0.0005f) && Byte(second.g) == 110);
    float light = SrgbToLinear(second.g);                   // 0.156: the amount of light that number stands for
    CHECK(Near(light, 0.156f, 0.0005f));
}

TRACE(byhand_step9)
{
    CHECK(Near(3.2f / (2.0f * 480.0f), 0.00333f, 0.000005f));                // --zoom 2
    struct WithVec3 { glm::vec2 centre; float scale; uint32_t iterations; glm::vec3 stops[5]; };
    CHECK(offsetof(WithVec3, stops) + sizeof(glm::vec3) == 28u);             // stop 1 in C++
    CHECK(16u + 1u * 16u == 32u);                                            // stop 1 in std430: vec3 array stride 16
}

// Step 10: column 300 of the strip
TRACE(step10)
{
    float t = 300.0f / 480.0f;                          // 0.625: column 300 of the strip
    CHECK(t == 0.625f);
    float along = t * 4.0f;                             // 2.5: piece 2, half-way from stop 2 to stop 3
    CHECK(along == 2.5f && static_cast<int>(along) == 2);
    float g2 = SrgbToLinear(227.0f / 255.0f);           // 0.768: stop 2's green (F2E3B3) as light
    CHECK(Near(g2, 0.768f, 0.0005f) && Colour::FromHex(0xF2E3B3).g == 227.0f / 255.0f);
    float g3 = SrgbToLinear(157.0f / 255.0f);           // 0.337: stop 3's green (F29D35) as light
    CHECK(Near(g3, 0.337f, 0.0005f) && Colour::FromHex(0xF29D35).g == 157.0f / 255.0f);
    float mixed = g2 + (g3 - g2) * 0.5f;                // 0.553: half-way, in light
    CHECK(Near(mixed, 0.553f, 0.0005f));
    float stored = LinearToSrgb(mixed) * 255.0f;        // 196: the green the card stores
    CHECK(std::lround(stored) == 196);
}

// Red and blue of column 300; the last column; the By-hand answers of Step 10.
static int Strip(float t, int channel)
{
    const uint32_t hex[5] = {0x0B1E3F, 0x1F6E8C, 0xF2E3B3, 0xF29D35, 0xB23A1E};
    auto lin = [&](int i) { const Colour c = Colour::FromHex(hex[i]); return SrgbToLinear(channel == 0 ? c.r : channel == 1 ? c.g : c.b); };
    const float x = std::fmin(std::fmax(t, 0.0f), 1.0f) * 4.0f;
    const int i = std::min(static_cast<int>(x), 3);
    const float f = x - static_cast<float>(i);
    return static_cast<int>(std::lround(LinearToSrgb(lin(i) + (lin(i + 1) - lin(i)) * f) * 255.0f));
}
TRACE(byhand_step10)
{
    CHECK(Strip(0.625f, 0) == 242 && Strip(0.625f, 1) == 196 && Strip(0.625f, 2) == 135);    // 242, 196, 135
    CHECK(Strip(1.0f, 0) == 178 && Strip(1.0f, 1) == 58 && Strip(1.0f, 2) == 30);            // the last column: stop 4
    CHECK(120.0f / 480.0f == 0.25f && Strip(0.25f, 0) == 31 && Strip(0.25f, 1) == 110 && Strip(0.25f, 2) == 140);
    CHECK(Near(480.0f / 481.0f, 0.998f, 0.0005f));
    int zeros = 0;                                                                             // in integers, every column
    for (int column = 0; column <= 480; ++column) zeros += (column / 480 == 0) ? 1 : 0;
    CHECK(zeros == 480 && 480 / 480 == 1);                                                     // 0 for columns 0 to 479, 1 at 480
    CHECK((227 + 157) / 2 == 192);                                                             // mixed as stored numbers
}

// Step 11: the card's groups
TRACE(step11)
{
    ComputeLimits limits = LavapipeLimits();                                         //~
    CHECK(limits.maxWorkGroupCount[0] == 65535u && limits.maxWorkGroupSize[0] == 1024u && limits.maxWorkGroupInvocations == 1024u);
    DispatchSize groups = DispatchFor({481, 321, 1}, {8, 8, 1});                  // groups: 61 x 41 x 1
    CHECK(groups.x == 61u && groups.y == 41u && groups.z == 1u);
    WRONG("dispatch_rounds_down", groups.x == 60u && groups.y == 40u);
    std::vector<std::string> problems = ValidateDispatch(groups, {8, 8, 1}, limits);  // empty: inside every limit
    CHECK(problems.empty());
}

// Step 12: where the card lands
TRACE(step12)
{
    int32_t x0 = (512 - 481) / 2;              // 15: the card's left edge on the target
    CHECK(x0 == 15);
    int32_t y0 = (512 - 321) / 2;              // 95: its top edge
    CHECK(y0 == 95);
    int32_t tx = x0 + 300, ty = y0 + 148;      // (315, 243): card pixel (300, 148), where a check reads it
    CHECK(tx == 315 && ty == 243);
}

// The escape count of a point c of the real axis, as the README's loop runs it (|z|^2 past 256^2, at most 200 steps).
static uint32_t Escape(float cx, float cy)
{
    float zx = 0.0f, zy = 0.0f;
    uint32_t n = 0u;
    while (n < 200u && zx * zx + zy * zy <= 256.0f * 256.0f)
    {
        const float nx = zx * zx - zy * zy + cx;
        zy = 2.0f * zx * zy + cy;
        zx = nx;
        ++n;
    }
    return n;
}

// Step 13: the two points the checks read
TRACE(step13)
{
    float scale = 3.2f / 480.0f;                        // 0.00667 plane units a pixel
    CHECK(Near(scale, 0.00667f, 0.000005f));
    float inside = -0.6f + (300.0f - 240.0f) * scale;   // -0.2: card pixel (300, 148), in the main cardioid
    CHECK(Near(inside, -0.2f, 0.00001f) && Escape(inside, 0.0f) == 200u);
    float needle = -0.6f + (45.0f - 240.0f) * scale;    // -1.9: card pixel (45, 148), on the needle
    CHECK(Near(needle, -1.9f, 0.00001f) && Escape(needle, 0.0f) == 200u);
}

TRACE(byhand_step13)
{
    const float scale = 3.2f / 480.0f;
    const float fromPixel = -0.6f + 300.0f * scale, mirrored = -0.6f + 195.0f * scale;
    CHECK(Near(fromPixel, 1.4f, 0.00001f) && Escape(fromPixel, 0.0f) < 10u);   // escapes within a few steps
    CHECK(Near(mirrored, 0.7f, 0.00001f) && Escape(mirrored, 0.0f) < 10u);
    CHECK(Near(-1.9f * -1.9f, 3.61f, 0.00001f));                                // |z|^2 after the first step
    CHECK(Near((240.0f - 240.0f) * scale, 0.0f, 0.0f) && 481 - 1 == 2 * 240 && 297 - 1 == 2 * 148);
}

// Step 14: the grey
TRACE(step14)
{
    Colour grey = Colour::FromHex(0x4C566A);          // grey: 76, 86, 106 over 255
    CHECK(Byte(grey.r) == 76 && Byte(grey.g) == 86 && Byte(grey.b) == 106);
}

// Step 15: a view of one layer, and one of two
TRACE(step15)
{
    ImageDesc state = StateDesc();                                           //~
    ImageViewDesc layer1;                                     // layer1: 2D, level 0, layer 0 (the defaults)
    CHECK(layer1.type == VK_IMAGE_VIEW_TYPE_2D && layer1.range.baseMipLevel == 0u && layer1.range.levelCount == 1u && layer1.range.baseArrayLayer == 0u && layer1.range.layerCount == 1u);
    layer1.range.baseArrayLayer = 1u;                         // layer1: 2D, level 0, layer 1
    std::vector<std::string> ok = ImageViewProblems(state, layer1, {});      // empty: a 2D view of one layer
    CHECK(ok.empty());
    ImageViewDesc both = layer1;
    both.range = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 2u};                // both: 2D, layers 0 and 1
    std::vector<std::string> two = ImageViewProblems(state, both, {});       // one problem: a 2D view sees one layer
    for (const std::string& s : two) std::printf("  step15 problem: %s\n", s.c_str());   //~
    CHECK(two.size() == 1u && two[0] == "a 2D view sees one layer, not 2 (VUID-VkImageViewCreateInfo-imageViewType-04973)");
}

TRACE(byhand_step15)
{
    ImageViewDesc arrayView;                                   // a 2D_ARRAY view of one layer: a valid view
    arrayView.type = VK_IMAGE_VIEW_TYPE_2D_ARRAY;
    CHECK(ImageViewProblems(StateDesc(), arrayView, {}).empty());
    CHECK(121 * 4 == 484);
}

// Step 16: Life::Step, in the middle and against the top edge
TRACE(step16)
{
    std::vector<uint32_t> board(5 * 5, 0u);
    board[2 * 5 + 1] = board[2 * 5 + 2] = board[2 * 5 + 3] = 1u;   // row 2, columns 1 to 3, each age 1
    std::vector<uint32_t> next = Life::Step(board, 5);              // column 2, rows 1 to 3: ages 1, 2, 1
    CHECK(Alive(next, 5, {{1, 2}, {2, 2}, {3, 2}}) && next[1 * 5 + 2] == 1u && next[2 * 5 + 2] == 2u && next[3 * 5 + 2] == 1u);
    std::vector<uint32_t> top(5 * 5, 0u);
    top[0 * 5 + 1] = top[0 * 5 + 2] = top[0 * 5 + 3] = 1u;          // row 0, columns 1 to 3
    std::vector<uint32_t> wrapped = Life::Step(top, 5);             // column 2, rows 4, 0 and 1: row 4 is above row 0
    CHECK(Alive(wrapped, 5, {{4, 2}, {0, 2}, {1, 2}}));
}

// A Step that counts no neighbour past an edge: the By-hand question's wrong version, written here to check its answer.
static std::vector<uint32_t> PlaneStep(const std::vector<uint32_t>& now, int size)
{
    std::vector<uint32_t> next(now.size(), 0u);
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x)
        {
            int n = 0;
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx)
                    if ((dx || dy) && y + dy >= 0 && y + dy < size && x + dx >= 0 && x + dx < size)
                        n += now[(y + dy) * size + x + dx] != 0u;
            const uint32_t age = now[y * size + x];
            next[y * size + x] = age ? (n == 2 || n == 3 ? age + 1u : 0u) : (n == 3 ? 1u : 0u);
        }
    return next;
}
TRACE(byhand_step16)
{
    std::vector<uint32_t> top(5 * 5, 0u);
    top[1] = top[2] = top[3] = 1u;
    CHECK(PlaneStep(top, 5)[4 * 5 + 2] == 0u && Life::Step(top, 5)[4 * 5 + 2] == 1u);
    CHECK((0u + 121u - 1u) % 121u == 120u);
}

// Step 17: the torus in integers
TRACE(step17)
{
    int left = (0 + -1 + 121) % 121;       // 120: the neighbour left of column 0 is column 120
    CHECK(left == 120);
    int right = (120 + 1 + 121) % 121;     // 0: the neighbour right of column 120 is column 0
    CHECK(right == 0);
}

TRACE(byhand_step17)
{
    std::vector<uint32_t> b(5 * 5, 0u);
    b[2 * 5 + 2] = 5u;                                   // a cell of age 5
    b[1 * 5 + 1] = b[1 * 5 + 2] = b[1 * 5 + 3] = 1u;     // with 3 live neighbours
    CHECK(Life::Step(b, 5)[2 * 5 + 2] == 6u);
}

// Step 18: the board's groups
TRACE(step18)
{
    DispatchSize board = DispatchFor({121, 121, 1}, {8, 8, 1});   // board: 16 x 16 x 1
    CHECK(board.x == 16u && board.y == 16u && board.z == 1u);
    WRONG("dispatch_rounds_down", board.x == 15u && board.y == 15u);
}

// Step 19: the slot of a frame, and the board's corner
TRACE(step19)
{
    FrameRing ring(2);
    uint32_t first = ring.SlotFor(0);       // 0: frame 0 binds set 0, reads layer 0, generation 0
    CHECK(first == 0u);
    uint32_t second = ring.SlotFor(1);      // 1: frame 1 reads layer 1, which frame 0 wrote
    CHECK(second == 1u);
    uint32_t last = ring.SlotFor(64);       // 0: frame 64 reads generation 64, in layer 0
    CHECK(last == 0u);
    int32_t corner = (512 - 121 * 4) / 2;   // 14: the board, blitted four times its size, starts at (14, 14)
    CHECK(corner == 14);
}

TRACE(byhand_step19)
{
    CHECK(14 + 4 * 120 <= 495 && 495 <= 14 + 4 * 120 + 3 && 14 + 4 * 29 <= 131 && 131 <= 14 + 4 * 29 + 3);
    CHECK(FrameRing(2).SlotFor(0u + 1u) == 1u);          // SlotFor(index + 1) at frame 0: layer 1
}

// Step 20: the verdict's colours
TRACE(step20)
{
    Colour match = Colour::FromHex(0x2E9E5B);      // match: 46, 158, 91 over 255, green
    CHECK(Byte(match.r) == 46 && Byte(match.g) == 158 && Byte(match.b) == 91);
    Colour mismatch = Colour::FromHex(0xD62828);   // mismatch: 214, 40, 40 over 255, red
    CHECK(Byte(mismatch.r) == 214 && Byte(mismatch.g) == 40 && Byte(mismatch.b) == 40);
}
