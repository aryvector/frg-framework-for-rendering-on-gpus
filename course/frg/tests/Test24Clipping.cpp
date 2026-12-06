/**
 * @file    Test24Clipping.cpp
 * @brief   Lesson 24: clipping, depth clamp and the viewport. Three more Vulkan 1.0 features reach the device and are
 *          checked by Build; the rules of the specification's vertex post-processing (the view volume, a polygon
 *          clipped to it, the viewport transform, depth clamping, a viewport's own rules) are checked by themselves,
 *          then against what the GPU draws and the depth it stores. The tests are in the order the lesson writes the code.
 */
#include "TestSupport.hpp"
#include "GpuCanvas.hpp"
#include "Test24Spirv.hpp"
#include <Rasterizer/Clipping.hpp>
#include <Devices/Device.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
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
bool Has(const std::vector<std::string>& messages, const char* text)
{
    return std::any_of(messages.begin(), messages.end(), [&](const std::string& m) { return m.find(text) != std::string::npos; });
}
bool Close(float a, float b, float tolerance = 1e-5f) { return std::fabs(a - b) <= tolerance; }

// Inside the view volume to within a float's rounding: a vertex ClipPolygon puts on a plane can be a hair outside it.
bool InsideWithin(const ClipPosition& p, float e = 1e-5f)
{
    return p.x >= -p.w - e && p.x <= p.w + e && p.y >= -p.w - e && p.y <= p.w + e && p.z >= -e && p.z <= p.w + e;
}

auto AllThree = [](DeviceBuilder& b) { b.SetDepthClamp(true).SetShaderClipDistance(true).SetShaderCullDistance(true); };

// A pipeline drawing white: a vec4 clip position and a float clip or cull distance (20 bytes a vertex), both faces drawn.
// With a depth format, the depth test is ALWAYS, so every fragment writes its depth.
GraphicsPipelineBuilder White(std::span<const uint32_t> vertex, VkFormat depthFormat = VK_FORMAT_UNDEFINED)
{
    GraphicsPipelineBuilder b;
    b.AddShader(vertex, ShaderStage::Vertex)
     .AddShader(std::span<const uint32_t>(test24::k_white_frag), ShaderStage::Fragment)
     .AddVertexBinding(0u, 20u)
     .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32A32_SFLOAT, 0u)
     .SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).SetCullMode(CullMode::None)
     .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);
    if (vertex.data() != test24::k_pos4_vert) b.AddVertexAttribute(1u, 0u, VK_FORMAT_R32_SFLOAT, 16u);
    if (depthFormat != VK_FORMAT_UNDEFINED) b.SetDepthFormat(depthFormat).SetDepthTest(true, VK_COMPARE_OP_ALWAYS);
    return b;
}
const std::span<const uint32_t> kPos4{test24::k_pos4_vert};
const std::span<const uint32_t> kClip{test24::k_clip_vert};
const std::span<const uint32_t> kCull{test24::k_cull_vert};

// x, y, z, w and the distance of each vertex.
std::vector<float> Vertices(const std::vector<std::array<float, 5>>& v)
{
    std::vector<float> d;
    for (const auto& a : v) d.insert(d.end(), a.begin(), a.end());
    return d;
}

std::vector<uint32_t> DrawData(FRG::Test::Canvas& c, const Pipeline& p, const std::vector<float>& data,
                               const VkViewport* viewport = nullptr, float depthClear = 1.0f)
{
    const Buffer vertices = FRG::Test::VertexBuffer(c, data);
    return FRG::Test::Draw(c, p, [&](VkCommandBuffer cb) {
        if (viewport) vkCmdSetViewport(cb, 0u, 1u, viewport);   // after Draw's own full-canvas viewport
        const VkBuffer vb = vertices.Handle(); const VkDeviceSize zero = 0u;
        vkCmdBindVertexBuffers(cb, 0u, 1u, &vb, &zero);
        vkCmdDraw(cb, uint32_t(data.size() / 5u), 1u, 0u, 0u);
    }, VkClearColorValue{{0.f, 0.f, 0.f, 1.f}}, depthClear);
}
bool Lit(const std::vector<uint32_t>& px, uint32_t x, uint32_t y) { return (FRG::Test::At(px, x, y) & 0xFFFFFFu) != 0u; }

// Normalised device x and y at the centre of pixel k of the 16-pixel canvas.
float NdcAt(uint32_t k) { return (float(k) + 0.5f) / 8.0f - 1.0f; }

// Two triangles over the canvas, depth z = 0.5 + x: -0.5 at the left edge, 1.5 at the right.
const std::vector<float> kRamp = Vertices({{-1, -1, -0.5f, 1, 0}, {1, -1, 1.5f, 1, 0}, {-1, 1, -0.5f, 1, 0},
                                           {1, -1, 1.5f, 1, 0}, {1, 1, 1.5f, 1, 0}, {-1, 1, -0.5f, 1, 0}});
const VkViewport kFull{0.f, 0.f, float(FRG::Test::kSide), float(FRG::Test::kSide), 0.f, 1.f};

// Whether the point lies inside the convex polygon `f` (framebuffer x, y), and how far it is from the nearest edge.
bool InsideConvex(const std::vector<FramebufferPosition>& f, float px, float py, float& margin)
{
    margin = 1e9f;
    int sign = 0;
    bool inside = f.size() >= 3u;
    for (size_t i = 0; i < f.size(); ++i)
    {
        const FramebufferPosition& a = f[i];
        const FramebufferPosition& b = f[(i + 1) % f.size()];
        const float ex = b.x - a.x, ey = b.y - a.y, len = std::sqrt(ex * ex + ey * ey);
        const float cross = ex * (py - a.y) - ey * (px - a.x);
        if (len > 0.0f) margin = std::min(margin, std::fabs(cross) / len);
        const int s = cross > 0.0f ? 1 : cross < 0.0f ? -1 : 0;
        if (s != 0 && sign != 0 && s != sign) inside = false;
        if (s != 0) sign = s;
    }
    return inside;
}
} // namespace

TEST_SUITE("L24")
{
// ------------------------------------------------------------------ three more features

FRG_TEST("The device builder records the three features for clipping and depth clamp",
         "depthClamp, shaderClipDistance and shaderCullDistance are Vulkan 1.0 features like Lesson 23's three: off unless "
         "asked for.",
         "Three setters, and three rows in Lesson 23's table of Vulkan 1.0 features.")
{
    const DeviceFeatures off = DeviceBuilder().Desc().features;
    CHECK_FALSE(off.depthClamp);
    CHECK_FALSE(off.shaderClipDistance);
    CHECK_FALSE(off.shaderCullDistance);
    DeviceBuilder b;
    AllThree(b);
    CHECK(b.Desc().features.depthClamp);
    CHECK(b.Desc().features.shaderClipDistance);
    CHECK(b.Desc().features.shaderCullDistance);
}

FRG_TEST("gl_ClipDistance cuts a triangle where the clip distance, mixed across the triangle, falls below 0",
         "A clip distance is a plane of your own: written at each vertex, interpolated across the primitive, and the "
         "part where it is negative is clipped away. The canvas covered, the distance x + 0.25: the columns left of "
         "x = -0.25 must be empty. Without shaderClipDistance on the device the shader is invalid "
         "(VUID-VkShaderModuleCreateInfo-pCode-08740).",
         "A validation error means the feature did not reach the device: a row for shaderClipDistance in the table.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas(false, AllThree);
        auto pipeline = White(kClip).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        const auto px = DrawData(*canvas, *pipeline, Vertices({{-1, -1, 0.5f, 1, -0.75f}, {1, -1, 0.5f, 1, 1.25f}, {-1, 1, 0.5f, 1, -0.75f},
                                                              {1, -1, 0.5f, 1, 1.25f}, {1, 1, 0.5f, 1, 1.25f}, {-1, 1, 0.5f, 1, -0.75f}}));
        int wrong = 0;
        for (uint32_t y = 0; y < FRG::Test::kSide; ++y)
            for (uint32_t x = 0; x < FRG::Test::kSide; ++x)
                if (Lit(px, x, y) != (NdcAt(x) + 0.25f >= 0.0f)) ++wrong;
        CHECK_MESSAGE(wrong == 0, wrong << " pixels differ from where x + 0.25 is 0 or more");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("gl_CullDistance discards a triangle only when it is negative at every vertex",
         "A cull distance removes a whole primitive, never part of one: the left triangle, -1 at all three vertices, is "
         "gone; the right, -1 at two and 1 at one, is drawn whole.",
         "A validation error means shaderCullDistance did not reach the device.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas(false, AllThree);
        auto pipeline = White(kCull).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        const auto px = DrawData(*canvas, *pipeline, Vertices({{-1, -1, 0.5f, 1, -1}, {0, -1, 0.5f, 1, -1}, {-1, 1, 0.5f, 1, -1},
                                                              {0, -1, 0.5f, 1, -1}, {1, -1, 0.5f, 1, 1}, {0, 1, 0.5f, 1, -1}}));
        CHECK_MESSAGE(!Lit(px, 2, 2), "the left triangle, negative at every vertex, was drawn");
        CHECK_MESSAGE(Lit(px, 9, 2), "the right triangle was culled, though one vertex is positive");
        CHECK_MESSAGE(Lit(px, 8, 13), "the right triangle was cut, not drawn whole: a cull distance does not clip");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ what a pipeline needs of the device

FRG_TEST("MissingDeviceFeatures names depthClamp for a pipeline with depth clamp",
         "Depth clamp on a device without the depthClamp feature is invalid "
         "(VUID-VkPipelineRasterizationStateCreateInfo-depthClampEnable-00782): the validation layer reports it, and "
         "the tests stop the call.",
         "One more rule in Lesson 23's function: depthClampEnable, and the device lacks depthClamp.")
{
    DeviceFeatures none;
    DeviceFeatures with;
    with.depthClamp = true;
    const auto missing = MissingDeviceFeatures(GraphicsPipelineBuilder().SetDepthClamp(true).Desc(), none);
    CHECK(Has(missing, "depthClamp"));
    CHECK(Has(missing, "SetDepthClamp"));
    CHECK(MissingDeviceFeatures(GraphicsPipelineBuilder().SetDepthClamp(true).Desc(), with).empty());
    CHECK(MissingDeviceFeatures(GraphicsPipelineBuilder().Desc(), none).empty());
}

FRG_TEST("Build refuses depth clamp on a device without depthClamp",
         "Refused by Build, the pipeline fails the same way on every GPU, with the setter that fixes it in the message.",
         "Lesson 23's check in Build already calls MissingDeviceFeatures: the new rule is enough.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas();
        const auto pipeline = White(kPos4).SetDepthClamp(true).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(!pipeline, "Build made the pipeline: depth clamp was not compared with the device's features");
        const bool named = pipeline.GetError().Code() == ErrorCode::FeatureUnsupported &&
                           pipeline.GetError().Detail().find("SetDepthClamp") != std::string::npos;
        CHECK_MESSAGE(named, "the error is " << NameOf(pipeline.GetError().Code()) << ": " << pipeline.GetError().Detail());
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ the view volume, and depth clamping

FRG_TEST("OutsidePlanes names each plane of the view volume a position is outside",
         "The view volume is -w <= x <= w, -w <= y <= w, 0 <= z <= w. A position outside one plane is cut by it; outside "
         "none, it is kept as it is.",
         "One bit per plane, x and y against -w and w, z against 0 and w.")
{
    CHECK(OutsidePlanes(ClipPosition{0.f, 0.f, 0.5f, 1.f}) == 0u);
    CHECK(OutsidePlanes(ClipPosition{1.f, -1.f, 1.f, 1.f}) == 0u);                     // on the boundary is inside
    CHECK(OutsidePlanes(ClipPosition{0.f, 0.f, 0.f, 1.f}) == 0u);                      // z = 0 is on the near plane: inside
    CHECK(OutsidePlanes(ClipPosition{-1.5f, 0.f, 0.5f, 1.f}) == ClipPlane::MinusX);
    CHECK(OutsidePlanes(ClipPosition{3.f, 0.f, 0.5f, 2.f}) == ClipPlane::PlusX);
    CHECK(OutsidePlanes(ClipPosition{0.f, -2.f, 0.5f, 1.f}) == ClipPlane::MinusY);
    CHECK(OutsidePlanes(ClipPosition{0.f, 2.f, 0.5f, 1.f}) == ClipPlane::PlusY);
    CHECK(OutsidePlanes(ClipPosition{0.f, 0.f, -0.1f, 1.f}) == ClipPlane::Near);
    CHECK(OutsidePlanes(ClipPosition{0.f, 0.f, 1.1f, 1.f}) == ClipPlane::Far);
    CHECK(OutsidePlanes(ClipPosition{2.f, 2.f, 2.f, 1.f}) == (ClipPlane::PlusX | ClipPlane::PlusY | ClipPlane::Far));
    CHECK(OutsidePlanes(ClipPosition{0.f, 0.f, 1.5f, 2.f}) == 0u);                     // far is z = w, not z = 1
    CHECK(OutsidePlanes(ClipPosition{0.f, 0.f, 2.5f, 2.f}) == ClipPlane::Far);
}

FRG_TEST("A position with w below 0 is outside the view volume, and depth clamp drops only near and far",
         "A vertex behind the eye has w < 0: then -w > w, and no x lies between them. Depth clamp turns off clipping at "
         "the near and far planes, and nothing else.",
         "Compare with p.w as it is, never divided; skip z when depthClip is false.")
{
    const uint32_t behind = OutsidePlanes(ClipPosition{0.f, 0.f, 0.5f, -1.f});
    CHECK((behind & ClipPlane::MinusX) != 0u);
    CHECK((behind & ClipPlane::PlusX) != 0u);
    CHECK(OutsidePlanes(ClipPosition{0.f, 0.f, -0.1f, 1.f}, false) == 0u);
    CHECK(OutsidePlanes(ClipPosition{0.f, 0.f, 5.f, 1.f}, false) == 0u);
    CHECK(OutsidePlanes(ClipPosition{-1.5f, 0.f, 5.f, 1.f}, false) == ClipPlane::MinusX);
}

FRG_TEST("ClampDepth clamps to the viewport's depth range, whichever way it runs",
         "Depth clamp holds a fragment's depth between minDepth and maxDepth, the smaller of the two below and the larger "
         "above: a range from 1 to 0, as reversed depth uses, clamps the same way.",
         "std::clamp(depth, std::min(minDepth, maxDepth), std::max(minDepth, maxDepth)).")
{
    const VkViewport normal{0.f, 0.f, 16.f, 16.f, 0.25f, 0.75f};
    CHECK(ClampDepth(0.1f, normal) == 0.25f);
    CHECK(ClampDepth(0.5f, normal) == 0.5f);
    CHECK(ClampDepth(0.9f, normal) == 0.75f);
    const VkViewport reversed{0.f, 0.f, 16.f, 16.f, 1.f, 0.f};
    CHECK(ClampDepth(-0.2f, reversed) == 0.f);
    CHECK(ClampDepth(1.3f, reversed) == 1.f);
    CHECK(ClampDepth(0.3f, reversed) == 0.3f);
}

// ------------------------------------------------------------------ the viewport transform

FRG_TEST("ToFramebuffer divides by w, then maps -1 to 1 onto the viewport's pixels and depth range",
         "x_f = (width / 2) x_d + x + width / 2, y_f likewise, z_f = minDepth + (maxDepth - minDepth) z_d, with x_d = x / w "
         "and so on.",
         "Divide by w first; the viewport's x and y are its top-left corner, not its centre.")
{
    const FramebufferPosition centre = ToFramebuffer(ClipPosition{0.f, 0.f, 0.5f, 1.f}, kFull);
    CHECK((Close(centre.x, 8.f) && Close(centre.y, 8.f) && Close(centre.z, 0.5f)));
    const FramebufferPosition corner = ToFramebuffer(ClipPosition{-2.f, -2.f, 0.f, 2.f}, kFull);
    CHECK((Close(corner.x, 0.f) && Close(corner.y, 0.f) && Close(corner.z, 0.f)));
    const VkViewport offset{100.f, 50.f, 200.f, 100.f, 0.25f, 0.75f};
    const FramebufferPosition p = ToFramebuffer(ClipPosition{1.f, 1.f, 1.f, 1.f}, offset);
    CHECK((Close(p.x, 300.f) && Close(p.y, 150.f) && Close(p.z, 0.75f)));
    const VkViewport reversed{0.f, 0.f, 16.f, 16.f, 1.f, 0.f};
    CHECK(Close(ToFramebuffer(ClipPosition{0.f, 0.f, 0.25f, 1.f}, reversed).z, 0.75f));
    CHECK(Close(ToFramebuffer(ClipPosition{0.f, 0.f, 1.f, 2.f}, kFull).z, 0.5f));      // z is divided by w too
}

FRG_TEST("FlippedViewport starts at the bottom edge and has a negative height",
         "With y = height and height negative, y_d = -1 lands at the bottom edge (y = 16) and 1 at the top (y = 0): clip coordinates with "
         "y up, as OpenGL's are, come out the right way up.",
         "VkViewport{0, height, width, -height, minDepth, maxDepth}.")
{
    const VkViewport f = FlippedViewport(16.f, 16.f);
    CHECK((f.x == 0.f && f.y == 16.f && f.width == 16.f && f.height == -16.f && f.minDepth == 0.f && f.maxDepth == 1.f));
    CHECK(Close(ToFramebuffer(ClipPosition{0.f, -1.f, 0.5f, 1.f}, f).y, 16.f));
    CHECK(Close(ToFramebuffer(ClipPosition{0.f, 1.f, 0.5f, 1.f}, f).y, 0.f));
    const VkViewport g = FlippedViewport(800.f, 600.f, 0.1f, 0.9f);
    CHECK((g.y == 600.f && g.height == -600.f && g.minDepth == 0.1f && g.maxDepth == 0.9f));
}

FRG_TEST("A flipped viewport draws the picture upside down",
         "The same triangle, y from -1 to 0, fills the top half with the usual viewport and the bottom half with "
         "FlippedViewport, each pixel row mirrored.",
         "Every pixel of one picture must equal the pixel at the mirrored row of the other.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas();
        auto pipeline = White(kPos4).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        const auto top = Vertices({{-1, -1, 0.5f, 1, 0}, {1, -1, 0.5f, 1, 0}, {-1, 0, 0.5f, 1, 0}});
        const auto usual = DrawData(*canvas, *pipeline, top);
        const VkViewport flipped = FlippedViewport(float(FRG::Test::kSide), float(FRG::Test::kSide));
        const auto mirrored = DrawData(*canvas, *pipeline, top, &flipped);
        CHECK(Lit(usual, 2, 2));
        CHECK(!Lit(usual, 2, 13));
        int wrong = 0;
        for (uint32_t y = 0; y < FRG::Test::kSide; ++y)
            for (uint32_t x = 0; x < FRG::Test::kSide; ++x)
                if (Lit(usual, x, y) != Lit(mirrored, x, FRG::Test::kSide - 1u - y)) ++wrong;
        CHECK_MESSAGE(wrong == 0, wrong << " pixels are not the mirror image");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("The depth stored is the viewport transform's, cut or clamped as the view volume says",
         "A ramp of depth from -0.5 to 1.5 across the canvas, under three depth ranges, with depth clamp off and on: each "
         "pixel holds ToFramebuffer's depth where the ramp is inside 0 to 1, nothing outside it with clamp off, and "
         "ClampDepth's value outside it with clamp on.",
         "A pixel drawn where OutsidePlanes says Near or Far means clipping was off; a depth off ClampDepth's means the "
         "range was not clamped as the specification says.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas(true, AllThree);
        for (const bool clamp : {false, true})
        {
            auto pipeline = White(kPos4, canvas->depthFormat).SetDepthClamp(clamp).Build(canvas->gpu.device);
            REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
            for (const VkViewport vp : {kFull, VkViewport{0.f, 0.f, 16.f, 16.f, 0.25f, 0.75f}, VkViewport{0.f, 0.f, 16.f, 16.f, 1.f, 0.f}})
            {
                const auto px = DrawData(*canvas, *pipeline, kRamp, &vp, 0.5f);   // depth cleared to 0.5
                const auto depth = FRG::Test::ReadDepth(*canvas);
                int wrong = 0;
                for (uint32_t x = 0; x < FRG::Test::kSide; ++x)
                {
                    const ClipPosition p{NdcAt(x), 0.f, 0.5f + NdcAt(x), 1.f};
                    const bool cut = OutsidePlanes(p, !clamp) != 0u;
                    const float want = cut ? 0.5f : ClampDepth(ToFramebuffer(p, vp).z, vp);
                    const float got = depth[8u * FRG::Test::kSide + x];
                    if (Lit(px, x, 8) == cut || std::fabs(got - want) > 1e-4f)
                    {
                        if (wrong++ == 0)
                            MESSAGE("clamp " << clamp << ", depth range " << vp.minDepth << " to " << vp.maxDepth << ": pixel " << x
                                             << " holds " << got << ", expected " << want << (cut ? " (cut away)" : ""));
                    }
                }
                CHECK(wrong == 0);
            }
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ clipping a polygon

FRG_TEST("ClipPolygon keeps what is inside, and cuts what crosses a plane, with new vertices on the plane",
         "A triangle inside comes back as it is; one outside comes back empty; one that crosses the near plane comes back "
         "with new vertices on the plane, z = 0 there, and the part beyond it gone. A vertex exactly on a plane is kept "
         "once: an edge that only touches the plane does not cross it.",
         "One plane at a time: keep a vertex inside it, and where an edge crosses it add the point t = d(a) / (d(a) - d(b)). "
         "Crossing is strict on both sides: (da > 0 && db < 0) || (da < 0 && db > 0).")
{
    const std::vector<ClipPosition> inside{{-0.5f, -0.5f, 0.5f, 1.f}, {0.5f, -0.5f, 0.5f, 1.f}, {0.f, 0.5f, 0.5f, 1.f}};
    const auto same = ClipPolygon(inside);
    REQUIRE(same.size() == 3u);
    for (size_t i = 0; i < 3u; ++i) CHECK((Close(same[i].x, inside[i].x) && Close(same[i].y, inside[i].y) && Close(same[i].z, inside[i].z)));
    const std::vector<ClipPosition> beyond{{2.f, 2.f, 0.5f, 1.f}, {3.f, 2.f, 0.5f, 1.f}, {2.f, 3.f, 0.5f, 1.f}};
    CHECK(ClipPolygon(beyond).empty());
    const std::vector<ClipPosition> crossing{{-0.8f, -0.8f, 0.5f, 1.f}, {0.8f, -0.8f, 0.5f, 1.f}, {0.f, 0.8f, -0.6f, 1.f}};
    const auto cut = ClipPolygon(crossing);
    REQUIRE(cut.size() == 4u);
    int onPlane = 0;
    for (const ClipPosition& p : cut)
    {
        CHECK(InsideWithin(p));
        if (Close(p.z, 0.f)) ++onPlane;
    }
    CHECK(onPlane == 2);
    CHECK(ClipPolygon(crossing, false).size() == 3u);                      // depth clamp: the near plane does not cut
    // (1, 0) is on the plane x = w and (2, 0.5) beyond it: (1, 0) once, then (1, 0.5) where the next edge crosses back.
    const std::vector<ClipPosition> touching{{0.f, 0.f, 0.5f, 1.f}, {1.f, 0.f, 0.5f, 1.f}, {2.f, 0.5f, 0.5f, 1.f}, {0.f, 0.5f, 0.5f, 1.f}};
    const auto kept = ClipPolygon(touching);
    const std::array<std::array<float, 2>, 4> expected{{{0.f, 0.f}, {1.f, 0.f}, {1.f, 0.5f}, {0.f, 0.5f}}};
    REQUIRE_MESSAGE(kept.size() == 4u, "the vertex on the plane came back " << (kept.size() == 5u ? "twice" : "a wrong number of times")
                                       << ": " << kept.size() << " vertices, not 4");
    for (size_t i = 0; i < 4u; ++i) CHECK((Close(kept[i].x, expected[i][0]) && Close(kept[i].y, expected[i][1])));
}

FRG_TEST("A new vertex lies on the plane and on the edge it cut",
         "Clipping happens in clip coordinates, where an edge is a straight line in x, y, z and w together: the new vertex "
         "is a mix of the edge's two ends, t of the way along, and its distance from the plane is 0.",
         "The new vertex is a + t (b - a) in all four coordinates, w too.")
{
    const ClipPosition a{0.f, 0.f, 0.5f, 1.f}, b{3.f, 0.f, 0.5f, 1.f};     // crosses x = w at x = 1: t = 1/3
    const auto cut = ClipPolygon(std::vector<ClipPosition>{a, b, ClipPosition{0.f, 0.5f, 0.5f, 1.f}});
    bool found = false;
    for (const ClipPosition& p : cut)
        if (Close(p.x, 1.f) && Close(p.y, 0.f)) found = Close(p.w - p.x, 0.f) && Close(p.z, 0.5f) && Close(p.w, 1.f);
    CHECK_MESSAGE(found, "no new vertex at (1, 0, 0.5, 1), a third of the way from (0, 0) to (3, 0)");
    // An edge whose w changes along it: the new vertex has the w of its place on the edge, not 1.
    const ClipPosition c{0.f, 0.f, 0.5f, 1.f}, d{4.f, 0.f, 0.5f, 3.f};    // x - w goes from -1 to 1: t = 1/2
    const auto cut2 = ClipPolygon(std::vector<ClipPosition>{c, d, ClipPosition{0.f, 0.5f, 0.5f, 1.f}});
    bool found2 = false;
    for (const ClipPosition& p : cut2)
        if (Close(p.x, 2.f) && Close(p.w, 2.f)) found2 = true;
    CHECK_MESSAGE(found2, "no new vertex at (2, 0, 0.5, 2), half way from (0, 0, 0.5, 1) to (4, 0, 0.5, 3)");
    // The plane y = -w: from (0, 0) to (0, -3), w + y goes from 1 to -2, so the cut is a third of the way, at y = -1.
    const auto cut3 = ClipPolygon(std::vector<ClipPosition>{ClipPosition{0.f, 0.f, 0.5f, 1.f}, ClipPosition{0.f, -3.f, 0.5f, 1.f}, ClipPosition{0.5f, 0.f, 0.5f, 1.f}});
    bool found3 = false;
    for (const ClipPosition& p : cut3)
        if (Close(p.x, 0.f) && Close(p.y, -1.f) && Close(p.w, 1.f)) found3 = true;
    CHECK_MESSAGE(found3, "no new vertex at (0, -1, 0.5, 1), where the edge from (0, 0) to (0, -3) crosses y = -w");
    // The far plane z = w, with w = 2: w - z goes from 1.5 to -1, so the cut is 0.6 of the way, at z = 2 = w.
    const auto cut4 = ClipPolygon(std::vector<ClipPosition>{ClipPosition{0.f, 0.f, 0.5f, 2.f}, ClipPosition{0.5f, 0.f, 3.f, 2.f}, ClipPosition{0.f, 0.5f, 0.5f, 2.f}});
    bool found4 = false;
    for (const ClipPosition& p : cut4)
        if (Close(p.x, 0.3f) && Close(p.z, 2.f) && Close(p.w, 2.f)) found4 = true;
    CHECK_MESSAGE(found4, "no new vertex at (0.3, 0, 2, 2), where the edge from z = 0.5 to z = 3 crosses the far plane z = w = 2");
}

FRG_TEST("A triangle with a vertex behind the eye is clipped to the part in front",
         "Divided by w first, a vertex with w < 0 lands on the wrong side of the screen. Clipped first, every vertex left "
         "here has w > 0 and lies in the view volume, to within a float's rounding on the planes it was cut at.",
         "Clip against -w <= x before dividing: with w < 0 the vertex is outside, and each edge to it is cut where w is "
         "still positive.")
{
    const std::vector<ClipPosition> behind{{-0.5f, -0.5f, 0.5f, 1.f}, {0.5f, -0.5f, 0.5f, 1.f}, {0.f, 2.f, -0.5f, -1.f}};
    const auto cut = ClipPolygon(behind);
    REQUIRE(cut.size() >= 3u);
    for (const ClipPosition& p : cut)
    {
        CHECK(p.w > 0.f);
        CHECK(InsideWithin(p));
    }
}

FRG_TEST("The GPU covers the pixels ClipPolygon's polygon covers",
         "Four triangles that cross the view volume's planes, one with a vertex behind the eye: each clipped by "
         "ClipPolygon and taken through ToFramebuffer, the pixel centres inside the polygon must be exactly the ones "
         "the GPU lights. Centres within 0.01 of an edge are skipped: those are the GPU's own rule (Lesson 25).",
         "A difference far from every edge is a mistake in ClipPolygon or ToFramebuffer: check the planes' distances "
         "and the divide by w.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas();
        auto pipeline = White(kPos4).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        const std::vector<std::vector<ClipPosition>> triangles{
            {{-0.5f, -0.5f, 0.5f, 1.f}, {0.5f, -0.5f, 0.5f, 1.f}, {0.f, 2.f, -0.5f, -1.f}},     // a vertex behind the eye
            {{-0.8f, -0.8f, 0.5f, 1.f}, {0.8f, -0.8f, 0.5f, 1.f}, {0.f, 0.8f, -0.6f, 1.f}},     // crosses the near plane
            {{-0.9f, -0.9f, 1.4f, 1.f}, {0.9f, -0.5f, 0.2f, 1.f}, {-0.2f, 0.9f, 0.5f, 1.f}},    // crosses the far plane
            {{-3.f, -0.5f, 0.5f, 1.f}, {3.f, -0.6f, 0.5f, 1.f}, {0.2f, 3.f, 0.5f, 2.f}},         // past the sides
        };
        for (size_t t = 0; t < triangles.size(); ++t)
        {
            std::vector<float> data;
            for (const ClipPosition& v : triangles[t]) data.insert(data.end(), {v.x, v.y, v.z, v.w, 0.f});
            const auto px = DrawData(*canvas, *pipeline, data);
            std::vector<FramebufferPosition> polygon;
            for (const ClipPosition& v : ClipPolygon(triangles[t])) polygon.push_back(ToFramebuffer(v, kFull));
            int wrong = 0, lit = 0;
            for (uint32_t y = 0; y < FRG::Test::kSide; ++y)
                for (uint32_t x = 0; x < FRG::Test::kSide; ++x)
                {
                    float margin = 0.f;
                    const bool inside = InsideConvex(polygon, float(x) + 0.5f, float(y) + 0.5f, margin);
                    lit += Lit(px, x, y) ? 1 : 0;
                    if (margin >= 0.01f && inside != Lit(px, x, y)) ++wrong;
                }
            CHECK_MESSAGE(wrong == 0, "triangle " << t << ": " << wrong << " pixels differ from the clipped polygon");
            CHECK_MESSAGE(lit > 0, "triangle " << t << " drew nothing");
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ a viewport's own rules

FRG_TEST("ViewportProblems names each rule a viewport breaks",
         "A viewport outside the device's limits is invalid Vulkan, and what a GPU draws with one is not defined; "
         "the rules are VkViewport's valid usage, against maxViewportDimensions and viewportBoundsRange.",
         "One message per rule, with its VUID: width above 0 and within the maximum, |height| within it, x, y, x + width "
         "and y + height within the bounds, minDepth and maxDepth within 0 to 1.")
{
    VkPhysicalDeviceLimits limits{};
    limits.maxViewportDimensions[0] = 4096u;
    limits.maxViewportDimensions[1] = 4096u;
    limits.viewportBoundsRange[0] = -8192.f;
    limits.viewportBoundsRange[1] = 8191.f;
    CHECK(ViewportProblems(VkViewport{0.f, 0.f, 1920.f, 1080.f, 0.f, 1.f}, limits).empty());
    CHECK(Has(ViewportProblems(VkViewport{0.f, 0.f, 0.f, 1080.f, 0.f, 1.f}, limits), "01770"));
    CHECK(Has(ViewportProblems(VkViewport{0.f, 0.f, std::nanf(""), 1080.f, 0.f, 1.f}, limits), "01770"));  // not a number
    CHECK(Has(ViewportProblems(VkViewport{0.f, 0.f, 5000.f, 1080.f, 0.f, 1.f}, limits), "01771"));
    CHECK(Has(ViewportProblems(VkViewport{0.f, 0.f, 100.f, -5000.f, 0.f, 1.f}, limits), "01773"));
    CHECK(Has(ViewportProblems(VkViewport{-9000.f, 0.f, 100.f, 100.f, 0.f, 1.f}, limits), "01774"));
    CHECK(Has(ViewportProblems(VkViewport{8100.f, 0.f, 100.f, 100.f, 0.f, 1.f}, limits), "01232"));
    CHECK(Has(ViewportProblems(VkViewport{0.f, -9000.f, 100.f, 100.f, 0.f, 1.f}, limits), "01775"));
    CHECK(Has(ViewportProblems(VkViewport{0.f, 9000.f, 100.f, -100.f, 0.f, 1.f}, limits), "01776"));
    CHECK(Has(ViewportProblems(VkViewport{0.f, -5000.f, 100.f, -4000.f, 0.f, 1.f}, limits), "01777"));
    CHECK(Has(ViewportProblems(VkViewport{0.f, 8100.f, 100.f, 100.f, 0.f, 1.f}, limits), "01233"));
    CHECK(Has(ViewportProblems(VkViewport{0.f, 0.f, 100.f, 100.f, -0.5f, 1.f}, limits), "01234"));
    CHECK(Has(ViewportProblems(VkViewport{0.f, 0.f, 100.f, 100.f, 1.5f, 1.f}, limits), "01234"));
    CHECK(Has(ViewportProblems(VkViewport{0.f, 0.f, 100.f, 100.f, 0.f, 1.5f}, limits), "01235"));
    CHECK(Has(ViewportProblems(VkViewport{0.f, 0.f, 100.f, 100.f, 0.f, -0.5f}, limits), "01235"));
    CHECK(ViewportProblems(VkViewport{0.f, 0.f, 100.f, 100.f, 1.f, 0.f}, limits).empty());          // a reversed range is allowed
    CHECK(ViewportProblems(VkViewport{0.f, 1080.f, 1920.f, -1080.f, 0.f, 1.f}, limits).empty());    // FlippedViewport(1920, 1080):
                                                                                                     // a negative height is allowed
}

FRG_TEST("A flipped viewport and the course's GPU's own limits are valid",
         "A negative height is allowed since Vulkan 1.1 (VK_KHR_maintenance1), which the engine requires: FlippedViewport "
         "must pass the rules, on the GPU's real limits.",
         "Do not refuse a negative height: Vulkan 1.1 allows it; only its size is limited.")
{
    FRG_REQUIRE_GPU();
    auto canvas = FRG::Test::MakeCanvas();
    const VkPhysicalDeviceLimits& limits = canvas->gpu.device.Properties().limits;
    CHECK(ViewportProblems(FlippedViewport(1920.f, 1080.f), limits).empty());
    CHECK(ViewportProblems(kFull, limits).empty());
    const float tooWide = float(limits.maxViewportDimensions[0]) + 1.f;
    CHECK(Has(ViewportProblems(VkViewport{0.f, 0.f, tooWide, 16.f, 0.f, 1.f}, limits), "01771"));
}
} // TEST_SUITE
