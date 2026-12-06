// Lesson 21's measurements on the course's GPU, built against the reference engine (make.py): what Vulkan's validation
// layer says, or does not say, about three descriptions Validate refuses, and what the device's push-constant limit is.
// The canvas helpers below are Test21Pipeline.cpp's own, copied; make.py checks they still match it.
#include "TestSupport.hpp"
#include "GpuDevice.hpp"
#include "Test21Spirv.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Shaders/ShaderModule.hpp>
#include <Core/VkNames.hpp>
#include <algorithm>
#include <cstdio>
#include <functional>
#include <memory>
#include <optional>
#include <vector>
using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;
namespace {
constexpr uint32_t kSide = 16u;   // a 16 x 16 RGBA8 canvas: small enough to read every pixel

// A device, an allocator, a command pool, and a raw colour image (a raw depth image too, if asked) to draw into. Raw because the
// engine's Image is Lesson 26's. On the heap, device first: the allocator and pool keep a pointer to it (Lesson 15).
struct Canvas final
{
    FRG::Test::Gpu                 gpu;
    std::optional<MemoryAllocator> allocator;
    std::optional<CommandPool>     pool;
    std::optional<Buffer>          readback;
    VkImage color{VK_NULL_HANDLE}, depth{VK_NULL_HANDLE};
    VkImageView colorView{VK_NULL_HANDLE}, depthView{VK_NULL_HANDLE};
    Allocation colorMemory, depthMemory;
    VkFormat depthFormat{VK_FORMAT_UNDEFINED};
    explicit Canvas(FRG::Test::Gpu&& g) : gpu(std::move(g)) {}   // moved in once, before anything points at it
    Canvas(const Canvas&) = delete;
    Canvas& operator=(const Canvas&) = delete;
    ~Canvas()
    {
        const VkDevice d = gpu.device.Handle();
        vkDestroyImageView(d, colorView, nullptr); vkDestroyImageView(d, depthView, nullptr);
        vkDestroyImage(d, color, nullptr); vkDestroyImage(d, depth, nullptr);
        if (allocator) { allocator->Free(colorMemory); if (depthMemory.IsValid()) allocator->Free(depthMemory); }
        readback.reset(); pool.reset(); allocator.reset();
    }
};
void MakeImage(Canvas& c, VkFormat format, VkImageUsageFlags usage, VkImageAspectFlags aspect, VkImage& image, VkImageView& view, Allocation& memory)
{
    const VkDevice d = c.gpu.device.Handle();
    VkImageCreateInfo ii{};
    ii.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO; ii.imageType = VK_IMAGE_TYPE_2D; ii.format = format; ii.extent = {kSide, kSide, 1u};
    ii.mipLevels = 1u; ii.arrayLayers = 1u; ii.samples = VK_SAMPLE_COUNT_1_BIT; ii.tiling = VK_IMAGE_TILING_OPTIMAL; ii.usage = usage;
    REQUIRE(vkCreateImage(d, &ii, nullptr, &image) == VK_SUCCESS);
    VkMemoryRequirements req{};
    vkGetImageMemoryRequirements(d, image, &req);
    auto a = c.allocator->Allocate(req.size, req.alignment, req.memoryTypeBits, MemoryUsage::DeviceLocal);
    REQUIRE(a);
    memory = *a;
    REQUIRE(vkBindImageMemory(d, image, memory.memory, memory.offset) == VK_SUCCESS);
    VkImageViewCreateInfo vi{};
    vi.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO; vi.image = image; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = format;
    vi.subresourceRange = {aspect, 0u, 1u, 0u, 1u};
    REQUIRE(vkCreateImageView(d, &vi, nullptr, &view) == VK_SUCCESS);
}
std::unique_ptr<Canvas> MakeCanvas(bool withDepth = false)
{
    auto c = std::make_unique<Canvas>(FRG::Test::MakeGpu());
    auto allocator = MemoryAllocator::Create(c->gpu.device);
    REQUIRE(allocator);
    c->allocator.emplace(std::move(allocator).Value());
    CommandPoolDesc pd;
    pd.queueFamily = c->gpu.device.GraphicsQueue().FamilyIndex();
    auto pool = CommandPool::Create(c->gpu.device, pd);
    REQUIRE(pool);
    c->pool.emplace(std::move(pool).Value());
    auto rb = BufferBuilder().SetSize(kSide * kSide * 4u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(MemoryUsage::HostCached).Build(c->gpu.device, *c->allocator);
    REQUIRE(rb);
    c->readback.emplace(std::move(rb).Value());
    MakeImage(*c, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT, c->color, c->colorView, c->colorMemory);
    if (withDepth) {
        auto f = c->gpu.device.FindSupportedDepthFormat();
        REQUIRE(f);
        c->depthFormat = *f;
        MakeImage(*c, c->depthFormat, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, c->depth, c->depthView, c->depthMemory);
    }
    return c;
}
void Transition(VkCommandBuffer cb, VkImage image, VkImageAspectFlags aspect, VkImageLayout from, VkImageLayout to)
{
    VkImageMemoryBarrier b{};
    b.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER; b.oldLayout = from; b.newLayout = to; b.image = image;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.subresourceRange = {aspect, 0u, 1u, 0u, 1u};
    b.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT; b.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0u, 0u, nullptr, 0u, nullptr, 1u, &b);
}
// Clears, binds the pipeline, lets `draw` record, and returns every pixel, R in the low byte.
std::vector<uint32_t> Draw(Canvas& c, const Pipeline& pipeline, const std::function<void(VkCommandBuffer)>& draw, VkClearColorValue clear = {{0.f, 0.f, 0.f, 1.f}})
{
    auto ran = ImmediateSubmit(c.gpu.device, *c.pool, [&](VkCommandBuffer cb) {
        Transition(cb, c.color, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        if (c.depth) Transition(cb, c.depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo ca{};
        ca.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; ca.imageView = c.colorView; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; ca.clearValue.color = clear;
        VkRenderingAttachmentInfo da{};
        da.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; da.imageView = c.depthView; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil = {1.0f, 0u};
        VkRenderingInfo ri{};
        ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO; ri.renderArea = {{0, 0}, {kSide, kSide}}; ri.layerCount = 1u;
        ri.colorAttachmentCount = 1u; ri.pColorAttachments = &ca; ri.pDepthAttachment = c.depth ? &da : nullptr;
        vkCmdBeginRendering(cb, &ri);
        pipeline.Bind(cb);
        const VkViewport vp{0.f, 0.f, float(kSide), float(kSide), 0.f, 1.f};
        const VkRect2D sc{{0, 0}, {kSide, kSide}};
        vkCmdSetViewport(cb, 0u, 1u, &vp);
        vkCmdSetScissor(cb, 0u, 1u, &sc);
        draw(cb);
        vkCmdEndRendering(cb);
        Transition(cb, c.color, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        region.imageExtent = {kSide, kSide, 1u};
        vkCmdCopyImageToBuffer(cb, c.color, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, c.readback->Handle(), 1u, &region);
    });
    REQUIRE_MESSAGE(ran, "the draw was not submitted: " << (ran ? "" : ran.GetError().Detail()));
    const auto* px = static_cast<const uint32_t*>(c.readback->MappedData());
    return std::vector<uint32_t>(px, px + kSide * kSide);
}
uint32_t At(const std::vector<uint32_t>& px, uint32_t x, uint32_t y) { return px[y * kSide + x]; }
uint32_t Rgba(uint32_t r, uint32_t g, uint32_t b, uint32_t a = 255u) { return r | (g << 8) | (b << 16) | (a << 24); }
std::string Hex(uint32_t v) { char t[16]; std::snprintf(t, sizeof t, "%08x", v); return t; }
void PushColour(VkCommandBuffer cb, const Pipeline& p, float r, float g, float b, float a)
{
    const float c[4] = {r, g, b, a};
    vkCmdPushConstants(cb, p.Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u, c);
}
// The two stages most tests use: a full-screen triangle, coloured by push constant.
GraphicsPipelineBuilder Fullscreen()
{
    GraphicsPipelineBuilder b;
    b.AddShader(std::span<const uint32_t>(test21::k_fullscreen_vert), ShaderStage::Vertex)
     .AddShader(std::span<const uint32_t>(test21::k_push_frag), ShaderStage::Fragment)
     .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u)
     .SetCullMode(CullMode::None)
     .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);
    return b;
}
Buffer VertexBuffer(Canvas& c, const std::vector<float>& xyz)
{
    auto b = BufferBuilder().SetSize(xyz.size() * 4u).AddUsage(VK_BUFFER_USAGE_VERTEX_BUFFER_BIT).SetMemory(MemoryUsage::HostVisible).Build(c.gpu.device, *c.allocator);
    REQUIRE(b);
    REQUIRE(b->Write(std::as_bytes(std::span(xyz))));
    return std::move(b).Value();
}
} // namespace

namespace {
// Draw, from Test21Pipeline.cpp, binding a raw pipeline: the pipelines here are made without the builder's Build.
std::vector<uint32_t> DrawRaw(Canvas& c, VkPipeline pipeline, const std::function<void(VkCommandBuffer)>& draw, VkClearColorValue clear = {{0.f, 0.f, 0.f, 1.f}})
{
    auto ran = ImmediateSubmit(c.gpu.device, *c.pool, [&](VkCommandBuffer cb) {
        Transition(cb, c.color, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        if (c.depth) Transition(cb, c.depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo ca{};
        ca.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; ca.imageView = c.colorView; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; ca.clearValue.color = clear;
        VkRenderingAttachmentInfo da{};
        da.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; da.imageView = c.depthView; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil = {1.0f, 0u};
        VkRenderingInfo ri{};
        ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO; ri.renderArea = {{0, 0}, {kSide, kSide}}; ri.layerCount = 1u;
        ri.colorAttachmentCount = 1u; ri.pColorAttachments = &ca; ri.pDepthAttachment = c.depth ? &da : nullptr;
        vkCmdBeginRendering(cb, &ri);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);   // the one change from Draw: a raw pipeline
        const VkViewport vp{0.f, 0.f, float(kSide), float(kSide), 0.f, 1.f};
        const VkRect2D sc{{0, 0}, {kSide, kSide}};
        vkCmdSetViewport(cb, 0u, 1u, &vp);
        vkCmdSetScissor(cb, 0u, 1u, &sc);
        draw(cb);
        vkCmdEndRendering(cb);
        Transition(cb, c.color, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        region.imageExtent = {kSide, kSide, 1u};
        vkCmdCopyImageToBuffer(cb, c.color, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, c.readback->Handle(), 1u, &region);
    });
    REQUIRE_MESSAGE(ran, "the draw was not submitted: " << (ran ? "" : ran.GetError().Detail()));
    const auto* px = static_cast<const uint32_t*>(c.readback->MappedData());
    return std::vector<uint32_t>(px, px + kSide * kSide);
}
// Creates the pipeline the description says WITHOUT Validate, as a builder that checked nothing would, and prints every
// validation message the creation produced.
VkPipeline CreateUnchecked(Canvas& c, const GraphicsPipelineBuilder& b, VkPipelineLayout layout, std::vector<ShaderModule>& keep)
{
    std::vector<VkShaderModule> modules;
    for (const auto& s : b.Desc().stages) {
        auto m = ShaderModule::Create(c.gpu.device, s.spirv, s.stage);
        REQUIRE(m);
        modules.push_back(m->Handle()); keep.push_back(std::move(*m));
    }
    GraphicsPipelineAssembly a;
    AssembleGraphicsPipeline(b.Desc(), modules, layout, a);
    VkPipeline p = VK_NULL_HANDLE;
    const VkResult r = vkCreateGraphicsPipelines(c.gpu.device.Handle(), VK_NULL_HANDLE, 1, &a.info, nullptr, &p);
    if (r == VK_SUCCESS) std::printf("  vkCreateGraphicsPipelines returned VK_SUCCESS: a pipeline\n");
    else std::printf("  vkCreateGraphicsPipelines returned %s (%d): no pipeline\n", std::string(FRG::Core::NameOf(r)).c_str(), int(r));
    return p;
}
void PrintValidation(const std::shared_ptr<MemorySink>& sink)
{
    int n = 0;
    for (const auto& rec : sink->Records())
        if (rec.message.find("VUID") != std::string::npos || rec.category == "Validation") {
            ++n;
            const std::string& m = rec.message;
            // The layer's message names its VUID in brackets, or (1.4.357's layers) only in the specification link at its
            // end; its text may hold line breaks, which would split the lines make.py keeps: they become spaces here.
            const auto vuid = m.find("VUID"), call = m.find("vkC");
            const auto vuidEnd = m.find_first_of(" ])", vuid);
            std::printf("  validation: %s\n", m.substr(vuid, vuidEnd - vuid).c_str());
            std::string text = call == std::string::npos ? m : m.substr(call);
            const auto spec = text.find("The Vulkan spec states");
            if (spec != std::string::npos) text = text.substr(0, spec);
            for (char& ch : text) if (ch == '\n' || ch == '\r') ch = ' ';
            while (!text.empty() && text.back() == ' ') text.pop_back();
            // Lines of at most 110 characters, broken at the last space before that, so no word is cut in two.
            for (size_t at = 0; at < text.size();) {
                size_t len = std::min<size_t>(110, text.size() - at);
                if (at + len < text.size()) {
                    const size_t space = text.rfind(' ', at + len);
                    if (space != std::string::npos && space > at) len = space - at;
                }
                std::printf("    %s\n", text.substr(at, len).c_str());
                at += len;
                while (at < text.size() && text[at] == ' ') ++at;
            }
        }
    std::printf("  validation messages: %d\n", n);
    sink->Clear();
}
VkPipelineLayout PushLayout(Canvas& c)
{
    VkPushConstantRange r{VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u};
    VkPipelineLayoutCreateInfo li{}; li.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &r;
    VkPipelineLayout l = VK_NULL_HANDLE;
    REQUIRE(vkCreatePipelineLayout(c.gpu.device.Handle(), &li, nullptr, &l) == VK_SUCCESS);
    return l;
}
GraphicsPipelineBuilder Positions()
{
    GraphicsPipelineBuilder b;
    b.AddShader(std::span<const uint32_t>(test21::k_position_vert), ShaderStage::Vertex)
     .AddShader(std::span<const uint32_t>(test21::k_push_frag), ShaderStage::Fragment)
     .SetCullMode(CullMode::None).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);
    return b;
}
} // namespace

TEST_CASE("Lesson 21 measurements")
{
    FRG_REQUIRE_GPU();
    auto sink = std::make_shared<MemorySink>();
    Log::AddSink(sink);
    auto canvas = MakeCanvas();
    const VkPhysicalDeviceProperties& props = canvas->gpu.device.Properties();
    std::printf("== the device\n  %s, Vulkan %u.%u; maxPushConstantsSize %u bytes\n", props.deviceName,
                VK_API_VERSION_MAJOR(props.apiVersion), VK_API_VERSION_MINOR(props.apiVersion), props.limits.maxPushConstantsSize);
    const VkPipelineLayout layout = PushLayout(*canvas);
    sink->Clear();

    std::printf("== an attribute that reads binding 7, which was never added (Validate: refused)\n");
    {
        std::vector<ShaderModule> keep;
        auto b = Positions(); b.AddVertexBinding(0u, 12u).AddVertexAttribute(0u, 7u, VK_FORMAT_R32G32B32_SFLOAT, 0u);
        std::printf("  Validate: %zu problem(s): %s\n", b.Validate().size(), b.Validate().empty() ? "" : b.Validate()[0].c_str());
        const VkPipeline p = CreateUnchecked(*canvas, b, layout, keep);
        PrintValidation(sink);
        vkDestroyPipeline(canvas->gpu.device.Handle(), p, nullptr);
    }
    std::printf("== two attributes at location 0 (Validate: refused)\n");
    {
        std::vector<ShaderModule> keep;
        auto b = Positions(); b.AddVertexBinding(0u, 24u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u)
                                                  .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 12u);
        std::printf("  Validate: %zu problem(s): %s\n", b.Validate().size(), b.Validate().empty() ? "" : b.Validate()[0].c_str());
        const VkPipeline p = CreateUnchecked(*canvas, b, layout, keep);
        PrintValidation(sink);
        vkDestroyPipeline(canvas->gpu.device.Handle(), p, nullptr);
    }
    std::printf("== depth test on, no depth format, drawn with no depth attachment (Validate: refused)\n");
    {
        std::vector<ShaderModule> keep;
        auto b = Positions(); b.AddVertexBinding(0u, 12u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u)
                                 .SetDepthTest(true, VK_COMPARE_OP_LESS).SetDepthWrite(true);
        std::printf("  Validate: %zu problem(s): %s\n", b.Validate().size(), b.Validate().empty() ? "" : b.Validate()[0].c_str());
        const VkPipeline p = CreateUnchecked(*canvas, b, layout, keep);
        PrintValidation(sink);
        // Near (z 0.2, red) drawn first, far (z 0.8, green) drawn last, as in the depth test of Test21Pipeline.cpp.
        const Buffer vertices = VertexBuffer(*canvas, {-1.f, -1.f, 0.2f, 3.f, -1.f, 0.2f, -1.f, 3.f, 0.2f,
                                                       -1.f, -1.f, 0.8f, 3.f, -1.f, 0.8f, -1.f, 3.f, 0.8f});
        const auto px = DrawRaw(*canvas, p, [&](VkCommandBuffer cb) {
            const VkBuffer vb = vertices.Handle(); const VkDeviceSize zero = 0u;
            vkCmdBindVertexBuffers(cb, 0u, 1u, &vb, &zero);
            const float red[4] = {1.f, 0.f, 0.f, 1.f}, green[4] = {0.f, 1.f, 0.f, 1.f};
            vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u, red);   vkCmdDraw(cb, 3u, 1u, 0u, 0u);
            vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u, green); vkCmdDraw(cb, 3u, 1u, 3u, 0u);
        });
        std::printf("  the pixel in the middle: %s (red ff0000ff is the near surface; green ff00ff00 the far one, drawn last)\n", Hex(At(px, 8, 8)).c_str());
        PrintValidation(sink);
        vkDestroyPipeline(canvas->gpu.device.Handle(), p, nullptr);
    }
    std::printf("== no colour attachment, drawn into a rendering with one (Validate: refused)\n");
    {
        std::vector<ShaderModule> keep;
        GraphicsPipelineBuilder b;
        b.AddShader(std::span<const uint32_t>(test21::k_fullscreen_vert), ShaderStage::Vertex)
         .AddShader(std::span<const uint32_t>(test21::k_push_frag), ShaderStage::Fragment).SetCullMode(CullMode::None);
        std::printf("  Validate: %zu problem(s): %s\n", b.Validate().size(), b.Validate().empty() ? "" : b.Validate()[0].c_str());
        const VkPipeline p = CreateUnchecked(*canvas, b, layout, keep);
        std::printf("  at creation:\n");
        PrintValidation(sink);
        const auto px = DrawRaw(*canvas, p, [&](VkCommandBuffer cb) {
            const float red[4] = {1.f, 0.f, 0.f, 1.f};
            vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u, red);
            vkCmdDraw(cb, 3u, 1u, 0u, 0u);
        });
        std::printf("  at the draw, the pixel in the middle: %s (the clear colour is ff000000; the pushed red ff0000ff)\n", Hex(At(px, 8, 8)).c_str());
        PrintValidation(sink);
        vkDestroyPipeline(canvas->gpu.device.Handle(), p, nullptr);
    }
    vkDestroyPipelineLayout(canvas->gpu.device.Handle(), layout, nullptr);
    Log::Reset();
}
