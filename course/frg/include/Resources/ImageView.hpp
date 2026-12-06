/**
 * @file    ImageView.hpp
 * @brief   More views of one image: a layer, a slice, a cube, a range of mip levels; the rules a view must keep, each
 *          with its VUID; the size of a mip level; the copy of one level of some layers to or from a buffer; and an
 *          upload and a mip chain, recorded.
 * @details Design discussion: lessons/48-image-types-in-use.html
 *
 *          Image (Lesson 26) makes one view of the whole image. A renderer often needs others of the same image: one
 *          layer of an array as an attachment, one face of a cube map, one slice of a 3D image, a cube array as cubes.
 *          ImageView is such a view, made from the image's handle and the ImageDesc it was made from, because the rules
 *          a view must keep are about how the image was made. ImageViewProblems checks them before Vulkan is asked.
 */
#pragma once

#include <Resources/Image.hpp>
#include <Core/Result.hpp>
#include <Core/UniqueHandle.hpp>

#include <vulkan/vulkan.h>

#include <string>
#include <vector>

namespace FRG::Devices
{
class Device;
struct DeviceFeatures;
} // namespace FRG::Devices

namespace FRG::Resources
{


/// @brief One view of an image: its type, its format, which levels and layers it sees, and its swizzle.
struct ImageViewDesc final
{
    VkImageViewType         type{VK_IMAGE_VIEW_TYPE_2D};
    VkFormat                format{VK_FORMAT_UNDEFINED};   ///< UNDEFINED: the image's own format
    /// Which aspect, levels and layers. For a 2D or 2D_ARRAY view of a 3D image, the "layers" are its depth slices
    /// at baseMipLevel.
    VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    VkComponentMapping      components{};                  ///< identity: each channel reads itself
    std::string             debugName;                     ///< shows up in RenderDoc captures and the log
};

/// @brief   The size of mip level @p level of an image of @p extent: each of width, height and depth halved per level,
///          rounded down, and never below 1 (the specification's "Image Mip Level Sizing").
[[nodiscard]] VkExtent3D MipExtent(VkExtent3D extent, uint32_t level) noexcept;

/// @brief   The extent of the image @p image describes, as a VkExtent3D: its width, height and depth.
[[nodiscard]] VkExtent3D ExtentOf(const ImageDesc& image) noexcept;

/**
 * @brief   Each rule of the list below (@details) that @p view breaks for the image @p image describes, on a device
 *          with @p enabled features, one message each, naming its VUID; empty when the view keeps all of them.
 * @details In this order: the view type against the image type (VUID-VkImageViewCreateInfo-subResourceRange-01021);
 *          a cube needs CUBE_COMPATIBLE (01003), a cube array the imageCubeArray feature (01004); a 2D or 2D_ARRAY view
 *          of a 3D image needs 2D_ARRAY_COMPATIBLE (06723 for 2D_ARRAY, 06728 for 2D); the levels (01478; a count of 0,
 *          VkImageSubresourceRange's 01720; 01718), and a levelCount of 1 for a 2D or 2D_ARRAY view of a 3D image
 *          (04970); the layers, or a 3D image's slices at baseMipLevel (06724, 06725, 02724, 02725); how many layers
 *          each type sees (04973 for 1D, 2D and 3D, 04974 when the count is VK_REMAINING_ARRAY_LAYERS; 02960 or 02962
 *          for CUBE; 02961 or 02963 for CUBE_ARRAY); a multisampled image's views are 2D or 2D_ARRAY (04972); another
 *          format needs MUTABLE_FORMAT (12397).
 *          VK_REMAINING_MIP_LEVELS and VK_REMAINING_ARRAY_LAYERS mean what Vulkan says: the rest, from the base; the
 *          last level (01718) and the last layer (06725, 02725) are checked only for a count that is not one of them.
 *          The first level and the last are checked each on its own, as the validation layer checks them, so a first
 *          level past the end breaks two rules; the same for layers. VK_EXT_image_2d_view_of_3d's flag, which 06728,
 *          06724 and 06725 also name, is not considered: the engine does not enable the extension.
 */
[[nodiscard]] std::vector<std::string> ImageViewProblems(const ImageDesc& image, const ImageViewDesc& view,
                                                         const Devices::DeviceFeatures& enabled);

/// @brief   The VkImageViewCreateInfo for @p view of @p image, made as @p imageDesc describes: the view's format, or the
///          image's when the view's is UNDEFINED.
[[nodiscard]] VkImageViewCreateInfo MakeViewCreateInfo(VkImage image, const ImageDesc& imageDesc,
                                                       const ImageViewDesc& view) noexcept;

/**
 * @brief   The copy of mip level @p mipLevel of layers @p baseLayer to @p baseLayer + @p layerCount - 1 of the image
 *          @p image describes, whole, to or from a tightly packed buffer at @p bufferOffset.
 * @details The aspect is the image's (ImageDesc::aspect); the extent is MipExtent at that level, so a 3D image's
 *          copy covers every slice of the level, and its layer range must be 0 and 1 (a 3D image has one layer).
 *          A depth-stencil format's aspect is both, and a copy region names one
 *          (VUID-VkBufferImageCopy-aspectMask-09103): copy each aspect with a region of its own, setting
 *          imageSubresource.aspectMask yourself.
 *          bufferRowLength and bufferImageHeight are 0: the rows and the slices follow one another with no gap.
 */
[[nodiscard]] VkBufferImageCopy MakeBufferImageCopy(const ImageDesc& image, uint32_t mipLevel, uint32_t baseLayer,
                                                    uint32_t layerCount, VkDeviceSize bufferOffset = 0u) noexcept;

/**
 * @brief   Records an upload of @p buffer's texels into mip level 0 of the 2D @p image, every array layer: the whole
 *          image from UNDEFINED (what it held is not kept) to TRANSFER_DST_OPTIMAL, the copy (MakeBufferImageCopy of
 *          @p desc: level 0, all its layers, from offset 0), then the whole image to
 *          @p finalLayout.
 * @details Only recorded: the caller submits, and keeps @p buffer alive until the GPU is done with it. For a mip chain,
 *          pass TRANSFER_DST_OPTIMAL and record RecordMipChain next.
 * @par What must hold
 * @p desc describes @p image (extent, format, aspect, levels, layers), whose usage includes TRANSFER_DST. The image
 * has one aspect (a colour image: a copy names a single aspect), and no earlier work still uses it: the first barrier
 * waits on nothing (from UNDEFINED, stage NONE). With
 * @p finalLayout TRANSFER_DST_OPTIMAL, no second barrier is recorded. A @p finalLayout of UNDEFINED or PREINITIALIZED is
 * a bug: AssertionFailed, and nothing at all is recorded.
 */
void RecordBufferToImage(VkCommandBuffer commandBuffer, VkBuffer buffer, VkImage image, const ImageDesc& desc,
                         VkImageLayout finalLayout);

/**
 * @brief   Records the rest of a 2D image's mip chain from level 0: each level blitted with a linear filter from the
 *          level above, half its size (never less than 1), every array layer at once; every level ends in
 *          @p finalLayout.
 * @details It starts from every level in TRANSFER_DST_OPTIMAL and level 0 holding the picture: what
 *          RecordBufferToImage(..., TRANSFER_DST_OPTIMAL) leaves. For each level i from 1: level i-1 to
 *          TRANSFER_SRC_OPTIMAL, the blit into level i, level i-1 to @p finalLayout; last, the last level to
 *          @p finalLayout (none when @p finalLayout is TRANSFER_DST_OPTIMAL). Each barrier covers one level (the range form of TransitionImage). Only recorded.
 * @par What must hold
 * The caller checks first that the format, in optimal tiling, has BLIT_SRC, BLIT_DST and SAMPLED_IMAGE_FILTER_LINEAR
 * (QueryFormatFeatures, Formats/FormatSupport.hpp): Vulkan allows the linear blit only then. The image's usage includes
 * TRANSFER_SRC and TRANSFER_DST. With one level, only the move to @p finalLayout is recorded (none when
 * @p finalLayout is TRANSFER_DST_OPTIMAL). A @p finalLayout of
 * UNDEFINED or PREINITIALIZED is a bug: AssertionFailed, and nothing is recorded.
 */
void RecordMipChain(VkCommandBuffer commandBuffer, VkImage image, const ImageDesc& desc, VkImageLayout finalLayout);

/**
 * @brief Owns one more view of an image that somebody else owns. The image must outlive it.
 */
class ImageView final
{
public:
    /**
     * @brief   A view of @p image (made as @p imageDesc describes) as @p view describes.
     * @par What must hold
     * ImageViewProblems is judged first, against the device's EnabledFeatures(): any problem is one InvalidArgument
     * error listing them all, and Vulkan is not called. Otherwise the view is made from MakeViewCreateInfo with
     * vkCreateImageView: a negative result is a VulkanCallFailed error. The view is named when it has a debug name.
     * @par What to log
     * A refusal, or a failed call, once, as an error.
     */
    [[nodiscard]] static Core::Result<ImageView> Create(const Devices::Device& device, VkImage image, const ImageDesc& imageDesc,
                                                  const ImageViewDesc& view);

    ~ImageView() = default;
    ImageView(const ImageView&)            = delete;
    ImageView& operator=(const ImageView&) = delete;
    ImageView(ImageView&&) noexcept        = default;
    ImageView& operator=(ImageView&&) noexcept = default;

    [[nodiscard]] VkImageView Handle() const noexcept;

private:
    ImageView() = default;

    struct ViewDeleter final
    {
        VkDevice owner{VK_NULL_HANDLE};
        void operator()(VkImageView handle) const noexcept;
    };

    Core::UniqueHandle<VkImageView, ViewDeleter> view_;
};

} // namespace FRG::Resources