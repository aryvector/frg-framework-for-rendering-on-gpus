//@@ step 7
// Reference app — Lesson 83, draw indirect and multi-draw. Follows apps/lesson83/README.md against the engine's API: four
// commands choosing shapes from one pool of vertices, checked with Lesson 82's functions, their instance counts set on
// the GPU, drawn with one vkCmdDrawIndirect into a 128 x 128 image, read back and written to --out.
#include <Core/Arguments.hpp>
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
//@@ step 8
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 8
#include <Resources/Image.hpp>
//@@ step 7
#include <Commands/IndirectCommands.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
//@@ step 8
#include "../common/WritePng.hpp"
//@@ step 7

//@@ step 8
#include <cstddef>
//@@ step 7
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

FRG_LOG_CATEGORY_FILE(Lesson83)

namespace {
template <typename T> T Take(FRG::Core::Result<T>&& r, const char* what) {
    if (!r) { FRG::Core::LogError() << LogCategory() << what << " failed: " << r.GetError() << FRG::Core::End(); std::exit(1); }
    return std::move(r).Value();
}
void Fail(const char* what) { FRG::Core::LogError() << LogCategory() << what << FRG::Core::End(); std::exit(1); }
} // namespace

int main(int argc, char** argv)
{
    const auto args = FRG::Core::Arguments("lesson83", "Draw indirect and multi-draw")
        .AddOption("out", "Where to write the image", std::filesystem::path("frame.png")).SetShortName('o').ParseOrExit(argc, argv);
    const auto out = args.Get<std::filesystem::path>("out");
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    constexpr uint32_t W = 128, H = 128;

    auto instance = Take(FRG::Devices::InstanceBuilder().SetApplicationName("lesson83").SetValidation(true).Build(), "Creating the instance");
    // The two indirect features, asked for only where the GPU has them (Lesson 82, Step 7).
    static VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    FRG::Devices::DeviceBuilder builder;
    builder.SetPresentRequired(false);
    FRG::Commands::IndirectLimits limits;
    {
        auto probe = Take(FRG::Devices::DeviceBuilder(builder).Build(instance), "Creating a device to ask");
        limits = FRG::Commands::QueryIndirectLimits(probe.PhysicalHandle());
    }
    features.features.multiDrawIndirect = limits.multiDrawIndirect ? VK_TRUE : VK_FALSE;
    features.features.drawIndirectFirstInstance = limits.drawIndirectFirstInstance ? VK_TRUE : VK_FALSE;
    builder.AddExtensionStruct(&features);
    auto device = Take(builder.Build(instance), "Creating the device");
    auto allocator = Take(FRG::GpuMemory::MemoryAllocator::Create(device), "Creating the allocator");
    FRG::Commands::CommandPoolDesc pd;
    pd.queueFamily = device.GraphicsQueue().FamilyIndex();
    auto pool = Take(FRG::Commands::CommandPool::Create(device, pd), "Creating the command pool");

    // Four commands: each chooses its shape by firstVertex and vertexCount, its quadrant and colour by firstInstance.
    // Each instanceCount is 0 as the CPU writes it: the GPU sets it to 1 before the draw (vkCmdFillBuffer below), so
    // only a draw that reads its command from the buffer draws anything.
    const std::vector<VkDrawIndirectCommand> commands = {
        {3u, 0u, 0u, 0u},   // draw 0: the triangle, vertices 0 to 2
        {6u, 0u, 3u, 1u},   // draw 1: the quad, vertices 3 to 8
        {6u, 0u, 3u, 2u},   // draw 2: the quad again: the same vertices, stored once
        {3u, 0u, 0u, 3u},   // draw 3: the triangle again
    };
    const uint32_t stride = sizeof(VkDrawIndirectCommand);
    const VkBufferUsageFlags usage = VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    const uint64_t commandBytes = commands.size() * stride;
    // The call as it will be recorded: one of four draws, or, without multiDrawIndirect, four of one, each at its command.
    std::vector<std::string> problems;
    if (limits.multiDrawIndirect)
        problems = FRG::Commands::ValidateIndirectDraw(commandBytes, usage, 0u, uint32_t(commands.size()), stride, stride, limits);
    else
        for (uint32_t k = 0; k < commands.size(); ++k)
            for (const std::string& m : FRG::Commands::ValidateIndirectDraw(commandBytes, usage, k * stride, 1u, stride, stride, limits))
                problems.push_back(m);
    for (const std::string& m : problems) Fail(m.c_str());
    for (const uint32_t bad : FRG::Commands::FirstInstanceViolations(commands, limits))
        FRG::Core::LogError() << LogCategory() << "command " << bad << ": a firstInstance this GPU does not allow" << FRG::Core::End();
    if (!FRG::Commands::FirstInstanceViolations(commands, limits).empty()) std::exit(1);
    auto draws = Take(FRG::Resources::BufferBuilder().SetSize(commandBytes).AddUsage(usage).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible)
                          .Build(device, allocator), "Creating the indirect buffer");
    if (!draws.Write(std::as_bytes(std::span(commands))) || !draws.Flush()) Fail("Writing the commands failed");

//@@ step 8
    auto image = Take(FRG::Resources::ImageBuilder().SetExtent(W, H).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                          .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(device, allocator), "Creating the image");
    auto readback = Take(FRG::Resources::BufferBuilder().SetSize(W * H * 4).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostCached)
                             .Build(device, allocator), "Creating the readback buffer");
    auto pipeline = Take(FRG::Pipelines::GraphicsPipelineBuilder().AddShader(folder / "shader.vert").AddShader(folder / "shader.frag")
                             .SetCullMode(FRG::Pipelines::CullMode::None).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(device), "Building the pipeline");

    if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        for (uint32_t k = 0; k < commands.size(); ++k)   // the GPU makes each draw visible: its instanceCount 1
            vkCmdFillBuffer(cb, draws.Handle(), k * stride + offsetof(VkDrawIndirectCommand, instanceCount), 4u, 1u);
        VkMemoryBarrier2 mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};   // the fills finished before the draw reads the commands
        mb.srcStageMask = VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT;
        mb.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        mb.dstStageMask = VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT;
        mb.dstAccessMask = VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT;
        VkDependencyInfo di{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        di.memoryBarrierCount = 1u;
        di.pMemoryBarriers = &mb;
        vkCmdPipelineBarrier2(cb, &di);
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        ca.imageView = image.View();
        ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;   // black: what no draw covers
        ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        ca.clearValue.color = {{0.0f, 0.0f, 0.0f, 1.0f}};   // opaque, so the picture shows in any viewer
        VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
        ri.renderArea = {{0, 0}, {W, H}};
        ri.layerCount = 1u;
        ri.colorAttachmentCount = 1u;
        ri.pColorAttachments = &ca;
        vkCmdBeginRendering(cb, &ri);
        pipeline.Bind(cb);
        const VkViewport vp{0.0f, 0.0f, float(W), float(H), 0.0f, 1.0f};
        const VkRect2D sc{{0, 0}, {W, H}};
        vkCmdSetViewport(cb, 0, 1, &vp);
        vkCmdSetScissor(cb, 0, 1, &sc);
        if (limits.multiDrawIndirect)
            vkCmdDrawIndirect(cb, draws.Handle(), 0u, uint32_t(commands.size()), stride);   // one call, four draws
        else
            for (uint32_t k = 0; k < commands.size(); ++k) vkCmdDrawIndirect(cb, draws.Handle(), k * stride, 1u, stride);
        vkCmdEndRendering(cb);
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.imageExtent = {W, H, 1};
        vkCmdCopyImageToBuffer(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &copy);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    })) Fail("Drawing failed");
    if (!readback.Invalidate()) Fail("Reading the image back failed");
    const auto* bytes = static_cast<const uint8_t*>(readback.MappedData());
    const std::vector<uint8_t> pixels(bytes, bytes + size_t(W) * H * 4);
    if (!frgapp::WritePng(out, pixels, W, H)) Fail("Could not write the image");
    FRG::Core::LogInfo() << LogCategory() << "four draws from " << (limits.multiDrawIndirect ? "one call, " : "four calls, ") << commandBytes
                   << " bytes of commands" << FRG::Core::End();
//@@ step 7
    return 0;
}
