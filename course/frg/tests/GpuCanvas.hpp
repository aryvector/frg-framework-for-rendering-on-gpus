/**
 * @file    GpuCanvas.hpp
 * @brief   A 16 by 16 canvas to draw into and read back, for the tests that judge a pipeline by what it draws
 *          (Lessons 21 to 25): a device, an allocator, a command pool, a raw colour image (and a raw depth image, if
 *          asked, or a multisampled colour image resolved into the first), and Draw, which clears, binds, lets the test
 *          record, and returns every pixel, R in the low byte.
 */
#pragma once
#include "GpuDevice.hpp"
#include "TestSupport.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Pipelines/Pipeline.hpp>
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace FRG::Test
{
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::Pipelines;
inline constexpr uint32_t kSide = 16u;   // a 16 x 16 RGBA8 canvas: small enough to read every pixel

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
    // Lesson 25: with more than one sample, Draw renders into this image and resolves it into `color`, averaging.
    VkImage multisampled{VK_NULL_HANDLE};
    VkImageView multisampledView{VK_NULL_HANDLE};
    Allocation multisampledMemory;
    VkSampleCountFlagBits samples{VK_SAMPLE_COUNT_1_BIT};
    explicit Canvas(FRG::Test::Gpu&& g) : gpu(std::move(g)) {}   // moved in once, before anything points at it
    Canvas(const Canvas&) = delete;
    Canvas& operator=(const Canvas&) = delete;
    ~Canvas()
    {
        const VkDevice d = gpu.device.Handle();
        vkDestroyImageView(d, colorView, nullptr); vkDestroyImageView(d, depthView, nullptr); vkDestroyImageView(d, multisampledView, nullptr);
        vkDestroyImage(d, color, nullptr); vkDestroyImage(d, depth, nullptr); vkDestroyImage(d, multisampled, nullptr);
        if (allocator) {
            allocator->Free(colorMemory);
            if (depthMemory.IsValid()) allocator->Free(depthMemory);
            if (multisampledMemory.IsValid()) allocator->Free(multisampledMemory);
        }
        readback.reset(); pool.reset(); allocator.reset();
    }
};
inline void MakeImage(Canvas& c, VkFormat format, VkImageUsageFlags usage, VkImageAspectFlags aspect, VkImage& image, VkImageView& view, Allocation& memory,
                      VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT)
{
    const VkDevice d = c.gpu.device.Handle();
    VkImageCreateInfo ii{};
    ii.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO; ii.imageType = VK_IMAGE_TYPE_2D; ii.format = format; ii.extent = {kSide, kSide, 1u};
    ii.mipLevels = 1u; ii.arrayLayers = 1u; ii.samples = samples; ii.tiling = VK_IMAGE_TILING_OPTIMAL; ii.usage = usage;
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
// What a canvas is made with. tweak: what the test asks of the device, as for MakeGpu (Lesson 23's features, say).
struct CanvasOptions
{
    bool depth{false};                                          // a depth image too
    VkFormat depthFormat{VK_FORMAT_UNDEFINED};                  // which; UNDEFINED: Device::FindSupportedDepthFormat's choice
    VkSampleCountFlagBits samples{VK_SAMPLE_COUNT_1_BIT};       // above 1: drawn multisampled and resolved (no depth then)
    std::function<void(DeviceBuilder&)> tweak;
    bool synchronizationValidation{false};                      // Lesson 26: the layer checks every barrier too
};
inline std::unique_ptr<Canvas> MakeCanvas(const CanvasOptions& o)
{
    REQUIRE_MESSAGE(!(o.depth && o.samples != VK_SAMPLE_COUNT_1_BIT), "a multisampled canvas has no depth image");
    auto c = std::make_unique<Canvas>(FRG::Test::MakeGpu(o.tweak, o.synchronizationValidation));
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
    if (o.samples != VK_SAMPLE_COUNT_1_BIT) {
        c->samples = o.samples;
        MakeImage(*c, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, VK_IMAGE_ASPECT_COLOR_BIT, c->multisampled, c->multisampledView,
                  c->multisampledMemory, o.samples);
    }
    if (o.depth) {
        if (o.depthFormat != VK_FORMAT_UNDEFINED) c->depthFormat = o.depthFormat;
        else {
            auto f = c->gpu.device.FindSupportedDepthFormat();
            REQUIRE(f);
            c->depthFormat = *f;
        }
        MakeImage(*c, c->depthFormat, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, c->depth, c->depthView, c->depthMemory);
    }
    return c;
}
inline std::unique_ptr<Canvas> MakeCanvas(bool withDepth = false, const std::function<void(DeviceBuilder&)>& tweak = {})
{
    CanvasOptions o;
    o.depth = withDepth;
    o.tweak = tweak;
    return MakeCanvas(o);
}
inline void Transition(VkCommandBuffer cb, VkImage image, VkImageAspectFlags aspect, VkImageLayout from, VkImageLayout to)
{
    VkImageMemoryBarrier b{};
    b.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER; b.oldLayout = from; b.newLayout = to; b.image = image;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.subresourceRange = {aspect, 0u, 1u, 0u, 1u};
    b.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT; b.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0u, 0u, nullptr, 0u, nullptr, 1u, &b);
}
// Clears, binds the pipeline, lets `draw` record, and returns every pixel, R in the low byte.
inline std::vector<uint32_t> Draw(Canvas& c, const Pipeline& pipeline, const std::function<void(VkCommandBuffer)>& draw, VkClearColorValue clear = {{0.f, 0.f, 0.f, 1.f}},
                                  float depthClear = 1.0f)
{
    auto ran = ImmediateSubmit(c.gpu.device, *c.pool, [&](VkCommandBuffer cb) {
        Transition(cb, c.color, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        if (c.depth) Transition(cb, c.depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
        if (c.multisampled) Transition(cb, c.multisampled, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo ca{};
        ca.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; ca.imageView = c.colorView; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; ca.clearValue.color = clear;
        if (c.multisampled) {                                   // every sample drawn, then their average written to `color`
            ca.imageView = c.multisampledView; ca.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            ca.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT; ca.resolveImageView = c.colorView; ca.resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        }
        VkRenderingAttachmentInfo da{};
        da.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; da.imageView = c.depthView; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_STORE; da.clearValue.depthStencil = {depthClear, 0u};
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
inline uint32_t At(const std::vector<uint32_t>& px, uint32_t x, uint32_t y) { return px[y * kSide + x]; }

// The depth the last Draw stored, one value a pixel, 0 to 1 (Lesson 24). The canvas must have been made with depth.
// D32_SFLOAT stores floats; D16_UNORM and the 24-bit formats store whole numbers, scaled here to 0 to 1.
inline std::vector<float> ReadDepth(Canvas& c)
{
    REQUIRE_MESSAGE(c.depth != VK_NULL_HANDLE, "ReadDepth needs a canvas made with MakeCanvas(true)");
    auto rb = BufferBuilder().SetSize(kSide * kSide * 4u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(MemoryUsage::HostCached).Build(c.gpu.device, *c.allocator);
    REQUIRE(rb);
    auto ran = ImmediateSubmit(c.gpu.device, *c.pool, [&](VkCommandBuffer cb) {
        Transition(cb, c.depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_DEPTH_BIT, 0u, 0u, 1u};
        region.imageExtent = {kSide, kSide, 1u};
        vkCmdCopyImageToBuffer(cb, c.depth, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb->Handle(), 1u, &region);
    });
    REQUIRE_MESSAGE(ran, "the depth was not read: " << (ran ? "" : ran.GetError().Detail()));
    std::vector<float> depth(kSide * kSide);
    const auto* bytes = static_cast<const unsigned char*>(rb->MappedData());
    for (uint32_t i = 0; i < kSide * kSide; ++i)
    {
        switch (c.depthFormat)
        {
        case VK_FORMAT_D16_UNORM:
        case VK_FORMAT_D16_UNORM_S8_UINT:
        {
            uint16_t v; std::memcpy(&v, bytes + 2u * i, 2u); depth[i] = float(v) / 65535.0f; break;
        }
        case VK_FORMAT_X8_D24_UNORM_PACK32:
        case VK_FORMAT_D24_UNORM_S8_UINT:
        {
            uint32_t v; std::memcpy(&v, bytes + 4u * i, 4u); depth[i] = float(v & 0xFFFFFFu) / 16777215.0f; break;
        }
        default:                                                // D32_SFLOAT, D32_SFLOAT_S8_UINT
            std::memcpy(&depth[i], bytes + 4u * i, 4u);
        }
    }
    return depth;
}
inline uint32_t Rgba(uint32_t r, uint32_t g, uint32_t b, uint32_t a = 255u) { return r | (g << 8) | (b << 16) | (a << 24); }
inline std::string Hex(uint32_t v) { char t[16]; std::snprintf(t, sizeof t, "%08x", v); return t; }
inline void PushColour(VkCommandBuffer cb, const Pipeline& p, float r, float g, float b, float a)
{
    const float c[4] = {r, g, b, a};
    vkCmdPushConstants(cb, p.Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u, c);
}
inline Buffer VertexBuffer(Canvas& c, const std::vector<float>& xyz)
{
    auto b = BufferBuilder().SetSize(xyz.size() * 4u).AddUsage(VK_BUFFER_USAGE_VERTEX_BUFFER_BIT).SetMemory(MemoryUsage::HostVisible).Build(c.gpu.device, *c.allocator);
    REQUIRE(b);
    REQUIRE(b->Write(std::as_bytes(std::span(xyz))));
    return std::move(b).Value();
}

inline Buffer IndexBuffer16(Canvas& c, const std::vector<uint16_t>& indices)
{
    auto b = BufferBuilder().SetSize(indices.size() * 2u).AddUsage(VK_BUFFER_USAGE_INDEX_BUFFER_BIT).SetMemory(MemoryUsage::HostVisible).Build(c.gpu.device, *c.allocator);
    REQUIRE(b);
    REQUIRE(b->Write(std::as_bytes(std::span(indices))));
    return std::move(b).Value();
}

} // namespace FRG::Test
