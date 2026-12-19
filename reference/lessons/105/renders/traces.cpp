// Lesson 105's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 105 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Common::Perspective and LookAt,
// Resources::ImageBuilder and MakeBufferImageCopy, Pipelines::DynamicStateTracker) and work the apps' arithmetic as the
// READMEs and the answer give it (the backdrop's checker, stipple.frag's dither, mask and turn, the blend, the sky,
// PaintGrass, NextLevel). What the apps do with each mistake is measured by renders/appvariants.py, not here: the
// byhand_ traces check the arithmetic of the By-hand answers and the @question numbers against the expected colours of
// Apps/105a/expected.spec and Apps/105b/expected.spec, and the levels' mean alphas against renders/levels.out.
#include <Common/CpuRandom.hpp>
#include <Common/Maths.hpp>
#include <Pipelines/DynamicState.hpp>
#include <Resources/Image.hpp>
#include <Resources/ImageView.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
static long Byte(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded

// ---- App A: the README's numbers ----
struct Pane   // Stipple::Pane, as Step 9 asks for it
{
    glm::vec2 centre;
    glm::vec2 radius;
    glm::vec4 colour;
    float     depth;
    uint32_t  first;
};
struct PaneDesc
{
    float     x, y, radius;
    glm::vec3 colour;
    float     alpha, depth;
    uint32_t  first;
};
static const std::array<PaneDesc, 3> kPanes{{
    {210.f, 105.f, 80.f, {0.90f, 0.15f, 0.20f}, 0.500f, 0.3f, 2u},   // ruby
    {302.f, 105.f, 80.f, {0.15f, 0.75f, 0.30f}, 0.750f, 0.5f, 1u},   // emerald
    {256.f, 170.f, 80.f, {0.15f, 0.35f, 0.90f}, 0.375f, 0.7f, 0u},   // sapphire
}};
static const glm::vec3 kCream{0.93f, 0.89f, 0.80f}, kSlate{0.18f, 0.20f, 0.25f};
static const float kThreshold[4] = {0.125f, 0.625f, 0.875f, 0.375f};

// stipple.frag, in C++: the mask of a pane at a pixel of the target (Step 10's, turned; Step 9's with turn false).
static int Mask(const PaneDesc& p, int x, int y, bool turn = true)
{
    const int kept = int(std::floor(p.alpha * 4.f + kThreshold[(x & 1) + 2 * (y & 1)]));
    const int bits = (1 << kept) - 1;
    const int first = turn ? int(p.first) : 0;
    return ((bits << first) | (bits >> (4 - first))) & 15;
}
static bool Inside(const PaneDesc& p, float x, float y) { return std::hypot(x - p.x, y - p.y) < p.radius; }

// The lower half's resolved colour at a pixel of the target: each sample the nearest pane's that covers the pixel and
// keeps it, else the backdrop; then the mean of the four (the resolve).
static glm::vec3 Stippled(int x, int y, const glm::vec3& backdrop, bool turn = true)
{
    glm::vec3 sum{0.f};
    for (int s = 0; s < 4; ++s)
    {
        const PaneDesc* best = nullptr;
        for (const PaneDesc& p : kPanes)
            if (Inside(p, x + 0.5f, y - 256 + 0.5f) && ((Mask(p, x, y, turn) >> s) & 1) && (!best || p.depth < best->depth))
                best = &p;
        sum += best ? best->colour : backdrop;
    }
    return sum / 4.f;
}
static glm::vec3 Over(const glm::vec3& under, const PaneDesc& p) { return p.colour * p.alpha + under * (1.f - p.alpha); }
static bool Bytes(const glm::vec3& c, long r, long g, long b, long tol)
{
    return std::labs(Byte(c.x) - r) <= tol && std::labs(Byte(c.y) - g) <= tol && std::labs(Byte(c.z) - b) <= tol;
}

// ---- App B: the README's grass, copied, and the answer's NextLevel ----
constexpr uint32_t kGrassSize = 128u;
static std::vector<uint32_t> PaintGrass(uint32_t seed)
{
    struct Blade final
    {
        float x, halfWidth, height, lean;
    };
    constexpr uint32_t kBlades = 16u;
    constexpr float    kSize   = static_cast<float>(kGrassSize);
    Common::CpuRandom  random(seed);
    std::vector<Blade> blades;
    for (uint32_t i = 0u; i < kBlades; ++i)
    {
        const float x         = (static_cast<float>(i) + random.Range(0.2f, 0.8f)) * kSize / kBlades;
        const float halfWidth = random.Range(2.5f, 4.0f);
        const float height    = random.Range(0.55f, 0.95f) * kSize;
        const float lean      = random.Range(-18.f, 18.f);
        blades.push_back({x, halfWidth, height, lean});
    }
    std::vector<uint32_t> texels(kGrassSize * kGrassSize);
    for (uint32_t y = 0u; y < kGrassSize; ++y)
        for (uint32_t x = 0u; x < kGrassSize; ++x)
        {
            const float up    = kSize - 0.5f - static_cast<float>(y);
            bool        blade = false;
            for (const Blade& b : blades)
            {
                const float t = up / b.height;
                if (t >= 1.f)
                    continue;
                float d = static_cast<float>(x) + 0.5f - (b.x + b.lean * t * t);
                d -= kSize * std::round(d / kSize);
                blade = blade || std::abs(d) < b.halfWidth * (1.f - t);
            }
            const float    shade = up / kSize;
            const uint32_t r     = static_cast<uint32_t>(std::lround(26.f + (120.f - 26.f) * shade));
            const uint32_t g     = static_cast<uint32_t>(std::lround(77.f + (196.f - 77.f) * shade));
            const uint32_t b     = static_cast<uint32_t>(std::lround(20.f + (64.f - 20.f) * shade));
            texels[y * kGrassSize + x] = r | g << 8u | b << 16u | (blade ? 255u : 0u) << 24u;
        }
    return texels;
}
static std::vector<uint32_t> NextLevel(const std::vector<uint32_t>& level, uint32_t size)
{
    const uint32_t        half = size / 2u;
    std::vector<uint32_t> next(half * half);
    for (uint32_t y = 0u; y < half; ++y)
        for (uint32_t x = 0u; x < half; ++x)
        {
            const std::array<uint32_t, 4> four{level[2u * y * size + 2u * x], level[2u * y * size + 2u * x + 1u],
                                               level[(2u * y + 1u) * size + 2u * x],
                                               level[(2u * y + 1u) * size + 2u * x + 1u]};
            uint32_t texel = 0u;
            for (uint32_t shift = 0u; shift < 32u; shift += 8u)
            {
                uint32_t sum = 0u;
                for (const uint32_t t : four)
                    sum += (t >> shift) & 0xFFu;
                texel |= ((sum + 2u) / 4u) << shift;
            }
            next[y * half + x] = texel;
        }
    return next;
}
static double MeanAlpha(const std::vector<uint32_t>& level)
{
    uint32_t alpha = 0u;
    for (const uint32_t t : level)
        alpha += t >> 24u;
    return double(alpha) / (255.0 * double(level.size()));
}

// ================= Part 1: Step 3's frame (renders/make.out) =================
TRACE(byhand_step3)
{
    // (28, 18), 45 166 89: three quarters leaf (51 204 51), one quarter plane (26 51 204)
    CHECK(std::lround((3 * 51 + 26) / 4.0) == 45 && std::lround((3 * 204 + 51) / 4.0) == 166 &&
          std::lround((3 * 51 + 204) / 4.0) == 89);
    // the count written as the mask: 4 is 0100, one sample, sample 2
    CHECK(std::popcount(4u) == 1 && (4u >> 2) == 1u);
    // Step 1: alpha 0.75 keeps round(0.75 x 4) = 3 samples, mask 0111
    CHECK(std::lround(0.75 * 4) == 3 && (1 << 3) - 1 == 7);
}

// ================= Step 8: App A, the backdrop =================
TRACE(step8)
{
    glm::ivec2 pixel{40, 40};                       // the spec's backdrop pixel
    glm::ivec2 square = pixel / 32;                 // (1, 1): squares 32 pixels a side
    CHECK(square == glm::ivec2(1, 1));
    bool cream = (square.x + square.y) % 2 == 0;    // true: column plus row is even; odd is slate
    CHECK(cream);
    long red = std::lround(0.93f * 255.f);          // 237: cream's red as a byte; green 227, blue 204
    CHECK(red == 237 && Byte(kCream.y) == 227 && Byte(kCream.z) == 204);
}
TRACE(byhand_step8)
{
    // (40, 72): square (1, 2), odd: slate, (46, 51, 64)
    const glm::ivec2 square = glm::ivec2(40, 72) / 32;
    CHECK(square == glm::ivec2(1, 2) && (square.x + square.y) % 2 == 1);
    CHECK(Byte(kSlate.x) == 46 && Byte(kSlate.y) == 51 && Byte(kSlate.z) == 64);
}

// ================= Step 9: how many samples each pane keeps =================
TRACE(step9)
{
    float alpha = 0.375f;                                    // the sapphire's
    float threshold[4] = {0.125f, 0.625f, 0.875f, 0.375f};   // for the places (0, 0), (1, 0), (0, 1), (1, 1)
    glm::ivec2 place = glm::ivec2(230, 486) & 1;             // (0, 0): pixel (230, 486), x and y each mod 2
    CHECK(place == glm::ivec2(0, 0));
    int kept = int(std::floor(alpha * 4.f + threshold[place.x + 2 * place.y]));   // 1: floor(1.5 + 0.125)
    CHECK(kept == 1);
    int bits = (1 << kept) - 1;                              // 1, or 0001: sample 0 alone
    CHECK(bits == 1);
}
TRACE(byhand_step9)
{
    const PaneDesc& ruby = kPanes[0];
    const PaneDesc& emerald = kPanes[1];
    const PaneDesc& sapphire = kPanes[2];
    // @question 2: the sapphire at (231, 486), place (1, 0): floor(1.5 + 0.625) = 2
    CHECK(std::popcount(unsigned(Mask(sapphire, 231, 486, false))) == 2);
    // the maths: a whole number of quarters, the emerald, keeps 3 at every place
    for (int p = 0; p < 4; ++p)
        CHECK(std::popcount(unsigned(Mask(emerald, p & 1, p >> 1, false))) == 3);
    // its bits before the turn, 0111
    CHECK(Mask(emerald, 230, 486, false) == 7);
    // @question 6: one 2 x 2 block of the sapphire: 1 + 2 + 2 + 1
    int block = 0;
    for (int p = 0; p < 4; ++p)
        block += std::popcount(unsigned(Mask(sapphire, 230 + (p & 1), 486 + (p >> 1), false)));
    CHECK(block == 6);
    // @question 1: the ruby's count, 2, written as the mask: 0010, one sample
    CHECK(int(std::floor(ruby.alpha * 4.f + 0.125f)) == 2 && std::popcount(2u) == 1);
    // @question -0.180: the ruby's centre x in the half's clip space; its y and radius
    CHECK(Near(ruby.x / 256.f - 1.f, -0.180, 0.001) && Near(ruby.y / 128.f - 1.f, -0.180, 0.001));
    // a04: floor(1.5 + 0.5) = 2 everywhere; the spec's pixel (230, 486) keeps 1 with the dither
    CHECK(int(std::floor(sapphire.alpha * 4.f + 0.5f)) == 2 && std::popcount(unsigned(Mask(sapphire, 230, 486))) == 1);
    // the disc: 64 triangles, 192 vertices; the push block 40 bytes
    CHECK(64 * 3 == 192 && sizeof(Pane) == 40u);
    // the spec's pixels of one pane over the cream: the ruby keeps 2, the emerald 3, the sapphire 1 or 2
    CHECK(Bytes(Stippled(150, 326, kCream), 234, 133, 128, 1) && Bytes(Stippled(350, 326, kCream), 88, 200, 108, 1));
    CHECK(Bytes(Stippled(230, 486, kCream), 187, 193, 211, 1) && Bytes(Stippled(231, 486, kCream), 138, 158, 217, 1));
}

// ================= Step 10: each pane its own samples =================
TRACE(step10)
{
    int bits = 0b0111;                  // three samples kept: 0, 1 and 2
    int up = bits << 2;                 // 28, or 11100: turned by 2, bit 4 has left the four
    CHECK(up == 28);
    int back = bits >> (4 - 2);         // 1, or 0001: the bit that left, back at the bottom
    CHECK(back == 1);
    int mask = (up | back) & 15;        // 13, or 1101: samples 0, 2 and 3
    CHECK(mask == 13);
}
TRACE(byhand_step10)
{
    // @question 14: the emerald, 0111 turned by 1, is 1110
    CHECK(Mask(kPanes[1], 230, 486) == 14);
    // @question 1: the sapphire keeping 1, turned by 0: bits >> 4 is 0, the mask stays 0001
    CHECK(Mask(kPanes[2], 230, 486) == 1 && (1 >> 4) == 0);
    // the ruby: 0011 turned by 2, 1100
    CHECK(Mask(kPanes[0], 230, 486) == 12);
    // the figure: at (256, 384), all three over every sample: the ruby wins 2 and 3, the emerald 1, the sapphire 0
    int ruby = 0;
    for (int s = 0; s < 4; ++s)
        ruby += (Mask(kPanes[0], 256, 384) >> s) & 1;
    CHECK(ruby == 2 && Bytes(Stippled(256, 384, kCream), 134, 89, 102, 1));
    // @question 184: (256, 326): ruby, ruby, emerald, cream; the whole colour (184, 124, 96)
    const glm::vec3 shared = Stippled(256, 326, kCream);
    CHECK(Byte(shared.x) == 184 && Bytes(shared, 184, 124, 96, 0));
    CHECK(Near((0.90 + 0.90 + 0.15 + 0.93) / 4 * 255, 183.6, 0.05));
    // (310, 426): the emerald keeps 1, 2, 3; the sapphire sample 0 there
    CHECK(Bytes(Stippled(310, 426, kCream), 38, 166, 114, 1));
    // a03, every mask from sample 0: at (256, 384) the sapphire keeps no sample of its own
    CHECK(!Bytes(Stippled(256, 384, kCream, false), 134, 89, 102, 3));
}

// ================= Step 11: the blended half =================
TRACE(step11)
{
    glm::vec3 cream{0.93f, 0.89f, 0.80f};
    glm::vec4 ruby{0.90f, 0.15f, 0.20f, 0.5f};
    glm::vec3 over = glm::vec3(ruby) * ruby.a + cream * (1.f - ruby.a);   // 0.915, 0.52, 0.5: (233, 133, 128) as bytes
    CHECK(Near(over.x, 0.915, 1e-6) && Near(over.y, 0.52, 1e-6) && Near(over.z, 0.5, 1e-6) && Bytes(over, 233, 133, 128, 0));
}
TRACE(byhand_step11)
{
    const PaneDesc &ruby = kPanes[0], &emerald = kPanes[1], &sapphire = kPanes[2];
    // the further cases: the spec's expected colours, within 1 of the blend worked in floats
    CHECK(Bytes(Over(kCream, ruby), 233, 132, 128, 1));
    CHECK(Bytes(Over(Over(kCream, emerald), ruby), 158, 119, 80, 1));
    CHECK(Bytes(Over(Over(Over(kCream, sapphire), emerald), ruby), 149, 112, 81, 1));
    CHECK(Bytes((Over(kSlate, ruby) * 2.f + kSlate * 2.f) / 4.f, 92, 48, 61, 1));
    // a12, the list's order: the emerald over the ruby, (86, 176, 89)
    CHECK(Bytes(Over(Over(kCream, ruby), emerald), 86, 176, 89, 1));
    // a13, Opaque: the ruby's own colour, (230, 38, 51)
    CHECK(Bytes(ruby.colour, 230, 38, 51, 0));
    // sorted far to near: the sapphire first, the ruby last
    std::array<PaneDesc, 3> panes = kPanes;
    std::sort(panes.begin(), panes.end(), [](const PaneDesc& a, const PaneDesc& b) { return a.depth > b.depth; });
    CHECK(panes[0].depth == 0.7f && panes[2].depth == 0.3f);
}

// ================= Step 12: App B, the sky =================
TRACE(step12)
{
    float h = (10.5f / 512.f) * 2.f - 1.f;    // -0.959: row 10's clip y at its centre; -1 is the top, 1 the bottom
    CHECK(Near(h, -0.959, 0.0005));
    glm::vec3 sky = glm::mix(glm::vec3{0.85f, 0.90f, 0.95f}, glm::vec3{0.38f, 0.62f, 0.92f}, -h);   // 0.399, 0.631, 0.921: (102, 161, 235)
    CHECK(Near(sky.x, 0.399, 0.0005) && Near(sky.y, 0.631, 0.0005) && Near(sky.z, 0.921, 0.0005) && Bytes(sky, 102, 161, 235, 0));
}
TRACE(byhand_step12)
{
    // row 255: h = -0.002, the horizon's sky, (217, 229, 242)
    const float h = (255.5f / 512.f) * 2.f - 1.f;
    CHECK(Near(h, -0.002, 0.0005));
    CHECK(Bytes(glm::mix(glm::vec3{0.85f, 0.90f, 0.95f}, glm::vec3{0.38f, 0.62f, 0.92f}, -h), 217, 229, 242, 0));
}

// ================= Step 13: the grass, and the hedges =================
TRACE(step13)
{
    std::vector<uint32_t> texels = PaintGrass(105);   // 16384 texels: 128 x 128, r g b a in one uint32_t each
    CHECK(texels.size() == 16384u);
    uint32_t alpha = texels[0] >> 24;                  // 0: the top left texel is a gap between blades
    CHECK(alpha == 0u);
    Resources::ImageBuilder builder;
    builder.SetExtent(128, 128).SetFormat(VK_FORMAT_R8G8B8A8_UNORM).SetMipLevels(8);
    VkBufferImageCopy level0 = Resources::MakeBufferImageCopy(builder.Desc(), 0, 0, 1, 0);       // 128 x 128 texels from byte 0
    CHECK(level0.bufferOffset == 0u && level0.imageExtent.width == 128u && level0.imageExtent.height == 128u &&
          level0.imageSubresource.mipLevel == 0u);
    VkBufferImageCopy level1 = Resources::MakeBufferImageCopy(builder.Desc(), 1, 0, 1, 65536);   // 64 x 64 from byte 65536
    CHECK(level1.bufferOffset == 65536u && level1.imageExtent.width == 64u && level1.imageExtent.height == 64u &&
          level1.imageSubresource.mipLevel == 1u && 128u * 128u * 4u == 65536u);
    glm::vec3 eye{0.f, 0.35f, 0.f};                    // the camera, 0.35 above the path
    glm::mat4 camera = Common::Perspective(glm::radians(50.f), 1.f, 0.1f, 100.f) *
                       Common::LookAt(eye, eye + glm::vec3{0.f, 0.f, -1.f});
    glm::vec4 clip = camera * glm::vec4(0.8f, 0.35f, -60.f, 1.f);   // the right hedge's far end, at the camera's height
    float column = (clip.x / clip.w * 0.5f + 0.5f) * 512.f;         // 263.3: 7 pixels right of the middle column
    CHECK(Near(column, 263.3, 0.05) && Near(clip.y / clip.w, 0.0, 1e-6));
}
TRACE(byhand_step13)
{
    struct Corner
    {
        glm::vec3 position;
        glm::vec2 uv;
    };
    CHECK(sizeof(Corner) == 20u && offsetof(Corner, uv) == 12u);
    // r is the lowest byte, the first in memory on this machine
    const uint32_t packed = 0x11u | 0x22u << 8u | 0x33u << 16u | 0x44u << 24u;
    unsigned char first = 0;
    std::memcpy(&first, &packed, 1);
    CHECK(first == 0x11u);
}

// ================= Step 14: the levels =================
TRACE(step14)
{
    std::vector<uint32_t> level{0xFF204D1Au, 0x00204D1Au, 0x00204D1Au, 0xFF204D1Au};   // 2 x 2: two blade texels, two gaps
    std::vector<uint32_t> next = NextLevel(level, 2);                                   // one texel, 0x80204D1A: alpha 128
    CHECK(next.size() == 1u && next[0] == 0x80204D1Au);
}
TRACE(byhand_step14)
{
    // the further cases: (255 + 2) / 4 = 64, (765 + 2) / 4 = 191
    CHECK(NextLevel({0xFF000000u, 0u, 0u, 0u}, 2)[0] >> 24 == 64u);
    CHECK(NextLevel({0xFF000000u, 0xFF000000u, 0xFF000000u, 0u}, 2)[0] >> 24 == 191u);
    // all 8 levels: 87380 bytes; the means renders/levels.out logs, level 0 and level 7
    std::vector<uint32_t> level = PaintGrass(105);
    uint32_t texels = 0u, levels = 0u;
    double first = 0.0, last = 0.0;
    for (uint32_t size = 128u; size >= 1u; size /= 2u)
    {
        texels += size * size;
        ++levels;
        if (size == 128u)
            first = MeanAlpha(level);
        if (size == 1u)
            last = MeanAlpha(level);
        else
            level = NextLevel(level, size);
    }
    CHECK(levels == 8u && texels * 4u == 87380u);
    CHECK(Near(first, 0.30377197, 1e-6) && Near(last, 0.30588236, 1e-6));
}

// ================= Step 15: alpha to coverage, set at draw time =================
TRACE(step15)
{
    std::array states{VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT, VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    Pipelines::DynamicStateTracker t;
    t.BindPipeline(states);                              // three dynamic states, none set
    t.Set(VK_DYNAMIC_STATE_VIEWPORT);
    t.Set(VK_DYNAMIC_STATE_SCISSOR);
    std::vector<std::string> lacking = t.CheckDraw();    // one: "dynamic state 1000455007 is dynamic in the bound pipeline and has no value set"
    CHECK(lacking.size() == 1u && lacking[0] == "dynamic state 1000455007 is dynamic in the bound pipeline and has no value set");
    t.Set(VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT);
    lacking = t.CheckDraw();                             // none: the draw may go
    CHECK(lacking.empty());
}
TRACE(byhand_step15)
{
    // 1000455007 is VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT
    CHECK(int(VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT) == 1000455007);
    // the far end: 0.24 of the way from sky (0.8908) to grass (0.3543), at 0.760
    CHECK(Near((0.8908 - 0.760) / (0.8908 - 0.3543), 0.24, 0.005));
    // the fragment's push range starts after the camera's matrix
    CHECK(sizeof(glm::mat4) == 64u);
    // set once, before the left hedge: the value off stays for the right hedge's draw
    std::array<VkDynamicState, 3> states{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR,
                                         VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT};
    Pipelines::DynamicStateTracker tracker;
    tracker.BindPipeline(states);
    tracker.Set(VK_DYNAMIC_STATE_VIEWPORT);
    tracker.Set(VK_DYNAMIC_STATE_SCISSOR);
    tracker.Set(VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT);
    tracker.BindPipeline(states);   // the right hedge's bind, the same pipeline
    tracker.Set(VK_DYNAMIC_STATE_VIEWPORT);
    tracker.Set(VK_DYNAMIC_STATE_SCISSOR);
    CHECK(tracker.CheckDraw().empty());   // the tracker finds nothing: run b12 fails on the picture, not stage 4
}
