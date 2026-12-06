//@@ step 7
// Reference app — Lesson 77, bandwidth as the limit. Follows apps/lesson77/README.md against the engine's API: a
// benchmark of the course's own roofline. shader.comp reads and writes 8 bytes an element with 4 to 1024 FMAs between;
// each count is run twice, each run timed with GPU timestamps and logged, and the second run's results checked against
// the same arithmetic on the CPU. The picture: one pixel a count of FMAs, from its second run, green when its results
// were right, red when not, and blue in it when its two timestamps differed.
#include <Core/Arguments.hpp>
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Pipelines/Compute.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Shaders/ShaderModule.hpp>
#include <Shaders/SpirvReflection.hpp>
#include "../common/WritePng.hpp"

#include <algorithm>
#include <cmath>
//@@ step 8
#include <cstdio>
//@@ step 7
#include <cstdlib>
#include <filesystem>
#include <span>
#include <utility>
#include <vector>

FRG_LOG_CATEGORY_FILE(Lesson77)

namespace {
template <typename T> T Take(FRG::Core::Result<T>&& r, const char* what) {
    if (!r) { FRG::Core::LogError() << LogCategory() << what << " failed: " << r.GetError() << FRG::Core::End(); std::exit(1); }
    return std::move(r).Value();
}
void Fail(const char* what) { FRG::Core::LogError() << LogCategory() << what << FRG::Core::End(); std::exit(1); }
} // namespace

int main(int argc, char** argv)
{
    const auto args = FRG::Core::Arguments("lesson77", "Bandwidth as the limit")
        .AddOption("out", "Where to write the image", std::filesystem::path("frame.png")).SetShortName('o').ParseOrExit(argc, argv);
    const auto out = args.Get<std::filesystem::path>("out");
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    const uint32_t fmasFor[5] = {4, 16, 64, 256, 1024};
    constexpr uint32_t W = 5, H = 1, kCount = 1u << 22;   // 4 Mi elements, 32 MiB moved a run

    static VkPhysicalDeviceFeatures2 int64{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    int64.features.shaderInt64 = VK_TRUE;
    auto instance = Take(FRG::Devices::InstanceBuilder().SetApplicationName("lesson77").SetValidation(true).Build(), "Creating the instance");
    auto device = Take(FRG::Devices::DeviceBuilder().SetPresentRequired(false).SetBufferDeviceAddress(true).AddExtensionStruct(&int64).Build(instance),
                       "Creating the device");
    auto allocator = Take(FRG::GpuMemory::AllocatorBuilder().SetDeviceAddresses(true).Build(device), "Creating the allocator");
    FRG::Commands::CommandPoolDesc pd;
    pd.queueFamily = device.GraphicsQueue().FamilyIndex();
    auto pool = Take(FRG::Commands::CommandPool::Create(device, pd), "Creating the command pool");
    const VkDevice d = device.Handle();

    // The input, 4 Mi floats from 0 to 1, and the output, both reached by address.
    const VkBufferUsageFlags byAddress = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    auto input = Take(FRG::Resources::BufferBuilder().SetSize(kCount * 4).AddUsage(byAddress).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(device, allocator),
                      "Creating the input");
    auto output = Take(FRG::Resources::BufferBuilder().SetSize(kCount * 4).AddUsage(byAddress).SetMemory(FRG::GpuMemory::MemoryUsage::HostCached).Build(device, allocator),
                       "Creating the output");
    std::vector<float> values(kCount);
    for (uint32_t i = 0; i < kCount; ++i) values[i] = float(i % 1000u) / 1000.0f;
    if (!input.Write(std::as_bytes(std::span(values))) || !input.Flush()) Fail("Writing the input failed");
    struct Push { VkDeviceAddress in, out; uint32_t fmas; uint32_t unused; };
    Push push{Take(input.DeviceAddress(), "Asking the input's address"), Take(output.DeviceAddress(), "Asking the output's address"), 0, 0};

    auto code = Take(FRG::Shaders::LoadShaderCode(folder / "shader.comp", FRG::Shaders::ShaderStage::Compute), "Loading the shader");
    const auto reflected = Take(FRG::Shaders::ReflectSpirv(std::span<const uint32_t>(code.spirv)), "Reflecting the shader");
    const FRG::Pipelines::DispatchSize local{reflected.localSizeX, reflected.localSizeY, reflected.localSizeZ};
    auto pipeline = Take(FRG::Pipelines::ComputePipelineBuilder().SetShader(code).AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(Push))
                             .Build(device), "Building the compute pipeline");
    const FRG::Pipelines::DispatchSize groups = FRG::Pipelines::DispatchFor({kCount, 1, 1}, local);
    for (const std::string& m : FRG::Pipelines::ValidateDispatch(groups, local, FRG::Pipelines::QueryComputeLimits(device.PhysicalHandle()))) Fail(m.c_str());

//@@ step 8
    // Two timestamps around each dispatch, read with the device's period and the queue family's valid bits (Lesson 80).
    VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
    qi.queryType = VK_QUERY_TYPE_TIMESTAMP;
    qi.queryCount = 2;
    VkQueryPool queries = VK_NULL_HANDLE;
    if (vkCreateQueryPool(d, &qi, nullptr, &queries) != VK_SUCCESS) Fail("Creating the query pool failed");
    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(device.PhysicalHandle(), &props);
    uint32_t familyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device.PhysicalHandle(), &familyCount, nullptr);
    std::vector<VkQueueFamilyProperties> families(familyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(device.PhysicalHandle(), &familyCount, families.data());
    const uint32_t validBits = families[device.GraphicsQueue().FamilyIndex()].timestampValidBits;
    if (validBits == 0) Fail("The queue writes no timestamps");
    const uint64_t mask = validBits >= 64 ? ~0ull : (1ull << validBits) - 1ull;
//@@ step 7

    std::vector<uint8_t> pixels(size_t(W) * H * 4, 0);
    for (uint32_t run = 0; run < W; ++run)
    {
        push.fmas = fmasFor[run];
//@@ step 7 until 8
        if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
            pipeline.Bind(cb);
            vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(push), &push);
            vkCmdDispatch(cb, groups.x, groups.y, groups.z);
            VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_HOST_READ_BIT};
            vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);
        })) Fail("Running the dispatch failed");
        if (!output.Invalidate()) Fail("Reading the output back failed");
//@@ step 8
        double ns = 0.0;
        for (int attempt = 0; attempt < 2; ++attempt)   // twice: the first may pay for things the second does not
        {
        if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
            vkCmdResetQueryPool(cb, queries, 0, 2);
            pipeline.Bind(cb);
            vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(push), &push);
            vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, queries, 0);
            vkCmdDispatch(cb, groups.x, groups.y, groups.z);
            vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, queries, 1);
            VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_HOST_READ_BIT};
            vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);
        })) Fail("Running the dispatch failed");
        uint64_t stamps[2]{};
        if (vkGetQueryPoolResults(d, queries, 0, 2, sizeof stamps, stamps, 8, VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT) != VK_SUCCESS)
            Fail("Reading the timestamps failed");
        if (!output.Invalidate()) Fail("Reading the output back failed");
        ns = double((stamps[1] - stamps[0]) & mask) * props.limits.timestampPeriod;   // a wrap between them still counts
        char line[160];
        std::snprintf(line, sizeof line, "%4u FMAs an element, %3u FLOPs a byte, run %d: %8.2f ms, %6.2f GFLOP/s, %5.2f GB/s", push.fmas,
                      push.fmas * 2 / 8, attempt + 1, ns / 1e6, double(kCount) * push.fmas * 2.0 / ns, double(kCount) * 8.0 / ns);
        FRG::Core::LogInfo() << LogCategory() << line << FRG::Core::End();
        }
//@@ step 7

        // The same arithmetic on the CPU, for every 997th element: a benchmark that computes the wrong thing times nothing.
        const auto* got = static_cast<const float*>(output.MappedData());
        uint32_t wrong = 0;
        for (uint32_t i = 0; i < kCount; i += 997)
        {
            float a[4] = {values[i], values[i], values[i], values[i]};
            const float c[4] = {0.999f, 0.998f, 0.997f, 0.996f};
            for (uint32_t k = 0; k < push.fmas / 4; ++k)
                for (int j = 0; j < 4; ++j) a[j] = std::fma(a[j], c[j], 0.001f);
            const float want = a[0] + a[1] + a[2] + a[3];
            if (std::fabs(got[i] - want) > 1e-5f * std::max(1.0f, std::fabs(want))) ++wrong;
        }
        if (wrong) FRG::Core::LogError() << LogCategory() << push.fmas << " FMAs an element: " << wrong << " results wrong" << FRG::Core::End();
        pixels[size_t(run) * 4 + 0] = wrong ? 255 : 0;
        pixels[size_t(run) * 4 + 1] = wrong ? 0 : 255;
//@@ step 8
        pixels[size_t(run) * 4 + 2] = ns > 0.0 ? 255 : 0;   // the clock ran: the second run's stamps differ
//@@ step 7
        pixels[size_t(run) * 4 + 3] = 255;
    }
//@@ step 8
    vkDestroyQueryPool(d, queries, nullptr);
//@@ step 7
    if (!frgapp::WritePng(out, pixels, W, H)) Fail("Could not write the image");
    return 0;
}
//@@ end
