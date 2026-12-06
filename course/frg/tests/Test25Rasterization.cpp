/**
 * @file    Test25Rasterization.cpp
 * @brief   Lesson 25: rasterisation rules, sample locations and depth bias. One more Vulkan 1.0 feature reaches the
 *          device and is checked by Build; the specification's rules for which samples a triangle covers (snapping to
 *          the subpixel grid, the edge function, a sample on an edge, the standard sample locations) and for depth bias
 *          are checked by themselves, then against what the GPU draws and the depth it stores. Where the specification
 *          leaves a choice to the GPU (a sample exactly on an edge, the form of the depth slope), the GPU tests accept
 *          every choice it allows. The tests are in the order the lesson writes the code.
 */
#include "TestSupport.hpp"
#include "GpuCanvas.hpp"
#include "Test25Spirv.hpp"
#include <Devices/Device.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Rasterizer/Rasterization.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <limits>
#include <random>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Resources;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;
using namespace FRG::Rasterizer;

namespace
{
using Tri = std::array<FramebufferPosition, 3>;

bool Has(const std::vector<std::string>& messages, const char* text)
{
    return std::any_of(messages.begin(), messages.end(), [&](const std::string& m) { return m.find(text) != std::string::npos; });
}

auto WithClamp = [](DeviceBuilder& b) { b.SetDepthBiasClamp(true); };

// A pipeline drawing white (or 0.125 in every channel: `eighth`), a vec4 clip position a vertex, both faces drawn. With a
// depth format, the depth test is `compare` (ALWAYS unless asked), and every fragment that passes writes its depth.
GraphicsPipelineBuilder Pipe(VkFormat depthFormat = VK_FORMAT_UNDEFINED, VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT,
                             bool eighth = false, bool additive = false, VkCompareOp compare = VK_COMPARE_OP_ALWAYS)
{
    GraphicsPipelineBuilder b;
    b.AddShader(std::span<const uint32_t>(test25::k_pos4_vert), ShaderStage::Vertex)
     .AddShader(eighth ? std::span<const uint32_t>(test25::k_eighth_frag) : std::span<const uint32_t>(test25::k_white_frag), ShaderStage::Fragment)
     .AddVertexBinding(0u, 16u)
     .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32A32_SFLOAT, 0u)
     .SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).SetCullMode(CullMode::None)
     .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM, additive ? BlendMode::Additive : BlendMode::Opaque)
     .SetSampleCount(samples);
    if (depthFormat != VK_FORMAT_UNDEFINED) b.SetDepthFormat(depthFormat).SetDepthTest(true, compare);
    return b;
}

// Triangles given in pixels, as clip coordinates for the canvas's viewport (0, 0, 16, 16): x_clip = x / 8 - 1. Exact for
// every position used here, so the GPU sees the same framebuffer positions the engine's functions are given.
std::vector<float> Clip(const std::vector<Tri>& tris)
{
    std::vector<float> d;
    for (const Tri& t : tris)
        for (const FramebufferPosition& p : t) d.insert(d.end(), {p.x / 8.0f - 1.0f, p.y / 8.0f - 1.0f, p.z, 1.0f});
    return d;
}
std::vector<uint32_t> DrawTris(FRG::Test::Canvas& c, const Pipeline& p, const std::vector<Tri>& tris)
{
    const std::vector<float> d = Clip(tris);
    const Buffer vb = FRG::Test::VertexBuffer(c, d);
    return FRG::Test::Draw(c, p, [&](VkCommandBuffer cb) {
        const VkBuffer b = vb.Handle(); const VkDeviceSize zero = 0u;
        vkCmdBindVertexBuffers(cb, 0u, 1u, &b, &zero);
        vkCmdDraw(cb, uint32_t(d.size() / 4u), 1u, 0u, 0u);
    });
}
uint32_t Red(const std::vector<uint32_t>& px, uint32_t x, uint32_t y) { return FRG::Test::At(px, x, y) & 0xFFu; }
bool Lit(const std::vector<uint32_t>& px, uint32_t x, uint32_t y) { return Red(px, x, y) != 0u; }

// The triangle Lesson 25 starts from: pixel centres lie on all three of its edges.
const Tri kUpper{{{2.5f, 2.5f, 0.5f}, {10.5f, 2.5f, 0.5f}, {2.5f, 10.5f, 0.5f}}};

// A square from (2, 2) to (10, 10) cut along its diagonal x + y = 12, which runs through pixel centres; the square's own
// sides run between centres. Every centre inside the square must be covered exactly once, whatever rule a GPU uses.
const std::vector<Tri> kHalves{Tri{{{2, 2, 0.5f}, {10, 2, 0.5f}, {2, 10, 0.5f}}}, Tri{{{10, 2, 0.5f}, {10, 10, 0.5f}, {2, 10, 0.5f}}}};
// 8 triangles round (8, 8) covering the canvas. The four edges to the corners run through pixel centres (x = y and
// x + y = 16); the edges to the middles of the sides, and the canvas's border, run between them.
std::vector<Tri> Fan()
{
    const std::array<std::array<float, 2>, 8> ring{{{0, 0}, {8, 0}, {16, 0}, {16, 8}, {16, 16}, {8, 16}, {0, 16}, {0, 8}}};
    std::vector<Tri> fan;
    for (size_t i = 0; i < ring.size(); ++i)
    {
        const auto& a = ring[i];
        const auto& b = ring[(i + 1) % ring.size()];
        fan.push_back(Tri{{{8, 8, 0.5f}, {a[0], a[1], 0.5f}, {b[0], b[1], 0.5f}}});
    }
    return fan;
}

// Whether the device can draw into a D32_SFLOAT depth image, which the depth bias tests read back as floats.
bool HasD32(const Device& device)
{
    VkFormatProperties fp{};
    vkGetPhysicalDeviceFormatProperties(device.PhysicalHandle(), VK_FORMAT_D32_SFLOAT, &fp);
    return (fp.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) != 0u;
}
std::unique_ptr<FRG::Test::Canvas> D32Canvas(bool clampFeature)
{
    FRG::Test::CanvasOptions o;
    o.depth = true;
    o.depthFormat = VK_FORMAT_D32_SFLOAT;
    if (clampFeature) o.tweak = WithClamp;
    return FRG::Test::MakeCanvas(o);
}
// The depth of pixel (8, 8) after drawing `tris` with this depth bias.
float BiasedDepth(FRG::Test::Canvas& c, float constant, float slope, float clamp, const std::vector<Tri>& tris, uint32_t x = 8u)
{
    auto b = Pipe(c.depthFormat);
    if (constant != 0.0f || slope != 0.0f || clamp != 0.0f) b.SetDepthBias(constant, slope, clamp);
    auto p = b.Build(c.gpu.device);
    REQUIRE_MESSAGE(p, "Build failed: " << (p ? "" : p.GetError().Detail()));
    DrawTris(c, *p, tris);
    return FRG::Test::ReadDepth(c)[8u * FRG::Test::kSide + x];
}
std::vector<Tri> Flat(float z) { return {Tri{{{-8, -8, z}, {40, -8, z}, {-8, 40, z}}}}; }
// Depth 0.125 + x / 32 + y / 64 over the canvas: dz/dx = 1/32, dz/dy = 1/64 a pixel; the largest depth is 0.875.
const std::vector<Tri> kSlope{Tri{{{0, 0, 0.125f}, {16, 0, 0.625f}, {16, 16, 0.875f}}}, Tri{{{0, 0, 0.125f}, {16, 16, 0.875f}, {0, 16, 0.375f}}}};
} // namespace

TEST_SUITE("L25")
{
// ------------------------------------------------------------------ one more feature

FRG_TEST("The device builder records depthBiasClamp",
         "depthBiasClamp is a Vulkan 1.0 feature like Lessons 23 and 24's: off unless asked for.",
         "A setter, and a row in Lesson 23's table of Vulkan 1.0 features.")
{
    CHECK_FALSE(DeviceBuilder().Desc().features.depthBiasClamp);
    DeviceBuilder b;
    WithClamp(b);
    CHECK(b.Desc().features.depthBiasClamp);
}

FRG_TEST("A depth bias clamp reaches the device, and holds the bias at the clamp",
         "On a device made with SetDepthBiasClamp(true), a clamp of 0.01 holds a bias of about 0.03 at 0.01, with no "
         "validation error.",
         "A validation error, or Build asking for SetDepthBiasClamp(true) when you called it, means depthBiasClamp did "
         "not reach the device: is its row in the table?")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = D32Canvas(true);
        FRG_REQUIRE_GPU_SUPPORT(HasD32(canvas->gpu.device), "the GPU cannot draw into a D32_SFLOAT depth image");
        const float base = BiasedDepth(*canvas, 0.0f, 0.0f, 0.0f, kSlope);
        const float clamped = BiasedDepth(*canvas, 0.0f, 1.0f, 0.01f, kSlope);
        CHECK_MESSAGE(std::fabs((clamped - base) - 0.01f) < 1e-6f, "the bias is " << (clamped - base) << ", not the clamp, 0.01");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ what a pipeline needs of the device

FRG_TEST("MissingDeviceFeatures names depthBiasClamp for a depth bias clamp other than 0",
         "A clamp other than 0 on a device without the depthBiasClamp feature is invalid "
         "(VUID-VkGraphicsPipelineCreateInfo-pDynamicStates-00754) unless the bias is dynamic state: the validation layer "
         "reports it, and the tests stop the call.",
         "One more rule: depthBiasEnable, depthBiasClamp != 0, VK_DYNAMIC_STATE_DEPTH_BIAS not among the dynamic states, and "
         "the device lacks depthBiasClamp.")
{
    DeviceFeatures none;
    DeviceFeatures with;
    with.depthBiasClamp = true;
    const auto missing = MissingDeviceFeatures(GraphicsPipelineBuilder().SetDepthBias(0.0f, 1.0f, 0.01f).Desc(), none);
    CHECK(Has(missing, "depthBiasClamp"));
    CHECK(Has(missing, "SetDepthBiasClamp"));
    CHECK(Has(missing, "0.01"));
    CHECK(MissingDeviceFeatures(GraphicsPipelineBuilder().SetDepthBias(0.0f, 1.0f, 0.01f).Desc(), with).empty());
    CHECK(MissingDeviceFeatures(GraphicsPipelineBuilder().SetDepthBias(1.0f, 1.0f).Desc(), none).empty());   // no clamp
    CHECK(MissingDeviceFeatures(GraphicsPipelineBuilder().SetDepthBias(0.0f, 1.0f, 0.01f).SetDepthBias(false).Desc(), none).empty());
    CHECK(MissingDeviceFeatures(GraphicsPipelineBuilder().SetDepthBias(0.0f, 1.0f, 0.01f).AddDynamicState(VK_DYNAMIC_STATE_DEPTH_BIAS).Desc(),
                                none).empty());
    CHECK(Has(MissingDeviceFeatures(GraphicsPipelineBuilder().SetDepthBias(0.0f, 1.0f, std::numeric_limits<float>::quiet_NaN()).Desc(), none),
              "depthBiasClamp"));                                       // NaN is not 0.0
    CHECK(Has(MissingDeviceFeatures(GraphicsPipelineBuilder().SetDepthBias(0.0f, -1.0f, -0.01f).Desc(), none), "depthBiasClamp"));   // a floor
}

FRG_TEST("Build refuses a depth bias clamp on a device without depthBiasClamp",
         "Refused by Build, the pipeline fails the same way on every GPU, with the setter that fixes it in the message.",
         "Lesson 23's check in Build already calls MissingDeviceFeatures: the new rule is enough.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas();
        const auto pipeline = Pipe().SetDepthBias(0.0f, 1.0f, 0.01f).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(!pipeline, "Build made the pipeline: the clamp was not compared with the device's features");
        const bool named = pipeline.GetError().Code() == ErrorCode::FeatureUnsupported &&
                           pipeline.GetError().Detail().find("SetDepthBiasClamp") != std::string::npos;
        CHECK_MESSAGE(named, "the error is " << NameOf(pipeline.GetError().Code()) << ": " << pipeline.GetError().Detail());
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ the subpixel grid, and the edge function

FRG_TEST("SnapToSubpixel rounds a position to the nearest step of the subpixel grid",
         "A GPU keeps subPixelPrecisionBits of a vertex's position below the pixel: with 8, steps of 1/256. 2.501 and 2.5 "
         "are the same point to it; 2.503 is the next step.",
         "std::llrint(x * 2^bits): to the nearest, and half-way to the even step.")
{
    const SubpixelPosition a = SnapToSubpixel(2.5f, 10.5f, 8u);
    CHECK((a.x == 640 && a.y == 2688));
    CHECK(SnapToSubpixel(2.501f, 0.0f, 8u).x == 640);
    CHECK(SnapToSubpixel(2.503f, 0.0f, 8u).x == 641);
    CHECK(SnapToSubpixel(-0.001f, 0.0f, 8u).x == 0);
    CHECK(SnapToSubpixel(-1.0f, -0.25f, 8u).x == -256);
    CHECK(SnapToSubpixel(-1.0f, -0.25f, 8u).y == -64);
    CHECK(SnapToSubpixel(2.5f, 0.0f, 4u).x == 40);                     // 4 bits: steps of 1/16
    CHECK(SnapToSubpixel(2.5f + 0.5f / 256.0f, 0.0f, 8u).x == 640);   // 640.5: to the even step
    CHECK(SnapToSubpixel(2.5f + 1.5f / 256.0f, 0.0f, 8u).x == 642);   // 641.5: to the even step
    CHECK(SnapToSubpixel(20000.0f, 0.0f, 8u).x == 5120000);
}

FRG_TEST("EdgeFunction is 0 on the line, and its sign tells the side",
         "(b.x - a.x)(p.y - a.y) - (b.y - a.y)(p.x - a.x), in whole numbers: positive when a, b, p run clockwise on a "
         "screen whose y runs down, negative the other way, 0 on the line. Whole numbers make 0 exact.",
         "Subtract first, then multiply; all in int64_t.")
{
    const SubpixelPosition a{0, 0}, b{256, 0};
    CHECK(EdgeFunction(a, b, SubpixelPosition{0, 256}) == 65536);      // below the edge running right: clockwise
    CHECK(EdgeFunction(a, b, SubpixelPosition{0, -256}) == -65536);
    CHECK(EdgeFunction(a, b, SubpixelPosition{512, 0}) == 0);          // on the line, beyond b
    CHECK(EdgeFunction(b, a, SubpixelPosition{0, 256}) == -65536);     // the edge turned round
    CHECK(EdgeFunction(SubpixelPosition{100, 50}, SubpixelPosition{300, 250}, SubpixelPosition{200, 150}) == 0);
    // Far apart, the differences are 2^24 and the products near 2^48: an int32 would overflow, a float would round.
    const SubpixelPosition far0{-8388608, -8388608}, far1{8388608, -8388607}, p{8388607, 8388608};
    CHECK(EdgeFunction(far0, far1, p) == int64_t(16777216) * 16777216 - int64_t(1) * 16777215);
}

// ------------------------------------------------------------------ inside, outside, on an edge

FRG_TEST("ClassifySample finds each centre inside, outside or exactly on an edge",
         "The triangle (2.5, 2.5), (10.5, 2.5), (2.5, 10.5) has pixel centres on all three edges. Either winding gives "
         "the same answer, and a triangle of no area covers nothing.",
         "Snap the vertices and the sample; turn a triangle round if its area is negative; then Outside if any edge "
         "function is below 0, OnEdge if any is 0, Inside otherwise.")
{
    int inside = 0, onEdge = 0;
    for (uint32_t y = 0; y < FRG::Test::kSide; ++y)
        for (uint32_t x = 0; x < FRG::Test::kSide; ++x)
        {
            const float sx = float(x) + 0.5f, sy = float(y) + 0.5f;
            // Pixel (x, y)'s centre is (x + 0.5, y + 0.5): on the edges x = 2.5, y = 2.5 and x + y = 13 when x = 2, y = 2 or
            // x + y = 12.
            const SampleCoverage want = (x < 2u || y < 2u || x + y > 12u) ? SampleCoverage::Outside
                                      : (x == 2u || y == 2u || x + y == 12u) ? SampleCoverage::OnEdge : SampleCoverage::Inside;
            const SampleCoverage got = ClassifySample(kUpper, sx, sy);
            CHECK_MESSAGE(got == want, "pixel (" << x << ", " << y << ")");
            CHECK(ClassifySample(Tri{kUpper[0], kUpper[2], kUpper[1]}, sx, sy) == got);
            inside += got == SampleCoverage::Inside;
            onEdge += got == SampleCoverage::OnEdge;
        }
    CHECK(inside == 21);
    CHECK(onEdge == 24);
    const Tri line{{{2.5f, 2.5f, 0.5f}, {10.5f, 10.5f, 0.5f}, {6.5f, 6.5f, 0.5f}}};
    for (float c : {2.5f, 4.5f, 6.5f, 10.5f}) CHECK(ClassifySample(line, c, c) == SampleCoverage::Outside);
    // The sample is snapped too: 2.501 is on the edge x = 2.5 to a GPU with 8 bits.
    CHECK(ClassifySample(Tri{{{2.501f, 0, 0.5f}, {12, 0, 0.5f}, {2.501f, 16, 0.5f}}}, 2.5f, 8.5f) == SampleCoverage::OnEdge);
    CHECK(ClassifySample(Tri{{{2.503f, 0, 0.5f}, {12, 0, 0.5f}, {2.503f, 16, 0.5f}}}, 2.5f, 8.5f) == SampleCoverage::Outside);
    // A sample off the grid is rounded like a vertex: 0.4 of a step left of the edge x = 2.5 is 639.6 steps, which rounds
    // to 640, on the edge (floored, 639, it would be outside); 0.4 of a step right of it is 640.4, which rounds to 640 too.
    CHECK(ClassifySample(kUpper, 2.5f - 0.4f / 256.0f, 5.5f) == SampleCoverage::OnEdge);
    CHECK(ClassifySample(kUpper, 2.5f + 0.4f / 256.0f, 5.5f) == SampleCoverage::OnEdge);
    // With 4 bits the grid is 1/16: 2.52 x 16 = 40.32 snaps to 40, which is 2.5; with 8 bits, 645 / 256 is right of it.
    const Tri near{{{2.52f, 0, 0.5f}, {12, 0, 0.5f}, {2.52f, 16, 0.5f}}};
    CHECK(ClassifySample(near, 2.5f, 8.5f, 4u) == SampleCoverage::OnEdge);
    CHECK(ClassifySample(near, 2.5f, 8.5f, 8u) == SampleCoverage::Outside);
}

FRG_TEST("The GPU lights every centre inside a triangle and none outside",
         "Vulkan's rule for which samples a triangle covers leaves a choice only for a sample exactly on an edge. 400 "
         "random triangles, half with vertices on the subpixel grid and half on the half-pixel grid, where many centres "
         "fall on edges: every centre ClassifySample calls Inside is lit, and every one it calls Outside is not.",
         "Inside but unlit, or Outside but lit, means ClassifySample's sign or snapping is off: draw the first one shown.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas();
        const uint32_t bits = canvas->gpu.device.Properties().limits.subPixelPrecisionBits;
        auto pipeline = Pipe().Build(canvas->gpu.device);
        REQUIRE(pipeline);
        std::mt19937 rng(25u);
        int wrong = 0, edges = 0;
        for (const bool halfGrid : {false, true})
        {
            const int steps = 1 << std::min(bits, 8u);                  // the GPU's own grid, at most 1/256
            std::uniform_int_distribution<int> fine(0, 16 * steps), coarse(0, 32);
            const auto coord = [&] { return halfGrid ? float(coarse(rng)) / 2.0f : float(fine(rng)) / float(steps); };
            for (int k = 0; k < 200; ++k)
            {
                const Tri t{{{coord(), coord(), 0.5f}, {coord(), coord(), 0.5f}, {coord(), coord(), 0.5f}}};
                const auto px = DrawTris(*canvas, *pipeline, {t});
                for (uint32_t y = 0; y < FRG::Test::kSide; ++y)
                    for (uint32_t x = 0; x < FRG::Test::kSide; ++x)
                    {
                        const SampleCoverage s = ClassifySample(t, float(x) + 0.5f, float(y) + 0.5f, bits);
                        edges += s == SampleCoverage::OnEdge;
                        if ((s == SampleCoverage::Inside) == Lit(px, x, y) || s == SampleCoverage::OnEdge) continue;
                        if (wrong++ == 0)
                            MESSAGE("triangle (" << t[0].x << ", " << t[0].y << "), (" << t[1].x << ", " << t[1].y << "), (" << t[2].x << ", "
                                                 << t[2].y << "): pixel (" << x << ", " << y << ") is " << (Lit(px, x, y) ? "lit" : "not lit")
                                                 << ", ClassifySample says " << (s == SampleCoverage::Inside ? "Inside" : "Outside"));
                    }
            }
        }
        CHECK(wrong == 0);
        CHECK_MESSAGE(edges > 0, "no centre fell on an edge: the half-pixel triangles were meant to put many there");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ a sample on an edge: the top-left rule

FRG_TEST("IsTopLeftEdge: a level edge running right is a top edge, an edge running up is a left edge",
         "Of a triangle whose vertices run clockwise on the screen (y down), the top edge runs to the right with the "
         "triangle below it, and a left edge runs up with the triangle to its right.",
         "dy < 0, or dy == 0 and dx > 0, with dx and dy from `from` to `to`.")
{
    const SubpixelPosition o{0, 0};
    CHECK(IsTopLeftEdge(o, SubpixelPosition{256, 0}));                  // level, to the right: top
    CHECK_FALSE(IsTopLeftEdge(o, SubpixelPosition{-256, 0}));           // level, to the left: bottom
    CHECK(IsTopLeftEdge(o, SubpixelPosition{0, -256}));                 // straight up: left
    CHECK(IsTopLeftEdge(o, SubpixelPosition{100, -1}));                 // up, a little
    CHECK_FALSE(IsTopLeftEdge(o, SubpixelPosition{0, 256}));            // down: right
    CHECK_FALSE(IsTopLeftEdge(o, SubpixelPosition{-100, 1}));
}

FRG_TEST("TopLeftCovers settles each centre on a shared edge for exactly one of the two triangles",
         "Two triangles sharing an edge have it in opposite directions, so the top-left rule gives each centre on it to "
         "exactly one of them: what Vulkan asks of every GPU. The first triangle keeps its top and left edges.",
         "Covered: no edge function below 0, and every edge function that is 0 belongs to a top or left edge.")
{
    int covered = 0;
    for (uint32_t y = 0; y < FRG::Test::kSide; ++y)
        for (uint32_t x = 0; x < FRG::Test::kSide; ++x)
        {
            const float sx = float(x) + 0.5f, sy = float(y) + 0.5f;
            const bool want = x >= 2u && y >= 2u && x + y < 12u;     // the top edge and the left edge, not the long one
            CHECK_MESSAGE(TopLeftCovers(kUpper, sx, sy) == want, "pixel (" << x << ", " << y << ")");
            CHECK(TopLeftCovers(Tri{kUpper[0], kUpper[2], kUpper[1]}, sx, sy) == want);
            covered += want;
            int n = 0;
            for (const Tri& t : kHalves) n += TopLeftCovers(t, sx, sy);
            CHECK_MESSAGE(n == ((x >= 2u && x < 10u && y >= 2u && y < 10u) ? 1 : 0), "the square's halves cover pixel (" << x << ", " << y << ") " << n << " times");
            int f = 0;
            for (const Tri& t : Fan()) f += TopLeftCovers(t, sx, sy);
            CHECK_MESSAGE(f == 1, "the fan covers pixel (" << x << ", " << y << ") " << f << " times");
        }
    CHECK(covered == 36);
    CHECK_FALSE(TopLeftCovers(Tri{{{2.5f, 2.5f, 0.5f}, {10.5f, 10.5f, 0.5f}, {6.5f, 6.5f, 0.5f}}}, 6.5f, 6.5f));
    // The bits are the caller's: at 4 bits the edge at 2.52 snaps onto the centre at 2.5, a left edge, so it is covered.
    const Tri near{{{2.52f, 0, 0.5f}, {12, 0, 0.5f}, {2.52f, 16, 0.5f}}};
    CHECK(TopLeftCovers(near, 2.5f, 8.5f, 4u));
    CHECK_FALSE(TopLeftCovers(near, 2.5f, 8.5f, 8u));
    // The sample is rounded onto the grid too: 0.4 of a step left of the left edge rounds onto it, and is covered.
    CHECK(TopLeftCovers(kUpper, 2.5f - 0.4f / 256.0f, 5.5f));
}

FRG_TEST("The GPU covers each centre on a shared edge exactly once",
         "The square cut along a diagonal through pixel centres, and 8 triangles round a point whose edges to the corners "
         "run through them, each triangle adding 1: every centre counts 1, never 0 or 2. Any GPU's rule must do this.",
         "Run TopLeftCovers over the same triangles: it gives the counts the GPU should.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas();
        auto add = Pipe(VK_FORMAT_UNDEFINED, VK_SAMPLE_COUNT_1_BIT, true, true).Build(canvas->gpu.device);
        REQUIRE(add);
        for (const bool fan : {false, true})
        {
            const std::vector<Tri> tris = fan ? Fan() : kHalves;
            const auto px = DrawTris(*canvas, *add, tris);
            int wrong = 0;
            for (uint32_t y = 0; y < FRG::Test::kSide; ++y)
                for (uint32_t x = 0; x < FRG::Test::kSide; ++x)
                {
                    const uint32_t count = (Red(px, x, y) + 16u) / 32u;     // 0.125 a triangle: 32 of 255
                    int want = 0;
                    for (const Tri& t : tris) want += TopLeftCovers(t, float(x) + 0.5f, float(y) + 0.5f);
                    if (int(count) != want && wrong++ == 0)
                        MESSAGE((fan ? "the fan" : "the square") << ": pixel (" << x << ", " << y << ") covered " << count << " times, not " << want);
                }
            CHECK(wrong == 0);
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ sample locations

FRG_TEST("StandardSampleLocations holds the specification's table",
         "With standardSampleLocations, 1, 2, 4, 8 and 16 samples sit at fixed places in the pixel, sample 0 first; 32 and "
         "64 have no standard places.",
         "One static array per count, copied from the table \"Standard Sample Locations\"; empty for anything else.")
{
    CHECK(StandardSampleLocations(VK_SAMPLE_COUNT_1_BIT).size() == 1u);
    CHECK(StandardSampleLocations(VK_SAMPLE_COUNT_2_BIT).size() == 2u);
    CHECK(StandardSampleLocations(VK_SAMPLE_COUNT_4_BIT).size() == 4u);
    CHECK(StandardSampleLocations(VK_SAMPLE_COUNT_8_BIT).size() == 8u);
    CHECK(StandardSampleLocations(VK_SAMPLE_COUNT_16_BIT).size() == 16u);
    CHECK(StandardSampleLocations(VK_SAMPLE_COUNT_32_BIT).empty());
    CHECK(StandardSampleLocations(VK_SAMPLE_COUNT_64_BIT).empty());
    CHECK(StandardSampleLocations(VkSampleCountFlagBits(3)).empty());
    const auto one = StandardSampleLocations(VK_SAMPLE_COUNT_1_BIT);
    CHECK((one[0].x == 0.5f && one[0].y == 0.5f));
    const auto two = StandardSampleLocations(VK_SAMPLE_COUNT_2_BIT);
    CHECK((two[0].x == 0.75f && two[0].y == 0.75f && two[1].x == 0.25f && two[1].y == 0.25f));
    const std::array<SampleLocation, 4> four{{{0.375f, 0.125f}, {0.875f, 0.375f}, {0.125f, 0.625f}, {0.625f, 0.875f}}};
    const auto got4 = StandardSampleLocations(VK_SAMPLE_COUNT_4_BIT);
    for (size_t i = 0; i < 4u; ++i) CHECK((got4[i].x == four[i].x && got4[i].y == four[i].y));
    // The specification's table, "Standard Sample Locations", entry by entry.
    const std::array<SampleLocation, 8> want8{{{0.5625f, 0.3125f}, {0.4375f, 0.6875f}, {0.8125f, 0.5625f}, {0.3125f, 0.1875f},
                                               {0.1875f, 0.8125f}, {0.0625f, 0.4375f}, {0.6875f, 0.9375f}, {0.9375f, 0.0625f}}};
    const std::array<SampleLocation, 16> want16{{{0.5625f, 0.5625f}, {0.4375f, 0.3125f}, {0.3125f, 0.625f}, {0.75f, 0.4375f},
                                                 {0.1875f, 0.375f}, {0.625f, 0.8125f}, {0.8125f, 0.6875f}, {0.6875f, 0.1875f},
                                                 {0.375f, 0.875f}, {0.5f, 0.0625f}, {0.25f, 0.125f}, {0.125f, 0.75f},
                                                 {0.0f, 0.5f}, {0.9375f, 0.25f}, {0.875f, 0.9375f}, {0.0625f, 0.0f}}};
    const auto eight = StandardSampleLocations(VK_SAMPLE_COUNT_8_BIT);
    for (size_t i = 0; i < 8u; ++i) CHECK_MESSAGE((eight[i].x == want8[i].x && eight[i].y == want8[i].y), "8 samples, sample " << i);
    const auto sixteen = StandardSampleLocations(VK_SAMPLE_COUNT_16_BIT);
    for (size_t i = 0; i < 16u; ++i) CHECK_MESSAGE((sixteen[i].x == want16[i].x && sixteen[i].y == want16[i].y), "16 samples, sample " << i);
    for (const VkSampleCountFlagBits n : {VK_SAMPLE_COUNT_2_BIT, VK_SAMPLE_COUNT_4_BIT, VK_SAMPLE_COUNT_8_BIT, VK_SAMPLE_COUNT_16_BIT})
    {
        const auto s = StandardSampleLocations(n);
        for (size_t i = 0; i < s.size(); ++i)
        {
            CHECK((s[i].x >= 0.0f && s[i].x < 1.0f && s[i].y >= 0.0f && s[i].y < 1.0f));
            for (size_t j = 0; j < i; ++j) CHECK_FALSE((s[i].x == s[j].x && s[i].y == s[j].y));
        }
    }
}

FRG_TEST("With 4 samples, the GPU's samples are where the table says",
         "A 4-sample image, resolved: a pixel shows how many of its samples a triangle covered, 0 to 4 quarters. Edges "
         "swept across one pixel, upright, level and at two slants, cover the samples in the order StandardSampleLocations "
         "puts them in; no edge passes exactly through a sample.",
         "A count off at a step of the sweep: a location's x or y is wrong; the slanting sweeps tell which x goes with which y.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        FRG::Test::CanvasOptions o;
        o.samples = VK_SAMPLE_COUNT_4_BIT;
        auto probe = FRG::Test::MakeCanvas();
        const VkPhysicalDeviceLimits& limits = probe->gpu.device.Properties().limits;
        FRG_REQUIRE_GPU_SUPPORT(limits.standardSampleLocations == VK_TRUE, "the GPU does not use the standard sample locations");
        FRG_REQUIRE_GPU_SUPPORT((limits.framebufferColorSampleCounts & VK_SAMPLE_COUNT_4_BIT) != 0u, "the GPU cannot draw 4 samples a pixel");
        probe.reset();
        auto canvas = FRG::Test::MakeCanvas(o);
        auto pipeline = Pipe(VK_FORMAT_UNDEFINED, VK_SAMPLE_COUNT_4_BIT).Build(canvas->gpu.device);
        REQUIRE(pipeline);
        const auto samples = StandardSampleLocations(VK_SAMPLE_COUNT_4_BIT);
        REQUIRE(samples.size() == 4u);
        int wrong = 0;
        const uint32_t bits = canvas->gpu.device.Properties().limits.subPixelPrecisionBits;
        for (int sweep = 0; sweep < 4; ++sweep)
            for (int k = 1; k < (sweep == 3 ? 40 : 16); k += 2)          // t = k / 16, never a multiple of 1/8: no ties
            {
                const float t = float(k) / 16.0f;
                std::vector<Tri> tris;
                if (sweep == 0)                                          // x < 5 + t, every row
                    tris = {Tri{{{0, 0, 0.5f}, {5 + t, 0, 0.5f}, {5 + t, 16, 0.5f}}}, Tri{{{0, 0, 0.5f}, {5 + t, 16, 0.5f}, {0, 16, 0.5f}}}};
                else if (sweep == 1)                                     // y < 5 + t, every column
                    tris = {Tri{{{0, 0, 0.5f}, {16, 0, 0.5f}, {16, 5 + t, 0.5f}}}, Tri{{{0, 0, 0.5f}, {16, 5 + t, 0.5f}, {0, 5 + t, 0.5f}}}};
                else if (sweep == 2)                                     // x + y < 10 + 2t: 2t is never a multiple of 1/4
                    tris = {Tri{{{0, 0, 0.5f}, {10 + 2 * t, 0, 0.5f}, {0, 10 + 2 * t, 0.5f}}}};
                else                                                     // x + 2y < 15 + t, its corners on the 1/16 grid
                    tris = {Tri{{{0, 0, 0.5f}, {15 + t, 0, 0.5f}, {1 + t, 7, 0.5f}}}};
                int want = 0;
                for (const SampleLocation& s : samples)
                {
                    bool in = false;
                    for (const Tri& tri : tris)
                    {
                        const SampleCoverage c = ClassifySample(tri, 5.0f + s.x, 5.0f + s.y, bits);
                        REQUIRE(c != SampleCoverage::OnEdge);
                        in = in || c == SampleCoverage::Inside;
                    }
                    want += in;
                }
                const auto px = DrawTris(*canvas, *pipeline, tris);
                const int got = int(std::lround(double(Red(px, 5, 5)) * 4.0 / 255.0));
                if (got != want && wrong++ == 0)
                    MESSAGE((sweep == 0 ? "x < 5 + " : sweep == 1 ? "y < 5 + " : sweep == 2 ? "x + y < 10 + 2 x " : "x + 2y < 15 + ") << t << ": " << got << " samples of pixel (5, 5) covered, "
                                                                                                    << want << " at the standard locations");
            }
        CHECK(wrong == 0);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ the depth slope

FRG_TEST("DepthSlopeOf finds how fast depth changes across a triangle",
         "The plane through three positions has a dz/dx and a dz/dy, the same anywhere on it; a triangle of no area has no "
         "plane.",
         "With the edges from vertex 0, (x1, y1, z1) and (x2, y2, z2): det = x1 y2 - x2 y1, dz/dx = (z1 y2 - z2 y1) / det, "
         "dz/dy = (x1 z2 - x2 z1) / det.")
{
    const auto s = DepthSlopeOf(kSlope[0]);
    REQUIRE(s);
    CHECK(std::fabs(s->dzdx - 1.0f / 32.0f) < 1e-7f);
    CHECK(std::fabs(s->dzdy - 1.0f / 64.0f) < 1e-7f);
    const auto t = DepthSlopeOf(kSlope[1]);                             // the other half of the same plane
    REQUIRE(t);
    CHECK((std::fabs(t->dzdx - s->dzdx) < 1e-7f && std::fabs(t->dzdy - s->dzdy) < 1e-7f));
    const auto r = DepthSlopeOf(Tri{kSlope[0][0], kSlope[0][2], kSlope[0][1]});   // the other winding
    REQUIRE(r);
    CHECK((std::fabs(r->dzdx - s->dzdx) < 1e-7f && std::fabs(r->dzdy - s->dzdy) < 1e-7f));
    const auto down = DepthSlopeOf(Tri{{{0, 0, 0.9f}, {10, 0, 0.9f}, {0, 10, 0.4f}}});
    REQUIRE(down);
    CHECK((std::fabs(down->dzdx) < 1e-7f && std::fabs(down->dzdy + 0.05f) < 1e-7f));
    CHECK_FALSE(DepthSlopeOf(Tri{{{2.5f, 2.5f, 0.1f}, {10.5f, 10.5f, 0.2f}, {6.5f, 6.5f, 0.3f}}}).has_value());
}

FRG_TEST("MaxDepthSlope is the slope's length, or the larger of its two parts",
         "Depth bias scales m = sqrt(dzdx^2 + dzdy^2); Vulkan lets a GPU use max(|dzdx|, |dzdy|) instead.",
         "std::sqrt of the sum of squares; with approximate, std::max of the std::fabs of each.")
{
    CHECK(std::fabs(MaxDepthSlope(DepthSlope{3.0f / 32.0f, 4.0f / 32.0f}) - 5.0f / 32.0f) < 1e-7f);
    CHECK(MaxDepthSlope(DepthSlope{3.0f / 32.0f, 4.0f / 32.0f}, true) == 4.0f / 32.0f);
    CHECK(MaxDepthSlope(DepthSlope{-0.5f, 0.25f}, true) == 0.5f);
    CHECK(std::fabs(MaxDepthSlope(DepthSlope{-0.3f, -0.4f}) - 0.5f) < 1e-7f);
    CHECK(MaxDepthSlope(DepthSlope{}) == 0.0f);
}

// ------------------------------------------------------------------ depth bias

FRG_TEST("MinimumResolvableDifference: 2^-n for a fixed-point format, 2^(e - 23) for a float one",
         "depthBiasConstantFactor counts in r: one step of a 16- or 24-bit depth image, the same at every depth; for "
         "32-bit floats, one step at the exponent of the triangle's largest depth, so smaller near 0.",
         "std::ldexp(1.0f, -16) and so on; for floats, std::ilogb(maxDepth) is e. 0 for no exponent and for no depth.")
{
    CHECK(MinimumResolvableDifference(VK_FORMAT_D16_UNORM, 0.5f) == std::ldexp(1.0f, -16));
    CHECK(MinimumResolvableDifference(VK_FORMAT_D16_UNORM_S8_UINT, 0.1f) == std::ldexp(1.0f, -16));
    CHECK(MinimumResolvableDifference(VK_FORMAT_X8_D24_UNORM_PACK32, 0.9f) == std::ldexp(1.0f, -24));
    CHECK(MinimumResolvableDifference(VK_FORMAT_D24_UNORM_S8_UINT, 0.0f) == std::ldexp(1.0f, -24));
    CHECK(MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, 0.5f) == std::ldexp(1.0f, -24));
    CHECK(MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, 0.9f) == std::ldexp(1.0f, -24));
    CHECK(MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, 0.25f) == std::ldexp(1.0f, -25));
    CHECK(MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT_S8_UINT, 0.0625f) == std::ldexp(1.0f, -27));
    CHECK(MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, 1.0f) == std::ldexp(1.0f, -23));
    CHECK(MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, 0.0f) == 0.0f);
    CHECK(MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, std::numeric_limits<float>::infinity()) == 0.0f);
    CHECK(MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, std::numeric_limits<float>::quiet_NaN()) == 0.0f);
    CHECK(MinimumResolvableDifference(VK_FORMAT_R8G8B8A8_UNORM, 0.5f) == 0.0f);
}

FRG_TEST("DepthBias scales the slope and r, adds them, then clamps",
         "o = m x slopeFactor + r x constantFactor; a clamp above 0 is a ceiling, below 0 a floor, and 0 (or NaN) no "
         "clamp at all.",
         "Add first; then std::min with a clamp above 0, std::max with one below, nothing otherwise.")
{
    const float r = std::ldexp(1.0f, -24);
    CHECK(DepthBias(0.0f, r, 1.0f, 0.0f, 0.0f) == r);
    CHECK(DepthBias(0.0f, r, -2.0f, 0.0f, 0.0f) == -2.0f * r);
    CHECK(DepthBias(0.03125f, r, 0.0f, 2.0f, 0.0f) == 0.0625f);
    CHECK(DepthBias(0.03125f, r, 100.0f, 1.0f, 0.0f) == 0.03125f + 100.0f * r);
    CHECK(DepthBias(0.03125f, r, 0.0f, 1.0f, 0.01f) == 0.01f);         // a ceiling
    CHECK(DepthBias(0.03125f, r, 100.0f, 1.0f, 0.01f) == 0.01f);       // on the whole sum, the constant's part too
    CHECK(DepthBias(0.0f, r, 1000000.0f, 0.0f, 0.01f) == 0.01f);
    CHECK(DepthBias(0.03125f, r, 0.0f, -1.0f, -0.01f) == -0.01f);      // a floor
    CHECK(DepthBias(0.03125f, r, 0.0f, 1.0f, -0.01f) == 0.03125f);     // a floor below a positive bias does nothing
    CHECK(DepthBias(0.03125f, r, 0.0f, -1.0f, 0.01f) == -0.03125f);    // nor a ceiling above a negative one
    CHECK(DepthBias(0.03125f, r, 0.0f, 1.0f, std::numeric_limits<float>::quiet_NaN()) == 0.03125f);
}

FRG_TEST("The GPU adds the depth bias DepthBias computes",
         "Into a 32-bit float depth image: constant factors at four depths and on a ramp, whose r comes from its largest "
         "depth, a slope factor (Vulkan allows either form of m), and a clamp either way. Each stored depth minus the "
         "unbiased one is the bias.",
         "Constant cases off: r. Slope cases off: DepthSlopeOf or MaxDepthSlope. Clamp cases off: DepthBias's clamp.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = D32Canvas(true);
        FRG_REQUIRE_GPU_SUPPORT(HasD32(canvas->gpu.device), "the GPU cannot draw into a D32_SFLOAT depth image");
        for (const float z : {0.5f, 0.9f, 0.25f, 0.125f})
        {
            const float r = MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, z);
            const float got = BiasedDepth(*canvas, 100.0f, 0.0f, 0.0f, Flat(z)) - BiasedDepth(*canvas, 0.0f, 0.0f, 0.0f, Flat(z));
            const float want = DepthBias(0.0f, r, 100.0f, 0.0f, 0.0f);
            CHECK_MESSAGE(std::fabs(got - want) <= 0.5f * r, "flat at " << z << ": the GPU added " << got << ", DepthBias says " << want);
        }
        // Depth 0.25 at the left edge to 0.75 at the right: r is 2^-24 everywhere, from 0.75, even where the depth is 0.265625.
        const std::vector<Tri> ramp{Tri{{{0, 0, 0.25f}, {16, 0, 0.75f}, {0, 16, 0.25f}}}, Tri{{{16, 0, 0.75f}, {16, 16, 0.75f}, {0, 16, 0.25f}}}};
        const float rRamp = MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, 0.75f);
        for (const uint32_t x : {0u, 8u, 15u})
        {
            const float got = BiasedDepth(*canvas, 100.0f, 0.0f, 0.0f, ramp, x) - BiasedDepth(*canvas, 0.0f, 0.0f, 0.0f, ramp, x);
            CHECK_MESSAGE(std::fabs(got - 100.0f * rRamp) <= 0.5f * rRamp, "the ramp at pixel (" << x << ", 8): the GPU added " << got
                                                                         << ", 100 x r = " << 100.0f * rRamp);
        }
        const auto s = DepthSlopeOf(kSlope[0]);
        REQUIRE(s);
        const float base = BiasedDepth(*canvas, 0.0f, 0.0f, 0.0f, kSlope);
        const float r = MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, 0.875f);
        for (const auto& [constant, slope, clamp] : {std::array<float, 3>{0, 1, 0}, {0, -2, 0}, {100, 1, 0}, {0, 1, 0.01f}, {100, 1, 0.01f}, {0, -1, -0.01f}, {0, 1, -0.01f}})
        {
            const float got = BiasedDepth(*canvas, constant, slope, clamp, kSlope) - base;
            const float exact = DepthBias(MaxDepthSlope(*s), r, constant, slope, clamp);
            const float approx = DepthBias(MaxDepthSlope(*s, true), r, constant, slope, clamp);
            CHECK_MESSAGE((std::fabs(got - exact) < 1e-6f || std::fabs(got - approx) < 1e-6f),
                          "constant " << constant << ", slope factor " << slope << ", clamp " << clamp << ": the GPU added " << got
                                      << ", DepthBias says " << exact << " (with the length of the slope) or " << approx << " (with the larger part)");
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A depth bias lets a decal win over the wall it lies on",
         "A decal drawn in the plane of a wall, with the depth test LESS, loses wherever its depth comes out a hair larger "
         "than the wall's. A bias of -1 constant and -1 slope pulls it in front at every centre it covers, by the bias "
         "DepthBias computes.",
         "If the decal wins but the depth is off, check DepthBias with the decal's slope and r at its largest depth.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = D32Canvas(false);
        FRG_REQUIRE_GPU_SUPPORT(HasD32(canvas->gpu.device), "the GPU cannot draw into a D32_SFLOAT depth image");
        const auto plane = [](float x, float y) { return FramebufferPosition{x, y, 0.2f + 0.03f * x + 0.017f * y}; };
        const std::vector<Tri> wall{Tri{{plane(0, 0), plane(16, 0), plane(16, 16)}}, Tri{{plane(0, 0), plane(16, 16), plane(0, 16)}}};
        // The decal's corners are on the grid of 1/16 pixel, the coarsest subpixel grid a GPU may have (the specification's
        // minimum subPixelPrecisionBits is 4), so no GPU's snapping moves them. Off the grid, a GPU that interpolates depth
        // from the snapped corners gives the decal a slightly different plane: an AMD Radeon RX 9070 XT put it 0.030011 in
        // front of the wall where the bias is 0.030000, with corners at 3.3, 2.7 and the like (the learner's run of
        // 9 November; not repeated here).
        const Tri decal{{plane(3.3125f, 2.6875f), plane(13.125f, 4.875f), plane(6.1875f, 12.625f)}};
        auto wallPipe = Pipe(VK_FORMAT_D32_SFLOAT, VK_SAMPLE_COUNT_1_BIT, false, false, VK_COMPARE_OP_LESS).Build(canvas->gpu.device);
        auto decalPipe = Pipe(VK_FORMAT_D32_SFLOAT, VK_SAMPLE_COUNT_1_BIT, true, false, VK_COMPARE_OP_LESS).SetDepthBias(-1.0f, -1.0f).Build(canvas->gpu.device);
        REQUIRE(wallPipe);
        REQUIRE(decalPipe);
        const std::vector<float> wv = Clip(wall), dv = Clip({decal});
        const Buffer wb = FRG::Test::VertexBuffer(*canvas, wv), db = FRG::Test::VertexBuffer(*canvas, dv);
        const auto draw = [&](bool withDecal) {
            return FRG::Test::Draw(*canvas, *wallPipe, [&](VkCommandBuffer cb) {
                const VkDeviceSize zero = 0u;
                VkBuffer b = wb.Handle();
                vkCmdBindVertexBuffers(cb, 0u, 1u, &b, &zero);
                vkCmdDraw(cb, 6u, 1u, 0u, 0u);
                if (!withDecal) return;
                decalPipe->Bind(cb);
                b = db.Handle();
                vkCmdBindVertexBuffers(cb, 0u, 1u, &b, &zero);
                vkCmdDraw(cb, 3u, 1u, 0u, 0u);
            });
        };
        draw(false);
        const auto wallDepth = FRG::Test::ReadDepth(*canvas);
        const auto px = draw(true);
        const auto depth = FRG::Test::ReadDepth(*canvas);
        const auto slope = DepthSlopeOf(decal);
        REQUIRE(slope);
        const float maxZ = std::max({decal[0].z, decal[1].z, decal[2].z});
        const float r = MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, maxZ);
        // The two biases a GPU may apply: m exact or approximated, both allowed.
        const float exact = DepthBias(MaxDepthSlope(*slope), r, -1.0f, -1.0f, 0.0f);
        const float approx = DepthBias(MaxDepthSlope(*slope, true), r, -1.0f, -1.0f, 0.0f);
        int covered = 0, lost = 0, off = 0;
        std::string firstOff;
        for (uint32_t y = 0; y < FRG::Test::kSide; ++y)
            for (uint32_t x = 0; x < FRG::Test::kSide; ++x)
            {
                if (ClassifySample(decal, float(x) + 0.5f, float(y) + 0.5f) != SampleCoverage::Inside) continue;
                ++covered;
                if (Red(px, x, y) != 32u) { ++lost; continue; }              // the decal's colour is 0.125: 32 of 255
                const float o = depth[y * FRG::Test::kSide + x] - wallDepth[y * FRG::Test::kSide + x];
                bool matches = false;
                for (const float want : {exact, approx}) matches = matches || std::fabs(o - want) <= 1e-5f;
                if (!matches && off++ == 0)
                    firstOff = "pixel (" + std::to_string(x) + ", " + std::to_string(y) + "): the decal is " + std::to_string(o) +
                               " from the wall; DepthBias says " + std::to_string(exact) + " or " + std::to_string(approx);
            }
        CHECK(covered > 30);
        CHECK_MESSAGE(lost == 0, "the wall still shows at " << lost << " of the " << covered << " centres the decal covers");
        CHECK_MESSAGE(off == 0, firstOff);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
} // TEST_SUITE
