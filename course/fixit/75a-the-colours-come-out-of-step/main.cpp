// fixit 75a - "Four colours, by address." Run it, read what it reports, and fix colours.comp; leave main.cpp as it is.
// main.cpp makes, with your engine, a device with buffer device addresses, shaderInt64 and scalarBlockLayout; a buffer of
// four colours, red, green, blue, yellow, each 3 floats, 12 bytes, as a C++ struct of three floats lays them out; and
// an output of four uints. It runs colours.comp, the two addresses in its push constants, and passes when each output
// is its colour, packed, alpha 255.
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Shaders/ShaderModule.hpp>

#include <cstdio>
#include <filesystem>
#include <span>
#include <string>

int main(int, char** argv)
{
    FRG::Core::Log::SetLevel(FRG::Core::LogLevel::Warning);   // the engine's progress lines left out; its errors stay
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit75a").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); return 2; }
    static VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
    v12.scalarBlockLayout = VK_TRUE;
    static VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    f2.features.shaderInt64 = VK_TRUE;
    auto device = FRG::Devices::DeviceBuilder().SetPresentRequired(false).SetBufferDeviceAddress(true).AddExtensionStruct(&v12)
                      .AddExtensionStruct(&f2).Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); return 2; }
    auto allocator = FRG::GpuMemory::AllocatorBuilder().SetDeviceAddresses(true).Build(*device);
    if (!allocator) { std::printf("no allocator: %s\n", allocator.GetError().Detail().c_str()); return 2; }
    FRG::Commands::CommandPoolDesc pd;
    pd.queueFamily = device->GraphicsQueue().FamilyIndex();
    auto pool = FRG::Commands::CommandPool::Create(*device, pd);
    if (!pool) { std::printf("no command pool\n"); return 2; }
    const VkBufferUsageFlags usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    auto colours = FRG::Resources::BufferBuilder().SetSize(48).AddUsage(usage).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(*device, *allocator);
    auto out = FRG::Resources::BufferBuilder().SetSize(16).AddUsage(usage).SetMemory(FRG::GpuMemory::MemoryUsage::HostCached).Build(*device, *allocator);
    if (!colours || !out) { std::printf("no buffers\n"); return 2; }
    struct Rgb { float r, g, b; };   // 12 bytes
    const Rgb rgb[4] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {1, 1, 0}};
    if (!colours->Write(std::as_bytes(std::span(rgb))) || !colours->Flush()) { std::printf("the colours were not written\n"); return 2; }
    auto from = colours->DeviceAddress();
    auto to = out->DeviceAddress();
    if (!from || !to) { std::printf("no addresses\n"); return 2; }
    auto code = FRG::Shaders::LoadShaderCode(folder / "colours.comp", FRG::Shaders::ShaderStage::Compute);
    if (!code) { std::printf("colours.comp: %s\n", code.GetError().Detail().c_str()); return 1; }
    auto pipeline = FRG::Pipelines::ComputePipelineBuilder().SetShader(*code).AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0, 16).Build(*device);
    if (!pipeline) { std::printf("the pipeline: %s\n", pipeline.GetError().Detail().c_str()); return 1; }
    const uint64_t push[2] = {*from, *to};
    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
    const bool ran = static_cast<bool>(FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer cb) {
        pipeline->Bind(cb);
        vkCmdPushConstants(cb, pipeline->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(push), push);
        vkCmdDispatch(cb, 1, 1, 1);
        VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_HOST_READ_BIT};
        vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);
    }));
    if (!out->Invalidate()) { std::printf("the output was not read back\n"); return 2; }
    const char* names[4] = {"red", "green", "blue", "yellow"};
    const uint32_t want[4] = {0xFF0000FFu, 0xFF00FF00u, 0xFFFF0000u, 0xFF00FFFFu};
    const auto* got = static_cast<const uint32_t*>(out->MappedData());
    uint32_t wrong = 0u;
    for (uint32_t i = 0; i < 4u; ++i)
    {
        std::printf("colour %u, %s: r %u g %u b %u a %u%s\n", i, names[i], got[i] & 255u, (got[i] >> 8) & 255u, (got[i] >> 16) & 255u,
                    got[i] >> 24, got[i] == want[i] ? "" : "  (wrong)");
        wrong += got[i] == want[i] ? 0u : 1u;
    }
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;
    if (ran && wrong == 0u && errors == 0u) { std::printf("PASS\n"); return 0; }
    std::string why;
    if (wrong) why += std::to_string(wrong) + " of 4 colours are wrong";
    if (errors) why += std::string(why.empty() ? "" : "; ") + "the validation layer reported errors";
    if (!ran) why += std::string(why.empty() ? "" : "; ") + "the dispatch did not run";
    std::printf("FAIL: %s\n", why.c_str());
    return 1;
}
