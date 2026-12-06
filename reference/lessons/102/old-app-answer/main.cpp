//@@ step 7
// Reference app — Lesson 102, variable rate shading. Follows apps/lesson102/README.md against the engine's API: the
// previous frame read from previous_frame.png into a sampled image; shader.comp deciding a shading rate for each 8 x 8
// tile into a 16 x 16 R8_UINT storage image; the rates read back and written to --out as grey, each pixel's value the
// rate's code. And whether this device offers VK_KHR_fragment_shading_rate, which would apply the rates.
#include <Core/Arguments.hpp>
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Pipelines/Compute.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <Formats/FormatSupport.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Resources/Sampler.hpp>
#include <Shaders/ShaderModule.hpp>
#include <Shaders/SpirvReflection.hpp>
#include "../common/ReadPng.hpp"
#include "../common/WritePng.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <vector>

FRG_LOG_CATEGORY_FILE(Lesson102)

namespace {
template <typename T> T Take(FRG::Core::Result<T>&& r, const char* what) {
    if (!r) { FRG::Core::LogError() << LogCategory() << what << " failed: " << r.GetError() << FRG::Core::End(); std::exit(1); }
    return std::move(r).Value();
}
void Fail(const char* what) { FRG::Core::LogError() << LogCategory() << what << FRG::Core::End(); std::exit(1); }
} // namespace

int main(int argc, char** argv)
{
    const auto args = FRG::Core::Arguments("lesson102", "Variable rate shading")
        .AddOption("out", "Where to write the rate image", std::filesystem::path("rates.png")).SetShortName('o').ParseOrExit(argc, argv);
    const auto out = args.Get<std::filesystem::path>("out");
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    constexpr uint32_t kTile = 8;

    frgapp::Picture frame;
    if (!frgapp::ReadPng(folder / "previous_frame.png", frame)) Fail("Could not read previous_frame.png");
    const uint32_t T = frame.width / kTile, U = frame.height / kTile;   // 16 x 16 tiles

    auto instance = Take(FRG::Devices::InstanceBuilder().SetApplicationName("lesson102").SetValidation(true).Build(), "Creating the instance");
    auto device = Take(FRG::Devices::DeviceBuilder().SetPresentRequired(false).Build(instance), "Creating the device");
    auto allocator = Take(FRG::GpuMemory::MemoryAllocator::Create(device), "Creating the allocator");
    FRG::Commands::CommandPoolDesc pd;
    pd.queueFamily = device.GraphicsQueue().FamilyIndex();
    auto pool = Take(FRG::Commands::CommandPool::Create(device, pd), "Creating the command pool");

    // Whether the hardware could apply the rates: the extension, among those the device lists (Lesson 6).
    const auto offered = FRG::Devices::DescribePhysicalDevice(device.PhysicalHandle(), VK_NULL_HANDLE).extensions;
    const bool vrs = std::find(offered.begin(), offered.end(), "VK_KHR_fragment_shading_rate") != offered.end();
    FRG::Core::LogInfo() << LogCategory() << "VK_KHR_fragment_shading_rate: " << (vrs ? "offered" : "not offered") << " by this device" << FRG::Core::End();

    // The previous frame, sampled; the rate image, one byte a tile, written as a storage image. R8_UINT as a storage
    // image is one of the extended formats: asked about before it is made (Lesson 50).
    auto staging = Take(FRG::Resources::BufferBuilder().SetSize(frame.rgba.size()).AddUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible)
                            .Build(device, allocator), "Creating the staging buffer");
    std::memcpy(staging.MappedData(), frame.rgba.data(), frame.rgba.size());
    auto readback = Take(FRG::Resources::BufferBuilder().SetSize(T * U).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostCached)
                             .Build(device, allocator), "Creating the readback buffer");
    auto previous = Take(FRG::Resources::ImageBuilder().SetExtent(frame.width, frame.height).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                             .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT).Build(device, allocator), "Creating the previous frame");
    FRG::Resources::ImageBuilder rateDesc;
    rateDesc.SetExtent(T, U).SetFormat(VK_FORMAT_R8_UINT).AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
    if (const auto can = FRG::Formats::CheckImageSupport(device.PhysicalHandle(), rateDesc.Desc()); !can)
    {
        FRG::Core::LogError() << LogCategory() << can.GetError() << FRG::Core::End();
        return 1;
    }
    auto rates = Take(rateDesc.Build(device, allocator), "Creating the rate image");
    auto sampler = Take(FRG::Resources::SamplerBuilder().SetFilter(FRG::Resources::Filter::Nearest).SetMipmapMode(FRG::Resources::MipmapMode::Nearest).Build(device), "Creating the sampler");

    // Set 0: the rate image at binding 0, in GENERAL; the previous frame at binding 1.
    auto layout = Take(FRG::Descriptors::DescriptorSetLayoutBuilder()
                           .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                           .AddBinding(1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device),
                       "Creating the set layout");
    auto sets = Take(FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(1).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                         .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1).Build(device), "Creating the descriptor allocator");
    const VkDescriptorSet set = Take(sets.Allocate(layout), "Allocating the set");
    FRG::Descriptors::DescriptorWriter()
        .WriteImage(0, rates.View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteImage(1, previous.View(), sampler.Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
        .Update(device, set);

    // The shader, its group size from its SPIR-V; one invocation for each tile.
    auto code = Take(FRG::Shaders::LoadShaderCode(folder / "shader.comp", FRG::Shaders::ShaderStage::Compute), "Loading the shader");
    const auto reflected = Take(FRG::Shaders::ReflectSpirv(std::span<const uint32_t>(code.spirv)), "Reflecting the shader");
    const FRG::Pipelines::DispatchSize local{reflected.localSizeX, reflected.localSizeY, reflected.localSizeZ};
    auto pipeline = Take(FRG::Pipelines::ComputePipelineBuilder().SetShader(code).AddDescriptorSetLayout(layout).Build(device), "Building the compute pipeline");
    const FRG::Pipelines::DispatchSize groups = FRG::Pipelines::DispatchFor({T, U, 1}, local);
    for (const std::string& m : FRG::Pipelines::ValidateDispatch(groups, local, FRG::Pipelines::QueryComputeLimits(device.PhysicalHandle())))
        Fail(m.c_str());

    if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        FRG::Resources::TransitionImage(cb, previous.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkBufferImageCopy up{};
        up.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        up.imageExtent = {frame.width, frame.height, 1};
        vkCmdCopyBufferToImage(cb, staging.Handle(), previous.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &up);
        FRG::Resources::TransitionImage(cb, previous.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        FRG::Resources::TransitionImage(cb, rates.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
        pipeline.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 1, &set, 0, nullptr);
        vkCmdDispatch(cb, groups.x, groups.y, groups.z);
        FRG::Resources::TransitionImage(cb, rates.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy down{};
        down.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        down.imageExtent = {T, U, 1};
        vkCmdCopyImageToBuffer(cb, rates.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &down);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    })) Fail("Running the dispatch failed");
    if (!readback.Invalidate()) Fail("Reading the rates back failed");

    // Each rate as a grey pixel whose value is the code: 10, 5 or 0.
    const auto* codes = static_cast<const uint8_t*>(readback.MappedData());
    std::vector<uint8_t> pixels(size_t(T) * U * 4);
    for (size_t i = 0; i < size_t(T) * U; ++i)
        pixels[i * 4] = pixels[i * 4 + 1] = pixels[i * 4 + 2] = codes[i], pixels[i * 4 + 3] = 255;
    if (!frgapp::WritePng(out, pixels, T, U)) Fail("Could not write the image");
    return 0;
}
//@@ end
