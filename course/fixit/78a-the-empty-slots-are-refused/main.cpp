// fixit 78a - "Four material slots, two of them empty." Run it, read what it reports, and fix Slots.hpp; leave main.cpp
// as it is. main.cpp makes, with your engine, a device with the nullDescriptor feature (your PlanRobustness and
// ApplyRobustness); one buffer of two materials, 256 bytes each, whose first words are 10 and 30; and four slots: the
// first material, empty, the second material, empty. It checks the slots' descriptors with your
// ValidateNullDescriptors, writes them, runs slots.comp, and passes when the slots read 10, 0, 30 and 0, nothing was
// reported, and the validation layer said nothing.
#include "Slots.hpp"

#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Descriptors/Robustness.hpp>
#include <Shaders/ShaderModule.hpp>

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

int main(int, char** argv)
{
    FRG::Core::Log::SetLevel(FRG::Core::LogLevel::Warning);   // the engine's progress lines left out; its errors stay
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit78a").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); return 2; }
    FRG::Descriptors::RobustnessRequest request;
    request.nullDescriptor = true;
    FRG::Descriptors::RobustnessChain chain;
    FRG::Devices::DeviceBuilder builder;
    builder.SetPresentRequired(false);
    {
        auto probe = FRG::Devices::DeviceBuilder(builder).Build(*instance);   // the GPU the builder chooses, asked first
        if (!probe) { std::printf("no device: %s\n", probe.GetError().Detail().c_str()); return 2; }
        auto plan = FRG::Descriptors::PlanRobustness(FRG::Descriptors::QueryRobustness(probe->PhysicalHandle()), request);
        if (!plan) { std::printf("this GPU cannot run the fixit: %s\n", plan.GetError().Detail().c_str()); return 2; }
        FRG::Descriptors::ApplyRobustness(builder, *plan, chain);
    }
    auto device = builder.Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); return 2; }
    auto allocator = FRG::GpuMemory::AllocatorBuilder().Build(*device);
    if (!allocator) { std::printf("no allocator: %s\n", allocator.GetError().Detail().c_str()); return 2; }
    FRG::Commands::CommandPoolDesc pd;
    pd.queueFamily = device->GraphicsQueue().FamilyIndex();
    auto pool = FRG::Commands::CommandPool::Create(*device, pd);
    if (!pool) { std::printf("no command pool\n"); return 2; }
    auto materials = FRG::Resources::BufferBuilder().SetSize(512).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                         .SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(*device, *allocator);
    auto out = FRG::Resources::BufferBuilder().SetSize(16).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                   .SetMemory(FRG::GpuMemory::MemoryUsage::HostCached).Build(*device, *allocator);
    if (!materials || !out) { std::printf("no buffers\n"); return 2; }
    uint32_t words[128] = {};
    words[0] = 10u;    // the first material's first word
    words[64] = 30u;   // the second's, 256 bytes on
    std::memcpy(materials->MappedData(), words, sizeof(words));
    std::memset(out->MappedData(), 0xEE, 16);
    if (!materials->Flush() || !out->Flush()) { std::printf("the buffers were not written\n"); return 2; }

    std::array<Slot, 4> slots{};
    slots[0].buffer = materials->Handle();
    slots[2].buffer = materials->Handle();
    slots[2].offset = 256u;
    const std::array<VkDescriptorBufferInfo, 4> infos = SlotInfos(slots);

    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
    const VkDevice d = device->Handle();
    const VkDescriptorSetLayoutBinding bindings[2] = {{0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 4u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                                      {1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    li.bindingCount = 2u;
    li.pBindings = bindings;
    VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
    vkCreateDescriptorSetLayout(d, &li, nullptr, &setLayout);
    const VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 5u};
    VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dpi.maxSets = 1u;
    dpi.poolSizeCount = 1u;
    dpi.pPoolSizes = &size;
    VkDescriptorPool dpool = VK_NULL_HANDLE;
    vkCreateDescriptorPool(d, &dpi, nullptr, &dpool);
    VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    dai.descriptorPool = dpool;
    dai.descriptorSetCount = 1u;
    dai.pSetLayouts = &setLayout;
    VkDescriptorSet set = VK_NULL_HANDLE;
    vkAllocateDescriptorSets(d, &dai, &set);
    const VkDescriptorBufferInfo outInfo{out->Handle(), 0u, VK_WHOLE_SIZE};
    VkWriteDescriptorSet writes[2]{};
    for (uint32_t k = 0; k < 2u; ++k)
    {
        writes[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[k].dstSet = set;
        writes[k].dstBinding = k;
        writes[k].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    }
    writes[0].descriptorCount = 4u;
    writes[0].pBufferInfo = infos.data();
    writes[1].descriptorCount = 1u;
    writes[1].pBufferInfo = &outInfo;
    const std::vector<std::string> problems = FRG::Descriptors::ValidateNullDescriptors(writes, true);
    for (const std::string& p : problems) std::printf("ValidateNullDescriptors: %s\n", p.c_str());
    std::fflush(stdout);   // before the layer's messages, which are not buffered
    vkUpdateDescriptorSets(d, 2u, writes, 0u, nullptr);

    auto pipeline = FRG::Pipelines::ComputePipelineBuilder().SetShader(folder / "slots.comp").AddDescriptorSetLayout(setLayout).Build(*device);
    if (!pipeline) { std::printf("the pipeline: %s\n", pipeline.GetError().Detail().c_str()); return 1; }
    const bool ran = static_cast<bool>(FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer cb) {
        pipeline->Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline->Layout(), 0u, 1u, &set, 0u, nullptr);
        vkCmdDispatch(cb, 1, 1, 1);
        VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_HOST_READ_BIT};
        vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);
    }));
    if (!out->Invalidate()) { std::printf("the output was not read back\n"); return 2; }
    const uint32_t want[4] = {10u, 0u, 30u, 0u};
    const auto* got = static_cast<const uint32_t*>(out->MappedData());
    uint32_t wrong = 0u;
    for (uint32_t k = 0; k < 4u; ++k)
    {
        std::printf("slot %u%s: read %u%s\n", k, slots[k].buffer == VK_NULL_HANDLE ? " (empty)" : "", got[k],
                    got[k] == want[k] ? "" : "  (wrong)");
        wrong += got[k] == want[k] ? 0u : 1u;
    }
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;
    vkDeviceWaitIdle(d);
    vkDestroyDescriptorPool(d, dpool, nullptr);
    vkDestroyDescriptorSetLayout(d, setLayout, nullptr);
    if (ran && wrong == 0u && errors == 0u && problems.empty()) { std::printf("PASS\n"); return 0; }
    std::string why;
    if (wrong) why += std::to_string(wrong) + " of 4 slots read wrong";
    if (!problems.empty()) why += std::string(why.empty() ? "" : "; ") + std::to_string(problems.size()) + " slots reported by ValidateNullDescriptors";
    if (errors) why += std::string(why.empty() ? "" : "; ") + "the validation layer reported errors";
    if (!ran) why += std::string(why.empty() ? "" : "; ") + "the dispatch did not run";
    std::printf("FAIL: %s\n", why.c_str());
    return 1;
}
