// fixit 49a - "A pixel read back is its components as numbers." Run it, read what it reports, and fix Readback.hpp;
// leave main.cpp as it is.
// main.cpp clears a 1 x 1 image to the red of a warning light, (1, 0.1, 0.05, 1), on your Lesson 49 engine, once in
// R8G8B8A8_UNORM and once in B8G8R8A8_UNORM (the format most swapchains use), copies each out, and reads the pixel with
// PixelAt. It passes when both read as that red, to one step of 255, and the validation layer reports nothing.
#include "Readback.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
#include <Resources/Image.hpp>
#include <Resources/ImageView.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Core/VkNames.hpp>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

int main()
{
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 49a").AddRequiredLayer("VK_LAYER_KHRONOS_validation")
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

    const double want[4] = {1.0, 0.1, 0.05, 1.0};
    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
    bool right = true;
    for (VkFormat format : {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_B8G8R8A8_UNORM}) {
        auto image = FRG::Resources::ImageBuilder().SetExtent(1u, 1u).SetFormat(format)
                         .AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(*device, *allocator);
        auto readback = FRG::Resources::BufferBuilder().SetSize(4u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT)
                            .SetMemory(FRG::GpuMemory::MemoryUsage::HostCached).Build(*device, *allocator);
        if (!image || !readback) { std::printf("no image or buffer\n"); return 2; }
        FRG::Resources::ImageDesc shape;
        shape.extent = {1u, 1u};
        shape.format = format;
        const VkBufferImageCopy copy = FRG::Resources::MakeBufferImageCopy(shape, 0u, 0u, 1u);
        auto ran = FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer cb) {
            FRG::Resources::TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            const VkClearColorValue clear{{1.0f, 0.1f, 0.05f, 1.0f}};
            const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
            vkCmdClearColorImage(cb, image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &clear, 1u, &all);
            FRG::Resources::TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            vkCmdCopyImageToBuffer(cb, image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback->Handle(), 1u, &copy);
            FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        });
        if (!ran || !readback->Invalidate()) { std::printf("the copy did not run\n"); return 1; }
        std::byte bytes[4];
        std::memcpy(bytes, readback->MappedData(), 4u);
        const Pixel p = PixelAt(format, bytes);
        const double got[4] = {p.red, p.green, p.blue, p.alpha};
        bool ok = true;
        for (int i = 0; i < 4; ++i) ok = ok && std::abs(got[i] - want[i]) <= 1.0 / 255.0;
        std::printf("%-15s bytes %3d %3d %3d %3d: red %.3f, green %.3f, blue %.3f, alpha %.3f\n  %s\n", std::string(FRG::Core::NameOf(format).substr(10)).c_str(),
                    std::to_integer<int>(bytes[0]), std::to_integer<int>(bytes[1]), std::to_integer<int>(bytes[2]), std::to_integer<int>(bytes[3]),
                    p.red, p.green, p.blue, p.alpha, ok ? "the warning red" : "not the warning red");
        right = right && ok;
    }
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;
    std::printf("validation errors: %llu\n", static_cast<unsigned long long>(errors));
    const bool ok = right && errors == 0u;
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
