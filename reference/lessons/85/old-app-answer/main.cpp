//@@ step 7
// Reference app — Lesson 85, compute frustum culling. Follows apps/lesson85/README.md against the engine's API: 64
// objects culled on the GPU against a region smaller than the screen; a compute shader writes a command and a count for
// the survivors, and one vkCmdDrawIndirectCount draws them into a 128 x 128 image, read back and written to --out.
#include <Core/Arguments.hpp>
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Pipelines/Compute.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Commands/IndirectCommands.hpp>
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

FRG_LOG_CATEGORY_FILE(Lesson85)

namespace {
template <typename T> T Take(FRG::Core::Result<T>&& r, const char* what) {
    if (!r) { FRG::Core::LogError() << LogCategory() << what << " failed: " << r.GetError() << FRG::Core::End(); std::exit(1); }
    return std::move(r).Value();
}
void Fail(const char* what) { FRG::Core::LogError() << LogCategory() << what << FRG::Core::End(); std::exit(1); }
//@@ step 8

// One memory barrier: the writes of one stage made visible to the accesses of another.
void Barrier(VkCommandBuffer cb, VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dstStage,
             VkAccessFlags2 dstAccess)
{
    VkMemoryBarrier2 b{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
    b.srcStageMask = srcStage;
    b.srcAccessMask = srcAccess;
    b.dstStageMask = dstStage;
    b.dstAccessMask = dstAccess;
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    d.memoryBarrierCount = 1u;
    d.pMemoryBarriers = &b;
    vkCmdPipelineBarrier2(cb, &d);
}
//@@ step 7
} // namespace

int main(int argc, char** argv)
{
    const auto args = FRG::Core::Arguments("lesson85", "Compute frustum culling")
        .AddOption("out", "Where to write the image", std::filesystem::path("frame.png")).SetShortName('o').ParseOrExit(argc, argv);
    const auto out = args.Get<std::filesystem::path>("out");
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    constexpr uint32_t W = 128, H = 128, kObjects = 64;

    auto instance = Take(FRG::Devices::InstanceBuilder().SetApplicationName("lesson85").SetValidation(true).Build(), "Creating the instance");
    // Three features, all needed: many draws from one call, a first instance that is not 0, and a count from a buffer.
    FRG::Devices::DeviceBuilder builder;
    builder.SetPresentRequired(false);
    FRG::Commands::IndirectLimits limits;
    VkPhysicalDeviceVulkan12Features has12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
    {
        auto probe = Take(FRG::Devices::DeviceBuilder(builder).Build(instance), "Creating a device to ask");
        limits = FRG::Commands::QueryIndirectLimits(probe.PhysicalHandle());
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &has12};
        vkGetPhysicalDeviceFeatures2(probe.PhysicalHandle(), &f2);
        has12.pNext = nullptr;
    }
    if (!limits.multiDrawIndirect || !limits.drawIndirectFirstInstance || !has12.drawIndirectCount || limits.maxDrawIndirectCount < kObjects)
        Fail("This GPU cannot draw 64 commands from a count in a buffer: it needs multiDrawIndirect, drawIndirectFirstInstance "
             "and drawIndirectCount");
    static VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    features.features.multiDrawIndirect = VK_TRUE;
    features.features.drawIndirectFirstInstance = VK_TRUE;
    static VkPhysicalDeviceVulkan12Features features12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
    features12.drawIndirectCount = VK_TRUE;
    builder.AddExtensionStruct(&features).AddExtensionStruct(&features12);
    auto device = Take(builder.Build(instance), "Creating the device");
    auto allocator = Take(FRG::GpuMemory::MemoryAllocator::Create(device), "Creating the allocator");
    FRG::Commands::CommandPoolDesc pd;
    pd.queueFamily = device.GraphicsQueue().FamilyIndex();
    auto pool = Take(FRG::Commands::CommandPool::Create(device, pd), "Creating the command pool");

    // Room for a command for every object, and the count: written by the shader, read by the draw; the count cleared, and
    // copied into the picture at the end, too.
    const uint32_t stride = sizeof(VkDrawIndirectCommand);
    const VkBufferUsageFlags shared = VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    auto commands = Take(FRG::Resources::BufferBuilder().SetSize(kObjects * stride).AddUsage(shared).SetMemory(FRG::GpuMemory::MemoryUsage::DeviceLocal)
                             .Build(device, allocator), "Creating the command buffer");
    auto count = Take(FRG::Resources::BufferBuilder().SetSize(sizeof(uint32_t)).AddUsage(shared | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT)
                          .SetMemory(FRG::GpuMemory::MemoryUsage::DeviceLocal).Build(device, allocator), "Creating the count");

    // The culling shader: binding 0 the commands, binding 1 the count.
    auto setLayout = Take(FRG::Descriptors::DescriptorSetLayoutBuilder().AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                              .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device),
                          "Creating the set layout");
    auto sets = Take(FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(1).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2).Build(device),
                     "Creating the descriptor allocator");
    const VkDescriptorSet set = Take(sets.Allocate(setLayout), "Allocating the set");
    FRG::Descriptors::DescriptorWriter()
        .WriteBuffer(0, commands.Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(1, count.Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(device, set);
//@@ step 8
    auto code = Take(FRG::Shaders::LoadShaderCode(folder / "shader.comp", FRG::Shaders::ShaderStage::Compute), "Loading the culling shader");
    const auto reflected = Take(FRG::Shaders::ReflectSpirv(std::span<const uint32_t>(code.spirv)), "Reflecting the culling shader");
    const FRG::Pipelines::DispatchSize local{reflected.localSizeX, reflected.localSizeY, reflected.localSizeZ};
    auto cull = Take(FRG::Pipelines::ComputePipelineBuilder().SetShader(code).AddDescriptorSetLayout(setLayout).Build(device),
                     "Building the culling pipeline");
    const FRG::Pipelines::DispatchSize groups = FRG::Pipelines::DispatchFor({kObjects, 1, 1}, local);   // one invocation for each object
    for (const std::string& m : FRG::Pipelines::ValidateDispatch(groups, local, FRG::Pipelines::QueryComputeLimits(device.PhysicalHandle()))) Fail(m.c_str());
//@@ step 7

    auto image = Take(FRG::Resources::ImageBuilder().SetExtent(W, H).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                          .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(device, allocator), "Creating the image");
    auto readback = Take(FRG::Resources::BufferBuilder().SetSize(W * H * 4).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostCached)
                             .Build(device, allocator), "Creating the readback buffer");
//@@ step 8
    auto draw = Take(FRG::Pipelines::GraphicsPipelineBuilder().AddShader(folder / "shader.vert").AddShader(folder / "shader.frag")
                         .SetCullMode(FRG::Pipelines::CullMode::None).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(device), "Building the draw pipeline");

    if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        // Two frames of culling, as a renderer runs one every frame: the first only culls, as the frame before this
        // picture's would have; the second culls again, and its commands are drawn.
        for (uint32_t frame = 0; frame < 2u; ++frame)
        {
            if (frame > 0u)   // the frame before has finished with the commands and the count before this one starts
                Barrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                        VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
            // The count from 0, every frame: the shader only adds to it.
            vkCmdFillBuffer(cb, count.Handle(), 0, sizeof(uint32_t), 0u);
            Barrier(cb, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                    VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
            cull.Bind(cb);
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cull.Layout(), 0, 1, &set, 0, nullptr);
            vkCmdDispatch(cb, groups.x, groups.y, groups.z);
        }
        // The commands and the count, written by the shader, read by the draw as its parameters.
        Barrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT,
                VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT);

        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        ca.imageView = image.View();
        ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;   // black: where no object was drawn
        ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        ca.clearValue.color = {{0.0f, 0.0f, 0.0f, 1.0f}};   // opaque, so the picture shows in any viewer
        VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
        ri.renderArea = {{0, 0}, {W, H}};
        ri.layerCount = 1u;
        ri.colorAttachmentCount = 1u;
        ri.pColorAttachments = &ca;
        vkCmdBeginRendering(cb, &ri);
        draw.Bind(cb);
        const VkViewport vp{0.0f, 0.0f, float(W), float(H), 0.0f, 1.0f};
        const VkRect2D sc{{0, 0}, {W, H}};
        vkCmdSetViewport(cb, 0, 1, &vp);
        vkCmdSetScissor(cb, 0, 1, &sc);
        vkCmdDrawIndirectCount(cb, commands.Handle(), 0, count.Handle(), 0, kObjects, stride);   // as many as the shader kept
        vkCmdEndRendering(cb);
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.imageExtent = {W, H, 1};
        vkCmdCopyImageToBuffer(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &copy);
        // The count over pixel (0, 0) of the read-back, after the image's own bytes there: its 4 bytes are that pixel's red,
        // green, blue and alpha, so red is the count.
        Barrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_COPY_BIT,
                VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT,
                VK_ACCESS_2_TRANSFER_READ_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT);
        const VkBufferCopy countCopy{0, 0, sizeof(uint32_t)};
        vkCmdCopyBuffer(cb, count.Handle(), readback.Handle(), 1, &countCopy);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    })) Fail("Culling and drawing failed");
    if (!readback.Invalidate()) Fail("Reading the image back failed");
    const auto* bytes = static_cast<const uint8_t*>(readback.MappedData());
    const std::vector<uint8_t> pixels(bytes, bytes + size_t(W) * H * 4);
    if (!frgapp::WritePng(out, pixels, W, H)) Fail("Could not write the image");
    FRG::Core::LogInfo() << LogCategory() << kObjects << " objects culled on the GPU, the survivors drawn by one call" << FRG::Core::End();
//@@ step 7
    return 0;
}
