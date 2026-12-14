// fixit 30a - "Every particle moves, so the set layout must be right." Run it, read what it reports, and fix
// ParticleSets.hpp; leave main.cpp as it is.
// main.cpp moves 1000 particles one step with the particle shader below, through a set made with the colleague's set
// layout, on your Lesson 30 engine, with the validation layer on. It passes when every particle has moved by the step
// and the layer reports nothing. Each descriptor is written with the type its binding has in the set layout.
#include "ParticleSets.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace
{
// The engine's log as the console shows it, but without the time and the file and line each record came from: those
// differ from run to run, and from your engine's files to the course's, so this way your run reads like the page's.
class PlainSink final : public FRG::Core::LogSink
{
public:
    void Write(const FRG::Core::LogRecord& r) override
    {
        std::printf("%-9s%-18s%s\n", std::string(FRG::Core::NameOf(r.level)).c_str(), r.category.c_str(), r.message.c_str());
    }
};
} // namespace

// step.comp, compiled with glslangValidator -V --target-env vulkan1.3:
//   #version 450
//   layout(local_size_x = 64) in;
//   layout(set = 0, binding = 0) buffer Positions { float x[]; } pos;
//   layout(set = 0, binding = 1) readonly buffer Params { float step; uint count; } params;
//   void main()
//   {
//       const uint i = gl_GlobalInvocationID.x;
//       if (i < params.count)
//           pos.x[i] += params.step;
//   }
static const uint32_t kStepComp[] = {
    0x07230203u, 0x00010600u, 0x0008000bu, 0x0000002eu, 0x00000000u, 0x00020011u, 0x00000001u, 0x0006000bu,
    0x00000001u, 0x4c534c47u, 0x6474732eu, 0x3035342eu, 0x00000000u, 0x0003000eu, 0x00000000u, 0x00000001u,
    0x0008000fu, 0x00000005u, 0x00000004u, 0x6e69616du, 0x00000000u, 0x0000000bu, 0x00000014u, 0x00000021u,
    0x00060010u, 0x00000004u, 0x00000011u, 0x00000040u, 0x00000001u, 0x00000001u, 0x00030003u, 0x00000002u,
    0x000001c2u, 0x00040005u, 0x00000004u, 0x6e69616du, 0x00000000u, 0x00030005u, 0x00000008u, 0x00000069u,
    0x00080005u, 0x0000000bu, 0x475f6c67u, 0x61626f6cu, 0x766e496cu, 0x7461636fu, 0x496e6f69u, 0x00000044u,
    0x00040005u, 0x00000012u, 0x61726150u, 0x0000736du, 0x00050006u, 0x00000012u, 0x00000000u, 0x70657473u,
    0x00000000u, 0x00050006u, 0x00000012u, 0x00000001u, 0x6e756f63u, 0x00000074u, 0x00040005u, 0x00000014u,
    0x61726170u, 0x0000736du, 0x00050005u, 0x0000001fu, 0x69736f50u, 0x6e6f6974u, 0x00000073u, 0x00040006u,
    0x0000001fu, 0x00000000u, 0x00000078u, 0x00030005u, 0x00000021u, 0x00736f70u, 0x00040047u, 0x0000000bu,
    0x0000000bu, 0x0000001cu, 0x00030047u, 0x00000012u, 0x00000002u, 0x00040048u, 0x00000012u, 0x00000000u,
    0x00000018u, 0x00050048u, 0x00000012u, 0x00000000u, 0x00000023u, 0x00000000u, 0x00040048u, 0x00000012u,
    0x00000001u, 0x00000018u, 0x00050048u, 0x00000012u, 0x00000001u, 0x00000023u, 0x00000004u, 0x00030047u,
    0x00000014u, 0x00000018u, 0x00040047u, 0x00000014u, 0x00000021u, 0x00000001u, 0x00040047u, 0x00000014u,
    0x00000022u, 0x00000000u, 0x00040047u, 0x0000001eu, 0x00000006u, 0x00000004u, 0x00030047u, 0x0000001fu,
    0x00000002u, 0x00050048u, 0x0000001fu, 0x00000000u, 0x00000023u, 0x00000000u, 0x00040047u, 0x00000021u,
    0x00000021u, 0x00000000u, 0x00040047u, 0x00000021u, 0x00000022u, 0x00000000u, 0x00020013u, 0x00000002u,
    0x00030021u, 0x00000003u, 0x00000002u, 0x00040015u, 0x00000006u, 0x00000020u, 0x00000000u, 0x00040020u,
    0x00000007u, 0x00000007u, 0x00000006u, 0x00040017u, 0x00000009u, 0x00000006u, 0x00000003u, 0x00040020u,
    0x0000000au, 0x00000001u, 0x00000009u, 0x0004003bu, 0x0000000au, 0x0000000bu, 0x00000001u, 0x0004002bu,
    0x00000006u, 0x0000000cu, 0x00000000u, 0x00040020u, 0x0000000du, 0x00000001u, 0x00000006u, 0x00030016u,
    0x00000011u, 0x00000020u, 0x0004001eu, 0x00000012u, 0x00000011u, 0x00000006u, 0x00040020u, 0x00000013u,
    0x0000000cu, 0x00000012u, 0x0004003bu, 0x00000013u, 0x00000014u, 0x0000000cu, 0x00040015u, 0x00000015u,
    0x00000020u, 0x00000001u, 0x0004002bu, 0x00000015u, 0x00000016u, 0x00000001u, 0x00040020u, 0x00000017u,
    0x0000000cu, 0x00000006u, 0x00020014u, 0x0000001au, 0x0003001du, 0x0000001eu, 0x00000011u, 0x0003001eu,
    0x0000001fu, 0x0000001eu, 0x00040020u, 0x00000020u, 0x0000000cu, 0x0000001fu, 0x0004003bu, 0x00000020u,
    0x00000021u, 0x0000000cu, 0x0004002bu, 0x00000015u, 0x00000022u, 0x00000000u, 0x00040020u, 0x00000024u,
    0x0000000cu, 0x00000011u, 0x0004002bu, 0x00000006u, 0x0000002bu, 0x00000040u, 0x0004002bu, 0x00000006u,
    0x0000002cu, 0x00000001u, 0x0006002cu, 0x00000009u, 0x0000002du, 0x0000002bu, 0x0000002cu, 0x0000002cu,
    0x00050036u, 0x00000002u, 0x00000004u, 0x00000000u, 0x00000003u, 0x000200f8u, 0x00000005u, 0x0004003bu,
    0x00000007u, 0x00000008u, 0x00000007u, 0x00050041u, 0x0000000du, 0x0000000eu, 0x0000000bu, 0x0000000cu,
    0x0004003du, 0x00000006u, 0x0000000fu, 0x0000000eu, 0x0003003eu, 0x00000008u, 0x0000000fu, 0x0004003du,
    0x00000006u, 0x00000010u, 0x00000008u, 0x00050041u, 0x00000017u, 0x00000018u, 0x00000014u, 0x00000016u,
    0x0004003du, 0x00000006u, 0x00000019u, 0x00000018u, 0x000500b0u, 0x0000001au, 0x0000001bu, 0x00000010u,
    0x00000019u, 0x000300f7u, 0x0000001du, 0x00000000u, 0x000400fau, 0x0000001bu, 0x0000001cu, 0x0000001du,
    0x000200f8u, 0x0000001cu, 0x0004003du, 0x00000006u, 0x00000023u, 0x00000008u, 0x00050041u, 0x00000024u,
    0x00000025u, 0x00000014u, 0x00000022u, 0x0004003du, 0x00000011u, 0x00000026u, 0x00000025u, 0x00060041u,
    0x00000024u, 0x00000027u, 0x00000021u, 0x00000022u, 0x00000023u, 0x0004003du, 0x00000011u, 0x00000028u,
    0x00000027u, 0x00050081u, 0x00000011u, 0x00000029u, 0x00000028u, 0x00000026u, 0x00060041u, 0x00000024u,
    0x0000002au, 0x00000021u, 0x00000022u, 0x00000023u, 0x0003003eu, 0x0000002au, 0x00000029u, 0x000200f9u,
    0x0000001du, 0x000200f8u, 0x0000001du, 0x000100fdu, 0x00010038u,
};

int main()
{
    FRG::Core::Log::AddSink(std::make_shared<PlainSink>());
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 30a").AddRequiredLayer("VK_LAYER_KHRONOS_validation")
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

    constexpr uint32_t kCount = 1000u;
    constexpr float kStep = 0.25f;
    const VkBufferUsageFlags both = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
    auto positions = FRG::Resources::BufferBuilder().SetSize(kCount * 4u).AddUsage(both).SetMemory(FRG::GpuMemory::MemoryUsage::HostCached)
                         .SetDebugName("positions").Build(*device, *allocator);
    auto params = FRG::Resources::BufferBuilder().SetSize(256u).AddUsage(both).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible)
                      .SetDebugName("params").Build(*device, *allocator);
    if (!positions || !params) { std::printf("no buffers\n"); return 2; }
    std::vector<float> start(kCount);
    for (uint32_t i = 0; i < kCount; ++i) start[i] = float(i) * 0.5f;
    std::memcpy(positions->MappedData(), start.data(), kCount * 4u);
    struct { float step; uint32_t count; } p{kStep, kCount};
    std::memcpy(params->MappedData(), &p, sizeof p);
    if (!positions->Flush() || !params->Flush()) { std::printf("flush failed\n"); return 1; }

    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
    auto layout = MakeParticleLayout(*device, kStepComp);
    if (!layout) { std::printf("no set layout: %s\n", layout.GetError().Detail().c_str()); return 1; }
    auto sets = FRG::Descriptors::DescriptorAllocatorBuilder().Build(*device);
    if (!sets) { std::printf("no allocator\n"); return 1; }
    auto set = sets->Allocate(*layout);
    if (!set) { std::printf("no set: %s\n", set.GetError().Detail().c_str()); return 1; }

    // The two buffers into the set, each written as the type its binding has in the set layout.
    const VkBuffer buffers[2] = {positions->Handle(), params->Handle()};
    std::vector<VkDescriptorBufferInfo> infos;
    std::vector<VkWriteDescriptorSet> writes;
    infos.reserve(layout->Bindings().size());
    for (const FRG::Descriptors::DescriptorBinding& b : layout->Bindings()) {
        if (b.binding > 1u) continue;
        infos.push_back(VkDescriptorBufferInfo{buffers[b.binding], 0u, VK_WHOLE_SIZE});
        VkWriteDescriptorSet w{};
        w.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w.dstSet = *set; w.dstBinding = b.binding;
        w.descriptorCount = 1u; w.descriptorType = b.type; w.pBufferInfo = &infos.back();
        writes.push_back(w);
    }
    vkUpdateDescriptorSets(device->Handle(), uint32_t(writes.size()), writes.data(), 0u, nullptr);

    // The pipeline, by hand: its layout is the one set layout.
    VkShaderModuleCreateInfo mi{};
    mi.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO; mi.codeSize = sizeof kStepComp; mi.pCode = kStepComp;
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
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipelineLayout, 0u, 1u, &*set, 0u, nullptr);
        vkCmdDispatch(cb, (kCount + 63u) / 64u, 1u, 1u);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT);
    });
    vkDestroyPipeline(device->Handle(), pipeline, nullptr);
    vkDestroyPipelineLayout(device->Handle(), pipelineLayout, nullptr);
    if (!ran) { std::printf("the step did not run: %s\n", ran.GetError().Detail().c_str()); return 1; }
    if (!positions->Invalidate()) { std::printf("invalidate failed\n"); return 1; }
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;

    uint32_t moved = 0;
    const float* x = static_cast<const float*>(positions->MappedData());
    for (uint32_t i = 0; i < kCount; ++i) moved += std::fabs(x[i] - (start[i] + kStep)) < 1e-6f ? 1u : 0u;
    std::printf("\nparticles: %u of %u moved by the step\n", moved, kCount);
    std::printf("validation errors: %llu\n", static_cast<unsigned long long>(errors));
    const bool ok = moved == kCount && errors == 0u;
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
