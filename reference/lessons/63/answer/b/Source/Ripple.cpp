//@@ step 15
#include "Ripple.hpp"

#include <Common/Colour.hpp>
#include <Core/Log.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Framework/Steps.hpp>
//@@ step 16
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 15
#include <Resources/Image.hpp>
//@@ step 20
#include <Sync/Sync.hpp>
//@@ step 15

//@@ step 20
#include <glm/glm.hpp>

//@@ step 15
using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr uint32_t kRings = 64u;          // one invocation a ring, one group: the shader's local size
constexpr uint32_t kTable = 0x2E3440u;    // the clear: no pixel of the ripple is this colour
} // namespace

Ripple::Ripple() : App("Ripple", "A ripple of 64 rings: as made on the left, smoothed by subgroup shuffles on the right")
{
//@@ step 19
    AddOption("seed", "Which jitter the ring widths get", seed_);
//@@ step 15
}

Result<void> Ripple::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             return CreateDevice(std::move(features));
         }},
        {"subgroups", [&] { return CheckSubgroups(); }},
//@@ step 19
        {"rings", [&] { return MakeRings(); }},
        {"set", [&] { return MakeSet(); }},
        {"compute pipeline", [&] { return MakeComputePipeline(); }},
//@@ step 16
        {"draw pipeline", [&] { return MakeDrawPipeline(); }},
//@@ step 15
    });
}

Result<void> Ripple::CheckSubgroups()
{
    const Devices::DeviceDescription gpu = Devices::DescribePhysicalDevice(Device().PhysicalHandle(), VK_NULL_HANDLE);
    if (!gpu.subgroupOps.Contains(Devices::SubgroupOp::Basic | Devices::SubgroupOp::Shuffle))
        return Failed(ErrorCode::NotSupported, "this GPU's subgroups cannot shuffle");
    // The sizes a compute shader's subgroups may have: a SPIR-V 1.6 shader may get any of them (Vulkan 1.3).
    VkPhysicalDeviceSubgroupSizeControlProperties sizes{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_SIZE_CONTROL_PROPERTIES};
    VkPhysicalDeviceProperties2 properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    properties.pNext = &sizes;
    vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);
    if (sizes.minSubgroupSize < 4u)
        return Failed(ErrorCode::NotSupported, "this GPU's subgroups may be " + std::to_string(sizes.minSubgroupSize) +
                                                   " wide: the smoothing exchanges values in fours");
    if (sizes.maxSubgroupSize > kRings)
        return Failed(ErrorCode::NotSupported, "this GPU's subgroups may be " + std::to_string(sizes.maxSubgroupSize) +
                                                   " wide: a group of 64 would not hold whole subgroups");
    LogInfo() << LogCategory() << "subgroups of " << gpu.subgroupSize << " (" << sizes.minSubgroupSize << " to "
              << sizes.maxSubgroupSize << "): " << kRings / gpu.subgroupSize << " for the 64 rings" << End();
    return Ok();
}
//@@ step 19

Result<void> Ripple::MakeRings()
{
    return Resources::BufferBuilder()
        .SetSize(kRings * 4u * sizeof(uint32_t))
        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
        .SetMemory(GpuMemory::MemoryUsage::DeviceLocal)
        .SetDebugName("rings")
        .Build(Device(), Allocator())
        .MoveInto(rings_);
}

Result<void> Ripple::MakeSet()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                                    VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_FRAGMENT_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, rings_->Handle(), 0, kRings * 4u * sizeof(uint32_t), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Ripple::MakeComputePipeline()
{
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/ripple.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(uint32_t))
        .Build(Device())
        .MoveInto(compute_);
}
//@@ step 16

Result<void> Ripple::MakeDrawPipeline()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/ripple.vert"))
        .AddShader(ShaderPath("Shaders/ripple.frag"))
        .AddColorAttachment(TargetFormat())
//@@ step 20
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(glm::vec2))
//@@ step 16
        .Build(Device())
        .MoveInto(draw_);
}
//@@ step 15

Result<void> Ripple::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 19

    // The rings: one group of 64, one invocation a ring.
    compute_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, compute_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(uint32_t), &seed_);
    vkCmdDispatch(cb, 1u, 1u, 1u);
//@@ step 20
    // The fragment shader reads what the compute shader wrote.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
//@@ step 15

//@@ step 15 until 16
    // The target: cleared in a rendering of its own, then left as the framework expects.
//@@ step 16
    // The ripple: one triangle over the whole target, in a rendering that clears it first.
//@@ step 15
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = frame.Target().View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue.color = Common::Colour::FromHex(kTable).AsClearColor();
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
//@@ step 16
    draw_->Bind(cb);
    frame.SetViewportAndScissor(cb);
//@@ step 20
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, draw_->Layout(), 0, 1, &set_, 0, nullptr);
    // The middle of the target's middle pixel: along its row, a pixel's distance is a whole number of pixels.
    const glm::vec2 centre{0.5f * static_cast<float>(TargetWidth()) + 0.5f, 0.5f * static_cast<float>(TargetHeight()) + 0.5f};
    vkCmdPushConstants(cb, draw_->Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(glm::vec2), &centre);
//@@ step 16
    vkCmdDraw(cb, 3u, 1u, 0u, 0u);
//@@ step 15
    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
