// Lesson 23's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 23 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py.
// The lesson answer's own .cpp files (Device.cpp, GraphicsPipelineBuilder.cpp, LinesAndPoints.cpp) are linked first;
// the rest is the reference engine. The GPU traces run on this machine's lavapipe (llvmpipe, Vulkan 1.4.318) with
// validation layer 1.4.357, under FRG's own messenger (it logs a report and answers VK_FALSE: the call goes on), as in
// an app. The tests add a messenger that stops a reported call (StopReportedCalls); these traces do not.
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Rasterizer/LinesAndPoints.hpp>
#include <Shaders/ShaderModule.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"
#include "course/frg/tests/Test23Spirv.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <span>
#include <string>
#include <vector>
#include <excpt.h>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;
using namespace FRG::Rasterizer;

namespace
{
std::shared_ptr<MemorySink> g_memory;
void Listen() { Log::Reset(); g_memory = std::make_shared<MemorySink>(); Log::AddSink(g_memory); }
size_t Errors()
{
    const auto r = g_memory->Records();
    return static_cast<size_t>(std::count_if(r.begin(), r.end(), [](const LogRecord& x) { return x.level == LogLevel::Error && x.category != "Validation"; }));
}
Instance TestInstance()
{
    auto made = InstanceBuilder().SetApplicationName("lesson23 traces").SetValidation(true).Build();
    if (!made) { std::printf("no instance\n"); std::exit(2); }
    return std::move(made).Value();
}
const std::string kLlvmpipe = "llvmpipe (LLVM 21.1.7, 256 bits)";
// A triangle-list description in polygon mode Line, from Lesson 21's setters: a vertex and a fragment shader, one
// 12-byte vertex binding, a colour attachment (the tests' White, frg/tests/Test23Lines.cpp).
GraphicsPipelineBuilder Shaded()
{
    GraphicsPipelineBuilder b;
    b.AddShader(std::span<const uint32_t>(test23::k_sized_vert), ShaderStage::Vertex)
     .AddShader(std::span<const uint32_t>(test23::k_white_frag), ShaderStage::Fragment)
     .AddVertexBinding(0u, 12u)
     .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32_SFLOAT, 0u)
     .AddVertexAttribute(1u, 0u, VK_FORMAT_R32_SFLOAT, 8u)
     .SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).SetCullMode(CullMode::None)
     .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);
    return b;
}
GraphicsPipelineBuilder Wire() { GraphicsPipelineBuilder b = Shaded(); b.SetPolygonMode(PolygonMode::Line); return b; }
bool LastHas(const char* text) { return LastValidationErrorOnThisThread().find(text) != std::string::npos; }
} // namespace

// ------------------------------------------------------------------------------------------------ Part 1: arithmetic
TRACE(byhand_part1)
{
    // Step 1: a size-4 point at (4, 10) covers columns 2 to 5 of rows 8 to 11
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x)
        {
            const bool in = PointCovers(x + 0.5f, y + 0.5f, 4.0f, 10.0f, 4.0f) == PointCoverage::Inside;
            CHECK(in == (x >= 2 && x <= 5 && y >= 8 && y <= 11));
        }
    // Step 1: a size-4 point at (8.5, 8.5) has centres on all four edges (16 of them: the figure)
    int onEdge = 0;
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) onEdge += PointCovers(x + 0.5f, y + 0.5f, 8.5f, 8.5f, 4.0f) == PointCoverage::OnEdge;
    CHECK(onEdge == 16);
    // Step 2: s at pixel (6, 6) of a size-4 point at (8, 8) is 0.125; 0.125 * 255 = 31.875 rounds to 32
    CHECK(PointCoord(6.5f, 6.5f, 8.0f, 8.0f, 4.0f).s == 0.125f && PointCoord(6.5f, 6.5f, 8.0f, 8.0f, 4.0f).t == 0.125f);
    CHECK(std::lround(0.125 * 255) == 32);
    // Step 3: the rectangle of the line (0.5, 1.5) to (15.5, 9.5), width 1: exactly two centres on its cut ends, (0, 1)
    // and (15, 9); every lit pixel of make.out lines 95-111 is inside or on an end
    {
        const double ax = 0.5, ay = 1.5, dx = 15, dy = 8, len = std::sqrt(dx * dx + dy * dy);
        int ends = 0, endsAt01 = 0, endsAt159 = 0;
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x)
            {
                const double px = x + 0.5 - ax, py = y + 0.5 - ay;
                const double along = (px * dx + py * dy) / len, across = std::fabs(px * dy - py * dx) / len;
                if (across < 0.5 && (std::fabs(along) < 1e-12 || std::fabs(along - len) < 1e-12))
                {
                    ++ends; endsAt01 += (x == 0 && y == 1); endsAt159 += (x == 15 && y == 9);
                }
            }
        CHECK(ends == 2 && endsAt01 == 1 && endsAt159 == 1);
    }
    // Step 4: at the centre of (2, 2) the line from (0.5, 1.5) to (15.5, 9.5) is at y = 2.57: 0.07 from the centre
    {
        const double y = 1.5 + 2 * 8.0 / 15;
        CHECK(std::fabs(y - 2.57) < 0.005 && std::fabs(std::fabs(2.5 - 2.5) + std::fabs(y - 2.5) - 0.07) < 0.005);
        CHECK(BresenhamLine(Pixel{0, 1}, Pixel{15, 9})[2] == (Pixel{2, 2}));
    }
    // Step 3: make.out's default-mode pictures, width 1 (lines 96-111) and width 3 (lines 130-145): every pixel lit is
    // the one whose centre is inside the rectangle, apart from the two centres on the cut ends: (0, 1) lit, (15, 9) not
    {
        std::vector<std::string> lines;
        {
            FILE* f = std::fopen(FRGP_REPO "/reference/lessons/23/renders/make.out", "r");
            char buf[512];
            while (f && std::fgets(buf, sizeof buf, f)) lines.push_back(buf);
            if (f) std::fclose(f);
        }
        CHECK(lines.size() >= 214u);
        for (const auto& [first, half] : {std::pair<int, double>{96, 0.5}, std::pair<int, double>{130, 1.5}})
        {
            int bad = 0;
            const double ax = 0.5, ay = 1.5, dx = 15, dy = 8, len = std::sqrt(dx * dx + dy * dy);
            for (int y = 0; y < 16 && lines.size() >= 214u; ++y)
                for (int x = 0; x < 16; ++x)
                {
                    const bool lit = lines[size_t(first - 1 + y)][size_t(2 + 2 * x)] == '#';
                    const double px = x + 0.5 - ax, py = y + 0.5 - ay;
                    const double along = (px * dx + py * dy) / len, across = std::fabs(px * dy - py * dx) / len;
                    const bool onEnd = std::fabs(along) < 1e-12 || std::fabs(along - len) < 1e-12;
                    const bool inside = across < half && along > 1e-12 && along < len - 1e-12;
                    const bool want = onEnd && across < half ? (x == 0 && y == 1) : inside;
                    bad += lit != want;
                }
            CHECK(bad == 0);
        }
    }
    // Step 4: a line from (5, 11) to (4, 1) at row 6 is at x = 4.5: exactly between columns 4 and 5, and the rule gives 4
    CHECK(5 + (6 - 11) * (4.0 - 5.0) / (1.0 - 11.0) == 4.5);
    {
        bool has46 = false;
        for (const Pixel& p : BresenhamLine(Pixel{5, 11}, Pixel{4, 1})) has46 = has46 || (p == Pixel{4, 6});
        CHECK(has46);
    }
    // Step 5: 0x0F0F, factor 1: fragments 0 to 3 kept, 4 to 7 not
    for (uint32_t s = 0; s < 8u; ++s) CHECK(StippleKeeps(0x0F0F, 1u, s) == (s < 4u));
}

// ------------------------------------------------------------------------------------------------ Step 9
TRACE(step9)
{
    DeviceBuilder builder;             // Desc().features: fillModeNonSolid, wideLines, largePoints all false
    CHECK(!builder.Desc().features.fillModeNonSolid && !builder.Desc().features.wideLines && !builder.Desc().features.largePoints);
    builder.SetFillModeNonSolid(true)
           .SetWideLines(true)
           .SetLargePoints(true);      // all three true
    CHECK(builder.Desc().features.fillModeNonSolid && builder.Desc().features.wideLines && builder.Desc().features.largePoints);
    builder.SetWideLines(false);       // wideLines false again; the other two still true
    CHECK(!builder.Desc().features.wideLines && builder.Desc().features.fillModeNonSolid && builder.Desc().features.largePoints);
}

// ------------------------------------------------------------------------------------------------ Step 10
TRACE(step10)
{
    Listen();                                                                   //~
    const Instance instance = TestInstance();                                   //~
    GraphicsPipelineBuilder wire = Wire();                                      //~
    const uint64_t before = ValidationErrorsOnThisThread();                     //~
    auto device = DeviceBuilder().SetPresentRequired(false)
                      .SetFillModeNonSolid(true)
                      .Build(instance);
            // a device: EnabledFeatures().fillModeNonSolid true, wideLines and largePoints false
    CHECK(device.HasValue());
    if (!device) return;                                                        //~
    CHECK(device->EnabledFeatures().fillModeNonSolid && !device->EnabledFeatures().wideLines && !device->EnabledFeatures().largePoints);
    auto pipeline = wire.Build(*device);
            // a pipeline, and no validation error: fillModeNonSolid reached the device
    CHECK(pipeline.HasValue());
    CHECK(ValidationErrorsOnThisThread() == before);
    WRONG("setter_only_chain", pipeline.HasValue() && ValidationErrorsOnThisThread() == before);   // the setter asked: chained
    WRONG("enabled_features_too", ValidationErrorsOnThisThread() > before && LastHas("VUID-VkDeviceCreateInfo-pNext-00373"));
}

TRACE(step10_yours)
{
    Listen();                                                                   //~
    const Instance instance = TestInstance();                                   //~
    const uint64_t before = ValidationErrorsOnThisThread();                     //~
    VkPhysicalDeviceFeatures2 yours{};
    yours.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    yours.features.wideLines = VK_TRUE;                  // asked for in your own structure
    auto both = DeviceBuilder().SetPresentRequired(false)
                    .SetFillModeNonSolid(true)           // asked for by a setter
                    .AddExtensionStruct(&yours)
                    .Build(instance);
            // a device: EnabledFeatures() has fillModeNonSolid and wideLines on, and no validation error
    CHECK(both.HasValue() && both->EnabledFeatures().fillModeNonSolid && both->EnabledFeatures().wideLines);
    CHECK(ValidationErrorsOnThisThread() == before);
    WRONG("chained_not_merged", both.HasValue() && ValidationErrorsOnThisThread() > before && LastHas("VUID-VkDeviceCreateInfo-sType-unique"));
}

TRACE(byhand_step10)
{
    Listen();
    const Instance instance = TestInstance();
    // a VkPhysicalDeviceFeatures2 with fillModeNonSolid on, and no setter: reported, and wire builds with no error
    {
        VkPhysicalDeviceFeatures2 alone{};
        alone.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        alone.features.fillModeNonSolid = VK_TRUE;
        const uint64_t before = ValidationErrorsOnThisThread();
        auto device = DeviceBuilder().SetPresentRequired(false).AddExtensionStruct(&alone).Build(instance);
        CHECK(device.HasValue() && device->EnabledFeatures().fillModeNonSolid);
        if (device)
        {
            auto pipeline = Wire().Build(*device);
            CHECK(pipeline.HasValue() && ValidationErrorsOnThisThread() == before);
            WRONG("setter_only_chain", device->EnabledFeatures().fillModeNonSolid && ValidationErrorsOnThisThread() > before &&
                                           LastHas("VUID-VkPipelineRasterizationStateCreateInfo-polygonMode-01507"));
        }
    }
    // inheritedQueries, which this GPU lacks: refused by number
    {
        VkPhysicalDeviceFeatures have{};
        vkGetPhysicalDeviceFeatures(instance.EnumeratePhysicalDevices()[0], &have);
        CHECK(!have.inheritedQueries && have.fillModeNonSolid && have.wideLines && have.largePoints);
        VkPhysicalDeviceFeatures2 yours{};
        yours.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        yours.features.inheritedQueries = VK_TRUE;
        const size_t errorsBefore = Errors();
        const uint64_t validationBefore = ValidationErrorsOnThisThread();
        auto refused = DeviceBuilder().SetPresentRequired(false).AddExtensionStruct(&yours).Build(instance);
        CHECK(!refused && refused.GetError().Code() == ErrorCode::FeatureUnsupported);
        CHECK(!refused && refused.GetError().Detail() == kLlvmpipe + " lacks: feature 54 of Vulkan 1.0 (0 is robustBufferAccess)");
        WRONG("chained_not_merged", !refused && refused.GetError().Code() == ErrorCode::VulkanCallFailed &&
                                        refused.GetError().Detail() == "vkCreateDevice" && refused.GetError().Vk() == VK_ERROR_FEATURE_NOT_PRESENT);
        WRONG("merge_stops_short", refused.HasValue() && Errors() == errorsBefore && ValidationErrorsOnThisThread() == validationBefore);
        // the last of 55: offsets 0 to 54
        CHECK((offsetof(VkPhysicalDeviceFeatures, inheritedQueries) - offsetof(VkPhysicalDeviceFeatures, robustBufferAccess)) / sizeof(VkBool32) == 54u);
        CHECK(sizeof(VkPhysicalDeviceFeatures) == 55u * sizeof(VkBool32));
        CHECK(offsetof(VkPhysicalDeviceFeatures2, features) == 16u);
        CHECK(offsetof(VkPhysicalDeviceVulkan12Features, samplerMirrorClampToEdge) == 16u);
    }
    // a Vulkan 1.0 feature with no row yet (depthClamp, Lesson 24's), asked through SetFeatures: never sent, reported false
    {
        DeviceFeatures asked;
        asked.depthClamp = true;
        auto device = DeviceBuilder().SetPresentRequired(false).SetFeatures(asked).Build(instance);
        CHECK(device.HasValue() && !device->EnabledFeatures().depthClamp);
        WRONG("copy_then_rows", device.HasValue() && device->EnabledFeatures().depthClamp);
        CHECK(device.HasValue() && device->EnabledFeatures().dynamicRendering && device->EnabledFeatures().synchronization2);
    }
    // a merged structure with a pNext: refused, naming its type and AddExtensionStruct
    {
        VkPhysicalDeviceLineRasterizationFeaturesEXT more{};
        more.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LINE_RASTERIZATION_FEATURES_EXT;
        VkPhysicalDeviceFeatures2 yours{};
        yours.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        yours.pNext = &more;
        auto refused = DeviceBuilder().SetPresentRequired(false).AddExtensionStruct(&yours).Build(instance);
        const std::string words = " points at more structures through pNext; the engine merges it into its own, so they would never "
                                  "reach the device: give each to AddExtensionStruct on its own";
        CHECK(!refused && refused.GetError().Code() == ErrorCode::InvalidArgument);
        CHECK(!refused && refused.GetError().Detail() == "a feature structure of yours (VK_STRUCTURE_TYPE 1000059000)" + words);
        VkPhysicalDeviceVulkan12Features twelve{};
        twelve.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
        twelve.pNext = &more;
        auto second = DeviceBuilder().SetPresentRequired(false).AddExtensionStruct(&twelve).Build(instance);
        CHECK(!second && second.GetError().Code() == ErrorCode::InvalidArgument);
        CHECK(!second && second.GetError().Detail() == "a feature structure of yours (VK_STRUCTURE_TYPE 51)" + words);
    }
}

// ------------------------------------------------------------------------------------------------ Step 11
TRACE(step11)
{
    DeviceFeatures none;                       // fillModeNonSolid, wideLines, largePoints all false
    CHECK(!none.fillModeNonSolid && !none.wideLines && !none.largePoints);
    GraphicsPipelineBuilder wide;              // the defaults: polygon mode Fill, line width 1
    CHECK(wide.Desc().rasterization.polygonMode == VK_POLYGON_MODE_FILL && wide.Desc().rasterization.lineWidth == 1.0f);
    wide.SetPolygonMode(PolygonMode::Line).SetLineWidth(3.0f);
    auto missing = MissingDeviceFeatures(wide.Desc(), none);
        // two messages:
        // "polygon mode LINE needs the fillModeNonSolid feature: DeviceBuilder::SetFillModeNonSolid(true)"
        // "a line width of 3 needs the wideLines feature: DeviceBuilder::SetWideLines(true)"
    CHECK(missing.size() == 2u);
    CHECK(missing.size() == 2u && missing[0] == "polygon mode LINE needs the fillModeNonSolid feature: DeviceBuilder::SetFillModeNonSolid(true)");
    CHECK(missing.size() == 2u && missing[1] == "a line width of 3 needs the wideLines feature: DeviceBuilder::SetWideLines(true)");
    WRONG("first_only", missing.size() == 1u && missing[0].rfind("polygon mode LINE", 0) == 0);
    WRONG("width_f", missing.size() == 2u && missing[1] == "a line width of 3.000000 needs the wideLines feature: DeviceBuilder::SetWideLines(true)");
}

TRACE(byhand_step11)
{
    DeviceFeatures none;
    DeviceFeatures all;
    all.fillModeNonSolid = all.wideLines = all.largePoints = true;
    const auto point = MissingDeviceFeatures(GraphicsPipelineBuilder().SetPolygonMode(PolygonMode::Point).Desc(), none);
    CHECK(point == std::vector<std::string>{"polygon mode POINT needs the fillModeNonSolid feature: DeviceBuilder::SetFillModeNonSolid(true)"});
    const auto half = MissingDeviceFeatures(GraphicsPipelineBuilder().SetLineWidth(2.5f).Desc(), none);
    CHECK(half == std::vector<std::string>{"a line width of 2.5 needs the wideLines feature: DeviceBuilder::SetWideLines(true)"});
    const auto dynamic = MissingDeviceFeatures(GraphicsPipelineBuilder().SetLineWidth(3.0f).AddDynamicState(VK_DYNAMIC_STATE_LINE_WIDTH).Desc(), none);
    CHECK(dynamic.empty());
    WRONG("dynamic_ignored", dynamic == std::vector<std::string>{"a line width of 3 needs the wideLines feature: DeviceBuilder::SetWideLines(true)"});
    CHECK(MissingDeviceFeatures(GraphicsPipelineBuilder().SetPolygonMode(PolygonMode::Line).SetLineWidth(3.0f).Desc(), all).empty());
    CHECK(MissingDeviceFeatures(GraphicsPipelineBuilder().Desc(), none).empty());
    CHECK(MissingDeviceFeatures(GraphicsPipelineBuilder().SetTopology(VK_PRIMITIVE_TOPOLOGY_POINT_LIST).Desc(), none).empty());
    // %g: 3 as "3", 2.5 as "2.5"
    char text[32];
    std::snprintf(text, sizeof text, "%g", 3.0);
    CHECK(std::string(text) == "3");
    std::snprintf(text, sizeof text, "%g", 2.5);
    CHECK(std::string(text) == "2.5");
}

TRACE(step11_build)
{
    Listen();                                                                   //~
    const Instance instance = TestInstance();                                   //~
    GraphicsPipelineBuilder wide = Shaded();                                    //~
    wide.SetPolygonMode(PolygonMode::Line).SetLineWidth(3.0f);                  //~
    auto device = DeviceBuilder().SetPresentRequired(false).Build(instance);
    if (!device) return;                                                        //~
    const uint64_t before = ValidationErrorsOnThisThread();                     //~
    const size_t errorsBefore = Errors();                                       //~
    auto pipeline = wide.Build(*device);
        // FeatureUnsupported, its detail:
        //   "the device lacks what the pipeline needs:
        //      polygon mode LINE needs the fillModeNonSolid feature: DeviceBuilder::SetFillModeNonSolid(true)
        //      a line width of 3 needs the wideLines feature: DeviceBuilder::SetWideLines(true)"
        // logged once, and no validation error: Vulkan was never asked
    CHECK(!pipeline && pipeline.GetError().Code() == ErrorCode::FeatureUnsupported);
    CHECK(!pipeline && pipeline.GetError().Detail() ==
                           "the device lacks what the pipeline needs:\n"
                           "  polygon mode LINE needs the fillModeNonSolid feature: DeviceBuilder::SetFillModeNonSolid(true)\n"
                           "  a line width of 3 needs the wideLines feature: DeviceBuilder::SetWideLines(true)");
    CHECK(!pipeline && pipeline.GetError().ToString().find("Could not build the pipeline") != std::string::npos);
    CHECK(Errors() == errorsBefore + 1u);
    CHECK(ValidationErrorsOnThisThread() == before);
}

TRACE(byhand_step11_order)
{
    Listen();
    const Instance instance = TestInstance();
    auto device = DeviceBuilder().SetPresentRequired(false).Build(instance);
    if (!device) return;
    auto pipeline = GraphicsPipelineBuilder().SetPolygonMode(PolygonMode::Line).Build(*device);   // no shaders at all
    CHECK(!pipeline && pipeline.GetError().Code() == ErrorCode::InvalidArgument);
    WRONG("features_first", !pipeline && pipeline.GetError().Code() == ErrorCode::FeatureUnsupported);
}

// ------------------------------------------------------------------------------------------------ Step 12
TRACE(step12)
{
    PointCoverage in = PointCovers(8.5f, 8.5f, 8.0f, 8.0f, 4.0f);     // Inside: 0.5 from the point each way, under half a side (2)
    CHECK(in == PointCoverage::Inside);
    PointCoverage out = PointCovers(10.5f, 8.5f, 8.0f, 8.0f, 4.0f);   // Outside: 2.5 from it in x
    CHECK(out == PointCoverage::Outside);
    PointCoverage edge = PointCovers(6.5f, 8.5f, 8.5f, 8.5f, 4.0f);   // OnEdge: exactly 2 from it in x
    CHECK(edge == PointCoverage::OnEdge);
    PointCoordinate c = PointCoord(6.5f, 6.5f, 8.0f, 8.0f, 4.0f);     // s 0.125, t 0.125: Step 2's pixel (6, 6)
    CHECK(c.s == 0.125f && c.t == 0.125f);
}

TRACE(byhand_step12)
{
    CHECK(PointCovers(9.5f, 6.5f, 8.0f, 8.0f, 4.0f) == PointCoverage::Inside);
    CHECK(PointCovers(8.5f, 6.5f, 8.5f, 8.5f, 4.0f) == PointCoverage::OnEdge);
    WRONG("onedge_x_only", PointCovers(8.5f, 6.5f, 8.5f, 8.5f, 4.0f) == PointCoverage::Inside);
    const PointCoordinate centre = PointCoord(8.0f, 8.0f, 8.0f, 8.0f, 4.0f);
    CHECK(centre.s == 0.5f && centre.t == 0.5f);
    CHECK(PointCovers(10.5f, 10.5f, 8.5f, 8.5f, 4.0f) == PointCoverage::OnEdge);
    CHECK(PointCovers(6.5f, 3.0f, 8.5f, 8.5f, 4.0f) == PointCoverage::Outside);
    WRONG("onedge_first", PointCovers(6.5f, 3.0f, 8.5f, 8.5f, 4.0f) == PointCoverage::OnEdge);
    CHECK(PointCovers(2.5f, 2.5f, 2.5f, 2.5f, 1.0f) == PointCoverage::Inside);
    CHECK(PointCovers(3.5f, 2.5f, 2.5f, 2.5f, 1.0f) == PointCoverage::Outside);
    const PointCoordinate tr = PointCoord(9.5f, 6.5f, 8.0f, 8.0f, 4.0f);
    CHECK(tr.s == 0.875f && tr.t == 0.125f);
    const PointCoordinate corner = PointCoord(10.0f, 10.0f, 8.0f, 8.0f, 4.0f);
    CHECK(corner.s == 1.0f && corner.t == 1.0f);
}

// ------------------------------------------------------------------------------------------------ Step 13
static bool Is(const std::vector<Pixel>& v, std::vector<Pixel> want) { return v == want; }
// The line from a pixel to itself, run under structured exception handling: the exception code it dies of, 0 if none.
// (__try may not share a function with objects to destroy, so the call has a function of its own.)
static bool LineToItselfEmpty() { return BresenhamLine({3, 3}, {3, 3}).empty(); }
static unsigned long ExceptionOfLineToItself()
{
    __try { (void)LineToItselfEmpty(); return 0; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return GetExceptionCode(); }
}

TRACE(step13)
{
    std::vector<Pixel> line = BresenhamLine(Pixel{0, 1}, Pixel{15, 9});
        // 15 pixels, one in each of columns 0 to 14: (0, 1), (1, 2), (2, 2), ... (14, 8); (15, 9) left out
    CHECK(line.size() == 15u);
    CHECK(std::all_of(line.begin(), line.end(), [&](const Pixel& q) { return q.x == int32_t(&q - line.data()); }));
    CHECK(line.size() == 15u && line[0] == (Pixel{0, 1}) && line[1] == (Pixel{1, 2}) && line[2] == (Pixel{2, 2}) && line[14] == (Pixel{14, 8}));
    WRONG("last_drawn", line.size() == 16u && line.back() == (Pixel{15, 9}));
    WRONG("round_down", line.size() == 15u && line[1] == (Pixel{1, 1}));
    std::vector<Pixel> back = BresenhamLine(Pixel{15, 9}, Pixel{0, 1});
        // 15 pixels, from (15, 9) to (1, 2); (0, 1) left out
    CHECK(back.size() == 15u && back.front() == (Pixel{15, 9}) && back.back() == (Pixel{1, 2}));
    std::vector<Pixel> steep = BresenhamLine(Pixel{2, 0}, Pixel{4, 6});
        // y-major: 6 pixels, one in each of rows 0 to 5: (2, 0), (2, 1), (3, 2), (3, 3), (3, 4), (4, 5)
    CHECK(Is(steep, {{2, 0}, {2, 1}, {3, 2}, {3, 3}, {3, 4}, {4, 5}}));
    if (std::string(::trace::Variant()) == "last_drawn") return;              //~
    std::vector<Pixel> none = BresenhamLine(Pixel{3, 3}, Pixel{3, 3});
        // empty
    CHECK(none.empty());
}

TRACE(byhand_step13)
{
    // column 2 of the first line: 1 + 2 * 8 / 15 = 2.07; as a fraction 31 / 15, 2 remainder 1
    CHECK(1 * 15 + 2 * 8 == 31 && 31 / 15 == 2 && 31 % 15 == 1 && 2 * 1 < 15);
    CHECK(std::fabs(1 + 2 * 8.0 / 15 - 2.07) < 0.005 && std::fabs(1 + 8.0 / 15 - 1.53) < 0.005);
    // the table
    CHECK(Is(BresenhamLine({1, 1}, {5, 3}), {{1, 1}, {2, 2}, {3, 2}, {4, 3}}));
    CHECK(Is(BresenhamLine({5, 3}, {1, 1}), {{5, 3}, {4, 3}, {3, 2}, {2, 2}}));
    CHECK(Is(BresenhamLine({1, 3}, {5, 1}), {{1, 3}, {2, 2}, {3, 2}, {4, 1}}));
    WRONG("every_tie_larger", Is(BresenhamLine({1, 3}, {5, 1}), {{1, 3}, {2, 3}, {3, 2}, {4, 2}}));
    CHECK(Is(BresenhamLine({1, 1}, {3, 5}), {{1, 1}, {1, 2}, {2, 3}, {2, 4}}));
    CHECK(11 * 13 * 2 == 13 * 22 / 2 * 2 && 11 * 13 % 22 == 11);   // 11 * 13 / 22 = 6.5 exactly
    CHECK(BresenhamLine({0, 0}, {22, 13})[11] == (Pixel{11, 7}));
    WRONG("float_slope", BresenhamLine({0, 0}, {22, 13})[11] == (Pixel{11, 6}));
    {
        char text[32];
        std::snprintf(text, sizeof text, "%.8f", double(11 * (13.0f / 22)));
        CHECK(std::string(text) == "6.49999952");
    }
    const auto a = BresenhamLine({0, 0}, {7, 3});
    const auto b = BresenhamLine({7, 3}, {15, 5});
    CHECK(a.size() == 7u && b.size() == 8u && b.front() == (Pixel{7, 3}));
    for (const Pixel& p : a) CHECK(std::find(b.begin(), b.end(), p) == b.end());
    WRONG("last_drawn", a.size() == 8u && b.size() == 9u && a.back() == (Pixel{7, 3}) && b.front() == (Pixel{7, 3}));
    // the version that draws `to` too, on a line from a pixel to itself: 0 steps, so k = 0 is run, and it divides by 0
    if (std::string(::trace::Variant()) == "last_drawn")
    {   WRONG("last_drawn", ExceptionOfLineToItself() == 0xC0000094ul); }   // STATUS_INTEGER_DIVIDE_BY_ZERO
    CHECK(ExceptionOfLineToItself() == 0ul);
    // C++ division toward 0, and the floor
    CHECK(-7 / 2 == -3 && -7 % 2 == -1);
    CHECK(std::floor(-7 / 2.0) == -4.0 && -7 - 2 * -4 == 1);
    // a negative numerator: the floor
    CHECK(Is(BresenhamLine({0, -4}, {4, -3}), {{0, -4}, {1, -4}, {2, -3}, {3, -3}}));
    CHECK(Is(BresenhamLine({0, 0}, {4, 1}), {{0, 0}, {1, 0}, {2, 1}, {3, 1}}));
    CHECK(-4 * 4 + 1 * 1 == -15 && -15 / 4 == -3 && -15 % 4 == -3 && !(2 * -3 > 4));
    WRONG("no_floor", BresenhamLine({0, -4}, {4, -3})[1] == (Pixel{1, -3}));
    // the diagonal: every pixel centre on the way
    CHECK(Is(BresenhamLine({0, 0}, {3, 3}), {{0, 0}, {1, 1}, {2, 2}}));
}

// ------------------------------------------------------------------------------------------------ Step 14
static bool Has(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }

TRACE(step14)
{
    std::vector<Pixel> rule = BresenhamLine(Pixel{0, 1}, Pixel{15, 9});    // 15 pixels; rule[5] is (5, 4)
    CHECK(rule.size() == 15u && rule[5] == (Pixel{5, 4}));
    auto fine = CheckBresenhamLine(Pixel{0, 1}, Pixel{15, 9}, rule);       // empty: the rule's own line
    CHECK(fine.empty());
    std::vector<Pixel> far = rule;
    far[5].y += 2;                                                         // (5, 4) moved to (5, 6)
    CHECK(far[5] == (Pixel{5, 6}));
    auto one = CheckBresenhamLine(Pixel{0, 1}, Pixel{15, 9}, far);
        // "pixel (5, 6) is more than one unit from every pixel of the diamond-exit rule's line"
    CHECK(one == std::vector<std::string>{"pixel (5, 6) is more than one unit from every pixel of the diamond-exit rule's line"});
    WRONG("two_units_y", one.empty());
}

TRACE(byhand_step14)
{
    const Pixel from{0, 1}, to{15, 9};
    const std::vector<Pixel> rule = BresenhamLine(from, to);
    std::vector<Pixel> fewer = rule;
    fewer.pop_back();
    CHECK(fewer.size() == 14u && CheckBresenhamLine(from, to, fewer).empty());
    WRONG("count_unsigned", CheckBresenhamLine(from, to, fewer) == std::vector<std::string>{"14 pixels, where the diamond-exit rule makes 15: more than one apart"});
    CHECK(size_t(14) - size_t(15) == 18446744073709551615u);
    std::vector<Pixel> more = rule;
    more.push_back(to);
    CHECK(more.size() == 16u && CheckBresenhamLine(from, to, more).empty());
    std::vector<Pixel> short2(rule.begin(), rule.end() - 2);
    CHECK(CheckBresenhamLine(from, to, short2) == std::vector<std::string>{"13 pixels, where the diamond-exit rule makes 15: more than one apart"});
    std::vector<Pixel> twice = rule;
    twice[5].y += 1;
    twice.push_back(rule[5]);
    CHECK(twice.back() == (Pixel{5, 4}) && CheckBresenhamLine(from, to, twice) == std::vector<std::string>{"two pixels in column 5"});
    std::vector<Pixel> steep = BresenhamLine({2, 0}, {4, 6});
    CHECK(steep[1] == (Pixel{2, 1}));
    steep.push_back(Pixel{3, 1});
    CHECK(CheckBresenhamLine({2, 0}, {4, 6}, steep) == std::vector<std::string>{"two pixels in row 1"});
    const std::vector<Pixel> steepRule = BresenhamLine({2, 0}, {4, 6});
    CHECK(CheckBresenhamLine({2, 0}, {4, 6}, steepRule).empty());
    WRONG("by_columns", CheckBresenhamLine({2, 0}, {4, 6}, steepRule) ==
                            (std::vector<std::string>{"two pixels in column 2", "two pixels in column 3", "two pixels in column 3", "two pixels in column 3"}));
    // the GPU's line from (5, 11) to (4, 1)
    std::vector<Pixel> gpu = BresenhamLine({5, 11}, {4, 1});
    int changed = 0;
    for (Pixel& p : gpu)
        if (p == Pixel{4, 6}) { p.x = 5; ++changed; }
    CHECK(changed == 1 && CheckBresenhamLine({5, 11}, {4, 1}, gpu).empty());
    // the price: pixel 7 removed from the middle
    std::vector<Pixel> gap = rule;
    gap.erase(gap.begin() + 7);
    CHECK(gap.size() == 14u && CheckBresenhamLine(from, to, gap).empty());
    // (5, 6) is two rows from (6, 4) and one column away
    CHECK(rule[6] == (Pixel{6, 4}));
    (void)&Has;
}

// ------------------------------------------------------------------------------------------------ Step 15
TRACE(step15)
{
    uint32_t w = BresenhamWidth(3.4f, 1.0f, 255.0f);    // 3
    CHECK(w == 3u);
    uint32_t half = BresenhamWidth(3.5f, 1.0f, 255.0f); // 4: a half rounds away from 0
    CHECK(half == 4u);
    bool kept = StippleKeeps(0x0F0F, 1u, 2u);           // true: bit 2 of 0x0F0F is 1
    CHECK(kept);
    bool gap = StippleKeeps(0x0F0F, 1u, 5u);            // false: bit 5 is 0
    CHECK(!gap);
}

TRACE(byhand_step15)
{
    CHECK(BresenhamWidth(10.0f, 1.0f, 8.0f) == 8u);
    CHECK(BresenhamWidth(2.6f, 1.0f, 2.4f) == 2u);
    CHECK(BresenhamWidth(3.0f, 1.0f, 2.6f) == 3u);
    CHECK(BresenhamWidth(1.0f, 1.6f, 8.0f) == 2u);
    CHECK(BresenhamWidth(0.2f, 0.0f, 8.0f) == 1u);
    CHECK(BresenhamWidth(0.2f, 1.0f, 8.0f) == 1u && std::round(0.2f) == 0.0f);
    CHECK(StippleKeeps(0x0F0F, 1u, 8u));
    WRONG("bit_from_high", !StippleKeeps(0x0003, 2u, 3u));
    CHECK(std::clamp(std::round(0.2f), std::round(0.0f), std::round(8.0f)) == 0.0f);
    CHECK(StippleKeeps(0x0003, 2u, 3u) && !StippleKeeps(0x0003, 2u, 4u));
    CHECK(StippleKeeps(0x0001, 1u, 16u));
    CHECK(StippleKeeps(0x8000, 3u, 45u) && 45 / 3 == 15);
    CHECK(!StippleKeeps(0xFFFF, 0u, 0u) && !StippleKeeps(0xFFFF, 257u, 0u));
    // the reminder: std::round takes a half away from 0
    CHECK(std::round(2.5f) == 3.0f && std::round(-2.5f) == -3.0f && std::fabs(-1.5f) == 1.5f);
}
