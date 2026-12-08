/**
 * @file    Compressed.hpp
 * @brief   Compressed formats: an image's size in blocks and bytes, the rules a copy of a compressed image must keep,
 *          which families of compressed formats a device has, and a BC1 block packed and decoded on the CPU.
 * @details Design discussion: lessons/51-compressed-formats.html
 *
 *          A compressed format stores a block of texels, 4 by 4 for BC and ETC2, from 4 by 4 to 12 by 12 for ASTC, in
 *          a fixed number of bytes (FormatInfo::blockExtent and ::blockBytes, given in FormatTable.hpp). Sizes and
 *          copies are counted in blocks. Every device has at least one family whole (the specification's Required
 *          Format Support): BC, ETC2 and EAC, or ASTC's LDR formats. The decoding rules of BC1 are the Khronos Data
 *          Format Specification's "S3TC Compressed Texture Image Formats", in exact arithmetic; a GPU's own decoder may
 *          round differently.
 */
#pragma once

#include <Formats/FormatTable.hpp>
#include <Formats/Formats.hpp>
#include <Resources/Image.hpp>
#include <Core/Result.hpp>

#include <vulkan/vulkan.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace FRG::Formats
{

/// @brief   The number of blocks that cover @p extent in @p format: each dimension divided by the block's, rounded up.
///          An uncompressed format's block is one texel, so its count is the extent itself.
[[nodiscard]] VkExtent3D BlockCount(const FormatInfo& format, VkExtent3D extent) noexcept;

/// @brief   The bytes of one level of one layer of @p extent in @p format, tightly packed: its blocks times
///          FormatInfo::blockBytes.
[[nodiscard]] VkDeviceSize LevelBytes(const FormatInfo& format, VkExtent3D extent) noexcept;

/**
 * @brief   The bytes of every level of every layer of the image @p desc describes, tightly packed, as a buffer that
 *          fills it with copies of MakeBufferImageCopy (Lesson 48) holds them.
 * @return  The size; InvalidArgument for a format FindFormat does not have (a YCbCr format with chroma or planes, say),
 *          or for a combined depth-stencil format, whose aspects are copied apart.
 */
[[nodiscard]] Core::Result<VkDeviceSize> ImageBytes(const Resources::ImageDesc& desc);

/**
 * @brief   Every rule a copy @p region between a buffer and the image @p image describes breaks for the image's texel
 *          block, one message each, naming its VUID (vkCmdCopyBufferToImage's; vkCmdCopyImageToBuffer's are the same
 *          numbers); empty when the region keeps them all.
 * @details In this order: imageOffset.x, .y, .z a multiple of the block's width, height, depth (07274, 07275, 07276);
 *          imageExtent's width, height, depth a multiple of the block's, unless the region reaches the edge of the mip
 *          level (00207, 00208, 00209); bufferRowLength and bufferImageHeight multiples of the block's width and height
 *          (09106, 09107); bufferOffset a multiple of FormatInfo::blockBytes (07975), which does not apply to depth or
 *          stencil formats. A format FindFormat does not have breaks no rule here: there is nothing to check it against.
 */
[[nodiscard]] std::vector<std::string> CopyRegionProblems(const Resources::ImageDesc& image, const VkBufferImageCopy& region);

/// @brief   The three families of compressed formats of the specification's Required Format Support.
enum class CompressionFamily
{
    Bc,        ///< BC1 to BC7: 16 formats
    EtcEac,    ///< ETC2 and EAC: 10 formats
    AstcLdr,   ///< ASTC's UNORM and SRGB formats, every block size: 28 formats
};

/// @brief   The formats of @p family's table in the specification's Required Format Support, in the order of the
///          format table.
[[nodiscard]] std::vector<VkFormat> FamilyFormats(CompressionFamily family);

/// @brief   Whether @p physical has every format of @p family as the specification asks of a family it supports:
///          SAMPLED_IMAGE, BLIT_SRC and SAMPLED_IMAGE_FILTER_LINEAR with optimal tiling (Lesson 50's
///          QueryFormatFeatures). Every device has at least one family.
[[nodiscard]] bool HasFamily(VkPhysicalDevice physical, CompressionFamily family);

/// @brief   The 8 bytes of a BC1 block: @p color0 and @p color1 (R5G6B5, the red in the top 5 bits) little-endian,
///          then the 2-bit code of each texel, texel (x, y) in bits 2 (4y + x) and 2 (4y + x) + 1 of a little-endian
///          32-bit word. @p codes is in that order, texel 4y + x; only its low 2 bits are used.
[[nodiscard]] std::array<std::byte, 8> PackBc1Block(uint16_t color0, uint16_t color1, const std::array<uint8_t, 16>& codes) noexcept;

/**
 * @brief   The 16 texels of a BC1 block, texel 4y + x, as numbers: R, G and B from 0 to 1, and alpha.
 * @details color0 and color1 unpacked as R5G6B5 (red c >> 11 over 31, green over 63, blue over 31). When color0 >
 *          color1: codes 0 and 1 are the two colours, 2 is (2 colour0 + colour1) / 3, 3 is (colour0 + 2 colour1) / 3.
 *          Otherwise: 2 is (colour0 + colour1) / 2 and 3 is black, with alpha 0 when @p alpha (BC1_RGBA) and 1 when
 *          not (BC1_RGB). Every other alpha is 1. In exact arithmetic, as the Khronos Data Format Specification writes
 *          it; for an SRGB format, these are the encoded numbers, which the sRGB curve then turns into light (Lesson 46).
 */
[[nodiscard]] std::array<TexelValue, 16> DecodeBc1Block(std::span<const std::byte, 8> block, bool alpha) noexcept;

} // namespace FRG::Formats