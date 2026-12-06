// fixit 55a - "Brighten every pixel of a picture once." Run it, read what it reports, and fix Groups.hpp; leave main.cpp
// as it is.
// main.cpp runs the brighten shader (BrightenSpirv.hpp, 8 x 8 pixels a group, with a bounds check) on your Lesson 55
// engine, over a picture of 100 x 75 pixels held in a buffer, with the groups GroupsFor gives. It passes when every
// pixel was brightened exactly once, the words after the picture are untouched, ValidateDispatch finds nothing wrong
// with the dispatch, and the validation layer reports nothing.
#include "BrightenSpirv.hpp"
#include "Groups.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Pipelines/Compute.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Pipelines/Pipeline.hpp>

#include <cstdio>
#include <cstring>
#include <span>
#include <string>
#include <vector>

int main()
{
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 55a").AddRequiredLayer("VK_LAYER_KHRONOS_validation")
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

    const uint32_t width = 100u, height = 75u, guard = 64u;   // the picture, and 64 words after it that are not its
    const VkDeviceSize bytes = VkDeviceSize{width * height + guard} * 4u;
    auto pixels = FRG::Resources::BufferBuilder().SetSize(bytes).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostCached)
                      .Build(*device, *allocator);
    auto setLayout = FRG::Descriptors::DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(*device);
    auto sets = FRG::Descriptors::DescriptorAllocator::Create(*device);
    if (!pixels || !setLayout || !sets) { std::printf("no buffer or descriptors\n"); return 2; }
    auto set = sets->Allocate(*setLayout);
    if (!set) { std::printf("no descriptor set\n"); return 2; }
    FRG::Descriptors::DescriptorWriter().WriteBuffer(0u, pixels->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(*device, *set);
    auto brighten = FRG::Pipelines::ComputePipelineBuilder().SetShader(std::span<const uint32_t>(fixit55::k_brighten_comp)).AddDescriptorSetLayout(*setLayout)
                        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, 8u).Build(*device);
    if (!brighten) { std::printf("no pipeline\n"); return 2; }
    std::memset(pixels->MappedData(), 0, bytes);

    const FRG::Pipelines::DispatchSize groups = GroupsFor(width, height);
    std::printf("GroupsFor(%u, %u): %u x %u groups of 8 x 8: %u x %u invocations\n", width, height, groups.x, groups.y, groups.x * 8u, groups.y * 8u);
    const std::vector<std::string> problems = FRG::Pipelines::ValidateDispatch(groups, FRG::Pipelines::DispatchSize{8u, 8u, 1u}, FRG::Pipelines::QueryComputeLimits(device->PhysicalHandle()));
    for (const std::string& p : problems) std::printf("ValidateDispatch: %s\n", p.c_str());

    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
    auto ran = FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer cb) {
        brighten->Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, brighten->Layout(), 0u, 1u, &*set, 0u, nullptr);
        const uint32_t size[2] = {width, height};
        vkCmdPushConstants(cb, brighten->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, 8u, size);
        vkCmdDispatch(cb, groups.x, groups.y, groups.z);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT);
    });
    if (!ran || !pixels->Invalidate()) { std::printf("the dispatch did not run\n"); return 1; }
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;

    const auto* v = static_cast<const uint32_t*>(pixels->MappedData());
    uint32_t once = 0u, never = 0u, twice = 0u, lastColumn = 0u, lastRow = 0u, touched = 0u;
    for (uint32_t y = 0; y < height; ++y)
        for (uint32_t x = 0; x < width; ++x)
        {
            const uint32_t n = v[y * width + x];
            once += n == 1u;
            twice += n > 1u;
            never += n == 0u;
            if (n != 0u && x > lastColumn) lastColumn = x;
            if (n != 0u && y > lastRow) lastRow = y;
        }
    for (uint32_t i = 0; i < guard; ++i) touched += v[width * height + i] != 0u;
    std::printf("of %u pixels: %u brightened once, %u more than once, %u never\n", width * height, once, twice, never);
    std::printf("the brightened pixels reach column %u and row %u, of columns 0 to %u and rows 0 to %u\n", lastColumn, lastRow,
                width - 1u, height - 1u);
    std::printf("words after the picture written: %u of %u\n", touched, guard);
    std::printf("validation errors: %llu\n", static_cast<unsigned long long>(errors));
    const bool ok = once == width * height && touched == 0u && problems.empty() && errors == 0u;
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
