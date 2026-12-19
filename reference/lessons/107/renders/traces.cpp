// Lesson 107's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 107 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Common::Colour,
// Common::CpuRandom, Lesson 93's ValidateGeneratedDraws) and work the apps' arithmetic as the READMEs and the answer
// give it (the card, the three rules of check.comp, the objects and the generator's three phases, the shapes' corners,
// the fireflies, meadow.frag's light, the callback's reading of a line, the markers). What the apps do with each
// mistake is measured by renders/appvariants.py, not here: the byhand_ traces check the arithmetic of the By-hand
// answers and the @question numbers.
#include <Common/Colour.hpp>
#include <Common/CpuRandom.hpp>
#include <GpuDriven/DrawGeneration.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }

// The apps' public types, as the answer's Inspector.hpp and Fireflies.hpp declare them (Push as after Step 16).
struct Inspector
{
    enum class Mistake : uint32_t { None, Count, Late };
    template <uint32_t Room>
    struct Draws
    {
        uint32_t              commandCount, listSize, objectCount, pad;
        VkDrawIndirectCommand cmd[8];
        uint32_t              instances[Room];
    };
    struct Object
    {
        glm::vec2 centre;
        float     radius;
        uint32_t  mesh;
    };
    struct Region
    {
        glm::vec2 lo, hi;
        uint32_t  mistake;
    };
};
struct Fireflies
{
    struct Firefly
    {
        glm::vec2 position;
        float     power;
        float     phase;
        glm::vec3 colour;
        float     unused;
    };
    struct Push
    {
        VkDeviceAddress fireflies;
        uint32_t        count;
        float           time;
        uint32_t        guard;
    };
    struct Report
    {
        int      x, y;
        uint32_t firefly;
        float    r2;
    };
};

// ---- App A: the README's test card, and check.comp's three rules on the CPU ----
constexpr Inspector::Draws<24> kCard{
    8u, 20u, 64u, 0u,
    {{6u, 4u, 0u, 0u}, {6u, 3u, 0u, 4u}, {6u, 5u, 0u, 15u}, {6u, 0u, 0u, 25u},
     {6u, 4u, 0u, 18u}, {6u, 0u, 0u, 10u}, {6u, 3u, 0u, 9u}, {6u, 2u, 0u, 5u}},
    {3u, 17u, 22u, 40u, 5u, 9u, 11u, 30u, 31u, 2u, 70u, 44u, 50u, 51u, 52u, 60u, 61u, 62u, 63u, 12u,
     0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu}};

template <uint32_t R>
static bool RangeOk(const Inspector::Draws<R>& d, uint32_t c, bool strict = false)
{
    const VkDrawIndirectCommand& k = d.cmd[c];
    if (k.instanceCount == 0u) return true;
    return strict ? k.firstInstance + k.instanceCount < d.listSize : k.firstInstance + k.instanceCount <= d.listSize;
}
template <uint32_t R>
static bool OverlapOk(const Inspector::Draws<R>& d, uint32_t c)
{
    const VkDrawIndirectCommand& k = d.cmd[c];
    if (k.instanceCount == 0u) return true;
    for (uint32_t o = 0; o < d.commandCount; ++o)
    {
        const VkDrawIndirectCommand& m = d.cmd[o];
        if (o != c && m.instanceCount != 0u && k.firstInstance < m.firstInstance + m.instanceCount &&
            m.firstInstance < k.firstInstance + k.instanceCount)
            return false;
    }
    return true;
}
template <uint32_t R>
static bool IdsOk(const Inspector::Draws<R>& d, uint32_t c, uint32_t* read = nullptr)
{
    const VkDrawIndirectCommand& k = d.cmd[c];
    const uint32_t end = std::min(k.firstInstance + k.instanceCount, d.listSize);
    uint32_t n = 0;
    bool ok = true;
    for (uint32_t i = k.firstInstance; i < end; ++i, ++n)
        if (d.instances[i] >= d.objectCount) ok = false;
    if (read) *read = n;
    return ok;
}
// The report as letters, a row a string, as renders/make.out prints it: G fine, R range or verdict, Y overlap, M ids.
template <uint32_t R>
static std::array<std::string, 4> Report(const Inspector::Draws<R>& d, bool strict = false)
{
    std::array<std::string, 4> rows;
    for (uint32_t c = 0; c < 8u; ++c)
    {
        const bool range = RangeOk(d, c, strict), overlap = OverlapOk(d, c), ids = IdsOk(d, c);
        rows[0] += range && overlap && ids ? 'G' : 'R';
        rows[1] += range ? 'G' : 'R';
        rows[2] += overlap ? 'G' : 'Y';
        rows[3] += ids ? 'G' : 'M';
    }
    return rows;
}

// ---- App A: the objects, the cull, and the generator's three phases on the CPU ----
constexpr std::array<uint32_t, 5> kSides{3u, 4u, 5u, 6u, 8u};
static Inspector::Object ObjectAt(uint32_t i)
{
    const uint32_t column = i % 8u, row = i / 8u;
    constexpr std::array<uint32_t, 4> inner{0u, 1u, 3u, 4u};
    const bool edge = column == 0u || column == 7u || row == 0u || row == 7u;
    return {{24.f + 48.f * static_cast<float>(column), 24.f + 48.f * static_cast<float>(row)}, 21.f,
            edge ? 2u : inner[(column + 2u * row) % 4u]};
}
static bool Visible(const Inspector::Object& o)
{
    const glm::vec2 nearest = glm::clamp(o.centre, glm::vec2(88.f), glm::vec2(296.f));
    return glm::distance(o.centre, nearest) <= o.radius;
}
static bool VisibleCentreOnly(const Inspector::Object& o)   // run a20's test: the centre alone
{
    return o.centre.x >= 88.f && o.centre.x <= 296.f && o.centre.y >= 88.f && o.centre.y <= 296.f;
}
static bool VisibleGrown(const Inspector::Object& o)        // run a21's test: the window grown by the radius
{
    return o.centre.x >= 88.f - o.radius && o.centre.x <= 296.f + o.radius && o.centre.y >= 88.f - o.radius &&
           o.centre.y <= 296.f + o.radius;
}
static std::array<uint32_t, 5> CountKept()
{
    std::array<uint32_t, 5> counts{};
    for (uint32_t i = 0; i < 64u; ++i)
        if (Visible(ObjectAt(i)))
            ++counts[ObjectAt(i).mesh];
    return counts;
}
static GpuDriven::MeshRange RangeOf(uint32_t m)
{
    GpuDriven::MeshRange range{0u, 3u * kSides[m]};
    for (uint32_t k = 0; k < m; ++k)
        range.firstVertex += 3u * kSides[k];
    return range;
}
// What generate.comp writes, its objects placed in their order of number (on the GPU the order within a range is the
// GPU's; which objects a range holds is the same).
static Inspector::Draws<64> Generated(Inspector::Mistake mistake)
{
    Inspector::Draws<64> d{};
    std::fill(std::begin(d.instances), std::end(d.instances), 0xFFFFFFFFu);
    const std::array<uint32_t, 5> counts = CountKept();
    std::array<uint32_t, 5> cursor{};
    uint32_t run = 0;
    for (uint32_t m = 0; m < 5u; ++m)
    {
        const uint32_t first = mistake == Inspector::Mistake::Late ? run + counts[m] : run;
        const uint32_t count = mistake == Inspector::Mistake::Count && m == 1u ? counts[m] + 1u : counts[m];
        d.cmd[m] = {RangeOf(m).vertexCount, count, RangeOf(m).firstVertex, first};
        cursor[m] = first;
        run += counts[m];
    }
    d.commandCount = 5u;
    d.listSize = run;
    d.objectCount = 64u;
    for (uint32_t i = 0; i < 64u; ++i)
        if (Visible(ObjectAt(i)))
            d.instances[cursor[ObjectAt(i).mesh]++] = i;
    return d;
}
// What ReadBack hands Lesson 93's check: the header's counts of commands and slots, never past the buffer.
static GpuDriven::GeneratedDraws ReadOf(const Inspector::Draws<64>& left, uint32_t slots = 0u)
{
    GpuDriven::GeneratedDraws draws;
    draws.commands.assign(left.cmd, left.cmd + std::min(left.commandCount, 8u));
    draws.instances.assign(left.instances, left.instances + (slots ? slots : std::min(left.listSize, 64u)));
    return draws;
}
static std::vector<uint32_t> VisibleObjects(bool (*test)(const Inspector::Object&) = Visible)
{
    std::vector<uint32_t> v;
    for (uint32_t i = 0; i < 64u; ++i)
        if (test(ObjectAt(i)))
            v.push_back(i);
    return v;
}
static std::vector<uint32_t> MeshOfEach()
{
    std::vector<uint32_t> v;
    for (uint32_t i = 0; i < 64u; ++i)
        v.push_back(ObjectAt(i).mesh);
    return v;
}
static std::vector<GpuDriven::MeshRange> Ranges()
{
    std::vector<GpuDriven::MeshRange> v;
    for (uint32_t m = 0; m < 5u; ++m)
        v.push_back(RangeOf(m));
    return v;
}

// ---- App B: the README's fireflies, and meadow.frag's light ----
constexpr std::array<glm::vec3, 4> kPalette{{{1.00f, 0.85f, 0.30f}, {0.70f, 1.00f, 0.35f},
                                             {1.00f, 0.60f, 0.20f}, {0.45f, 0.95f, 1.00f}}};
static std::array<Fireflies::Firefly, 48> MakeFireflies(uint32_t seed)
{
    Common::CpuRandom random(seed);
    std::array<Fireflies::Firefly, 48> all{};
    for (uint32_t k = 0; k < 48u; ++k)
    {
        const float x = 24.f + 0.25f * static_cast<float>(random.Below(1856u));
        const float y = 24.f + 0.25f * static_cast<float>(random.Below(1856u));
        const glm::vec3 colour = kPalette[random.Below(4u)];
        const float power = 30.f + 10.f * static_cast<float>(random.Below(8u));
        all[k] = {{x, y}, power, 0.37f * static_cast<float>(k), colour, 0.f};
    }
    return all;
}
static glm::vec3 Light(glm::vec2 frag, float time)
{
    const std::array<Fireflies::Firefly, 48> all = MakeFireflies(110u);
    glm::vec3 light = glm::mix(glm::vec3(0.010f, 0.020f, 0.045f), glm::vec3(0.020f, 0.050f, 0.040f), frag.y / 512.f);
    for (const Fireflies::Firefly& f : all)
    {
        const glm::vec2 d = frag - f.position;
        const float pulse = 0.7f + 0.3f * std::sin(f.phase + 0.35f * time);
        light += f.colour * (f.power * pulse / glm::dot(d, d));
    }
    return light / (1.f + light);
}
static bool OnCentre(float v) { return v - std::floor(v) == 0.5f; }

// =====================================================================================================================

TRACE(step7)
{
    VkClearColorValue night = Common::Colour::FromHex(0x0B1622u).AsClearColor();  // 0.043, 0.086, 0.133, 1: each byte over 255
    CHECK(Near(night.float32[0], 11.0 / 255, 1e-6) && Near(night.float32[1], 22.0 / 255, 1e-6));
    CHECK(Near(night.float32[2], 34.0 / 255, 1e-6) && night.float32[3] == 1.f);
    CHECK(Near(night.float32[0], 0.043, 0.0005) && Near(night.float32[1], 0.086, 0.0005) && Near(night.float32[2], 0.133, 0.0005));
    VkClearRect window{{{64 + 88, 88}, {208u, 208u}}, 0u, 1u};                    // from (152, 88), 208 x 208, layer 0, 1 layer
    CHECK(window.rect.offset.x == 152 && window.rect.offset.y == 88 && window.rect.extent.width == 208u);
    CHECK(window.rect.extent.height == 208u && window.baseArrayLayer == 0u && window.layerCount == 1u);
    CHECK(296 - 88 == 208);
    uint32_t pushed = static_cast<uint32_t>(Inspector::Mistake::Count);           // 1: what the generator is pushed for count
    CHECK(pushed == 1u && static_cast<uint32_t>(Inspector::Mistake::None) == 0u);
    CHECK(static_cast<uint32_t>(Inspector::Mistake::Late) == 2u);
}

TRACE(byhand_step7)
{
    // the water's last column and row on a target of 512: inside the render area
    CHECK(152 + 208 - 1 == 359 && 88 + 208 - 1 == 295 && 359 < 512);
}

TRACE(step8)
{
    Inspector::Draws<24> card = kCard;   // 8 commands, a list of 20 in room for 24, 64 objects: the README's card
    CHECK(card.commandCount == 8u && card.listSize == 20u && card.objectCount == 64u);
    size_t bytes = sizeof(card);         // 240: 16 + 8 x 16 + 24 x 4
    CHECK(bytes == 240u && 16 + 8 * 16 + 24 * 4 == 240);
    bool range2 = RangeOk(card, 2);      // true: 15 + 5 = 20 ends at the list's end, inside it
    CHECK(range2 && card.cmd[2].firstInstance + card.cmd[2].instanceCount == 20u);
    bool range4 = RangeOk(card, 4);      // false: 18 + 4 = 22, past the list's 20
    CHECK(!range4 && card.cmd[4].firstInstance + card.cmd[4].instanceCount == 22u);
    bool range3 = RangeOk(card, 3);      // true: empty, though it starts at 25
    CHECK(range3 && card.cmd[3].instanceCount == 0u && card.cmd[3].firstInstance == 25u);
    bool touch = OverlapOk(card, 0);     // true: it ends at 4, where command 1 starts: they only touch
    CHECK(touch && card.cmd[0].firstInstance + card.cmd[0].instanceCount == 4u && card.cmd[1].firstInstance == 4u && card.cmd[1].firstInstance + card.cmd[1].instanceCount == 7u);
    bool shared = OverlapOk(card, 1);    // false: command 7, slots 5 and 6, shares both with it
    CHECK(!shared && !OverlapOk(card, 7) && card.cmd[7].firstInstance == 5u && card.cmd[7].instanceCount == 2u);
    bool inside = OverlapOk(card, 6);    // true: command 5 starts at 10, inside its slots 9 to 11, but is empty
    CHECK(inside && card.cmd[5].firstInstance == 10u && card.cmd[5].instanceCount == 0u && card.cmd[6].firstInstance == 9u && card.cmd[6].firstInstance + card.cmd[6].instanceCount - 1u == 11u);
    CHECK(OverlapOk(card, 5));
    bool past = IdsOk(card, 4);          // true: slots 18 and 19 are read; 20 and 21 are past the list
    CHECK(past);
    bool named = IdsOk(card, 6);         // false: slot 10 holds 70, and there are 64 objects
    CHECK(!named && card.instances[10] == 70u);
}

TRACE(byhand_step8)
{
    // the report worked out on the CPU is renders/make.out's lines 4 to 7
    const std::array<std::string, 4> report = Report(kCard);
    CHECK(report[0] == "GRRGRGRR" && report[1] == "GGGGRGGG" && report[2] == "GYYGYGGY" && report[3] == "GGGGGGMG");
    // @question 7: command 7's range ends at 7
    CHECK(kCard.cmd[7].firstInstance + kCard.cmd[7].instanceCount == 7u);
    // @question 11: pixels of the card's report that are not green
    int notGreen = 0;
    for (const std::string& row : report)
        notGreen += static_cast<int>(std::count_if(row.begin(), row.end(), [](char c) { return c != 'G'; }));
    CHECK(notGreen == 11);
    // @question 2: with < for <=, command 2's range turns red (command 4's was already); make.out's case 2
    const std::array<std::string, 4> strict = Report(kCard, true);
    CHECK(strict[1] == "GGRGRGGG");
    // @question 2: the ids rule reads 2 slots of command 4
    uint32_t read = 0;
    IdsOk(kCard, 4, &read);
    CHECK(read == 2u);
    // the five that fail: 1, 2, 4, 6, 7
    CHECK(report[0][1] == 'R' && report[0][2] == 'R' && report[0][4] == 'R' && report[0][6] == 'R' && report[0][7] == 'R');
    // a tile is 24: 8 x 4 pixels onto 192 x 96 from (40, 400)
    CHECK(8 * 24 == 192 && 4 * 24 == 96 && 40 + 192 == 232 && 400 + 96 == 496);
    CHECK(offsetof(Inspector::Draws<24>, cmd) == 16u && offsetof(Inspector::Draws<24>, instances) == 144u);
}

TRACE(step9)
{
    Inspector::Object kept = ObjectAt(25);                     // column 1, row 3: centre (72, 168), radius 21, mesh 4
    CHECK(kept.centre == glm::vec2(72.f, 168.f) && kept.radius == 21.f && kept.mesh == 4u);
    glm::vec2 nearest = glm::clamp(kept.centre, glm::vec2(88.f), glm::vec2(296.f));  // (88, 168): on the window's left edge
    CHECK(nearest == glm::vec2(88.f, 168.f));
    float gap = glm::distance(kept.centre, nearest);           // 16: at most 21, so object 25 is drawn
    CHECK(gap == 16.f && Visible(kept));
    Inspector::Object corner = ObjectAt(9);                    // column 1, row 1: centre (72, 72)
    CHECK(corner.centre == glm::vec2(72.f, 72.f));
    float off = glm::distance(corner.centre, glm::clamp(corner.centre, glm::vec2(88.f), glm::vec2(296.f)));  // 22.6: culled
    CHECK(Near(off, 22.6, 0.05) && !Visible(corner));
    std::array<uint32_t, 5> counts = CountKept();              // 8, 8, 0, 8, 8: 32 objects kept, no pentagon
    CHECK(counts == (std::array<uint32_t, 5>{8u, 8u, 0u, 8u, 8u}));
}

TRACE(byhand_step9)
{
    const Inspector::Draws<64> none = Generated(Inspector::Mistake::None);
    // @question 16: mesh 3's first instance; mesh 2's is 16 too, an empty range
    CHECK(none.cmd[3].firstInstance == 16u && none.cmd[2].firstInstance == 16u && none.cmd[2].instanceCount == 0u);
    CHECK(none.cmd[0].firstInstance == 0u && none.cmd[1].firstInstance == 8u && none.cmd[4].firstInstance == 24u);
    // @question 32: the list's size
    CHECK(none.listSize == 32u && none.commandCount == 5u && none.objectCount == 64u);
    // @question 17: with count, command 1 ends at 17
    const Inspector::Draws<64> count = Generated(Inspector::Mistake::Count);
    CHECK(count.cmd[1].firstInstance + count.cmd[1].instanceCount == 17u && count.cmd[3].firstInstance == 16u);
    // @question 32: with late, command 4 starts at 32, the list's end
    const Inspector::Draws<64> late = Generated(Inspector::Mistake::Late);
    CHECK(late.cmd[4].firstInstance == 32u && late.listSize == 32u);
    // @question 3: object 28 is a hexagon
    CHECK(ObjectAt(28).mesh == 3u);
    // the draws' bytes, the objects' and the push block's
    CHECK(sizeof(Inspector::Draws<64>) == 400u && sizeof(Inspector::Object) == 16u && sizeof(Inspector::Region) == 20u);
    // a slot never written names no object: after the list, 0xFFFFFFFF
    CHECK(none.instances[32] == 0xFFFFFFFFu);
    // run a20, the centre alone: object 25 (centre 16 left of the window) is lost
    CHECK(Visible(ObjectAt(25)) && !VisibleCentreOnly(ObjectAt(25)));
    // run a21, the window grown by the radius: object 9 (22.6 from the window) is kept
    CHECK(!Visible(ObjectAt(9)) && VisibleGrown(ObjectAt(9)));
    // the pentagons keep to the outer ring, so none is visible
    for (uint32_t i = 0; i < 64u; ++i)
        CHECK(!(ObjectAt(i).mesh == 2u && Visible(ObjectAt(i))));
}

TRACE(step10)
{
    Inspector::Draws<64> live = Generated(Inspector::Mistake::Count);  // what the generator writes for --mistake count
    VkDrawIndirectCommand one = live.cmd[1];                           // 9 instances from 8: its range ends at 17
    CHECK(one.instanceCount == 9u && one.firstInstance == 8u);
    VkDrawIndirectCommand three = live.cmd[3];                         // 8 instances from 16: slot 16 is in both
    CHECK(three.instanceCount == 8u && three.firstInstance == 16u);
    bool overlap1 = OverlapOk(live, 1);                                // false: command 1's overlap yellow, its verdict red
    CHECK(!overlap1 && !OverlapOk(live, 3));
    bool overlap2 = OverlapOk(live, 2);                                // true: command 2 is empty, though it starts at 16
    CHECK(overlap2 && live.cmd[2].instanceCount == 0u && live.cmd[2].firstInstance == 16u);
    bool range4 = RangeOk(live, 4);                                    // true: 24 + 8 = 32, the list's end
    CHECK(range4 && live.cmd[4].firstInstance + live.cmd[4].instanceCount == 32u && live.listSize == 32u);
}

TRACE(byhand_step10)
{
    // the live report with --mistake count: commands 1 and 3 red verdicts, the rest green
    const std::array<std::string, 4> report = Report(Generated(Inspector::Mistake::Count));
    CHECK(report[0].substr(0, 5) == "GRGRG" && report[2].substr(0, 5) == "GYGYG" && report[1].substr(0, 5) == "GGGGG");
    // with no mistake, every tile of the live report green
    const std::array<std::string, 4> none = Report(Generated(Inspector::Mistake::None));
    CHECK(none[0].substr(0, 5) == "GGGGG" && none[2].substr(0, 5) == "GGGGG");
    // with late: command 4 runs past the list, red
    const std::array<std::string, 4> late = Report(Generated(Inspector::Mistake::Late));
    CHECK(late[1][4] == 'R' && late[0][4] == 'R');
}

TRACE(step11)
{
    uint32_t hexagon = 3 * 6;                                     // 18 vertices: a fan of six triangles
    CHECK(hexagon == RangeOf(3).vertexCount);
    uint32_t from = 3 * (3 + 4 + 5);                              // 36: after the triangle's 9, the square's 12, the pentagon's 15
    CHECK(from == RangeOf(3).firstVertex && RangeOf(0).vertexCount == 9u && RangeOf(4).firstVertex == 54u);
    Inspector::Object o = ObjectAt(28);                           // centre (216, 168), radius 21, mesh 3: a hexagon
    CHECK(o.centre == glm::vec2(216.f, 168.f) && o.radius == 21.f && o.mesh == 3u);
    glm::vec2 top = o.centre + o.radius * glm::vec2(0.f, -1.f);   // (216, 147): corner 0, straight up, with no turn
    CHECK(top == glm::vec2(216.f, 147.f));
    glm::vec2 clip = top / 192.f - 1.f;                           // (0.125, -0.234): in the field's own viewport
    CHECK(Near(clip.x, 0.125, 1e-6) && Near(clip.y, -0.234375, 1e-6));
    size_t offset = offsetof(Inspector::Draws<64>, cmd);          // 16: the first command, past the header
    CHECK(offset == 16u && sizeof(VkDrawIndirectCommand) == 16u);
}

TRACE(byhand_step11)
{
    // the hexagon on the target: the field starts at x 64; the check reads object 28's middle at (88 + 48 x 4, 24 + 48 x 3)
    CHECK(64 + 216 == 280 && 88 + 48 * 4 == 280 && 24 + 48 * 3 == 168);
    // frame 1's turn, 0.05 radians: under 3 degrees
    CHECK(0.05 * 180.0 / 3.14159265 < 3.0);
    // 32 objects drawn, one of them twice with --mistake count: object 12, the first hexagon by number
    CHECK(Generated(Inspector::Mistake::Count).instances[16] == 12u && ObjectAt(12).mesh == 3u);
    CHECK(ObjectAt(12).centre == glm::vec2(216.f, 72.f) && 64 + 216 == 280);
}

TRACE(step12)
{
    Inspector::Draws<64> left = Generated(Inspector::Mistake::Count);  // the draws as frame 0 left them
    GpuDriven::GeneratedDraws draws = ReadOf(left);                     // 5 commands, 32 slots: the header's two counts
    CHECK(draws.commands.size() == 5u && draws.instances.size() == 32u);
    std::vector<uint32_t> visible = VisibleObjects();                   // 32 numbers, from 10 to 53, by Step 9's test
    CHECK(visible.size() == 32u && visible.front() == 10u && visible.back() == 53u);
    std::vector<std::string> problems = GpuDriven::ValidateGeneratedDraws(draws, visible, MeshOfEach(), Ranges());
    // problems: "instance 16: object 12 is mesh 3's, in command 1's range", "instance 16: in command 1's range and command 3's"
    CHECK(problems.size() == 2u);
    CHECK(problems.size() == 2u && problems[0] == "instance 16: object 12 is mesh 3's, in command 1's range");
    CHECK(problems.size() == 2u && problems[1] == "instance 16: in command 1's range and command 3's");
}

TRACE(byhand_step12)
{
    // with no mistake: no problem, no tile lit
    CHECK(GpuDriven::ValidateGeneratedDraws(ReadOf(Generated(Inspector::Mistake::None)), VisibleObjects(), MeshOfEach(),
                                            Ranges()).empty());
    // run a15, the whole room read: two problems more, each said once, so four, and a third tile lit
    const std::vector<std::string> room = GpuDriven::ValidateGeneratedDraws(
        ReadOf(Generated(Inspector::Mistake::Count), 64u), VisibleObjects(), MeshOfEach(), Ranges());
    CHECK(room.size() == 4u);
    // --mistake late: 11 problems, the first "command 4: instances 32 to 39, past the list's 32" (renders/byhand.out)
    const std::vector<std::string> late = GpuDriven::ValidateGeneratedDraws(
        ReadOf(Generated(Inspector::Mistake::Late)), VisibleObjects(), MeshOfEach(), Ranges());
    CHECK(late.size() == 11u && late[0] == "command 4: instances 32 to 39, past the list's 32");
    // run a23: the CPU's visible objects by the centre alone, the shader's by the bounds: more problems than two
    const std::vector<std::string> centre = GpuDriven::ValidateGeneratedDraws(
        ReadOf(Generated(Inspector::Mistake::Count)), VisibleObjects(VisibleCentreOnly), MeshOfEach(), Ranges());
    CHECK(centre.size() > 2u);
}

TRACE(step13)
{
    Common::CpuRandom random(110u);
    float x = 24.f + 0.25f * static_cast<float>(random.Below(1856u));   // 481.75: firefly 0's x
    CHECK(x == 481.75f);
    float y = 24.f + 0.25f * static_cast<float>(random.Below(1856u));   // 447: its y
    CHECK(y == 447.f);
    uint32_t entry = random.Below(4u);                                  // 1: (0.70, 1.00, 0.35), green-yellow
    CHECK(entry == 1u && kPalette[entry] == glm::vec3(0.70f, 1.00f, 0.35f));
    float power = 30.f + 10.f * static_cast<float>(random.Below(8u));   // 30
    CHECK(power == 30.f);
    size_t bytes = sizeof(Fireflies::Firefly);                          // 32: the vec3 at byte 16, then 4 bytes unused
    CHECK(bytes == 32u && offsetof(Fireflies::Firefly, colour) == 16u && offsetof(Fireflies::Firefly, unused) == 28u);
    VkDeviceAddress first = 0x10004u;                                   // a buffer's address, 4 past a multiple of 16
    VkDeviceAddress at = (first + 15u) / 16u * 16u;                     // 0x10010: the fireflies start 12 bytes in
    CHECK(at == 0x10010u && at - first == 12u && at % 16u == 0u);
}

TRACE(byhand_step13)
{
    const std::array<Fireflies::Firefly, 48> all = MakeFireflies(110u);
    CHECK(all[0].position == glm::vec2(481.75f, 447.f) && all[0].power == 30.f);
    // three fireflies on a pixel's centre: 17, 42, 47, at (155, 232), (331, 320), (231, 476)
    std::vector<uint32_t> hot;
    for (uint32_t k = 0; k < 48u; ++k)
        if (OnCentre(all[k].position.x) && OnCentre(all[k].position.y))
            hot.push_back(k);
    CHECK(hot == (std::vector<uint32_t>{17u, 42u, 47u}));
    CHECK(all[17].position == glm::vec2(155.5f, 232.5f) && all[42].position == glm::vec2(331.5f, 320.5f));
    CHECK(all[47].position == glm::vec2(231.5f, 476.5f));
    // the buffer: 48 x 32 = 1536 bytes, and 15 spare
    CHECK(sizeof(all) == 1536u && 48u * 32u == 1536u);
    // an address already a multiple of 16 is kept: 0 bytes in
    CHECK((0x10040u + 15u) / 16u * 16u == 0x10040u);
    // firefly 41: amber, power 40, at (93.75, 74.25); 41 x 32 = 1312 bytes in
    CHECK(all[41].position == glm::vec2(93.75f, 74.25f) && all[41].power == 40.f && all[41].colour == kPalette[2]);
    // the phase: 0.37 k
    CHECK(Near(all[1].phase, 0.37, 1e-6));
}

TRACE(step14)
{
    std::array<Fireflies::Firefly, 48> all = MakeFireflies(110u);   // seed 110: the README's 48
    glm::vec2 pixel{155.5f, 232.5f};                                // gl_FragCoord.xy of pixel (155, 232): its centre
    glm::vec2 d = pixel - all[17].position;                         // (0, 0): firefly 17 sits on that centre
    CHECK(d == glm::vec2(0.f, 0.f));
    float r2 = glm::dot(d, d);                                      // 0: power x pulse / r2 has no finite value
    CHECK(r2 == 0.f && std::isinf(all[17].power * 0.8f / r2));
    float pulse = 0.7f + 0.3f * std::sin(all[0].phase + 0.35f * 1.f);  // 0.803: firefly 0 at time 1, the checked frame
    CHECK(Near(pulse, 0.803, 0.0005));
    glm::vec3 shown = glm::vec3(3.f) / (1.f + glm::vec3(3.f));      // 0.75: a light of 3, brought into 0 to 1
    CHECK(Near(shown.x, 0.75, 1e-6));
}

TRACE(byhand_step14)
{
    const std::array<Fireflies::Firefly, 48> all = MakeFireflies(110u);
    // @question 0.25: firefly 27 at (32.5, 87) and pixel (32, 86)
    CHECK(all[27].position == glm::vec2(32.5f, 87.f));
    const glm::vec2 d = glm::vec2(32.5f, 86.5f) - all[27].position;
    CHECK(glm::dot(d, d) == 0.25f);
    // @question 0.898: firefly 1's pulse at time 1
    CHECK(Near(0.7f + 0.3f * std::sin(all[1].phase + 0.35f), 0.898, 0.0005));
    // @question 1: pixel (156, 232) and firefly 17
    const glm::vec2 e = glm::vec2(156.5f, 232.5f) - all[17].position;
    CHECK(glm::dot(e, e) == 1.f);
    // @question 1312 and 164: firefly 41's bytes, 32 a firefly against 28
    CHECK(41 * 32 == 1312 && 41 * 32 - 41 * 28 == 164);
    // infinity over infinity is no number
    const float inf = std::numeric_limits<float>::infinity();
    CHECK(std::isnan(inf / (1.f + inf)));
    // the spec's lights at frame 1 (time 1), within 4 of what the course's GPU drew
    const auto byte = [](float v) { return std::lround(v * 255.f); };
    const glm::vec3 a = Light({485.5f, 447.5f}, 1.f);   // expected rgb(140, 162, 100)
    CHECK(std::abs(byte(a.x) - 140) <= 4 && std::abs(byte(a.y) - 162) <= 4 && std::abs(byte(a.z) - 100) <= 4);
    const glm::vec3 b = Light({97.5f, 74.5f}, 1.f);     // expected rgb(175, 146, 85)
    CHECK(std::abs(byte(b.x) - 175) <= 4 && std::abs(byte(b.y) - 146) <= 4 && std::abs(byte(b.z) - 85) <= 4);
    const glm::vec3 c = Light({32.5f, 79.5f}, 1.f);     // expected rgb(59, 95, 99)
    CHECK(std::abs(byte(c.x) - 59) <= 4 && std::abs(byte(c.y) - 95) <= 4 && std::abs(byte(c.z) - 99) <= 4);
    // the push block before Step 16: 16 bytes
    struct Push14 { VkDeviceAddress fireflies; uint32_t count; float time; };
    CHECK(sizeof(Push14) == 16u && offsetof(Push14, count) == 8u && offsetof(Push14, time) == 12u);
}

TRACE(step15)
{
    const char* message = "vkQueueSubmit(): pSubmits[0] DebugPrintf:\nhot pixel (155, 232): firefly 17, r2 = 0.000000";
    const char* line = std::strstr(message, "hot pixel (");   // the shader's line: the layer's own words come first
    CHECK(line == message + 42);
    Fireflies::Report r{};
    int read = std::sscanf(line, "hot pixel (%d, %d): firefly %u, r2 = %f", &r.x, &r.y, &r.firefly, &r.r2);  // 4
    CHECK(read == 4);
    // r: x 155, y 232, firefly 17, r2 0
    CHECK(r.x == 155 && r.y == 232 && r.firefly == 17u && r.r2 == 0.f);
    const char* other = std::strstr("vkCreateInstance(): DebugPrintf logs to the Information message severity", "hot pixel (");  // null
    CHECK(other == nullptr);
}

TRACE(step16)
{
    Fireflies::Report r{155, 232, 17u, 0.f};                    // a pixel the frame before reported
    VkClearRect top{{{r.x - 8, r.y - 8}, {17u, 2u}}, 0u, 1u};    // from (147, 224), 17 x 2: rows 224 and 225
    CHECK(top.rect.offset.x == 147 && top.rect.offset.y == 224);
    VkClearRect left{{{r.x - 8, r.y - 6}, {2u, 13u}}, 0u, 1u};   // from (147, 226), 2 x 13: rows 226 to 238
    CHECK(left.rect.offset.x == 147 && left.rect.offset.y == 226 && 226 + 13 - 1 == 238);
    VkClearRect bottom{{{r.x - 8, r.y + 7}, {17u, 2u}}, 0u, 1u}; // from (147, 239), 17 x 2: the frame is 17 high
    CHECK(bottom.rect.offset.y == 239 && 239 + 2 - 224 == 17);
    size_t pushed = sizeof(Fireflies::Push);                     // 24: 20 bytes, padded to a multiple of 8
    CHECK(pushed == 24u && offsetof(Fireflies::Push, guard) == 16u);
}

TRACE(byhand_step16)
{
    // the check of "a frame, not a patch" reads (151, 228), inside firefly 17's marker: no side covers it
    CHECK(151 > 147 + 1 && 151 < 155 + 7 && 228 > 224 + 1 && 228 < 232 + 7);
    // the three checks of a marker read the middle of its top edge, (x, y - 8)
    CHECK(232 - 8 == 224 && 320 - 8 == 312 && 476 - 8 == 468);
    // a marker needs 8 pixels round its pixel: none of seed 110's three hot pixels is nearer an edge of 512
    for (const auto& p : {glm::ivec2{155, 232}, glm::ivec2{331, 320}, glm::ivec2{231, 476}})
        CHECK(p.x >= 8 && p.y >= 8 && p.x + 8 < 512 && p.y + 8 < 512);
    // the guard: r2 never below 0.25, the squared distance of half a pixel
    CHECK(std::max(0.f, 0.25f) == 0.25f && 0.5f * 0.5f == 0.25f);
}
