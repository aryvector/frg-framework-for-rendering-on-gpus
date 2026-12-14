/**
 * @file    PlanUpload.hpp
 * @brief   Lesson 54's subject: where each mip level of an image goes in one staging buffer, for its upload. You write
 *          its tests, in MyTests.cpp; you do not change it.
 * @details PlanUpload lays out every level of every layer of an image in one buffer, level after level, each level's
 *          layers one after another, and gives the copy region of each level. The rules it keeps are the copy's:
 *            * a region's bufferOffset is a multiple of the format's texel block size
 *              (VUID-vkCmdCopyBufferToImage-dstImage-07975) and, for a depth or stencil format, of 4 (07978);
 *            * each region covers its level whole: MipExtent of the image at that level, every layer (Lesson 48's
 *              MakeBufferImageCopy), with the format's aspect (Lesson 26's AspectFromFormat);
 *            * the levels follow one another: each starts at the first offset after the one before that keeps the
 *              rules, and totalBytes ends after the last.
 *          Sizes are counted in whole blocks (Lesson 51's LevelBytes). A combined depth-stencil format is refused: each
 *          aspect is copied apart.
 */
#pragma once

#include <Resources/Image.hpp>
#include <Core/Result.hpp>

#include <vulkan/vulkan.h>

#include <vector>

namespace Subject
{

/// @brief   An upload's layout: one region per mip level, in level order, and the buffer's size.
struct UploadPlan final
{
    std::vector<VkBufferImageCopy> regions;
    VkDeviceSize                   totalBytes{0u};
};

/// @brief   The layout of the upload of the whole image @p image describes.
/// @return  The plan; InvalidArgument for a format FindFormat has not, or a combined depth-stencil format.
[[nodiscard]] FRG::Core::Result<UploadPlan> PlanUpload(const FRG::Resources::ImageDesc& image);

} // namespace Subject
