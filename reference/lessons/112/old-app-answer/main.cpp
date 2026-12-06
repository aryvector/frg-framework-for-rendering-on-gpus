//@@ step 7
// Reference app — Lesson 112, verifying GPU-driven results. Follows apps/lesson112/README.md against the engine's API:
// frame.bin in a storage buffer; a 32 x 1 storage image cleared to red, as Lesson 107's, then shader.comp checking each
// object's appearances in the GPU's list against the reference's flag into it, read back and written to --out; then the
// same with the list reversed, whose report must be the same.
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
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

FRG_LOG_CATEGORY_FILE(Lesson112)

namespace {
template <typename T> T Take(FRG::Core::Result<T>&& r, const char* what) {
    if (!r) { FRG::Core::LogError() << LogCategory() << what << " failed: " << r.GetError() << FRG::Core::End(); std::exit(1); }
    return std::move(r).Value();
}
void Fail(const char* what) { FRG::Core::LogError() << LogCategory() << what << FRG::Core::End(); std::exit(1); }
} // namespace

int main(int argc, char** argv)
{
    const auto args = FRG::Core::Arguments("lesson112", "Verifying GPU-driven results")
        .AddOption("out", "Where to write the report", std::filesystem::path("report.png")).SetShortName('o').ParseOrExit(argc, argv);
    const auto out = args.Get<std::filesystem::path>("out");
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    constexpr uint32_t W = 32, H = 1;

    // frame.bin: two counts and two pad words, the reference's flags, then the GPU's list, read whole.
    std::ifstream df(folder / "frame.bin", std::ios::binary);
    const std::vector<char> draws((std::istreambuf_iterator<char>(df)), std::istreambuf_iterator<char>());
    uint32_t counts[2] = {0, 0};
    if (draws.size() >= 8) std::memcpy(counts, draws.data(), 8);
    // Exactly W objects: one pixel each, and every pixel written by the check.
    if (draws.size() < 16 + (size_t(counts[0]) + counts[1]) * 4 || counts[0] != W)
        Fail("frame.bin is shorter than its counts, or does not hold exactly 32 objects");

    auto instance = Take(FRG::Devices::InstanceBuilder().SetApplicationName("lesson112").SetValidation(true).Build(), "Creating the instance");
    auto device = Take(FRG::Devices::DeviceBuilder().SetPresentRequired(false).Build(instance), "Creating the device");
    auto allocator = Take(FRG::GpuMemory::MemoryAllocator::Create(device), "Creating the allocator");
    FRG::Commands::CommandPoolDesc pd;
    pd.queueFamily = device.GraphicsQueue().FamilyIndex();
    auto pool = Take(FRG::Commands::CommandPool::Create(device, pd), "Creating the command pool");

    auto drawBuffer = Take(FRG::Resources::BufferBuilder().SetSize(draws.size()).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible)
                               .Build(device, allocator), "Creating the frame buffer");
    std::memcpy(drawBuffer.MappedData(), draws.data(), draws.size());
    auto image = Take(FRG::Resources::ImageBuilder().SetExtent(W, H).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                          .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT).Build(device, allocator), "Creating the report");
    auto readback = Take(FRG::Resources::BufferBuilder().SetSize(W * H * 4).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostCached)
                             .Build(device, allocator), "Creating the readback buffer");

    auto layout = Take(FRG::Descriptors::DescriptorSetLayoutBuilder()
                           .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                           .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device),
                       "Creating the set layout");
    auto sets = Take(FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(1).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                         .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1).Build(device), "Creating the descriptor allocator");
    const VkDescriptorSet set = Take(sets.Allocate(layout), "Allocating the set");
    FRG::Descriptors::DescriptorWriter()
        .WriteImage(0, image.View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteBuffer(1, drawBuffer.Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(device, set);

    auto code = Take(FRG::Shaders::LoadShaderCode(folder / "shader.comp", FRG::Shaders::ShaderStage::Compute), "Loading the shader");
    const auto reflected = Take(FRG::Shaders::ReflectSpirv(std::span<const uint32_t>(code.spirv)), "Reflecting the shader");
    const FRG::Pipelines::DispatchSize local{reflected.localSizeX, reflected.localSizeY, reflected.localSizeZ};
    auto pipeline = Take(FRG::Pipelines::ComputePipelineBuilder().SetShader(code).AddDescriptorSetLayout(layout).Build(device), "Building the compute pipeline");
    const FRG::Pipelines::DispatchSize groups = FRG::Pipelines::DispatchFor({W, 1, 1}, local);   // one invocation along x for each object: 4 groups
    for (const std::string& m : FRG::Pipelines::ValidateDispatch(groups, local, FRG::Pipelines::QueryComputeLimits(device.PhysicalHandle())))
        Fail(m.c_str());

    // One run of the check over what the buffer holds; its report.
    auto check = [&]() {
        if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
            // Cleared to red first, as Lesson 107's, in each run: a pixel the check does not write shows red.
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
            copy.imageExtent = {W, H, 1};
            vkCmdCopyImageToBuffer(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &copy);
            FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        })) Fail("Running the check failed");
        if (!readback.Invalidate()) Fail("Reading the report back failed");
        const auto* bytes = static_cast<const uint8_t*>(readback.MappedData());
        return std::vector<uint8_t>(bytes, bytes + size_t(W) * H * 4);
    };
    const std::vector<uint8_t> report = check();
    if (!frgapp::WritePng(out, report, W, H)) Fail("Could not write the report");
//@@ step 8

    // The GPU's list in another order, here reversed: a list the culling pass could as well have written. The same report.
    auto* list = static_cast<uint32_t*>(drawBuffer.MappedData()) + 4 + counts[0];
    std::reverse(list, list + counts[1]);
    const bool same = check() == report;
    FRG::Core::LogInfo() << LogCategory() << "the report of the list reversed: " << (same ? "the same" : "different") << FRG::Core::End();
    if (!same) Fail("The report depends on the list's order");
//@@ step 7
    return 0;
}
//@@ end
