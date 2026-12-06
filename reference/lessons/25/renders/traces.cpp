// Lesson 25's traces, each with a check for every state its comments claim (frgtools/traces.py 25 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer (answer/src). The byhand_ traces check the By-hand answers, the further cases and the
// Deeper numbers; two of them make a device on the course's GPU (lavapipe), through FRG's own Instance and Device, with
// the validation layer on and FRG's own messenger, which logs what the layer reports and lets the call go on.
#include <Core/Log.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Rasterizer/Rasterization.hpp>
#include "/home/you/gpud-course/frg/tests/Test25Spirv.hpp"
#include "trace_support.hpp"

#include <array>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Pipelines;
using namespace FRG::Rasterizer;
using namespace FRG::Shaders;

using Tri = std::array<FramebufferPosition, 3>;
static bool Has(const std::vector<std::string>& m, const char* text)
{
    for (const auto& s : m) if (s.find(text) != std::string::npos) return true;
    return false;
}
static bool Near(float a, float b, float tol = 1e-7f) { return std::fabs(a - b) < tol; }
static const float kNaN = std::numeric_limits<float>::quiet_NaN();
static const float kInf = std::numeric_limits<float>::infinity();

// ---- a device on the course's GPU, as Lesson 10 makes one; FRG's messenger logs and counts each validation error
struct Gpu
{
    Instance instance;   // first: destroyed last
    Device   device;
};
static std::unique_ptr<Gpu> MakeGpu(bool clampFeature)
{
    auto instance = InstanceBuilder().SetApplicationName("lesson 25 traces").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    if (clampFeature) builder.SetDepthBiasClamp(true);
    auto device = builder.Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
    return std::unique_ptr<Gpu>(new Gpu{std::move(instance).Value(), std::move(device).Value()});
}
// The tests' pipeline (Test25Rasterization.cpp, Pipe()): a vec4 position a vertex, white, one RGBA8 attachment.
static GraphicsPipelineBuilder Pipe()
{
    GraphicsPipelineBuilder b;
    b.AddShader(std::span<const uint32_t>(test25::k_pos4_vert), ShaderStage::Vertex)
     .AddShader(std::span<const uint32_t>(test25::k_white_frag), ShaderStage::Fragment)
     .AddVertexBinding(0u, 16u)
     .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32A32_SFLOAT, 0u)
     .SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).SetCullMode(CullMode::None)
     .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM, BlendMode::Opaque);
    return b;
}

// =====================================================================================================================
// Step 2: 2.501 is 640.256 steps of 1/256, which rounds to 640 = 2.5 exactly; 2.503 is 640.768, which rounds to 641;
// 2.5 + 1/512 is 640.5, which goes to 640. Step 3: one edge by numbers, and the Deeper box's largest products.
TRACE(byhand_step2_3)
{
    CHECK(Near(2.501f * 256.0f, 640.256f, 1e-3f) && Near(2.503f * 256.0f, 640.768f, 1e-3f));
    CHECK(SnapToSubpixel(2.501f, 0.0f, 8u).x == 640 && 640.0 / 256.0 == 2.5);
    CHECK(SnapToSubpixel(2.503f, 0.0f, 8u).x == 641);
    CHECK(SnapToSubpixel(2.5f + 1.0f / 512.0f, 0.0f, 8u).x == 640);
    CHECK(SnapToSubpixel(2.5f, 0.0f, 4u).x == 40);                                  // 4 bits: sixteenths
    // Step 3's table: a = (0, 0), b = (256, 0), the edge one pixel long, running right
    const SubpixelPosition a{0, 0}, b{256, 0};
    CHECK(EdgeFunction(a, b, SubpixelPosition{128, 256}) == 65536);                 // below: positive
    CHECK(EdgeFunction(a, b, SubpixelPosition{128, -256}) == -65536);               // above: negative
    CHECK(EdgeFunction(a, b, SubpixelPosition{128, 0}) == 0);                       // on it
    CHECK(EdgeFunction(b, a, SubpixelPosition{128, 256}) == -65536);                // the edge turned round
    // Step 3's Deeper box: 65536 pixels of 256 steps is 2^24 steps; products up to 2^48, their difference below 2^49
    CHECK(65536LL * 256 == (1LL << 24));
    CHECK(int64_t(1LL << 24) * (1LL << 24) == (1LL << 48));
    // Step 3: Step 1's triangle, clockwise on the screen, 21 centres inside and 24 on an edge
    const Tri upper{{{2.5f, 2.5f, 0.5f}, {10.5f, 2.5f, 0.5f}, {2.5f, 10.5f, 0.5f}}};
    CHECK(EdgeFunction(SnapToSubpixel(2.5f, 2.5f, 8u), SnapToSubpixel(10.5f, 2.5f, 8u), SnapToSubpixel(2.5f, 10.5f, 8u)) > 0);
    int inside = 0, on = 0;
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x)
        {
            const SampleCoverage c = ClassifySample(upper, x + 0.5f, y + 0.5f);
            inside += c == SampleCoverage::Inside;
            on += c == SampleCoverage::OnEdge;
        }
    CHECK(inside == 21 && on == 24);
    // Step 4: the top-left rule covers 36 of them, 21 inside and the 15 on the top and left edges
    int covered = 0;
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) covered += TopLeftCovers(upper, x + 0.5f, y + 0.5f);
    CHECK(covered == 36 && covered - inside == 15);
}

// Step 5: the 4-sample table, and the slanting sweep's x + 2y for samples 0, 2, 1 and 3
TRACE(byhand_step5)
{
    const auto s = StandardSampleLocations(VK_SAMPLE_COUNT_4_BIT);
    if (s.size() != 4u) { CHECK(false); return; }                                    //~
    CHECK(s[0].x + 2 * s[0].y == 0.625f && s[2].x + 2 * s[2].y == 1.375f);
    CHECK(s[1].x + 2 * s[1].y == 1.625f && s[3].x + 2 * s[3].y == 2.375f);
    // the upright sweep: the count steps up just after the four x, 0.125, 0.375, 0.625, 0.875
    CHECK(s[2].x == 0.125f && s[0].x == 0.375f && s[3].x == 0.625f && s[1].x == 0.875f);
}

// Step 7: r at depth 0.5 is 2^-24; 0.5 + half of it is half-way between two floats, and rounds back to 0.5
TRACE(byhand_step7)
{
    const float r = MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, 0.5f);
    CHECK(r == std::ldexp(1.0f, -24) && std::ilogb(0.5f) == -1);
    volatile float half = 0.5f * r;
    CHECK(0.5f + half == 0.5f);                                                       // lost
    CHECK(0.5f + r != 0.5f);                                                          // one whole step is kept
    CHECK(Near(r, 5.96046e-08f, 1e-12f));
    // the ramp: r from 0.75, 2^-24, also where the depth is 0.265625, whose own step is 2^-25
    CHECK(MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, 0.75f) == std::ldexp(1.0f, -24));
    CHECK(MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, 0.265625f) == std::ldexp(1.0f, -25));
}

// Step 8: the slope triangles' m, both forms, and DepthBias against the GPU's numbers (make.out lines 273 to 280)
TRACE(byhand_step8)
{
    const auto s = DepthSlopeOf(Tri{{{0, 0, 0.125f}, {16, 0, 0.625f}, {16, 16, 0.875f}}});
    if (!s) { CHECK(false); return; }                                                 //~
    CHECK(Near(MaxDepthSlope(*s), 0.0349386f, 1e-7f) && MaxDepthSlope(*s, true) == 0.03125f);
    const float r = MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, 0.875f);
    const float m = MaxDepthSlope(*s, true);
    CHECK(DepthBias(m, r, 0.0f, 1.0f, 0.0f) == 0.03125f);
    CHECK(DepthBias(m, r, 0.0f, 2.0f, 0.0f) == 0.0625f);
    CHECK(DepthBias(m, r, 0.0f, 1.0f, 0.01f) == 0.01f);
    CHECK(DepthBias(m, r, 0.0f, -1.0f, -0.01f) == -0.01f);
    CHECK(DepthBias(m, r, 0.0f, 1.0f, -0.01f) == 0.03125f);
    CHECK(Near(DepthBias(m, r, 100.0f, 1.0f, 0.0f), 0.0312560f, 1e-7f));
}

// =====================================================================================================================
// Step 11
TRACE(step11)
{
    DeviceBuilder builder;                                  // features.depthBiasClamp: false, as every 1.0 feature starts
    CHECK(!builder.Desc().features.depthBiasClamp);
    { const DeviceFeatures& f = builder.Desc().features;                                            //~
      CHECK(!f.fillModeNonSolid && !f.wideLines && !f.largePoints && !f.depthClamp && !f.shaderClipDistance && !f.shaderCullDistance &&
            !f.samplerAnisotropy && !f.imageCubeArray && !f.sampleRateShading && !f.alphaToOne); }   //~
    builder.SetDepthClamp(true).SetDepthBiasClamp(true);    // features.depthClamp: true   features.depthBiasClamp: true
    CHECK(builder.Desc().features.depthClamp && builder.Desc().features.depthBiasClamp);
}
TRACE(byhand_step11)
{
    DeviceBuilder off;
    off.SetDepthBiasClamp(true);
    off.SetDepthBiasClamp(false);
    CHECK(!off.Desc().features.depthBiasClamp);                                       // false turns it off again
    // A device made with the feature: EnabledFeatures says so, and a clamp pipeline is made with no validation error
    auto gpu = MakeGpu(true);
    const bool on = gpu->device.EnabledFeatures().depthBiasClamp;
    CHECK(on);
    WRONG("row_left_out", !on);                                                       // false: never sent, never reported
    WRONG("row_name_misspelt", on);
    const uint64_t before = ValidationErrorsOnThisThread();
    auto pipeline = Pipe().SetDepthBias(0.0f, 1.0f, 0.01f).Build(gpu->device);
    const uint64_t errors = ValidationErrorsOnThisThread() - before;
    const std::string last = LastValidationErrorOnThisThread();
    CHECK(pipeline.HasValue() && errors == 0u);
    // the row left out: Build refuses before any Vulkan call, naming the feature; the layer sees nothing
    WRONG("row_left_out", errors == 0u && !pipeline && pipeline.GetError().Code() == ErrorCode::FeatureUnsupported &&
                               pipeline.GetError().Detail().find("a depth bias clamp of 0.01 needs the depthBiasClamp feature: DeviceBuilder::SetDepthBiasClamp(true)") != std::string::npos);
    // a misspelt name changes nothing the course's GPU can show
    WRONG("row_name_misspelt", pipeline.HasValue() && errors == 0u);
}

// =====================================================================================================================
// Step 12
TRACE(step12)
{
    DeviceFeatures none;                                // a device with no feature enabled
    GraphicsPipelineBuilder b;
    b.SetDepthBias(0.0f, 1.0f, 0.01f);                  // the bias on: constant factor 0, slope factor 1, clamp 0.01
    CHECK(b.Desc().rasterization.depthBiasEnable == VK_TRUE && b.Desc().rasterization.depthBiasConstantFactor == 0.0f &&
          b.Desc().rasterization.depthBiasSlopeFactor == 1.0f && b.Desc().rasterization.depthBiasClamp == 0.01f);
    std::vector<std::string> missing = MissingDeviceFeatures(b.Desc(), none);
                                                        // missing: one message, "a depth bias clamp of 0.01 needs the
                                                        // depthBiasClamp feature: DeviceBuilder::SetDepthBiasClamp(true)"
    CHECK(missing.size() == 1u && missing[0] == "a depth bias clamp of 0.01 needs the depthBiasClamp feature: DeviceBuilder::SetDepthBiasClamp(true)");
    WRONG("clamp_percent_f", missing.size() == 1u && missing[0].find("0.010000") != std::string::npos && Has(missing, "0.01"));
}
TRACE(byhand_step12)
{
    DeviceFeatures none;
    DeviceFeatures with;
    with.depthBiasClamp = true;
    const auto clamp = [](float c) { GraphicsPipelineBuilder b; b.SetDepthBias(0.0f, 1.0f, c); return b; };
    // the further cases
    const bool withEmpty = MissingDeviceFeatures(clamp(0.01f).Desc(), with).empty();
    GraphicsPipelineBuilder noClamp; noClamp.SetDepthBias(1.0f, 1.0f);
    const bool noClampEmpty = MissingDeviceFeatures(noClamp.Desc(), none).empty();
    GraphicsPipelineBuilder offB = clamp(0.01f); offB.SetDepthBias(false);
    const bool offEmpty = MissingDeviceFeatures(offB.Desc(), none).empty();
    GraphicsPipelineBuilder dyn = clamp(0.01f); dyn.AddDynamicState(VK_DYNAMIC_STATE_DEPTH_BIAS);
    const bool dynEmpty = MissingDeviceFeatures(dyn.Desc(), none).empty();
    const auto floorMsg = MissingDeviceFeatures(clamp(-0.01f).Desc(), none);
    const auto nanMsg = MissingDeviceFeatures(clamp(kNaN).Desc(), none);
    CHECK(withEmpty && noClampEmpty && offEmpty && dynEmpty);
    CHECK(floorMsg.size() == 1u && Has(floorMsg, "a depth bias clamp of -0.01 needs") && Has(nanMsg, "depthBiasClamp"));
    // By hand: "> 0" loses the floor and the NaN; the dynamic state not asked refuses a valid pipeline
    WRONG("clamp_gt_zero", floorMsg.empty() && nanMsg.empty());
    WRONG("dynamic_not_asked", !dynEmpty && Has(MissingDeviceFeatures(dyn.Desc(), none), "depthBiasClamp"));
    // Build on a device without the feature: FeatureUnsupported, the setter named, no Vulkan call, so no validation error
    auto gpu = MakeGpu(false);
    const uint64_t before = ValidationErrorsOnThisThread();
    auto pipeline = Pipe().SetDepthBias(0.0f, 1.0f, 0.01f).Build(gpu->device);
    const uint64_t errors = ValidationErrorsOnThisThread() - before;
    CHECK(!pipeline.HasValue() && pipeline.GetError().Code() == ErrorCode::FeatureUnsupported &&
          pipeline.GetError().Detail().find("DeviceBuilder::SetDepthBiasClamp(true)") != std::string::npos && errors == 0u);
    // the rule left out: Build hands it to Vulkan, the layer reports the rule, and FRG's messenger lets the call go on
    WRONG("rule_left_out", pipeline.HasValue() && errors == 1u &&
                           LastValidationErrorOnThisThread().find("VUID-VkGraphicsPipelineCreateInfo-pDynamicStates-00754") != std::string::npos);
}

// =====================================================================================================================
// Step 13
TRACE(step13)
{
    SubpixelPosition a = SnapToSubpixel(2.5f, 10.5f, 8u);      // a: (640, 2688), in steps of 1/256
    CHECK(a.x == 640 && a.y == 2688);
    SubpixelPosition b = SnapToSubpixel(2.501f, 0.0f, 8u);     // b.x: 640, the same step as 2.5
    CHECK(b.x == 640 && b.y == 0);
    SubpixelPosition c = SnapToSubpixel(2.503f, 0.0f, 8u);     // c.x: 641, one step to the right
    CHECK(c.x == 641);
    WRONG("snap_truncate", c.x == 640);
    int64_t e = EdgeFunction(SubpixelPosition{0, 0}, SubpixelPosition{256, 0}, SubpixelPosition{0, 256});
                                                               // e: 65536, p below an edge that runs right
    CHECK(e == 65536);
    WRONG("edge_sign_turned", e == -65536);
}
TRACE(byhand_step13)
{
    // the further cases
    CHECK(SnapToSubpixel(-0.001f, 0.0f, 8u).x == 0);
    const SubpixelPosition m = SnapToSubpixel(-1.0f, -0.25f, 8u);
    CHECK(m.x == -256 && m.y == -64);
    CHECK(SnapToSubpixel(2.5f, 0.0f, 4u).x == 40);
    CHECK(SnapToSubpixel(2.5f + 0.5f / 256.0f, 0.0f, 8u).x == 640);
    CHECK(SnapToSubpixel(2.5f + 1.5f / 256.0f, 0.0f, 8u).x == 642);
    CHECK(SnapToSubpixel(20000.0f, 0.0f, 8u).x == 5120000);
    const SubpixelPosition a{0, 0}, b{256, 0};
    CHECK(EdgeFunction(a, b, SubpixelPosition{0, -256}) == -65536);
    CHECK(EdgeFunction(b, a, SubpixelPosition{0, 256}) == -65536);
    CHECK(EdgeFunction(a, b, SubpixelPosition{512, 0}) == 0);
    CHECK(EdgeFunction(SubpixelPosition{100, 50}, SubpixelPosition{300, 250}, SubpixelPosition{200, 150}) == 0 && 200 * 100 == 20000);
    const SubpixelPosition far0{-8388608, -8388608}, far1{8388608, -8388607}, p{8388607, 8388608};
    const int64_t far = EdgeFunction(far0, far1, p);
    CHECK(far == 281474959933441LL && far == int64_t(16777216) * 16777216 - 16777215);
    // By hand
    WRONG("snap_llround", SnapToSubpixel(2.5f + 0.5f / 256.0f, 0.0f, 8u).x == 641);       // 640.5 goes to 641
    WRONG("snap_always_8", SnapToSubpixel(2.5f, 0.0f, 4u).x == 640);
    WRONG("edge_in_float", far == 281474959933440LL);                                       // 1 less: a float rounds
}

// =====================================================================================================================
// Step 14
TRACE(step14)
{
    std::array<FramebufferPosition, 3> tri{{{2.5f, 2.5f, 0.5f}, {10.5f, 2.5f, 0.5f}, {2.5f, 10.5f, 0.5f}}};
                                                           // Step 1's triangle; z, its depth, is not used here
    SampleCoverage in = ClassifySample(tri, 4.5f, 4.5f);   // Inside
    CHECK(in == SampleCoverage::Inside);
    CHECK(ClassifySample(std::array<FramebufferPosition, 3>{{{2.5f, 2.5f, 0.9f}, {10.5f, 2.5f, 0.1f}, {2.5f, 10.5f, 0.3f}}}, 4.5f, 4.5f) == SampleCoverage::Inside);
    SampleCoverage on = ClassifySample(tri, 6.5f, 2.5f);   // OnEdge: on the top edge, y = 2.5
    CHECK(on == SampleCoverage::OnEdge);
    SampleCoverage out = ClassifySample(tri, 8.5f, 8.5f);  // Outside: beyond the long edge, x + y = 13
    CHECK(out == SampleCoverage::Outside);
}
TRACE(byhand_step14)
{
    const Tri tri{{{2.5f, 2.5f, 0.5f}, {10.5f, 2.5f, 0.5f}, {2.5f, 10.5f, 0.5f}}};
    const Tri turned{tri[0], tri[2], tri[1]};
    bool same = true;
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) same = same && ClassifySample(turned, x + 0.5f, y + 0.5f) == ClassifySample(tri, x + 0.5f, y + 0.5f);
    CHECK(same);
    CHECK(ClassifySample(turned, 4.5f, 4.5f) == SampleCoverage::Inside);
    WRONG("classify_unturned", ClassifySample(turned, 4.5f, 4.5f) == SampleCoverage::Outside);
    CHECK(ClassifySample(tri, 2.5f, 2.5f) == SampleCoverage::OnEdge);                     // a corner: on two edges
    const Tri line{{{2.5f, 2.5f, 0.5f}, {10.5f, 10.5f, 0.5f}, {6.5f, 6.5f, 0.5f}}};
    for (float c : {2.5f, 4.5f, 6.5f, 10.5f}) CHECK(ClassifySample(line, c, c) == SampleCoverage::Outside);
    WRONG("classify_no_area_kept", ClassifySample(line, 4.5f, 4.5f) == SampleCoverage::OnEdge);
    CHECK(ClassifySample(Tri{{{2.501f, 0, 0.5f}, {12, 0, 0.5f}, {2.501f, 16, 0.5f}}}, 2.5f, 8.5f) == SampleCoverage::OnEdge);
    CHECK(ClassifySample(Tri{{{2.503f, 0, 0.5f}, {12, 0, 0.5f}, {2.503f, 16, 0.5f}}}, 2.5f, 8.5f) == SampleCoverage::Outside);
    CHECK(ClassifySample(tri, 2.5f - 0.4f / 256.0f, 5.5f) == SampleCoverage::OnEdge);
    CHECK(ClassifySample(tri, 2.5f + 0.4f / 256.0f, 5.5f) == SampleCoverage::OnEdge);
    WRONG("classify_sample_floored", ClassifySample(tri, 2.5f - 0.4f / 256.0f, 5.5f) == SampleCoverage::Outside);
    const Tri near{{{2.52f, 0, 0.5f}, {12, 0, 0.5f}, {2.52f, 16, 0.5f}}};
    CHECK(ClassifySample(near, 2.5f, 8.5f, 4u) == SampleCoverage::OnEdge && ClassifySample(near, 2.5f, 8.5f, 8u) == SampleCoverage::Outside);
    WRONG("classify_vertices_at_8", ClassifySample(near, 2.5f, 8.5f, 4u) == SampleCoverage::Outside);
    // 2.52 x 16 = 40.32, which snaps to 40: 2.5. 2.52 x 256 = 645.12, which snaps to 645
    CHECK(SnapToSubpixel(2.52f, 0.0f, 4u).x == 40 && SnapToSubpixel(2.52f, 0.0f, 8u).x == 645);
    CHECK(SnapToSubpixel(2.5f - 0.4f / 256.0f, 0.0f, 8u).x == 640 && SnapToSubpixel(2.5f + 0.4f / 256.0f, 0.0f, 8u).x == 640);
}

// =====================================================================================================================
// Step 15
TRACE(step15)
{
    std::array<FramebufferPosition, 3> tri{{{2.5f, 2.5f, 0.5f}, {10.5f, 2.5f, 0.5f}, {2.5f, 10.5f, 0.5f}}};  //~
    SubpixelPosition o{0, 0};
    bool top = IsTopLeftEdge(o, SubpixelPosition{256, 0});      // true: level, running right
    CHECK(top);
    bool left = IsTopLeftEdge(o, SubpixelPosition{0, -256});    // true: running up the screen
    CHECK(left);
    WRONG("topleft_y_up", !left);
    bool down = IsTopLeftEdge(o, SubpixelPosition{0, 256});     // false: running down
    CHECK(!down);
    bool corner = TopLeftCovers(tri, 2.5f, 2.5f);   // true: on the top edge and the left edge, both kept
    CHECK(corner);
    WRONG("topleft_y_up", !corner);
    bool right = TopLeftCovers(tri, 10.5f, 2.5f);   // false: on the top edge, and on the long edge too
    CHECK(!right);
    WRONG("topleft_first_true", right);
    bool lng = TopLeftCovers(tri, 6.5f, 6.5f);      // false: on the long edge, which runs down and left
    CHECK(!lng);
    WRONG("topleft_any_edge", lng);
}
TRACE(byhand_step15)
{
    const SubpixelPosition o{0, 0};
    CHECK(!IsTopLeftEdge(o, SubpixelPosition{-256, 0}));
    CHECK(IsTopLeftEdge(o, SubpixelPosition{100, -1}));
    CHECK(!IsTopLeftEdge(o, SubpixelPosition{-100, 1}));
    const Tri tri{{{2.5f, 2.5f, 0.5f}, {10.5f, 2.5f, 0.5f}, {2.5f, 10.5f, 0.5f}}};
    const Tri turned{tri[0], tri[2], tri[1]};
    int covered = 0;
    bool same = true;
    const std::vector<Tri> halves{Tri{{{2, 2, 0.5f}, {10, 2, 0.5f}, {2, 10, 0.5f}}}, Tri{{{10, 2, 0.5f}, {10, 10, 0.5f}, {2, 10, 0.5f}}}};
    std::vector<Tri> fan;
    const std::array<std::array<float, 2>, 8> ring{{{0, 0}, {8, 0}, {16, 0}, {16, 8}, {16, 16}, {8, 16}, {0, 16}, {0, 8}}};
    for (size_t i = 0; i < 8; ++i) fan.push_back(Tri{{{8, 8, 0.5f}, {ring[i][0], ring[i][1], 0.5f}, {ring[(i + 1) % 8][0], ring[(i + 1) % 8][1], 0.5f}}});
    bool halvesOnce = true, fanOnce = true;
    int halvesTwice = 0;
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x)
        {
            const float sx = x + 0.5f, sy = y + 0.5f;
            covered += TopLeftCovers(tri, sx, sy);
            same = same && TopLeftCovers(turned, sx, sy) == TopLeftCovers(tri, sx, sy);
            int n = 0;
            for (const Tri& t : halves) n += TopLeftCovers(t, sx, sy);
            halvesOnce = halvesOnce && n == ((x >= 2 && x < 10 && y >= 2 && y < 10) ? 1 : 0);
            halvesTwice += n == 2;
            int f = 0;
            for (const Tri& t : fan) f += TopLeftCovers(t, sx, sy);
            fanOnce = fanOnce && f == 1;
        }
    CHECK(covered == 36 && same && halvesOnce && fanOnce);
    WRONG("topleft_any_edge", halvesTwice == 8);           // the diagonal x + y = 12 inside the square: 8 centres
    const Tri near{{{2.52f, 0, 0.5f}, {12, 0, 0.5f}, {2.52f, 16, 0.5f}}};
    CHECK(TopLeftCovers(near, 2.5f, 8.5f, 4u) && !TopLeftCovers(near, 2.5f, 8.5f, 8u));
    CHECK(TopLeftCovers(tri, 2.5f - 0.4f / 256.0f, 5.5f));
    CHECK(!TopLeftCovers(Tri{{{2.5f, 2.5f, 0.5f}, {10.5f, 10.5f, 0.5f}, {6.5f, 6.5f, 0.5f}}}, 6.5f, 6.5f));
}

// =====================================================================================================================
// Step 16
TRACE(step16)
{
    std::span<const SampleLocation> four = StandardSampleLocations(VK_SAMPLE_COUNT_4_BIT);
                                         // four.size(): 4   four[0]: (0.375, 0.125)   four[3]: (0.625, 0.875)
    CHECK(four.size() == 4u && four[0].x == 0.375f && four[0].y == 0.125f && four[3].x == 0.625f && four[3].y == 0.875f);
    std::span<const SampleLocation> none = StandardSampleLocations(VK_SAMPLE_COUNT_32_BIT);
                                         // none.size(): 0, no standard locations
    CHECK(none.size() == 0u);
}
TRACE(byhand_step16)
{
    const auto one = StandardSampleLocations(VK_SAMPLE_COUNT_1_BIT);
    const auto two = StandardSampleLocations(VK_SAMPLE_COUNT_2_BIT);
    CHECK(one.size() == 1u && one[0].x == 0.5f && one[0].y == 0.5f);
    CHECK(two.size() == 2u && two[0].x == 0.75f && two[0].y == 0.75f && two[1].x == 0.25f && two[1].y == 0.25f);
    CHECK(StandardSampleLocations(VK_SAMPLE_COUNT_64_BIT).empty() && StandardSampleLocations(VkSampleCountFlagBits(3)).empty());
    const std::array<SampleLocation, 8> want8{{{0.5625f, 0.3125f}, {0.4375f, 0.6875f}, {0.8125f, 0.5625f}, {0.3125f, 0.1875f},
                                               {0.1875f, 0.8125f}, {0.0625f, 0.4375f}, {0.6875f, 0.9375f}, {0.9375f, 0.0625f}}};
    const std::array<SampleLocation, 16> want16{{{0.5625f, 0.5625f}, {0.4375f, 0.3125f}, {0.3125f, 0.625f}, {0.75f, 0.4375f},
                                                 {0.1875f, 0.375f}, {0.625f, 0.8125f}, {0.8125f, 0.6875f}, {0.6875f, 0.1875f},
                                                 {0.375f, 0.875f}, {0.5f, 0.0625f}, {0.25f, 0.125f}, {0.125f, 0.75f},
                                                 {0.0f, 0.5f}, {0.9375f, 0.25f}, {0.875f, 0.9375f}, {0.0625f, 0.0f}}};
    const auto eight = StandardSampleLocations(VK_SAMPLE_COUNT_8_BIT);
    const auto sixteen = StandardSampleLocations(VK_SAMPLE_COUNT_16_BIT);
    bool ok = eight.size() == 8u && sixteen.size() == 16u;
    for (size_t i = 0; ok && i < 8; ++i) ok = eight[i].x == want8[i].x && eight[i].y == want8[i].y;
    for (size_t i = 0; ok && i < 16; ++i) ok = sixteen[i].x == want16[i].x && sixteen[i].y == want16[i].y;
    CHECK(ok);
    // By hand: two entries swapped leave the set of places the same, so a count of samples on one side cannot see it
    const auto four = StandardSampleLocations(VK_SAMPLE_COUNT_4_BIT);
    int leftHalf = 0;
    for (const SampleLocation& s : four) leftHalf += s.x < 0.5f;
    CHECK(leftHalf == 2);
    WRONG("locations_swapped", leftHalf == 2 && four[1].x == 0.125f && four[1].y == 0.625f);
}

// =====================================================================================================================
// Step 17
TRACE(step17)
{
    std::array<FramebufferPosition, 3> tri{{{0, 0, 0.125f}, {16, 0, 0.625f}, {16, 16, 0.875f}}};
                                                       // depth 0.125 + x / 32 + y / 64 (Step 8's triangle)
    std::optional<DepthSlope> s = DepthSlopeOf(tri);   // s: dzdx 0.03125 (1/32), dzdy 0.015625 (1/64)
    CHECK(s.has_value() && Near(s->dzdx, 0.03125f) && Near(s->dzdy, 0.015625f));
    WRONG("slope_swapped", s.has_value() && Near(s->dzdx, 0.015625f) && Near(s->dzdy, 0.03125f));
    float m = MaxDepthSlope(*s);                       // m: 0.0349386, the slope's length
    CHECK(Near(m, 0.0349386f));
    float larger = MaxDepthSlope(*s, true);            // larger: 0.03125, the larger part
    CHECK(larger == 0.03125f);
    WRONG("maxslope_approx_ignored", Near(larger, 0.0349386f));
    WRONG("maxslope_sum", Near(larger, 0.046875f));
}
TRACE(byhand_step17)
{
    // Step 17's numbers: x1 = 16, y1 = 0, z1 = 0.5; x2 = 16, y2 = 16, z2 = 0.75; det 256; 8 / 256 and 4 / 256
    CHECK(16.0 * 16 - 16.0 * 0 == 256.0 && (0.5 * 16 - 0.75 * 0) / 256 == 1.0 / 32 && (16 * 0.75 - 16 * 0.5) / 256 == 1.0 / 64);
    const Tri first{{{0, 0, 0.125f}, {16, 0, 0.625f}, {16, 16, 0.875f}}};
    const auto s = DepthSlopeOf(first);
    const auto other = DepthSlopeOf(Tri{{{0, 0, 0.125f}, {16, 16, 0.875f}, {0, 16, 0.375f}}});
    const auto turned = DepthSlopeOf(Tri{first[0], first[2], first[1]});
    CHECK(s && other && turned && Near(other->dzdx, s->dzdx) && Near(other->dzdy, s->dzdy) && Near(turned->dzdx, s->dzdx) && Near(turned->dzdy, s->dzdy));
    const auto down = DepthSlopeOf(Tri{{{0, 0, 0.9f}, {10, 0, 0.9f}, {0, 10, 0.4f}}});
    CHECK(down && Near(down->dzdx, 0.0f) && Near(down->dzdy, -0.05f));
    CHECK(!DepthSlopeOf(Tri{{{2.5f, 2.5f, 0.1f}, {10.5f, 10.5f, 0.2f}, {6.5f, 6.5f, 0.3f}}}).has_value());
    CHECK(Near(MaxDepthSlope(DepthSlope{3.0f / 32, 4.0f / 32}), 5.0f / 32) && MaxDepthSlope(DepthSlope{3.0f / 32, 4.0f / 32}, true) == 4.0f / 32);
    CHECK(Near(MaxDepthSlope(DepthSlope{-0.3f, -0.4f}), 0.5f) && MaxDepthSlope(DepthSlope{-0.5f, 0.25f}, true) == 0.5f);
    CHECK(MaxDepthSlope(DepthSlope{}) == 0.0f);
    // Step 8's Deeper box: the length, sqrt(5) / 64, is 0.0349 to three figures
    CHECK(Near(MaxDepthSlope(*s), std::sqrt(5.0f) / 64.0f) && Near(MaxDepthSlope(*s), 0.0349f, 1e-4f));
}

// =====================================================================================================================
// Step 18
TRACE(step18)
{
    float r = MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, 0.5f);   // r: 2^-24, about 5.96e-08
    CHECK(r == std::ldexp(1.0f, -24));
    WRONG("r_frexp", r == std::ldexp(1.0f, -23));
    WRONG("r_hidden_bit", r == std::ldexp(1.0f, -25));
    float o = DepthBias(0.03125f, r, 100.0f, 1.0f, 0.0f);    // o: 0.03125 + 100 r, about 0.031256; clamp 0: none
    CHECK(o == 0.03125f + 100.0f * r && Near(o, 0.031256f, 1e-6f));
    WRONG("bias_zero_ceiling", o == 0.0f);
    float c = DepthBias(0.03125f, r, 100.0f, 1.0f, 0.01f);   // c: 0.01, the clamp a ceiling on the whole sum
    CHECK(c == 0.01f);
    WRONG("bias_slope_part_only", c == 0.01f + 100.0f * r);
}
TRACE(byhand_step18)
{
    using F = VkFormat;
    const float r = std::ldexp(1.0f, -24);
    CHECK(MinimumResolvableDifference(VK_FORMAT_D16_UNORM, 0.5f) == std::ldexp(1.0f, -16) &&
          MinimumResolvableDifference(VK_FORMAT_D16_UNORM_S8_UINT, 0.1f) == std::ldexp(1.0f, -16));
    CHECK(MinimumResolvableDifference(VK_FORMAT_X8_D24_UNORM_PACK32, 0.9f) == r && MinimumResolvableDifference(VK_FORMAT_D24_UNORM_S8_UINT, 0.0f) == r);
    CHECK(MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, 0.9f) == r && MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, 0.25f) == std::ldexp(1.0f, -25));
    CHECK(MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT_S8_UINT, 0.0625f) == std::ldexp(1.0f, -27) &&
          MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, 1.0f) == std::ldexp(1.0f, -23));
    const float atInf = MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, kInf);
    CHECK(MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, 0.0f) == 0.0f && atInf == 0.0f &&
          MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, kNaN) == 0.0f && MinimumResolvableDifference(F(VK_FORMAT_R8G8B8A8_UNORM), 0.5f) == 0.0f);
    WRONG("r_eq_zero", std::isinf(atInf));
    WRONG("r_eq_zero", std::isinf(MinimumResolvableDifference(VK_FORMAT_D32_SFLOAT, kNaN)));   // NaN: ilogb INT_MAX here
    // std::ilogb, as measured here (MSVC 19.51, the UCRT): INT_MIN for 0, INT_MAX for NaN and infinity; e for 0.5, 0.9, 0.25
    volatile float zero = 0.0f;
    CHECK(std::ilogb(zero) == INT_MIN && std::ilogb(kNaN) == INT_MAX && std::ilogb(kInf) == INT_MAX);
    CHECK(std::ilogb(0.5f) == -1 && std::ilogb(0.9f) == -1 && std::ilogb(0.25f) == -2);
    int fe = 0; std::frexp(0.5f, &fe);
    CHECK(fe == 0);                                                    // frexp counts from 0.5: one more than ilogb
    // a denormal: its exponent is -127 or below; 2^-150 is below the smallest float, 2^-149
    volatile int m150 = -150;
    CHECK(!std::isnormal(std::numeric_limits<float>::denorm_min()) && std::ldexp(1.0f, -149) > 0.0f && std::ldexp(1.0f, m150) == 0.0f);
    // DepthBias's further cases
    CHECK(DepthBias(0.0f, r, 1.0f, 0.0f, 0.0f) == r && DepthBias(0.0f, r, -2.0f, 0.0f, 0.0f) == -2.0f * r);
    CHECK(DepthBias(0.03125f, r, 0.0f, 2.0f, 0.0f) == 0.0625f);
    CHECK(DepthBias(0.03125f, r, 0.0f, 1.0f, 0.01f) == 0.01f);
    CHECK(DepthBias(0.03125f, r, 0.0f, -1.0f, -0.01f) == -0.01f);
    CHECK(DepthBias(0.03125f, r, 0.0f, 1.0f, -0.01f) == 0.03125f);
    CHECK(DepthBias(0.03125f, r, 0.0f, -1.0f, 0.01f) == -0.03125f);
    CHECK(DepthBias(0.03125f, r, 0.0f, 1.0f, kNaN) == 0.03125f);
    CHECK(DepthBias(0.0f, r, 1000000.0f, 0.0f, 0.01f) == 0.01f);
}
