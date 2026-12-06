//@@ step 7 until 8
// Reference app — Lesson 70, async compute and its hazards. Follows apps/lesson70/README.md against the engine's API:
// Lesson 68's app as it was: its two passes in one submission, with a barrier between them; both images copied out
// as the two rows of a 64 x 2 picture, written to --out.
//@@ step 8 until 9
// Reference app — Lesson 70, async compute and its hazards. Follows apps/lesson70/README.md against the engine's API:
// Lesson 68's app, its two passes in two submissions, as work on two queues would be, with nothing between them yet;
// both images copied out as the two rows of a 64 x 2 picture, written to --out.
//@@ step 9
// Reference app — Lesson 70, async compute and its hazards. Follows apps/lesson70/README.md against the engine's API:
// Lesson 68's app, its two passes in two submissions, as work on two queues would be: the first signals a timeline
// semaphore, the second waits for it; both images copied out as the two rows of a 64 x 2 picture, written to --out.
//@@ step 7
#include <Core/Arguments.hpp>
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <FrameGraph/RenderGraph.hpp>
#include <Shaders/ShaderModule.hpp>
//@@ end
//@@ step 8
#include <Sync/Sync.hpp>
//@@ end
//@@ step 7
#include "../common/WritePng.hpp"

#include <cstdlib>
#include <filesystem>
#include <optional>
#include <vector>

FRG_LOG_CATEGORY_FILE(Lesson70)

namespace {
template <typename T> T Take(FRG::Core::Result<T>&& r, const char* what) {
    if (!r) { FRG::Core::LogError() << LogCategory() << what << " failed: " << r.GetError() << FRG::Core::End(); std::exit(1); }
    return std::move(r).Value();
}
void Fail(const char* what) { FRG::Core::LogError() << LogCategory() << what << FRG::Core::End(); std::exit(1); }

// One image barrier, from a Lesson 66 Barrier.
void Record(VkCommandBuffer cb, VkImage image, const FRG::FrameGraph::Barrier& b)
{
    VkImageMemoryBarrier2 m{};
    m.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
    m.srcStageMask = b.srcStage;
    m.srcAccessMask = b.srcAccess;
    m.dstStageMask = b.dstStage;
    m.dstAccessMask = b.dstAccess;
    m.oldLayout = b.oldLayout;
    m.newLayout = b.newLayout;
    m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    m.image = image;
    m.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    VkDependencyInfo d{};
    d.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    d.imageMemoryBarrierCount = 1;
    d.pImageMemoryBarriers = &m;
    vkCmdPipelineBarrier2(cb, &d);
}

// The barrier from one usage to the next, which Lesson 66's BarrierFor says is needed here.
FRG::FrameGraph::Barrier Between(FRG::FrameGraph::Usage before, FRG::FrameGraph::Usage after)
{
    const std::optional<FRG::FrameGraph::Barrier> b = FRG::FrameGraph::BarrierFor(before, after);
    if (!b) Fail("BarrierFor said no barrier is needed");
    return *b;
}

// Into a usage from nothing: a new image, UNDEFINED, nothing before it to wait for.
FRG::FrameGraph::Barrier First(FRG::FrameGraph::Usage usage)
{
    const FRG::FrameGraph::StageAccess to = FRG::FrameGraph::StageAccessFor(usage);
    return FRG::FrameGraph::Barrier{VK_PIPELINE_STAGE_2_NONE, 0, to.stage, to.access, VK_IMAGE_LAYOUT_UNDEFINED, to.layout};
}
} // namespace

int main(int argc, char** argv)
{
    const auto args = FRG::Core::Arguments("lesson70", "Async compute and its hazards")
        .AddOption("out", "Where to write the image", std::filesystem::path("frame.png")).SetShortName('o').ParseOrExit(argc, argv);
    const auto out = args.Get<std::filesystem::path>("out");
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    constexpr uint32_t W = 64, H = 2;

    auto instance = Take(FRG::Devices::InstanceBuilder().SetApplicationName("lesson70").SetValidation(true).Build(), "Creating the instance");
//@@ end
//@@ step 7 until 9
    auto device = Take(FRG::Devices::DeviceBuilder().SetPresentRequired(false).Build(instance), "Creating the device");
//@@ end
//@@ step 9
    auto device = Take(FRG::Devices::DeviceBuilder().SetPresentRequired(false).SetTimelineSemaphores(true).Build(instance), "Creating the device");
//@@ end
//@@ step 7
    auto allocator = Take(FRG::GpuMemory::MemoryAllocator::Create(device), "Creating the allocator");
    FRG::Commands::CommandPoolDesc pd;
    pd.queueFamily = device.GraphicsQueue().FamilyIndex();
    auto pool = Take(FRG::Commands::CommandPool::Create(device, pd), "Creating the command pool");

    // A, which the first dispatch writes and the second reads; B, which the second writes. Each a row of the picture.
    auto makeRow = [&](const char* what) {
        return Take(FRG::Resources::ImageBuilder().SetExtent(W, 1).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(device, allocator), what);
    };
    auto a = makeRow("Creating image A");
    auto b = makeRow("Creating image B");
    auto readback = Take(FRG::Resources::BufferBuilder().SetSize(W * H * 4).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostCached)
                             .Build(device, allocator), "Creating the readback buffer");

    // Both images in one set: A at binding 0, B at binding 1, in GENERAL. The first pass uses only binding 0.
    auto layout = Take(FRG::Descriptors::DescriptorSetLayoutBuilder().AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                           .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT).Build(device), "Creating the set layout");
    auto sets = Take(FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(1).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 2).Build(device),
                     "Creating the descriptor allocator");
    const VkDescriptorSet set = Take(sets.Allocate(layout), "Allocating the set");
    FRG::Descriptors::DescriptorWriter().WriteImage(0, a.View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteImage(1, b.View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE).Update(device, set);

    // One file, two pipelines: FIRST defined for the pass that writes A.
    auto first = Take(FRG::Pipelines::ComputePipelineBuilder().SetShader(folder / "shader.comp", {FRG::Shaders::ShaderDefine{"FIRST", "1"}})
                          .AddDescriptorSetLayout(layout).Build(device), "Building the first pipeline");
    auto second = Take(FRG::Pipelines::ComputePipelineBuilder().SetShader(folder / "shader.comp").AddDescriptorSetLayout(layout).Build(device),
                       "Building the second pipeline");

//@@ end
//@@ step 7 until 8
    using FRG::FrameGraph::Usage;
    if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        Record(cb, a.Handle(), First(Usage::StorageWrite));
        Record(cb, b.Handle(), First(Usage::StorageWrite));
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, first.Layout(), 0, 1, &set, 0, nullptr);
        first.Bind(cb);
        vkCmdDispatch(cb, 1, 1, 1);
        Record(cb, a.Handle(), Between(Usage::StorageWrite, Usage::StorageRead));   // A written, then read by others
        second.Bind(cb);
        vkCmdDispatch(cb, 1, 1, 1);
        Record(cb, a.Handle(), Between(Usage::StorageRead, Usage::TransferSource));
        Record(cb, b.Handle(), Between(Usage::StorageWrite, Usage::TransferSource));
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.imageExtent = {W, 1, 1};
        vkCmdCopyImageToBuffer(cb, a.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &copy);
        copy.bufferOffset = W * 4;                                                // row 1
        vkCmdCopyImageToBuffer(cb, b.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &copy);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    })) Fail("Running the dispatches failed");
//@@ end
//@@ step 8
    using FRG::FrameGraph::Usage;
    // Two command buffers, two submissions: the first pass in one, the second and the copies in the other.
    auto handles = Take(pool.AllocatePrimary(2), "Allocating the command buffers");
    FRG::Commands::CommandBuffer firstHalf(handles[0]), secondHalf(handles[1]);
    if (!firstHalf.Begin()) Fail("Beginning the first command buffer failed");
    Record(firstHalf.Handle(), a.Handle(), First(Usage::StorageWrite));
    Record(firstHalf.Handle(), b.Handle(), First(Usage::StorageWrite));
    vkCmdBindDescriptorSets(firstHalf.Handle(), VK_PIPELINE_BIND_POINT_COMPUTE, first.Layout(), 0, 1, &set, 0, nullptr);
    first.Bind(firstHalf.Handle());
    vkCmdDispatch(firstHalf.Handle(), 1, 1, 1);
    if (!firstHalf.End()) Fail("Ending the first command buffer failed");

    if (!secondHalf.Begin()) Fail("Beginning the second command buffer failed");
    vkCmdBindDescriptorSets(secondHalf.Handle(), VK_PIPELINE_BIND_POINT_COMPUTE, second.Layout(), 0, 1, &set, 0, nullptr);
    second.Bind(secondHalf.Handle());
    vkCmdDispatch(secondHalf.Handle(), 1, 1, 1);
    Record(secondHalf.Handle(), a.Handle(), Between(Usage::StorageRead, Usage::TransferSource));
    Record(secondHalf.Handle(), b.Handle(), Between(Usage::StorageWrite, Usage::TransferSource));
    VkBufferImageCopy copy{};
    copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    copy.imageExtent = {W, 1, 1};
    vkCmdCopyImageToBuffer(secondHalf.Handle(), a.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &copy);
    copy.bufferOffset = W * 4;                                                    // row 1
    vkCmdCopyImageToBuffer(secondHalf.Handle(), b.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &copy);
    FRG::Resources::RecordHostReadBarrier(secondHalf.Handle(), VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    if (!secondHalf.End()) Fail("Ending the second command buffer failed");

//@@ end
//@@ step 8 until 9
    // Two submissions, one after the other, nothing between them yet; the host waits until both are done.
    if (!FRG::Sync::SubmitBuilder().AddCommandBuffer(firstHalf.Handle()).Submit(device.GraphicsQueue())) Fail("The first submission failed");
    if (!FRG::Sync::SubmitBuilder().AddCommandBuffer(secondHalf.Handle()).Submit(device.GraphicsQueue())) Fail("The second submission failed");
    if (!device.WaitIdle()) Fail("Waiting for the submissions failed");
//@@ end
//@@ step 9
    // The first submission signals 1 when its write is done; the second waits for 1 at the stage that reads it, and
    // signals 2 when everything in it is done, which the host waits for.
    auto timeline = Take(FRG::Sync::TimelineSemaphore::Create(device, 0), "Creating the timeline semaphore");
    const VkPipelineStageFlags2 written = FRG::FrameGraph::StageAccessFor(Usage::StorageWrite).stage;
    const VkPipelineStageFlags2 read = FRG::FrameGraph::StageAccessFor(Usage::StorageRead).stage;
    if (!FRG::Sync::SubmitBuilder().AddCommandBuffer(firstHalf.Handle()).AddSignal(timeline.Handle(), written, 1)
             .Submit(device.GraphicsQueue())) Fail("The first submission failed");
    if (!FRG::Sync::SubmitBuilder().AddWait(timeline.Handle(), read, 1).AddCommandBuffer(secondHalf.Handle())
             .AddSignal(timeline.Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 2).Submit(device.GraphicsQueue()))
        Fail("The second submission failed");
    if (!timeline.WaitFor(2)) Fail("Waiting for the second submission failed");
//@@ end
//@@ step 7
    if (!readback.Invalidate()) Fail("Reading the images back failed");

    const auto* bytes = static_cast<const uint8_t*>(readback.MappedData());
    const std::vector<uint8_t> pixels(bytes, bytes + size_t(W) * H * 4);
    if (!frgapp::WritePng(out, pixels, W, H)) Fail("Could not write the image");
    return 0;
}
//@@ end
