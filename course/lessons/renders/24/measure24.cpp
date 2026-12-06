// Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
// Lesson 24's measurements on the course's GPU (make.out), built with cl against the reference engine: what clipping, the
// viewport and depth clamp do, read back as pixels (# lit, . not) and as depth values. The canvas is the tests' own
// (GpuCanvas.hpp), with a depth image this program makes readable itself.
#include "TestSupport.hpp"
#include "GpuCanvas.hpp"
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <array>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <vector>
using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;

namespace {
const std::string kDir = "MAINTAINERS/generators/test24/";
VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};

GraphicsPipelineBuilder Pipe(const char* vert, bool depth)
{
    GraphicsPipelineBuilder b;
    b.AddShader(std::filesystem::path(kDir + vert)).AddShader(std::filesystem::path(kDir + "white.frag"))
     .AddVertexBinding(0u, 20u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32A32_SFLOAT, 0u)
     .SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).SetCullMode(CullMode::None).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);
    if (std::string(vert) != "pos4.vert") b.AddVertexAttribute(1u, 0u, VK_FORMAT_R32_SFLOAT, 16u);
    if (depth) b.SetDepthFormat(VK_FORMAT_D32_SFLOAT).SetDepthTest(true, VK_COMPARE_OP_ALWAYS);
    return b;
}

// A canvas whose depth image is D32_SFLOAT and can be copied out.
struct DepthCanvas
{
    std::unique_ptr<FRG::Test::Canvas> c;
    VkImage depth{VK_NULL_HANDLE};
    VkImageView view{VK_NULL_HANDLE};
    Allocation memory;
    ~DepthCanvas()
    {
        vkDestroyImageView(c->gpu.device.Handle(), view, nullptr);
        vkDestroyImage(c->gpu.device.Handle(), depth, nullptr);
        if (memory.IsValid()) c->allocator->Free(memory);
    }
};
std::unique_ptr<DepthCanvas> MakeDepthCanvas(bool withFeatures)
{
    auto d = std::make_unique<DepthCanvas>();
    d->c = FRG::Test::MakeCanvas(false, [&](DeviceBuilder& b) {
        if (!withFeatures) return;
        features.features.depthClamp = features.features.shaderClipDistance = features.features.shaderCullDistance = VK_TRUE;
        b.AddExtensionStruct(&features);
    });
    FRG::Test::MakeImage(*d->c, VK_FORMAT_D32_SFLOAT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                    VK_IMAGE_ASPECT_DEPTH_BIT, d->depth, d->view, d->memory);
    return d;
}

struct Picture { std::vector<uint32_t> colour; std::vector<float> depth; };
// Clears colour to black and depth to 0.5, draws, and reads both back.
Picture Draw(DepthCanvas& d, const Pipeline& p, const std::vector<float>& data, const VkViewport& vp)
{
    FRG::Test::Canvas& c = *d.c;
    const Buffer vb = FRG::Test::VertexBuffer(c, data);
    auto rb = BufferBuilder().SetSize(FRG::Test::kSide * FRG::Test::kSide * 4u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT)
                  .SetMemory(MemoryUsage::HostCached).Build(c.gpu.device, *c.allocator);
    REQUIRE(rb);
    auto ran = ImmediateSubmit(c.gpu.device, *c.pool, [&](VkCommandBuffer cb) {
        FRG::Test::Transition(cb, c.color, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        FRG::Test::Transition(cb, d.depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        ca.imageView = c.colorView; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingAttachmentInfo da{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        da.imageView = d.view; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_STORE; da.clearValue.depthStencil = {0.5f, 0u};
        VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
        ri.renderArea = {{0, 0}, {FRG::Test::kSide, FRG::Test::kSide}}; ri.layerCount = 1u; ri.colorAttachmentCount = 1u;
        ri.pColorAttachments = &ca; ri.pDepthAttachment = &da;
        vkCmdBeginRendering(cb, &ri);
        p.Bind(cb);
        vkCmdSetViewport(cb, 0u, 1u, &vp);
        const VkRect2D sc{{0, 0}, {FRG::Test::kSide, FRG::Test::kSide}};
        vkCmdSetScissor(cb, 0u, 1u, &sc);
        const VkBuffer b = vb.Handle(); const VkDeviceSize zero = 0u;
        vkCmdBindVertexBuffers(cb, 0u, 1u, &b, &zero);
        vkCmdDraw(cb, uint32_t(data.size() / 5u), 1u, 0u, 0u);
        vkCmdEndRendering(cb);
        FRG::Test::Transition(cb, c.color, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        FRG::Test::Transition(cb, d.depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        region.imageExtent = {FRG::Test::kSide, FRG::Test::kSide, 1u};
        vkCmdCopyImageToBuffer(cb, c.color, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, c.readback->Handle(), 1u, &region);
        region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
        vkCmdCopyImageToBuffer(cb, d.depth, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb->Handle(), 1u, &region);
    });
    REQUIRE(ran);
    const auto* px = static_cast<const uint32_t*>(c.readback->MappedData());
    const auto* z = static_cast<const float*>(rb->MappedData());
    return Picture{std::vector<uint32_t>(px, px + FRG::Test::kSide * FRG::Test::kSide), std::vector<float>(z, z + FRG::Test::kSide * FRG::Test::kSide)};
}
bool Lit(const Picture& p, uint32_t x, uint32_t y) { return (FRG::Test::At(p.colour, x, y) & 0xFFFFFFu) != 0u; }
void Print(const char* title, const Picture& p)
{
    std::printf("== %s\n", title);
    for (uint32_t y = 0; y < FRG::Test::kSide; ++y) {
        std::string row = "  ";
        for (uint32_t x = 0; x < FRG::Test::kSide; ++x) { row += Lit(p, x, y) ? '#' : '.'; row += ' '; }
        std::printf("%s\n", row.c_str());
    }
}
void PrintDepthRow(const char* title, const Picture& p)
{
    std::printf("== %s\n  depth, row 8:", title);
    for (uint32_t x = 0; x < FRG::Test::kSide; ++x) std::printf(x % 8 == 0 && x ? "\n               %.3f" : " %.3f", p.depth[8u * FRG::Test::kSide + x]);
    std::printf("\n");
}
// x, y, z, w and the clip or cull distance of each vertex.
std::vector<float> Vertices(const std::vector<std::array<float, 5>>& v)
{
    std::vector<float> d;
    for (const auto& a : v) d.insert(d.end(), a.begin(), a.end());
    return d;
}
// Two triangles covering the canvas, depth z = 0.5 + x in normalised device coordinates: -0.5 at the left, 1.5 at the right.
const std::vector<float> kRamp = Vertices({{-1, -1, -0.5f, 1, 0}, {1, -1, 1.5f, 1, 0}, {-1, 1, -0.5f, 1, 0},
                                           {1, -1, 1.5f, 1, 0}, {1, 1, 1.5f, 1, 0}, {-1, 1, -0.5f, 1, 0}});
const VkViewport kFull{0.f, 0.f, 16.f, 16.f, 0.f, 1.f};
} // namespace

TEST_CASE("Lesson 24 measurements")
{
    FRG_REQUIRE_GPU();
    auto sink = std::make_shared<MemorySink>();
    Log::AddSink(sink);
    auto d = MakeDepthCanvas(true);
    const VkPhysicalDeviceLimits& l = d->c->gpu.device.Properties().limits;
    std::printf("== the course's GPU: %s\n", d->c->gpu.device.Properties().deviceName);
    std::printf("  maxViewportDimensions %u by %u, viewportBoundsRange %g to %g, subPixelPrecisionBits %u\n", l.maxViewportDimensions[0],
                l.maxViewportDimensions[1], l.viewportBoundsRange[0], l.viewportBoundsRange[1], l.subPixelPrecisionBits);
    std::printf("  maxClipDistances %u, maxCullDistances %u, maxCombinedClipAndCullDistances %u\n", l.maxClipDistances,
                l.maxCullDistances, l.maxCombinedClipAndCullDistances);
    auto plain = Pipe("pos4.vert", true).Build(d->c->gpu.device); REQUIRE(plain);
    auto clamped = Pipe("pos4.vert", true).SetDepthClamp(true).Build(d->c->gpu.device); REQUIRE(clamped);
    {
        const Picture a = Draw(*d, *plain, kRamp, kFull);
        Print("two triangles over the canvas, depth -0.5 at the left edge to 1.5 at the right, depth clamp off", a);
        PrintDepthRow("the same, read from the depth buffer (0.500 is the clear value: nothing drawn there)", a);
        PrintDepthRow("the same, depth clamp on", Draw(*d, *clamped, kRamp, kFull));
        const VkViewport half{0.f, 0.f, 16.f, 16.f, 0.25f, 0.75f};
        PrintDepthRow("viewport depth range 0.25 to 0.75, clamp off", Draw(*d, *plain, kRamp, half));
        PrintDepthRow("viewport depth range 0.25 to 0.75, clamp on", Draw(*d, *clamped, kRamp, half));
        const VkViewport reversed{0.f, 0.f, 16.f, 16.f, 1.f, 0.f};
        PrintDepthRow("viewport depth range 1 to 0 (minDepth 1, maxDepth 0), clamp on", Draw(*d, *clamped, kRamp, reversed));
    }
    {
        // A triangle in the top half, drawn with a normal viewport and with a flipped one.
        const auto top = Vertices({{-1, -1, 0.5f, 1, 0}, {1, -1, 0.5f, 1, 0}, {-1, 0, 0.5f, 1, 0}});
        Print("a triangle with y from -1 to 0, the usual viewport (y 0, height 16)", Draw(*d, *plain, top, kFull));
        const VkViewport flipped{0.f, 16.f, 16.f, -16.f, 0.f, 1.f};
        Print("the same triangle, viewport y 16, height -16", Draw(*d, *plain, top, flipped));
    }
    {
        // One vertex far outside the view volume: the triangle is drawn as if the canvas were a window onto it.
        const auto far = Vertices({{-100, -1, 0.5f, 1, 0}, {1, -1, 0.5f, 1, 0}, {-1, 1, 0.5f, 1, 0}});
        Print("one vertex at (-100, -1), the others at (1, -1) and (-1, 1)", Draw(*d, *plain, far, kFull));
    }
    {
        // The canvas covered, each vertex's distance x + 0.25: -0.75 on the left, 1.25 on the right.
        const auto quad = Vertices({{-1, -1, 0.5f, 1, -0.75f}, {1, -1, 0.5f, 1, 1.25f}, {-1, 1, 0.5f, 1, -0.75f},
                                    {1, -1, 0.5f, 1, 1.25f}, {1, 1, 0.5f, 1, 1.25f}, {-1, 1, 0.5f, 1, -0.75f}});
        auto clip = Pipe("clip.vert", true).Build(d->c->gpu.device); REQUIRE(clip);
        Print("gl_ClipDistance[0] = x + 0.25 at each vertex (-0.75 at the left, 1.25 at the right)",
              Draw(*d, *clip, quad, kFull));
        auto cull = Pipe("cull.vert", true).Build(d->c->gpu.device); REQUIRE(cull);
        const auto two = Vertices({{-1, -1, 0.5f, 1, -1}, {0, -1, 0.5f, 1, -1}, {-1, 1, 0.5f, 1, -1},
                                   {0, -1, 0.5f, 1, -1}, {1, -1, 0.5f, 1, 1}, {0, 1, 0.5f, 1, -1}});
        Print("gl_CullDistance[0]: -1 at every vertex of the left triangle; -1, 1, -1 at the right one's", Draw(*d, *cull, two, kFull));
        Print("the same two triangles as gl_ClipDistance[0]", Draw(*d, *clip, two, kFull));
    }
    {
        // Triangles that cross the view volume's planes, as the GPU draws them.
        const std::vector<std::pair<const char*, std::vector<float>>> cases{
            {"a triangle with a vertex behind the eye: (-0.5, -0.5, 0.5, 1), (0.5, -0.5, 0.5, 1), (0, 2, -0.5, -1)",
             Vertices({{-0.5f, -0.5f, 0.5f, 1, 0}, {0.5f, -0.5f, 0.5f, 1, 0}, {0, 2, -0.5f, -1, 0}})},
            {"a triangle crossing the near plane: (-0.8, -0.8, 0.5, 1), (0.8, -0.8, 0.5, 1), (0, 0.8, -0.6, 1)",
             Vertices({{-0.8f, -0.8f, 0.5f, 1, 0}, {0.8f, -0.8f, 0.5f, 1, 0}, {0, 0.8f, -0.6f, 1, 0}})},
        };
        for (const auto& [title, data] : cases) Print(title, Draw(*d, *plain, data, kFull));
        Print("the same, depth clamp on", Draw(*d, *clamped, cases[1].second, kFull));
    }
    {
        // What the validation layer says without the features. Depth clamp is created by hand, without Build, which
        // refuses it; the two shaders go through Build, which cannot see what a shader writes.
        auto bare = MakeDepthCanvas(false);
        // The tests' own messenger stops every call the layer reports (GpuDevice.hpp, StopReportedCalls). Here the point is
        // what the driver does when it is handed the call, so it is switched off; the layer still reports, to the sink.
        bare->c->gpu.stop = FRG::Test::StopReportedCalls();
        const auto report = [&](const char* title, bool created) {
            std::printf("== %s\n  created: %s\n", title, created ? "a pipeline" : "no");
            const auto records = sink->Records();
            bool any = false;
            for (const auto& rec : records) {
                const auto v = rec.message.find("VUID");
                if (v == std::string::npos) continue;
                any = true;
                std::printf("  validation: %s\n", rec.message.substr(v, rec.message.find_first_of(" ])", v) - v).c_str());
            }
            if (!any) std::printf("  validation: nothing\n");
        };
        {
            const GraphicsPipelineBuilder b = Pipe("pos4.vert", true).SetDepthClamp(true);
            std::vector<ShaderModule> keep; std::vector<VkShaderModule> modules;
            for (const auto& st : b.Desc().stages) {
                auto code = LoadShaderCode(st.file, st.stage); REQUIRE(code);
                auto m = ShaderModule::Create(bare->c->gpu.device, *code); REQUIRE(m);
                modules.push_back(m->Handle()); keep.push_back(std::move(*m));
            }
            VkPipelineLayoutCreateInfo li{}; li.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
            VkPipelineLayout layout = VK_NULL_HANDLE;
            REQUIRE(vkCreatePipelineLayout(bare->c->gpu.device.Handle(), &li, nullptr, &layout) == VK_SUCCESS);
            sink->Clear();
            GraphicsPipelineAssembly a; AssembleGraphicsPipeline(b.Desc(), modules, layout, a);
            VkPipeline p = VK_NULL_HANDLE;
            const VkResult r = vkCreateGraphicsPipelines(bare->c->gpu.device.Handle(), VK_NULL_HANDLE, 1, &a.info, nullptr, &p);
            report("depth clamp on a device without depthClamp, created by hand", r == VK_SUCCESS);
            vkDestroyPipeline(bare->c->gpu.device.Handle(), p, nullptr);
            vkDestroyPipelineLayout(bare->c->gpu.device.Handle(), layout, nullptr);
        }
        for (const auto& [title, vert] : {std::pair<const char*, const char*>{"gl_ClipDistance on a device without shaderClipDistance, through Build", "clip.vert"},
                                          {"gl_CullDistance on a device without shaderCullDistance, through Build", "cull.vert"}}) {
            sink->Clear();
            auto p = Pipe(vert, true).Build(bare->c->gpu.device);
            report(title, bool(p));
        }
        auto refused = Pipe("pos4.vert", true).SetDepthClamp(true).Build(bare->c->gpu.device);
        std::printf("== FRG's Build of depth clamp on that device\n");
        const std::string text = refused ? std::string("built") : refused.GetError().Detail();
        size_t at = 0;
        while (at < text.size()) { const size_t nl = text.find('\n', at); std::printf("  %s\n", text.substr(at, nl == std::string::npos ? std::string::npos : nl - at).c_str()); if (nl == std::string::npos) break; at = nl + 1; }
        {
            // Steps 2 and 6: two extensions the course's GPU offers, which FRG does not use.
            uint32_t n = 0;
            vkEnumerateDeviceExtensionProperties(bare->c->gpu.device.PhysicalHandle(), nullptr, &n, nullptr);
            std::vector<VkExtensionProperties> offered(n);
            vkEnumerateDeviceExtensionProperties(bare->c->gpu.device.PhysicalHandle(), nullptr, &n, offered.data());
            for (const std::string want : {std::string(VK_EXT_DEPTH_CLIP_CONTROL_EXTENSION_NAME), std::string(VK_EXT_DEPTH_CLIP_ENABLE_EXTENSION_NAME)}) {
                bool has = false;
                for (const VkExtensionProperties& e : offered) has = has || want == e.extensionName;
                std::printf("== %s: %s\n", want.c_str(), has ? "offered" : "not offered");
            }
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
