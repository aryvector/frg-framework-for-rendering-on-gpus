#include "Mandala.hpp"

#include <Commands/Command.hpp>
#include <Core/Log.hpp>
#include <Descriptors/DescriptorCommands.hpp>
#include <Framework/Steps.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Rasterizer/Multisample.hpp>
#include <Resources/ImageView.hpp>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr uint32_t kTile  = 8u;      // a rate image texel covers 8 x 8 pixels: the learner's GPU's only texel size
constexpr float    kFovea = 100.f;   // tiles whose centre is nearer the target's centre than this: 1 x 1
constexpr float    kNear  = 180.f;   // nearer than this: 2 x 1; the rest 2 x 2
constexpr uint32_t kPetal = 72u;     // vertices of one petal: 12 slices along it, two triangles each
constexpr float    kPi    = 3.14159265f;
static_assert(sizeof(Mandala::Slice) == 32u, "the shaders' block is 32 bytes");

// The ground, then the rings from the outside in: each drawn over the ones before.
const std::array<Mandala::Slice, 4> kSlices{{
    {{0.05f, 0.10f, 0.28f, 1.f}, {0.f, 0.f, 0.f, 0.f}},                // the ground
    {{0.86f, 0.30f, 0.32f, 1.f}, {12.f, 120.f, 232.f, 0.f}},           // 12 red petals, 120 to 232 pixels out
    {{0.96f, 0.72f, 0.26f, 1.f}, {12.f, 70.f, 170.f, kPi / 12.f}},     // 12 gold petals, turned half a petal
    {{0.36f, 0.78f, 0.86f, 1.f}, {8.f, 14.f, 96.f, 0.f}},              // 8 teal petals
}};

// Vulkan's code for a fragment size: log2 of the width, shifted left by 2, ORed with log2 of the height.
uint8_t RateCode(uint32_t width, uint32_t height)
{
    return static_cast<uint8_t>(std::countr_zero(width) << 2 | std::countr_zero(height));
}
} // namespace

Mandala::Mandala()
    : App("Mandala", "Three rings of petals, shaded at full rate in the middle and coarser ring by ring outwards")
{
    AddChoiceOption<Rates>("vrs", "Who applies the rates: the GPU if it can, or the fragment shader",
                           {{"auto", Rates::Auto}, {"emulate", Rates::Emulate}}, rates_, "auto");
}

Result<void> Mandala::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.GraphicsOperations()
                 .OptionalExtension(VK_KHR_FRAGMENT_SHADING_RATE_EXTENSION_NAME)
                 .Optional(&VkPhysicalDeviceFragmentShadingRateFeaturesKHR::attachmentFragmentShadingRate);
             return CreateDevice(std::move(features));
         }},
        {"rates", [&] { return ChooseRates(); }},
        {"samples", [&] { return MakeSamples(); }},
        {"rate image", [&] { return MakeRateImage(); }},
        {"slices", [&] { return MakeSlices(); }},
        {"set", [&] { return MakeSet(); }},
        {"pipeline", [&] { return MakePipeline(); }},
    });
}

Result<void> Mandala::ChooseRates()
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

Result<void> Mandala::MakeSamples()
{
    // Four samples a pixel, if the target's format can be drawn with four; resolved into the target at the end.
    const std::array<VkFormat, 1> formats{TargetFormat()};
    if (auto chosen = Rasterizer::ChooseSampleCount(Device().PhysicalHandle(), formats, VK_SAMPLE_COUNT_4_BIT)
                          .MoveInto(samples_);
        !chosen)
        return chosen;
    if (samples_ != VK_SAMPLE_COUNT_4_BIT)
        return Failed(ErrorCode::NotSupported, "this GPU cannot draw the target's format with 4 samples");
    LogInfo() << LogCategory() << "4 samples a pixel, resolved into the target" << End();
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(TargetFormat())
        .SetSamples(samples_)
        .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)
        .SetDebugName("samples")
        .Build(Device(), Allocator())
        .MoveInto(colour_);
}

Result<void> Mandala::MakeRateImage()
{
    // The rings, once, on the CPU: each tile's rate from how far its centre is from the target's centre.
    tiles_ = {(TargetWidth() + kTile - 1u) / kTile, (TargetHeight() + kTile - 1u) / kTile};
    const float cx = 0.5f * static_cast<float>(TargetWidth()), cy = 0.5f * static_cast<float>(TargetHeight());
    std::vector<uint8_t> codes(static_cast<size_t>(tiles_.width) * tiles_.height);
    std::array<uint32_t, 3> counted{};
    for (uint32_t ty = 0u; ty < tiles_.height; ++ty)
        for (uint32_t tx = 0u; tx < tiles_.width; ++tx)
        {
            const float    d    = std::hypot((static_cast<float>(tx) + 0.5f) * kTile - cx,
                                             (static_cast<float>(ty) + 0.5f) * kTile - cy);
            const uint32_t ring = d < kFovea ? 0u : d < kNear ? 1u : 2u;
            codes[static_cast<size_t>(ty) * tiles_.width + tx] =
                ring == 0u ? RateCode(1u, 1u) : ring == 1u ? RateCode(2u, 1u) : RateCode(2u, 2u);
            ++counted[ring];
        }
    LogInfo() << LogCategory() << "rate image: " << tiles_.width << " x " << tiles_.height << " tiles, " << counted[0]
              << " at 1 x 1, " << counted[1] << " at 2 x 1, " << counted[2] << " at 2 x 2" << End();

    // SAMPLED on both paths: the framework makes a view only for a usage it knows needs one (Lesson 26, Step 19).
    const VkImageUsageFlags reader = VK_IMAGE_USAGE_SAMPLED_BIT |
        (deviceRates_ ? VkImageUsageFlags{VK_IMAGE_USAGE_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR}
                      : VkImageUsageFlags{0u});
    const VkImageLayout readLayout = deviceRates_ ? VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR
                                                  : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    Resources::ImageBuilder builder;
    builder.SetExtent(tiles_.width, tiles_.height)
        .SetFormat(VK_FORMAT_R8_UINT)
        .AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT | reader)
        .SetDebugName("rates");
    const VkBufferImageCopy region = Resources::MakeBufferImageCopy(builder.Desc(), 0u, 0u, 1u);
    if (auto made = builder.Build(Device(), Allocator()).MoveInto(rateImage_); !made)
        return made;
    auto staging = Resources::HostBuffer(Device(), Allocator(), std::span<const uint8_t>(codes),
                                         VK_BUFFER_USAGE_TRANSFER_SRC_BIT, "rates staging");
    if (!staging)
        return staging.GetError();
    const VkImage image = rateImage_->Handle();
    if (auto copied = Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
            Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                       VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdCopyBufferToImage(cb, staging->Handle(), image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &region);
            Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                       readLayout);
        });
        !copied)
        return copied.GetError();
    return Resources::SamplerBuilder()
        .SetFilter(Resources::Filter::Nearest)
        .SetMipmapMode(Resources::MipmapMode::Nearest)
        .SetAddressMode(Resources::AddressMode::ClampToEdge)
        .SetDebugName("rates")
        .Build(Device())
        .MoveInto(nearest_);
}

Result<void> Mandala::MakeSlices()
{
    // Four slices in one buffer, each starting at a multiple of the device's alignment for a uniform buffer's offset.
    stride_ = Descriptors::DynamicStride(sizeof(Slice), Device().Properties().limits.minUniformBufferOffsetAlignment);
    std::vector<std::byte> bytes(stride_ * kSlices.size());
    for (size_t k = 0u; k < kSlices.size(); ++k)
        std::memcpy(bytes.data() + k * stride_, &kSlices[k], sizeof(Slice));
    LogInfo() << LogCategory() << "slices: " << kSlices.size() << " of " << sizeof(Slice) << " bytes, " << stride_
              << " apart" << End();
    return Resources::HostBuffer(Device(), Allocator(), std::span<const std::byte>(bytes),
                                 VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, "slices")
        .MoveInto(slices_);
}

Result<void> Mandala::MakeSet()
{
    // Binding 0, one slice, its offset given at each bind; binding 1, the rate image, for the emulation.
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,
                                    VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    // Every offset this app binds, checked before any is used.
    for (size_t k = 0u; k < kSlices.size(); ++k)
    {
        const std::array<uint32_t, 1> one{static_cast<uint32_t>(k * stride_)};
        for (const std::string& problem :
             Descriptors::ValidateDynamicOffsets(setLayout_->Bindings(), one, Device().Properties().limits))
            return Failed(ErrorCode::InvalidArgument, "slice " + std::to_string(k) + ": " + problem);
    }
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter writer;
    writer.WriteBuffer(0, slices_->Handle(), 0u, sizeof(Slice), VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC);
    if (!deviceRates_)
        writer.WriteImage(1, rateImage_->View(), nearest_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                          VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER);
    writer.Update(Device(), set_);
    return Ok();
}

Result<void> Mandala::MakePipeline()
{
    Pipelines::GraphicsPipelineBuilder builder;
    builder.AddShader(ShaderPath("Shaders/petal.vert"))
        .SetCullMode(Pipelines::CullMode::None)
        .AddColorAttachment(TargetFormat())
        .SetSampleCount(samples_)
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(glm::vec2))
        .SetDebugName("mandala");
    if (deviceRates_)
    {
        // The GPU's rates: the pipeline's own rate 1 x 1, kept, then replaced by the attachment's (the rate image).
        shadingRate_ = {VK_STRUCTURE_TYPE_PIPELINE_FRAGMENT_SHADING_RATE_STATE_CREATE_INFO_KHR};
        shadingRate_.fragmentSize   = {1u, 1u};
        shadingRate_.combinerOps[0] = VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR;
        shadingRate_.combinerOps[1] = VK_FRAGMENT_SHADING_RATE_COMBINER_OP_REPLACE_KHR;
        builder.AddShader(ShaderPath("Shaders/petal.frag"), Shaders::ShaderStage::Fragment, {{"DEVICE_RATES", "1"}})
            .AddFlags(VK_PIPELINE_CREATE_RENDERING_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR)
            .AddExtensionStruct(&shadingRate_);
    }
    else
        builder.AddShader(ShaderPath("Shaders/petal.frag"));
    return builder.Build(Device()).MoveInto(mandala_);
}

Result<void> Mandala::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

    // Drawn into four samples a pixel and resolved into the target when the rendering ends.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, colour_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    const VkRenderingAttachmentInfo colour =
        Rasterizer::MakeResolvingColorAttachment(colour_->View(), frame.Target().View(), VkClearColorValue{});
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    VkRenderingFragmentShadingRateAttachmentInfoKHR rateAttachment{
        VK_STRUCTURE_TYPE_RENDERING_FRAGMENT_SHADING_RATE_ATTACHMENT_INFO_KHR};
    if (deviceRates_)
    {
        rateAttachment.imageView                      = rateImage_->View();
        rateAttachment.imageLayout                    = VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR;
        rateAttachment.shadingRateAttachmentTexelSize = {kTile, kTile};
        rendering.pNext                               = &rateAttachment;
    }
    vkCmdBeginRendering(cb, &rendering);
    mandala_->Bind(cb);
    frame.SetViewportAndScissor(cb);
    const glm::vec2 centre{0.5f * static_cast<float>(TargetWidth()), 0.5f * static_cast<float>(TargetHeight())};
    vkCmdPushConstants(cb, mandala_->Layout(), VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u,
                       sizeof(centre), &centre);

    // The ground, then each ring: one set, bound with the offset of the draw's own slice.
    for (uint32_t k = 0u; k < kSlices.size(); ++k)
    {
        const std::array<uint32_t, 1> offset{static_cast<uint32_t>(k * stride_)};
        Descriptors::BindDescriptorSet(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, mandala_->Layout(), 0u, set_, offset);
        const uint32_t petals = static_cast<uint32_t>(kSlices[k].shape.x);
        if (petals == 0u)
            vkCmdDraw(cb, 3u, 1u, 0u, 0u);              // the ground: one triangle over the target
        else
            vkCmdDraw(cb, kPetal, petals, 0u, 0u);      // a ring: one instance a petal
    }

    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
