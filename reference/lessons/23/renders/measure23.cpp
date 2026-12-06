// Lesson 23's measurements on the course's GPU, built against the reference engine (make.py): points, lines and polygon
// modes as the GPU draws them, pixel by pixel (# lit, . not), with the device's limits; 400 Bresenham lines compared
// with the diamond-exit rule; and what the validation layer says when the features are left off. The canvas is the
// tests' own (GpuCanvas.hpp).
#include "TestSupport.hpp"
#include "GpuCanvas.hpp"
#include "Test23Spirv.hpp"
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Rasterizer/LinesAndPoints.hpp>
#include <Core/VkNames.hpp>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <vector>
using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Resources;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;
using namespace FRG::Rasterizer;

namespace {
float Ndc(float p) { return p / 8.0f - 1.0f; }
std::vector<float> At(const std::vector<std::array<float, 3>>& v)
{
    std::vector<float> d;
    for (const auto& p : v) d.insert(d.end(), {Ndc(p[0]), Ndc(p[1]), p[2]});
    return d;
}
GraphicsPipelineBuilder White(VkPrimitiveTopology t, std::span<const uint32_t> frag = test23::k_white_frag)
{
    GraphicsPipelineBuilder b;
    b.AddShader(std::span<const uint32_t>(test23::k_sized_vert), ShaderStage::Vertex).AddShader(frag, ShaderStage::Fragment)
     .AddVertexBinding(0u, 12u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32_SFLOAT, 0u).AddVertexAttribute(1u, 0u, VK_FORMAT_R32_SFLOAT, 8u)
     .SetTopology(t).SetCullMode(CullMode::None).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);
    return b;
}
VkPipelineRasterizationLineStateCreateInfoEXT lineState{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_LINE_STATE_CREATE_INFO_EXT};
GraphicsPipelineBuilder Lines(VkLineRasterizationModeEXT mode, float width = 1.0f, uint16_t pattern = 0xFFFFu, uint32_t factor = 1u)
{
    GraphicsPipelineBuilder b = White(VK_PRIMITIVE_TOPOLOGY_LINE_LIST);
    b.SetLineWidth(width);
    if (mode != VK_LINE_RASTERIZATION_MODE_DEFAULT_EXT || pattern != 0xFFFFu) {
        lineState.lineRasterizationMode = mode;
        lineState.stippledLineEnable = pattern != 0xFFFFu;
        lineState.lineStipplePattern = pattern;
        lineState.lineStippleFactor = factor;
        VkPipelineRasterizationStateCreateInfo rs = b.Desc().rasterization;
        rs.pNext = &lineState;
        b.SetRasterizationState(rs);
    }
    return b;
}
std::vector<uint32_t> DrawN(FRG::Test::Canvas& c, const Pipeline& p, const std::vector<float>& d)
{
    const Buffer vb = FRG::Test::VertexBuffer(c, d);
    return FRG::Test::Draw(c, p, [&](VkCommandBuffer cb) { const VkBuffer b = vb.Handle(); const VkDeviceSize z = 0; vkCmdBindVertexBuffers(cb, 0, 1, &b, &z); vkCmdDraw(cb, uint32_t(d.size() / 3), 1, 0, 0); });
}
bool Lit(const std::vector<uint32_t>& px, int x, int y) { return (FRG::Test::At(px, uint32_t(x), uint32_t(y)) & 0xFFFFFFu) != 0u; }
void Print(const char* title, const std::vector<uint32_t>& px)
{
    std::printf("== %s\n", title);
    for (int y = 0; y < int(FRG::Test::kSide); ++y) {
        std::string row = "  ";
        for (int x = 0; x < int(FRG::Test::kSide); ++x) { row += Lit(px, x, y) ? '#' : '.'; row += ' '; }
        std::printf("%s\n", row.c_str());
    }
}
std::vector<float> Segment(Pixel a, Pixel b) { return At({{a.x + 0.5f, a.y + 0.5f, 1.f}, {b.x + 0.5f, b.y + 0.5f, 1.f}}); }
std::vector<Pixel> LitPixels(const std::vector<uint32_t>& px)
{
    std::vector<Pixel> out;
    for (int y = 0; y < int(FRG::Test::kSide); ++y) for (int x = 0; x < int(FRG::Test::kSide); ++x) if (Lit(px, x, y)) out.push_back(Pixel{x, y});
    return out;
}
bool SameSet(std::vector<Pixel> a, std::vector<Pixel> b)
{
    const auto less = [](const Pixel& p, const Pixel& q) { return p.y != q.y ? p.y < q.y : p.x < q.x; };
    std::sort(a.begin(), a.end(), less); std::sort(b.begin(), b.end(), less);
    return a == b;
}
// Whether the line passes exactly between two pixels at the column (x-major) or row (y-major) of p.
bool TieAt(Pixel from, Pixel to, Pixel p)
{
    const long long dx = to.x - from.x, dy = to.y - from.y;
    const bool xMajor = std::llabs(dy) <= std::llabs(dx);
    const long long num = xMajor ? (long long)from.y * dx + (p.x - from.x) * dy : (long long)from.x * dy + (p.y - from.y) * dx;
    const long long den = std::llabs(xMajor ? dx : dy);
    const long long n = xMajor ? (dx > 0 ? num : -num) : (dy > 0 ? num : -num);
    return ((2 * n) % (2 * den) + 2 * den) % (2 * den) == den;
}
// A canvas with the three features, and VK_EXT_line_rasterization's modes when @p lines.
std::unique_ptr<FRG::Test::Canvas> MakeFeatureCanvas(bool on, bool lines)
{
    static VkPhysicalDeviceLineRasterizationFeaturesEXT want{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LINE_RASTERIZATION_FEATURES_EXT};
    want.rectangularLines = want.bresenhamLines = want.stippledBresenhamLines = VK_TRUE;
    return FRG::Test::MakeCanvas(false, [=](DeviceBuilder& b) {
        if (on) b.SetFillModeNonSolid(true).SetWideLines(true).SetLargePoints(true);
        if (lines) b.AddRequiredExtension(VK_EXT_LINE_RASTERIZATION_EXTENSION_NAME).AddExtensionStruct(&want);
    });
}
// The pipeline created with no Build, so no engine check runs: what the driver and the validation layer do with it.
void Raw(FRG::Test::Canvas& c, MemorySink& sink, const GraphicsPipelineBuilder& b, const char* title)
{
    std::vector<ShaderModule> keep; std::vector<VkShaderModule> modules;
    for (const auto& s : b.Desc().stages) { auto m = ShaderModule::Create(c.gpu.device, s.spirv, s.stage); REQUIRE(m); modules.push_back(m->Handle()); keep.push_back(std::move(*m)); }
    VkPipelineLayoutCreateInfo li{}; li.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    VkPipelineLayout layout = VK_NULL_HANDLE; REQUIRE(vkCreatePipelineLayout(c.gpu.device.Handle(), &li, nullptr, &layout) == VK_SUCCESS);
    sink.Clear();
    GraphicsPipelineAssembly a; AssembleGraphicsPipeline(b.Desc(), modules, layout, a);
    VkPipeline p = VK_NULL_HANDLE;
    const VkResult r = vkCreateGraphicsPipelines(c.gpu.device.Handle(), VK_NULL_HANDLE, 1, &a.info, nullptr, &p);
    std::printf("== %s\n  vkCreateGraphicsPipelines returned %s\n", title,
                r == VK_SUCCESS ? "VK_SUCCESS: a pipeline" : (std::string(NameOf(r)) + ", no pipeline").c_str());
    const auto records = sink.Records();                        // a copy: one vector to walk
    bool any = false;
    for (const auto& rec : records) {
        const auto v = rec.message.find("VUID");
        if (v == std::string::npos) continue;
        any = true;
        std::printf("  validation: %s\n", rec.message.substr(v, rec.message.find_first_of(" ])", v) - v).c_str());
    }
    if (!any) std::printf("  validation: nothing\n");
    vkDestroyPipeline(c.gpu.device.Handle(), p, nullptr);
    vkDestroyPipelineLayout(c.gpu.device.Handle(), layout, nullptr);
}
} // namespace

TEST_CASE("Lesson 23 measurements")
{
    FRG_REQUIRE_GPU();
    auto sink = std::make_shared<MemorySink>();
    Log::AddSink(sink);
    {
        auto c = MakeFeatureCanvas(true, true);
        const VkPhysicalDeviceLimits& l = c->gpu.device.Properties().limits;
        std::printf("== the course's GPU: %s\n", c->gpu.device.Properties().deviceName);
        std::printf("  pointSizeRange %g to %g, pointSizeGranularity %g\n", l.pointSizeRange[0], l.pointSizeRange[1], l.pointSizeGranularity);
        std::printf("  lineWidthRange %g to %g, lineWidthGranularity %g, strictLines %s\n", l.lineWidthRange[0], l.lineWidthRange[1],
                    l.lineWidthGranularity, l.strictLines ? "true" : "false");
        auto points = White(VK_PRIMITIVE_TOPOLOGY_POINT_LIST).Build(c->gpu.device); REQUIRE(points);
        Print("points of size 1 at (2.5, 2.5), 3 at (8.5, 3.5), 4 at (4, 10), 5 at (12.5, 11.5)",
              DrawN(*c, *points, At({{2.5f, 2.5f, 1.f}, {8.5f, 3.5f, 3.f}, {4.f, 10.f, 4.f}, {12.5f, 11.5f, 5.f}})));
        Print("a point of size 4 at (8.5, 8.5): the centres of columns 6 and 10, rows 6 and 10, lie on its edges",
              DrawN(*c, *points, At({{8.5f, 8.5f, 4.f}})));
        auto coord = White(VK_PRIMITIVE_TOPOLOGY_POINT_LIST, test23::k_coord_frag).Build(c->gpu.device); REQUIRE(coord);
        const auto px = DrawN(*c, *coord, At({{8.f, 8.f, 4.f}}));
        std::printf("== gl_PointCoord of a size-4 point at (8, 8), as red and green out of 255, pixels 6 to 9\n");
        for (int y = 6; y < 10; ++y) {
            std::string row = "  ";
            for (int x = 6; x < 10; ++x) { char t[16]; const uint32_t v = FRG::Test::At(px, uint32_t(x), uint32_t(y)); std::snprintf(t, sizeof t, "(%3u, %3u) ", v & 0xFFu, (v >> 8) & 0xFFu); row += t; }
            std::printf("%s\n", row.c_str());
        }
        auto lineMode = White(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).SetPolygonMode(PolygonMode::Line).Build(c->gpu.device); REQUIRE(lineMode);
        const auto tri = At({{2.5f, 2.5f, 1.f}, {13.5f, 2.5f, 1.f}, {2.5f, 13.5f, 1.f}});
        Print("polygon mode LINE: the triangle (2.5, 2.5), (13.5, 2.5), (2.5, 13.5)", DrawN(*c, *lineMode, tri));
        auto pointMode = White(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).SetPolygonMode(PolygonMode::Point).Build(c->gpu.device); REQUIRE(pointMode);
        Print("polygon mode POINT: the same triangle", DrawN(*c, *pointMode, tri));
        {
            // Two triangles sharing an edge, polygon mode LINE, each pixel adding a quarter of white: 1 where one edge
            // was drawn, 2 where two were.
            const std::string temp = (std::filesystem::temp_directory_path() / "frg_measure23_quarter.frag").string(); const char* path = temp.c_str();
            if (FILE* f = std::fopen(path, "w")) {
                std::fputs("#version 450\nlayout(location = 0) out vec4 outColour;\nvoid main() { outColour = vec4(0.25); }\n", f);
                std::fclose(f);
            }
            GraphicsPipelineBuilder b;
            b.AddShader(std::span<const uint32_t>(test23::k_sized_vert), ShaderStage::Vertex).AddShader(std::filesystem::path(path))
             .AddVertexBinding(0u, 12u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32_SFLOAT, 0u).AddVertexAttribute(1u, 0u, VK_FORMAT_R32_SFLOAT, 8u)
             .SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).SetCullMode(CullMode::None).SetPolygonMode(PolygonMode::Line)
             .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM, BlendMode::Additive);
            auto p = b.Build(c->gpu.device); REQUIRE(p);
            const auto quad = DrawN(*c, *p, At({{2.5f, 2.5f, 1.f}, {13.5f, 2.5f, 1.f}, {2.5f, 13.5f, 1.f},
                                                {13.5f, 2.5f, 1.f}, {13.5f, 13.5f, 1.f}, {2.5f, 13.5f, 1.f}}));
            std::printf("== polygon mode LINE, two triangles sharing the edge (13.5, 2.5) to (2.5, 13.5), each pixel adding 0.25:\n"
                        "   1 where one edge was drawn, 2 where two were\n");
            for (int y = 0; y < int(FRG::Test::kSide); ++y) {
                std::string row = "  ";
                for (int x = 0; x < int(FRG::Test::kSide); ++x) {
                    const uint32_t r = FRG::Test::At(quad, uint32_t(x), uint32_t(y)) & 0xFFu;
                    row += r == 0 ? '.' : r < 96 ? '1' : r < 160 ? '2' : '3'; row += ' ';
                }
                std::printf("%s\n", row.c_str());
            }
            std::remove(path);
        }
        const auto seg = Segment(Pixel{0, 1}, Pixel{15, 9});
        auto def = Lines(VK_LINE_RASTERIZATION_MODE_DEFAULT_EXT).Build(c->gpu.device); REQUIRE(def);
        Print("a line from the centre of pixel (0, 1) to the centre of (15, 9), default mode", DrawN(*c, *def, seg));
        auto bres = Lines(VK_LINE_RASTERIZATION_MODE_BRESENHAM_EXT).Build(c->gpu.device); REQUIRE(bres);
        Print("the same line, Bresenham mode", DrawN(*c, *bres, seg));
        auto wide = Lines(VK_LINE_RASTERIZATION_MODE_DEFAULT_EXT, 3.0f).Build(c->gpu.device); REQUIRE(wide);
        Print("the same line, default mode, width 3", DrawN(*c, *wide, seg));
        auto wideB = Lines(VK_LINE_RASTERIZATION_MODE_BRESENHAM_EXT, 3.0f).Build(c->gpu.device); REQUIRE(wideB);
        Print("the same line, Bresenham mode, width 3", DrawN(*c, *wideB, seg));
        auto st1 = Lines(VK_LINE_RASTERIZATION_MODE_BRESENHAM_EXT, 1.0f, 0x0F0Fu, 1u).Build(c->gpu.device); REQUIRE(st1);
        const auto flat = Segment(Pixel{0, 4}, Pixel{15, 4});
        auto p1 = DrawN(*c, *st1, flat);
        auto st2 = Lines(VK_LINE_RASTERIZATION_MODE_BRESENHAM_EXT, 1.0f, 0x0003u, 2u).Build(c->gpu.device); REQUIRE(st2);
        auto p2 = DrawN(*c, *st2, flat);
        std::printf("== a Bresenham line from the centre of (0, 4) to (15, 4), stippled: row 4 only\n");
        std::string r1 = "  pattern 0x0F0F, factor 1:  ", r2 = "  pattern 0x0003, factor 2:  ";
        for (int x = 0; x < 16; ++x) { r1 += Lit(p1, x, 4) ? "# " : ". "; r2 += Lit(p2, x, 4) ? "# " : ". "; }
        std::printf("%s\n%s\n", r1.c_str(), r2.c_str());
        // 400 lines between pixel centres, chosen by a fixed sequence, drawn in Bresenham mode and compared with the rule.
        uint32_t seed = 23u, same = 0u, differ = 0u, tiesOnly = 0u, allowed = 0u;
        const auto next = [&]() { seed = seed * 1664525u + 1013904223u; return int((seed >> 16) % 16u); };
        for (int k = 0; k < 400; ++k) {
            Pixel a{next(), next()}, b{next(), next()};
            if (a == b) { --k; continue; }
            const auto drawn = LitPixels(DrawN(*c, *bres, Segment(a, b)));
            const auto rule = BresenhamLine(a, b);
            if (CheckBresenhamLine(a, b, drawn).empty()) ++allowed;
            if (SameSet(drawn, rule)) { ++same; continue; }
            ++differ;
            bool onlyTies = true;
            for (const Pixel& p : drawn) if (std::find(rule.begin(), rule.end(), p) == rule.end() && !TieAt(a, b, p)) onlyTies = false;
            for (const Pixel& p : rule) if (std::find(drawn.begin(), drawn.end(), p) == drawn.end() && !TieAt(a, b, p)) onlyTies = false;
            if (onlyTies) ++tiesOnly;
            if (differ <= 2) {
                std::string g, w;
                for (const Pixel& p : drawn) if (std::find(rule.begin(), rule.end(), p) == rule.end()) g += " (" + std::to_string(p.x) + ", " + std::to_string(p.y) + ")";
                for (const Pixel& p : rule) if (std::find(drawn.begin(), drawn.end(), p) == drawn.end()) w += " (" + std::to_string(p.x) + ", " + std::to_string(p.y) + ")";
                std::printf("== (%d, %d) to (%d, %d): the GPU drew%s, the rule makes%s\n", a.x, a.y, b.x, b.y, g.c_str(), w.c_str());
            }
        }
        std::printf("== 400 Bresenham lines between pixel centres\n  the same pixels as BresenhamLine: %u\n  different: %u, of which differ only at ties: %u\n"
                    "  within the specification's limits (CheckBresenhamLine finds nothing): %u\n", same, differ, tiesOnly, allowed);
    }
    {
        auto c = MakeFeatureCanvas(false, false);
        // The tests' own messenger stops every call the layer reports (GpuDevice.hpp, StopReportedCalls). Here the point is
        // what the driver does when it is handed the call, so it is switched off; the layer still reports, to the sink.
        c->gpu.stop = FRG::Test::StopReportedCalls();
        Raw(*c, *sink, White(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).SetPolygonMode(PolygonMode::Line), "polygon mode LINE on a device without fillModeNonSolid, created without Build");
        Raw(*c, *sink, White(VK_PRIMITIVE_TOPOLOGY_LINE_LIST).SetLineWidth(3.0f), "a line width of 3 on a device without wideLines, created without Build");
        auto points = White(VK_PRIMITIVE_TOPOLOGY_POINT_LIST).Build(c->gpu.device); REQUIRE(points);
        sink->Clear();
        Print("a point of size 4 at (8, 8) on a device without largePoints", DrawN(*c, *points, At({{8.f, 8.f, 4.f}})));
        const auto records = sink->Records();
        const bool any = std::any_of(records.begin(), records.end(), [](const auto& rec) { return rec.message.find("VUID") != std::string::npos; });
        std::printf("  validation: %s\n", any ? "a message" : "nothing");
        {
            // A point list whose vertex shader does not write gl_PointSize.
            const std::string temp = (std::filesystem::temp_directory_path() / "frg_measure23_nosize.vert").string(); const char* path = temp.c_str();
            if (FILE* f = std::fopen(path, "w")) {
                std::fputs("#version 450\nlayout(location = 0) in vec2 position;\nlayout(location = 1) in float size;\n"
                           "void main() { gl_Position = vec4(position, 0.0, 1.0); }\n", f);
                std::fclose(f);
            }
            GraphicsPipelineBuilder b;
            b.AddShader(std::filesystem::path(path)).AddShader(std::span<const uint32_t>(test23::k_white_frag), ShaderStage::Fragment)
             .AddVertexBinding(0u, 12u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32_SFLOAT, 0u).AddVertexAttribute(1u, 0u, VK_FORMAT_R32_SFLOAT, 8u)
             .SetTopology(VK_PRIMITIVE_TOPOLOGY_POINT_LIST).SetCullMode(CullMode::None).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);
            sink->Clear();
            auto p = b.Build(c->gpu.device);
            std::printf("== a point list whose vertex shader does not write gl_PointSize\n  Build: %s\n", p ? "a pipeline" : "an error");
            const auto records = sink->Records();
            bool any = false;
            for (const auto& rec : records) {
                const auto v = rec.message.find("VUID");
                if (v == std::string::npos) continue;
                any = true;
                std::printf("  validation: %s\n", rec.message.substr(v, rec.message.find_first_of(" ])", v) - v).c_str());
            }
            if (!any) std::printf("  validation: nothing\n");
            std::remove(path);
        }
        auto refused = White(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).SetPolygonMode(PolygonMode::Line).SetLineWidth(3.0f).Build(c->gpu.device);
        std::printf("== FRG's Build of polygon mode LINE, width 3, on that device\n");
        std::string d = refused ? std::string("built") : refused.GetError().Detail();
        size_t at = 0; while (at < d.size()) { const size_t nl = d.find('\n', at); std::printf("  %s\n", d.substr(at, nl == std::string::npos ? std::string::npos : nl - at).c_str()); if (nl == std::string::npos) break; at = nl + 1; }
        {
            // Step 6: polygon mode POINT takes its size from gl_PointSize where this property is true (VK_KHR_maintenance5,
            // core in Vulkan 1.4). Asked only of a device that knows the structure.
            const uint32_t api = c->gpu.device.Properties().apiVersion;
            if (VK_API_VERSION_MAJOR(api) > 1 || VK_API_VERSION_MINOR(api) >= 4) {
                VkPhysicalDeviceMaintenance5PropertiesKHR m5{};
                m5.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_5_PROPERTIES_KHR;
                VkPhysicalDeviceProperties2 p2{};
                p2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
                p2.pNext = &m5;
                vkGetPhysicalDeviceProperties2(c->gpu.device.PhysicalHandle(), &p2);
                std::printf("== polygonModePointSize: %s\n", m5.polygonModePointSize ? "true" : "false");
            } else {
                std::printf("== polygonModePointSize: not asked (a Vulkan %u.%u device)\n", VK_API_VERSION_MAJOR(api), VK_API_VERSION_MINOR(api));
            }
        }
        {
            // Steps 1 and 7 under the tests: the tests' own messenger back on (as MakeGpu makes it), the same three calls.
            c->gpu.stop = FRG::Test::StopReportedCalls(c->gpu.instance.Handle());
            std::printf("== the same three calls with the tests' call-stopping messenger back on\n");
            Raw(*c, *sink, White(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).SetPolygonMode(PolygonMode::Line), "polygon mode LINE, created without Build");
            Raw(*c, *sink, White(VK_PRIMITIVE_TOPOLOGY_LINE_LIST).SetLineWidth(3.0f), "a line width of 3, created without Build");
            const std::string temp = (std::filesystem::temp_directory_path() / "frg_measure23_nosize2.vert").string(); const char* path = temp.c_str();
            if (FILE* f = std::fopen(path, "w")) {
                std::fputs("#version 450\nlayout(location = 0) in vec2 position;\nlayout(location = 1) in float size;\n"
                           "void main() { gl_Position = vec4(position, 0.0, 1.0); }\n", f);
                std::fclose(f);
            }
            GraphicsPipelineBuilder b;
            b.AddShader(std::filesystem::path(path)).AddShader(std::span<const uint32_t>(test23::k_white_frag), ShaderStage::Fragment)
             .AddVertexBinding(0u, 12u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32_SFLOAT, 0u).AddVertexAttribute(1u, 0u, VK_FORMAT_R32_SFLOAT, 8u)
             .SetTopology(VK_PRIMITIVE_TOPOLOGY_POINT_LIST).SetCullMode(CullMode::None).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);
            sink->Clear();
            auto p = b.Build(c->gpu.device);
            const std::string built = p ? std::string("a pipeline") : "an error: " + p.GetError().Detail();
            std::printf("== a point list whose vertex shader does not write gl_PointSize\n  Build: %s\n", built.c_str());
            for (const auto& rec : sink->Records()) {
                const auto v = rec.message.find("VUID");
                if (v != std::string::npos)
                    std::printf("  validation: %s\n", rec.message.substr(v, rec.message.find_first_of(" ])", v) - v).c_str());
            }
            std::remove(path);
        }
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
