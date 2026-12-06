//@@ step 7
// Reference app — Lesson 103, conservative rasterisation. Follows apps/lesson103/README.md against the engine's API: the
// three triangles of triangles.bin in a storage buffer; a 32 x 32 storage image cleared to red, then shader.comp writing,
// for each pixel, white where a triangle overlaps the pixel's square and black elsewhere; the picture read back and
// written to --out.
// And whether this device offers VK_EXT_conservative_rasterization, which would let the rasterizer cover the same way.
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
#include <Devices/PhysicalDevice.hpp>
#include <Shaders/ShaderModule.hpp>
#include <Shaders/SpirvReflection.hpp>
#include "../common/WritePng.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <vector>

FRG_LOG_CATEGORY_FILE(Lesson103)

namespace {
template <typename T> T Take(FRG::Core::Result<T>&& r, const char* what) {
    if (!r) { FRG::Core::LogError() << LogCategory() << what << " failed: " << r.GetError() << FRG::Core::End(); std::exit(1); }
    return std::move(r).Value();
}
void Fail(const char* what) { FRG::Core::LogError() << LogCategory() << what << FRG::Core::End(); std::exit(1); }
} // namespace

int main(int argc, char** argv)
{
    const auto args = FRG::Core::Arguments("lesson103", "Conservative rasterisation")
        .AddOption("out", "Where to write the coverage", std::filesystem::path("coverage.png")).SetShortName('o').ParseOrExit(argc, argv);
    const auto out = args.Get<std::filesystem::path>("out");
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    constexpr uint32_t N = 32;

    // triangles.bin: nine vec2s, three for each triangle, in pixels of the 32 x 32 grid; the needle is wound the other way
    // round from the other two.
    std::vector<float> vertices(18);
    std::ifstream tf(folder / "triangles.bin", std::ios::binary);
    tf.read(reinterpret_cast<char*>(vertices.data()), std::streamsize(vertices.size() * 4));
    if (!tf) Fail("Could not read triangles.bin");

    auto instance = Take(FRG::Devices::InstanceBuilder().SetApplicationName("lesson103").SetValidation(true).Build(), "Creating the instance");
    auto device = Take(FRG::Devices::DeviceBuilder().SetPresentRequired(false).Build(instance), "Creating the device");
    auto allocator = Take(FRG::GpuMemory::MemoryAllocator::Create(device), "Creating the allocator");
    FRG::Commands::CommandPoolDesc pd;
    pd.queueFamily = device.GraphicsQueue().FamilyIndex();
    auto pool = Take(FRG::Commands::CommandPool::Create(device, pd), "Creating the command pool");

    // Whether the rasterizer could cover conservatively itself: the extension, among those the device lists (Lessons 6 and 10).
    const auto offered = FRG::Devices::DescribePhysicalDevice(device.PhysicalHandle(), VK_NULL_HANDLE).extensions;
    const bool conservative = std::find(offered.begin(), offered.end(), "VK_EXT_conservative_rasterization") != offered.end();
    FRG::Core::LogInfo() << LogCategory() << "VK_EXT_conservative_rasterization: " << (conservative ? "offered" : "not offered") << " by this device" << FRG::Core::End();

    // The triangles, a storage buffer the shader reads; the coverage, a storage image it writes; a buffer to read it back.
    auto triangles = Take(FRG::Resources::BufferBuilder().SetSize(vertices.size() * 4).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible)
                              .Build(device, allocator), "Creating the triangle buffer");
    std::memcpy(triangles.MappedData(), vertices.data(), vertices.size() * 4);
    auto image = Take(FRG::Resources::ImageBuilder().SetExtent(N, N).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                          .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT).Build(device, allocator), "Creating the image");
    auto readback = Take(FRG::Resources::BufferBuilder().SetSize(N * N * 4).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostCached)
                             .Build(device, allocator), "Creating the readback buffer");

    // Set 0: the image at binding 0, in GENERAL; the triangles at binding 1.
    auto layout = Take(FRG::Descriptors::DescriptorSetLayoutBuilder()
                           .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                           .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device),
                       "Creating the set layout");
    auto sets = Take(FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(1).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                         .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1).Build(device), "Creating the descriptor allocator");
    const VkDescriptorSet set = Take(sets.Allocate(layout), "Allocating the set");
    FRG::Descriptors::DescriptorWriter()
        .WriteImage(0, image.View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteBuffer(1, triangles.Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(device, set);

    // The shader, its group size from its SPIR-V; one invocation for each pixel.
    auto code = Take(FRG::Shaders::LoadShaderCode(folder / "shader.comp", FRG::Shaders::ShaderStage::Compute), "Loading the shader");
    const auto reflected = Take(FRG::Shaders::ReflectSpirv(std::span<const uint32_t>(code.spirv)), "Reflecting the shader");
    const FRG::Pipelines::DispatchSize local{reflected.localSizeX, reflected.localSizeY, reflected.localSizeZ};
    auto pipeline = Take(FRG::Pipelines::ComputePipelineBuilder().SetShader(code).AddDescriptorSetLayout(layout).Build(device), "Building the compute pipeline");
    const FRG::Pipelines::DispatchSize groups = FRG::Pipelines::DispatchFor({N, N, 1}, local);
    for (const std::string& m : FRG::Pipelines::ValidateDispatch(groups, local, FRG::Pipelines::QueryComputeLimits(device.PhysicalHandle())))
        Fail(m.c_str());

    if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        // Cleared to red first, as Lesson 58's: the shader writes every pixel white or black, so a pixel it forgets shows red.
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        const VkClearColorValue red{{1.0f, 0.0f, 0.0f, 1.0f}};
        const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        vkCmdClearColorImage(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &red, 1, &all);
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL);
        pipeline.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 1, &set, 0, nullptr);
        vkCmdDispatch(cb, groups.x, groups.y, groups.z);
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.imageExtent = {N, N, 1};
        vkCmdCopyImageToBuffer(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &copy);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    })) Fail("Running the dispatch failed");
    if (!readback.Invalidate()) Fail("Reading the image back failed");

    const auto* bytes = static_cast<const uint8_t*>(readback.MappedData());
    if (!frgapp::WritePng(out, std::vector<uint8_t>(bytes, bytes + size_t(N) * N * 4), N, N)) Fail("Could not write the image");
    return 0;
}
//@@ end
