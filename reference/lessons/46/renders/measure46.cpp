// Lesson 46's measurements on the course's GPU, built against the reference engine (make.py): what an _SRGB image does
// with the numbers written into it, cleared into it, blended into it and copied out of it, beside the same with _UNORM.
#include "TestSupport.hpp"
#include "GpuCanvas.hpp"
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Core/Log.hpp>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>
using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::Pipelines;

namespace {
const std::string kDir = FRGP_REPO "/reference/lessons/46/renders/glsl/";
std::shared_ptr<MemorySink> gSink;
uint64_t Errors() { uint64_t n = 0; for (const auto& r : gSink->Records()) n += r.level == LogLevel::Error; gSink->Clear(); return n; }

// A 16 x 16 image of `format`, cleared to `clear` inside a rendering, then (with `pipe`) a full-canvas draw of white at
// alpha 0.5 blended over it; returns pixel (8, 8)'s four bytes as stored, and the same after a blit into R8G8B8A8_UNORM.
struct Read { uint32_t stored, blitted; };
Read Run(FRG::Test::Canvas& c, VkFormat format, float clear, const Pipeline* pipe)
{
    auto im = ImageBuilder().SetExtent(FRG::Test::kSide, FRG::Test::kSide).SetFormat(format)
                  .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(c.gpu.device, *c.allocator);
    auto un = ImageBuilder().SetExtent(FRG::Test::kSide, FRG::Test::kSide).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                  .AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(c.gpu.device, *c.allocator);
    REQUIRE(im); REQUIRE(un);
    const std::vector<float> d{-1, -1, 0.5f, 1, 3, -1, 0.5f, 1, -1, 3, 0.5f, 1};
    const Buffer vb = FRG::Test::VertexBuffer(c, d);
    auto rb = BufferBuilder().SetSize(8u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(MemoryUsage::HostCached).Build(c.gpu.device, *c.allocator);
    REQUIRE(rb);
    REQUIRE(ImmediateSubmit(c.gpu.device, *c.pool, [&](VkCommandBuffer cb) {
        FRG::Test::Transition(cb, im->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo a{};
        a.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; a.imageView = im->View(); a.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        a.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; a.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        a.clearValue.color = {{clear, clear, clear, 1.0f}};
        VkRenderingInfo ri{};
        ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO; ri.renderArea = {{0, 0}, {FRG::Test::kSide, FRG::Test::kSide}}; ri.layerCount = 1u;
        ri.colorAttachmentCount = 1u; ri.pColorAttachments = &a;
        vkCmdBeginRendering(cb, &ri);
        if (pipe) {
            pipe->Bind(cb);
            const VkViewport vp{0.f, 0.f, float(FRG::Test::kSide), float(FRG::Test::kSide), 0.f, 1.f};
            const VkRect2D sc{{0, 0}, {FRG::Test::kSide, FRG::Test::kSide}};
            vkCmdSetViewport(cb, 0u, 1u, &vp); vkCmdSetScissor(cb, 0u, 1u, &sc);
            const VkBuffer b = vb.Handle(); const VkDeviceSize zero = 0u;
            vkCmdBindVertexBuffers(cb, 0u, 1u, &b, &zero);
            vkCmdDraw(cb, 3u, 1u, 0u, 0u);
        }
        vkCmdEndRendering(cb);
        FRG::Test::Transition(cb, im->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        FRG::Test::Transition(cb, un->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkImageBlit blit{};
        blit.srcSubresource = blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        blit.srcOffsets[1] = blit.dstOffsets[1] = {int32_t(FRG::Test::kSide), int32_t(FRG::Test::kSide), 1};
        vkCmdBlitImage(cb, im->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, un->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &blit, VK_FILTER_NEAREST);
        FRG::Test::Transition(cb, un->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy r{};
        r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        r.imageOffset = {8, 8, 0}; r.imageExtent = {1u, 1u, 1u};
        vkCmdCopyImageToBuffer(cb, im->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb->Handle(), 1u, &r);
        r.bufferOffset = 4u;
        vkCmdCopyImageToBuffer(cb, un->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb->Handle(), 1u, &r);
    }));
    const auto* px = static_cast<const uint32_t*>(rb->MappedData());
    return Read{px[0], px[1]};
}
std::string Bytes(uint32_t v) { char t[32]; std::snprintf(t, sizeof t, "%3u %3u %3u %3u", v & 0xFFu, (v >> 8) & 0xFFu, (v >> 16) & 0xFFu, v >> 24); return t; }
} // namespace

TEST_CASE("Lesson 46 measurements")
{
    FRG_REQUIRE_GPU();
    gSink = std::make_shared<MemorySink>();
    Log::AddSink(gSink);
    auto c = FRG::Test::MakeCanvas();
    uint32_t nl = 0u;
    vkEnumerateInstanceLayerProperties(&nl, nullptr);
    std::vector<VkLayerProperties> layers(nl);
    vkEnumerateInstanceLayerProperties(&nl, layers.data());
    uint32_t layer = 0u;
    for (const auto& l : layers) if (std::string(l.layerName) == "VK_LAYER_KHRONOS_validation") layer = l.specVersion;
    std::printf("== the course's GPU: %s; validation layer %u.%u.%u, %s\n", c->gpu.device.Properties().deviceName,
                VK_API_VERSION_MAJOR(layer), VK_API_VERSION_MINOR(layer), VK_API_VERSION_PATCH(layer),
                FRG::Test::ValidationLayerAvailable() ? "on" : "not found");
    std::printf("== pixel (8, 8) as stored (r g b a), and after a blit into R8G8B8A8_UNORM\n");
    uint64_t errors = 0u;
    for (const VkFormat f : {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R8G8B8A8_SRGB}) {
        const char* name = f == VK_FORMAT_R8G8B8A8_SRGB ? "_SRGB " : "_UNORM";
        for (const float clear : {0.5f, 0.214041f}) {
            const Read r = Run(*c, f, clear, nullptr);
            char label[40]; std::snprintf(label, sizeof label, "cleared to %g", double(clear));
            std::printf("  %s  %-29s  stored %s   blitted %s\n", name, label, Bytes(r.stored).c_str(), Bytes(r.blitted).c_str());
            errors += Errors();
        }
        GraphicsPipelineBuilder b;
        b.AddShader(std::filesystem::path(kDir + "pos4.vert")).AddShader(std::filesystem::path(kDir + "half.frag"))
         .AddVertexBinding(0u, 16u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32A32_SFLOAT, 0u).SetCullMode(CullMode::None)
         .AddColorAttachment(f, BlendMode::AlphaBlend);
        const auto p = b.Build(c->gpu.device);
        REQUIRE(p);
        const Read r = Run(*c, f, 0.0f, &*p);
        std::printf("  %s  %-29s  stored %s   blitted %s\n", name, "white at alpha 0.5 over black", Bytes(r.stored).c_str(), Bytes(r.blitted).c_str());
        errors += Errors();
    }
    std::printf("  validation errors: %llu\n", (unsigned long long)errors);
}
