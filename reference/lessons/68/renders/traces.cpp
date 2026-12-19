// Lesson 68's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 68 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (Colour, MipLevelCount, MipExtent,
// StageAccessFor, BarrierFor), and work the shaders' arithmetic as the answer's shaders and the READMEs give it
// (sign.comp's tubes, glow.frag's colour and half texels, ribbons.comp's middle line, brush.frag's bristles, the std430
// layout of Stroke and Vertex). What the apps do with each mistake is measured by renders/appvariants.py, not here: the
// byhand_ traces check the arithmetic of the By-hand answers that are worked, not run, and the parts of each barrier's
// sides that Lesson 66's table gives.
#include <Common/Colour.hpp>
#include <FrameGraph/RenderGraph.hpp>
#include <Resources/Image.hpp>
#include <Resources/ImageView.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

using namespace FRG::Common;
using namespace FRG::FrameGraph;
using namespace FRG::Resources;

static bool Near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }
static long Stored(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded

// =====================================================================================================================
// Step 8: the wall's colour
TRACE(step8)
{
    Colour wall = Colour::FromHex(0x120F2A);        // wall: r 0.071, g 0.059, b 0.165: each byte over 255
    CHECK(Near(wall.r, 0.071f, 0.0005f) && Near(wall.g, 0.059f, 0.0005f) && Near(wall.b, 0.165f, 0.0005f));
    CHECK(Near(wall.r, 0x12 / 255.0f, 1e-6f) && Near(wall.g, 0x0F / 255.0f, 1e-6f) && Near(wall.b, 0x2A / 255.0f, 1e-6f));
    CHECK(Stored(wall.r) == 18 && Stored(wall.g) == 15 && Stored(wall.b) == 42);
    VkClearColorValue clear = wall.AsClearColor();  // clear.float32: 0.071, 0.059, 0.165, 1
    CHECK(clear.float32[0] == wall.r && clear.float32[1] == wall.g && clear.float32[2] == wall.b && clear.float32[3] == 1.0f);
}

// Step 9: the chain's sizes
TRACE(step9)
{
    uint32_t levels = MipLevelCount({256u, 256u});        // 9: 256, 128, 64, 32, 16, 8, 4, 2, 1 texels across
    CHECK(levels == 9u);
    CHECK(MipExtent({256u, 256u, 1u}, 1u).width == 128u && MipExtent({256u, 256u, 1u}, 2u).width == 64u &&
          MipExtent({256u, 256u, 1u}, 3u).width == 32u && MipExtent({256u, 256u, 1u}, 4u).width == 16u &&
          MipExtent({256u, 256u, 1u}, 6u).width == 4u && MipExtent({256u, 256u, 1u}, 7u).width == 2u);
    VkExtent3D fifth = MipExtent({256u, 256u, 1u}, 5u);   // 8 x 8 x 1: level 5, each texel a block of 32 x 32
    CHECK(fifth.width == 8u && fifth.height == 8u && fifth.depth == 1u && 256u / fifth.width == 32u);
    VkExtent3D last = MipExtent({256u, 256u, 1u}, 8u);    // 1 x 1 x 1: level 8, the whole sign in one texel
    CHECK(last.width == 1u && last.height == 1u && last.depth == 1u);
    uint32_t widest = levels - 2u;                        // 7: the largest --widest; level 8 is no glow
    CHECK(widest == 7u && widest + 1u == levels - 1u);
}

// Step 10: one texel on the ring, as sign.comp works it
TRACE(step10)
{
    float px = 192 + 0.5f, py = 112 + 0.5f;                     // texel (192, 112)'s middle
    CHECK(px == 192.5f && py == 112.5f);
    float d = std::fabs(std::hypot(px - 128, py - 112) - 64);   // 0.502: its distance from the ring's middle line
    CHECK(Near(d, 0.502f, 0.0005f));
    float tube = std::clamp(2 - d, 0.0f, 1.0f);                 // 1: within 1 texel, full light
    CHECK(tube == 1.0f && d < 1.0f);
    float green = 0.010f + 4 * 0.85f * tube;                    // 3.41: the wall's green and the ring's, brighter than 1
    CHECK(Near(green, 3.41f, 0.0005f) && green > 1.0f);
}

// Step 11: the dispatch's side of the first barrier, from Lesson 66's table, and the groups
TRACE(step11)
{
    StageAccess written = StageAccessFor(Usage::StorageWrite);  // the dispatch's side: Lesson 66's row for a storage write
    CHECK(written.stage == VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT && written.access == VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT &&
          written.layout == VK_IMAGE_LAYOUT_GENERAL);
    uint32_t groups = 256 / 8;                                  // 32: groups each way, of 8 x 8 invocations
    CHECK(groups == 32u && groups * 8u == 256u);
}

// Step 12: pixel (384, 224) while levels 1 to 8 hold nothing, as glow.frag works it, and half a texel of level 5
TRACE(step12)
{
    float u = (384 + 0.5f) / 512;                // 0.751: the pixel's middle across, inside texel 192 of level 0
    CHECK(Near(u, 0.751f, 0.0005f) && static_cast<int>(u * 256) == 192);
    float red = 1 - std::exp(-0.612f);           // 0.458: level 0's red light there as a colour, stored 117
    CHECK(Near(red, 0.458f, 0.0005f) && Stored(red) == 117 && Near(0.012f + 4 * 0.15f, 0.612f, 1e-6f));
    float green = 1 - std::exp(-3.41f);          // 0.967: its green, stored 247: bright light goes towards 1
    CHECK(Near(green, 0.967f, 0.0005f) && Stored(green) == 247 && green < 1.0f);
    float h5 = 0.5f / 8;                         // 0.0625: half a texel of level 5, 8 texels across, in uv
    CHECK(h5 == 0.0625f && MipExtent({256u, 256u, 1u}, 5u).width == 8u);
}

// Step 13: the fragment shader's side of the barrier, from Lesson 66's table, and the triangle's far corner
TRACE(step13)
{
    StageAccess sampled = StageAccessFor(Usage::SampledTexture);  // the fragment shader's side: Lesson 66's row for a sampled texture
    CHECK(sampled.stage == VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT && sampled.access == VK_ACCESS_2_SHADER_SAMPLED_READ_BIT &&
          sampled.layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    float right = 3 * 0.5f + 0.5f;                                // 2: corner (3, -1)'s u, past the target's right edge at 1
    CHECK(right == 2.0f && right > 1.0f && -1 * 0.5f + 0.5f == 0.0f);
}

// Step 14: one blit, and the barriers of a frame
TRACE(step14)
{
    VkExtent3D from = MipExtent({256u, 256u, 1u}, 4u);   // 16 x 16 x 1: level 4, the blit's source
    CHECK(from.width == 16u && from.height == 16u && from.depth == 1u);
    VkExtent3D to = MipExtent({256u, 256u, 1u}, 5u);     // 8 x 8 x 1: level 5, its destination
    CHECK(to.width == 8u && to.height == 8u && to.depth == 1u);
    float x = (3 + 0.5f) * from.width / to.width;        // 7: texel 3's middle, in level 4's texels: between 6 and 7
    CHECK(x == 7.0f);
    uint32_t blits = 9u - 1u;                            // 8: one for each level after 0
    CHECK(blits == 8u && blits == MipLevelCount({256u, 256u}) - 1u);
    uint32_t between = blits - 1u;                       // 7: a barrier after each blit but the last
    CHECK(between == 7u);
    uint32_t barriers = 1u + 1u + between + 1u;          // 10: vkCmdPipelineBarrier2 calls a frame, the first included
    CHECK(barriers == 10u);
}

// Step 15: the canvas
TRACE(step15)
{
    Colour canvas = Colour::FromHex(0xF2E8D5);        // canvas: r 0.949, g 0.910, b 0.835
    CHECK(Near(canvas.r, 0.949f, 0.0005f) && Near(canvas.g, 0.910f, 0.0005f) && Near(canvas.b, 0.835f, 0.0005f));
    VkClearColorValue clear = canvas.AsClearColor();  // clear.float32: 0.949, 0.910, 0.835, 1: stored 242, 232, 213
    CHECK(clear.float32[0] == canvas.r && clear.float32[1] == canvas.g && clear.float32[2] == canvas.b && clear.float32[3] == 1.0f);
    CHECK(Stored(clear.float32[0]) == 242 && Stored(clear.float32[1]) == 232 && Stored(clear.float32[2]) == 213);
}

// Step 16: the std430 layout of Stroke and Vertex, and the paint buffer
TRACE(step16)
{
    size_t colourAt = 8 + 8;                    // 16: after from and to, two vec2; a vec4 starts on 16
    CHECK(colourAt == 16u && colourAt % 16u == 0u);
    size_t bendAt = colourAt + 16;              // 32: after the colour
    CHECK(bendAt == 32u);
    size_t used = bendAt + 4 + 4;               // 40: after bend and width, two floats
    CHECK(used == 40u);
    size_t stroke = (used + 15) / 16 * 16;      // 48: rounded up to the vec4's 16: 8 bytes unused at the end
    CHECK(stroke == 48u && stroke - used == 8u);
    size_t vertex = 8 + 8 + 16;                 // 32: position and brush, two vec2, then the colour, a vec4 at 16
    CHECK(vertex == 32u && (8u + 8u) % 16u == 0u);
    size_t copied = 5 * stroke;                 // 240: the five strokes, bytes 0 to 239
    CHECK(copied == 240u);
    size_t paint = 1024 + 5 * 256 * 2 * vertex; // 82944: the vertices from 1024, room for 256 sections a stroke
    CHECK(paint == 82944u && paint - 1024u == 81920u && 1024u % 256u == 0u && copied <= 1024u);
}

// Step 17: stroke 0 at its middle, as ribbons.comp works it
TRACE(step17)
{
    float cx = 0.92f - 0.08f, cy = 0.22f - 0.30f;            // chord (0.84, -0.08): stroke 0 from (0.08, 0.30) to (0.92, 0.22)
    CHECK(Near(cx, 0.84f, 1e-5f) && Near(cy, -0.08f, 1e-5f));
    float n = std::hypot(cx, cy);                            // 0.844: the chord's length
    CHECK(Near(n, 0.844f, 0.0005f));
    float sx = -cy / n, sy = cx / n;                         // side (0.095, 0.995): the chord turned a quarter, length 1
    CHECK(Near(sx, 0.095f, 0.0005f) && Near(sy, 0.995f, 0.0005f) && Near(std::hypot(sx, sy), 1.0f, 1e-5f));
    float mx = 0.5f + sx * 0.08f, my = 0.26f + sy * 0.08f;   // (0.508, 0.340): at u = 0.5, the chord's middle pushed by bend
    CHECK(Near(mx, 0.508f, 0.0005f) && Near(my, 0.340f, 0.0005f));
    CHECK(std::lround(mx * 512) == 260 && std::lround(my * 512) == 174);   // the page's "pixel (260, 174)"
    float half = 0.045f * (0.3f + 0.7f * 1.0f);              // 0.045: the half width at the middle, where sin(pi u) is 1
    CHECK(Near(half, 0.045f, 1e-6f) && Near(std::sin(3.14159265f * 0.5f), 1.0f, 1e-6f));
}

// Step 18: the dispatch's groups
TRACE(step18)
{
    uint32_t groupsX = (48 + 63) / 64;   // 1: 48 sections in one group of 64, 16 invocations idle
    CHECK(groupsX == 1u && groupsX * 64u - 48u == 16u);
    uint32_t groupsY = 5;                // 5: one row of groups for each stroke
    CHECK(groupsY == 5u);
}

// Step 19: the middle of stroke 0 as brush.frag paints it
TRACE(step19)
{
    float bristles = 0.5f + 0.5f * std::sin(23 * 0.0f + 2 * std::sin(9 * 0.5f));   // 0.036: the bristles at u 0.5, v 0
    CHECK(Near(bristles, 0.036f, 0.0005f));
    float shade = (0.86f + 0.14f * bristles) * 1.0f;   // 0.865: edge is 1 in the middle, v 0
    CHECK(Near(shade, 0.865f, 0.0005f) && 1.0f - 0.3f * std::pow(std::fabs(0.0f), 6.0f) == 1.0f);
    float blue = (0xA0 / 255.0f) * shade;              // 0.543: the paint 2A4BA0's blue, stored 138
    CHECK(Near(blue, 0.543f, 0.0005f) && Stored(blue) == 138);
    CHECK(Stored((0x2A / 255.0f) * shade) == 36 && Stored((0x4B / 255.0f) * shade) == 65);   // "red and green give 36 and 65"
}

// Step 20: the draws
TRACE(step20)
{
    uint32_t perStroke = 2 * 48;                       // 96: vertices a stroke
    CHECK(perStroke == 96u);
    uint32_t first = 2 * perStroke;                    // 192: stroke 2's first vertex, counted from byte 1024
    CHECK(first == 192u);
    uint32_t strip = perStroke - 2;                    // 94: triangles of one strip
    CHECK(strip == 94u);
    uint32_t list = perStroke / 3;                     // 32: triangles the same vertices make as a list
    CHECK(list == 32u);
}

// =====================================================================================================================
// By hand, worked (the answers that quote a run are checked against renders/appvariants.out, not here)
TRACE(byhand_step8)
{
    // "18, 15, 42 everywhere"; the spec's wall at (490, 30) is 18 15 42 (Apps/68a/expected.spec)
    CHECK(Stored(0x12 / 255.0f) == 18 && Stored(0x0F / 255.0f) == 15 && Stored(0x2A / 255.0f) == 42);
}

TRACE(byhand_step9)
{
    // --widest 7: level 7, 2 by 2
    CHECK(MipExtent({256u, 256u, 1u}, 7u).width == 2u && MipExtent({256u, 256u, 1u}, 7u).height == 2u);
}

static float SegmentDistance(float px, float py, float ax, float ay, float bx, float by)   // sign.comp's Segment
{
    const float abx = bx - ax, aby = by - ay;
    const float t = std::clamp(((px - ax) * abx + (py - ay) * aby) / (abx * abx + aby * aby), 0.0f, 1.0f);
    return std::hypot(px - (ax + t * abx), py - (ay + t * aby));
}

TRACE(byhand_step11)
{
    // the first barrier's destination: Lesson 66's row for a storage write
    CHECK(StageAccessFor(Usage::StorageWrite).stage == VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT &&
          StageAccessFor(Usage::StorageWrite).access == VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT &&
          StageAccessFor(Usage::StorageWrite).layout == VK_IMAGE_LAYOUT_GENERAL);
    // texel (195, 112): 67.502 from the centre, 3.502 from the ring's line, the wall alone
    const float c = std::hypot(195.5f - 128, 112.5f - 112);
    CHECK(Near(c, 67.502f, 0.0005f) && Near(std::fabs(c - 64), 3.502f, 0.0005f) && std::clamp(2 - std::fabs(c - 64), 0.0f, 1.0f) == 0.0f);
    // texel (6, 128): 0.5 from the edge tube's segment, full light, red 4.012
    const float e = SegmentDistance(6.5f, 128.5f, 6, 40, 6, 216);
    CHECK(Near(e, 0.5f, 1e-5f) && std::clamp(2 - e, 0.0f, 1.0f) == 1.0f && Near(0.012f + 4 * 1.00f, 4.012f, 1e-5f));
    // texel (40, 212): the projection clamped to (64, 212), 23.505 away, nothing
    const float b = SegmentDistance(40.5f, 212.5f, 64, 212, 192, 212);
    CHECK(Near(b, 23.505f, 0.0005f) && Near(b, std::hypot(23.5f, 0.5f), 1e-5f) && std::clamp(2 - b, 0.0f, 1.0f) == 0.0f);
    // no invocation past the edge
    CHECK(32 * 8 == 256);
}

TRACE(byhand_step13)
{
    // level 0's barrier: from the dispatch's storage write to the fragment shader's sampled read (Lesson 66's BarrierFor)
    const Barrier toSample = *BarrierFor(Usage::StorageWrite, Usage::SampledTexture);
    CHECK(toSample.srcStage == VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT && toSample.srcAccess == VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT &&
          toSample.oldLayout == VK_IMAGE_LAYOUT_GENERAL && toSample.dstStage == VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT &&
          toSample.dstAccess == VK_ACCESS_2_SHADER_SAMPLED_READ_BIT && toSample.newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    // pixel (384, 224) at this step: 117, 247, 250; blue 1 - exp(-4.03) = 0.982
    const float blue = 1 - std::exp(-(0.030f + 4 * 1.00f));
    CHECK(Near(0.030f + 4 * 1.00f, 4.03f, 1e-5f) && Near(blue, 0.982f, 0.0005f) && Stored(blue) == 250);
    CHECK(Stored(1 - std::exp(-0.612f)) == 117 && Stored(1 - std::exp(-3.41f)) == 247);
    // half a texel of level 5 is 0.0625; from level 0's size, 0.00195; of level 3, 0.0156
    CHECK(0.5f / 8 == 0.0625f && Near(0.5f / 256, 0.00195f, 0.000005f) && Near(0.5f / MipExtent({256u, 256u, 1u}, 3u).width, 0.0156f, 0.00005f));
}

TRACE(byhand_step14)
{
    // a blit's accesses and layouts are the copy rows' (Lesson 66); only the stage differs, BLIT (Step 5, run a03)
    CHECK(StageAccessFor(Usage::TransferDest).access == VK_ACCESS_2_TRANSFER_WRITE_BIT &&
          StageAccessFor(Usage::TransferDest).layout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    CHECK(StageAccessFor(Usage::TransferSource).access == VK_ACCESS_2_TRANSFER_READ_BIT &&
          StageAccessFor(Usage::TransferSource).layout == VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    // a level a blit only read: its source side has no access ("a read leaves nothing to make available")
    CHECK(BarrierFor(Usage::TransferSource, Usage::SampledTexture)->srcAccess == 0u);
    // from level 0, a read of 4 texels at level 5 stands for a block of 32 by 32
    CHECK(256u / MipExtent({256u, 256u, 1u}, 5u).width == 32u);
}

TRACE(byhand_step16)
{
    // Stroke without its two unused floats: 40 bytes (C++ glm types are 4-byte aligned: no rounding); stroke 1 at 40, read at 48
    CHECK(8 + 8 + 16 + 4 + 4 == 40);
    // stroke 3 at byte 144, its colour at 160
    CHECK(3 * 48 == 144 && 3 * 48 + 16 == 160);
    // --sections 4: 8 vertices a stroke, 40 in all, 1280 bytes, 1024 to 2303
    CHECK(2 * 4 == 8 && 5 * 8 == 40 && 40 * 32 == 1280 && 1024 + 1280 - 1 == 2303);
}

TRACE(byhand_step18)
{
    // the barrier after the copy: from the copy's write to the dispatch's storage read (Lesson 66's rows)
    const Barrier toRead = *BarrierFor(Usage::TransferDest, Usage::StorageRead);
    CHECK(toRead.srcStage == VK_PIPELINE_STAGE_2_COPY_BIT && toRead.srcAccess == VK_ACCESS_2_TRANSFER_WRITE_BIT &&
          toRead.dstStage == VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT && toRead.dstAccess == VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
    // bytes 0 to 239: the five strokes
    CHECK(5 * 48 - 1 == 239);
    // u = 0: the middle at from, (0.08, 0.30); half width 0.3 x 0.045 = 0.0135
    const float u = 0.0f;
    const float mx = 0.08f + (0.92f - 0.08f) * u + 0.095f * 0.08f * std::sin(3.14159265f * u);
    const float my = 0.30f + (0.22f - 0.30f) * u + 0.995f * 0.08f * std::sin(3.14159265f * u);
    CHECK(Near(mx, 0.08f, 1e-6f) && Near(my, 0.30f, 1e-6f));
    CHECK(Near(0.045f * (0.3f + 0.7f * std::sqrt(std::sin(3.14159265f * u))), 0.0135f, 1e-6f));
}
