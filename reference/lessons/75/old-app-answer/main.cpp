//@@ step 7
// Reference app — Lesson 75, buffer device address. Follows apps/lesson75/README.md against the engine's API: an 8 x 1
// storage image, cleared, then written by shader.comp, which reaches its data only through addresses: a table of 8
// objects, each the address of one of 4 materials, the table's address in a push constant.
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

#include <cstdlib>
#include <filesystem>
#include <span>
#include <vector>

FRG_LOG_CATEGORY_FILE(Lesson75)

namespace {
template <typename T> T Take(FRG::Core::Result<T>&& r, const char* what) {
    if (!r) { FRG::Core::LogError() << LogCategory() << what << " failed: " << r.GetError() << FRG::Core::End(); std::exit(1); }
    return std::move(r).Value();
}
void Fail(const char* what) { FRG::Core::LogError() << LogCategory() << what << FRG::Core::End(); std::exit(1); }
} // namespace

int main(int argc, char** argv)
{
    const auto args = FRG::Core::Arguments("lesson75", "Buffer device address")
        .AddOption("out", "Where to write the image", std::filesystem::path("frame.png")).SetShortName('o').ParseOrExit(argc, argv);
    const auto out = args.Get<std::filesystem::path>("out");
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    constexpr uint32_t W = 8, H = 1;

    auto instance = Take(FRG::Devices::InstanceBuilder().SetApplicationName("lesson75").SetValidation(true).Build(), "Creating the instance");
    // Addresses: the bufferDeviceAddress feature, and 64-bit integers in the shader (shaderInt64), chained in.
    static VkPhysicalDeviceFeatures2 int64{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    int64.features.shaderInt64 = VK_TRUE;
    auto device = Take(FRG::Devices::DeviceBuilder().SetPresentRequired(false).SetBufferDeviceAddress(true).AddExtensionStruct(&int64).Build(instance),
                       "Creating the device");
    auto allocator = Take(FRG::GpuMemory::AllocatorBuilder().SetDeviceAddresses(true).Build(device), "Creating the allocator");   // memory with addresses
    FRG::Commands::CommandPoolDesc pd;
    pd.queueFamily = device.GraphicsQueue().FamilyIndex();
    auto pool = Take(FRG::Commands::CommandPool::Create(device, pd), "Creating the command pool");

    // The image the shader writes, and a buffer to read it back into.
    auto image = Take(FRG::Resources::ImageBuilder().SetExtent(W, H).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                          .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT).Build(device, allocator), "Creating the image");
    auto readback = Take(FRG::Resources::BufferBuilder().SetSize(W * H * 4).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostCached)
                             .Build(device, allocator), "Creating the readback buffer");

    // The data, reached only by address: 4 materials of one vec4 each, and 8 objects of 16 bytes, each the address of
    // material (3i) % 4 in its first 8 bytes.
    const VkBufferUsageFlags byAddress = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    auto materials = Take(FRG::Resources::BufferBuilder().SetSize(4 * 16).AddUsage(byAddress).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(device, allocator),
                          "Creating the materials");
    auto objects = Take(FRG::Resources::BufferBuilder().SetSize(8 * 16).AddUsage(byAddress).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(device, allocator),
                        "Creating the objects");
    const float colours[4][4] = {{1, 0, 0, 1}, {0, 1, 0, 1}, {0, 0, 1, 1}, {1, 1, 0, 1}};   // red, green, blue, yellow
    if (!materials.Write(std::as_bytes(std::span(colours)))) Fail("Writing the materials failed");
    const VkDeviceAddress first = Take(materials.DeviceAddress(), "Asking the materials' address");
    struct Object { VkDeviceAddress material; uint32_t unused[2]; };   // 16 bytes, as the shader's Object
    std::vector<Object> table(8);
    for (uint32_t i = 0; i < 8; ++i) table[i] = {first + 16u * ((3u * i) % 4u), {0u, 0u}};
    if (!objects.Write(std::as_bytes(std::span(table)))) Fail("Writing the objects failed");
    if (!materials.Flush() || !objects.Flush()) Fail("Flushing the data failed");
    const VkDeviceAddress tableAddress = Take(objects.DeviceAddress(), "Asking the objects' address");
    // The shader's references are 16-byte aligned; Vulkan promises an address only the buffer's own alignment, which a
    // device may give as less than 16. Checked here, so that such a device stops with a message, not undefined loads.
    if (first % 16u != 0u || tableAddress % 16u != 0u) Fail("An address is not 16-byte aligned");

    // One storage image at set 0, binding 0, in the GENERAL layout the shader writes it in.
    auto layout = Take(FRG::Descriptors::DescriptorSetLayoutBuilder().AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT).Build(device),
                       "Creating the set layout");
    auto sets = Take(FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(1).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1).Build(device),
                     "Creating the descriptor allocator");
    const VkDescriptorSet set = Take(sets.Allocate(layout), "Allocating the set");
    FRG::Descriptors::DescriptorWriter().WriteImage(0, image.View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE).Update(device, set);

    // The shader's code, then its group size from the SPIR-V: the dispatch follows whatever size the shader says.
    auto code = Take(FRG::Shaders::LoadShaderCode(folder / "shader.comp", FRG::Shaders::ShaderStage::Compute), "Loading the shader");
    const auto reflected = Take(FRG::Shaders::ReflectSpirv(std::span<const uint32_t>(code.spirv)), "Reflecting the shader");
    const FRG::Pipelines::DispatchSize local{reflected.localSizeX, reflected.localSizeY, reflected.localSizeZ};
//@@ end
//@@ step 7 until 8
    auto pipeline = Take(FRG::Pipelines::ComputePipelineBuilder().SetShader(code).AddDescriptorSetLayout(layout).Build(device), "Building the compute pipeline");
    const FRG::Pipelines::DispatchSize groups = FRG::Pipelines::DispatchFor({W * local.x, 1, 1}, local);   // 8 groups, one for each column
//@@ end
//@@ step 8
    auto pipeline = Take(FRG::Pipelines::ComputePipelineBuilder().SetShader(code).AddDescriptorSetLayout(layout)
                             .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(VkDeviceAddress)).Build(device),
                         "Building the compute pipeline");
    const FRG::Pipelines::DispatchSize groups = FRG::Pipelines::DispatchFor({W, 1, 1}, local);   // one invocation for each column
//@@ end
//@@ step 7
    for (const std::string& m : FRG::Pipelines::ValidateDispatch(groups, local, FRG::Pipelines::QueryComputeLimits(device.PhysicalHandle())))
        Fail(m.c_str());
    FRG::Core::LogInfo() << LogCategory() << "dispatching " << groups.x << " x " << groups.y << " groups of " << local.x << " x " << local.y << FRG::Core::End();

    if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        // Cleared first: a column no invocation wrote is black, which no material is.
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        const VkClearColorValue black{};
        const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        vkCmdClearColorImage(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &black, 1, &all);
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL);
        pipeline.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 1, &set, 0, nullptr);
//@@ end
//@@ step 8
        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(tableAddress), &tableAddress);
//@@ end
//@@ step 7
        vkCmdDispatch(cb, groups.x, groups.y, groups.z);
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.imageExtent = {W, H, 1};
        vkCmdCopyImageToBuffer(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &copy);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    })) Fail("Running the dispatch failed");
    if (!readback.Invalidate()) Fail("Reading the image back failed");

    const auto* bytes = static_cast<const uint8_t*>(readback.MappedData());
    const std::vector<uint8_t> pixels(bytes, bytes + size_t(W) * H * 4);
    if (!frgapp::WritePng(out, pixels, W, H)) Fail("Could not write the image");
    return 0;
}
//@@ end
