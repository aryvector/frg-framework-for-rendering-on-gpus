// fixit 32a - "One set, two dynamic offsets per object: it validates cleanly, so it must be right." Run it, read what
// it reports, and fix ObjectPass.hpp; leave main.cpp as it is.
// main.cpp runs the colleague's pass for 4 objects on your Lesson 32 engine, with the validation layer on: one set,
// bound once per object with that object's two dynamic offsets, and double.comp, which writes each input word times 2
// plus 1 into the output. Each object's input is its own numbers. It passes when every object's output is its own input
// doubled plus 1 and the layer reports nothing.
#include "ObjectPass.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <cstdio>
#include <cstring>
#include <vector>

// double.comp, compiled with glslangValidator -V --target-env vulkan1.3:
//   #version 450
//   layout(local_size_x = 64) in;
//   layout(set = 0, binding = 0) readonly buffer In { uint v[]; } src;
//   layout(set = 0, binding = 1) buffer Out { uint v[]; } dst;
//   void main() { const uint i = gl_GlobalInvocationID.x; dst.v[i] = src.v[i] * 2u + 1u; }
static const uint32_t kDoubleComp[] = {
    0x07230203u, 0x00010600u, 0x0008000bu, 0x00000026u, 0x00000000u, 0x00020011u, 0x00000001u, 0x0006000bu,
    0x00000001u, 0x4c534c47u, 0x6474732eu, 0x3035342eu, 0x00000000u, 0x0003000eu, 0x00000000u, 0x00000001u,
    0x0008000fu, 0x00000005u, 0x00000004u, 0x6e69616du, 0x00000000u, 0x0000000bu, 0x00000013u, 0x0000001au,
    0x00060010u, 0x00000004u, 0x00000011u, 0x00000040u, 0x00000001u, 0x00000001u, 0x00030003u, 0x00000002u,
    0x000001c2u, 0x00040005u, 0x00000004u, 0x6e69616du, 0x00000000u, 0x00030005u, 0x00000008u, 0x00000069u,
    0x00080005u, 0x0000000bu, 0x475f6c67u, 0x61626f6cu, 0x766e496cu, 0x7461636fu, 0x496e6f69u, 0x00000044u,
    0x00030005u, 0x00000011u, 0x0074754fu, 0x00040006u, 0x00000011u, 0x00000000u, 0x00000076u, 0x00030005u,
    0x00000013u, 0x00747364u, 0x00030005u, 0x00000018u, 0x00006e49u, 0x00040006u, 0x00000018u, 0x00000000u,
    0x00000076u, 0x00030005u, 0x0000001au, 0x00637273u, 0x00040047u, 0x0000000bu, 0x0000000bu, 0x0000001cu,
    0x00040047u, 0x00000010u, 0x00000006u, 0x00000004u, 0x00030047u, 0x00000011u, 0x00000002u, 0x00050048u,
    0x00000011u, 0x00000000u, 0x00000023u, 0x00000000u, 0x00040047u, 0x00000013u, 0x00000021u, 0x00000001u,
    0x00040047u, 0x00000013u, 0x00000022u, 0x00000000u, 0x00040047u, 0x00000017u, 0x00000006u, 0x00000004u,
    0x00030047u, 0x00000018u, 0x00000002u, 0x00040048u, 0x00000018u, 0x00000000u, 0x00000018u, 0x00050048u,
    0x00000018u, 0x00000000u, 0x00000023u, 0x00000000u, 0x00030047u, 0x0000001au, 0x00000018u, 0x00040047u,
    0x0000001au, 0x00000021u, 0x00000000u, 0x00040047u, 0x0000001au, 0x00000022u, 0x00000000u, 0x00020013u,
    0x00000002u, 0x00030021u, 0x00000003u, 0x00000002u, 0x00040015u, 0x00000006u, 0x00000020u, 0x00000000u,
    0x00040020u, 0x00000007u, 0x00000007u, 0x00000006u, 0x00040017u, 0x00000009u, 0x00000006u, 0x00000003u,
    0x00040020u, 0x0000000au, 0x00000001u, 0x00000009u, 0x0004003bu, 0x0000000au, 0x0000000bu, 0x00000001u,
    0x0004002bu, 0x00000006u, 0x0000000cu, 0x00000000u, 0x00040020u, 0x0000000du, 0x00000001u, 0x00000006u,
    0x0003001du, 0x00000010u, 0x00000006u, 0x0003001eu, 0x00000011u, 0x00000010u, 0x00040020u, 0x00000012u,
    0x0000000cu, 0x00000011u, 0x0004003bu, 0x00000012u, 0x00000013u, 0x0000000cu, 0x00040015u, 0x00000014u,
    0x00000020u, 0x00000001u, 0x0004002bu, 0x00000014u, 0x00000015u, 0x00000000u, 0x0003001du, 0x00000017u,
    0x00000006u, 0x0003001eu, 0x00000018u, 0x00000017u, 0x00040020u, 0x00000019u, 0x0000000cu, 0x00000018u,
    0x0004003bu, 0x00000019u, 0x0000001au, 0x0000000cu, 0x00040020u, 0x0000001cu, 0x0000000cu, 0x00000006u,
    0x0004002bu, 0x00000006u, 0x0000001fu, 0x00000002u, 0x0004002bu, 0x00000006u, 0x00000021u, 0x00000001u,
    0x0004002bu, 0x00000006u, 0x00000024u, 0x00000040u, 0x0006002cu, 0x00000009u, 0x00000025u, 0x00000024u,
    0x00000021u, 0x00000021u, 0x00050036u, 0x00000002u, 0x00000004u, 0x00000000u, 0x00000003u, 0x000200f8u,
    0x00000005u, 0x0004003bu, 0x00000007u, 0x00000008u, 0x00000007u, 0x00050041u, 0x0000000du, 0x0000000eu,
    0x0000000bu, 0x0000000cu, 0x0004003du, 0x00000006u, 0x0000000fu, 0x0000000eu, 0x0003003eu, 0x00000008u,
    0x0000000fu, 0x0004003du, 0x00000006u, 0x00000016u, 0x00000008u, 0x0004003du, 0x00000006u, 0x0000001bu,
    0x00000008u, 0x00060041u, 0x0000001cu, 0x0000001du, 0x0000001au, 0x00000015u, 0x0000001bu, 0x0004003du,
    0x00000006u, 0x0000001eu, 0x0000001du, 0x00050084u, 0x00000006u, 0x00000020u, 0x0000001eu, 0x0000001fu,
    0x00050080u, 0x00000006u, 0x00000022u, 0x00000020u, 0x00000021u, 0x00060041u, 0x0000001cu, 0x00000023u,
    0x00000013u, 0x00000015u, 0x00000016u, 0x0003003eu, 0x00000023u, 0x00000022u, 0x000100fdu, 0x00010038u,
};

int main()
{
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 32a").AddRequiredLayer("VK_LAYER_KHRONOS_validation")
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

    constexpr uint32_t kObjects = 4u, kWords = 64u;
    const uint32_t stride = uint32_t(FRG::Descriptors::DynamicStride(kWords * 4u, device->Properties().limits.minStorageBufferOffsetAlignment));
    // One buffer for every input slice, one for every output slice; the inputs start one slice in (a header slice first).
    auto inputs = FRG::Resources::BufferBuilder().SetSize(stride * (kObjects + 1u)).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                      .SetMemory(FRG::GpuMemory::MemoryUsage::HostCached).SetDebugName("inputs").Build(*device, *allocator);
    auto outputs = FRG::Resources::BufferBuilder().SetSize(stride * (kObjects + 1u)).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                       .SetMemory(FRG::GpuMemory::MemoryUsage::HostCached).SetDebugName("outputs").Build(*device, *allocator);
    if (!inputs || !outputs) { std::printf("no buffers\n"); return 2; }
    std::memset(inputs->MappedData(), 0, stride * (kObjects + 1u));
    std::memset(outputs->MappedData(), 0, stride * (kObjects + 1u));
    for (uint32_t o = 0; o < kObjects; ++o)
        for (uint32_t i = 0; i < kWords; ++i)
            static_cast<uint32_t*>(inputs->MappedData())[((o + 1u) * stride) / 4u + i] = 1000u * (o + 1u) + i;   // object o's numbers
    if (!inputs->Flush()) { std::printf("flush failed\n"); return 1; }

    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
    auto layout = MakeObjectLayout(*device);
    auto sets = FRG::Descriptors::DescriptorAllocatorBuilder().SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 2u).Build(*device);
    if (!layout || !sets) { std::printf("no set layout or allocator\n"); return 1; }
    auto set = sets->Allocate(*layout);
    if (!set) { std::printf("no set\n"); return 1; }
    FRG::Descriptors::DescriptorWriter()
        .WriteBuffer(0u, inputs->Handle(), 0u, kWords * 4u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC)
        .WriteBuffer(1u, outputs->Handle(), 0u, kWords * 4u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC)
        .Update(*device, *set);

    VkShaderModuleCreateInfo mi{};
    mi.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO; mi.codeSize = sizeof kDoubleComp; mi.pCode = kDoubleComp;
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

    auto ran = FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer cb) {
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        for (uint32_t o = 0u; o < kObjects; ++o) {
            const std::array<uint32_t, 2> offsets = ObjectOffsets(o, stride, stride, 0u);   // inputs from slice 1, outputs from 0
            FRG::Descriptors::BindDescriptorSet(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipelineLayout, 0u, *set, offsets);
            vkCmdDispatch(cb, 1u, 1u, 1u);
        }
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT);
    });
    vkDestroyPipeline(device->Handle(), pipeline, nullptr);
    vkDestroyPipelineLayout(device->Handle(), pipelineLayout, nullptr);
    if (!ran) { std::printf("the pass did not run: %s\n", ran.GetError().Detail().c_str()); return 1; }
    if (!outputs->Invalidate() || !inputs->Invalidate()) { std::printf("invalidate failed\n"); return 1; }
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;

    uint32_t right = 0u;
    for (uint32_t o = 0; o < kObjects; ++o) {
        const uint32_t* out = static_cast<const uint32_t*>(outputs->MappedData()) + (o * stride) / 4u;
        bool ok = true;
        for (uint32_t i = 0; i < kWords; ++i) ok = ok && out[i] == (1000u * (o + 1u) + i) * 2u + 1u;
        std::printf("object %u: output word 0 is %u, expected %u: %s\n", o, out[0], (1000u * (o + 1u)) * 2u + 1u, ok ? "right" : "WRONG");
        right += ok ? 1u : 0u;
    }
    std::printf("\nobjects right: %u of %u\n", right, kObjects);
    std::printf("validation errors: %llu\n", static_cast<unsigned long long>(errors));
    const bool ok = right == kObjects && errors == 0u;
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
