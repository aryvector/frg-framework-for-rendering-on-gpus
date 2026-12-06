//@@ step 8
#include "Spotlight.hpp"

//@@ step 9
#include <Commands/Command.hpp>
//@@ step 8
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 10
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 9
#include <Resources/Buffer.hpp>
#include <Resources/ImageView.hpp>
//@@ step 8

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 10
constexpr uint32_t kTile       = 8u;     // a rate image texel covers 8 x 8 pixels: the learner's GPU's only texel size
constexpr uint32_t kGroup      = 8u;     // rates.comp's local size, 8 x 8: one invocation for each tile
//@@ step 9
constexpr uint32_t kBeamSize   = 256u;   // texels in the beam's 1D image
//@@ step 10
constexpr float    kLampHeight = 260.f;
constexpr float    kLampRadius = 210.f;
//@@ step 9

// ---- The beam (given in the README): how bright the lamp's light is at u, from its axis (0) to its edge (1). ----
float Smooth(float e0, float e1, float x)
{
    const float t = std::clamp((x - e0) / (e1 - e0), 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}

// Bright on the axis, a plateau, then a soft edge; it never rises as u grows, and it is 0 from u = 1 on.
float Beam(float u)
{
    return (1.f - 0.3f * Smooth(0.f, 0.4f, u)) * (1.f - Smooth(0.6f, 1.f, u));
}
//@@ step 10

// One barrier on the rate image: its stage, access and layout before, and after.
void RateBarrier(VkCommandBuffer cb, VkImage image, VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess,
                 VkImageLayout oldLayout, VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess,
                 VkImageLayout newLayout)
{
    VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    b.srcStageMask        = srcStage;
    b.srcAccessMask       = srcAccess;
    b.dstStageMask        = dstStage;
    b.dstAccessMask       = dstAccess;
    b.oldLayout           = oldLayout;
    b.newLayout           = newLayout;
    b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image               = image;
    b.subresourceRange    = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dependency.imageMemoryBarrierCount = 1u;
    dependency.pImageMemoryBarriers    = &b;
    vkCmdPipelineBarrier2(cb, &dependency);
}
//@@ step 8
} // namespace

Spotlight::Spotlight()
    : App("Spotlight", "A cobbled street under one lamp: full rate in its light, coarse in the dark")
{
//@@ step 13
    AddChoiceOption<Rates>("vrs", "Who applies the rates: the GPU if it can, or the fragment shader",
                           {{"auto", Rates::Auto}, {"emulate", Rates::Emulate}}, rates_, "auto");
//@@ step 8
    AddOption("lamp_x", "Where the lamp hangs, across, in pixels", lampX_);
    AddOption("lamp_y", "Where the lamp hangs, down, in pixels", lampY_);
}

Result<void> Spotlight::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
//@@ step 8 until 10
             features.GraphicsOperations();
//@@ step 10 until 13
             features.GraphicsOperations()
                 .ComputeOperations()
                 .Require(&VkPhysicalDeviceFeatures::shaderStorageImageExtendedFormats);
//@@ step 13
             features.GraphicsOperations()
                 .ComputeOperations()
                 .Require(&VkPhysicalDeviceFeatures::shaderStorageImageExtendedFormats)
                 .OptionalExtension(VK_KHR_FRAGMENT_SHADING_RATE_EXTENSION_NAME)
                 .Optional(&VkPhysicalDeviceFragmentShadingRateFeaturesKHR::attachmentFragmentShadingRate);
//@@ step 8
             return CreateDevice(std::move(features));
         }},
//@@ step 13
        {"rates", [&] { return ChooseRates(); }},
//@@ step 9
        {"beam", [&] { return MakeBeam(); }},
//@@ step 10
        {"rate image", [&] { return MakeRateImage(); }},
        {"set", [&] { return MakeSet(); }},
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 8
    });
}
//@@ step 13

Result<void> Spotlight::ChooseRates()
{
    // The GPU applies the rates if it has the extension and the feature, and takes a rate image of 8 x 8 tiles.
    const char* why = "--vrs emulate";
    if (rates_ == Rates::Auto)
    {
        why = "VK_KHR_fragment_shading_rate not offered";
        if (Features().IsExtensionEnabled(VK_KHR_FRAGMENT_SHADING_RATE_EXTENSION_NAME) &&
            Features().IsEnabled(&VkPhysicalDeviceFragmentShadingRateFeaturesKHR::attachmentFragmentShadingRate))
        {
            VkPhysicalDeviceFragmentShadingRatePropertiesKHR limits{
                VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_PROPERTIES_KHR};
            VkPhysicalDeviceProperties2 properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
            properties.pNext = &limits;
            vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);
            const VkExtent2D least = limits.minFragmentShadingRateAttachmentTexelSize;
            const VkExtent2D most  = limits.maxFragmentShadingRateAttachmentTexelSize;
            deviceRates_ = least.width <= kTile && kTile <= most.width && least.height <= kTile && kTile <= most.height;
            why = "its rate image texels cannot be 8 x 8";
        }
    }
    if (deviceRates_)
        LogInfo() << LogCategory() << "rates: applied by the GPU (VK_KHR_fragment_shading_rate), tiles of " << kTile
                  << " x " << kTile << End();
    else
        LogInfo() << LogCategory() << "rates: emulated in the fragment shader (" << why << ")" << End();
    return Ok();
}
//@@ step 9

Result<void> Spotlight::MakeBeam()
{
    // The beam as a 1D image of 256 texels: texel i holds Beam at its centre, u = (i + 0.5) / 256.
    std::vector<uint8_t> texels(kBeamSize);
    for (uint32_t i = 0u; i < kBeamSize; ++i)
        texels[i] = static_cast<uint8_t>(std::lround(Beam((static_cast<float>(i) + 0.5f) / kBeamSize) * 255.f));
    Resources::ImageBuilder builder;
    builder.SetType(VK_IMAGE_TYPE_1D)
        .SetExtent(kBeamSize, 1u)
        .SetFormat(VK_FORMAT_R8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
        .SetDebugName("beam");
    const VkBufferImageCopy region = Resources::MakeBufferImageCopy(builder.Desc(), 0u, 0u, 1u);
    if (auto made = builder.Build(Device(), Allocator()).MoveInto(beam_); !made)
        return made;
    auto staging = Resources::HostBuffer(Device(), Allocator(), std::span<const uint8_t>(texels),
                                         VK_BUFFER_USAGE_TRANSFER_SRC_BIT, "beam staging");
    if (!staging)
        return staging.GetError();
    const VkImage image = beam_->Handle();
    if (auto copied = Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
            Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                       VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdCopyBufferToImage(cb, staging->Handle(), image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &region);
            Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                       VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        });
        !copied)
        return copied.GetError();
    LogInfo() << LogCategory() << "beam: a 1D image of " << kBeamSize << " texels" << End();
    return Resources::SamplerBuilder()
        .SetFilter(Resources::Filter::Linear)
        .SetMipmapMode(Resources::MipmapMode::Nearest)
        .SetAddressMode(Resources::AddressMode::ClampToEdge)
        .SetDebugName("beam")
        .Build(Device())
        .MoveInto(sampler_);
}
//@@ step 10

Result<void> Spotlight::MakeRateImage()
{
    // One texel for each 8 x 8 tile of the target, the last tile of a row or column partly outside it.
    tiles_ = {(TargetWidth() + kTile - 1u) / kTile, (TargetHeight() + kTile - 1u) / kTile};
//@@ step 10 until 13
    const VkImageUsageFlags usage = VK_IMAGE_USAGE_STORAGE_BIT;
//@@ step 13
    VkImageUsageFlags usage = VK_IMAGE_USAGE_STORAGE_BIT;
    if (deviceRates_)
        usage |= VK_IMAGE_USAGE_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR;
//@@ step 10
    LogInfo() << LogCategory() << "rate image: " << tiles_.width << " x " << tiles_.height << " tiles" << End();
    return Resources::ImageBuilder()
        .SetExtent(tiles_.width, tiles_.height)
        .SetFormat(VK_FORMAT_R8_UINT)
        .AddUsage(usage)
        .SetDebugName("rates")
        .Build(Device(), Allocator())
        .MoveInto(rateImage_);
}

Result<void> Spotlight::MakeSet()
{
    // Binding 0, the rate image: written by rates.comp, read by street.frag when it emulates. Binding 1, the beam.
    const VkShaderStageFlags both = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, both)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, both)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, rateImage_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteImage(1, beam_->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Spotlight::MakePipelines()
{
//@@ step 10 until 11
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/rates.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Lamp))
        .SetDebugName("decide")
        .Build(Device())
        .MoveInto(decide_);
//@@ step 11
    if (auto made = Pipelines::ComputePipelineBuilder()
                        .SetShader(ShaderPath("Shaders/rates.comp"))
                        .AddDescriptorSetLayout(*setLayout_)
                        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Lamp))
                        .SetDebugName("decide")
                        .Build(Device())
                        .MoveInto(decide_);
        !made)
        return made;
    Pipelines::GraphicsPipelineBuilder street;
    street.AddShader(ShaderPath("Shaders/street.vert"))
        .AddColorAttachment(TargetFormat())
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Lamp))
        .SetDebugName("street");
//@@ step 11 until 13
    street.AddShader(ShaderPath("Shaders/street.frag"));
//@@ step 13
    if (deviceRates_)
    {
        // The GPU's rates: the pipeline's own rate 1 x 1, kept, then replaced by the attachment's (the rate image).
        shadingRate_ = {VK_STRUCTURE_TYPE_PIPELINE_FRAGMENT_SHADING_RATE_STATE_CREATE_INFO_KHR};
        shadingRate_.fragmentSize   = {1u, 1u};
        shadingRate_.combinerOps[0] = VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR;
        shadingRate_.combinerOps[1] = VK_FRAGMENT_SHADING_RATE_COMBINER_OP_REPLACE_KHR;
        street.AddShader(ShaderPath("Shaders/street.frag"), Shaders::ShaderStage::Fragment, {{"DEVICE_RATES", "1"}})
            .AddFlags(VK_PIPELINE_CREATE_RENDERING_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR)
            .AddExtensionStruct(&shadingRate_);
    }
    else
        street.AddShader(ShaderPath("Shaders/street.frag"));
//@@ step 11
    return street.Build(Device()).MoveInto(street_);
//@@ step 10
}
//@@ step 8

Result<void> Spotlight::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 10
    const Lamp lamp{lampX_, lampY_, kLampHeight, kLampRadius};

    // The rates, decided: one invocation for each tile, every tile written.
    const VkImage rates = rateImage_->Handle();
    RateBarrier(cb, rates, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, VK_IMAGE_LAYOUT_UNDEFINED,
                VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_IMAGE_LAYOUT_GENERAL);
    decide_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, decide_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, decide_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Lamp), &lamp);
    vkCmdDispatch(cb, (tiles_.width + kGroup - 1u) / kGroup, (tiles_.height + kGroup - 1u) / kGroup, 1u);
//@@ step 12 until 13

    // The rate image to the street's fragment shader, which reads it.
    RateBarrier(cb, rates, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT,
                VK_IMAGE_LAYOUT_GENERAL);
//@@ step 13

    // The rate image to whoever reads it: the GPU's rasterizer, as an attachment, or the street's fragment shader.
    if (deviceRates_)
        RateBarrier(cb, rates, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR,
                    VK_ACCESS_2_FRAGMENT_SHADING_RATE_ATTACHMENT_READ_BIT_KHR,
                    VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR);
    else
        RateBarrier(cb, rates, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                    VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                    VK_ACCESS_2_SHADER_STORAGE_READ_BIT, VK_IMAGE_LAYOUT_GENERAL);
//@@ step 8 until 11

    // The night, until the street is drawn: the whole target cleared, then left where the framework reads it.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue night{{0.03f, 0.03f, 0.05f, 1.f}};
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &night, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 11

    // The street: one triangle over the target, shaded at the tiles' rates.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = frame.Target().View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_DONT_CARE;   // the triangle covers every pixel
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
//@@ step 13
    VkRenderingFragmentShadingRateAttachmentInfoKHR rateAttachment{
        VK_STRUCTURE_TYPE_RENDERING_FRAGMENT_SHADING_RATE_ATTACHMENT_INFO_KHR};
    if (deviceRates_)
    {
        rateAttachment.imageView                      = rateImage_->View();
        rateAttachment.imageLayout                    = VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR;
        rateAttachment.shadingRateAttachmentTexelSize = {kTile, kTile};
        rendering.pNext                               = &rateAttachment;
    }
//@@ step 11
    vkCmdBeginRendering(cb, &rendering);
    street_->Bind(cb);
    frame.SetViewportAndScissor(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, street_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, street_->Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Lamp), &lamp);
    vkCmdDraw(cb, 3u, 1u, 0u, 0u);
    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 8

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
