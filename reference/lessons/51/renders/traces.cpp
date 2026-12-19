// Lesson 51's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 51 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer (answer/src/Formats/Compressed.cpp), which is linked first, so the answer's
// definitions are what runs. Steps 8, 9 and 11's traces need no GPU. Step 10's runs on this machine's lavapipe
// (llvmpipe, Vulkan 1.4.318) through the framework's own Instance and Device, made with the validation layer on, as the
// tests make theirs: `physical` is the Device's PhysicalHandle().
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <Formats/Compressed.hpp>
#include <Formats/FormatSupport.hpp>
#include <Formats/FormatTable.hpp>
#include <Resources/Image.hpp>
#include <Resources/ImageView.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Resources;
using namespace FRG::Formats;

namespace
{
// stdout unbuffered: a wrong version that crashes still shows the checks it failed before it did
const int unbuffered = std::setvbuf(stdout, nullptr, _IONBF, 0);

struct Kit
{
    Instance instance;
    Device   device;
};
std::unique_ptr<Kit> MakeKit()
{
    InstanceBuilder ib;
    ib.SetApplicationName("lesson 51 traces").SetValidation(true);
    auto instance = ib.Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    auto device = builder.Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
    return std::unique_ptr<Kit>(new Kit{std::move(instance).Value(), std::move(device).Value()});
}
#define KIT()                                                                       \
    auto kit = MakeKit();                                                           \
    const VkPhysicalDevice physical = kit->device.PhysicalHandle()

bool Has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }
bool Near(double a, double b) { return std::abs(a - b) < 1e-12; }
bool Same(VkExtent3D e, uint32_t w, uint32_t h, uint32_t d) { return e.width == w && e.height == h && e.depth == d; }
bool Rgba(const TexelValue& t, double r, double g, double b, double a)
{
    return Near(t.rgba[0], r) && Near(t.rgba[1], g) && Near(t.rgba[2], b) && Near(t.rgba[3], a);
}
std::string Hex(const std::array<std::byte, 8>& b)
{
    std::string s;
    char x[4];
    for (std::byte v : b) { std::snprintf(x, sizeof x, "%02X", std::to_integer<unsigned>(v)); s += (s.empty() ? "" : " ") + std::string(x); }
    return s;
}
ImageDesc Desc(VkFormat format, uint32_t w, uint32_t h, uint32_t levels = 1u, uint32_t layers = 1u)
{
    ImageDesc d;
    d.format = format;
    d.extent = {w, h};
    d.mipLevels = levels;
    d.arrayLayers = layers;
    return d;
}
VkBufferImageCopy Region(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t rowLength = 0u, VkDeviceSize offset = 0u,
                         uint32_t level = 0u)
{
    VkBufferImageCopy r{};
    r.bufferOffset = offset;
    r.bufferRowLength = rowLength;
    r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, level, 0u, 1u};
    r.imageOffset = {x, y, 0};
    r.imageExtent = {w, h, 1u};
    return r;
}
// The rules a list of messages names, by the number before each ")": "07274 00207".
std::string Numbers(const std::vector<std::string>& p)
{
    std::string s;
    for (const std::string& m : p) { const size_t end = m.rfind(')'); s += (s.empty() ? "" : " ") + m.substr(end - 5, 5); }
    return s;
}
const FormatInfo& Info(VkFormat f) { return *FindFormat(f); }
// formats [from, to) of a list all named with this beginning and this end
bool Named(const std::vector<VkFormat>& list, size_t from, size_t to, std::string_view begin, std::string_view end)
{
    for (size_t i = from; i < to; ++i)
        if (i >= list.size() || !Info(list[i]).name.starts_with(begin) || !Info(list[i]).name.ends_with(end)) return false;
    return true;
}
uint32_t Ending(const std::vector<VkFormat>& list, std::string_view end)
{
    uint32_t n = 0u;
    for (VkFormat f : list) n += Info(f).name.ends_with(end);
    return n;
}
const VkFormatFeatureFlags2 kThree =
    VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_2_BLIT_SRC_BIT | VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
uint32_t WithThree(VkPhysicalDevice physical, const std::vector<VkFormat>& list)
{
    uint32_t n = 0u;
    for (VkFormat f : list) n += (QueryFormatFeatures(physical, f).optimal & kThree) == kThree;
    return n;
}
uint32_t WithAny(VkPhysicalDevice physical, const std::vector<VkFormat>& list)
{
    uint32_t n = 0u;
    for (VkFormat f : list) n += (QueryFormatFeatures(physical, f).optimal & kThree) != 0u;
    return n;
}
} // namespace

// =====================================================================================================================
// Step 8: sizes in blocks and bytes
TRACE(step8_sizes)
{
    const FormatInfo& bc1 = *FindFormat(VK_FORMAT_BC1_RGB_UNORM_BLOCK);   // blockExtent 4 x 4 x 1, blockBytes 8
    CHECK(Same(bc1.blockExtent, 4u, 4u, 1u) && bc1.blockBytes == 8u);
    VkExtent3D blocks = BlockCount(bc1, {10u, 10u, 1u});                  // 3 x 3 x 1: 10 texels take 3 blocks of 4
    CHECK(Same(blocks, 3u, 3u, 1u));
    WRONG("round_down", Same(blocks, 2u, 2u, 1u));
    VkDeviceSize level = LevelBytes(bc1, {10u, 10u, 1u});                 // 72: 3 x 3 x 1 blocks of 8 bytes
    CHECK(level == 72u);
    ImageDesc desc;                                                       // 2D, R8G8B8A8_UNORM, 1 level, 1 layer
    CHECK(desc.type == VK_IMAGE_TYPE_2D && desc.format == VK_FORMAT_R8G8B8A8_UNORM && desc.mipLevels == 1u && desc.arrayLayers == 1u);
    desc.format = VK_FORMAT_BC1_RGB_UNORM_BLOCK;                          // BC1 from here on
    CHECK(desc.format == VK_FORMAT_BC1_RGB_UNORM_BLOCK && Same(Info(desc.format).blockExtent, 4u, 4u, 1u));
    desc.extent = {16u, 16u};                                             // 16 x 16; its depth stays 1
    CHECK(desc.extent.width == 16u && desc.extent.height == 16u && desc.depth == 1u && Same(ExtentOf(desc), 16u, 16u, 1u));
    desc.mipLevels = 5u;                                                  // 16, 8, 4, 2 and 1 across: the whole chain
    CHECK(Same(MipExtent(ExtentOf(desc), 1u), 8u, 8u, 1u) && Same(MipExtent(ExtentOf(desc), 2u), 4u, 4u, 1u) &&
          Same(MipExtent(ExtentOf(desc), 3u), 2u, 2u, 1u) && Same(MipExtent(ExtentOf(desc), 4u), 1u, 1u, 1u) &&
          MipLevelCount(desc.extent) == 5u);
    Result<VkDeviceSize> chain = ImageBytes(desc);                        // 184: 128 + 32 + 8 + 8 + 8, Step 2
    CHECK(chain && *chain == 184u);
    CHECK(LevelBytes(bc1, {16u, 16u, 1u}) == 128u && LevelBytes(bc1, {8u, 8u, 1u}) == 32u && LevelBytes(bc1, {4u, 4u, 1u}) == 8u &&
          LevelBytes(bc1, {2u, 2u, 1u}) == 8u && LevelBytes(bc1, {1u, 1u, 1u}) == 8u);
    WRONG("round_down", chain && *chain == 168u);
    WRONG("level0_only", chain && *chain == 640u);
    desc.arrayLayers = 6u;                                                // six layers, each a whole chain
    CHECK(desc.arrayLayers == 6u && desc.mipLevels == 5u);
    Result<VkDeviceSize> six = ImageBytes(desc);                          // 1104: 6 x 184
    CHECK(six && *six == 1104u && *six == 6u * 184u);
    desc.format = VK_FORMAT_D24_UNORM_S8_UINT;
    Result<VkDeviceSize> both = ImageBytes(desc);
        // InvalidArgument: "VK_FORMAT_D24_UNORM_S8_UINT holds depth and stencil: each aspect is copied apart,
        //                   in a format of its own"
    CHECK(!both && both.GetError().Code() == ErrorCode::InvalidArgument &&
          both.GetError().Detail() == "VK_FORMAT_D24_UNORM_S8_UINT holds depth and stencil: each aspect is copied apart, in a format of its own");
}

// Step 8's further cases and By-hand answers
TRACE(byhand_step8_cases)
{
    const FormatInfo& astc = Info(VK_FORMAT_ASTC_12x10_UNORM_BLOCK);
    CHECK(Same(BlockCount(astc, {13u, 11u, 1u}), 2u, 2u, 1u));
    CHECK(Same(astc.blockExtent, 12u, 10u, 1u) && astc.blockBytes == 16u);
    CHECK(LevelBytes(astc, {13u, 11u, 1u}) == 64u);
    CHECK(LevelBytes(Info(VK_FORMAT_BC7_UNORM_BLOCK), {16u, 8u, 1u}) == 128u);
    CHECK(LevelBytes(Info(VK_FORMAT_BC1_RGB_UNORM_BLOCK), {1u, 1u, 1u}) == 8u);
    CHECK(LevelBytes(Info(VK_FORMAT_BC1_RGB_UNORM_BLOCK), {8u, 8u, 4u}) == 128u);
    CHECK(Same(BlockCount(Info(VK_FORMAT_BC1_RGB_UNORM_BLOCK), {8u, 8u, 4u}), 2u, 2u, 4u));
    CHECK(Same(Info(VK_FORMAT_R8G8B8A8_UNORM).blockExtent, 1u, 1u, 1u));
    CHECK(Same(BlockCount(Info(VK_FORMAT_R8G8B8A8_UNORM), {10u, 7u, 3u}), 10u, 7u, 3u));
    CHECK(LevelBytes(Info(VK_FORMAT_R8G8B8A8_UNORM), {10u, 7u, 3u}) == 840u);
    const VkDeviceSize big = LevelBytes(Info(VK_FORMAT_R32G32B32A32_SFLOAT), {32768u, 32768u, 1u});
    CHECK(big == 17179869184ull && big == (VkDeviceSize(1) << 34) && big > 0xFFFFFFFFull);
    WRONG("product_32", big == 0u);
    auto rgba = ImageBytes(Desc(VK_FORMAT_R8G8B8A8_UNORM, 4u, 2u, 3u));
    CHECK(rgba && *rgba == 44u && *rgba == 4u * (8u + 2u + 1u));
    ImageDesc volume = Desc(VK_FORMAT_R8_UNORM, 4u, 4u, 3u);
    volume.type = VK_IMAGE_TYPE_3D;
    volume.depth = 4u;
    auto v = ImageBytes(volume);
    CHECK(v && *v == 73u && *v == 64u + 8u + 1u);
    auto d32 = ImageBytes(Desc(VK_FORMAT_D32_SFLOAT, 16u, 16u));
    auto s8 = ImageBytes(Desc(VK_FORMAT_S8_UINT, 16u, 16u));
    CHECK(d32 && *d32 == 1024u && s8 && *s8 == 256u);
    WRONG("depth_or_stencil", !d32 && d32.GetError().Code() == ErrorCode::InvalidArgument);
    auto planar = ImageBytes(Desc(VK_FORMAT_G8_B8R8_2PLANE_420_UNORM, 16u, 16u));
    CHECK(!planar && planar.GetError().Code() == ErrorCode::InvalidArgument &&
          planar.GetError().Detail() == "the format table has no VK_FORMAT_G8_B8R8_2PLANE_420_UNORM");
    // By hand, rounding down: the 10 x 10 level is 2 x 2 blocks
    WRONG("round_down", Same(BlockCount(Info(VK_FORMAT_BC1_RGB_UNORM_BLOCK), {10u, 10u, 1u}), 2u, 2u, 1u) &&
                        LevelBytes(Info(VK_FORMAT_BC1_RGB_UNORM_BLOCK), {2u, 2u, 1u}) == 0u &&
                        LevelBytes(Info(VK_FORMAT_BC1_RGB_UNORM_BLOCK), {1u, 1u, 1u}) == 0u);
}

// =====================================================================================================================
// Step 9: the block rules of a copy
TRACE(step9_copy)
{
    ImageDesc image;                                                      // 2D, R8G8B8A8_UNORM, 1 level, 1 layer
    CHECK(image.type == VK_IMAGE_TYPE_2D && image.format == VK_FORMAT_R8G8B8A8_UNORM && image.mipLevels == 1u && image.arrayLayers == 1u);
    image.format = VK_FORMAT_BC1_RGBA_UNORM_BLOCK;                        // blocks of 4 x 4 x 1, 8 bytes each
    CHECK(Same(Info(image.format).blockExtent, 4u, 4u, 1u) && Info(image.format).blockBytes == 8u);
    image.extent = {16u, 16u};                                            // 16 x 16: 4 x 4 blocks
    CHECK(image.extent.width == 16u && image.extent.height == 16u && Same(BlockCount(Info(image.format), ExtentOf(image)), 4u, 4u, 1u));
    VkBufferImageCopy region{};                                           // every member 0
    CHECK(region.bufferOffset == 0u && region.bufferRowLength == 0u && region.bufferImageHeight == 0u && region.imageOffset.x == 0 &&
          region.imageExtent.width == 0u && region.imageSubresource.layerCount == 0u);
    region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};   // colour, level 0, from layer 0, 1 layer
    CHECK(region.imageSubresource.aspectMask == VK_IMAGE_ASPECT_COLOR_BIT && region.imageSubresource.mipLevel == 0u &&
          region.imageSubresource.baseArrayLayer == 0u && region.imageSubresource.layerCount == 1u);
    region.imageExtent = {16u, 16u, 1u};                                  // the whole level, from (0, 0, 0)
    std::vector<std::string> whole = CopyRegionProblems(image, region);  // empty: every rule kept
    CHECK(whole.empty());
    region.imageOffset = {2, 0, 0};                                       // x 2: half a block in
    CHECK(region.imageOffset.x == 2 && region.imageOffset.y == 0 && region.imageOffset.z == 0 && 2u * 2u == Info(image.format).blockExtent.width);
    region.imageExtent = {6u, 4u, 1u};                                    // 6 x 4: 2 + 6 is 8, short of the edge, 16
    CHECK(region.imageExtent.width == 6u && region.imageExtent.height == 4u && region.imageExtent.depth == 1u && 2u + 6u == 8u && 8u < image.extent.width);
    region.bufferRowLength = 6u;                                          // the buffer's rows hold 6 texels
    CHECK(region.bufferRowLength == 6u);
    region.bufferOffset = 4u;                                             // 4 bytes in: half of a block
    CHECK(region.bufferOffset == 4u && 2u * 4u == Info(image.format).blockBytes);
    std::vector<std::string> four = CopyRegionProblems(image, region);
        // four[0]: "imageOffset.x 2 is not a multiple of the block, 4 x 4 x 1 (VUID-vkCmdCopyBufferToImage-dstImage-07274)"
        // four[1]: "imageExtent.width 6 is not a multiple of the block, 4 x 4 x 1, and does not reach the level's edge, 16
        //           (VUID-vkCmdCopyBufferToImage-dstImage-00207)"
        // four[2]: "bufferRowLength 6 is not a multiple of the block's width, 4
        //           (VUID-vkCmdCopyBufferToImage-bufferRowLength-09106)"
        // four[3]: "bufferOffset 4 is not a multiple of the block's 8 bytes (VUID-vkCmdCopyBufferToImage-dstImage-07975)"
    CHECK(four.size() == 4u);
    CHECK(four.size() == 4u && four[0] == "imageOffset.x 2 is not a multiple of the block, 4 x 4 x 1 (VUID-vkCmdCopyBufferToImage-dstImage-07274)");
    CHECK(four.size() == 4u && four[1] == "imageExtent.width 6 is not a multiple of the block, 4 x 4 x 1, and does not reach the level's edge, 16 "
                                          "(VUID-vkCmdCopyBufferToImage-dstImage-00207)");
    CHECK(four.size() == 4u && four[2] == "bufferRowLength 6 is not a multiple of the block's width, 4 (VUID-vkCmdCopyBufferToImage-bufferRowLength-09106)");
    CHECK(four.size() == 4u && four[3] == "bufferOffset 4 is not a multiple of the block's 8 bytes (VUID-vkCmdCopyBufferToImage-dstImage-07975)");
    WRONG("return_early", four.size() == 1u && Numbers(four) == "07274");
}

// Step 9's contract, further cases and By-hand answers
TRACE(byhand_step9_cases)
{
    const ImageDesc bc1 = Desc(VK_FORMAT_BC1_RGBA_UNORM_BLOCK, 16u, 16u);
    CHECK(CopyRegionProblems(bc1, Region(4, 8, 4u, 8u, 8u, 16u)).empty());
    CHECK(Numbers(CopyRegionProblems(bc1, Region(0, 6, 4u, 4u))) == "07275");
    CHECK(Numbers(CopyRegionProblems(bc1, Region(0, 0, 4u, 2u))) == "00208");
    VkBufferImageCopy h = Region(0, 0, 4u, 4u);
    h.bufferImageHeight = 6u;
    const auto height6 = CopyRegionProblems(bc1, h);
    CHECK(Numbers(height6) == "09107" && height6.size() == 1u &&
          Has(height6[0], "bufferImageHeight 6 is not a multiple of the block's height, 4 (VUID-vkCmdCopyBufferToImage-buffer"));
    VkBufferImageCopy z = Region(0, 0, 4u, 4u);
    z.imageOffset.z = 1;
    CHECK(CopyRegionProblems(bc1, z).empty());
    // row 2 as one region: 4 x 2 at (0, 6), z offset 1, image height 6; three messages, in the contract's order
    VkBufferImageCopy all = Region(0, 6, 4u, 2u);
    all.imageOffset.z = 1;
    all.bufferImageHeight = 6u;
    CHECK(Numbers(CopyRegionProblems(bc1, all)) == "07275 00208 09107");
    // the other messages' words: y, z, height, depth (a 3D BC1 image: z and depth are measured against a block 1 deep)
    const auto y6 = CopyRegionProblems(bc1, Region(0, 6, 4u, 4u));
    CHECK(y6.size() == 1u && y6[0] == "imageOffset.y 6 is not a multiple of the block, 4 x 4 x 1 (VUID-vkCmdCopyBufferToImage-dstImage-07275)");
    const auto h2 = CopyRegionProblems(bc1, Region(0, 0, 4u, 2u));
    CHECK(h2.size() == 1u && h2[0] == "imageExtent.height 2 is not a multiple of the block, 4 x 4 x 1, and does not reach the level's edge, 16 "
                                      "(VUID-vkCmdCopyBufferToImage-dstImage-00208)");
    const ImageDesc ten = Desc(VK_FORMAT_BC1_RGBA_UNORM_BLOCK, 10u, 10u, 2u);
    const auto tenWhole = CopyRegionProblems(ten, Region(0, 0, 10u, 10u));
    const auto corner = CopyRegionProblems(ten, Region(8, 8, 2u, 2u));
    const auto level1 = CopyRegionProblems(ten, Region(0, 0, 5u, 5u, 0u, 0u, 1u));
    const auto six = CopyRegionProblems(ten, Region(0, 0, 6u, 6u));
    CHECK(tenWhole.empty() && corner.empty() && level1.empty());
    CHECK(Numbers(six) == "00207 00208");
    WRONG("edge_from_0", Numbers(corner) == "00207 00208");
    WRONG("level0_edge", Numbers(level1) == "00207 00208");
    const ImageDesc astc = Desc(VK_FORMAT_ASTC_8x5_UNORM_BLOCK, 16u, 10u);
    const auto oblong = CopyRegionProblems(astc, Region(8, 5, 8u, 5u, 16u, 0u));
    CHECK(oblong.empty());
    WRONG("y_by_width", Numbers(oblong) == "07275");
    const ImageDesc astcTall = Desc(VK_FORMAT_ASTC_8x5_UNORM_BLOCK, 16u, 15u);
    CHECK(CopyRegionProblems(astcTall, Region(0, 0, 8u, 5u)).empty());
    VkBufferImageCopy five = Region(0, 0, 8u, 5u, 16u);
    five.bufferImageHeight = 5u;
    CHECK(CopyRegionProblems(astcTall, five).empty());
    five.bufferImageHeight = 8u;
    CHECK(Numbers(CopyRegionProblems(astcTall, five)) == "09107");
    const ImageDesc rgba = Desc(VK_FORMAT_R8G8B8A8_UNORM, 16u, 16u);
    CHECK(CopyRegionProblems(rgba, Region(3, 5, 7u, 1u, 9u, 12u)).empty());
    CHECK(Numbers(CopyRegionProblems(rgba, Region(3, 5, 7u, 1u, 9u, 6u))) == "07975");
    ImageDesc depth = Desc(VK_FORMAT_D32_SFLOAT, 16u, 16u);
    depth.aspect = VK_IMAGE_ASPECT_DEPTH_BIT;
    const auto d32 = CopyRegionProblems(depth, Region(0, 0, 4u, 4u, 0u, 6u));
    CHECK(d32.empty() && Info(VK_FORMAT_D32_SFLOAT).blockBytes == 4u);
    WRONG("no_depth_exception", Numbers(d32) == "07975");
    CHECK(CopyRegionProblems(Desc(VK_FORMAT_G8_B8R8_2PLANE_420_UNORM, 16u, 16u), Region(0, 0, 16u, 16u)).empty());
    CHECK(FindFormat(VK_FORMAT_G8_B8R8_2PLANE_420_UNORM) == nullptr);
    // a 3D image of BC1: z and depth, each against the block's depth, 1
    ImageDesc volume = Desc(VK_FORMAT_BC1_RGBA_UNORM_BLOCK, 16u, 16u);
    volume.type = VK_IMAGE_TYPE_3D;
    volume.depth = 4u;
    VkBufferImageCopy slab = Region(0, 0, 16u, 16u);
    slab.imageOffset.z = 1;
    slab.imageExtent.depth = 2u;
    CHECK(CopyRegionProblems(volume, slab).empty());
}

// =====================================================================================================================
// Step 10: the families, and whether a device has one
TRACE(step10_families)
{
    KIT();                                                                       //~
    std::vector<VkFormat> bc = FamilyFormats(CompressionFamily::Bc);         // 16: BC1_RGB_UNORM_BLOCK first, BC7_SRGB_BLOCK last
    CHECK(bc.size() == 16u && bc.front() == VK_FORMAT_BC1_RGB_UNORM_BLOCK && bc.back() == VK_FORMAT_BC7_SRGB_BLOCK);
    std::vector<VkFormat> etc = FamilyFormats(CompressionFamily::EtcEac);    // 10: 6 ETC2, then 4 EAC
    CHECK(etc.size() == 10u && Named(etc, 0u, 6u, "VK_FORMAT_ETC2_", "") && Named(etc, 6u, 10u, "VK_FORMAT_EAC_", ""));
    std::vector<VkFormat> astc = FamilyFormats(CompressionFamily::AstcLdr);  // 28: 14 UNORM and 14 SRGB, no SFLOAT
    CHECK(astc.size() == 28u && Ending(astc, "_UNORM_BLOCK") == 14u && Ending(astc, "_SRGB_BLOCK") == 14u);
    WRONG("astc_all", astc.size() == 42u);
    bool hasBc = HasFamily(physical, CompressionFamily::Bc);         // true: all 16 have the three features
    bool hasEtc = HasFamily(physical, CompressionFamily::EtcEac);    // false: none of the 10 has any of them
    bool hasAstc = HasFamily(physical, CompressionFamily::AstcLdr);  // false
    CHECK(hasBc && !hasEtc && !hasAstc);
    CHECK(WithThree(physical, bc) == 16u && WithAny(physical, etc) == 0u && WithAny(physical, astc) == 0u);
    WRONG("any_format", hasBc && !hasEtc && !hasAstc);
    WRONG("any_feature", hasBc && !hasEtc && !hasAstc);
    WRONG("linear", hasBc && !hasEtc && !hasAstc);
}

// Step 10's names, and the By-hand GPU facts: each format has all three or none, with either tiling
TRACE(byhand_step10_cases)
{
    KIT();
    const auto etc = FamilyFormats(CompressionFamily::EtcEac);
    const auto astc = FamilyFormats(CompressionFamily::AstcLdr);
    CHECK(std::find(etc.begin(), etc.end(), VK_FORMAT_EAC_R11G11_SNORM_BLOCK) != etc.end());
    CHECK(std::find(astc.begin(), astc.end(), VK_FORMAT_ASTC_12x12_SRGB_BLOCK) != astc.end());
    for (CompressionFamily family : {CompressionFamily::Bc, CompressionFamily::EtcEac, CompressionFamily::AstcLdr})
    {
        const auto list = FamilyFormats(family);
        CHECK(std::find(list.begin(), list.end(), VK_FORMAT_ASTC_4x4_SFLOAT_BLOCK) == list.end());
    }
    uint32_t hdr = 0u;
    for (const FormatInfo& f : AllFormats()) hdr += f.compressed && f.name.starts_with("VK_FORMAT_ASTC_") && f.name.ends_with("_SFLOAT_BLOCK");
    CHECK(hdr == 14u);
    const VkFormatFeatureFlags2 three =
        VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_2_BLIT_SRC_BIT | VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
    for (CompressionFamily family : {CompressionFamily::Bc, CompressionFamily::EtcEac, CompressionFamily::AstcLdr})
        for (VkFormat f : FamilyFormats(family))
        {
            const FormatFeatures ff = QueryFormatFeatures(physical, f);
            CHECK(((ff.optimal & three) == three || (ff.optimal & three) == 0u) && (ff.linear & three) == (ff.optimal & three));
        }
}

// =====================================================================================================================
// Step 11: a BC1 block, packed and decoded
TRACE(step11_bc1)
{
    std::array<uint8_t, 16> codes{};                                  // every texel code 0
    CHECK(std::all_of(codes.begin(), codes.end(), [](uint8_t c) { return c == 0u; }));
    codes[1] = 1u;
    codes[2] = 2u;
    codes[3] = 3u;                                                    // texels 1, 2, 3: codes 1, 2, 3
    std::array<std::byte, 8> red = PackBc1Block(0xF800u, 0x001Fu, codes);   // 00 F8 1F 00 E4 00 00 00
    CHECK(Hex(red) == "00 F8 1F 00 E4 00 00 00");
    CHECK(0xE4u == 0b11100100u);
    std::array<TexelValue, 16> four = DecodeBc1Block(red, true);
        // red, 0xF800, is the larger number: four colours. four[0] 1 0 0 1 (red); four[1] 0 0 1 1 (blue);
        // four[2] 2/3 0 1/3 1; four[3] 1/3 0 2/3 1
    CHECK(Rgba(four[0], 1.0, 0.0, 0.0, 1.0) && Rgba(four[1], 0.0, 0.0, 1.0, 1.0));
    CHECK(Rgba(four[2], 2.0 / 3.0, 0.0, 1.0 / 3.0, 1.0) && Rgba(four[3], 1.0 / 3.0, 0.0, 2.0 / 3.0, 1.0));
    std::array<std::byte, 8> blue = PackBc1Block(0x001Fu, 0xF800u, codes);  // 1F 00 00 F8 E4 00 00 00
    CHECK(Hex(blue) == "1F 00 00 F8 E4 00 00 00");
    std::array<TexelValue, 16> three = DecodeBc1Block(blue, true);
        // three colours and black: three[2] 1/2 0 1/2 1; three[3] 0 0 0 0, black and transparent
    CHECK(Rgba(three[0], 0.0, 0.0, 1.0, 1.0) && Rgba(three[1], 1.0, 0.0, 0.0, 1.0));
    CHECK(Rgba(three[2], 0.5, 0.0, 0.5, 1.0) && three[3].rgba[0] == 0.0 && three[3].rgba[1] == 0.0 && three[3].rgba[2] == 0.0 &&
          three[3].rgba[3] == 0.0);
    WRONG("rounded", three[2].rgba[0] == 128.0 / 255.0 && three[2].rgba[0] != 0.5);
    std::array<TexelValue, 16> opaque = DecodeBc1Block(blue, false);   // opaque[3] 0 0 0 1: black, opaque
    CHECK(opaque[3].rgba[0] == 0.0 && opaque[3].rgba[1] == 0.0 && opaque[3].rgba[2] == 0.0 && opaque[3].rgba[3] == 1.0);
    WRONG("alpha_always", opaque[3].rgba[3] == 0.0 && opaque[3].rgba[0] == 0.0 && opaque[3].rgba[1] == 0.0 && opaque[3].rgba[2] == 0.0);
}

// Step 11's further cases and By-hand answers
TRACE(byhand_step11_cases)
{
    std::array<uint8_t, 16> c{};
    c[0] = 1u;
    c[1] = 2u;
    c[2] = 6u;
    c[4] = 3u;
    c[15] = 7u;
    const auto packed = PackBc1Block(0xF81Fu, 0x07E0u, c);
    CHECK(Hex(packed) == "1F F8 E0 07 29 03 00 C0");
    WRONG("unmasked", Hex(packed) == "1F F8 E0 07 69 03 00 C0");
    std::array<uint8_t, 16> codes{};
    for (uint32_t i = 0; i < 16u; ++i) codes[i] = uint8_t(i % 4u);
    const auto green = DecodeBc1Block(PackBc1Block(0x07E0u, 0x07E0u, codes), true);
    CHECK(Rgba(green[0], 0.0, 1.0, 0.0, 1.0) && green[3].rgba[0] == 0.0 && green[3].rgba[1] == 0.0 && green[3].rgba[2] == 0.0 &&
          green[3].rgba[3] == 0.0);
    WRONG("mode_ge", Rgba(green[3], 0.0, 1.0, 0.0, 0.0));
    const auto g21 = DecodeBc1Block(PackBc1Block(uint16_t(21u << 5), 0u, codes), false);
    CHECK(Near(g21[0].rgba[1], 21.0 / 63.0));
    std::array<uint8_t, 16> one{};
    one[6] = 1u;                                                      // texel (2, 1): 4 x 1 + 2
    const auto placed = DecodeBc1Block(PackBc1Block(0xF800u, 0x001Fu, one), false);
    for (uint32_t i = 0; i < 16u; ++i)
        CHECK(i == 6u ? Rgba(placed[i], 0.0, 0.0, 1.0, 1.0) : Rgba(placed[i], 1.0, 0.0, 0.0, 1.0));
}
