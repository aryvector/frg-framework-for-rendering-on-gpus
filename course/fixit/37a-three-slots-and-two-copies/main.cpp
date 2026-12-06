// fixit 37a - "Three frames in flight for smoothness, and the data double-buffered, as every renderer does it."
// Run it, read what it reports, and fix FrameData.hpp; leave main.cpp as it is.
// main.cpp runs 24 frames with 3 frame slots on your Lesson 37 engine, with no window: each frame waits for its slot's
// fence, writes its frame number into the colleague's FrameData, and records some GPU work and then a copy of that
// number into its own result. It passes when every frame's result is its own number and the layer reports nothing.
#include "FrameData.hpp"
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <Sync/Sync.hpp>
#include <cstdio>
#include <cstring>
#include <vector>

int main()
{
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 37a").AddRequiredLayer("VK_LAYER_KHRONOS_validation")
                        .SetValidation(true).Build();
    if (!instance) { std::printf("no instance: this fixit needs the validation layer (docs/WINDOWS-SETUP)\n"); return 2; }
    auto device = FRG::Devices::DeviceBuilder().SetPresentRequired(false).Build(*instance);
    if (!device) { std::printf("no device\n"); return 2; }
    auto allocator = FRG::GpuMemory::AllocatorBuilder().Build(*device);
    if (!allocator) { std::printf("no allocator\n"); return 2; }

    const FRG::Presentation::FrameRing ring{3u};
    constexpr uint32_t kFrames = 24u;
    auto data = MakeFrameData(*device, *allocator, ring, 4u);
    auto results = FRG::Resources::BufferBuilder().SetSize(4u * kFrames).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT)
                       .SetMemory(FRG::GpuMemory::MemoryUsage::HostCached).Build(*device, *allocator);
    if (!data || !results) { std::printf("no buffers\n"); return 2; }

    // Each slot's own command pool and buffer, fence (made signalled) and an image to keep the GPU busy.
    std::vector<FRG::Commands::CommandPool> pools;
    std::vector<VkCommandBuffer> buffers;
    std::vector<FRG::Sync::Fence> fences;
    std::vector<FRG::Resources::Image> busy;
    for (uint32_t s = 0; s < ring.Slots(); ++s) {
        FRG::Commands::CommandPoolDesc pd; pd.queueFamily = device->GraphicsQueue().FamilyIndex(); pd.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
        auto pool = FRG::Commands::CommandPool::Create(*device, pd);
        if (!pool) { std::printf("no pool\n"); return 2; }
        auto cb = pool->AllocatePrimary();
        FRG::Sync::FenceDesc fd; fd.signalled = true;
        auto fence = FRG::Sync::Fence::Create(*device, fd);
        auto image = FRG::Resources::ImageBuilder().SetExtent(1024u, 1024u).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                         .AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT).Build(*device, *allocator);
        if (!cb || !fence || !image) { std::printf("no command buffer, fence or image\n"); return 2; }
        pools.push_back(std::move(pool).Value()); buffers.push_back(*cb);
        fences.push_back(std::move(fence).Value()); busy.push_back(std::move(image).Value());
    }

    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
    for (uint32_t k = 0; k < kFrames; ++k) {
        const uint32_t slot = ring.SlotFor(k);
        if (!fences[slot].Wait() || !fences[slot].Reset() || !pools[slot].Reset()) { std::printf("frame %u: the slot did not free\n", k); return 1; }
        FRG::Resources::Buffer& mine = data->For(k);
        std::memcpy(mine.MappedData(), &k, 4u);                       // this frame's number, written by the CPU
        if (!mine.Flush()) { std::printf("flush failed\n"); return 1; }
        const VkCommandBuffer c = buffers[slot];
        VkCommandBufferBeginInfo bi{}; bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        vkBeginCommandBuffer(c, &bi);
        // Some GPU work first: clears of the slot's own image.
        FRG::Resources::TransitionImage(c, busy[slot].Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        const VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        for (int n = 0; n < 12; ++n) {
            const VkClearColorValue v{{float(n % 2), 0.f, 0.f, 1.f}};
            vkCmdClearColorImage(c, busy[slot].Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &v, 1u, &range);
            FRG::Resources::TransitionImage(c, busy[slot].Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                 VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        }
        // Then the frame's number, copied into the frame's own result.
        const VkBufferCopy region{0u, 4u * k, 4u};
        vkCmdCopyBuffer(c, mine.Handle(), results->Handle(), 1u, &region);
        FRG::Resources::RecordHostReadBarrier(c, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        vkEndCommandBuffer(c);
        VkCommandBufferSubmitInfo ci{}; ci.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO; ci.commandBuffer = c;
        VkSubmitInfo2 si{}; si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2; si.commandBufferInfoCount = 1u; si.pCommandBufferInfos = &ci;
        if (!device->GraphicsQueue().Submit(si, fences[slot].Handle())) { std::printf("frame %u: the submit failed\n", k); return 1; }
    }
    if (!device->WaitIdle() || !results->Invalidate()) { std::printf("wait or invalidate failed\n"); return 1; }
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;

    const auto* got = static_cast<const uint32_t*>(results->MappedData());
    uint32_t right = 0u;
    std::printf("what each frame's copy read:");
    for (uint32_t k = 0; k < kFrames; ++k) { std::printf(" %u", got[k]); right += got[k] == k ? 1u : 0u; }
    std::printf("\n\nframes that read their own number: %u of %u\n", right, kFrames);
    std::printf("validation errors: %llu\n", static_cast<unsigned long long>(errors));
    const bool ok = right == kFrames && errors == 0u;
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
