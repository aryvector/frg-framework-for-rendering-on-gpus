// Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
// Lesson 25's measurements on the course's GPU, built with cl against the reference engine (make.py): which pixel centres
// and samples a triangle covers, read back as pixels (# lit, . not, or a count), and what depth bias adds, read back from
// the depth image. The canvas is the tests' own (GpuCanvas.hpp). Positions are given in pixels and turned into clip
// coordinates for the 16 by 16 viewport: x_clip = x / 8 - 1, exact for every position used here.
#include "TestSupport.hpp"
#include "GpuCanvas.hpp"
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Rasterizer/Rasterization.hpp>
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <random>
#include <string>
#include <vector>
using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Resources;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;
using namespace FRG::Rasterizer;

namespace {
const std::string kDir = "MAINTAINERS/generators/test25/";
using Tri = std::array<FramebufferPosition, 3>;

GraphicsPipelineBuilder Pipe(const char* frag, bool additive, VkFormat depth = VK_FORMAT_UNDEFINED,
                             VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT, VkCompareOp compare = VK_COMPARE_OP_ALWAYS)
{
    GraphicsPipelineBuilder b;
    b.AddShader(std::filesystem::path(kDir + "pos4.vert")).AddShader(std::filesystem::path(kDir + frag))
     .AddVertexBinding(0u, 16u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32A32_SFLOAT, 0u).SetCullMode(CullMode::None)
     .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM, additive ? BlendMode::Additive : BlendMode::Opaque).SetSampleCount(samples);
    if (depth != VK_FORMAT_UNDEFINED) b.SetDepthFormat(depth).SetDepthTest(true, compare);
    return b;
}
// Triangles in pixels, as clip coordinates for the viewport (0, 0, 16, 16).
std::vector<float> Clip(const std::vector<Tri>& tris)
{
    std::vector<float> d;
    for (const Tri& t : tris)
        for (const FramebufferPosition& p : t) d.insert(d.end(), {p.x / 8.0f - 1.0f, p.y / 8.0f - 1.0f, p.z, 1.0f});
    return d;
}
std::vector<uint32_t> Draw(FRG::Test::Canvas& c, const Pipeline& p, const std::vector<Tri>& tris)
{
    const std::vector<float> d = Clip(tris);
    const Buffer vb = FRG::Test::VertexBuffer(c, d);
    return FRG::Test::Draw(c, p, [&](VkCommandBuffer cb) {
        const VkBuffer b = vb.Handle(); const VkDeviceSize zero = 0u;
        vkCmdBindVertexBuffers(cb, 0u, 1u, &b, &zero);
        vkCmdDraw(cb, uint32_t(d.size() / 4u), 1u, 0u, 0u);
    });
}
bool Lit(const std::vector<uint32_t>& px, uint32_t x, uint32_t y) { return (FRG::Test::At(px, x, y) & 0xFFu) != 0u; }
void Print(const char* title, const std::vector<uint32_t>& px)
{
    std::printf("== %s\n", title);
    for (uint32_t y = 0; y < FRG::Test::kSide; ++y) {
        std::string row = "  ";
        for (uint32_t x = 0; x < FRG::Test::kSide; ++x) { row += Lit(px, x, y) ? '#' : '.'; row += ' '; }
        std::printf("%s\n", row.c_str());
    }
}
// Each triangle adds 0.125 (32 of 255): the number of triangles that covered each pixel centre.
void PrintCount(const char* title, const std::vector<uint32_t>& px)
{
    std::printf("== %s\n", title);
    for (uint32_t y = 0; y < FRG::Test::kSide; ++y) {
        std::string row = "  ";
        for (uint32_t x = 0; x < FRG::Test::kSide; ++x) { const uint32_t v = FRG::Test::At(px, x, y) & 0xFFu; row += v ? char('0' + (v + 16u) / 32u) : '.'; row += ' '; }
        std::printf("%s\n", row.c_str());
    }
}
// What the engine's ClassifySample says of each pixel centre: + inside, e on an edge, . outside.
void PrintClassified(const char* title, const Tri& t)
{
    std::printf("== %s\n", title);
    for (uint32_t y = 0; y < FRG::Test::kSide; ++y) {
        std::string row = "  ";
        for (uint32_t x = 0; x < FRG::Test::kSide; ++x) {
            const SampleCoverage s = ClassifySample(t, float(x) + 0.5f, float(y) + 0.5f);
            row += s == SampleCoverage::Inside ? '+' : s == SampleCoverage::OnEdge ? 'e' : '.'; row += ' ';
        }
        std::printf("%s\n", row.c_str());
    }
}
std::string Lines(const std::string& text)
{
    std::string out; size_t at = 0;
    while (at <= text.size()) {
        const size_t nl = text.find('\n', at);
        out += "  " + text.substr(at, nl == std::string::npos ? std::string::npos : nl - at) + "\n";
        if (nl == std::string::npos) break;
        at = nl + 1;
    }
    return out;
}
} // namespace

TEST_CASE("Lesson 25 measurements")
{
    FRG_REQUIRE_GPU();
    auto sink = std::make_shared<MemorySink>();
    Log::AddSink(sink);
    VkPhysicalDeviceFeatures2 want{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    want.features.depthBiasClamp = VK_TRUE;
    auto c = FRG::Test::MakeCanvas(false);
    const VkPhysicalDeviceLimits& l = c->gpu.device.Properties().limits;
    VkPhysicalDeviceFeatures have{};
    vkGetPhysicalDeviceFeatures(c->gpu.device.PhysicalHandle(), &have);
    std::printf("== the course's GPU: %s\n", c->gpu.device.Properties().deviceName);
    std::printf("  subPixelPrecisionBits %u, standardSampleLocations %s, framebufferColorSampleCounts 0x%x, framebufferDepthSampleCounts 0x%x\n",
                l.subPixelPrecisionBits, l.standardSampleLocations ? "true" : "false", unsigned(l.framebufferColorSampleCounts), unsigned(l.framebufferDepthSampleCounts));
    std::printf("  the depthBiasClamp feature: %s\n", have.depthBiasClamp ? "offered" : "not offered");

    const auto white = Pipe("white.frag", false).Build(c->gpu.device);
    REQUIRE(white);
    // --------------------------------------------------------------------------------------- coverage and ties
    const Tri upper{{{2.5f, 2.5f, 0.5f}, {10.5f, 2.5f, 0.5f}, {2.5f, 10.5f, 0.5f}}};
    Print("triangle (2.5, 2.5), (10.5, 2.5), (2.5, 10.5): pixel centres lie on all three of its edges", Draw(*c, *white, {upper}));
    PrintClassified("the same triangle, as ClassifySample sees each centre (+ inside, e on an edge)", upper);
    Print("the same, vertices in the other order", Draw(*c, *white, {Tri{upper[0], upper[2], upper[1]}}));
    const Tri lower{{{10.5f, 2.5f, 0.5f}, {10.5f, 10.5f, 0.5f}, {2.5f, 10.5f, 0.5f}}};
    Print("triangle (10.5, 2.5), (10.5, 10.5), (2.5, 10.5): the other half of the square, sharing the long edge", Draw(*c, *white, {lower}));
    const auto add = Pipe("eighth.frag", true).Build(c->gpu.device);
    REQUIRE(add);
    PrintCount("both halves, each adding 1 to the centres it covers", Draw(*c, *add, {upper, lower}));
    {
        const std::vector<std::array<float, 2>> ring{{1.5f, 1.5f}, {8.5f, 0.5f}, {15.5f, 1.5f}, {15.5f, 8.5f}, {14.5f, 15.5f}, {8.5f, 15.5f}, {0.5f, 14.5f}, {0.5f, 8.5f}};
        std::vector<Tri> fan;
        for (size_t i = 0; i < ring.size(); ++i) {
            const auto& a = ring[i]; const auto& b = ring[(i + 1) % ring.size()];
            fan.push_back(Tri{{{8.5f, 8.5f, 0.5f}, {a[0], a[1], 0.5f}, {b[0], b[1], 0.5f}}});
        }
        PrintCount("8 triangles around (8.5, 8.5), corners on pixel centres: how many covered each centre", Draw(*c, *add, fan));
    }
    Print("a triangle of no area: (2.5, 2.5), (10.5, 10.5), (6.5, 6.5), all on one line through centres",
          Draw(*c, *white, {Tri{{{2.5f, 2.5f, 0.5f}, {10.5f, 10.5f, 0.5f}, {6.5f, 6.5f, 0.5f}}}}));
    // --------------------------------------------------------------------------------------- snapping
    std::printf("== a left edge near x = 2.5 (pixel centres of column 2): is column 2 lit?\n");
    for (const float dx : {0.0f, 0.001f, 0.5f / 256.0f, 0.003f, 1.0f / 256.0f}) {
        const float x = 2.5f + dx;
        const Tri t{{{x, 0.0f, 0.5f}, {12.0f, 0.0f, 0.5f}, {x, 16.0f, 0.5f}}};
        const auto px = Draw(*c, *white, {t});
        const SubpixelPosition s = SnapToSubpixel(x, 0.0f, l.subPixelPrecisionBits);
        std::printf("  edge at 2.5 + %.8f = %.8f, snapped to %lld / 256 = %.8f: column 2 %s, ClassifySample %s\n", double(dx), double(x), (long long)s.x,
                    double(s.x) / 256.0, Lit(px, 2, 8) ? "lit" : "not lit",
                    ClassifySample(t, 2.5f, 8.5f) == SampleCoverage::Inside ? "Inside" : ClassifySample(t, 2.5f, 8.5f) == SampleCoverage::OnEdge ? "OnEdge" : "Outside");
    }
    // --------------------------------------------------------------------------------------- random triangles
    for (const bool halfGrid : {false, true}) {
        std::mt19937 rng(25u);
        std::uniform_int_distribution<int> fine(0, 16 * 256), coarse(0, 32);
        const auto coord = [&] { return halfGrid ? float(coarse(rng)) / 2.0f : float(fine(rng)) / 256.0f; };
        long inside = 0, outside = 0, onEdge = 0, insideUnlit = 0, outsideLit = 0, onEdgeLit = 0, topLeftDiffers = 0, degenerate = 0;
        for (int k = 0; k < 1000; ++k) {
            const Tri t{{{coord(), coord(), 0.5f}, {coord(), coord(), 0.5f}, {coord(), coord(), 0.5f}}};
            const auto px = Draw(*c, *white, {t});
            bool any = false;
            for (uint32_t y = 0; y < FRG::Test::kSide; ++y)
                for (uint32_t x = 0; x < FRG::Test::kSide; ++x) {
                    const float sx = float(x) + 0.5f, sy = float(y) + 0.5f;
                    const bool lit = Lit(px, x, y);
                    any = any || lit;
                    switch (ClassifySample(t, sx, sy)) {
                    case SampleCoverage::Inside: ++inside; insideUnlit += !lit; break;
                    case SampleCoverage::Outside: ++outside; outsideLit += lit; break;
                    case SampleCoverage::OnEdge: ++onEdge; onEdgeLit += lit; break;
                    }
                    topLeftDiffers += lit != TopLeftCovers(t, sx, sy);
                }
            if (!DepthSlopeOf(t)) { ++degenerate; if (any) std::printf("  a triangle of no area lit pixels\n"); }
        }
        std::printf("== 1000 random triangles, vertices on %s inside the canvas, every pixel centre\n", halfGrid ? "the half-pixel grid" : "the 1/256 grid");
        std::printf("  Inside %ld (unlit %ld), Outside %ld (lit %ld), OnEdge %ld (lit %ld); lit differs from TopLeftCovers at %ld; no area: %ld\n",
                    inside, insideUnlit, outside, outsideLit, onEdge, onEdgeLit, topLeftDiffers, degenerate);
    }
    // --------------------------------------------------------------------------------------- sample locations
    {
        FRG::Test::CanvasOptions o;
        o.samples = VK_SAMPLE_COUNT_4_BIT;
        auto ms = FRG::Test::MakeCanvas(o);
        const auto p4 = Pipe("white.frag", false, VK_FORMAT_UNDEFINED, VK_SAMPLE_COUNT_4_BIT).Build(ms->gpu.device);
        REQUIRE(p4);
        const auto samples = StandardSampleLocations(VK_SAMPLE_COUNT_4_BIT);
        std::printf("== 4 samples a pixel: StandardSampleLocations");
        for (const SampleLocation& s : samples) std::printf(" (%g, %g)", double(s.x), double(s.y));
        std::printf("\n");
        const auto profile = [&](const char* title, const auto& makeTris) {
            std::printf("== %s\n", title);
            for (int k = 0; k <= 16; ++k) {
                const float t = float(k) / 16.0f;
                const std::vector<Tri> tris = makeTris(t);
                const auto px = Draw(*ms, *p4, tris);
                int predicted = 0;
                for (const SampleLocation& s : samples) {
                    bool covered = false;
                    for (const Tri& tri : tris) covered = covered || TopLeftCovers(tri, 5.0f + s.x, 5.0f + s.y);
                    predicted += covered;
                }
                std::printf("  %-6g pixel (5, 5) resolved to %3u of 255; samples covered by TopLeftCovers at the standard locations: %d\n", double(t), FRG::Test::At(px, 5, 5) & 0xFFu, predicted);
            }
        };
        profile("a rectangle from x = 0 to 5 + t, all rows: its right edge crosses pixel (5, 5)", [](float t) {
            const float r = 5.0f + t;
            return std::vector<Tri>{Tri{{{0, 0, 0.5f}, {r, 0, 0.5f}, {r, 16, 0.5f}}}, Tri{{{0, 0, 0.5f}, {r, 16, 0.5f}, {0, 16, 0.5f}}}};
        });
        profile("a rectangle from y = 0 to 5 + t, all columns: its bottom edge crosses pixel (5, 5)", [](float t) {
            const float b = 5.0f + t;
            return std::vector<Tri>{Tri{{{0, 0, 0.5f}, {16, 0, 0.5f}, {16, b, 0.5f}}}, Tri{{{0, 0, 0.5f}, {16, b, 0.5f}, {0, b, 0.5f}}}};
        });
        profile("the triangle (0, 0), (10 + 2t, 0), (0, 10 + 2t): its long edge x + y = 10 + 2t crosses pixel (5, 5)", [](float t) {
            const float e = 10.0f + 2.0f * t;
            return std::vector<Tri>{Tri{{{0, 0, 0.5f}, {e, 0, 0.5f}, {0, e, 0.5f}}}};
        });
        profile("the triangle (0, 0), (15 + 3t, 0), (1 + 3t, 7): its edge x + 2y = 15 + 3t crosses pixel (5, 5)", [](float t) {
            const float e = 15.0f + 3.0f * t;
            return std::vector<Tri>{Tri{{{0, 0, 0.5f}, {e, 0, 0.5f}, {e - 14.0f, 7, 0.5f}}}};
        });
    }
    // --------------------------------------------------------------------------------------- depth bias
    FRG::Test::CanvasOptions o32;
    o32.depth = true;
    o32.depthFormat = VK_FORMAT_D32_SFLOAT;
    o32.tweak = [&](DeviceBuilder& b) { b.AddExtensionStruct(&want); };
    auto d32 = FRG::Test::MakeCanvas(o32);
    const auto biased = [&](FRG::Test::Canvas& cv, float constant, float slope, float clamp, const std::vector<Tri>& tris) {
        auto p = Pipe("white.frag", false, cv.depthFormat).SetDepthBias(constant, slope, clamp).Build(cv.gpu.device);
        REQUIRE(p);
        Draw(cv, *p, tris);
        return FRG::Test::ReadDepth(cv);
    };
    const auto flat = [](float z) { return std::vector<Tri>{Tri{{{-8, -8, z}, {40, -8, z}, {-8, 40, z}}}}; };
    std::printf("== D32_SFLOAT, a flat triangle at depth z, depthBiasConstantFactor 1: what pixel (8, 8) stores, minus z\n");
    for (const float z : {0.5f, 0.9f, 0.75f, 0.25f, 0.125f, 0.0625f, 0.0f}) {
        const float got = biased(*d32, 1.0f, 0.0f, 0.0f, flat(z))[8u * FRG::Test::kSide + 8u] - z;
        const float r = MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, z);
        std::printf("  z %-7g bias %-12.6g = 2^%-8.3f MinimumResolvableDifference %g\n", double(z), double(got), got > 0 ? std::log2(double(got)) : 0.0, double(r));
    }
    std::printf("== D32_SFLOAT, z = 0.5, other constant factors: the bias in units of 2^-24\n");
    for (const float k : {2.0f, 100.0f, -1.0f, 0.5f})
        std::printf("  constant %-5g %g\n", double(k), double((biased(*d32, k, 0.0f, 0.0f, flat(0.5f))[8u * FRG::Test::kSide + 8u] - 0.5f) * 16777216.0f));
    {
        // Depth from 0.25 at the left edge of the canvas to 0.75 at the right: the largest depth's exponent is -1 (0.75).
        const std::vector<Tri> ramp{Tri{{{0, 0, 0.25f}, {16, 0, 0.75f}, {0, 16, 0.25f}}}, Tri{{{16, 0, 0.75f}, {16, 16, 0.75f}, {0, 16, 0.25f}}}};
        const auto none = biased(*d32, 0.0f, 0.0f, 0.0f, ramp);
        const auto one = biased(*d32, 1.0f, 0.0f, 0.0f, ramp);
        std::printf("== D32_SFLOAT, depth 0.25 at the left to 0.75 at the right, constant 1, slope factor 0: the bias in units of 2^-24\n");
        for (const uint32_t x : {0u, 3u, 8u, 15u})
            std::printf("  pixel (%u, 8): depth %.6f, bias %g\n", x, double(none[8u * FRG::Test::kSide + x]), double((one[8u * FRG::Test::kSide + x] - none[8u * FRG::Test::kSide + x]) * 16777216.0f));
    }
    {
        // A wall in a sloping plane, then a decal in the same plane over part of it, both with the depth test LESS: where
        // the decal's interpolated depth comes out a hair larger than the wall's, the wall stays (z-fighting).
        const auto plane = [](float x, float y) { return FramebufferPosition{x, y, 0.2f + 0.03f * x + 0.017f * y}; };
        const std::vector<Tri> wall{Tri{{plane(0, 0), plane(16, 0), plane(16, 16)}}, Tri{{plane(0, 0), plane(16, 16), plane(0, 16)}}};
        const Tri decal{{plane(3.3f, 2.7f), plane(13.1f, 4.9f), plane(6.2f, 12.6f)}};
        const auto wallPipe = Pipe("white.frag", false, VK_FORMAT_D32_SFLOAT, VK_SAMPLE_COUNT_1_BIT, VK_COMPARE_OP_LESS).Build(d32->gpu.device);
        REQUIRE(wallPipe);
        const std::vector<float> wv = Clip(wall), dv = Clip({decal});
        const Buffer wb = FRG::Test::VertexBuffer(*d32, wv), db = FRG::Test::VertexBuffer(*d32, dv);
        std::printf("== a decal drawn over a wall in the same plane, depth test LESS: of the pixel centres the decal covers, how many it wins\n");
        for (const auto& [k, sf] : {std::array<float, 2>{0, 0}, {-1, 0}, {-2, 0}, {-8, 0}, {0, -1}, {-1, -1}}) {
            auto dp = Pipe("eighth.frag", false, VK_FORMAT_D32_SFLOAT, VK_SAMPLE_COUNT_1_BIT, VK_COMPARE_OP_LESS);
            if (k != 0 || sf != 0) dp.SetDepthBias(k, sf, 0.0f);
            const auto decalPipe = dp.Build(d32->gpu.device);
            REQUIRE(decalPipe);
            const auto px = FRG::Test::Draw(*d32, *wallPipe, [&](VkCommandBuffer cb) {
                const VkDeviceSize zero = 0u;
                VkBuffer b = wb.Handle(); vkCmdBindVertexBuffers(cb, 0u, 1u, &b, &zero); vkCmdDraw(cb, 6u, 1u, 0u, 0u);
                decalPipe->Bind(cb);
                b = db.Handle(); vkCmdBindVertexBuffers(cb, 0u, 1u, &b, &zero); vkCmdDraw(cb, 3u, 1u, 0u, 0u);
            });
            int covered = 0, won = 0;
            std::string map;
            for (uint32_t y = 0; y < FRG::Test::kSide; ++y) {
                map += "  ";
                for (uint32_t x = 0; x < FRG::Test::kSide; ++x) {
                    const bool in = TopLeftCovers(decal, float(x) + 0.5f, float(y) + 0.5f);
                    const bool d = (FRG::Test::At(px, x, y) & 0xFFu) == 32u;
                    covered += in; won += in && d;
                    map += d ? 'd' : in ? 'w' : '.'; map += ' ';
                }
                map += "\n";
            }
            std::printf("  constant %-3g slope factor %-3g: %d of %d\n", double(k), double(sf), won, covered);
            if ((k == 0 && sf == 0) || (k == -1 && sf == 0)) std::printf("%s", map.c_str());
        }
        {
            // The decal's depth minus the wall's at each centre the decal covers, both drawn alone, unbiased, in steps of 2^-24.
            const auto alone = Pipe("white.frag", false, VK_FORMAT_D32_SFLOAT).Build(d32->gpu.device);
            REQUIRE(alone);
            Draw(*d32, *alone, wall);
            const auto wz = FRG::Test::ReadDepth(*d32);
            Draw(*d32, *alone, {decal});
            const auto dz = FRG::Test::ReadDepth(*d32);
            std::printf("== the decal's depth minus the wall's at each centre the decal covers, row by row, in steps of 2^-24\n");
            std::string line = " ";
            int below = 0, zero = 0, above = 0;
            for (uint32_t y = 0; y < FRG::Test::kSide; ++y)
                for (uint32_t x = 0; x < FRG::Test::kSide; ++x) {
                    if (!TopLeftCovers(decal, float(x) + 0.5f, float(y) + 0.5f)) continue;
                    const double d = (double(dz[y * FRG::Test::kSide + x]) - double(wz[y * FRG::Test::kSide + x])) * 16777216.0;
                    below += d < 0; zero += d == 0; above += d > 0;
                    char t[16]; std::snprintf(t, sizeof t, " %g", d); line += t;
                    if (line.size() > 100) { std::printf("%s\n", line.c_str()); line = " "; }
                }
            if (line.size() > 1) std::printf("%s\n", line.c_str());
            std::printf("  below 0 (the decal wins with LESS): %d; 0: %d; above 0: %d\n", below, zero, above);
        }
    }
    for (const VkFormat f : {VK_FORMAT_D16_UNORM, VK_FORMAT_X8_D24_UNORM_PACK32}) {
        VkFormatProperties fp{};
        vkGetPhysicalDeviceFormatProperties(c->gpu.device.PhysicalHandle(), f, &fp);
        const char* name = f == VK_FORMAT_D16_UNORM ? "D16_UNORM" : "X8_D24_UNORM_PACK32";
        if (!(fp.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT)) { std::printf("== %s: not a depth attachment format here\n", name); continue; }
        FRG::Test::CanvasOptions o;
        o.depth = true;
        o.depthFormat = f;
        auto dc = FRG::Test::MakeCanvas(o);
        const double steps = f == VK_FORMAT_D16_UNORM ? 65535.0 : 16777215.0;
        // A depth that is a whole number of steps, so that no rounding of the stored value hides the bias.
        const float z = float(std::round(0.25 * steps) / steps);
        std::printf("== %s, flat at z = %.0f / %.0f: the bias in steps of the format (1 / %.0f)\n", name, std::round(0.25 * steps), steps, steps);
        const double base = std::round(double(biased(*dc, 0.0f, 0.0f, 0.0f, flat(z))[8u * FRG::Test::kSide + 8u]) * steps);
        std::string row = "  constant factor:";
        std::string got = "  steps added:    ";
        for (const float k : {0.25f, 0.5f, 1.0f, 1.5f, 2.0f, 3.0f, 4.0f, 10.0f, 1000.0f, -1.0f, -2.0f, -3.0f}) {
            char a[16], b[16];
            const double added = std::round(double(biased(*dc, k, 0.0f, 0.0f, flat(z))[8u * FRG::Test::kSide + 8u]) * steps) - base;
            std::snprintf(a, sizeof a, " %6g", double(k)); std::snprintf(b, sizeof b, " %6g", added);
            row += a; got += b;
        }
        std::printf("%s\n%s\n", row.c_str(), got.c_str());
    }
    {
        // z = 0.125 + x / 32 + y / 64 over the canvas: dz/dx = 1/32 and dz/dy = 1/64 per pixel, the largest depth 0.875.
        const std::vector<Tri> slope{Tri{{{0, 0, 0.125f}, {16, 0, 0.625f}, {16, 16, 0.875f}}}, Tri{{{0, 0, 0.125f}, {16, 16, 0.875f}, {0, 16, 0.375f}}}};
        const auto s = DepthSlopeOf(slope[0]);
        REQUIRE(s);
        std::printf("== D32_SFLOAT, a slope: DepthSlopeOf gives dz/dx %g, dz/dy %g; MaxDepthSlope %g, approximated %g\n", double(s->dzdx), double(s->dzdy),
                    double(MaxDepthSlope(*s)), double(MaxDepthSlope(*s, true)));
        const float base = biased(*d32, 0.0f, 0.0f, 0.0f, slope)[8u * FRG::Test::kSide + 8u];
        for (const auto& [k, sf, cl] : {std::array<float, 3>{0, 1, 0}, {0, 2, 0}, {0, -1, 0}, {0, 1, 0.01f}, {0, -1, -0.01f}, {0, 1, -0.01f}, {100, 1, 0}})
            std::printf("  constant %-4g slope factor %-3g clamp %-6g: bias %.7f; DepthBias with the approximated slope %.7f\n", double(k), double(sf), double(cl),
                        double(biased(*d32, k, sf, cl, slope)[8u * FRG::Test::kSide + 8u] - base),
                        double(DepthBias(MaxDepthSlope(*s, true), MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, 0.875f), k, sf, cl)));
    }
    // --------------------------------------------------------------------------------------- the clamp without its feature
    {
        FRG::Test::CanvasOptions o;
        o.depth = true;
        o.depthFormat = VK_FORMAT_D32_SFLOAT;
        auto bare = FRG::Test::MakeCanvas(o);
        const GraphicsPipelineBuilder b = Pipe("white.frag", false, VK_FORMAT_D32_SFLOAT).SetDepthBias(0.0f, 1.0f, 0.01f);
        std::vector<ShaderModule> keep; std::vector<VkShaderModule> modules;
        for (const auto& st : b.Desc().stages) {
            auto code = LoadShaderCode(st.file, st.stage); REQUIRE(code);
            auto m = ShaderModule::Create(bare->gpu.device, *code); REQUIRE(m);
            modules.push_back(m->Handle()); keep.push_back(std::move(*m));
        }
        VkPipelineLayoutCreateInfo li{}; li.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        VkPipelineLayout layout = VK_NULL_HANDLE;
        REQUIRE(vkCreatePipelineLayout(bare->gpu.device.Handle(), &li, nullptr, &layout) == VK_SUCCESS);
        GraphicsPipelineAssembly a; AssembleGraphicsPipeline(b.Desc(), modules, layout, a);
        // Made twice: first as under the tests, whose own messenger stops every call the layer reports (GpuDevice.hpp,
        // StopReportedCalls); then with that messenger switched off, to see what the driver does when it is handed the
        // call. The layer reports to the sink either way.
        for (const bool stopping : {true, false}) {
            if (!stopping) bare->gpu.stop = FRG::Test::StopReportedCalls();
            sink->Clear();
            VkPipeline p = VK_NULL_HANDLE;
            const VkResult r = vkCreateGraphicsPipelines(bare->gpu.device.Handle(), VK_NULL_HANDLE, 1, &a.info, nullptr, &p);
            std::printf("== a depth bias clamp of 0.01 on a device without depthBiasClamp, created by hand, %s\n",
                        stopping ? "the tests' messenger on (it stops a call the layer reports)" : "the tests' messenger switched off");
            if (r == VK_SUCCESS) std::printf("  created: a pipeline\n");
            else std::printf("  created: no, result %d\n", int(r));
            const auto records = sink->Records();
            bool any = false;
            for (const auto& rec : records) {
                const auto v = rec.message.find("VUID");
                if (v == std::string::npos) continue;
                any = true;
                // Layer 1.4.357's message names the VUID only in the specification link at its end, "(https://...#VUID-...)";
                // the VUID is read up to the first space, ']', ')' or line break after it, here the ')'.
                std::printf("  validation: %s\n", rec.message.substr(v, rec.message.find_first_of(" ])\n", v) - v).c_str());
            }
            if (!any) std::printf("  validation: nothing\n");
            vkDestroyPipeline(bare->gpu.device.Handle(), p, nullptr);
        }
        vkDestroyPipelineLayout(bare->gpu.device.Handle(), layout, nullptr);
        auto refused = b.Build(bare->gpu.device);
        std::printf("== FRG's Build of it on that device\n%s", Lines(refused ? std::string("built") : refused.GetError().Detail()).c_str());
    }
    {
        // Which validation layer said what is above (the page names it beside the layer's words).
        uint32_t layerCount = 0u;
        vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
        std::vector<VkLayerProperties> found(layerCount);
        vkEnumerateInstanceLayerProperties(&layerCount, found.data());
        for (const VkLayerProperties& l : found)
            if (std::string(l.layerName) == "VK_LAYER_KHRONOS_validation")
                std::printf("== the validation layer: %s %u.%u.%u\n", l.layerName, VK_API_VERSION_MAJOR(l.specVersion),
                            VK_API_VERSION_MINOR(l.specVersion), VK_API_VERSION_PATCH(l.specVersion));
    }
}
