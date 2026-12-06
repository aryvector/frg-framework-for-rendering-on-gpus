// Lesson 22's measurements on the course's GPU, built against the reference engine (make.py): what four draws look
// like, pixel by pixel, as letters (R red, G green, B blue, W white, Y yellow, . nothing), and what the validation layer
// says about primitive restart with a triangle list. The canvas is the tests' own (GpuCanvas.hpp).
// It needs the reference engine, which is not in your copy; its output is make.out.
#include "TestSupport.hpp"
#include "GpuCanvas.hpp"
#include "Test22Spirv.hpp"
#include <Core/VkNames.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Rasterizer/PrimitiveAssembly.hpp>
#include <algorithm>
#include <cstdio>
#include <memory>
#include <span>
#include <string>
#include <vector>
using namespace FRG::Core;
using namespace FRG::Resources;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;

namespace {
const float kColour[5][3] = {{1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, {1.f, 1.f, 1.f}, {1.f, 1.f, 0.f}};
std::vector<float> Vertices(const std::vector<std::pair<float, float>>& positions)
{
    std::vector<float> data;
    for (size_t i = 0; i < positions.size(); ++i)
        data.insert(data.end(), {positions[i].first, positions[i].second, kColour[i % 5][0], kColour[i % 5][1], kColour[i % 5][2]});
    return data;
}
GraphicsPipelineBuilder Flat(VkPrimitiveTopology topology)
{
    GraphicsPipelineBuilder b;
    b.AddShader(std::span<const uint32_t>(test22::k_flat_vert), ShaderStage::Vertex)
     .AddShader(std::span<const uint32_t>(test22::k_flat_frag), ShaderStage::Fragment)
     .AddVertexBinding(0u, 20u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32_SFLOAT, 0u).AddVertexAttribute(1u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 8u)
     .SetTopology(topology).SetCullMode(CullMode::None).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);
    return b;
}
char Letter(uint32_t v)
{
    const uint32_t r = v & 0xFFu, g = (v >> 8) & 0xFFu, b = (v >> 16) & 0xFFu;
    if (!r && !g && !b) return '.';
    if (r && g && b) return 'W';
    if (r && g) return 'Y';
    return r ? 'R' : g ? 'G' : 'B';
}
void Print(const char* title, const char* note, const std::vector<uint32_t>& px)
{
    std::printf("== %s\n", title);
    if (*note) std::printf("   %s\n", note);
    for (uint32_t y = 0; y < FRG::Test::kSide; ++y) {
        std::string row = "  ";
        for (uint32_t x = 0; x < FRG::Test::kSide; ++x) { row += Letter(FRG::Test::At(px, x, y)); row += ' '; }
        std::printf("%s\n", row.c_str());
    }
}
// Text in lines of at most 80 characters after a four-space indent, broken at spaces.
void Wrapped(const std::string& text)
{
    for (size_t at = 0; at < text.size();) {
        size_t end = std::min(text.size(), at + 80u);
        if (end < text.size()) { const size_t space = text.rfind(' ', end); if (space != std::string::npos && space > at) end = space; }
        std::printf("    %s\n", text.substr(at, end - at).c_str());
        at = end < text.size() && text[end] == ' ' ? end + 1 : end;
    }
}
std::vector<uint32_t> DrawVertices(FRG::Test::Canvas& c, const Pipeline& p, const Buffer& vb, uint32_t count)
{
    return FRG::Test::Draw(c, p, [&](VkCommandBuffer cb) {
        const VkBuffer b = vb.Handle(); const VkDeviceSize zero = 0u;
        vkCmdBindVertexBuffers(cb, 0u, 1u, &b, &zero);
        vkCmdDraw(cb, count, 1u, 0u, 0u);
    });
}
} // namespace

TEST_CASE("Lesson 22 measurements")
{
    FRG_REQUIRE_GPU();
    auto sink = std::make_shared<MemorySink>();
    Log::AddSink(sink);
    auto canvas = FRG::Test::MakeCanvas();
    {
        // What this run used, so the page can say which layer and which GPU drew and said what follows.
        std::printf("== this run\n");
        uint32_t layerCount = 0u;
        vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
        std::vector<VkLayerProperties> layers(layerCount);
        vkEnumerateInstanceLayerProperties(&layerCount, layers.data());
        for (const VkLayerProperties& l : layers)
            if (std::string(l.layerName) == "VK_LAYER_KHRONOS_validation")
                std::printf("  the validation layer: %s %u.%u.%u\n", l.layerName, VK_API_VERSION_MAJOR(l.specVersion),
                            VK_API_VERSION_MINOR(l.specVersion), VK_API_VERSION_PATCH(l.specVersion));
        VkPhysicalDeviceProperties gpu{};
        vkGetPhysicalDeviceProperties(canvas->gpu.device.PhysicalHandle(), &gpu);
        std::printf("  the GPU: %s, Vulkan %u.%u.%u, %s\n", gpu.deviceName, VK_API_VERSION_MAJOR(gpu.apiVersion),
                    VK_API_VERSION_MINOR(gpu.apiVersion), VK_API_VERSION_PATCH(gpu.apiVersion),
                    gpu.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU ? "VK_PHYSICAL_DEVICE_TYPE_CPU" : "not a CPU device");
    }
    const std::vector<std::pair<float, float>> quad{{-1.f, -1.f}, {1.f, -1.f}, {-1.f, 1.f}, {1.f, 1.f}};
    {
        const Buffer vb = FRG::Test::VertexBuffer(*canvas, Vertices(quad));
        auto strip = Flat(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP).SetCullMode(CullMode::Back).SetFrontFace(FrontFace::Clockwise).Build(canvas->gpu.device);
        REQUIRE(strip);
        Print("a strip of 4 vertices (red, green, blue, white), back faces culled", "clockwise in front", DrawVertices(*canvas, *strip, vb, 4u));
    }
    {
        // The same two triangles as a list, each in plain order: 0 1 2 and 1 2 3, colours as the strip's provoking vertices.
        const std::vector<std::pair<float, float>> plain{quad[0], quad[1], quad[2], quad[1], quad[2], quad[3]};
        std::vector<float> data = Vertices(plain);
        for (int k = 0; k < 3; ++k) data[3 * 5 + 2 + k] = data[4 * 5 + 2 + k] = data[5 * 5 + 2 + k] = kColour[1][k];   // triangle 2: green
        for (int k = 0; k < 3; ++k) data[0 * 5 + 2 + k] = data[1 * 5 + 2 + k] = data[2 * 5 + 2 + k] = kColour[0][k];   // triangle 1: red
        const Buffer vb = FRG::Test::VertexBuffer(*canvas, data);
        auto list = Flat(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).SetCullMode(CullMode::Back).SetFrontFace(FrontFace::Clockwise).Build(canvas->gpu.device);
        REQUIRE(list);
        Print("the same two triangles as a list in plain order, 0 1 2 then 1 2 3", "back faces culled", DrawVertices(*canvas, *list, vb, 6u));
    }
    {
        const Buffer vb = FRG::Test::VertexBuffer(*canvas, Vertices({{0.f, 0.f}, {-1.f, -1.f}, {1.f, -1.f}, {1.f, 1.f}, {-1.f, 1.f}}));
        auto fan = Flat(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN).Build(canvas->gpu.device);
        REQUIRE(fan);
        Print("a fan of 5 vertices: the centre, then the corners clockwise from the top-left",
              "red, then green, blue, white and yellow", DrawVertices(*canvas, *fan, vb, 5u));
    }
    {
        // Whether the GPU offers VK_EXT_provoking_vertex, and its last-vertex rule; the engine enables neither.
        const VkPhysicalDevice physical = canvas->gpu.device.PhysicalHandle();
        uint32_t n = 0;
        vkEnumerateDeviceExtensionProperties(physical, nullptr, &n, nullptr);
        std::vector<VkExtensionProperties> all(n);
        vkEnumerateDeviceExtensionProperties(physical, nullptr, &n, all.data());
        uint32_t revision = 0;
        for (const auto& e : all) if (std::string(e.extensionName) == VK_EXT_PROVOKING_VERTEX_EXTENSION_NAME) revision = e.specVersion;
        VkPhysicalDeviceProvokingVertexFeaturesEXT pv{};
        pv.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROVOKING_VERTEX_FEATURES_EXT;
        VkPhysicalDeviceFeatures2 f{};
        f.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        if (revision) f.pNext = &pv;
        vkGetPhysicalDeviceFeatures2(physical, &f);
        std::printf("== %s on this GPU\n", VK_EXT_PROVOKING_VERTEX_EXTENSION_NAME);
        if (revision) std::printf("  offered, revision %u; provokingVertexLast: %s\n", revision, pv.provokingVertexLast ? "VK_TRUE" : "VK_FALSE");
        else std::printf("  not offered\n");
    }
    {
        const Buffer vb = FRG::Test::VertexBuffer(*canvas, Vertices({{-1.f, -1.f}, {-0.25f, -1.f}, {-1.f, 1.f}, {-0.25f, 1.f},
                                                                {0.25f, -1.f}, {1.f, -1.f}, {0.25f, 1.f}, {1.f, 1.f}}));
        const std::vector<uint16_t> idx{0u, 1u, 2u, 3u, 0xFFFFu, 4u, 5u, 6u, 7u};
        const Buffer ib = FRG::Test::IndexBuffer16(*canvas, idx);
        auto strip = Flat(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP).SetPrimitiveRestart(true).Build(canvas->gpu.device);
        REQUIRE(strip);
        const auto px = FRG::Test::Draw(*canvas, *strip, [&](VkCommandBuffer cb) {
            const VkBuffer b = vb.Handle(); const VkDeviceSize zero = 0u;
            vkCmdBindVertexBuffers(cb, 0u, 1u, &b, &zero);
            vkCmdBindIndexBuffer(cb, ib.Handle(), 0u, VK_INDEX_TYPE_UINT16);
            vkCmdDrawIndexed(cb, uint32_t(idx.size()), 1u, 0u, 0, 0u);
        });
        Print("indices 0 1 2 3 0xFFFF 4 5 6 7, 16-bit, one indexed strip", "primitive restart on", px);
    }
    std::printf("== a triangle list, restart on, without Build (which would refuse it); the tests' messenger (VK_TRUE) on\n");
    {
        auto b = Flat(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).SetPrimitiveRestart(true);
        const auto problems = b.Validate();
        const std::string said = problems.empty() ? std::string("nothing") : problems[0];
        std::printf("  Validate:\n");
        Wrapped(said);
        std::vector<ShaderModule> keep;
        std::vector<VkShaderModule> modules;
        for (const auto& s : b.Desc().stages) { auto m = ShaderModule::Create(canvas->gpu.device, s.spirv, s.stage); REQUIRE(m); modules.push_back(m->Handle()); keep.push_back(std::move(*m)); }
        VkPipelineLayoutCreateInfo li{}; li.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        VkPipelineLayout layout = VK_NULL_HANDLE; REQUIRE(vkCreatePipelineLayout(canvas->gpu.device.Handle(), &li, nullptr, &layout) == VK_SUCCESS);
        sink->Clear();
        GraphicsPipelineAssembly a; AssembleGraphicsPipeline(b.Desc(), modules, layout, a);
        VkPipeline p = VK_NULL_HANDLE;
        const VkResult r = vkCreateGraphicsPipelines(canvas->gpu.device.Handle(), VK_NULL_HANDLE, 1, &a.info, nullptr, &p);
        std::printf("  vkCreateGraphicsPipelines returned %s, %s\n", std::string(FRG::Core::NameOf(r)).c_str(),
                    p != VK_NULL_HANDLE ? "and a pipeline" : "and no pipeline");
        for (const auto& rec : sink->Records()) {
            // Layer 1.4.357 breaks its messages into lines, and puts the specification's sentence (with its URL, which
            // holds the VUID again) on a line of its own: line breaks become spaces, runs of spaces one; the VUID is the first
            // one in the message, and the text printed is cut where that sentence starts.
            std::string text;
            for (const char c : rec.message) {
                const char d = (c == '\n' || c == '\r' || c == '\t') ? ' ' : c;
                if (d == ' ' && (text.empty() || text.back() == ' ')) continue;
                text += d;
            }
            const auto v = text.find("VUID-");
            if (v == std::string::npos) continue;
            std::printf("  validation: %s\n", text.substr(v, text.find_first_of(" ]()[:,#", v) - v).c_str());
            const auto spec = text.find("The Vulkan spec states"); if (spec != std::string::npos) text = text.substr(0, spec);
            while (!text.empty() && text.back() == ' ') text.pop_back();
            const auto call = text.find("vkCreateGraphicsPipelines():");
            Wrapped(text.substr(call == std::string::npos ? 0 : call));
        }
        vkDestroyPipeline(canvas->gpu.device.Handle(), p, nullptr);
        // The same call with only FRG's own messenger, whose callback returns VK_FALSE: the tests' messenger, whose VK_TRUE
        // makes the layer skip a call it reports, is dropped first. The layer then reports, and the call goes on to the driver.
        canvas->gpu.stop = FRG::Test::StopReportedCalls();
        sink->Clear();
        VkPipeline q = VK_NULL_HANDLE;
        const VkResult r2 = vkCreateGraphicsPipelines(canvas->gpu.device.Handle(), VK_NULL_HANDLE, 1, &a.info, nullptr, &q);
        std::printf("== the same call with only FRG's own messenger (VK_FALSE)\n");
        std::printf("  vkCreateGraphicsPipelines returned %s, %s\n", std::string(FRG::Core::NameOf(r2)).c_str(),
                    q != VK_NULL_HANDLE ? "and a pipeline" : "and no pipeline");
        for (const auto& rec : sink->Records()) {
            const auto v = rec.message.find("VUID-");
            if (v != std::string::npos)
                std::printf("  validation: %s\n", rec.message.substr(v, rec.message.find_first_of(" ]()[:,#\n", v) - v).c_str());
        }
        vkDestroyPipeline(canvas->gpu.device.Handle(), q, nullptr);
        vkDestroyPipelineLayout(canvas->gpu.device.Handle(), layout, nullptr);
    }
    Log::Reset();
}
