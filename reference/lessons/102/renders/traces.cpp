// Lesson 102's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 102 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (ImageBuilder, ViewTypeFor,
// MakeBufferImageCopy, MakeResolvingColorAttachment, DynamicStride, ValidateDynamicOffsets) and work the apps'
// arithmetic as the READMEs and the answer give it (Beam, the sampler's linear read, the rate decision, the street's
// cell and normal, the grain, the emulation's shading point, RateCode, the rings). What the apps do with each mistake
// is measured by renders/appvariants.py, not here: the byhand_ traces check the arithmetic of the By-hand answers and
// the @question numbers. The tile counts (1521, 496, 2079 for App A; 484, 1092, 2520 for App B) are what
// renders/figures.out and the reference app's log line (renders/appvariants.out) give; byhand_step10 and
// byhand_step15 work them here and check that they agree.
#include <Descriptors/DescriptorCommands.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Rasterizer/Multisample.hpp>
#include <Resources/Image.hpp>
#include <Resources/ImageView.hpp>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using namespace FRG;

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }

// App B's public struct, as Step 16 asks for it.
struct Mandala
{
    struct Slice
    {
        glm::vec4 colour;
        glm::vec4 shape;
    };
};

// ---- App A: the README's beam, copied (Apps/102a/README.md, answer/a/Source/Spotlight.cpp) ----
static float Smooth(float e0, float e1, float x)
{
    const float t = std::clamp((x - e0) / (e1 - e0), 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}
static float Beam(float u)
{
    return (1.f - 0.3f * Smooth(0.f, 0.4f, u)) * (1.f - Smooth(0.6f, 1.f, u));
}
// The beam's 256 texels, as MakeBeam fills them.
static const std::vector<uint8_t>& BeamTexels()
{
    static std::vector<uint8_t> texels = [] {
        std::vector<uint8_t> t(256);
        for (uint32_t i = 0u; i < 256u; ++i)
            t[i] = static_cast<uint8_t>(std::lround(Beam((static_cast<float>(i) + 0.5f) / 256.f) * 255.f));
        return t;
    }();
    return texels;
}
// The sampler's read of the beam at u: linear between texel centres, clamped to the edge (worked on the CPU).
static float Sample(float u)
{
    const std::vector<uint8_t>& t = BeamTexels();
    const float x = u * 256.f - 0.5f;
    const int   i = static_cast<int>(std::floor(x));
    const float f = x - static_cast<float>(i);
    const float a = t[std::clamp(i, 0, 255)] / 255.f, b = t[std::clamp(i + 1, 0, 255)] / 255.f;
    return a + (b - a) * f;
}
// rates.comp's decision for a tile, the lamp at (300, 228), radius 210.
static uint32_t StreetCode(int tx, int ty)
{
    const glm::vec2 foot{300.f, 228.f};
    const glm::vec2 lo      = glm::vec2(tx, ty) * 8.f;
    const glm::vec2 nearest = glm::clamp(foot, lo, lo + 8.f);
    const float     light   = Sample(glm::distance(nearest, foot) / 210.f);
    return light >= 0.30f ? 0u : light >= 0.04f ? 4u : 5u;
}
// The README's grain: +1 or -1 at a pixel's centre, 0 on a whole number, each way.
static float Grain(glm::vec2 p)
{
    return 0.5f * (std::sin(3.14159265f * std::fmod(p.x, 2.f)) + std::sin(3.14159265f * std::fmod(p.y, 2.f)));
}
// The emulation's shading point for a pixel's gl_FragCoord and its tile's code.
static glm::vec2 AreaCentre(glm::vec2 frag, uint32_t code)
{
    const glm::vec2 size{static_cast<float>(1u << ((code >> 2) & 3u)), static_cast<float>(1u << (code & 3u))};
    return (glm::floor(frag / size) + 0.5f) * size;
}

// ---- App B: the answer's RateCode and rings (answer/b/Source/Mandala.cpp) ----
static uint8_t RateCode(uint32_t width, uint32_t height)
{
    return static_cast<uint8_t>(std::countr_zero(width) << 2 | std::countr_zero(height));
}
static uint8_t RingCode(uint32_t tx, uint32_t ty)
{
    const float d = std::hypot((static_cast<float>(tx) + 0.5f) * 8.f - 256.f, (static_cast<float>(ty) + 0.5f) * 8.f - 256.f);
    return d < 100.f ? RateCode(1u, 1u) : d < 180.f ? RateCode(2u, 1u) : RateCode(2u, 2u);
}

// The specification's combine of two rates: KEEP gives the first, REPLACE the second.
static VkExtent2D Combine(VkFragmentShadingRateCombinerOpKHR op, VkExtent2D a, VkExtent2D b)
{
    return op == VK_FRAGMENT_SHADING_RATE_COMBINER_OP_REPLACE_KHR ? b : a;
}

// ================= Step 1: the codes, and the shader's runs for one 8 x 8 tile =================
TRACE(byhand_step1)
{
    // the table: 1 x 1 code 0, 64 runs; 2 x 1 code 4, 32; 2 x 2 code 5, 16; 4 x 4 code 10, 4
    CHECK(((0u << 2) | 0u) == 0u && 64u / (1u * 1u) == 64u);
    CHECK(((1u << 2) | 0u) == 4u && 64u / (2u * 1u) == 32u);
    CHECK(((1u << 2) | 1u) == 5u && 64u / (2u * 2u) == 16u);
    CHECK(((2u << 2) | 2u) == 10u && 64u / (4u * 4u) == 4u);
    // the decoding: width 2^((texel / 4) & 3), height 2^(texel & 3)
    CHECK((1u << ((10u / 4u) & 3u)) == 4u && (1u << (10u & 3u)) == 4u && (1u << ((4u / 4u) & 3u)) == 2u &&
          (1u << (4u & 3u)) == 1u);
    // Step 4: (4 << 2) | 4 = 20 decodes as 2 x 1
    CHECK(((4u << 2) | 4u) == 20u && (1u << ((20u / 4u) & 3u)) == 2u && (1u << (20u & 3u)) == 1u);
}

// ================= Step 8: the night =================
TRACE(step8)
{
    VkClearColorValue night{{0.03f, 0.03f, 0.05f, 1.f}};  // the night: red 0.03, green 0.03, blue 0.05, alpha 1
    CHECK(night.float32[0] == 0.03f && night.float32[1] == 0.03f && night.float32[2] == 0.05f && night.float32[3] == 1.f);
    long red  = std::lround(night.float32[0] * 255.f);    // 8: the target keeps a byte; green 8 too
    CHECK(red == 8 && std::lround(night.float32[1] * 255.f) == 8);
    long blue = std::lround(night.float32[2] * 255.f);    // 13
    CHECK(blue == 13);
}

// ================= Step 9: the beam =================
TRACE(step9)
{
    long axis = std::lround(Beam((0 + 0.5f) / 256.f) * 255.f);       // 255: texel 0, full light on the beam's axis
    CHECK(axis == 255 && BeamTexels()[0] == 255);
    long falling = std::lround(Beam((64 + 0.5f) / 256.f) * 255.f);    // 202: texel 64, falling from the axis
    CHECK(falling == 202 && BeamTexels()[64] == 202);
    long edge = std::lround(Beam((255 + 0.5f) / 256.f) * 255.f);     // 0: texel 255, the pool's edge, no light
    CHECK(edge == 0 && BeamTexels()[255] == 0);
    Resources::ImageBuilder builder;
    builder.SetType(VK_IMAGE_TYPE_1D).SetExtent(256u, 1u).SetFormat(VK_FORMAT_R8_UNORM);
    VkImageViewType view = Resources::ViewTypeFor(builder.Desc());                         // VK_IMAGE_VIEW_TYPE_1D
    CHECK(view == VK_IMAGE_VIEW_TYPE_1D);
    VkBufferImageCopy region = Resources::MakeBufferImageCopy(builder.Desc(), 0u, 0u, 1u);  // 256 x 1 x 1 texels, from byte 0
    CHECK(region.imageExtent.width == 256u && region.imageExtent.height == 1u && region.imageExtent.depth == 1u &&
          region.bufferOffset == 0u && region.imageSubresource.mipLevel == 0u &&
          region.imageSubresource.layerCount == 1u);
}
TRACE(byhand_step9)
{
    // Q: texel 200: 100; u = 200.5 / 256 = 0.783, where the beam is 0.394
    CHECK(BeamTexels()[200] == 100 && Near(200.5 / 256.0, 0.783, 0.0005) && Near(Beam(200.5f / 256.f), 0.394, 0.0005));
    // Q: a read at u = 1, and past it: 0, the last texel's value (clamped to the edge)
    CHECK(Sample(1.0f) == 0.f && Sample(1.5f) == 0.f);
    // a read at u = 0: 1, texel 0's value
    CHECK(Near(Sample(0.f), 1.0, 1e-6));
    // with repeat, u = 1 reads halfway between texel 255 (0) and texel 0 (255), wrapped: 0.5, half the axis light
    CHECK(Near((BeamTexels()[255] + BeamTexels()[0]) / 2.0 / 255.0, 0.5, 1e-9) && Near(1.0f * 256.f - 0.5f, 255.5, 1e-9));
}

// ================= Step 10: the decision =================
TRACE(step10)
{
    glm::vec2 foot{300.f, 228.f};                           // the lamp's foot; its pool's radius is 210
    glm::ivec2 tile{58, 33};                                // a tile at the pool's edge
    glm::vec2 lo = glm::vec2(tile) * 8.f;                   // (464, 264): its top-left corner
    CHECK(lo == glm::vec2(464.f, 264.f));
    glm::vec2 nearest = glm::clamp(foot, lo, lo + 8.f);     // (464, 264): of its points, the nearest to the foot
    CHECK(nearest == glm::vec2(464.f, 264.f));
    float u = glm::distance(nearest, foot) / 210.f;         // 0.800
    CHECK(Near(u, 0.800, 0.0005));
    float light = Sample(u);                                // 0.351: at least 0.30, so 1 x 1, code 0
    CHECK(Near(light, 0.351, 0.0005) && StreetCode(58, 33) == 0u);
    float atCentre = Sample(glm::distance(lo + 4.f, foot) / 210.f);  // 0.290: under 0.30, so 2 x 1 there
    CHECK(Near(atCentre, 0.290, 0.0005));
}
TRACE(byhand_step10)
{
    // @question: tile (60, 28): nearest point (480, 228), u 0.857, light 0.204, code 4
    {
        const glm::vec2 lo = glm::vec2(60, 28) * 8.f;
        const glm::vec2 nearest = glm::clamp(glm::vec2(300.f, 228.f), lo, lo + 8.f);
        CHECK(nearest == glm::vec2(480.f, 228.f));
        const float u = glm::distance(nearest, glm::vec2(300.f, 228.f)) / 210.f;
        CHECK(Near(u, 0.857, 0.0005) && Near(Sample(u), 0.204, 0.0005) && StreetCode(60, 28) == 4u);
    }
    // @question: tile (37, 28) holds the foot: u 0, light 1, code 0; tile (0, 0): light 0, code 5
    CHECK(StreetCode(37, 28) == 0u && StreetCode(0, 0) == 5u);
    // @question: a target of 500 x 500: 63 tiles across, 8 groups, 64 invocations, 1 past the last tile
    CHECK((500u + 7u) / 8u == 63u && (63u + 7u) / 8u == 8u && 8u * 8u - 63u == 1u);
    // 512 x 512: 64 tiles, 8 groups exactly
    CHECK((512u + 7u) / 8u == 64u && (64u + 7u) / 8u == 8u && 8u * 8u - 64u == 0u);
    // the tiles of each code over the whole target (renders/figures.out): 1521, 496, 2079
    int counts[16] = {};
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x)
            ++counts[StreetCode(x, y)];
    CHECK(counts[0] == 1521 && counts[4] == 496 && counts[5] == 2079);
    // codes: 1 x 1 is 0, 2 x 1 is (1 << 2) | 0 = 4, 2 x 2 is (1 << 2) | 1 = 5; the sizes written: (2 << 2) | 2 = 10, 4 x 4
    CHECK(((1u << 2) | 0u) == 4u && ((1u << 2) | 1u) == 5u && ((2u << 2) | 2u) == 10u && ((2u << 2) | 1u) == 9u);
    // 9 decoded: width 2^((9 >> 2) & 3) = 4, height 2^(9 & 3) = 2: 4 x 2
    CHECK((1u << ((9u >> 2) & 3u)) == 4u && (1u << (9u & 3u)) == 2u);
    // the push block: foot at byte 0, height at 8, radius at 12, 16 bytes
    struct Lamp { float x, y, height, radius; };
    CHECK(sizeof(Lamp) == 16u && offsetof(Lamp, height) == 8u && offsetof(Lamp, radius) == 12u);
}

// ================= Step 11: the street =================
TRACE(step11)
{
    glm::vec2 p{385.5f, 357.5f};                              // pixel (385, 357)'s centre: its shading point, for now
    float row = std::floor(p.y / 32.f);                       // 11: an odd row, shifted half a cell across
    CHECK(row == 11.f);
    glm::vec2 q{p.x + 16.f, p.y};                             // (401.5, 357.5)
    CHECK(q == glm::vec2(401.5f, 357.5f));
    glm::vec2 cell = glm::floor(q / 32.f);                    // (12, 11)
    CHECK(cell == glm::vec2(12.f, 11.f));
    glm::vec2 local = q - (cell + 0.5f) * 32.f;               // (1.5, -10.5): 10.6 from the cell's centre, inside 14
    CHECK(local == glm::vec2(1.5f, -10.5f) && Near(glm::length(local), 10.6, 0.05));
    glm::vec3 slope(2.f * 6.f * local / (14.f * 14.f), 1.f);  // (0.092, -0.643, 1): 1.19 long
    CHECK(Near(slope.x, 0.092, 0.0005) && Near(slope.y, -0.643, 0.0005) && Near(glm::length(slope), 1.19, 0.005));
    glm::vec3 N = glm::normalize(slope);                      // (0.077, -0.539, 0.839): 1 long
    CHECK(Near(N.x, 0.077, 0.0005) && Near(N.y, -0.539, 0.0005) && Near(N.z, 0.839, 0.0005));
    float grain = Grain(p);                                   // -1: at a pixel's centre the grain is +1 or -1 each way
    CHECK(Near(grain, -1.0, 1e-5));
}
TRACE(byhand_step11)
{
    // the dome's normal before normalize is longest at the rim, local 14 long: 1.32
    CHECK(Near(std::sqrt(1.0 + std::pow(12.0 * 14.0 / 196.0, 2)), 1.32, 0.005));
    // pixel (386, 357)'s centre: grain (+1 + -1) / 2 = 0; pixel (385, 356)'s: (-1 + +1) / 2 = 0; (386, 356): +1
    CHECK(Near(Grain({386.5f, 357.5f}), 0.0, 1e-5) && Near(Grain({386.5f, 356.5f}), 1.0, 1e-5));
    // the triangle's corners (-1, -1), (-1, 3), (3, -1) cover the square from -1 to 1: its long side, from (-1, 3)
    // to (3, -1), passes through the square's corner (1, 1) at its middle
    CHECK(glm::mix(glm::vec2(-1.f, 3.f), glm::vec2(3.f, -1.f), 0.5f) == glm::vec2(1.f, 1.f));
}

// ================= Step 12: the emulation =================
TRACE(step12)
{
    glm::vec2 frag{472.5f, 181.5f};                                        // gl_FragCoord of pixel (472, 181)
    glm::ivec2 tile = glm::ivec2(frag) / 8;                                 // (59, 22)
    CHECK(tile == glm::ivec2(59, 22));
    uint32_t code = 4u;                                                     // what rates.comp wrote there: 2 x 1
    CHECK(StreetCode(59, 22) == code);
    uint32_t width = 1u << ((code >> 2) & 3u);                              // 2
    uint32_t height = 1u << (code & 3u);                                    // 1
    CHECK(width == 2u && height == 1u);
    glm::vec2 size{float(width), float(height)};                            // (2, 1)
    glm::vec2 area = glm::floor(frag / size);                               // (236, 181): the 237th area of its row
    CHECK(area == glm::vec2(236.f, 181.f));
    glm::vec2 point = (area + 0.5f) * size;                                 // (473, 181.5): between pixels 472 and 473
    CHECK(point == glm::vec2(473.f, 181.5f) && AreaCentre(frag, code) == point);
    float grain = Grain(point);                                             // -0.5: x on a whole number gives 0
    CHECK(Near(grain, -0.5, 1e-5));
}
TRACE(byhand_step12)
{
    // @question: pixel (142, 6): tile (17, 0), code 5, point (143, 7), grain 0
    CHECK(StreetCode(17, 0) == 5u);
    CHECK(AreaCentre({142.5f, 6.5f}, 5u) == glm::vec2(143.f, 7.f) && Near(Grain({143.f, 7.f}), 0.0, 1e-5));
    // @question: pixel (473, 181): the same point as (472, 181)
    CHECK(AreaCentre({473.5f, 181.5f}, 4u) == glm::vec2(473.f, 181.5f));
    // @question: a tile of 8 x 8 pixels at 2 x 2: 16 areas
    CHECK((8u / 2u) * (8u / 2u) == 16u);
    // @question: a full-rate pixel's point is its own centre
    CHECK(AreaCentre({100.5f, 50.5f}, 0u) == glm::vec2(100.5f, 50.5f));
    // a05: the area's corner, floor(p / size) * size: at full rate (100, 50), where the grain is 0
    CHECK(Near(Grain(glm::floor(glm::vec2(100.5f, 50.5f))), 0.0, 1e-5));
    // a07: width and height swapped: code 4 read as 1 x 2: pixel (472, 181)'s point (472.5, 181)
    CHECK(AreaCentre({472.5f, 181.5f}, 1u) == glm::vec2(472.5f, 181.f));
}

// ================= Step 13: the GPU's path =================
TRACE(step13)
{
    VkExtent2D pipeline{1u, 1u}, primitive{1u, 1u}, attachment{2u, 1u};                  // a pixel at the pool's edge
    VkExtent2D first = Combine(VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR, pipeline, primitive);    // 1 x 1: the pipeline's
    CHECK(first.width == 1u && first.height == 1u);
    VkExtent2D used = Combine(VK_FRAGMENT_SHADING_RATE_COMBINER_OP_REPLACE_KHR, first, attachment);    // 2 x 1: the rate image's
    CHECK(used.width == 2u && used.height == 1u);
    VkExtent2D kept = Combine(VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR, first, attachment);       // 1 x 1: KEEP twice
    CHECK(kept.width == 1u && kept.height == 1u);
}
TRACE(byhand_step13)
{
    // your GPU's texel sizes, smallest and largest, both 8 x 8: 8 lies between them
    const VkExtent2D least{8u, 8u}, most{8u, 8u};
    CHECK(least.width <= 8u && 8u <= most.width && least.height <= 8u && 8u <= most.height);
    // a GPU whose smallest texel is 16 x 16: 8 is outside, the app emulates
    const VkExtent2D least16{16u, 16u};
    CHECK(!(least16.width <= 8u));
}

// ================= Step 14: four samples =================
TRACE(step14)
{
    VkImageView samplesView = VK_NULL_HANDLE, targetView = VK_NULL_HANDLE;  //~
    VkRenderingAttachmentInfo colour = Rasterizer::MakeResolvingColorAttachment(samplesView, targetView, VkClearColorValue{});
    // colour.loadOp: CLEAR; colour.storeOp: DONT_CARE, the samples are not kept; colour.resolveMode: AVERAGE
    CHECK(colour.loadOp == VK_ATTACHMENT_LOAD_OP_CLEAR && colour.storeOp == VK_ATTACHMENT_STORE_OP_DONT_CARE &&
          colour.resolveMode == VK_RESOLVE_MODE_AVERAGE_BIT);
    // colour.imageLayout and colour.resolveImageLayout: COLOR_ATTACHMENT_OPTIMAL
    CHECK(colour.imageLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL &&
          colour.resolveImageLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
}

// ================= Step 15: the rings =================
TRACE(step15)
{
    uint8_t full = RateCode(1u, 1u);                                          // 0
    CHECK(full == 0u);
    uint8_t wide = RateCode(2u, 1u);                                          // 4: log2 of 2 is 1, shifted left by 2
    CHECK(wide == 4u);
    uint8_t coarse = RateCode(2u, 2u);                                        // 5: 4, ORed with 1
    CHECK(coarse == 5u);
    float d = std::hypot((31 + 0.5f) * 8.f - 256.f, (20 + 0.5f) * 8.f - 256.f);  // 92.1: tile (31, 20), 1 x 1
    CHECK(Near(d, 92.1, 0.05) && RingCode(31u, 20u) == 0u);
}
TRACE(byhand_step15)
{
    // @byhand: tile (31, 10): centre (252, 84), 172.0 from the middle: 2 x 1, code 4
    CHECK(Near(std::hypot(252.f - 256.f, 84.f - 256.f), 172.0, 0.05) && RingCode(31u, 10u) == 4u);
    // tile (0, 0): centre (4, 4), 356.4: 2 x 2, code 5
    CHECK(Near(std::hypot(4.f - 256.f, 4.f - 256.f), 356.4, 0.05) && RingCode(0u, 0u) == 5u);
    // the counts of the log line: 484, 1092, 2520, 4096 in all
    int counts[16] = {};
    for (uint32_t y = 0u; y < 64u; ++y)
        for (uint32_t x = 0u; x < 64u; ++x)
            ++counts[RingCode(x, y)];
    CHECK(counts[0] == 484 && counts[4] == 1092 && counts[5] == 2520 && 484 + 1092 + 2520 == 4096);
    // b01: the sizes written, (w << 2) | h: 1 x 1 becomes 5, 2 x 2; b04: the height in bits 2 and 3: 2 x 1 becomes 1
    CHECK(((1u << 2) | 1u) == 5u && ((std::countr_zero(1u) << 2) | std::countr_zero(2u)) == 1);
    // countr_zero: of 1 is 0, of 2 is 1, of 4 is 2
    CHECK(std::countr_zero(1u) == 0 && std::countr_zero(2u) == 1 && std::countr_zero(4u) == 2);
}

// ================= Step 16: the slices =================
TRACE(step16)
{
    std::vector<Descriptors::DescriptorBinding> bindings{{0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1u, VK_SHADER_STAGE_VERTEX_BIT}};  //~
    VkPhysicalDeviceLimits limits{};  //~
    limits.minUniformBufferOffsetAlignment = 16u;  //~
    VkDeviceSize stride = Descriptors::DynamicStride(sizeof(Mandala::Slice), 16u);   // 32: already a multiple of 16
    CHECK(stride == 32u);
    std::array<uint32_t, 1> gold{static_cast<uint32_t>(2u * stride)};                // 64: slice 2, the gold ring's
    CHECK(gold[0] == 64u);
    std::vector<std::string> problems = Descriptors::ValidateDynamicOffsets(bindings, gold, limits);  // none
    CHECK(problems.empty());
}
TRACE(byhand_step16)
{
    VkPhysicalDeviceLimits limits{};
    limits.minUniformBufferOffsetAlignment = 16u;
    // b13: a plain uniform buffer, one offset given: the message the app's Setup returns
    const std::vector<Descriptors::DescriptorBinding> plain{{0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1u, VK_SHADER_STAGE_VERTEX_BIT}};
    const std::array<uint32_t, 1> one{32u};
    const std::vector<std::string> p = Descriptors::ValidateDynamicOffsets(plain, one, limits);
    CHECK(p.size() == 1u &&
          p[0] == "dynamic offsets: 1 given, 0 needed, one per dynamic descriptor (VUID-vkCmdBindDescriptorSets-dynamicOffsetCount-00359)");
    // offsets of the four draws: 0, 32, 64, 96
    CHECK(Descriptors::DynamicStride(32u, 16u) * 3u == 96u);
    // a 40-byte slice would need a stride of 48
    CHECK(Descriptors::DynamicStride(40u, 16u) == 48u);
    CHECK(sizeof(Mandala::Slice) == 32u);
    // a petal: 12 slices, two triangles each, 72 vertices
    CHECK(12u * 2u * 3u == 72u);
}

// ================= Step 17: the rings' rates, emulated =================
TRACE(step17)
{
    glm::vec2 frag{256.5f, 100.5f};                             // gl_FragCoord of pixel (256, 100)
    glm::ivec2 texel = glm::ivec2(frag) / 8;                     // (32, 12): texelFetch's coordinates, at level 0
    CHECK(texel == glm::ivec2(32, 12));
    uint32_t code = 4u;                                          // what Step 15 wrote there: the middle ring, 2 x 1
    CHECK(code == RingCode(32u, 12u) && Near(std::hypot(260.f - 256.f, 100.f - 256.f), 156.1, 0.05));
    glm::vec2 size{2.f, 1.f};                                    // decoded as in Step 12
    CHECK(size.x == float(1u << ((code >> 2) & 3u)) && size.y == float(1u << (code & 3u)));
    glm::vec2 point = (glm::floor(frag / size) + 0.5f) * size;   // (257, 100.5): pixels 256 and 257 share it
    CHECK(point == glm::vec2(257.f, 100.5f) && AreaCentre(frag, code) == point && AreaCentre({257.5f, 100.5f}, code) == point);
}
TRACE(byhand_step17)
{
    // b03: the rate read at the pixel, (256, 100): outside the 64 x 64 image
    CHECK(256 >= 64 && 100 >= 64);
    // the outside: pixel (10, 10), tile (1, 1), code 5, point (11, 11)
    CHECK(RingCode(1u, 1u) == 5u && AreaCentre({10.5f, 10.5f}, 5u) == glm::vec2(11.f, 11.f));
}

// ================= Step 18: App B's GPU path =================
TRACE(step18)
{
    uint32_t samples = 4u;                // App B's samples a pixel
    uint32_t covered = 2u * 2u * samples; // 16: one 2 x 2 fragment covers 16 samples
    CHECK(covered == 16u);
    bool fits = covered <= 32u;           // true: your GPU's maxFragmentShadingRateCoverageSamples is 32
    CHECK(fits);
}
