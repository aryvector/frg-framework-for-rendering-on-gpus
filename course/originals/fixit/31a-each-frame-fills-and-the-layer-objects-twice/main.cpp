// fixit 31a - "Each frame's buffer comes out filled, so the order must be fine." Run it, read what it reports, and fix
// FrameFill.hpp; leave main.cpp as it is.
// main.cpp runs two frames of the colleague's fill pass on your Lesson 31 engine, with the validation layer on: each
// frame fills its own buffer through the same set, with fill.comp. It passes when both buffers are filled and the
// layer reports nothing.
#include "FrameFill.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <cstdio>
#include <cstring>

// fill.comp, compiled with glslangValidator -V --target-env vulkan1.3:
//   #version 450
//   layout(local_size_x = 64) in;
//   layout(set = 0, binding = 0) buffer Out { uint v[]; } outBuf;
//   void main() { const uint i = gl_GlobalInvocationID.x; outBuf.v[i] = i * 7u + 1u; }
static const uint32_t kFillComp[] = {
    0x07230203u, 0x00010600u, 0x0008000bu, 0x00000020u, 0x00000000u, 0x00020011u, 0x00000001u, 0x0006000bu,
    0x00000001u, 0x4c534c47u, 0x6474732eu, 0x3035342eu, 0x00000000u, 0x0003000eu, 0x00000000u, 0x00000001u,
    0x0007000fu, 0x00000005u, 0x00000004u, 0x6e69616du, 0x00000000u, 0x0000000bu, 0x00000013u, 0x00060010u,
    0x00000004u, 0x00000011u, 0x00000040u, 0x00000001u, 0x00000001u, 0x00030003u, 0x00000002u, 0x000001c2u,
    0x00040005u, 0x00000004u, 0x6e69616du, 0x00000000u, 0x00030005u, 0x00000008u, 0x00000069u, 0x00080005u,
    0x0000000bu, 0x475f6c67u, 0x61626f6cu, 0x766e496cu, 0x7461636fu, 0x496e6f69u, 0x00000044u, 0x00030005u,
    0x00000011u, 0x0074754fu, 0x00040006u, 0x00000011u, 0x00000000u, 0x00000076u, 0x00040005u, 0x00000013u,
    0x4274756fu, 0x00006675u, 0x00040047u, 0x0000000bu, 0x0000000bu, 0x0000001cu, 0x00040047u, 0x00000010u,
    0x00000006u, 0x00000004u, 0x00030047u, 0x00000011u, 0x00000002u, 0x00050048u, 0x00000011u, 0x00000000u,
    0x00000023u, 0x00000000u, 0x00040047u, 0x00000013u, 0x00000021u, 0x00000000u, 0x00040047u, 0x00000013u,
    0x00000022u, 0x00000000u, 0x00020013u, 0x00000002u, 0x00030021u, 0x00000003u, 0x00000002u, 0x00040015u,
    0x00000006u, 0x00000020u, 0x00000000u, 0x00040020u, 0x00000007u, 0x00000007u, 0x00000006u, 0x00040017u,
    0x00000009u, 0x00000006u, 0x00000003u, 0x00040020u, 0x0000000au, 0x00000001u, 0x00000009u, 0x0004003bu,
    0x0000000au, 0x0000000bu, 0x00000001u, 0x0004002bu, 0x00000006u, 0x0000000cu, 0x00000000u, 0x00040020u,
    0x0000000du, 0x00000001u, 0x00000006u, 0x0003001du, 0x00000010u, 0x00000006u, 0x0003001eu, 0x00000011u,
    0x00000010u, 0x00040020u, 0x00000012u, 0x0000000cu, 0x00000011u, 0x0004003bu, 0x00000012u, 0x00000013u,
    0x0000000cu, 0x00040015u, 0x00000014u, 0x00000020u, 0x00000001u, 0x0004002bu, 0x00000014u, 0x00000015u,
    0x00000000u, 0x0004002bu, 0x00000006u, 0x00000018u, 0x00000007u, 0x0004002bu, 0x00000006u, 0x0000001au,
    0x00000001u, 0x00040020u, 0x0000001cu, 0x0000000cu, 0x00000006u, 0x0004002bu, 0x00000006u, 0x0000001eu,
    0x00000040u, 0x0006002cu, 0x00000009u, 0x0000001fu, 0x0000001eu, 0x0000001au, 0x0000001au, 0x00050036u,
    0x00000002u, 0x00000004u, 0x00000000u, 0x00000003u, 0x000200f8u, 0x00000005u, 0x0004003bu, 0x00000007u,
    0x00000008u, 0x00000007u, 0x00050041u, 0x0000000du, 0x0000000eu, 0x0000000bu, 0x0000000cu, 0x0004003du,
    0x00000006u, 0x0000000fu, 0x0000000eu, 0x0003003eu, 0x00000008u, 0x0000000fu, 0x0004003du, 0x00000006u,
    0x00000016u, 0x00000008u, 0x0004003du, 0x00000006u, 0x00000017u, 0x00000008u, 0x00050084u, 0x00000006u,
    0x00000019u, 0x00000017u, 0x00000018u, 0x00050080u, 0x00000006u, 0x0000001bu, 0x00000019u, 0x0000001au,
    0x00060041u, 0x0000001cu, 0x0000001du, 0x00000013u, 0x00000015u, 0x00000016u, 0x0003003eu, 0x0000001du,
    0x0000001bu, 0x000100fdu, 0x00010038u,
};

int main()
{
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 31a").AddRequiredLayer("VK_LAYER_KHRONOS_validation")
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

    constexpr uint32_t kCount = 256u;
    auto layout = FRG::Descriptors::DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                      .SetDebugName("fill").Build(*device);
    auto sets = FRG::Descriptors::DescriptorAllocatorBuilder().Build(*device);
    if (!layout || !sets) { std::printf("no set layout or allocator\n"); return 1; }
    auto set = sets->Allocate(*layout);
    if (!set) { std::printf("no set\n"); return 1; }

    VkShaderModuleCreateInfo mi{};
    mi.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO; mi.codeSize = sizeof kFillComp; mi.pCode = kFillComp;
    VkShaderModule module = VK_NULL_HANDLE;
    const VkDescriptorSetLayout setLayout = layout->Handle();
    VkPipelineLayoutCreateInfo li{};
    li.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO; li.setLayoutCount = 1u; li.pSetLayouts = &setLayout;
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    if (vkCreateShaderModule(device->Handle(), &mi, nullptr, &module) != VK_SUCCESS ||
        vkCreatePipelineLayout(device->Handle(), &li, nullptr, &pipelineLayout) != VK_SUCCESS) { std::printf("no pipeline layout\n"); return 1; }
    VkComputePipelineCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO; ci.layout = pipelineLayout;
    ci.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; ci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    ci.stage.module = module; ci.stage.pName = "main";
    VkPipeline pipeline = VK_NULL_HANDLE;
    const VkResult made = vkCreateComputePipelines(device->Handle(), VK_NULL_HANDLE, 1u, &ci, nullptr, &pipeline);
    vkDestroyShaderModule(device->Handle(), module, nullptr);
    if (made != VK_SUCCESS) { std::printf("no pipeline\n"); return 1; }

    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
    uint32_t filledFrames = 0u;
    for (int frame = 0; frame < 2; ++frame) {
        auto output = FRG::Resources::BufferBuilder().SetSize(kCount * 4u).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                          .SetMemory(FRG::GpuMemory::MemoryUsage::HostCached).SetDebugName(frame == 0 ? "frame 0" : "frame 1").Build(*device, *allocator);
        auto cb = pool->AllocatePrimary();
        if (!output || !cb) { std::printf("no buffer or command buffer\n"); return 1; }
        std::memset(output->MappedData(), 0, kCount * 4u);
        if (!RunFrame(*device, *cb, pipeline, pipelineLayout, *set, output->Handle(), kCount / 64u)) {
            std::printf("frame %d did not run\n", frame); return 1;
        }
        if (!output->Invalidate()) { std::printf("invalidate failed\n"); return 1; }
        const uint32_t* v = static_cast<const uint32_t*>(output->MappedData());
        bool filled = true;
        for (uint32_t i = 0; i < kCount; ++i) filled = filled && v[i] == i * 7u + 1u;
        std::printf("frame %d: its buffer %s\n", frame, filled ? "filled" : "NOT filled");
        filledFrames += filled ? 1u : 0u;
    }
    vkDestroyPipeline(device->Handle(), pipeline, nullptr);
    vkDestroyPipelineLayout(device->Handle(), pipelineLayout, nullptr);
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;
    std::printf("\nframes filled: %u of 2\n", filledFrames);
    std::printf("validation errors: %llu\n", static_cast<unsigned long long>(errors));
    const bool ok = filledFrames == 2u && errors == 0u;
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
