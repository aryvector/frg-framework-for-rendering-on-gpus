//@@ step 8
#include "Hindsight.hpp"

#include <Core/Log.hpp>
//@@ step 9
#include <FrameGraph/RenderTargets.hpp>
//@@ step 8
#include <Framework/Steps.hpp>
//@@ step 9
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 8
#include <Resources/Image.hpp>
//@@ step 9
#include <Sync/Sync.hpp>
//@@ step 8

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;
//@@ step 9
using FrameGraph::TargetUse;
//@@ step 8

namespace Apps
{
//@@ step 9

namespace
{
constexpr uint32_t kGroup = 8u;   // the shaders' local size, 8 x 8
static_assert(sizeof(Hindsight::Camera) == 224u, "the shaders' Camera block is 224 bytes");

// The camera: frame f's eye slides along kSlide from kStart, looking at kLookAt.
const glm::vec3 kStart{-1.2f, 1.7f, 4.2f};
const glm::vec3 kSlide{1.0f, 0.25f, 0.0f};
const glm::vec3 kLookAt{0.0f, 0.5f, 0.0f};
constexpr float kFovY = 50.0f;   // degrees
constexpr float kNear = 0.1f, kFar = 100.0f;
} // namespace
//@@ step 8

Hindsight::Hindsight() : App("Hindsight", "Where was each pixel last frame? Motion vectors, history and disocclusion")
{
    AddOption("step", "How far the camera slides each frame", step_);
}

Result<void> Hindsight::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             return CreateDevice(std::move(features));
         }},
//@@ step 9
        {"targets", [&] { return MakeTargets(); }},
        {"camera", [&] { return MakeCamera(); }},
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 8
    });
}
//@@ step 9

Result<void> Hindsight::MakeTargets()
{
    // Half the output's size each way: the poster shows four of them, two by two (Lesson 94).
    FrameGraph::TargetSize half;
    half.mode  = FrameGraph::TargetSize::Mode::RelativeToOutput;
    half.scale = 0.5f;
    extent_    = FrameGraph::ResolveExtent(half, TargetExtent());

    // Every way each image is used, and the usage that follows (Lesson 94).
    const std::vector<TargetUse> storage{TargetUse::Storage};
    const std::vector<TargetUse> shown{TargetUse::Storage, TargetUse::CopySource};
    for (const auto* uses : {&storage, &shown})
        for (const std::string& problem : FrameGraph::ValidateUses(*uses))
            return Failed(ErrorCode::InvalidArgument, problem);
    const auto make = [&](VkExtent2D extent, VkFormat format, const std::vector<TargetUse>& uses, std::string name,
                          std::optional<Resources::Image>& out) {
        return Resources::ImageBuilder()
            .SetExtent(extent.width, extent.height)
            .SetFormat(format)
            .AddUsage(FrameGraph::RequiredUsage(uses))
            .SetDebugName(std::move(name))
            .Build(Device(), Allocator())
            .MoveInto(out);
    };
    for (uint32_t k = 0u; k < 2u; ++k)
    {
        if (auto made = make(extent_, VK_FORMAT_R8G8B8A8_UNORM, storage, "colour " + std::to_string(k), colour_[k]); !made)
            return made;
        if (auto made = make(extent_, VK_FORMAT_R32_SFLOAT, storage, "depth " + std::to_string(k), depth_[k]); !made)
            return made;
    }
    if (auto made = make(extent_, VK_FORMAT_R32G32B32A32_SFLOAT, storage, "motion", motion_); !made)
        return made;
    LogInfo() << LogCategory() << "targets " << extent_.width << " x " << extent_.height << ", the output "
              << TargetWidth() << " x " << TargetHeight() << End();
    return make(TargetExtent(), VK_FORMAT_R8G8B8A8_UNORM, shown, "poster", poster_);
}

Result<void> Hindsight::MakeCamera()
{
    const Camera first{};
    return Resources::HostBuffer(Device(), Allocator(), std::span(&first, 1), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, "camera")
        .MoveInto(camera_);
}

Result<void> Hindsight::MakePipelines()
{
    // One set layout for both passes: the camera, this frame's targets, last frame's, and the poster.
    const VkShaderStageFlags compute = VK_SHADER_STAGE_COMPUTE_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, compute)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)    // colour, this frame
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)    // depth, this frame
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)    // motion
                        .AddBinding(4, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)    // colour, last frame
                        .AddBinding(5, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)    // depth, last frame
                        .AddBinding(6, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, compute)    // the poster
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(2)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 6)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    // Set k is for the frames that write pair k: this frame's targets are pair k, last frame's the other pair.
    for (uint32_t k = 0u; k < 2u; ++k)
    {
        if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_[k]); !made)
            return made;
        const uint32_t last = 1u - k;
        const auto image = [](const std::optional<Resources::Image>& i) { return i->View(); };
        Descriptors::DescriptorWriter()
            .WriteBuffer(0, camera_->Handle(), 0u, sizeof(Camera), VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)
            .WriteImage(1, image(colour_[k]), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .WriteImage(2, image(depth_[k]), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .WriteImage(3, image(motion_), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .WriteImage(4, image(colour_[last]), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .WriteImage(5, image(depth_[last]), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .WriteImage(6, image(poster_), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .Update(Device(), set_[k]);
    }

    // One invocation a pixel of the targets, the groups rounded up (Lesson 55).
    const Pipelines::DispatchSize local{kGroup, kGroup, 1u};
    groups_ = Pipelines::DispatchFor({extent_.width, extent_.height, 1u}, local);
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    if (const auto problems = Pipelines::ValidateDispatch(groups_, local, limits); !problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << groups_.x << " x " << groups_.y << " groups of 8 x 8, " << step_
              << " a frame" << End();

    const auto build = [&](const char* shader, std::optional<Pipelines::Pipeline>& out) {
        return Pipelines::ComputePipelineBuilder()
            .SetShader(ShaderPath(shader))
            .AddDescriptorSetLayout(*setLayout_)
            .Build(Device())
            .MoveInto(out);
    };
    return build("Shaders/scene.comp", scene_) && build("Shaders/reproject.comp", reproject_);
}
//@@ step 8

Result<void> Hindsight::ExecuteIteration(Frame& frame)
{
//@@ step 9
    // This frame's camera, and last frame's, which the motion vectors come from.
    const float     f   = static_cast<float>(frame.Index());
    const glm::vec3 eye = kStart + f * step_ * kSlide;
    const float aspect  = static_cast<float>(extent_.width) / static_cast<float>(extent_.height);
    const glm::mat4 viewProjection = Common::Perspective(glm::radians(kFovY), aspect, kNear, kFar) * Common::LookAt(eye, kLookAt);
    Camera camera{};
    camera.viewProjection         = viewProjection;
    camera.inverseViewProjection  = glm::inverse(viewProjection);
//@@ step 11
    camera.previousViewProjection = frame.Index() == 0u ? viewProjection : previousViewProjection_;
//@@ step 9
    camera.eye                    = glm::vec4(eye, 1.0f);
//@@ step 12
    camera.hasHistory             = frame.Index() == 0u ? 0u : 1u;
//@@ step 9
    if (auto written = camera_->Write(std::as_bytes(std::span(&camera, 1))); !written)
        return written;
    if (auto flushed = camera_->Flush(); !flushed)
        return flushed;

//@@ step 8
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 8 until 9

    // For now the target is cleared to one dark grey, and left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &grey, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 9

    // The targets go to GENERAL once, on the first frame, and stay there: the history must keep what it holds.
    if (frame.Index() == 0u)
        for (const auto* image : {&colour_[0], &colour_[1], &depth_[0], &depth_[1], &motion_})
            Resources::TransitionImage(cb, (*image)->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                       VK_IMAGE_LAYOUT_GENERAL);
    // Last frame's writes before this frame reads them, and its reads before this frame writes over them.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    const VkImage poster = poster_->Handle();
    Resources::TransitionImage(cb, poster, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);

    // Pass 1, the scene: colour, depth and motion into this frame's targets.
    const VkDescriptorSet set = set_[frame.Index() % 2u];
    scene_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, scene_->Layout(), 0, 1, &set, 0, nullptr);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);

    // Pass 2 reads what pass 1 wrote: the hand-over.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);

    // Pass 2, the reprojection: each pixel back into last frame's targets, and the poster.
    reproject_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, reproject_->Layout(), 0, 1, &set, 0, nullptr);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    Resources::TransitionImage(cb, poster, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);

    // The poster onto the target, which is then left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkOffset3D corner{static_cast<int32_t>(TargetWidth()), static_cast<int32_t>(TargetHeight()), 1};
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = corner;
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[1]  = corner;
    vkCmdBlitImage(cb, poster, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u,
                   &blit, VK_FILTER_NEAREST);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 8

    vkEndCommandBuffer(cb);
//@@ step 11
    previousViewProjection_ = viewProjection;   // next frame's "last frame"
//@@ step 8
    return frame.Submit(cb);
}

} // namespace Apps
