//@@ step 13
#include "Slivers.hpp"

#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 14
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 13

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{
//@@ step 14

namespace
{
constexpr uint32_t kCells    = 32u;    // each map: 32 x 32 cells
constexpr uint32_t kCellSize = 8u;     // pixels a cell, on the target
//@@ step 17
constexpr int32_t  kMapsTop  = 128;    // the two maps' top row on the target
//@@ step 14

/// What fan.vert and count.frag are pushed: where this map's cells start in the coverage image, and whether to emulate.
struct CountPush
{
    glm::vec2 origin;
    uint32_t  emulated;
};

void SetViewport(VkCommandBuffer cb, VkRect2D area)
{
    const VkViewport viewport{static_cast<float>(area.offset.x), static_cast<float>(area.offset.y),
                              static_cast<float>(area.extent.width), static_cast<float>(area.extent.height), 0.f, 1.f};
    vkCmdSetViewport(cb, 0u, 1u, &viewport);
    vkCmdSetScissor(cb, 0u, 1u, &area);
}

void BeginRendering(VkCommandBuffer cb, VkImageView view, VkExtent2D area, VkClearColorValue clear)
{
    VkRenderingAttachmentInfo attachment{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    attachment.imageView         = view;
    attachment.imageLayout       = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    attachment.loadOp            = VK_ATTACHMENT_LOAD_OP_CLEAR;
    attachment.storeOp           = VK_ATTACHMENT_STORE_OP_STORE;
    attachment.clearValue.color  = clear;
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = {{0, 0}, area};
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &attachment;
    vkCmdBeginRendering(cb, &rendering);
}
} // namespace
//@@ step 13

Slivers::Slivers() : App("Slivers", "A fan of slivers counted twice: by the ordinary rasterizer, and conservatively")
{
    AddChoiceOption<Mode>("conservative", "Who covers every cell a sliver touches: the GPU if it can, or the shaders",
                          {{"auto", Mode::Auto}, {"emulate", Mode::Emulate}}, mode_, "auto");
}
//@@ step 14

std::vector<glm::vec2> Slivers::MakeFan()
{
    // The rim: a square 24 cells across around the hub, a point every 2 cells, going round clockwise on the screen.
    std::vector<glm::vec2> rim;
    for (int k = -12; k < 12; k += 2) rim.push_back({12.f, float(k)});     // right side, going down
    for (int k = 12; k > -12; k -= 2) rim.push_back({float(k), 12.f});     // bottom, going left
    for (int k = 12; k > -12; k -= 2) rim.push_back({-12.f, float(k)});    // left side, going up
    for (int k = -12; k < 12; k += 2) rim.push_back({float(k), -12.f});    // top, going right
    const glm::vec2 hub{16.5f, 16.5f};                                  // the centre of cell (16, 16)
    std::vector<glm::vec2> fan;
    for (size_t i = 0; i < rim.size(); ++i)
    {
        fan.push_back(hub);
        fan.push_back(hub + rim[i]);
        fan.push_back(hub + rim[(i + 1) % rim.size()]);
    }
    return fan;
}
//@@ step 13

Result<void> Slivers::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] { return MakeDevice(); }},
//@@ step 14
        {"fan", [&] { return MakeFanBuffer(); }},
        {"coverage", [&] { return MakeCoverage(); }},
        {"count pipelines", [&] { return MakeCountPipelines(); }},
//@@ step 15
        {"show pipeline", [&] { return MakeShowPipeline(); }},
//@@ step 17
        {"wire pipeline", [&] { return MakeWirePipeline(); }},
//@@ step 13
    });
}

Result<void> Slivers::MakeDevice()
{
    Devices::DeviceFeatureSet features;
    features.GraphicsOperations()
//@@ step 17
        .Require(&VkPhysicalDeviceFeatures::fillModeNonSolid)
//@@ step 13
        .OptionalExtension(VK_EXT_CONSERVATIVE_RASTERIZATION_EXTENSION_NAME);
    if (auto made = CreateDevice(std::move(features)); !made)
        return made;
    const bool offered = Features().IsExtensionEnabled(VK_EXT_CONSERVATIVE_RASTERIZATION_EXTENSION_NAME);
    gpuConservative_ = offered && mode_ == Mode::Auto;
    LogInfo() << LogCategory() << "conservative rasterization: "
              << (gpuConservative_ ? "the GPU's own (VK_EXT_conservative_rasterization)"
                  : offered        ? "emulated (--conservative emulate)"
                                   : "emulated (VK_EXT_conservative_rasterization not offered)")
              << End();
    return Ok();
}
//@@ step 14

Result<void> Slivers::MakeFanBuffer()
{
    const std::vector<glm::vec2> fan = MakeFan();
    sliverCount_ = static_cast<uint32_t>(fan.size() / 3u);
    LogInfo() << LogCategory() << "the fan: " << sliverCount_ << " slivers" << End();
    return Resources::HostBuffer(Device(), Allocator(), std::span<const glm::vec2>(fan),
                                 VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "fan")
        .MoveInto(fan_);
}

Result<void> Slivers::MakeCoverage()
{
    if (TargetWidth() < 2u * kCells * kCellSize || TargetHeight() < 512u)
        return Failed(ErrorCode::InvalidArgument, "the two maps need a target of at least 512 x 512");
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(2u * kCells, kCells)
                        .SetFormat(VK_FORMAT_R16_SFLOAT)
                        .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT)
                        .SetDebugName("coverage")
                        .Build(Device(), Allocator())
                        .MoveInto(coverage_);
        !made)
        return made;
    if (auto made = Resources::SamplerBuilder()
                        .SetFilter(Resources::Filter::Nearest)
                        .SetAddressMode(Resources::AddressMode::ClampToEdge)
                        .Build(Device())
                        .MoveInto(sampler_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_VERTEX_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, coverage_->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
        .WriteBuffer(1, fan_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Slivers::MakeCountPipelines()
{
    Pipelines::GraphicsPipelineBuilder builder;
    builder.AddShader(ShaderPath("Shaders/fan.vert"))
        .AddShader(ShaderPath("Shaders/count.frag"))
        .SetCullMode(Pipelines::CullMode::None)
        .AddColorAttachment(VK_FORMAT_R16_SFLOAT, Pipelines::BlendMode::Additive)   // each fragment adds 1
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(CountPush));
//@@ step 14 until 16
    return builder.Build(Device()).MoveInto(countPipeline_);
//@@ step 16
    if (auto made = builder.Build(Device()).MoveInto(countPipeline_); !made)
        return made;
    if (!gpuConservative_)
        return Ok();
    // The GPU's own mode: the same pipeline, with one structure on the rasterization state's chain.
    VkPipelineRasterizationConservativeStateCreateInfoEXT conservative{
        VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_CONSERVATIVE_STATE_CREATE_INFO_EXT};
    conservative.conservativeRasterizationMode    = VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT;
    conservative.extraPrimitiveOverestimationSize = 0.f;
    VkPipelineRasterizationStateCreateInfo state = builder.Desc().rasterization;
    state.pNext = &conservative;
    return builder.SetRasterizationState(state).Build(Device()).MoveInto(conservativePipeline_);
//@@ step 14
}
//@@ step 15

Result<void> Slivers::MakeShowPipeline()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/show.vert"))
        .AddShader(ShaderPath("Shaders/show.frag"))
        .SetCullMode(Pipelines::CullMode::None)
        .AddColorAttachment(TargetFormat())
        .AddDescriptorSetLayout(*setLayout_)
        .Build(Device())
        .MoveInto(showPipeline_);
}
//@@ step 17

Result<void> Slivers::MakeWirePipeline()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/fan.vert"))
        .AddShader(ShaderPath("Shaders/wire.frag"))
        .SetPolygonMode(Pipelines::PolygonMode::Line)
        .SetCullMode(Pipelines::CullMode::None)
        .AddColorAttachment(TargetFormat())
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(CountPush))
        .Build(Device())
        .MoveInto(wirePipeline_);
}
//@@ step 13

Result<void> Slivers::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 14

    // The two maps: every count from 0, each fragment adding 1. Left, the ordinary rasterizer; right, conservative.
    const VkImage coverage = coverage_->Handle();
    Resources::TransitionImage(cb, coverage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    BeginRendering(cb, coverage_->View(), {2u * kCells, kCells}, VkClearColorValue{});
    const uint32_t corners = 3u * sliverCount_;
    countPipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, countPipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    SetViewport(cb, {{0, 0}, {kCells, kCells}});
    const CountPush left{{0.f, 0.f}, 0u};
    vkCmdPushConstants(cb, countPipeline_->Layout(), VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u,
                       sizeof(left), &left);
    vkCmdDraw(cb, corners, 1u, 0u, 0u);
//@@ step 16
    const Pipelines::Pipeline& right = gpuConservative_ ? *conservativePipeline_ : *countPipeline_;
    right.Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, right.Layout(), 0, 1, &set_, 0, nullptr);
    SetViewport(cb, {{static_cast<int32_t>(kCells), 0}, {kCells, kCells}});
    const CountPush push{{float(kCells), 0.f}, gpuConservative_ ? 0u : 1u};
    vkCmdPushConstants(cb, right.Layout(), VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(push),
                       &push);
    vkCmdDraw(cb, corners, 1u, 0u, 0u);
//@@ step 14
    vkCmdEndRendering(cb);
//@@ step 15
    Resources::TransitionImage(cb, coverage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
//@@ step 13 until 15

    // Until the maps are shown (Step 15): the target cleared to the background, then left where the framework reads it.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue background{{0.050f, 0.055f, 0.075f, 1.f}};
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &background, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 15

    // The target: both maps, 8 x 8 pixels a cell, then the slivers' edges over each.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    BeginRendering(cb, frame.Target().View(), TargetExtent(), VkClearColorValue{});
    showPipeline_->Bind(cb);
    frame.SetViewportAndScissor(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, showPipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDraw(cb, 3u, 1u, 0u, 0u);
//@@ step 17
    wirePipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, wirePipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    const CountPush plain{{0.f, 0.f}, 0u};
    vkCmdPushConstants(cb, wirePipeline_->Layout(), VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u,
                       sizeof(plain), &plain);
    for (uint32_t half = 0; half < 2u; ++half)
    {
        SetViewport(cb, {{static_cast<int32_t>(half * kCells * kCellSize), kMapsTop}, {kCells * kCellSize, kCells * kCellSize}});
        vkCmdDraw(cb, corners, 1u, 0u, 0u);
    }
//@@ step 15
    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 13

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
