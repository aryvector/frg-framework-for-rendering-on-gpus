#include "Pch.hpp"   // the standard library, for this module (frg/src/Formats/Pch.hpp)
#include <Formats/Compressed.hpp>

#include <Formats/FormatSupport.hpp>
#include <Resources/ImageView.hpp>
#include <Core/VkNames.hpp>

using namespace FRG::Core;
using namespace FRG::Resources;

namespace FRG::Formats
{
//@@ step 8
VkExtent3D BlockCount(const FormatInfo& format, VkExtent3D extent) noexcept
{
    auto blocks = [](uint32_t texels, uint32_t block) { return (texels + block - 1u) / block; };   // rounded up
    return VkExtent3D{blocks(extent.width, format.blockExtent.width), blocks(extent.height, format.blockExtent.height),
                      blocks(extent.depth, format.blockExtent.depth)};
}

VkDeviceSize LevelBytes(const FormatInfo& format, VkExtent3D extent) noexcept
{
    const VkExtent3D b = BlockCount(format, extent);
    return VkDeviceSize{b.width} * b.height * b.depth * format.blockBytes;
}

Result<VkDeviceSize> ImageBytes(const ImageDesc& desc)
{
    const FormatInfo* f = FindFormat(desc.format);
    if (f == nullptr)
        return Error(ErrorCode::InvalidArgument, "the format table has no " + std::string(NameOf(desc.format)));
    bool depth = false, stencil = false;
    for (uint32_t i = 0; i < f->componentCount; ++i)
    {
        depth = depth || f->components[i].name == 'D';
        stencil = stencil || f->components[i].name == 'S';
    }
    if (depth && stencil)
        return Error(ErrorCode::InvalidArgument, std::string(f->name) + " holds depth and stencil: each aspect is copied apart, in a format of its own");
    VkDeviceSize total = 0u;
    for (uint32_t level = 0; level < desc.mipLevels; ++level)
        total += LevelBytes(*f, MipExtent(ExtentOf(desc), level)) * desc.arrayLayers;
    return total;
}
//@@ end

//@@ step 9
std::vector<std::string> CopyRegionProblems(const ImageDesc& image, const VkBufferImageCopy& region)
{
    std::vector<std::string> problems;
    const FormatInfo* f = FindFormat(image.format);
    if (f == nullptr)
        return problems;
    const VkExtent3D block = f->blockExtent;
    const VkExtent3D level = MipExtent(ExtentOf(image), region.imageSubresource.mipLevel);
    const std::string blockText = std::to_string(block.width) + " x " + std::to_string(block.height) + " x " + std::to_string(block.depth);
    auto offset = [&](const char* axis, int32_t value, uint32_t size, const char* vuid) {
        if (static_cast<uint32_t>(value) % size != 0u)
            problems.push_back(std::string("imageOffset.") + axis + " " + std::to_string(value) + " is not a multiple of the block, " + blockText +
                               " (VUID-vkCmdCopyBufferToImage-dstImage-" + vuid + ")");
    };
    offset("x", region.imageOffset.x, block.width, "07274");
    offset("y", region.imageOffset.y, block.height, "07275");
    offset("z", region.imageOffset.z, block.depth, "07276");
    auto extent = [&](const char* axis, int32_t start, uint32_t value, uint32_t size, uint32_t edge, const char* vuid) {
        if (static_cast<uint32_t>(start) + value != edge && value % size != 0u)
            problems.push_back(std::string("imageExtent.") + axis + " " + std::to_string(value) + " is not a multiple of the block, " + blockText +
                               ", and does not reach the level's edge, " + std::to_string(edge) + " (VUID-vkCmdCopyBufferToImage-dstImage-" + vuid + ")");
    };
    extent("width", region.imageOffset.x, region.imageExtent.width, block.width, level.width, "00207");
    extent("height", region.imageOffset.y, region.imageExtent.height, block.height, level.height, "00208");
    extent("depth", region.imageOffset.z, region.imageExtent.depth, block.depth, level.depth, "00209");
    if (region.bufferRowLength % block.width != 0u)
        problems.push_back("bufferRowLength " + std::to_string(region.bufferRowLength) + " is not a multiple of the block's width, " +
                           std::to_string(block.width) + " (VUID-vkCmdCopyBufferToImage-bufferRowLength-09106)");
    if (region.bufferImageHeight % block.height != 0u)
        problems.push_back("bufferImageHeight " + std::to_string(region.bufferImageHeight) + " is not a multiple of the block's height, " +
                           std::to_string(block.height) + " (VUID-vkCmdCopyBufferToImage-bufferImageHeight-09107)");
    bool depthOrStencil = false;
    for (uint32_t i = 0; i < f->componentCount; ++i)
        depthOrStencil = depthOrStencil || f->components[i].name == 'D' || f->components[i].name == 'S';
    if (!depthOrStencil && region.bufferOffset % f->blockBytes != 0u)
        problems.push_back("bufferOffset " + std::to_string(region.bufferOffset) + " is not a multiple of the block's " +
                           std::to_string(f->blockBytes) + " bytes (VUID-vkCmdCopyBufferToImage-dstImage-07975)");
    return problems;
}
//@@ end

//@@ step 10
namespace
{
bool InFamily(std::string_view name, CompressionFamily family)
{
    switch (family)
    {
    case CompressionFamily::Bc: return name.starts_with("VK_FORMAT_BC");
    case CompressionFamily::EtcEac: return name.starts_with("VK_FORMAT_ETC2_") || name.starts_with("VK_FORMAT_EAC_");
    case CompressionFamily::AstcLdr:                                  // the HDR ones, _SFLOAT_BLOCK, are not in the table
        return name.starts_with("VK_FORMAT_ASTC_") && (name.ends_with("_UNORM_BLOCK") || name.ends_with("_SRGB_BLOCK"));
    }
    return false;
}
} // namespace

std::vector<VkFormat> FamilyFormats(CompressionFamily family)
{
    std::vector<VkFormat> formats;
    for (const FormatInfo& f : AllFormats())
        if (f.compressed && InFamily(f.name, family))
            formats.push_back(f.format);
    return formats;
}

bool HasFamily(VkPhysicalDevice physical, CompressionFamily family)
{
    const VkFormatFeatureFlags2 need =
        VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_2_BLIT_SRC_BIT | VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
    for (VkFormat format : FamilyFormats(family))
        if ((QueryFormatFeatures(physical, format).optimal & need) != need)
            return false;                        // the rule is all of the family, or the family is not there
    return true;
}
//@@ end

//@@ step 11
std::array<std::byte, 8> PackBc1Block(uint16_t color0, uint16_t color1, const std::array<uint8_t, 16>& codes) noexcept
{
    uint32_t bits = 0u;
    for (uint32_t i = 0; i < 16u; ++i)
        bits |= static_cast<uint32_t>(codes[i] & 3u) << (2u * i);   // texel 4y + x in bits 2i and 2i + 1
    return {std::byte(color0 & 0xFFu), std::byte(color0 >> 8), std::byte(color1 & 0xFFu), std::byte(color1 >> 8),
            std::byte(bits & 0xFFu), std::byte((bits >> 8) & 0xFFu), std::byte((bits >> 16) & 0xFFu), std::byte(bits >> 24)};
}

std::array<TexelValue, 16> DecodeBc1Block(std::span<const std::byte, 8> block, bool alpha) noexcept
{
    auto byte = [&](size_t i) { return static_cast<uint32_t>(std::to_integer<uint8_t>(block[i])); };
    const uint32_t c0 = byte(0) | byte(1) << 8, c1 = byte(2) | byte(3) << 8;
    const uint32_t bits = byte(4) | byte(5) << 8 | byte(6) << 16 | byte(7) << 24;
    auto unpack = [](uint32_t c) {                // R5G6B5: red in the top 5 bits
        return std::array<double, 3>{static_cast<double>(c >> 11) / 31.0, static_cast<double>((c >> 5) & 63u) / 63.0,
                                     static_cast<double>(c & 31u) / 31.0};
    };
    const std::array<double, 3> rgb0 = unpack(c0), rgb1 = unpack(c1);
    std::array<TexelValue, 16> texels{};
    for (uint32_t i = 0; i < 16u; ++i)
    {
        const uint32_t code = (bits >> (2u * i)) & 3u;
        TexelValue& t = texels[i];
        for (int k = 0; k < 3; ++k)
        {
            const double a = rgb0[k], b = rgb1[k];
            t.rgba[k] = code == 0u ? a : code == 1u ? b
                      : c0 > c1   ? (code == 2u ? (2.0 * a + b) / 3.0 : (a + 2.0 * b) / 3.0)
                                  : (code == 2u ? (a + b) / 2.0 : 0.0);   // 3 with color0 <= color1: black
        }
        t.rgba[3] = (alpha && c0 <= c1 && code == 3u) ? 0.0 : 1.0;    // BC1_RGBA: that black is transparent
    }
    return texels;
}
//@@ end
} // namespace FRG::Formats
