// fixit 51a - "A BC1 texture's mip chain in one buffer." Run it, read what it reports, and fix ChainLayout.hpp; leave
// main.cpp as it is.
// main.cpp makes a BC1 texture of 16 x 16 with its 5 mip levels on your Lesson 51 engine and fills it, with the regions
// Bc1ChainLayout gives, from a texture file whose levels a texture tool wrote one after another: 128, 32, 8, 8 and 8
// bytes. It copies each level back out to where the file has it, and passes when every level comes back as the file
// holds it, the chain is the size your ImageBytes says, and the validation layer reports nothing.
#include "ChainLayout.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Formats/Compressed.hpp>
#include <Devices/Device.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>

#include <cstdio>
#include <cstring>
#include <random>
#include <vector>

int main()
{
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 51a").AddRequiredLayer("VK_LAYER_KHRONOS_validation")
                        .SetValidation(true).Build();
    if (!instance) {
        std::printf("no instance: this fixit needs the validation layer (docs/WINDOWS-SETUP)\n");
        return 2;
    }
    auto device = FRG::Devices::DeviceBuilder().SetPresentRequired(false).Build(*instance);
    if (!device) { std::printf("no device\n"); return 2; }
    if (!FRG::Formats::HasFamily(device->PhysicalHandle(), FRG::Formats::CompressionFamily::Bc)) { std::printf("this GPU has no BC formats\n"); return 2; }
    auto allocator = FRG::GpuMemory::AllocatorBuilder().Build(*device);
    FRG::Commands::CommandPoolDesc poolDesc;
    poolDesc.queueFamily = device->GraphicsQueue().FamilyIndex();
    auto pool = FRG::Commands::CommandPool::Create(*device, poolDesc);
    if (!allocator || !pool) { std::printf("no allocator or pool\n"); return 2; }

    FRG::Resources::ImageDesc shape;
    shape.format = VK_FORMAT_BC1_RGBA_UNORM_BLOCK;
    shape.extent = {16u, 16u};
    shape.mipLevels = 5u;
    const ChainLayout layout = Bc1ChainLayout(shape);
    const auto want = FRG::Formats::ImageBytes(shape);
    std::printf("Bc1ChainLayout: %llu bytes; ImageBytes: %llu\n", static_cast<unsigned long long>(layout.bytes),
                static_cast<unsigned long long>(want ? *want : 0u));

    auto image = FRG::Resources::ImageBuilder().SetExtent(16u, 16u).SetFormat(shape.format).SetMipLevels(5u)
                     .AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_SAMPLED_BIT)
                     .Build(*device, *allocator);
    const VkDeviceSize room = 1024u;   // more than the chain needs, so that no copy runs past a buffer's end
    auto in = FRG::Resources::BufferBuilder().SetSize(room).AddUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(*device, *allocator);
    auto out = FRG::Resources::BufferBuilder().SetSize(room).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostCached).Build(*device, *allocator);
    if (!image || !in || !out) { std::printf("no image or buffers\n"); return 2; }
    const VkDeviceSize fileLevels[5] = {128u, 32u, 8u, 8u, 8u};   // the texture file, as the tool wrote it
    VkDeviceSize fileOffsets[5] = {};
    for (uint32_t level = 1; level < 5u; ++level) fileOffsets[level] = fileOffsets[level - 1] + fileLevels[level - 1];
    std::vector<std::byte> data(room);
    std::mt19937 random(51u);
    for (std::byte& b : data) b = std::byte(static_cast<uint8_t>(random()));
    std::memcpy(in->MappedData(), data.data(), data.size());
    std::memset(out->MappedData(), 0, room);

    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
    auto ran = FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer cb) {
        FRG::Resources::TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        vkCmdCopyBufferToImage(cb, in->Handle(), image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, static_cast<uint32_t>(layout.regions.size()),
                               layout.regions.data());
        FRG::Resources::TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        for (uint32_t level = 0; level < 5u; ++level)
        {
            const VkBufferImageCopy back = FRG::Resources::MakeBufferImageCopy(shape, level, 0u, 1u, fileOffsets[level]);
            vkCmdCopyImageToBuffer(cb, image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out->Handle(), 1u, &back);
        }
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });
    if (!ran || !out->Invalidate()) { std::printf("the copies did not run\n"); return 1; }
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;

    bool same = true;
    for (uint32_t level = 0; level < 5u; ++level)
    {
        const VkDeviceSize offset = fileOffsets[level];
        const bool back = std::memcmp(static_cast<const std::byte*>(out->MappedData()) + offset, data.data() + offset, fileLevels[level]) == 0;
        std::printf("level %u: the file has it at %3llu, Bc1ChainLayout at %3llu: %s\n", level, static_cast<unsigned long long>(offset),
                    static_cast<unsigned long long>(layout.regions[level].bufferOffset), back ? "as the file holds it" : "not the file's bytes");
        same = same && back;
    }
    std::printf("validation errors: %llu\n", static_cast<unsigned long long>(errors));
    const bool ok = same && errors == 0u && want && layout.bytes == *want;
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
