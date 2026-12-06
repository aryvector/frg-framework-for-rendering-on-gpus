// fixit 48a - "A volume is filled a slice at a time." Run it, read what it reports, and fix Volume.hpp; leave main.cpp
// as it is.
// main.cpp makes a 3D image of fog on your Lesson 48 engine, 4 x 4 texels and 4 slices deep, one density a slice: 10 at
// the bottom, then 70, 130 and 190. It fills the image with SliceCopies' regions, copies the whole image back to a
// buffer, and reads each slice. It passes when every slice holds its own density and the validation layer reports
// nothing.
#include "Volume.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>

#include <cstdio>
#include <cstring>
#include <vector>

int main()
{
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 48a").AddRequiredLayer("VK_LAYER_KHRONOS_validation")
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

    constexpr uint32_t kSide = 4u, kSlices = 4u, kSliceBytes = kSide * kSide;
    FRG::Resources::ImageBuilder builder;
    builder.SetType(VK_IMAGE_TYPE_3D).SetExtent(kSide, kSide, kSlices).SetFormat(VK_FORMAT_R8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).SetDebugName("fog");
    auto fog = builder.Build(*device, *allocator);
    auto upload = FRG::Resources::BufferBuilder().SetSize(kSliceBytes * kSlices).AddUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT)
                      .SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).SetDebugName("upload").Build(*device, *allocator);
    auto readback = FRG::Resources::BufferBuilder().SetSize(kSliceBytes * kSlices).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT)
                        .SetMemory(FRG::GpuMemory::MemoryUsage::HostCached).SetDebugName("readback").Build(*device, *allocator);
    if (!fog || !upload || !readback) { std::printf("no image or buffers\n"); return 2; }

    const uint8_t density[kSlices] = {10u, 70u, 130u, 190u};
    std::vector<uint8_t> bytes;
    for (uint32_t z = 0u; z < kSlices; ++z) bytes.insert(bytes.end(), kSliceBytes, density[z]);
    std::memcpy(upload->MappedData(), bytes.data(), bytes.size());

    const std::vector<VkBufferImageCopy> regions = SliceCopies(builder.Desc(), kSliceBytes);
    const VkBufferImageCopy whole = FRG::Resources::MakeBufferImageCopy(builder.Desc(), 0u, 0u, 1u);
    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
    auto ran = FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer cb) {
        FRG::Resources::TransitionImage(cb, fog->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        const VkClearColorValue clear{};                                               // 0 everywhere first
        const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        vkCmdClearColorImage(cb, fog->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &clear, 1u, &all);
        VkMemoryBarrier2 between{};                                                    // the clear, then the copies
        between.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
        between.srcStageMask = between.dstStageMask = VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT;
        between.srcAccessMask = between.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        VkDependencyInfo dependency{};
        dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
        dependency.memoryBarrierCount = 1u;
        dependency.pMemoryBarriers = &between;
        vkCmdPipelineBarrier2(cb, &dependency);
        vkCmdCopyBufferToImage(cb, upload->Handle(), fog->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, uint32_t(regions.size()), regions.data());
        FRG::Resources::TransitionImage(cb, fog->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        vkCmdCopyImageToBuffer(cb, fog->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback->Handle(), 1u, &whole);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });
    if (!ran) { std::printf("the copies did not run\n"); return 1; }
    if (!readback->Invalidate()) { std::printf("invalidate failed\n"); return 1; }
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;

    uint8_t out[kSliceBytes * kSlices];
    std::memcpy(out, readback->MappedData(), sizeof out);
    bool right = true;
    for (uint32_t z = 0u; z < kSlices; ++z) {
        uint32_t wrong = 0u;
        for (uint32_t t = 0u; t < kSliceBytes; ++t) wrong += out[z * kSliceBytes + t] != density[z];
        std::printf("slice %u: texel 0 is %3u (the slice's density is %3u), %2u of its %u texels wrong\n", z, out[z * kSliceBytes],
                    density[z], wrong, kSliceBytes);
        right = right && wrong == 0u;
    }
    std::printf("validation errors: %llu\n", static_cast<unsigned long long>(errors));
    const bool ok = right && errors == 0u;
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
