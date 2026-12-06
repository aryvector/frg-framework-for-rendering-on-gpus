// A colleague's thumbnail bake: the asset browser uploads each texture's pixels into an image, then copies the image
// back out to make its thumbnail. "The thumbnails come out right on every machine, so the barriers must be right."
#pragma once

#include <Resources/Image.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>

// Moves the image to the layout the next command wants, with a barrier whose source half waits for what the old layout
// was used for, and whose destination half holds back what the new one is used for (Lesson 26, Steps 3 and 13).
inline void ChangeLayout(VkCommandBuffer cb, VkImage image, VkImageLayout from, VkImageLayout to)
{
    FRG::Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, from, to);
}

// The pixels in, then out again: staging -> image -> readback, for one RGBA8 image of width x height.
inline void RecordBake(VkCommandBuffer cb, VkBuffer staging, VkImage image, VkBuffer readback, uint32_t width,
                       uint32_t height)
{
    VkBufferImageCopy region{};
    region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    region.imageExtent = {width, height, 1u};
    ChangeLayout(cb, image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    vkCmdCopyBufferToImage(cb, staging, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &region);
    ChangeLayout(cb, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    vkCmdCopyImageToBuffer(cb, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback, 1u, &region);
}
