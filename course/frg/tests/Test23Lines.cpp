/**
 * @file    Test23Lines.cpp
 * @brief   Lesson 23: points, lines and polygon modes. Vulkan 1.0's three features for them reach the device; a pipeline
 *          that needs one the device lacks is refused before Vulkan sees it; and the rules of the specification's
 *          Rasterization chapter (a point's square and its sprite coordinate, the diamond-exit rule for Bresenham lines
 *          and how far a GPU may stray from it, a Bresenham line's width, line stipple) are checked by themselves, then
 *          against what the GPU draws. The tests are in the order the lesson writes the code.
 */
#include "TestSupport.hpp"
#include "GpuCanvas.hpp"
#include "Test23Spirv.hpp"
#include <Devices/Device.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Rasterizer/LinesAndPoints.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <ostream>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Resources;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;
using namespace FRG::Rasterizer;


namespace FRG::Rasterizer
{
// A failed check prints a pixel as (x, y), and a line as its pixels.
inline std::ostream& operator<<(std::ostream& out, const Pixel& p) { return out << "(" << p.x << ", " << p.y << ")"; }
} // namespace FRG::Rasterizer

namespace
{
bool Has(const std::vector<std::string>& messages, const char* text)
{
    return std::any_of(messages.begin(), messages.end(), [&](const std::string& m) { return m.find(text) != std::string::npos; });
}

// Pixel coordinates of the 16 by 16 canvas to normalised device coordinates: pixel x runs from -1 + x / 8.
float Ndc(float pixel) { return pixel / 8.0f - 1.0f; }

// A pipeline that draws white, from a vec2 position and a float point size (12 bytes a vertex), both faces drawn.
GraphicsPipelineBuilder White(VkPrimitiveTopology topology, std::span<const uint32_t> fragment = test23::k_white_frag)
{
    GraphicsPipelineBuilder b;
    b.AddShader(std::span<const uint32_t>(test23::k_sized_vert), ShaderStage::Vertex)
     .AddShader(fragment, ShaderStage::Fragment)
     .AddVertexBinding(0u, 12u)
     .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32_SFLOAT, 0u)
     .AddVertexAttribute(1u, 0u, VK_FORMAT_R32_SFLOAT, 8u)
     .SetTopology(topology).SetCullMode(CullMode::None)
     .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);
    return b;
}

// Vertices at pixel positions, each with a point size.
std::vector<float> At(const std::vector<std::array<float, 3>>& xySize)
{
    std::vector<float> data;
    for (const auto& v : xySize) data.insert(data.end(), {Ndc(v[0]), Ndc(v[1]), v[2]});
    return data;
}

std::vector<uint32_t> DrawVertices(FRG::Test::Canvas& c, const Pipeline& p, const std::vector<float>& data)
{
    const Buffer vertices = FRG::Test::VertexBuffer(c, data);
    return FRG::Test::Draw(c, p, [&](VkCommandBuffer cb) {
        const VkBuffer vb = vertices.Handle(); const VkDeviceSize zero = 0u;
        vkCmdBindVertexBuffers(cb, 0u, 1u, &vb, &zero);
        vkCmdDraw(cb, uint32_t(data.size() / 3u), 1u, 0u, 0u);
    });
}

bool Lit(const std::vector<uint32_t>& px, int32_t x, int32_t y) { return (FRG::Test::At(px, uint32_t(x), uint32_t(y)) & 0xFFFFFFu) != 0u; }

std::vector<Pixel> LitPixels(const std::vector<uint32_t>& px)
{
    std::vector<Pixel> lit;
    for (int32_t y = 0; y < int32_t(FRG::Test::kSide); ++y)
        for (int32_t x = 0; x < int32_t(FRG::Test::kSide); ++x)
            if (Lit(px, x, y)) lit.push_back(Pixel{x, y});
    return lit;
}

auto AllThree = [](DeviceBuilder& b) { b.SetFillModeNonSolid(true).SetWideLines(true).SetLargePoints(true); };

// What the GPU offers of VK_EXT_line_rasterization: nothing if it lacks the extension.
VkPhysicalDeviceLineRasterizationFeaturesEXT LineRasterizationOffered()
{
    VkPhysicalDeviceLineRasterizationFeaturesEXT offered{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LINE_RASTERIZATION_FEATURES_EXT};
    const FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
    const VkPhysicalDevice physical = gpu.device.PhysicalHandle();
    uint32_t n = 0;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &n, nullptr);
    std::vector<VkExtensionProperties> all(n);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &n, all.data());
    const bool has = std::any_of(all.begin(), all.end(), [](const VkExtensionProperties& e) {
        return std::string(e.extensionName) == VK_EXT_LINE_RASTERIZATION_EXTENSION_NAME; });
    if (!has) return offered;
    VkPhysicalDeviceFeatures2 f{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    f.pNext = &offered;
    vkGetPhysicalDeviceFeatures2(physical, &f);
    return offered;
}

// A canvas whose device has the three features and VK_EXT_line_rasterization's Bresenham lines, stippled too.
// The structure must outlive device creation: it is static.
std::unique_ptr<FRG::Test::Canvas> BresenhamCanvas()
{
    static VkPhysicalDeviceLineRasterizationFeaturesEXT want{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LINE_RASTERIZATION_FEATURES_EXT};
    want.pNext = nullptr;
    want.bresenhamLines = VK_TRUE;
    want.stippledBresenhamLines = VK_TRUE;
    return FRG::Test::MakeCanvas(false, [](DeviceBuilder& b) {
        AllThree(b);
        b.AddRequiredExtension(VK_EXT_LINE_RASTERIZATION_EXTENSION_NAME).AddExtensionStruct(&want);
    });
}

// A line-list pipeline drawn in Bresenham mode, stippled when @p pattern is not 0xFFFF. The line state structure is chained
// onto the rasterisation state, which it extends; it is static so it outlives Build.
GraphicsPipelineBuilder BresenhamLines(float width = 1.0f, uint16_t pattern = 0xFFFFu, uint32_t factor = 1u)
{
    static VkPipelineRasterizationLineStateCreateInfoEXT line{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_LINE_STATE_CREATE_INFO_EXT};
    line.lineRasterizationMode = VK_LINE_RASTERIZATION_MODE_BRESENHAM_EXT;
    line.stippledLineEnable = pattern != 0xFFFFu ? VK_TRUE : VK_FALSE;
    line.lineStipplePattern = pattern;
    line.lineStippleFactor = factor;
    GraphicsPipelineBuilder b = White(VK_PRIMITIVE_TOPOLOGY_LINE_LIST);
    b.SetLineWidth(width);
    VkPipelineRasterizationStateCreateInfo state = b.Desc().rasterization;
    state.pNext = &line;
    b.SetRasterizationState(state);
    return b;
}

// A line between two pixel centres.
std::vector<float> Segment(Pixel from, Pixel to)
{
    return At({{float(from.x) + 0.5f, float(from.y) + 0.5f, 1.0f}, {float(to.x) + 0.5f, float(to.y) + 0.5f, 1.0f}});
}

// The diamond-exit rule as the specification words it, by brute force: every pixel whose diamond |x - xf| + |y - yf| < 1/2
// the segment, its ends moved by (-e, -e*e), passes through, unless the moved end point lies inside it.
std::vector<Pixel> DiamondExit(Pixel from, Pixel to)
{
    const double e = 1e-5;
    const double ax = from.x + 0.5 - e, ay = from.y + 0.5 - e * e, bx = to.x + 0.5 - e, by = to.y + 0.5 - e * e;
    const auto l1 = [](double x, double y, double fx, double fy) { return std::fabs(x - fx) + std::fabs(y - fy); };
    std::vector<Pixel> out;
    for (int32_t y = -1; y <= 17; ++y)
        for (int32_t x = -1; x <= 17; ++x)
        {
            const double fx = x + 0.5, fy = y + 0.5;
            // The L1 distance along the segment is convex and piecewise linear: its least value is at an end, or where
            // the segment crosses the pixel's row or column through its centre.
            std::vector<double> ts{0.0, 1.0};
            if (bx != ax) ts.push_back((fx - ax) / (bx - ax));
            if (by != ay) ts.push_back((fy - ay) / (by - ay));
            double least = 1e9;
            for (const double t : ts)
                if (t >= 0.0 && t <= 1.0) least = std::min(least, l1(ax + t * (bx - ax), ay + t * (by - ay), fx, fy));
            if (least < 0.5 && !(l1(bx, by, fx, fy) < 0.5)) out.push_back(Pixel{x, y});
        }
    return out;
}

std::vector<Pixel> Sorted(std::vector<Pixel> v)
{
    std::sort(v.begin(), v.end(), [](const Pixel& a, const Pixel& b) { return a.y != b.y ? a.y < b.y : a.x < b.x; });
    return v;
}
} // namespace

TEST_SUITE("L23")
{
// ------------------------------------------------------------------ the three features, on the device

FRG_TEST("The device builder records Vulkan 1.0's three features for lines and points",
         "fillModeNonSolid, wideLines and largePoints are off unless asked for: a feature costs nothing to leave off, "
         "and enabling one you do not use can cost performance.",
         "Each setter writes its field of desc_.features and returns *this.")
{
    const DeviceFeatures off = DeviceBuilder().Desc().features;
    CHECK_FALSE(off.fillModeNonSolid);
    CHECK_FALSE(off.wideLines);
    CHECK_FALSE(off.largePoints);
    const DeviceFeatures on = DeviceBuilder().SetFillModeNonSolid(true).SetWideLines(true).SetLargePoints(true).Desc().features;
    CHECK(on.fillModeNonSolid);
    CHECK(on.wideLines);
    CHECK(on.largePoints);
    CHECK_FALSE(DeviceBuilder().SetWideLines(true).SetWideLines(false).Desc().features.wideLines);
}

FRG_TEST("A device with fillModeNonSolid draws a triangle's edges, with no validation error",
         "Polygon mode LINE needs fillModeNonSolid enabled on the device. A GPU may draw the edges without it, but "
         "the validation layer reports VUID-VkPipelineRasterizationStateCreateInfo-polygonMode-01507: the feature "
         "must really reach vkCreateDevice.",
         "Device::Create: a VkPhysicalDeviceFeatures2 in the engine's chain, with fillModeNonSolid set from desc.features.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas(false, AllThree);
        CHECK(canvas->gpu.device.EnabledFeatures().fillModeNonSolid);
        auto pipeline = White(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).SetPolygonMode(PolygonMode::Line).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        const auto px = DrawVertices(*canvas, *pipeline, At({{2.5f, 2.5f, 1.f}, {13.5f, 2.5f, 1.f}, {2.5f, 13.5f, 1.f}}));
        CHECK_MESSAGE(Lit(px, 7, 2), "the top edge is not drawn");
        CHECK_MESSAGE(Lit(px, 2, 7), "the left edge is not drawn");
        CHECK_MESSAGE(!Lit(px, 5, 5), "the inside is filled: the polygon mode did not reach the pipeline");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Polygon mode POINT draws a triangle's corners only",
         "A triangle is assembled, clipped and culled as usual, and only then drawn as its three vertices.",
         "SetPolygonMode(PolygonMode::Point), on a device with fillModeNonSolid.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas(false, AllThree);
        auto pipeline = White(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).SetPolygonMode(PolygonMode::Point).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        const auto px = DrawVertices(*canvas, *pipeline, At({{2.5f, 2.5f, 1.f}, {13.5f, 2.5f, 1.f}, {2.5f, 13.5f, 1.f}}));
        CHECK(Sorted(LitPixels(px)) == Sorted({Pixel{2, 2}, Pixel{13, 2}, Pixel{2, 13}}));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A VkPhysicalDeviceFeatures2 of yours is merged with the engine's, not chained twice",
         "Vulkan allows one VkPhysicalDeviceFeatures2 in the chain (VUID-VkDeviceCreateInfo-sType-unique). With yours "
         "and the engine's both chained, the device is invalid; merged, both requests are kept. Yours alone, with no "
         "setter asking for anything, must still reach the device.",
         "A case for VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 in Create's switch: Merge it into the engine's, as Lesson "
         "10 merges the 1.1, 1.2 and 1.3 structures; and EnabledFeatures reports what was merged. The engine's structure "
         "is chained when a setter asked for a feature or when one of yours was merged into it: a validation error for "
         "polygon mode LINE means yours was merged and then never chained.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        static VkPhysicalDeviceFeatures2 yours{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        yours.pNext = nullptr;
        yours.features.wideLines = VK_TRUE;
        auto canvas = FRG::Test::MakeCanvas(false, [](DeviceBuilder& b) { b.SetFillModeNonSolid(true).AddExtensionStruct(&yours); });
        CHECK(canvas->gpu.device.EnabledFeatures().fillModeNonSolid);
        CHECK_MESSAGE(canvas->gpu.device.EnabledFeatures().wideLines, "wideLines, asked for in your structure, is not reported as enabled");
        auto pipeline = White(VK_PRIMITIVE_TOPOLOGY_LINE_LIST).SetLineWidth(3.0f).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
    }
    {
        static VkPhysicalDeviceFeatures2 alone{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};   // the only request: no setter
        alone.pNext = nullptr;
        alone.features.fillModeNonSolid = VK_TRUE;
        auto canvas = FRG::Test::MakeCanvas(false, [](DeviceBuilder& b) { b.AddExtensionStruct(&alone); });
        CHECK(canvas->gpu.device.EnabledFeatures().fillModeNonSolid);
        auto pipeline = White(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).SetPolygonMode(PolygonMode::Line).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A feature structure of yours with more structures on its pNext is refused, not half used",
         "The engine merges your VkPhysicalDeviceFeatures2 into its own, so whatever hangs off its pNext would never reach "
         "the device, with no error: a feature you asked for, silently off.",
         "Before the switch: a merged type (VkPhysicalDeviceFeatures2, or Vulkan 1.1, 1.2 or 1.3 features) whose pNext is "
         "not null is InvalidArgument, saying to give each structure to AddExtensionStruct.")
{
    FRG_REQUIRE_GPU();
    static VkPhysicalDeviceLineRasterizationFeaturesEXT more{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LINE_RASTERIZATION_FEATURES_EXT};
    static VkPhysicalDeviceFeatures2 yours{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    more.pNext = nullptr;
    yours.pNext = &more;                                  // the usual way to write a features chain, by hand
    auto instance = InstanceBuilder().SetApplicationName("frg GPU test").Build();
    REQUIRE(instance);
    const auto device = DeviceBuilder().SetPresentRequired(false).AddExtensionStruct(&yours).Build(*instance);
    REQUIRE_MESSAGE(!device, "the device was created: the structure on your VkPhysicalDeviceFeatures2's pNext was dropped");
    const bool refused = device.GetError().Code() == ErrorCode::InvalidArgument &&
                         device.GetError().Detail().find("AddExtensionStruct") != std::string::npos;
    CHECK_MESSAGE(refused, "the error is " << NameOf(device.GetError().Code()) << ": " << device.GetError().Detail());
    // Lesson 10's three merged structures have the same rule.
    static VkPhysicalDeviceVulkan12Features twelve{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
    twelve.pNext = &more;
    const auto second = DeviceBuilder().SetPresentRequired(false).AddExtensionStruct(&twelve).Build(*instance);
    REQUIRE_MESSAGE(!second, "the device was created: the structure on your Vulkan 1.2 features' pNext was dropped");
    CHECK_MESSAGE(second.GetError().Code() == ErrorCode::InvalidArgument, "the error is " << second.GetError().Detail());
}

FRG_TEST("A Vulkan 1.0 feature the GPU lacks is refused by name, also through your own structure",
         "vkCreateDevice refuses a feature the GPU lacks with VK_ERROR_FEATURE_NOT_PRESENT, which does not say which. The "
         "engine names it first.",
         "Merge adds 'feature K of Vulkan 1.0 (0 is robustBufferAccess)' for each field asked for that the GPU lacks.")
{
    FRG_REQUIRE_GPU();
    VkPhysicalDeviceFeatures offered{};
    vkGetPhysicalDeviceFeatures(FRG::Test::MakeGpu().device.PhysicalHandle(), &offered);
    FRG_REQUIRE_GPU_SUPPORT(!offered.inheritedQueries, "this GPU has inheritedQueries, the feature the test needs it to lack");
    static VkPhysicalDeviceFeatures2 yours{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    yours.pNext = nullptr;
    yours.features.inheritedQueries = VK_TRUE;            // the last of Vulkan 1.0's 55 features: number 54
    auto instance = InstanceBuilder().SetApplicationName("frg GPU test").Build();
    REQUIRE(instance);
    const auto device = DeviceBuilder().SetPresentRequired(false).AddExtensionStruct(&yours).Build(*instance);
    REQUIRE_MESSAGE(!device, "the device was created: inheritedQueries was not asked for, or not checked");
    const bool byName = device.GetError().Code() == ErrorCode::FeatureUnsupported &&
                        device.GetError().Detail().find("feature 54 of Vulkan 1.0") != std::string::npos;
    CHECK_MESSAGE(byName, "the error is " << NameOf(device.GetError().Code()) << ": " << device.GetError().Detail());
}

// ------------------------------------------------------------------ what a pipeline needs of the device

FRG_TEST("MissingDeviceFeatures names each feature a description needs and the device lacks",
         "A polygon mode other than FILL needs fillModeNonSolid; a line width other than 1 needs wideLines, unless the "
         "width is dynamic state. Without them Vulkan's rule is broken, and only a validation layer says so.",
         "One message per feature, naming the setting and the DeviceBuilder setter; nothing when the device has it.")
{
    DeviceFeatures none;
    DeviceFeatures all;
    all.fillModeNonSolid = all.wideLines = all.largePoints = true;
    CHECK(MissingDeviceFeatures(GraphicsPipelineBuilder().Desc(), none).empty());
    const auto line = MissingDeviceFeatures(GraphicsPipelineBuilder().SetPolygonMode(PolygonMode::Line).Desc(), none);
    CHECK(Has(line, "polygon mode LINE"));
    CHECK(Has(line, "fillModeNonSolid"));
    CHECK(Has(line, "SetFillModeNonSolid"));
    CHECK(Has(MissingDeviceFeatures(GraphicsPipelineBuilder().SetPolygonMode(PolygonMode::Point).Desc(), none), "polygon mode POINT"));
    const auto wide = MissingDeviceFeatures(GraphicsPipelineBuilder().SetLineWidth(3.0f).Desc(), none);
    CHECK(Has(wide, "a line width of 3 needs"));
    CHECK(Has(wide, "SetWideLines"));
    CHECK(Has(MissingDeviceFeatures(GraphicsPipelineBuilder().SetLineWidth(2.5f).Desc(), none), "a line width of 2.5 needs"));
    CHECK(MissingDeviceFeatures(GraphicsPipelineBuilder().SetPolygonMode(PolygonMode::Line).SetLineWidth(3.0f).Desc(), none).size() == 2u);
    CHECK(MissingDeviceFeatures(GraphicsPipelineBuilder().SetPolygonMode(PolygonMode::Line).SetLineWidth(3.0f).Desc(), all).empty());
    CHECK(MissingDeviceFeatures(GraphicsPipelineBuilder().SetLineWidth(3.0f).AddDynamicState(VK_DYNAMIC_STATE_LINE_WIDTH).Desc(), none).empty());
}

FRG_TEST("Build refuses a pipeline the device cannot draw, before Vulkan sees it",
         "Polygon mode LINE on a device without fillModeNonSolid is invalid Vulkan: a GPU may draw it anyway, another may "
         "not. Refused by Build, it fails the same way on every machine, with the setter that fixes it in the message.",
         "In Build, after Validate: MissingDeviceFeatures(desc_, device.EnabledFeatures()); anything in it is "
         "FeatureUnsupported, every message in the one error.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas();
        const auto pipeline = White(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).SetPolygonMode(PolygonMode::Line).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(!pipeline, "Build made the pipeline: nothing compared it with the device's features");
        const bool named = pipeline.GetError().Code() == ErrorCode::FeatureUnsupported &&
                           pipeline.GetError().Detail().find("SetFillModeNonSolid") != std::string::npos;
        CHECK_MESSAGE(named, "the error is " << NameOf(pipeline.GetError().Code()) << ": " << pipeline.GetError().Detail());
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ points

FRG_TEST("A sample inside a point's square is covered, one outside is not, and one on its edge is the GPU's choice",
         "A point is a square of side gl_PointSize centred on the vertex. The specification does not say whether a sample "
         "exactly on its edge is covered, so a test of a GPU must not depend on it.",
         "Inside: both distances below size / 2. Outside: either above. On the edge: neither above, one equal.")
{
    CHECK(PointCovers(8.5f, 8.5f, 8.0f, 8.0f, 4.0f) == PointCoverage::Inside);
    CHECK(PointCovers(9.5f, 6.5f, 8.0f, 8.0f, 4.0f) == PointCoverage::Inside);
    CHECK(PointCovers(10.5f, 8.5f, 8.0f, 8.0f, 4.0f) == PointCoverage::Outside);
    CHECK(PointCovers(8.5f, 5.5f, 8.0f, 8.0f, 4.0f) == PointCoverage::Outside);
    CHECK(PointCovers(6.5f, 8.5f, 8.5f, 8.5f, 4.0f) == PointCoverage::OnEdge);
    CHECK(PointCovers(10.5f, 10.5f, 8.5f, 8.5f, 4.0f) == PointCoverage::OnEdge);
    CHECK(PointCovers(8.5f, 6.5f, 8.5f, 8.5f, 4.0f) == PointCoverage::OnEdge);       // on the top edge: y decides, x is inside
    CHECK(PointCovers(2.5f, 2.5f, 2.5f, 2.5f, 1.0f) == PointCoverage::Inside);
    CHECK(PointCovers(3.5f, 2.5f, 2.5f, 2.5f, 1.0f) == PointCoverage::Outside);
}

FRG_TEST("gl_PointCoord runs from 0 to 1 across a point, left to right and top to bottom",
         "A point sprite reads a texture with gl_PointCoord: s = 1/2 + (x - pointX) / size, and t the same in y.",
         "The specification's two formulas, as they are.")
{
    const auto near = [](float a, float b) { return std::fabs(a - b) < 1e-6f; };
    const PointCoordinate centre = PointCoord(8.0f, 8.0f, 8.0f, 8.0f, 4.0f);
    CHECK((near(centre.s, 0.5f) && near(centre.t, 0.5f)));
    const PointCoordinate topLeft = PointCoord(6.5f, 6.5f, 8.0f, 8.0f, 4.0f);
    CHECK((near(topLeft.s, 0.125f) && near(topLeft.t, 0.125f)));
    const PointCoordinate topRight = PointCoord(9.5f, 6.5f, 8.0f, 8.0f, 4.0f);
    CHECK((near(topRight.s, 0.875f) && near(topRight.t, 0.125f)));
    const PointCoordinate edge = PointCoord(10.0f, 10.0f, 8.0f, 8.0f, 4.0f);
    CHECK((near(edge.s, 1.0f) && near(edge.t, 1.0f)));
}

FRG_TEST("Points of size 1, 3, 4 and 5 cover the pixels PointCovers says",
         "Four points placed so no pixel centre lies on an edge: the GPU must light exactly the pixels whose centres are "
         "inside each square.",
         "A lit pixel PointCovers calls Outside, or a dark one it calls Inside, means the function and the GPU disagree. "
         "(Every point one pixel wide could mean largePoints did not reach the device, on a GPU that keeps to that rule; "
         "the course's GPU draws large points even without it.)")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas(false, AllThree);
        auto pipeline = White(VK_PRIMITIVE_TOPOLOGY_POINT_LIST).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        const std::vector<std::array<float, 3>> points{{2.5f, 2.5f, 1.f}, {8.5f, 3.5f, 3.f}, {4.0f, 10.0f, 4.f}, {12.5f, 11.5f, 5.f}};
        const auto px = DrawVertices(*canvas, *pipeline, At(points));
        int wrong = 0;
        for (int32_t y = 0; y < int32_t(FRG::Test::kSide); ++y)
            for (int32_t x = 0; x < int32_t(FRG::Test::kSide); ++x)
            {
                bool inside = false;
                for (const auto& p : points)
                {
                    const PointCoverage c = PointCovers(float(x) + 0.5f, float(y) + 0.5f, p[0], p[1], p[2]);
                    REQUIRE(c != PointCoverage::OnEdge);   // the points were placed so that none is
                    inside = inside || c == PointCoverage::Inside;
                }
                if (inside != Lit(px, x, y)) ++wrong;
            }
        CHECK_MESSAGE(wrong == 0, wrong << " pixels differ from PointCovers");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Each pixel of a point gets the gl_PointCoord PointCoord says",
         "A size-4 point at (8, 8), its fragment shader writing gl_PointCoord as red and green: each of its 16 pixels "
         "must hold PointCoord at its centre, to within one step of 8-bit colour.",
         "Compare PointCoord(x + 0.5, y + 0.5, 8, 8, 4) with the pixel's red and green over 255.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = FRG::Test::MakeCanvas(false, AllThree);
        auto pipeline = White(VK_PRIMITIVE_TOPOLOGY_POINT_LIST, test23::k_coord_frag).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        const auto px = DrawVertices(*canvas, *pipeline, At({{8.0f, 8.0f, 4.0f}}));
        for (int32_t y = 6; y < 10; ++y)
            for (int32_t x = 6; x < 10; ++x)
            {
                const PointCoordinate want = PointCoord(float(x) + 0.5f, float(y) + 0.5f, 8.0f, 8.0f, 4.0f);
                const uint32_t v = FRG::Test::At(px, uint32_t(x), uint32_t(y));
                const float r = float(v & 0xFFu) / 255.0f, g = float((v >> 8) & 0xFFu) / 255.0f;
                CHECK_MESSAGE(std::fabs(r - want.s) <= 1.0f / 255.0f + 1e-6f, "pixel (" << x << ", " << y << "): s is " << r << ", not " << want.s);
                CHECK_MESSAGE(std::fabs(g - want.t) <= 1.0f / 255.0f + 1e-6f, "pixel (" << x << ", " << y << "): t is " << g << ", not " << want.t);
            }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ Bresenham lines

FRG_TEST("A Bresenham line has one pixel a column and leaves its last pixel out",
         "A line from pixel centre to pixel centre makes one pixel per step along its longer axis, and not the end pixel: "
         "lines joined end to end then draw their shared pixel once.",
         "Step along the major axis from `from`, stopping before `to`; the minor coordinate is the line's, rounded.")
{
    const std::vector<Pixel> line = BresenhamLine(Pixel{0, 1}, Pixel{15, 9});
    REQUIRE(line.size() == 15u);
    for (int32_t k = 0; k < 15; ++k) CHECK(line[size_t(k)].x == k);
    CHECK(line.front() == Pixel{0, 1});
    CHECK(line[2] == Pixel{2, 2});
    CHECK(line.back() == Pixel{14, 8});
    CHECK(BresenhamLine(Pixel{15, 9}, Pixel{0, 1}).front() == Pixel{15, 9});   // from `from`, in the order produced
    CHECK(BresenhamLine(Pixel{3, 3}, Pixel{3, 3}).empty());
    const std::vector<Pixel> steep = BresenhamLine(Pixel{2, 0}, Pixel{4, 6});      // y-major: one pixel a row
    REQUIRE(steep.size() == 6u);
    for (int32_t k = 0; k < 6; ++k) CHECK(steep[size_t(k)].y == k);
}

FRG_TEST("A line passing exactly between two pixels goes the way the specification's tie rule says",
         "The specification moves both ends by a tiny (-e, -e*e) to decide a line that passes exactly between two pixels: "
         "an x-major line then takes the larger y if its slope is positive and the smaller if negative, whichever way it is "
         "drawn; a y-major line takes the smaller x.",
         "At a tie, round toward the slope's sign in y for an x-major line; down in x for a y-major one.")
{
    CHECK(BresenhamLine(Pixel{1, 1}, Pixel{5, 3}) == std::vector<Pixel>{{1, 1}, {2, 2}, {3, 2}, {4, 3}});
    CHECK(BresenhamLine(Pixel{5, 3}, Pixel{1, 1}) == std::vector<Pixel>{{5, 3}, {4, 3}, {3, 2}, {2, 2}});
    CHECK(BresenhamLine(Pixel{1, 3}, Pixel{5, 1}) == std::vector<Pixel>{{1, 3}, {2, 2}, {3, 2}, {4, 1}});
    CHECK(BresenhamLine(Pixel{1, 1}, Pixel{3, 5}) == std::vector<Pixel>{{1, 1}, {1, 2}, {2, 3}, {2, 4}});
    // A tie a float computed slope first misses: 11 * (13.0f / 22) is 6.49999952, not 6.5.
    CHECK(BresenhamLine(Pixel{0, 0}, Pixel{22, 13})[11] == Pixel{11, 7});
}

FRG_TEST("BresenhamLine makes the diamond-exit rule's pixels for every line in an 8 by 8 grid",
         "The specification defines the line by diamonds: a pixel is produced when the line passes through the diamond "
         "|x - xf| + |y - yf| < 1/2 around its centre, unless the line ends inside it. Rounding to the nearest pixel, "
         "with the tie rule, is the same thing for lines between pixel centres. This test checks all 4,096 lines.",
         "A difference at a tie: check the tie rule. Anywhere else: check the rounding.")
{
    int differ = 0;
    for (int32_t a = 0; a < 64; ++a)
        for (int32_t b = 0; b < 64; ++b)
        {
            const Pixel from{a % 8, a / 8}, to{b % 8, b / 8};
            if (Sorted(BresenhamLine(from, to)) != DiamondExit(from, to))
            {
                if (differ++ < 3) MESSAGE("(" << from.x << ", " << from.y << ") to (" << to.x << ", " << to.y << ") differs from the diamonds");
            }
        }
    CHECK(differ == 0);
}

FRG_TEST("Two lines joined end to end share no pixel",
         "The end pixel is left out so that a strip of lines draws each joint once: drawn twice, a joint is darker under "
         "blending and double under an XOR.",
         "The end pixel of one is the first of the next, and appears only there.")
{
    const std::vector<Pixel> a = BresenhamLine(Pixel{0, 0}, Pixel{7, 3});
    const std::vector<Pixel> b = BresenhamLine(Pixel{7, 3}, Pixel{15, 5});
    for (const Pixel& p : a) CHECK(std::find(b.begin(), b.end(), p) == b.end());
    CHECK(b.front() == Pixel{7, 3});
    CHECK(a.size() + b.size() == 15u);
}

FRG_TEST("CheckBresenhamLine accepts the rule's own line, and one that differs from it at a tie",
         "The specification lets a GPU use another algorithm, within limits: each pixel within one unit of the rule's line, "
         "a count within one either way, never two pixels in a column. The course's GPU draws lines that differ at ties.",
         "Empty for a line within the limits; a count one more or one fewer than the rule's is within them.")
{
    CHECK(CheckBresenhamLine(Pixel{0, 1}, Pixel{15, 9}, BresenhamLine(Pixel{0, 1}, Pixel{15, 9})).empty());
    // The course's GPU drew this one with (5, 6) where the rule's tie gives (4, 6): at row 6 the line is at x = 4.5.
    const std::vector<Pixel> rule = BresenhamLine(Pixel{5, 11}, Pixel{4, 1});
    std::vector<Pixel> drawn = rule;
    for (Pixel& p : drawn)
        if (p == Pixel{4, 6}) p.x = 5;
    REQUIRE(drawn != rule);
    CHECK(CheckBresenhamLine(Pixel{5, 11}, Pixel{4, 1}, drawn).empty());
    // A count one off either way is within the limits: the rule's line without its last pixel, or with the end pixel too.
    std::vector<Pixel> fewer = BresenhamLine(Pixel{0, 1}, Pixel{15, 9});
    fewer.pop_back();
    CHECK_MESSAGE(CheckBresenhamLine(Pixel{0, 1}, Pixel{15, 9}, fewer).empty(), "one pixel fewer than the rule's line was refused");
    std::vector<Pixel> more = BresenhamLine(Pixel{0, 1}, Pixel{15, 9});
    more.push_back(Pixel{15, 9});
    CHECK_MESSAGE(CheckBresenhamLine(Pixel{0, 1}, Pixel{15, 9}, more).empty(), "one pixel more than the rule's line was refused");
}

FRG_TEST("CheckBresenhamLine names each limit a line breaks",
         "A checker that only says 'wrong' sends you back to the picture; one that names the pixel and the limit says "
         "where to look.",
         "One message per limit broken: a pixel more than one unit away, two pixels in one column, a count more than one off.")
{
    std::vector<Pixel> line = BresenhamLine(Pixel{0, 1}, Pixel{15, 9});
    std::vector<Pixel> far = line;
    far[5].y += 2;
    CHECK(Has(CheckBresenhamLine(Pixel{0, 1}, Pixel{15, 9}, far), "more than one unit"));
    std::vector<Pixel> twice = line;
    twice[5].y += 1;
    twice.push_back(Pixel{line[5].x, line[5].y});
    CHECK(Has(CheckBresenhamLine(Pixel{0, 1}, Pixel{15, 9}, twice), "two pixels in column 5"));
    std::vector<Pixel> short2(line.begin(), line.end() - 2);
    CHECK(Has(CheckBresenhamLine(Pixel{0, 1}, Pixel{15, 9}, short2), "13 pixels, where the diamond-exit rule makes 15"));
    std::vector<Pixel> steep = BresenhamLine(Pixel{2, 0}, Pixel{4, 6});
    steep.push_back(Pixel{steep[1].x + 1, steep[1].y});
    CHECK(Has(CheckBresenhamLine(Pixel{2, 0}, Pixel{4, 6}, steep), "two pixels in row 1"));
}

FRG_TEST("The GPU's Bresenham lines are ones the specification allows",
         "Sixty lines from the canvas's middle to every pixel of its border, drawn in Bresenham mode: each must be within "
         "the limits CheckBresenhamLine checks.",
         "A broken limit here is the GPU's, or a mistake in BresenhamLine that the earlier tests missed: compare with "
         "the diamond-exit test first.")
{
    FRG_REQUIRE_GPU();
    const VkPhysicalDeviceLineRasterizationFeaturesEXT offered = LineRasterizationOffered();
    FRG_REQUIRE_GPU_SUPPORT(offered.bresenhamLines, "the GPU lacks VK_EXT_line_rasterization's bresenhamLines");
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = BresenhamCanvas();
        auto pipeline = BresenhamLines().Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        int lines = 0;
        for (int32_t k = 0; k < 60; ++k)
        {
            const int32_t side = k / 15, at = k % 15;
            const Pixel to = side == 0 ? Pixel{at, 0} : side == 1 ? Pixel{15, at} : side == 2 ? Pixel{15 - at, 15} : Pixel{0, 15 - at};
            const Pixel from{7, 7};
            const std::vector<std::string> problems = CheckBresenhamLine(from, to, LitPixels(DrawVertices(*canvas, *pipeline, Segment(from, to))));
            CHECK_MESSAGE(problems.empty(), "(7, 7) to (" << to.x << ", " << to.y << "): " << (problems.empty() ? "" : problems[0]));
            ++lines;
        }
        CHECK(lines == 60);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ width and stipple

FRG_TEST("A Bresenham line's width is rounded, clamped to the device's range, and at least 1",
         "The specification draws a Bresenham line w pixels wide, w being the width rounded to a whole number, clamped "
         "to lineWidthRange with both ends rounded, and never less than 1.",
         "std::round, then std::clamp to the rounded range, then at least 1.")
{
    CHECK(BresenhamWidth(3.4f, 1.0f, 255.0f) == 3u);
    CHECK(BresenhamWidth(3.5f, 1.0f, 255.0f) == 4u);
    CHECK(BresenhamWidth(10.0f, 1.0f, 8.0f) == 8u);
    CHECK(BresenhamWidth(2.6f, 1.0f, 2.4f) == 2u);
    CHECK(BresenhamWidth(0.2f, 1.0f, 8.0f) == 1u);
    CHECK(BresenhamWidth(0.2f, 0.0f, 8.0f) == 1u);
    CHECK(BresenhamWidth(1.0f, 1.6f, 8.0f) == 2u);       // the range's ends are rounded too: 1.6 is 2
    CHECK(BresenhamWidth(3.0f, 1.0f, 2.6f) == 3u);       // and 2.6 is 3
}

FRG_TEST("A stipple keeps a fragment where its pattern's bit is 1",
         "Line stipple keeps fragment s when bit (s / factor) mod 16 of the 16-bit pattern is 1, bit 0 first.",
         "(pattern >> ((counter / factor) % 16)) & 1; a factor outside 1 to 256 keeps nothing.")
{
    for (uint32_t s = 0; s < 4u; ++s) CHECK(StippleKeeps(0x0F0Fu, 1u, s));
    for (uint32_t s = 4; s < 8u; ++s) CHECK_FALSE(StippleKeeps(0x0F0Fu, 1u, s));
    CHECK(StippleKeeps(0x0F0Fu, 1u, 8u));
    for (uint32_t s = 0; s < 4u; ++s) CHECK(StippleKeeps(0x0003u, 2u, s));
    CHECK_FALSE(StippleKeeps(0x0003u, 2u, 4u));
    CHECK(StippleKeeps(0x0001u, 1u, 16u));                  // bit 16 mod 16: the pattern repeats
    CHECK(StippleKeeps(0x8000u, 3u, 45u));                  // 45 / 3 = 15: the last bit
    CHECK_FALSE(StippleKeeps(0xFFFFu, 0u, 0u));
    CHECK_FALSE(StippleKeeps(0xFFFFu, 257u, 0u));
}

FRG_TEST("A stippled Bresenham line keeps the pixels StippleKeeps says",
         "A horizontal line of 15 pixels, stippled with 0x0F0F and then 0x0003 repeated twice: pixel k is lit exactly "
         "when StippleKeeps says the pattern keeps fragment k.",
         "A different pattern of gaps means StippleKeeps and the GPU disagree; no gaps at all, that the stipple did not "
         "reach the pipeline.")
{
    FRG_REQUIRE_GPU();
    const VkPhysicalDeviceLineRasterizationFeaturesEXT offered = LineRasterizationOffered();
    FRG_REQUIRE_GPU_SUPPORT(offered.bresenhamLines && offered.stippledBresenhamLines,
                            "the GPU lacks VK_EXT_line_rasterization's stippledBresenhamLines");
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = BresenhamCanvas();
        for (const auto& [pattern, factor] : {std::pair<uint16_t, uint32_t>{0x0F0Fu, 1u}, {0x0003u, 2u}})
        {
            auto pipeline = BresenhamLines(1.0f, pattern, factor).Build(canvas->gpu.device);
            REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
            const auto px = DrawVertices(*canvas, *pipeline, Segment(Pixel{0, 4}, Pixel{15, 4}));
            for (int32_t x = 0; x < 15; ++x)
                CHECK_MESSAGE(Lit(px, x, 4) == StippleKeeps(pattern, factor, uint32_t(x)),
                              "pattern 0x" << std::hex << pattern << std::dec << ", factor " << factor << ": pixel " << x);
            CHECK(!Lit(px, 15, 4));
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A Bresenham line of width 3 is three pixels tall in every column",
         "A wide Bresenham line is the thin one moved by (w - 1) / 2 in the minor direction, with a column of w pixels at "
         "each step: for width 3, the row above, the row itself and the row below.",
         "A line one pixel tall means wideLines, or the width, did not reach the pipeline.")
{
    FRG_REQUIRE_GPU();
    const VkPhysicalDeviceLineRasterizationFeaturesEXT offered = LineRasterizationOffered();
    FRG_REQUIRE_GPU_SUPPORT(offered.bresenhamLines, "the GPU lacks VK_EXT_line_rasterization's bresenhamLines");
    const FRG::Test::ValidationWatch watch;
    {
        auto canvas = BresenhamCanvas();
        const VkPhysicalDeviceLimits& limits = canvas->gpu.device.Properties().limits;
        const uint32_t w = BresenhamWidth(3.0f, limits.lineWidthRange[0], limits.lineWidthRange[1]);
        FRG_REQUIRE_GPU_SUPPORT(w == 3u, "the GPU's lineWidthRange does not reach 3");
        auto pipeline = BresenhamLines(3.0f).Build(canvas->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        const auto px = DrawVertices(*canvas, *pipeline, Segment(Pixel{0, 8}, Pixel{15, 8}));
        for (int32_t x = 0; x < 15; ++x)
        {
            int32_t tall = 0;
            for (int32_t y = 0; y < int32_t(FRG::Test::kSide); ++y) tall += Lit(px, x, y) ? 1 : 0;
            CHECK_MESSAGE(tall == int32_t(w), "column " << x << " is " << tall << " pixels tall");
            CHECK((Lit(px, x, 7) && Lit(px, x, 8) && Lit(px, x, 9)));
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
} // TEST_SUITE
