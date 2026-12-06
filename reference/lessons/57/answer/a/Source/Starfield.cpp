//@@ step 11
#include "Starfield.hpp"

//@@ step 11 until 13
#include <Common/Colour.hpp>
//@@ step 15
#include <Core/Log.hpp>
//@@ step 11
#include <Framework/Steps.hpp>
//@@ step 13
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 11

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 11 until 13
constexpr uint32_t kNight     = 0x040614u;   // the top of the night sky, stored as it is (the target is UNORM)
//@@ step 13
constexpr uint32_t kSky       = 128u;   // the sky's texels a side
constexpr uint32_t kSkyGroup  = 8u;     // sky.comp's local size, 8 x 8
//@@ step 15
constexpr uint32_t kGroup     = 16u;    // glow.comp's local size, 16 x 16
constexpr uint32_t kRadius    = 6u;     // the blur reaches 6 pixels each way: a box of 13 x 13
constexpr uint32_t kTile      = kGroup + 2u * kRadius;            // 28: the group's 16 and a halo of 6 each side
constexpr uint32_t kTileBytes = kTile * kTile * 16u;              // glow.comp's tile: 784 vec4s, 12544 bytes
//@@ step 11
} // namespace

Starfield::Starfield() : App("Starfield", "A starfield, made by one pass and blurred through shared memory by another")
{
//@@ step 13
    AddOption("seed", "Which random stars the sky has", seed_);
    AddOption("stars", "Random stars in a thousand texels of the sky", stars_);
    AddOption("glow", "How strongly the blurred sky is added: 0 for none", glow_);
//@@ step 11
}

Result<void> Starfield::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             return CreateDevice(std::move(features));
         }},
//@@ step 13
        {"sky", [&] { return MakeSky(); }},
        {"sky pass", [&] { return MakeSkyPass(); }},
//@@ step 15
        {"picture", [&] { return MakePicture(); }},
        {"glow pass", [&] { return MakeGlowPass(); }},
//@@ step 11
    });
}
//@@ step 13

Result<void> Starfield::MakeSky()
{
    return Resources::ImageBuilder()
        .SetExtent(kSky, kSky)
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
//@@ step 13 until 16
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
//@@ step 16
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT)
//@@ step 13
        .SetDebugName("sky")
        .Build(Device(), Allocator())
        .MoveInto(sky_);
}

Result<void> Starfield::MakeSkyPass()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(skyLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(2)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*skyLayout_).MoveInto(skySet_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, sky_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .Update(Device(), skySet_);

    skyGroups_ = Pipelines::DispatchFor({kSky, kSky, 1u}, {kSkyGroup, kSkyGroup, 1u});
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/sky.comp"))
        .AddDescriptorSetLayout(*skyLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Settings))
        .Build(Device())
        .MoveInto(skyPipeline_);
}
//@@ step 15

Result<void> Starfield::MakePicture()
{
    if (auto made = Resources::SamplerBuilder()
                        .SetFilter(Resources::Filter::Linear)
                        .SetAddressMode(Resources::AddressMode::ClampToEdge)
                        .SetDebugName("sky")
                        .Build(Device())
                        .MoveInto(sampler_);
        !made)
        return made;
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}

Result<void> Starfield::MakeGlowPass()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(glowLayout_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*glowLayout_).MoveInto(glowSet_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, sky_->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
        .WriteImage(1, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .Update(Device(), glowSet_);

    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    if (!Pipelines::SharedMemoryFits(kTileBytes, limits))
        return Failed(ErrorCode::NotSupported, "the tile, " + std::to_string(kTileBytes) + " bytes, is more shared memory "
                                               "than a group may have here, " + std::to_string(limits.maxSharedMemorySize));
    glowGroups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {kGroup, kGroup, 1u});
    const auto problems = Pipelines::ValidateDispatch(glowGroups_, {kGroup, kGroup, 1u}, limits);
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << "the glow: " << glowGroups_.x << " x " << glowGroups_.y << " groups of 16 x 16, a tile of "
              << kTile << " x " << kTile << ", " << kTileBytes << " bytes of shared memory a group" << End();
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/glow.comp"))
        .AddDescriptorSetLayout(*glowLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Settings))
        .Build(Device())
        .MoveInto(glowPipeline_);
}
//@@ step 11

Result<void> Starfield::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 11 until 13

    // The target, cleared to the night's darkest blue, then left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue night = Common::Colour::FromHex(kNight).AsClearColor();
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &night, 1u, &all);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 13
    const Settings settings{seed_, stars_, glow_};

    // Pass 1: the sky, written as a storage image, in GENERAL.
    const VkImage sky = sky_->Handle();
    Resources::TransitionImage(cb, sky, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    skyPipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, skyPipeline_->Layout(), 0, 1, &skySet_, 0, nullptr);
    vkCmdPushConstants(cb, skyPipeline_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Settings), &settings);
    vkCmdDispatch(cb, skyGroups_.x, skyGroups_.y, skyGroups_.z);
//@@ step 13 until 16

    // Until the glow pass: the sky itself on the target, four times its size, each texel a square.
    Resources::TransitionImage(cb, sky, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = {static_cast<int32_t>(kSky), static_cast<int32_t>(kSky), 1};
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[1]  = {static_cast<int32_t>(TargetWidth()), static_cast<int32_t>(TargetHeight()), 1};
    vkCmdBlitImage(cb, sky, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &blit,
                   VK_FILTER_NEAREST);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 16
    // Between the passes: the sky's writes done and visible before the glow pass samples it, in the layout it samples in.
    Resources::TransitionImage(cb, sky, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    // Pass 2: the glow, sampling the sky through each group's tile, writing the picture in GENERAL.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    glowPipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, glowPipeline_->Layout(), 0, 1, &glowSet_, 0, nullptr);
    vkCmdPushConstants(cb, glowPipeline_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Settings), &settings);
    vkCmdDispatch(cb, glowGroups_.x, glowGroups_.y, glowGroups_.z);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);

    // The picture onto the target, pixel for pixel; then the target as the framework expects it.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const int32_t w = static_cast<int32_t>(TargetWidth());
    const int32_t h = static_cast<int32_t>(TargetHeight());
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = {w, h, 1};
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[1]  = {w, h, 1};
    vkCmdBlitImage(cb, picture, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &blit,
                   VK_FILTER_NEAREST);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 11

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
