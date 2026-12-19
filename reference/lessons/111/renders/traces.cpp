// Lesson 111's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 111 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Common::Colour, Common::LookAt,
// Common::Perspective, Common::MakeSphere, Common::MakeCube, Common::CpuRandom) and work the apps' arithmetic as the
// READMEs and the answer give it (MakeVortex, DepthKey, one pass of the wave sort, ToysFor, the planes, the culling,
// the commands, the ranks). What the apps do with each mistake is measured by renders/appvariants.py, not here: the
// byhand_ traces check the arithmetic of the By-hand answers, the tables and the @question numbers. The kept count and
// the commands' counts worked here, 190 and "clay 16 13 20 20, glaze 16 9 17 14, gilt 21 20 11 13", are what the
// reference app logs (renders/appvariants.out).
#include <Common/Colour.hpp>
#include <Common/CpuRandom.hpp>
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static long Byte(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded

// The apps' public structs, as Steps 9 and 12 ask for them.
struct Embers
{
    struct Ember
    {
        float     radius;
        float     angle;
        float     height;
        float     spin;
        glm::vec3 colour;
        float     size;
    };
};
struct Toybox
{
    struct Toy
    {
        glm::vec3 centre;
        float     radius;
        uint32_t  material;
        uint32_t  shape;
        float     tint;
        uint32_t  unused;
    };
};
constexpr uint32_t kEmbers = 256u, kMaterials = 3u, kShapes = 4u;
const glm::vec3 kEye{0.f, 2.2f, 9.f};
const glm::vec3 kLookAt{0.f, 1.f, 0.f};
const glm::vec3 kPillar{2.3f, 0.9f, 1.8f};

// ---- App A: the README's vortex (Apps/111a/README.md), copied ----
static std::vector<Embers::Ember> MakeVortex(uint32_t seed)
{
    constexpr std::array<uint32_t, 6> palette{0xFF7A2Eu, 0xFFC24Au, 0xF2463Cu, 0x5AB4FFu, 0xB46CFFu, 0x7CF0A0u};
    std::vector<Embers::Ember> embers;
    const auto still = [&](glm::vec3 p, uint32_t colour, float size) {
        embers.push_back({glm::length(glm::vec2(p.x, p.z)), std::atan2(p.z, p.x), p.y, 0.f,
                          Common::Colour::FromHex(colour).AsVec3(), size});
    };
    const glm::vec3 near{-2.8f, 3.f, 1.f};
    still(near, 0x3C8CFFu, 0.3f);
    still(kEye + 1.25f * (near - kEye), 0xFF5030u, 0.7f);
    const float turned = -0.5f * Common::kPi - 59.f * 0.05f;
    embers.push_back({0.8f, turned, -1.6f, 0.05f, Common::Colour::FromHex(0x40E070u).AsVec3(), 0.3f});
    embers.push_back({1.8f, turned, -1.6f, 0.05f, Common::Colour::FromHex(0xE040C0u).AsVec3(), 0.45f});
    still({2.3f, 1.9f, 2.6f}, 0xFFD040u, 0.22f);
    still(kEye + 1.6f * (kPillar + glm::vec3{0.f, 0.1f, 0.f} - kEye), 0xF0F4FFu, 0.3f);
    Common::CpuRandom random(seed);
    while (embers.size() < kEmbers)
    {
        const float    height = random.Range(-0.4f, 3.4f);
        const float    radius = 0.5f + 0.45f * (height + 0.4f) + random.Range(-0.3f, 0.3f);
        const float    angle  = random.Range(0.f, 2.f * Common::kPi);
        const float    spin   = random.Range(0.02f, 0.04f);
        const float    size   = random.Range(0.08f, 0.2f);
        const uint32_t colour = palette[random.Below(6u)];
        embers.push_back({radius, angle, height, spin, Common::Colour::FromHex(colour).AsVec3(), size});
    }
    return embers;
}

// sort.comp's key, worked on the CPU (the README's formula).
static uint32_t DepthKey(float depth)
{
    const float t = std::clamp((depth - 4.f) / (14.f - 4.f), 0.f, 1.f);
    return 65535u - static_cast<uint32_t>(std::round(t * 65535.f));
}

// Where ember e is at frame f, and its key: sort.comp's first lines on the CPU.
static glm::vec3 PlaceAt(const Embers::Ember& e, uint32_t f)
{
    const float a = e.angle + e.spin * static_cast<float>(f);
    return {e.radius * std::cos(a), e.height, e.radius * std::sin(a)};
}
static glm::vec4 DepthRow() { return glm::transpose(Common::LookAt(kEye, kLookAt))[2]; }
static uint32_t KeyAt(const Embers::Ember& e, uint32_t f)
{
    return DepthKey(-glm::dot(DepthRow(), glm::vec4(PlaceAt(e, f), 1.f)));
}

// One pass of the wave sort, as Step 9 states it: subgroups of `size` invocations, each key at its place; a zero goes
// to the zeros before it, a one after every zero, to the ones before it. Returns where each place's key goes.
static std::vector<uint32_t> SplitPass(const std::vector<uint32_t>& keys, uint32_t bit, uint32_t size)
{
    const uint32_t n = static_cast<uint32_t>(keys.size()), groups = n / size;
    std::vector<uint32_t> zeros(groups, 0u), to(n);
    for (uint32_t p = 0; p < n; ++p) zeros[p / size] += ((keys[p] >> bit) & 1u) == 0u;
    uint32_t all = 0;
    for (uint32_t z : zeros) all += z;
    for (uint32_t p = 0; p < n; ++p)
    {
        const uint32_t g = p / size;
        uint32_t before = 0;   // the ballot's exclusive bit count: the zeros before p in its subgroup
        for (uint32_t q = g * size; q < p; ++q) before += ((keys[q] >> bit) & 1u) == 0u;
        uint32_t zerosBefore = before;
        for (uint32_t k = 0; k < g; ++k) zerosBefore += zeros[k];
        const bool zero = ((keys[p] >> bit) & 1u) == 0u;
        to[p] = zero ? zerosBefore : all + (p - zerosBefore);
    }
    return to;
}
static std::vector<uint32_t> Apply(const std::vector<uint32_t>& keys, const std::vector<uint32_t>& to)
{
    std::vector<uint32_t> out(keys.size());
    for (size_t p = 0; p < keys.size(); ++p) out[to[p]] = keys[p];
    return out;
}

// The slots after the sort: (key, ember) pairs, far first; a stable sort on the CPU gives the GPU's order.
static std::vector<std::pair<uint32_t, uint32_t>> SortedAt(uint32_t f)
{
    const auto embers = MakeVortex(111u);
    std::vector<std::pair<uint32_t, uint32_t>> v;
    for (uint32_t e = 0; e < kEmbers; ++e) v.push_back({KeyAt(embers[e], f), e});
    std::stable_sort(v.begin(), v.end(), [](auto a, auto b) { return a.first < b.first; });
    return v;
}
static uint32_t SlotOf(uint32_t ember, uint32_t f)
{
    const auto v = SortedAt(f);
    for (uint32_t k = 0; k < v.size(); ++k)
        if (v[k].second == ember) return k;
    return 9999u;
}

// ---- App B: the README's toys (Apps/111b/README.md), copied ----
static std::vector<Toybox::Toy> ToysFor(uint32_t seed)
{
    std::vector<Toybox::Toy> toys;
    toys.push_back({{-8.887f, 0.7f, 2.4f}, 0.7f, 2u, 0u, 1.f, 0u});
    toys.push_back({{-0.8f, 0.6f, 7.2f}, 0.6f, 1u, 3u, 1.f, 0u});
    Common::CpuRandom random(seed);
    for (uint32_t cell = 0u; cell < 256u; ++cell)
    {
        const float    x        = (static_cast<float>(cell % 16u) - 7.5f) * 1.6f + random.Range(-0.35f, 0.35f);
        const float    z        = (static_cast<float>(cell / 16u) - 7.5f) * 1.6f + random.Range(-0.35f, 0.35f);
        const float    radius   = random.Range(0.4f, 0.65f);
        const uint32_t material = random.Below(kMaterials);
        const uint32_t shape    = random.Below(kShapes);
        const float    tint     = random.Range(0.85f, 1.f);
        if (cell != 146u && cell != 199u)
            toys.push_back({{x, radius, z}, radius, material, shape, tint, 0u});
    }
    return toys;
}
static glm::vec4 Plane(const glm::vec4& row) { return row / glm::length(glm::vec3(row)); }
static glm::mat4 ToyCamera()
{
    return Common::Perspective(glm::radians(50.f), 512.f / 448.f, 1.f, 60.f) *
           Common::LookAt({0.f, 9.f, 16.f}, {0.f, 0.f, 1.f});
}
static std::array<glm::vec4, 6> Planes(const glm::mat4& viewProjection)
{
    const glm::mat4 rows = glm::transpose(viewProjection);
    return {Plane(rows[3] + rows[0]), Plane(rows[3] - rows[0]), Plane(rows[3] + rows[1]),
            Plane(rows[3] - rows[1]), Plane(rows[2]),           Plane(rows[3] - rows[2])};
}
// cull.comp, batch.comp's commands and batch.comp's rank, worked on the CPU as Steps 12 and 13 state them.
static std::vector<uint32_t> Cull(const std::vector<Toybox::Toy>& toys, const std::array<glm::vec4, 6>& planes)
{
    std::vector<uint32_t> visible(toys.size(), 1u);
    for (size_t t = 0; t < toys.size(); ++t)
        for (const glm::vec4& p : planes)
            if (glm::dot(glm::vec3(p), toys[t].centre) + p.w < -toys[t].radius) visible[t] = 0u;
    return visible;
}
static uint32_t Key(const Toybox::Toy& t) { return t.material * 4u + t.shape; }
struct Run
{
    uint32_t firstInstance;
    uint32_t instanceCount;
};
static Run RunOf(uint32_t c, const std::vector<Toybox::Toy>& toys, const std::vector<uint32_t>& visible)
{
    Run r{0u, 0u};
    for (size_t k = 0; k < toys.size(); ++k)
    {
        if (visible[k] == 0u) continue;
        if (Key(toys[k]) < c) ++r.firstInstance;
        else if (Key(toys[k]) == c) ++r.instanceCount;
    }
    return r;
}
static uint32_t Rank(uint32_t t, const std::vector<Toybox::Toy>& toys, const std::vector<uint32_t>& visible)
{
    uint32_t rank = 0u;
    for (uint32_t k = 0; k < toys.size(); ++k)
    {
        if (visible[k] == 0u) continue;
        if (Key(toys[k]) < Key(toys[t]) || (Key(toys[k]) == Key(toys[t]) && k < t)) ++rank;
    }
    return rank;
}

// ================================================================ Step 1: one rank by hand (the table)
TRACE(byhand_step1)
{
    // object: visible, material, mesh
    const uint32_t obj[5][3] = {{1, 1, 0}, {1, 0, 17}, {0, 0, 1}, {1, 1, 0}, {1, 0, 1}};
    auto key = [&](int o) { return (obj[o][1] << 8) | obj[o][2]; };
    auto rank = [&](int o) {
        int r = 0;
        for (int k = 0; k < 5; ++k)
            if (obj[k][0] && (key(k) < key(o) || (key(k) == key(o) && k < o))) ++r;
        return r;
    };
    CHECK(key(0) == 256 && key(1) == 17 && key(2) == 1 && key(3) == 256 && key(4) == 1);
    CHECK(rank(4) == 0 && rank(1) == 1 && rank(0) == 2 && rank(3) == 3);
    CHECK(65535u - 0u == 65535u && 256 * 256 == 65536);
}

// ================================================================ Step 3: the four mistakes, from objects.bin
TRACE(byhand_step3)
{
    FILE* f = std::fopen(FRGP_REPO "/reference/lessons/111/renders/objects.bin", "rb");
    CHECK(f != nullptr);
    if (!f) return;
    uint32_t head[4]{}, o[32][4]{};
    std::fread(head, 4, 4, f);
    std::fread(o, 16, 32, f);
    std::fclose(f);
    const uint32_t n = head[0];
    CHECK(n == 32);
    auto key8 = [&](uint32_t k) { return (o[k][1] << 8) | o[k][2]; };
    auto key4 = [&](uint32_t k) { return (o[k][1] << 4) | o[k][2]; };
    uint32_t visible = 0;
    for (uint32_t k = 0; k < n; ++k) visible += o[k][0];
    CHECK(visible == 24);
    // the mesh in 4 bits: material 0's meshes 16 and 17 get the keys of material 1's meshes 0 and 1
    CHECK(key4(18) == key4(0) && key4(5) == ((1u << 4) | 1u) && o[18][1] == 0 && o[0][1] == 1);
    // no tie-break: the five of material 0, mesh 17 share rank 5; eight pairs share a slot; 12 slots never written
    std::vector<int> hits(24, 0);
    for (uint32_t t = 0; t < n; ++t)
    {
        if (!o[t][0]) continue;
        uint32_t r = 0;
        for (uint32_t k = 0; k < n; ++k)
            if (o[k][0] && key8(k) < key8(t)) ++r;
        ++hits[r];
    }
    int holes = 0, pairs = 0, five = 0;
    for (int h : hits) { holes += h == 0; pairs += h == 2; five += h == 5; }
    CHECK(holes == 12 && pairs == 8 && five == 1 && hits[5] == 5);
    // culled objects counted: objects 9, 13, 11, 24, 17 and 23 get ranks 25 to 30
    auto rankAll = [&](uint32_t t) {
        uint32_t r = 0;
        for (uint32_t k = 0; k < n; ++k)
            if (key8(k) < key8(t) || (key8(k) == key8(t) && k < t)) ++r;
        return r;
    };
    CHECK(rankAll(9) == 25 && rankAll(13) == 26 && rankAll(11) == 27 && rankAll(24) == 28 && rankAll(17) == 29 &&
          rankAll(23) == 30);
}

// ================================================================ Step 4 and Step 5
TRACE(byhand_step4)
{
    const auto toys = ToysFor(111u);
    const auto visible = Cull(toys, Planes(ToyCamera()));
    uint32_t kept = 0;
    for (uint32_t v : visible) kept += v;
    CHECK(kept == 190u);
    CHECK(256 * 256 == 65536);
    CHECK(Near(10.0 / 65535.0, 0.00015, 0.000005));
    // the twelve commands' counts, as the reference app logs them
    const uint32_t logged[12] = {16, 13, 20, 20, 16, 9, 17, 14, 21, 20, 11, 13};
    for (uint32_t c = 0; c < 12; ++c) CHECK(RunOf(c, toys, visible).instanceCount == logged[c]);
    // one pair of embers shares a key at frame 59
    const auto v = SortedAt(59u);
    int ties = 0;
    for (size_t k = 1; k < v.size(); ++k) ties += v[k].first == v[k - 1].first;
    CHECK(ties == 1);
}

// ================================================================ Step 7
TRACE(step7)
{
    Common::Colour sky = Common::Colour::FromHex(0x0B0E1A);   // r 11, g 14, b 26: one byte each, over 255
    CHECK(Byte(sky.r) == 11 && Byte(sky.g) == 14 && Byte(sky.b) == 26);
    VkClearValue clear = sky.AsClearValue();                  // clear.color.float32: 0.043, 0.055, 0.102, 1
    CHECK(Near(clear.color.float32[0], 0.043, 0.0005) && Near(clear.color.float32[1], 0.055, 0.0005) &&
          Near(clear.color.float32[2], 0.102, 0.0005) && clear.color.float32[3] == 1.f);
}

// ================================================================ Step 8
TRACE(step8)
{
    float aspect = 512.f / 480.f;                                    // 1.067: the scene's viewport, not the target
    CHECK(Near(aspect, 1.067, 0.0005));
    glm::vec3 light = glm::normalize(glm::vec3(0.4f, 0.5f, 0.75f));  // (0.406, 0.507, 0.761)
    CHECK(Near(light.x, 0.406, 0.0005) && Near(light.y, 0.507, 0.0005) && Near(light.z, 0.761, 0.0005));
    glm::vec3 front{0.f, 0.f, 1.f};                                  // the normal of the face towards the eye
    float lit = 0.3f + 0.7f * std::max(glm::dot(front, light), 0.f); // 0.832
    CHECK(Near(lit, 0.832, 0.0005));
    glm::vec3 stone = glm::vec3(140.f, 128.f, 112.f) * lit;          // 116.5, 106.5, 93.2: bytes 117, 107, 93
    CHECK(std::lround(stone.x) == 117 && std::lround(stone.y) == 107 && std::lround(stone.z) == 93);
}
TRACE(byhand_step8)
{
    const glm::vec3 light = glm::normalize(glm::vec3(0.4f, 0.5f, 0.75f));
    const float back = 0.3f + 0.7f * std::max(glm::dot(glm::vec3(-1.f, 0.f, 0.f), light), 0.f);
    CHECK(Near(back, 0.3, 0.00001) && std::lround(140 * back) == 42 && std::lround(128 * back) == 38 &&
          std::lround(112 * back) == 34);
    const float right = 0.3f + 0.7f * std::max(glm::dot(glm::vec3(1.f, 0.f, 0.f), light), 0.f);
    CHECK(std::lround(140 * right) == 82 && std::lround(128 * right) == 75 && std::lround(112 * right) == 65);
    CHECK(Common::MakeCube(1.f).vertices.size() == 24 && Common::MakeCube(1.f).indices.size() == 36);
}

// ================================================================ Step 9
TRACE(step9)
{
    glm::vec4 depthRow = glm::transpose(Common::LookAt(kEye, kLookAt))[2];  // (0, 0.132, 0.991, -9.212)
    CHECK(Near(depthRow.x, 0.0, 0.0005) && Near(depthRow.y, 0.132, 0.0005) && Near(depthRow.z, 0.991, 0.0005) &&
          Near(depthRow.w, -9.212, 0.0005));
    glm::vec3 p{-2.8f, 3.f, 1.f};                         // ember 0: still, at the same place every frame
    float depth = -glm::dot(depthRow, glm::vec4(p, 1.f)); // 7.824 in front of the eye
    CHECK(Near(depth, 7.824, 0.0005));
    uint32_t key = DepthKey(depth);                       // 40474: t = 0.382, 65535 - 25061
    CHECK(key == 40474u);
    std::vector<uint32_t> keys{5, 2, 7, 4, 3, 6, 1, 0};   // eight keys, two subgroups of 4
    std::vector<uint32_t> to = SplitPass(keys, 0u, 4u);   // bit 0: to = 4, 0, 5, 1, 6, 2, 7, 3
    CHECK((to == std::vector<uint32_t>{4, 0, 5, 1, 6, 2, 7, 3}));
    std::vector<uint32_t> after = Apply(keys, to);        // 2, 4, 6, 0, 5, 7, 3, 1: the evens, then the odds
    CHECK((after == std::vector<uint32_t>{2, 4, 6, 0, 5, 7, 3, 1}));
}
TRACE(byhand_step9)
{
    const auto embers = MakeVortex(111u);
    CHECK(sizeof(Embers::Ember) == 32);
    // @question: ember 1's key
    const float d1 = -glm::dot(DepthRow(), glm::vec4(PlaceAt(embers[1], 59u), 1.f));
    CHECK(Near(d1, 9.780, 0.0005) && DepthKey(d1) == 27655u);
    // @question: the strip's grey at slot 255, ember 4's
    const auto v59 = SortedAt(59u);
    CHECK(v59[255].second == 4u && v59[255].first == 49915u && (v59[255].first >> 8) == 194u);
    CHECK(v59[0].second == 5u && (v59[0].first >> 8) == 59u);
    // @question: ember 3's slot at frame 0 and at frame 59
    CHECK(SlotOf(3u, 0u) == 222u && SlotOf(3u, 59u) == 1u && SlotOf(2u, 59u) == 26u);
    // the hint: ember 3's key at frame 59, and ember 5's, the only smaller one
    CHECK(KeyAt(embers[3], 59u) == 18301u && KeyAt(embers[5], 59u) == 15252u && v59[0].first == 15252u);
    // @question: the second pass, bit 1, of the example
    const std::vector<uint32_t> keys{5, 2, 7, 4, 3, 6, 1, 0};
    const auto after0 = Apply(keys, SplitPass(keys, 0u, 4u));
    const auto to1 = SplitPass(after0, 1u, 4u);
    CHECK(to1[0] == 4u);   // key 2 (place 0) has bit 1 set: after the four zeros of bit 1, the first one
    const auto after1 = Apply(after0, to1);
    CHECK((after1 == std::vector<uint32_t>{4, 0, 5, 1, 2, 6, 7, 3}));
    const auto after2 = Apply(after1, SplitPass(after1, 2u, 4u));
    CHECK((after2 == std::vector<uint32_t>{0, 1, 2, 3, 4, 5, 6, 7}));
    // a depth of 4 or nearer is 65535, 14 or further is 0
    CHECK(DepthKey(3.f) == 65535u && DepthKey(4.f) == 65535u && DepthKey(14.f) == 0u && DepthKey(20.f) == 0u);
    // the strip: slot k from x = 2k
    CHECK(2 * 255 == 510);
}

// ================================================================ Step 10
TRACE(step10)
{
    float r = 0.5f;                                                    // halfway out from the middle
    float alpha = 0.55f * (1.f - glm::smoothstep(0.75f, 1.f, r));      // 0.55: inside three quarters
    CHECK(Near(alpha, 0.55, 0.00001));
    glm::vec3 orange = Common::Colour::FromHex(0xFF5030).AsVec3();     // ember 1: 255, 80, 48 over 255
    glm::vec3 sky = Common::Colour::FromHex(0x0B0E1A).AsVec3();        // 11, 14, 26 over 255
    glm::vec4 src{orange * alpha, alpha};                              // what spark.frag writes: premultiplied
    glm::vec3 over = glm::vec3(src) + sky * (1.f - src.a);             // bytes 145, 50, 38: the check's pixel
    CHECK(Byte(over.x) == 145 && Byte(over.y) == 50 && Byte(over.z) == 38);
}
TRACE(byhand_step10)
{
    const float r = 0.875f;
    const float alpha = 0.55f * (1.f - glm::smoothstep(0.75f, 1.f, r));
    CHECK(Near(alpha, 0.275, 0.00001));
    CHECK(Near(0.55f * (1.f - glm::smoothstep(0.75f, 1.f, 1.f)), 0.0, 0.00001));
    CHECK(Near(std::sqrt(2.f), 1.414, 0.0005));
}

// ================================================================ Step 11
TRACE(step11)
{
    float aspect = 512.f / 448.f;                                                  // 1.143: the scene's viewport
    CHECK(Near(aspect, 1.143, 0.0005));
    glm::mat4 viewProjection = Common::Perspective(glm::radians(50.f), aspect, 1.f, 60.f) *
                               Common::LookAt({0.f, 9.f, 16.f}, {0.f, 0.f, 1.f});
    glm::vec4 clip = viewProjection * glm::vec4(0.f, 0.f, 1.f, 1.f);               // the point looked at
    glm::vec3 ndc = glm::vec3(clip) / clip.w;                                      // x 0, y 0: the viewport's middle
    CHECK(Near(ndc.x, 0.0, 0.00001) && Near(ndc.y, 0.0, 0.00001));
}

// ================================================================ Step 12
TRACE(step12)
{
    std::vector<Toybox::Toy> toys = ToysFor(111);                     // 256 toys
    CHECK(toys.size() == 256u);
    std::array<glm::vec4, 6> planes = Planes(ToyCamera());            // left first: (0.883, -0.242, -0.403, 8.630)
    CHECK(Near(planes[0].x, 0.883, 0.0005) && Near(planes[0].y, -0.242, 0.0005) && Near(planes[0].z, -0.403, 0.0005) && Near(planes[0].w, 8.630, 0.0005));
    float out = glm::dot(glm::vec3(planes[0]), toys[0].centre) + planes[0].w;   // -0.350: toy 0, radius 0.7: kept
    CHECK(Near(out, -0.350, 0.0005) && toys[0].radius == 0.7f && out >= -toys[0].radius);
    std::vector<uint32_t> visible = Cull(toys, planes);               // 190 of the 256 are 1
    uint32_t kept = 0;                                                //~
    for (uint32_t v : visible) kept += v;                             //~
    CHECK(kept == 190u && visible[0] == 1u);
    Run gems = RunOf(2, toys, visible);                               // command 2, clay gems: from 29, 20 toys
    CHECK(gems.firstInstance == 29u && gems.instanceCount == 20u);
}
TRACE(byhand_step12)
{
    const auto toys = ToysFor(111u);
    const auto visible = Cull(toys, Planes(ToyCamera()));
    // the @questions
    CHECK(RunOf(8, toys, visible).firstInstance == 125u && RunOf(8, toys, visible).instanceCount == 21u);
    CHECK(RunOf(5, toys, visible).firstInstance == 85u);
    CHECK(RunOf(11, toys, visible).firstInstance + RunOf(11, toys, visible).instanceCount == 190u);
    CHECK(16 + 41 * 8 == 344 && 2 * 21 == 42);
    // the pool: shape 3's place
    const std::array<Common::Mesh, 4> meshes{Common::MakeSphere(1.f, 16u, 8u), Common::MakeCube(2.f / std::sqrt(3.f)),
                                             Common::MakeSphere(1.f, 6u, 3u), Common::MakeSphere(1.f, 4u, 2u)};
    size_t firstIndex = 0, vertexOffset = 0;
    for (int s = 0; s < 3; ++s) { firstIndex += meshes[s].indices.size(); vertexOffset += meshes[s].vertices.size(); }
    CHECK(meshes[0].indices.size() == 672u && meshes[1].indices.size() == 36u && meshes[2].indices.size() == 72u &&
          meshes[3].indices.size() == 24u);
    CHECK(firstIndex == 780u && vertexOffset == 205u);
    // b01: the centre alone culls toy 0
    const auto planes = Planes(ToyCamera());
    CHECK(glm::dot(glm::vec3(planes[0]), toys[0].centre) + planes[0].w < 0.f);
    // the sizes
    CHECK(sizeof(Toybox::Toy) == 32u && sizeof(VkDrawIndexedIndirectCommand) == 20u && 6 * 16 == 96);
}

// ================================================================ Step 13
TRACE(step13)
{
    std::vector<Toybox::Toy> toys = ToysFor(111);
    std::vector<uint32_t> visible = Cull(toys, Planes(ToyCamera()));
    uint32_t rank = Rank(214, toys, visible);    // 48: toy 214, a clay gem (key 2), the last of command 2's run, 29 to 48
    CHECK(rank == 48u && Key(toys[214]) == 2u);
    CHECK(RunOf(2, toys, visible).firstInstance + RunOf(2, toys, visible).instanceCount - 1u == 48u);
}
TRACE(byhand_step13)
{
    const auto toys = ToysFor(111u);
    const auto visible = Cull(toys, Planes(ToyCamera()));
    CHECK(Rank(0, toys, visible) == 125u && Key(toys[0]) == 8u);
    CHECK(Rank(22, toys, visible) == 126u && Key(toys[22]) == 8u);
    CHECK(Rank(217, toys, visible) == 82u && Key(toys[217]) == 4u);
    CHECK(Rank(200, toys, visible) == 188u && Key(toys[200]) == 11u);
    CHECK(Rank(1, toys, visible) == 111u && Key(toys[1]) == 7u);
    // every kept toy a slot of its own, 0 to 189
    std::vector<int> hit(190, 0);
    for (uint32_t t = 0; t < 256; ++t)
        if (visible[t]) ++hit[Rank(t, toys, visible)];
    CHECK(std::all_of(hit.begin(), hit.end(), [](int h) { return h == 1; }));
    // culled toys below 214
    uint32_t culled = 0;
    for (uint32_t k = 0; k < 214; ++k) culled += visible[k] == 0u;
    CHECK(culled == 37u);
}

// ================================================================ Step 14
TRACE(step14)
{
    uint32_t stride = sizeof(VkDrawIndexedIndirectCommand);   // 20: five 32-bit numbers
    CHECK(stride == 20u);
    uint32_t glaze = 1 * 4 * stride;                           // 80: command 4, the glaze balls, starts here
    CHECK(glaze == 80u);
}
TRACE(byhand_step14)
{
    CHECK(2u * 4u * 20u == 160u && 2u * 4u == 8u);
    CHECK(11u * 20u + 20u == 240u);
}
