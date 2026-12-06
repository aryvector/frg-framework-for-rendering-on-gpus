#include "Pch.hpp"   // the standard library, for this module (frg/src/Resources/Pch.hpp)
#include <Resources/ImageView.hpp>

#include <Devices/Device.hpp>
#include <Core/Log.hpp>
#include <Core/VkNames.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;

namespace FRG::Resources
{
//@@ step 9
FRG_LOG_CATEGORY_FILE(Image)

VkExtent3D MipExtent(VkExtent3D extent, uint32_t level) noexcept
{
    // Halved per level, rounded down, never below 1. Shifting a 32-bit number by 32 or more is undefined: 1 then.
    auto half = [level](uint32_t v) { return level >= 32u ? 1u : std::max(1u, v >> level); };
    return VkExtent3D{half(extent.width), half(extent.height), half(extent.depth)};
}

VkExtent3D ExtentOf(const ImageDesc& image) noexcept
{
    return VkExtent3D{image.extent.width, image.extent.height, image.depth};
}
//@@ end

//@@ step 10
namespace
{
const char* ViewTypeName(VkImageViewType type)
{
    switch (type)
    {
    case VK_IMAGE_VIEW_TYPE_1D: return "1D";
    case VK_IMAGE_VIEW_TYPE_2D: return "2D";
    case VK_IMAGE_VIEW_TYPE_3D: return "3D";
    case VK_IMAGE_VIEW_TYPE_CUBE: return "CUBE";
    case VK_IMAGE_VIEW_TYPE_1D_ARRAY: return "1D_ARRAY";
    case VK_IMAGE_VIEW_TYPE_2D_ARRAY: return "2D_ARRAY";
    case VK_IMAGE_VIEW_TYPE_CUBE_ARRAY: return "CUBE_ARRAY";
    default: return "unknown";
    }
}

const char* ImageTypeName(VkImageType type)
{
    return type == VK_IMAGE_TYPE_1D ? "1D" : type == VK_IMAGE_TYPE_2D ? "2D" : type == VK_IMAGE_TYPE_3D ? "3D" : "unknown";
}

// The specification's view type compatibility table: the image types each view type can be made of.
bool Compatible(VkImageViewType view, VkImageType image)
{
    switch (view)
    {
    case VK_IMAGE_VIEW_TYPE_1D:
    case VK_IMAGE_VIEW_TYPE_1D_ARRAY: return image == VK_IMAGE_TYPE_1D;
    case VK_IMAGE_VIEW_TYPE_2D:
    case VK_IMAGE_VIEW_TYPE_2D_ARRAY: return image == VK_IMAGE_TYPE_2D || image == VK_IMAGE_TYPE_3D;
    case VK_IMAGE_VIEW_TYPE_CUBE:
    case VK_IMAGE_VIEW_TYPE_CUBE_ARRAY: return image == VK_IMAGE_TYPE_2D;
    case VK_IMAGE_VIEW_TYPE_3D: return image == VK_IMAGE_TYPE_3D;
    default: return false;
    }
}

// "first to last", for a range of levels or layers that is not empty.
std::string Range(uint32_t first, uint32_t count)
{
    return std::to_string(first) + " to " + std::to_string(first + count - 1u);
}
} // namespace

std::vector<std::string> ImageViewProblems(const ImageDesc& image, const ImageViewDesc& view, const DeviceFeatures& enabled)
{
    std::vector<std::string> problems;
    const std::string type = ViewTypeName(view.type);
    const VkImageSubresourceRange& r = view.range;

    // The type, and what the image must have been made with for it.
    if (!Compatible(view.type, image.type))
        problems.push_back("a " + type + " view cannot be made of a " + ImageTypeName(image.type) +
                           " image (VUID-VkImageViewCreateInfo-subResourceRange-01021)");
    const bool cube = view.type == VK_IMAGE_VIEW_TYPE_CUBE || view.type == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY;
    if (cube && (image.flags & VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT) == 0u)
        problems.push_back("a " + type + " view needs an image made with VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT "
                           "(VUID-VkImageViewCreateInfo-image-01003)");
    if (view.type == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY && !enabled.imageCubeArray)
        problems.push_back("a CUBE_ARRAY view needs the imageCubeArray feature: DeviceBuilder::SetImageCubeArray(true) "
                           "(VUID-VkImageViewCreateInfo-viewType-01004)");
    const bool ofSlices = image.type == VK_IMAGE_TYPE_3D && (view.type == VK_IMAGE_VIEW_TYPE_2D || view.type == VK_IMAGE_VIEW_TYPE_2D_ARRAY);
    const bool sliceable = (image.flags & VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT) != 0u;
    if (ofSlices && !sliceable)
        problems.push_back("a " + type + " view of a 3D image needs an image made with VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT "
                           "(VUID-VkImageViewCreateInfo-image-" + (view.type == VK_IMAGE_VIEW_TYPE_2D_ARRAY ? "06723)" : "06728)"));

    // The levels: the first, a count of 0, then the last, each on its own, as the validation layer checks them.
    if (r.baseMipLevel >= image.mipLevels)
        problems.push_back("the view starts at mip level " + std::to_string(r.baseMipLevel) + "; the image has " +
                           std::to_string(image.mipLevels) + " (VUID-VkImageViewCreateInfo-subresourceRange-01478)");
    if (r.levelCount == 0u)
        problems.push_back("the view sees no mip levels (VUID-VkImageSubresourceRange-levelCount-01720)");
    if (r.levelCount != VK_REMAINING_MIP_LEVELS && r.levelCount != 0u && r.baseMipLevel + r.levelCount > image.mipLevels)
        problems.push_back("the view sees mip levels " + Range(r.baseMipLevel, r.levelCount) + "; the image has " +
                           std::to_string(image.mipLevels) + " (VUID-VkImageViewCreateInfo-subresourceRange-01718)");
    if (ofSlices && r.levelCount != 1u)
        problems.push_back("a " + type + " view of a 3D image sees one mip level, not " +
                           (r.levelCount == VK_REMAINING_MIP_LEVELS ? std::string("VK_REMAINING_MIP_LEVELS") : std::to_string(r.levelCount)) +
                           " (VUID-VkImageViewCreateInfo-image-04970)");

    // The layers: for a 2D or 2D_ARRAY view of a 3D image made for it, its slices at the first level; the layers otherwise.
    const bool slices = ofSlices && sliceable;
    const uint32_t have = slices ? MipExtent(ExtentOf(image), r.baseMipLevel).depth : image.arrayLayers;
    const std::string what = slices ? "slice" : "layer";
    const std::string inImage = slices ? "the 3D image has " + std::to_string(have) + " slices at mip level " + std::to_string(r.baseMipLevel)
                                       : "the image has " + std::to_string(have);
    const bool remaining = r.layerCount == VK_REMAINING_ARRAY_LAYERS;
    const uint32_t layers = !remaining ? r.layerCount : r.baseArrayLayer < have ? have - r.baseArrayLayer : 0u;
    if (r.baseArrayLayer >= have)
        problems.push_back("the view starts at " + what + " " + std::to_string(r.baseArrayLayer) + "; " + inImage +
                           (slices ? " (VUID-VkImageViewCreateInfo-image-02724)" : " (VUID-VkImageViewCreateInfo-image-06724)"));
    if (!remaining && (r.layerCount == 0u || r.baseArrayLayer + r.layerCount > have))
        problems.push_back("the view sees " + what + "s " + (r.layerCount == 0u ? std::string("none") : Range(r.baseArrayLayer, r.layerCount)) +
                           "; " + inImage +
                           (slices ? " (VUID-VkImageViewCreateInfo-subresourceRange-02725)" : " (VUID-VkImageViewCreateInfo-subresourceRange-06725)"));

    // How many layers each type sees.
    if ((view.type == VK_IMAGE_VIEW_TYPE_1D || view.type == VK_IMAGE_VIEW_TYPE_2D || view.type == VK_IMAGE_VIEW_TYPE_3D) && layers != 1u)
        problems.push_back("a " + type + " view sees one layer, not " + std::to_string(layers) +
                           (remaining ? " (VUID-VkImageViewCreateInfo-imageViewType-04974)" : " (VUID-VkImageViewCreateInfo-imageViewType-04973)"));
    if (view.type == VK_IMAGE_VIEW_TYPE_CUBE && layers != 6u)
        problems.push_back("a CUBE view sees 6 layers, not " + std::to_string(layers) +
                           (remaining ? " (VUID-VkImageViewCreateInfo-viewType-02962)" : " (VUID-VkImageViewCreateInfo-viewType-02960)"));
    if (view.type == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY && layers % 6u != 0u)
        problems.push_back("a CUBE_ARRAY view sees a multiple of 6 layers, not " + std::to_string(layers) +
                           (remaining ? " (VUID-VkImageViewCreateInfo-viewType-02963)" : " (VUID-VkImageViewCreateInfo-viewType-02961)"));

    // Samples, and the format.
    if (image.samples != VK_SAMPLE_COUNT_1_BIT && view.type != VK_IMAGE_VIEW_TYPE_2D && view.type != VK_IMAGE_VIEW_TYPE_2D_ARRAY)
        problems.push_back("an image of " + std::to_string(static_cast<uint32_t>(image.samples)) + " samples has only 2D and 2D_ARRAY views, not " +
                           type + " (VUID-VkImageViewCreateInfo-image-04972)");
    if (view.format != VK_FORMAT_UNDEFINED && view.format != image.format && (image.flags & VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT) == 0u)
        problems.push_back("the view's format " + std::string(NameOf(view.format)) + " is not the image's " + std::string(NameOf(image.format)) +
                           ", and the image was not made with VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT (VUID-VkImageViewCreateInfo-image-12397)");
    return problems;
}
//@@ end

//@@ step 11
VkImageViewCreateInfo MakeViewCreateInfo(VkImage image, const ImageDesc& imageDesc, const ImageViewDesc& view) noexcept
{
    VkImageViewCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    info.image = image;
    info.viewType = view.type;
    info.format = view.format == VK_FORMAT_UNDEFINED ? imageDesc.format : view.format;
    info.components = view.components;
    info.subresourceRange = view.range;
    return info;
}

VkBufferImageCopy MakeBufferImageCopy(const ImageDesc& image, uint32_t mipLevel, uint32_t baseLayer, uint32_t layerCount,
                                      VkDeviceSize bufferOffset) noexcept
{
    VkBufferImageCopy copy{};
    copy.bufferOffset = bufferOffset;
    copy.bufferRowLength = 0u;     // 0: the rows follow one another, as wide as the level
    copy.bufferImageHeight = 0u;   // 0: and so do the slices and the layers
    copy.imageSubresource = {image.aspect, mipLevel, baseLayer, layerCount};
    copy.imageOffset = {0, 0, 0};
    copy.imageExtent = MipExtent(ExtentOf(image), mipLevel);   // the whole level: every slice of a 3D one
    return copy;
}
//@@ end

//@@ step 12
void ImageView::ViewDeleter::operator()(VkImageView handle) const noexcept
{
    if (handle != VK_NULL_HANDLE && owner != VK_NULL_HANDLE)
        vkDestroyImageView(owner, handle, nullptr);
}

VkImageView ImageView::Handle() const noexcept
{
    return view_.Get();
}

Result<ImageView> ImageView::Create(const Device& device, VkImage image, const ImageDesc& imageDesc, const ImageViewDesc& view)
{
    // Judged first, on every machine, with or without the validation layer: a broken view never reaches Vulkan.
    const std::vector<std::string> problems = ImageViewProblems(imageDesc, view, device.EnabledFeatures());
    if (!problems.empty())
    {
        std::string all = "the image view" + (view.debugName.empty() ? std::string() : " '" + view.debugName + "'") + " breaks " +
                          std::to_string(problems.size()) + (problems.size() == 1u ? " rule:" : " rules:");
        for (const std::string& p : problems)
            all += "\n  " + p;
        Error error(ErrorCode::InvalidArgument, all);
        LogError() << LogCategory() << error << End();
        return error;
    }
    const VkImageViewCreateInfo info = MakeViewCreateInfo(image, imageDesc, view);
    VkImageView handle = VK_NULL_HANDLE;
    if (const VkResult result = vkCreateImageView(device.Handle(), &info, nullptr, &handle); result < 0)
    {
        Error error(ErrorCode::VulkanCallFailed, "vkCreateImageView", result);
        LogError() << LogCategory() << error << End();
        return error;
    }
    ImageView out;
    out.view_ = UniqueHandle<VkImageView, ViewDeleter>(handle, ViewDeleter{device.Handle()});
    if (!view.debugName.empty())
        device.SetObjectName(VK_OBJECT_TYPE_IMAGE_VIEW, reinterpret_cast<uint64_t>(handle), view.debugName);
    return out;
}
//@@ end

//@@ step 13
void RecordBufferToImage(VkCommandBuffer commandBuffer, VkBuffer buffer, VkImage image, const ImageDesc& desc,
                         VkImageLayout finalLayout)
{
    // Asked first, so a bug records nothing at all, not half an upload.
    if (!ComputeBarrierMasks(VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, finalLayout).valid)
    {
        AssertionFailed("a layout an image can move into", "a transition to UNDEFINED or PREINITIALIZED");
        return;
    }
    // From UNDEFINED: what the image held is thrown away, which costs nothing.
    TransitionImage(commandBuffer, image, desc.aspect, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkBufferImageCopy region = MakeBufferImageCopy(desc, 0u, 0u, desc.arrayLayers);   // level 0, every layer
    vkCmdCopyBufferToImage(commandBuffer, buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &region);
    if (finalLayout != VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)
        TransitionImage(commandBuffer, image, desc.aspect, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, finalLayout);
}
//@@ end

//@@ step 14
void RecordMipChain(VkCommandBuffer commandBuffer, VkImage image, const ImageDesc& desc, VkImageLayout finalLayout)
{
    if (!ComputeBarrierMasks(VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, finalLayout).valid)
    {
        AssertionFailed("a layout an image can move into", "a transition to UNDEFINED or PREINITIALIZED");
        return;
    }
    // One level, every layer: the range each barrier covers.
    const auto level = [&](uint32_t i) { return VkImageSubresourceRange{desc.aspect, i, 1u, 0u, desc.arrayLayers}; };
    for (uint32_t i = 1u; i < desc.mipLevels; ++i)
    {
        // Level i-1 is finished: the blit reads it, then it is done.
        TransitionImage(commandBuffer, image, level(i - 1u), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        const VkExtent3D from = MipExtent(ExtentOf(desc), i - 1u);
        const VkExtent3D to = MipExtent(ExtentOf(desc), i);
        VkImageBlit blit{};
        blit.srcSubresource = {desc.aspect, i - 1u, 0u, desc.arrayLayers};
        blit.srcOffsets[1] = {static_cast<int32_t>(from.width), static_cast<int32_t>(from.height), 1};
        blit.dstSubresource = {desc.aspect, i, 0u, desc.arrayLayers};
        blit.dstOffsets[1] = {static_cast<int32_t>(to.width), static_cast<int32_t>(to.height), 1};
        vkCmdBlitImage(commandBuffer, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, image,
                       VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &blit, VK_FILTER_LINEAR);
        TransitionImage(commandBuffer, image, level(i - 1u), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, finalLayout);
    }
    // The last level was only written: it moves from TRANSFER_DST.
    if (finalLayout != VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)
        TransitionImage(commandBuffer, image, level(desc.mipLevels - 1u), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                        finalLayout);
}
//@@ end
} // namespace FRG::Resources
