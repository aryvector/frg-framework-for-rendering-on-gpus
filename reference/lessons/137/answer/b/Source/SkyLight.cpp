//@@ step 13
#include "SkyLight.hpp"

#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 14
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 13
#include <Resources/Image.hpp>
//@@ step 14
#include <Sync/Sync.hpp>
//@@ step 13

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{
//@@ step 14

namespace
{
constexpr uint32_t kMapWidth = 256u, kMapHeight = 128u;   // the environment map's texels: longitude, then latitude
constexpr uint32_t kGroup = 8u;                           // picture.comp's local size, 8 x 8
static_assert(sizeof(SkyLight::Push) == 8u, "the shaders' push block is 8 bytes");
} // namespace
//@@ step 13

SkyLight::SkyLight() : App("SkyLight", "A ball under a sunset sky: cosine-weighted directions, and directions drawn from the sky's own light")
{
    AddOption("samples", "Directions a pixel of each ball", samples_);
    AddOption("seed", "Mixed into every pixel's random numbers", seed_);
}

Result<void> SkyLight::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             return CreateDevice(std::move(features));
         }},
//@@ step 14
        {"resources", [&] { return MakeResources(); }},
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 13
    });
}
//@@ step 14

Result<void> SkyLight::MakeResources()
{
    if (TargetWidth() != 512u || TargetHeight() != 512u)
        return Failed(ErrorCode::InvalidArgument, "the picture is 512 x 512: the map, two strips and two balls");
    if (samples_ == 0u)
        return Failed(ErrorCode::InvalidArgument, "--samples must be at least 1");

    // The picture: picture.comp writes it, the frame blits it onto the target.
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(TargetWidth(), TargetHeight())
                        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                        .SetDebugName("picture")
                        .Build(Device(), Allocator())
                        .MoveInto(picture_);
        !made)
        return made;
    // The GPU's own buffers: written by one pass, read by the next.
    auto buffer = [&](VkDeviceSize bytes, const char* name, std::optional<Resources::Buffer>& out) {
        return Resources::BufferBuilder()
            .SetSize(bytes)
            .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
            .SetMemory(GpuMemory::MemoryUsage::DeviceLocal)
            .SetDebugName(name)
            .Build(Device(), Allocator())
            .MoveInto(out);
    };
    const VkDeviceSize texels = VkDeviceSize{kMapWidth} * kMapHeight;
    // The map: each texel's light (rgb) and its weight (a), the light's brightness times sin(theta).
    if (auto made = buffer(texels * 4u * sizeof(float), "map", map_); !made)
        return made;
    // Every row's running sum of the weights, over the row's total: 0 to 1 along the row.
    if (auto made = buffer(texels * sizeof(float), "rows", rows_); !made)
        return made;
    // Each row's total, the running sum of those over the map's total, and the map's total.
    return buffer((2u * kMapHeight + 1u) * sizeof(float), "marginal", marginal_);
}

Result<void> SkyLight::MakePipelines()
{
    // One set for the three shaders: the picture at binding 0, the map at 1, the rows at 2, the marginal at 3.
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, compute)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 3)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteBuffer(1, map_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(2, rows_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(3, marginal_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);

    // The picture: one invocation a pixel, the groups rounded up (Lesson 55).
    const Pipelines::DispatchSize local{kGroup, kGroup, 1u};
    groups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, local);
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    if (const auto problems = Pipelines::ValidateDispatch(groups_, local, limits); !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << "a map of " << kMapWidth << " x " << kMapHeight << " texels; " << samples_
              << " directions a pixel of each ball" << End();

    // Every pipeline of the app: one shader, the one set, the push constants.
    auto make = [&](const char* shader, std::optional<Pipelines::Pipeline>& out) {
        return Pipelines::ComputePipelineBuilder()
            .SetShader(ShaderPath(shader))
            .AddDescriptorSetLayout(*setLayout_)
            .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push))
            .Build(Device())
            .MoveInto(out);
    };
    if (auto made = make("Shaders/rows.comp", rowSums_); !made)
        return made;
//@@ step 15
    if (auto made = make("Shaders/marginal.comp", rowTotals_); !made)
        return made;
//@@ step 14
    return make("Shaders/picture.comp", draw_);
}
//@@ step 13

Result<void> SkyLight::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 13 until 14

    // For now the target is cleared to one dark grey, and left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &grey, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 14

    const Push push{samples_, seed_};
    auto run = [&](const Pipelines::Pipeline& pipeline, uint32_t x, uint32_t y) {
        pipeline.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 1, &set_, 0, nullptr);
        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Push), &push);
        vkCmdDispatch(cb, x, y, 1u);
    };
    const VkPipelineStageFlags2 shader = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    const VkAccessFlags2 write = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
    const VkAccessFlags2 readWrite = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;

//@@ step 14 until 15
    // One group a row: the map's texels.
//@@ step 15
    // One group a row: the map's texels, and each row's prefix sum.
//@@ step 14
    run(*rowSums_, kMapHeight, 1u);
    Sync::RecordMemoryBarrier(cb, shader, write, shader, readWrite);
//@@ step 15
    // One group: the prefix sum of the rows' totals.
    run(*rowTotals_, 1u, 1u);
    Sync::RecordMemoryBarrier(cb, shader, write, shader, readWrite);
//@@ step 14
    // The picture: the map, the two strips, the two balls.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    run(*draw_, groups_.x, groups_.y);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);

    // The picture onto the target, which is then left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkOffset3D corner{static_cast<int32_t>(TargetWidth()), static_cast<int32_t>(TargetHeight()), 1};
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = corner;
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[1]  = corner;
    vkCmdBlitImage(cb, picture, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &blit,
                   VK_FILTER_NEAREST);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 13

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
