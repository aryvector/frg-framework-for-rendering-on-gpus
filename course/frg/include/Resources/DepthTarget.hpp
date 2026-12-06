/**
 * @file    DepthTarget.hpp
 * @brief   A depth image ready to draw into, in one call: the device's depth format, a view of the depth aspect only,
 *          and the image already moved into its depth-attachment layout.
 * @details Design discussion: lessons/26-images-and-layouts.html
 *
 *          An app that tests depth needs the same four things: a depth format (FindSupportedDepthFormat, Lesson 10),
 *          an ImageBuilder with DEPTH_STENCIL_ATTACHMENT usage, SetAspect(DEPTH) for a format that also has stencil,
 *          and a first move out of UNDEFINED. MakeDepthTarget does them, from the functions those lessons have you write.
 *          Given: nothing here is yours to write.
 *
 *          The layout it is left in, DepthTargetLayout(format):
 *          - a depth-only format (D16_UNORM, D32_SFLOAT): DEPTH_ATTACHMENT_OPTIMAL;
 *          - a format with stencil too (D24_UNORM_S8_UINT, D32_SFLOAT_S8_UINT): DEPTH_STENCIL_ATTACHMENT_OPTIMAL. The
 *            engine's devices do not enable separateDepthStencilLayouts unless an app asks for it, and without it a
 *            barrier on such an image must name both aspects (VUID-VkImageMemoryBarrier2-image-03320): both then
 *            share one layout.
 *          The view sees the depth aspect only, so it can be sampled as well as drawn into (a shadow map): a sampled
 *          view must have one aspect (VUID-VkDescriptorImageInfo-imageView-01976).
 *
 *          A frame that clears the depth image may still move it from UNDEFINED each time; the first move here only
 *          means a frame may also start from DepthTarget::layout.
 *
 *          The usage is DEPTH_STENCIL_ATTACHMENT and what the caller adds, nothing more, as every builder in the engine
 *          makes only the usage asked for. To capture the image (Frame::Capture), add VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
 *          to sample it, VK_IMAGE_USAGE_SAMPLED_BIT. A capture of a depth target made without TRANSFER_SRC is refused,
 *          naming the flag to add.
 */
#pragma once

#include <Commands/Command.hpp>
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Core/VkNames.hpp>
#include <Devices/Device.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Image.hpp>

#include <vulkan/vulkan.h>

#include <string>
#include <utility>

namespace FRG::Resources
{

/// What MakeDepthTarget makes: the image with its view, and the layout the image is in.
struct DepthTarget final
{
    Image         image;                                        ///< Handle(), View() (the depth aspect only), Format(), Extent()
    VkImageLayout layout{VK_IMAGE_LAYOUT_UNDEFINED};            ///< DepthTargetLayout(image.Format())
};

/// @brief   The layout MakeDepthTarget leaves a depth image of @p format in: DEPTH_STENCIL_ATTACHMENT_OPTIMAL when the
///          format has stencil too, DEPTH_ATTACHMENT_OPTIMAL when it has depth only. Given.
[[nodiscard]] inline VkImageLayout DepthTargetLayout(VkFormat format) noexcept
{
    return (AspectFromFormat(format) & VK_IMAGE_ASPECT_STENCIL_BIT) != 0u ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL
                                                                          : VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
}

/**
 * @brief   A depth image of @p format, @p extent and @p samples, with DEPTH_STENCIL_ATTACHMENT usage and @p extraUsage
 *          (SAMPLED for a shadow map, TRANSFER_SRC to capture it with Frame::Capture), its view of the depth aspect,
 *          and the image moved from UNDEFINED to DepthTargetLayout(@p format) in one ImmediateSubmit on @p pool. Given.
 * @par What must hold
 * @p format has a depth aspect (AspectFromFormat); otherwise InvalidArgument, logged, and nothing is made. A failure of
 * ImageBuilder::Build or of ImmediateSubmit comes back as it is (each logged where it was found); after a failed
 * submit, the image is destroyed with the result. @p samples and @p extraUsage are the caller's to choose: a device
 * that cannot draw depth with that many samples, or make such an image, fails at Build.
 */
[[nodiscard]] inline Core::Result<DepthTarget> MakeDepthTarget(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator,
                                                               Commands::CommandPool& pool, VkFormat format, VkExtent2D extent,
                                                               VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT,
                                                               VkImageUsageFlags extraUsage = 0u)
{
    if ((AspectFromFormat(format) & VK_IMAGE_ASPECT_DEPTH_BIT) == 0u)
    {
        Core::Error e{Core::ErrorCode::InvalidArgument,
                      "MakeDepthTarget: " + std::string(Core::NameOf(format)) + " has no depth aspect"};
        Core::LogError() << Core::LogCategoryName{"Image"} << e << Core::End();
        return e;
    }
    auto made = ImageBuilder()
                    .SetExtent(extent.width, extent.height)
                    .SetFormat(format)
                    .SetAspect(VK_IMAGE_ASPECT_DEPTH_BIT)               // after SetFormat, which gives a combined format both
                    .SetSamples(samples)
                    .AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | extraUsage)
                    .SetDebugName("depth target")
                    .Build(device, allocator);
    if (!made)
        return made.GetError();
    DepthTarget target{std::move(made).Value(), DepthTargetLayout(format)};
    auto moved = Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        TransitionImage(cb, target.image.Handle(), AspectFromFormat(format), VK_IMAGE_LAYOUT_UNDEFINED, target.layout);
    });
    if (!moved)
        return moved.GetError();
    return target;
}

/// @brief   MakeDepthTarget with the device's own depth format, Device::FindSupportedDepthFormat's choice; its failure
///          (no candidate supported, logged where found) comes back as it is. Given.
[[nodiscard]] inline Core::Result<DepthTarget> MakeDepthTarget(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator,
                                                               Commands::CommandPool& pool, VkExtent2D extent,
                                                               VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT,
                                                               VkImageUsageFlags extraUsage = 0u)
{
    auto format = device.FindSupportedDepthFormat();
    if (!format)
        return format.GetError();
    return MakeDepthTarget(device, allocator, pool, *format, extent, samples, extraUsage);
}

} // namespace FRG::Resources
