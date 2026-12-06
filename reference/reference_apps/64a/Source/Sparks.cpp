#include "Sparks.hpp"

#include <Common/Colour.hpp>
#include <Commands/Command.hpp>
#include <Core/Log.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Framework/Steps.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Sync/Sync.hpp>

#include <glm/glm.hpp>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr uint32_t kCapacity = 4096u;   // sparks a list holds: the shaders' kCapacity
constexpr uint32_t kSpawn    = 32u;     // new sparks a frame: the shaders' kSpawn
constexpr uint32_t kGroup    = 64u;     // the compute shader's local size
constexpr uint32_t kSky      = 0x0B0E1Au;
// A list: the count, three unused words, then kCapacity sparks.
constexpr VkDeviceSize kListBytes = 16u + kCapacity * sizeof(Sparks::Spark);
static_assert(sizeof(Sparks::Spark) == 32u, "the shaders' Spark is 32 bytes");
} // namespace

Sparks::Sparks() : App("Sparks", "A fountain of sparks, compacted each frame by a ballot and one atomic a subgroup")
{
    AddOption("seed", "Which sparks the fountain throws", seed_);
}

Result<void> Sparks::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations().Require(&VkPhysicalDeviceFeatures::largePoints);
             return CreateDevice(std::move(features));
         }},
        {"subgroups", [&] { return CheckSubgroups(); }},
        {"lists", [&] { return MakeLists(); }},
        {"sets", [&] { return MakeSets(); }},
        {"compute pipeline", [&] { return MakeComputePipeline(); }},
        {"draw pipeline", [&] { return MakeDrawPipeline(); }},
    });
}

Result<void> Sparks::CheckSubgroups()
{
    const Devices::DeviceDescription gpu = Devices::DescribePhysicalDevice(Device().PhysicalHandle(), VK_NULL_HANDLE);
    if (!gpu.subgroupOps.Contains(Devices::SubgroupOp::Basic | Devices::SubgroupOp::Ballot))
        return Failed(ErrorCode::NotSupported, "this GPU's subgroups cannot take a ballot");
    subgroupSize_ = gpu.subgroupSize;
    LogInfo() << LogCategory() << "subgroups of " << gpu.subgroupSize << End();
    return Ok();
}

Result<void> Sparks::MakeLists()
{
    for (uint32_t s = 0; s < 2u; ++s)
        if (auto made = Resources::BufferBuilder()
                            .SetSize(kListBytes)
                            .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT)
                            .SetMemory(GpuMemory::MemoryUsage::DeviceLocal)
                            .SetDebugName(s == 0u ? "list 0" : "list 1")
                            .Build(Device(), Allocator())
                            .MoveInto(lists_[s]);
            !made)
            return made;
    // Both lists start empty: frame 0 reads list 0, whose count must be 0.
    return Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
        for (const auto& list : lists_)
            vkCmdFillBuffer(cb, list->Handle(), 0u, VK_WHOLE_SIZE, 0u);
    });
}

Result<void> Sparks::MakeSets()
{
    // Set s is the frame that reads list s: binding 0 the list it reads, binding 1 the list it writes, which the
    // draw reads too.
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                                    VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(2)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    for (uint32_t s = 0; s < 2u; ++s)
    {
        if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_[s]); !made)
            return made;
        const uint32_t written = ring_.SlotFor(s + 1u);
        Descriptors::DescriptorWriter()
            .WriteBuffer(0, lists_[s]->Handle(), 0, kListBytes, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
            .WriteBuffer(1, lists_[written]->Handle(), 0, kListBytes, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
            .Update(Device(), set_[s]);
    }
    return Ok();
}

Result<void> Sparks::MakeComputePipeline()
{
    // One invocation a slot of the list read, then one for each new spark.
    groups_ = Pipelines::DispatchFor({kCapacity + kSpawn, 1u, 1u}, {kGroup, 1u, 1u});
    LogInfo() << LogCategory() << "the step: " << groups_.x << " groups of " << kGroup << ", "
              << groups_.x * kGroup / subgroupSize_ << " subgroups: at most that many atomic adds a frame" << End();
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/sparks.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Step))
        .Build(Device())
        .MoveInto(compute_);
}

Result<void> Sparks::MakeDrawPipeline()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/sparks.vert"))
        .AddShader(ShaderPath("Shaders/sparks.frag"))
        .SetTopology(VK_PRIMITIVE_TOPOLOGY_POINT_LIST)
        .AddColorAttachment(TargetFormat(), Pipelines::BlendMode::Additive)
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::vec2))
        .Build(Device())
        .MoveInto(draw_);
}

Result<void> Sparks::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

    // The ring: this frame reads the list the frame before wrote, and writes the other one.
    const uint32_t read    = ring_.SlotFor(frame.Index());
    const uint32_t written = ring_.SlotFor(frame.Index() + 1u);

    // What the frame before did with the lists (its compaction, its draw) before this frame empties one.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_CLEAR_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
    // The list this frame writes starts empty: count 0, and every slot's life 0.
    vkCmdFillBuffer(cb, lists_[written]->Handle(), 0u, VK_WHOLE_SIZE, 0u);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);

    // The compaction: every spark moved, the survivors and the new sparks packed into the written list.
    compute_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute_->Layout(), 0, 1, &set_[read], 0, nullptr);
    const Step step{static_cast<uint32_t>(frame.Index()), seed_};
    vkCmdPushConstants(cb, compute_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Step), &step);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    // The vertex shader reads the list the compaction wrote.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);

    // The sparks as points, added onto the night sky, and the list's slots as a strip of pixels at the bottom.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = frame.Target().View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue.color = Common::Colour::FromHex(kSky).AsClearColor();
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
    draw_->Bind(cb);
    frame.SetViewportAndScissor(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, draw_->Layout(), 0, 1, &set_[read], 0, nullptr);
    const glm::vec2 size{static_cast<float>(TargetWidth()), static_cast<float>(TargetHeight())};
    vkCmdPushConstants(cb, draw_->Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::vec2), &size);
    vkCmdDraw(cb, 2u * kCapacity, 1u, 0u, 0u);
    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
