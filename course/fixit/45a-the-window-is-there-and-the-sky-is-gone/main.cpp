// fixit 45a - "Every rendering into a multisampled target is a resolving one." Run it, read what it reports, and fix
// Frame.hpp; leave main.cpp as it is.
// main.cpp draws one 16 x 16 frame on your Lesson 45 engine, at 4 samples, in two renderings into the same target: the
// first clears it to the sky; the second clears a window, pixels 4 to 11 across and down, inside it. Then it reads the
// picture back. It passes when the window is in the middle and the sky all round it, the first rendering keeps its
// samples for the second, the second starts from them, and the validation layer reports nothing.
#include "Frame.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <cstdio>
#include <array>
#include <cstring>

namespace
{
// The second rendering reads what the first wrote: colour attachment writes made visible to colour attachment reads and writes.
void BetweenRenderings(VkCommandBuffer cb)
{
    VkMemoryBarrier2 b{};
    b.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
    b.srcStageMask = b.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    b.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    b.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    VkDependencyInfo d{};
    d.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    d.memoryBarrierCount = 1u;
    d.pMemoryBarriers = &b;
    vkCmdPipelineBarrier2(cb, &d);
}
void Begin(VkCommandBuffer cb, const VkRenderingAttachmentInfo& a, uint32_t size)
{
    VkRenderingInfo ri{};
    ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    ri.renderArea = {{0, 0}, {size, size}};
    ri.layerCount = 1u;
    ri.colorAttachmentCount = 1u;
    ri.pColorAttachments = &a;
    vkCmdBeginRendering(cb, &ri);
}
uint32_t Channel(float v) { return static_cast<uint32_t>(v * 255.0f + 0.5f); }
}

int main()
{
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 45a").AddRequiredLayer("VK_LAYER_KHRONOS_validation")
                        .SetValidation(true).Build();
    if (!instance) {
        std::printf("no instance: this fixit needs the validation layer (docs/WINDOWS-SETUP)\n");
        return 2;
    }
    auto device = FRG::Devices::DeviceBuilder().SetPresentRequired(false).Build(*instance);
    if (!device) { std::printf("no device\n"); return 2; }
    auto allocator = FRG::GpuMemory::AllocatorBuilder().Build(*device);
    FRG::Commands::CommandPoolDesc poolDesc;
    poolDesc.queueFamily = device->GraphicsQueue().FamilyIndex();
    auto pool = FRG::Commands::CommandPool::Create(*device, poolDesc);
    if (!allocator || !pool) { std::printf("no allocator or pool\n"); return 2; }

    constexpr uint32_t kSize = 16u;
    auto samples = FRG::Resources::ImageBuilder().SetExtent(kSize, kSize).SetFormat(VK_FORMAT_R8G8B8A8_UNORM).SetSamples(VK_SAMPLE_COUNT_4_BIT)
                       .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT).SetDebugName("samples").Build(*device, *allocator);
    auto picture = FRG::Resources::ImageBuilder().SetExtent(kSize, kSize).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                       .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).SetDebugName("picture").Build(*device, *allocator);
    auto readback = FRG::Resources::BufferBuilder().SetSize(kSize * kSize * 4u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT)
                        .SetMemory(FRG::GpuMemory::MemoryUsage::HostCached).SetDebugName("readback").Build(*device, *allocator);
    if (!samples || !picture || !readback) { std::printf("no images or buffer\n"); return 2; }

    const VkClearColorValue sky{{0.2f, 0.4f, 0.8f, 1.0f}};
    const VkClearColorValue window{{0.9f, 0.9f, 0.6f, 1.0f}};
    const VkRenderingAttachmentInfo first = SkyAttachment(samples->View(), picture->View(), sky);
    const VkRenderingAttachmentInfo second = WindowAttachment(samples->View(), picture->View());
    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
    auto ran = FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer cb) {
        for (VkImage im : {samples->Handle(), picture->Handle()})
            FRG::Resources::TransitionImage(cb, im, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        Begin(cb, first, kSize);                                     // the sky
        vkCmdEndRendering(cb);
        BetweenRenderings(cb);
        Begin(cb, second, kSize);                                    // the window, cleared inside the rendering
        VkClearAttachment c{};
        c.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        c.colorAttachment = 0u;
        c.clearValue.color = window;
        const VkClearRect r{{{4, 4}, {8u, 8u}}, 0u, 1u};
        vkCmdClearAttachments(cb, 1u, &c, 1u, &r);
        vkCmdEndRendering(cb);
        FRG::Resources::TransitionImage(cb, picture->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                             VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        region.imageExtent = {kSize, kSize, 1u};
        vkCmdCopyImageToBuffer(cb, picture->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback->Handle(), 1u, &region);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });
    if (!ran) { std::printf("the frame did not run\n"); return 1; }
    if (!readback->Invalidate()) { std::printf("invalidate failed\n"); return 1; }
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;

    uint32_t px[kSize * kSize];
    std::memcpy(px, readback->MappedData(), sizeof px);
    auto rgb = [&](uint32_t x, uint32_t y) { const uint32_t v = px[y * kSize + x]; return std::array<uint32_t, 3>{v & 0xFFu, (v >> 8) & 0xFFu, (v >> 16) & 0xFFu}; };
    const std::array<uint32_t, 3> skyRgb{Channel(0.2f), Channel(0.4f), Channel(0.8f)}, windowRgb{Channel(0.9f), Channel(0.9f), Channel(0.6f)};
    uint32_t wrongSky = 0u, wrongWindow = 0u;
    for (uint32_t y = 0; y < kSize; ++y)
        for (uint32_t x = 0; x < kSize; ++x) {
            const bool inWindow = x >= 4u && x < 12u && y >= 4u && y < 12u;
            if (inWindow) wrongWindow += rgb(x, y) != windowRgb;
            else wrongSky += rgb(x, y) != skyRgb;
        }
    const auto corner = rgb(1, 1), middle = rgb(8, 8);
    std::printf("the window, pixel (8, 8): %u %u %u (the window's colour is %u %u %u)\n", middle[0], middle[1], middle[2],
                windowRgb[0], windowRgb[1], windowRgb[2]);
    std::printf("the sky, pixel (1, 1): %u %u %u (the sky's colour is %u %u %u)\n", corner[0], corner[1], corner[2], skyRgb[0], skyRgb[1], skyRgb[2]);
    std::printf("pixels wrong: %u of the 192 round the window, %u of the 64 in it\n", wrongSky, wrongWindow);
    const bool kept = first.storeOp == VK_ATTACHMENT_STORE_OP_STORE;
    const bool loaded = second.loadOp == VK_ATTACHMENT_LOAD_OP_LOAD;
    std::printf("the first rendering keeps its samples (storeOp STORE): %s\n", kept ? "yes" : "no");
    std::printf("the second rendering starts from them (loadOp LOAD): %s\n", loaded ? "yes" : "no");
    std::printf("validation errors: %llu\n", static_cast<unsigned long long>(errors));
    const bool ok = wrongSky == 0u && wrongWindow == 0u && kept && loaded && errors == 0u;
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
