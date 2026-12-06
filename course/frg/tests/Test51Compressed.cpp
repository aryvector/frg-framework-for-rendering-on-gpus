/**
 * @file    Test51Compressed.cpp
 * @brief   Lesson 51. Compressed formats: sizes in blocks and bytes, the block rules of a copy, the families a device
 *          has, and BC1 blocks packed and decoded, checked against the GPU's own decoder and the validation layer.
 */
#include "GpuKit.hpp"
#include "RawCompute.hpp"
#include "Test51Spirv.hpp"
#include "TestSupport.hpp"
#include <Formats/Compressed.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Formats/FormatSupport.hpp>
#include <Resources/ImageView.hpp>
#include <Core/Log.hpp>
#include <Resources/Sampler.hpp>
#include <Core/VkNames.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <random>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Formats;
using namespace FRG::Descriptors;

TEST_SUITE("L51")
{

namespace
{
ImageDesc Desc(VkFormat format, uint32_t w, uint32_t h, uint32_t levels = 1u, uint32_t layers = 1u)
{
    ImageDesc d;
    d.format = format;
    d.extent = {w, h};
    d.mipLevels = levels;
    d.arrayLayers = layers;
    d.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    return d;
}
VkBufferImageCopy Region(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t rowLength = 0u, VkDeviceSize offset = 0u, uint32_t level = 0u)
{
    VkBufferImageCopy r{};
    r.bufferOffset = offset;
    r.bufferRowLength = rowLength;
    r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, level, 0u, 1u};
    r.imageOffset = {x, y, 0};
    r.imageExtent = {w, h, 1u};
    return r;
}
std::string All(const std::vector<std::string>& p)
{
    std::string s;
    for (const std::string& x : p) s += "\n  " + x;
    return s.empty() ? " (none)" : s;
}
bool OnlyVuid(const std::vector<std::string>& p, const std::string& vuid) { return p.size() == 1u && p[0].find(vuid + ")") != std::string::npos; }
const FormatInfo& Info(VkFormat f) { return *FindFormat(f); }
} // namespace

FRG_TEST("BlockCount and LevelBytes count whole blocks, rounded up",
         "A compressed image is stored a block at a time: a level of 10 x 10 in BC1 is 3 x 3 blocks, and its bytes are "
         "the blocks' bytes. Counted in texels, every size of a compressed image is wrong.",
         "BlockCount: each of width, height and depth divided by the block's, rounded up; an uncompressed format's block "
         "is 1 x 1 x 1. LevelBytes: the blocks multiplied together, times FormatInfo::blockBytes.")
{
    const VkExtent3D bc1 = BlockCount(Info(VK_FORMAT_BC1_RGB_UNORM_BLOCK), {10u, 10u, 1u});
    CHECK((bc1.width == 3u && bc1.height == 3u && bc1.depth == 1u));
    CHECK(LevelBytes(Info(VK_FORMAT_BC1_RGB_UNORM_BLOCK), {10u, 10u, 1u}) == 72u);
    CHECK(LevelBytes(Info(VK_FORMAT_BC1_RGB_UNORM_BLOCK), {1u, 1u, 1u}) == 8u);
    CHECK(LevelBytes(Info(VK_FORMAT_BC7_UNORM_BLOCK), {16u, 8u, 1u}) == 128u);
    const VkExtent3D astc = BlockCount(Info(VK_FORMAT_ASTC_12x10_UNORM_BLOCK), {13u, 11u, 1u});
    CHECK((astc.width == 2u && astc.height == 2u && astc.depth == 1u));
    CHECK(LevelBytes(Info(VK_FORMAT_ASTC_12x10_UNORM_BLOCK), {13u, 11u, 1u}) == 64u);
    const VkExtent3D rgba = BlockCount(Info(VK_FORMAT_R8G8B8A8_UNORM), {10u, 7u, 3u});
    CHECK((rgba.width == 10u && rgba.height == 7u && rgba.depth == 3u));
    CHECK(LevelBytes(Info(VK_FORMAT_R8G8B8A8_UNORM), {10u, 7u, 3u}) == 840u);
    CHECK(LevelBytes(Info(VK_FORMAT_BC1_RGB_UNORM_BLOCK), {8u, 8u, 4u}) == 128u);
    // 16 GiB: more than 32 bits can count, so the product is a VkDeviceSize from the start.
    CHECK(LevelBytes(Info(VK_FORMAT_R32G32B32A32_SFLOAT), {32768u, 32768u, 1u}) == 17179869184ull);
}

FRG_TEST("ImageBytes adds every level of every layer",
         "The buffer that fills a whole image must hold every level, and a compressed level never holds less than one "
         "block: a BC1 chain of 16 x 16 is 128 + 32 + 8 + 8 + 8 bytes, not 128 + 32 + 8 + 2 + 0.5.",
         "For each level, LevelBytes of MipExtent(ExtentOf(desc), level) (Lesson 48), times arrayLayers. "
         "InvalidArgument for a format the table has not, and for a combined depth-stencil one; depth alone or stencil "
         "alone is one aspect, counted like any other format.")
{
    auto bc1 = ImageBytes(Desc(VK_FORMAT_BC1_RGB_UNORM_BLOCK, 16u, 16u, 5u));
    REQUIRE(bc1);
    CHECK_MESSAGE(*bc1 == 184u, "BC1, 16 x 16, 5 levels: " << *bc1 << " bytes, not 184");
    auto cube = ImageBytes(Desc(VK_FORMAT_BC1_RGB_UNORM_BLOCK, 16u, 16u, 5u, 6u));
    REQUIRE(cube);
    CHECK(*cube == 6u * 184u);
    auto rgba = ImageBytes(Desc(VK_FORMAT_R8G8B8A8_UNORM, 4u, 2u, 3u));
    REQUIRE(rgba);
    CHECK_MESSAGE(*rgba == 4u * (8u + 2u + 1u), "RGBA8, 4 x 2, 3 levels: " << *rgba);
    ImageDesc volume = Desc(VK_FORMAT_R8_UNORM, 4u, 4u, 3u);
    volume.type = VK_IMAGE_TYPE_3D;
    volume.depth = 4u;
    auto v = ImageBytes(volume);
    REQUIRE(v);
    CHECK_MESSAGE(*v == 64u + 8u + 1u, "a 3D image of 4 x 4 x 4, 3 levels: " << *v);
    auto planar = ImageBytes(Desc(VK_FORMAT_G8_B8R8_2PLANE_420_UNORM, 16u, 16u));
    CHECK(!planar);
    if (!planar) CHECK(planar.GetError().Code() == ErrorCode::InvalidArgument);
    auto ds = ImageBytes(Desc(VK_FORMAT_D24_UNORM_S8_UINT, 16u, 16u));
    CHECK(!ds);
    if (!ds) CHECK(ds.GetError().Code() == ErrorCode::InvalidArgument);
    // Depth alone, or stencil alone, is one aspect in one format: it has a size like any other.
    auto d32 = ImageBytes(Desc(VK_FORMAT_D32_SFLOAT, 16u, 16u));
    REQUIRE_MESSAGE(d32, "D32_SFLOAT is depth only, one aspect: it has a size");
    CHECK_MESSAGE(*d32 == 1024u, "D32_SFLOAT, 16 x 16: " << *d32 << " bytes, not 1024");
    auto s8 = ImageBytes(Desc(VK_FORMAT_S8_UINT, 16u, 16u));
    REQUIRE_MESSAGE(s8, "S8_UINT is stencil only, one aspect: it has a size");
    CHECK_MESSAGE(*s8 == 256u, "S8_UINT, 16 x 16: " << *s8 << " bytes, not 256");
}

FRG_TEST("CopyRegionProblems keeps a copy to whole blocks",
         "A copy into a compressed image moves whole blocks: an offset inside a block, or a size that cuts one, names "
         "bytes that are not there. The validation layer catches it; without it, the copy is outside the specification "
         "and what it copies is undefined.",
         "Offsets multiples of the block (07274, 07275, 07276); extents too, unless the region reaches the edge of the "
         "level (00207, 00208, 00209); bufferRowLength and bufferImageHeight multiples of the block (09106, 09107); "
         "bufferOffset a multiple of blockBytes (07975), but not for depth or stencil. In that order.")
{
    const ImageDesc bc1 = Desc(VK_FORMAT_BC1_RGBA_UNORM_BLOCK, 16u, 16u, 2u);
    CHECK_MESSAGE(CopyRegionProblems(bc1, Region(0, 0, 16u, 16u)).empty(), All(CopyRegionProblems(bc1, Region(0, 0, 16u, 16u))));
    CHECK_MESSAGE(CopyRegionProblems(bc1, Region(4, 8, 4u, 8u, 8u, 16u)).empty(), All(CopyRegionProblems(bc1, Region(4, 8, 4u, 8u, 8u, 16u))));
    struct Case { const char* what; VkBufferImageCopy region; const char* vuid; };
    VkBufferImageCopy z = Region(0, 0, 4u, 4u);
    z.imageOffset.z = 1;
    VkBufferImageCopy h = Region(0, 0, 4u, 4u);
    h.bufferImageHeight = 6u;
    const Case cases[] = {
        {"x 2", Region(2, 0, 4u, 4u), "07274"},
        {"y 6", Region(0, 6, 4u, 4u), "07275"},
        {"width 6", Region(0, 0, 6u, 4u), "00207"},
        {"height 2", Region(0, 0, 4u, 2u), "00208"},
        {"bufferRowLength 6", Region(0, 0, 4u, 4u, 6u), "09106"},
        {"bufferImageHeight 6", h, "09107"},
        {"bufferOffset 4", Region(0, 0, 4u, 4u, 0u, 4u), "07975"},
    };
    for (const Case& c : cases)
    {
        const auto p = CopyRegionProblems(bc1, c.region);
        CHECK_MESSAGE(OnlyVuid(p, c.vuid), c.what << ":" << All(p));
    }
    // A block that is not square: ASTC 8 x 5. Each offset and size is measured against its own side of the block.
    const ImageDesc astc = Desc(VK_FORMAT_ASTC_8x5_UNORM_BLOCK, 16u, 10u);
    const auto oblong = CopyRegionProblems(astc, Region(8, 5, 8u, 5u, 16u, 0u));
    CHECK_MESSAGE(oblong.empty(), "ASTC 8 x 5, offset (8, 5), 8 x 5:" << All(oblong));
    // Away from the level's edge, the height and the buffer's image height are measured against the block's height, 5.
    const ImageDesc astcTall = Desc(VK_FORMAT_ASTC_8x5_UNORM_BLOCK, 16u, 15u);
    const auto inside = CopyRegionProblems(astcTall, Region(0, 0, 8u, 5u));
    CHECK_MESSAGE(inside.empty(), "ASTC 8 x 5 on 16 x 15, 8 x 5 at (0, 0), not to the edge:" << All(inside));
    VkBufferImageCopy five = Region(0, 0, 8u, 5u, 16u);
    five.bufferImageHeight = 5u;
    const auto fiveHigh = CopyRegionProblems(astcTall, five);
    CHECK_MESSAGE(fiveHigh.empty(), "ASTC 8 x 5, bufferImageHeight 5:" << All(fiveHigh));
    VkBufferImageCopy eight = five;
    eight.bufferImageHeight = 8u;
    const auto eightHigh = CopyRegionProblems(astcTall, eight);
    CHECK_MESSAGE(OnlyVuid(eightHigh, "09107"), "ASTC 8 x 5, bufferImageHeight 8:" << All(eightHigh));
    // A format the table has not (a YCbCr format with planes): nothing to check against, and no crash.
    const auto planar = CopyRegionProblems(Desc(VK_FORMAT_G8_B8R8_2PLANE_420_UNORM, 16u, 16u), Region(0, 0, 16u, 16u));
    CHECK_MESSAGE(planar.empty(), "G8_B8R8_2PLANE_420_UNORM, which the format table has not:" << All(planar));
    const auto offsetZ = CopyRegionProblems(bc1, z);
    CHECK_MESSAGE(offsetZ.empty(), "a z offset of 1, with a block 1 deep:" << All(offsetZ));
    // The edge of the level: a 10 x 10 image's last blocks are cut by the image, and may be copied as they are.
    const ImageDesc ten = Desc(VK_FORMAT_BC1_RGBA_UNORM_BLOCK, 10u, 10u, 2u);
    CHECK_MESSAGE(CopyRegionProblems(ten, Region(0, 0, 10u, 10u)).empty(), "the whole 10 x 10 level");
    CHECK_MESSAGE(CopyRegionProblems(ten, Region(8, 8, 2u, 2u)).empty(), "the corner block, 2 x 2 to the edge");
    CHECK_MESSAGE(CopyRegionProblems(ten, Region(0, 0, 5u, 5u, 0u, 0u, 1u)).empty(), "level 1, 5 x 5, whole");
    const auto both = CopyRegionProblems(ten, Region(0, 0, 6u, 6u));
    CHECK_MESSAGE((both.size() == 2u && both[0].find("00207)") != std::string::npos && both[1].find("00208)") != std::string::npos),
                  "6 x 6 of 10 x 10, neither to the edge:" << All(both));
    const auto many = CopyRegionProblems(bc1, Region(2, 0, 6u, 4u, 6u, 4u));
    CHECK_MESSAGE((many.size() == 4u && many[0].find("07274)") != std::string::npos && many[1].find("00207)") != std::string::npos &&
                   many[2].find("09106)") != std::string::npos && many[3].find("07975)") != std::string::npos),
                  "four rules broken, in order:" << All(many));
    CHECK_MESSAGE(CopyRegionProblems(Desc(VK_FORMAT_R8G8B8A8_UNORM, 16u, 16u), Region(3, 5, 7u, 1u, 9u, 12u)).empty(),
                  "an uncompressed format's block is one texel");
    const auto rgbaOffset = CopyRegionProblems(Desc(VK_FORMAT_R8G8B8A8_UNORM, 16u, 16u), Region(0, 0, 4u, 4u, 0u, 6u));
    CHECK_MESSAGE(OnlyVuid(rgbaOffset, "07975"), "RGBA8, bufferOffset 6:" << All(rgbaOffset));
    ImageDesc depth = Desc(VK_FORMAT_D32_SFLOAT, 16u, 16u);
    depth.aspect = VK_IMAGE_ASPECT_DEPTH_BIT;
    CHECK_MESSAGE(CopyRegionProblems(depth, Region(0, 0, 4u, 4u, 0u, 6u)).empty(), "a depth format's bufferOffset is checked by another rule");
}

FRG_TEST("FamilyFormats gives each family of the required formats",
         "Every device has at least one family whole; which one decides what a texture is shipped as. The families are "
         "the specification's three tables, no more.",
         "From AllFormats, in its order, the compressed formats whose names begin VK_FORMAT_BC (16); VK_FORMAT_ETC2_ or "
         "VK_FORMAT_EAC_ (10); VK_FORMAT_ASTC_ and end _UNORM_BLOCK or _SRGB_BLOCK (28, not the HDR _SFLOAT_BLOCK ones).")
{
    const auto bc = FamilyFormats(CompressionFamily::Bc);
    const auto etc = FamilyFormats(CompressionFamily::EtcEac);
    const auto astc = FamilyFormats(CompressionFamily::AstcLdr);
    CHECK(bc.size() == 16u);
    CHECK(etc.size() == 10u);
    CHECK(astc.size() == 28u);
    REQUIRE(!bc.empty());
    CHECK(bc.front() == VK_FORMAT_BC1_RGB_UNORM_BLOCK);
    CHECK(bc.back() == VK_FORMAT_BC7_SRGB_BLOCK);
    CHECK(std::find(etc.begin(), etc.end(), VK_FORMAT_EAC_R11G11_SNORM_BLOCK) != etc.end());
    CHECK(std::find(astc.begin(), astc.end(), VK_FORMAT_ASTC_4x4_SFLOAT_BLOCK) == astc.end());
    CHECK(std::find(astc.begin(), astc.end(), VK_FORMAT_ASTC_12x12_SRGB_BLOCK) != astc.end());
    for (const auto* list : {&bc, &etc, &astc})
        for (VkFormat f : *list) CHECK_MESSAGE(Info(f).compressed, NameOf(f) << " is not compressed");
}

FRG_TEST("PackBc1Block lays out the endpoints and the codes",
         "A test needs blocks it knows: two colours and sixteen codes, put where the format puts them.",
         "color0 then color1, each little-endian; then a little-endian 32-bit word with texel 4y + x's code in bits 2i "
         "and 2i + 1. Only the low 2 bits of a code count.")
{
    std::array<uint8_t, 16> codes{};
    codes[0] = 1u;
    codes[1] = 2u;
    codes[2] = 6u;    // only 2 counts: the 4 must not reach texel 3
    codes[4] = 3u;
    codes[15] = 7u;   // only 3 counts
    const auto b = PackBc1Block(0xF81Fu, 0x07E0u, codes);
    const uint8_t want[8] = {0x1F, 0xF8, 0xE0, 0x07, 0x29, 0x03, 0x00, 0xC0};
    for (int i = 0; i < 8; ++i) CHECK_MESSAGE(std::to_integer<int>(b[i]) == want[i], "byte " << i << ": " << std::to_integer<int>(b[i]) << ", not " << int(want[i]));
}

FRG_TEST("DecodeBc1Block decodes both modes, and the transparent black",
         "BC1 has two kinds of block: four colours when color0 > color1, three and black otherwise, and that black is "
         "transparent in BC1_RGBA. A decoder that mixes them up draws holes, or none where there should be.",
         "R5G6B5 unpacked to 0..1 (red over 31, green over 63, blue over 31). color0 > color1: 2 is (2 c0 + c1) / 3, 3 is "
         "(c0 + 2 c1) / 3. Otherwise 2 is (c0 + c1) / 2 and 3 is black, alpha 0 when alpha is asked for. Texel 4y + x.")
{
    std::array<uint8_t, 16> codes{};
    for (uint32_t i = 0; i < 16u; ++i) codes[i] = uint8_t(i % 4u);
    auto near = [](double a, double b) { return std::abs(a - b) < 1e-12; };
    const auto red = PackBc1Block(0xF800u, 0x001Fu, codes);   // red > blue: four colours
    const auto four = DecodeBc1Block(red, true);
    CHECK((near(four[0].rgba[0], 1.0) && near(four[0].rgba[2], 0.0)));
    CHECK((near(four[1].rgba[0], 0.0) && near(four[1].rgba[2], 1.0)));
    CHECK_MESSAGE((near(four[2].rgba[0], 2.0 / 3.0) && near(four[2].rgba[2], 1.0 / 3.0)), "code 2: " << four[2].rgba[0] << ", " << four[2].rgba[2]);
    CHECK_MESSAGE((near(four[3].rgba[0], 1.0 / 3.0) && near(four[3].rgba[2], 2.0 / 3.0)), "code 3: " << four[3].rgba[0] << ", " << four[3].rgba[2]);
    for (const TexelValue& t : four) CHECK(t.rgba[3] == 1.0);
    const auto blue = PackBc1Block(0x001Fu, 0xF800u, codes);  // blue < red: three colours and black
    const auto rgba = DecodeBc1Block(blue, true);
    CHECK_MESSAGE((near(rgba[2].rgba[0], 0.5) && near(rgba[2].rgba[2], 0.5)), "code 2, half way: " << rgba[2].rgba[0] << ", " << rgba[2].rgba[2]);
    CHECK((rgba[3].rgba[0] == 0.0 && rgba[3].rgba[1] == 0.0 && rgba[3].rgba[2] == 0.0));
    CHECK_MESSAGE(rgba[3].rgba[3] == 0.0, "BC1_RGBA's code 3 in a three-colour block is transparent");
    CHECK(rgba[2].rgba[3] == 1.0);
    const auto rgb = DecodeBc1Block(blue, false);
    CHECK_MESSAGE(rgb[3].rgba[3] == 1.0, "BC1_RGB has no transparent texel");
    const auto green = DecodeBc1Block(PackBc1Block(0x07E0u, 0x07E0u, codes), true);   // equal: three colours
    CHECK((near(green[0].rgba[1], 1.0) && near(green[2].rgba[1], 1.0) && green[3].rgba[3] == 0.0));
    CHECK_MESSAGE(green[3].rgba[1] == 0.0, "equal colours are a three-colour block: code 3 is black, not " << green[3].rgba[1]);
    const auto g21 = DecodeBc1Block(PackBc1Block(uint16_t(21u << 5), 0u, codes), false);
    CHECK_MESSAGE(near(g21[0].rgba[1], 21.0 / 63.0), "green is over 63: " << g21[0].rgba[1]);
    std::array<uint8_t, 16> one{};
    one[6] = 1u;                                              // texel (2, 1)
    const auto placed = DecodeBc1Block(PackBc1Block(0xF800u, 0x001Fu, one), false);
    for (uint32_t i = 0; i < 16u; ++i) CHECK_MESSAGE(near(placed[i].rgba[2], i == 6u ? 1.0 : 0.0), "texel " << i);
}

// ------------------------------------------------------------------ on the GPU

FRG_TEST("Every device has a compression family, and HasFamily says which",
         "\"For all the formats in at least one of\" the three tables: a device without a whole family is not a Vulkan "
         "device; and a family not whole is not one to ship textures in.",
         "HasFamily: QueryFormatFeatures of each of FamilyFormats, with optimal tiling, must hold SAMPLED_IMAGE, BLIT_SRC "
         "and SAMPLED_IMAGE_FILTER_LINEAR; one missing is false. At least one family must be true.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const VkPhysicalDevice physical = kit->gpu.device.PhysicalHandle();
        const VkFormatFeatureFlags2 need =
            VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_2_BLIT_SRC_BIT | VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
        uint32_t whole = 0u;
        for (CompressionFamily family : {CompressionFamily::Bc, CompressionFamily::EtcEac, CompressionFamily::AstcLdr})
        {
            bool all = true;
            for (VkFormat f : FamilyFormats(family)) all = all && (QueryFormatFeatures(physical, f).optimal & need) == need;
            CHECK_MESSAGE(HasFamily(physical, family) == all, "family " << int(family) << ": HasFamily " << HasFamily(physical, family) << ", the formats " << all);
            whole += all;
        }
        CHECK_MESSAGE(whole >= 1u, "no compression family is whole on this device");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A BC1 image reads back as DecodeBc1Block says, to 2 of 255",
         "The CPU's decode is how a test knows what a compressed texture should look like. The course's GPU decodes to 8 "
         "bits; each GPU rounds its own way; past a little, it is reading other endpoints or codes.",
         "64 random blocks, 44 of them three-colour, in BC1_RGB and BC1_RGBA, read with texelFetch: R, G, B within 2/255 "
         "of DecodeBc1Block, alpha exact. Off by a whole colour is the texel order or the codes' bits; transparent where "
         "it should not be, the mode test (color0 > color1).")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        FRG_REQUIRE_GPU_SUPPORT(HasFamily(kit->gpu.device.PhysicalHandle(), CompressionFamily::Bc), "this GPU has no BC formats");
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT)
                          .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(kit->gpu.device);
        auto sets = DescriptorAllocator::Create(kit->gpu.device);
        auto sampler = SamplerBuilder().SetFilter(Filter::Nearest).SetMipmapMode(MipmapMode::Nearest).Build(kit->gpu.device);
        REQUIRE((layout && sets && sampler));
        const FRG::Test::RawCompute fetch(kit->gpu.device.Handle(), test51::k_fetchall_comp, layout->Handle());
        for (VkFormat format : {VK_FORMAT_BC1_RGB_UNORM_BLOCK, VK_FORMAT_BC1_RGBA_UNORM_BLOCK})
        {
            const bool alpha = format == VK_FORMAT_BC1_RGBA_UNORM_BLOCK;
            std::mt19937 random(51u);
            std::vector<std::array<std::byte, 8>> blocks(64);
            for (size_t i = 0; i < blocks.size(); ++i)
            {
                std::array<uint8_t, 16> codes{};
                for (auto& c : codes) c = uint8_t(random() & 3u);
                uint16_t c0 = uint16_t(random()), c1 = uint16_t(random());
                if (i % 2u == 1u && c0 > c1) std::swap(c0, c1);   // the odd ones three-colour; 12 of the even ones are by chance
                blocks[i] = PackBc1Block(c0, c1, codes);
            }
            const ImageDesc shape = Desc(format, 32u, 32u);
            auto image = ImageBuilder().SetExtent(32u, 32u).SetFormat(format).AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
                             .Build(kit->gpu.device, *kit->allocator);
            REQUIRE(image);
            Buffer staging = FRG::Test::MakeBuffer(*kit, 64u * 8u, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
            std::memcpy(staging.MappedData(), blocks.data(), 64u * 8u);
            const VkBufferImageCopy copy = MakeBufferImageCopy(shape, 0u, 0u, 1u);
            FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
                TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
                vkCmdCopyBufferToImage(cb, staging.Handle(), image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &copy);
                TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            });
            auto set = sets->Allocate(*layout);
            REQUIRE(set);
            Buffer out = FRG::Test::MakeBuffer(*kit, 1024u * 16u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
            DescriptorWriter()
                .WriteImage(0u, image->View(), sampler->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
                .WriteBuffer(1u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(kit->gpu.device, *set);
            fetch.Dispatch(*kit, *set, 1u);
            std::vector<float> read(1024u * 4u);
            std::memcpy(read.data(), out.MappedData(), read.size() * 4u);
            uint32_t wrong = 0u;
            std::string first;
            for (uint32_t b = 0; b < 64u; ++b)
            {
                const auto texels = DecodeBc1Block(blocks[b], alpha);
                for (uint32_t t = 0; t < 16u; ++t)
                {
                    const uint32_t x = (b % 8u) * 4u + t % 4u, y = (b / 8u) * 4u + t / 4u;
                    const float* got = &read[(y * 32u + x) * 4u];
                    bool ok = std::abs(double(got[3]) - texels[t].rgba[3]) < 1e-6;
                    for (int k = 0; k < 3; ++k) ok = ok && std::abs(double(got[k]) - texels[t].rgba[k]) <= 2.0 / 255.0;
                    if (!ok && wrong++ == 0u)
                        first = "block " + std::to_string(b) + ", texel " + std::to_string(t) + ": the GPU read " + std::to_string(got[0]) + " " +
                                std::to_string(got[1]) + " " + std::to_string(got[2]) + " " + std::to_string(got[3]) + ", DecodeBc1Block " +
                                std::to_string(texels[t].rgba[0]) + " " + std::to_string(texels[t].rgba[1]) + " " + std::to_string(texels[t].rgba[2]) +
                                " " + std::to_string(texels[t].rgba[3]);
                }
            }
            CHECK_MESSAGE(wrong == 0u, NameOf(format) << ": " << wrong << " of 1024 texels off; the first, " << first);
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A whole BC1 mip chain fits ImageBytes and comes back as it went in",
         "Filling every level of a compressed texture from one buffer is the usual upload; the offsets are LevelBytes "
         "added up, and the last levels, smaller than a block, still take a whole one.",
         "A 16 x 16 BC1 image of 5 levels from a buffer of ImageBytes bytes, one MakeBufferImageCopy region a level at "
         "LevelBytes offsets, copied back out the same way: the same bytes, and no validation error.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const VkPhysicalDevice physical = kit->gpu.device.PhysicalHandle();
        const ImageDesc shape = Desc(VK_FORMAT_BC1_RGBA_UNORM_BLOCK, 16u, 16u, 5u);
        FRG_REQUIRE_GPU_SUPPORT(CheckImageSupport(physical, shape), "this GPU cannot make a BC1 image that is copied both ways");
        auto bytes = ImageBytes(shape);
        REQUIRE(bytes);
        auto image = ImageBuilder().SetExtent(16u, 16u).SetFormat(shape.format).SetMipLevels(5u).AddUsage(shape.usage).Build(kit->gpu.device, *kit->allocator);
        REQUIRE(image);
        Buffer in = FRG::Test::MakeBuffer(*kit, *bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
        Buffer out = FRG::Test::MakeBuffer(*kit, *bytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        std::vector<std::byte> data(*bytes);
        std::mt19937 random(5u);
        for (std::byte& b : data) b = std::byte(uint8_t(random()));
        std::memcpy(in.MappedData(), data.data(), data.size());
        std::vector<VkBufferImageCopy> regions;
        VkDeviceSize offset = 0u;
        for (uint32_t level = 0; level < 5u; ++level)
        {
            regions.push_back(MakeBufferImageCopy(shape, level, 0u, 1u, offset));
            CHECK_MESSAGE(CopyRegionProblems(shape, regions.back()).empty(), "level " << level << ":" << All(CopyRegionProblems(shape, regions.back())));
            offset += LevelBytes(*FindFormat(shape.format), MipExtent(ExtentOf(shape), level));
        }
        CHECK(offset == *bytes);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            const VkImageAspectFlags colour = VK_IMAGE_ASPECT_COLOR_BIT;
            TransitionImage(cb, image->Handle(), colour, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdCopyBufferToImage(cb, in.Handle(), image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, uint32_t(regions.size()), regions.data());
            TransitionImage(cb, image->Handle(), colour, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            vkCmdCopyImageToBuffer(cb, image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.Handle(), uint32_t(regions.size()), regions.data());
            RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        });
        CHECK_MESSAGE(std::memcmp(out.MappedData(), data.data(), data.size()) == 0, "the bytes that came back are not the ones that went in");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("CopyRegionProblems refuses what the validation layer objects to",
         "The rule check is only worth having if it is Vulkan's: a region it allows must draw no validation error, and "
         "one it refuses must draw one.",
         "Each region in turn, into a BC1 image of 16 x 16 or 10 x 10: CopyRegionProblems, then a plain "
         "vkCmdCopyBufferToImage, counting the validation layer's errors. A disagreement names the region.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed: there is nothing to agree with");
    auto kit = FRG::Test::MakeKit();
    FRG_REQUIRE_GPU_SUPPORT(HasFamily(kit->gpu.device.PhysicalHandle(), CompressionFamily::Bc), "this GPU has no BC formats");
    struct Case { const char* what; ImageDesc image; VkBufferImageCopy region; };
    const Case cases[] = {
        {"the whole level", Desc(VK_FORMAT_BC1_RGBA_UNORM_BLOCK, 16u, 16u), Region(0, 0, 16u, 16u)},
        {"one block at (4, 4)", Desc(VK_FORMAT_BC1_RGBA_UNORM_BLOCK, 16u, 16u), Region(4, 4, 4u, 4u)},
        {"x 2", Desc(VK_FORMAT_BC1_RGBA_UNORM_BLOCK, 16u, 16u), Region(2, 0, 4u, 4u)},
        {"6 x 4", Desc(VK_FORMAT_BC1_RGBA_UNORM_BLOCK, 16u, 16u), Region(0, 0, 6u, 4u)},
        {"bufferRowLength 6", Desc(VK_FORMAT_BC1_RGBA_UNORM_BLOCK, 16u, 16u), Region(0, 0, 4u, 4u, 6u)},
        {"bufferOffset 4", Desc(VK_FORMAT_BC1_RGBA_UNORM_BLOCK, 16u, 16u), Region(0, 0, 4u, 4u, 0u, 4u)},
        {"10 x 10, whole", Desc(VK_FORMAT_BC1_RGBA_UNORM_BLOCK, 10u, 10u), Region(0, 0, 10u, 10u)},
        {"10 x 10, the corner", Desc(VK_FORMAT_BC1_RGBA_UNORM_BLOCK, 10u, 10u), Region(8, 8, 2u, 2u)},
        {"10 x 10, 6 x 6", Desc(VK_FORMAT_BC1_RGBA_UNORM_BLOCK, 10u, 10u), Region(0, 0, 6u, 6u)},
    };
    uint32_t refused = 0u, disagree = 0u;
    std::string first;
    auto quiet = std::make_shared<MemorySink>();
    Log::AddSink(quiet);
    for (const Case& c : cases)
    {
        const bool allowed = CopyRegionProblems(c.image, c.region).empty();
        refused += !allowed;
        auto image = ImageBuilder().SetExtent(c.image.extent.width, c.image.extent.height).SetFormat(c.image.format)
                         .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT).Build(kit->gpu.device, *kit->allocator);
        REQUIRE(image);
        Buffer staging = FRG::Test::MakeBuffer(*kit, 4096u, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
        const FRG::Test::ValidationWatch copied;
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdCopyBufferToImage(cb, staging.Handle(), image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &c.region);
        });
        const bool objected = copied.New() != 0u;
        if (allowed == objected && disagree++ == 0u)
            first = std::string(c.what) + ": CopyRegionProblems " + (allowed ? "allowed it" : "refused it") + ", the validation layer " +
                    (objected ? "objected" : "did not");
    }
    Log::ClearSinks();
    CHECK_MESSAGE(disagree == 0u, disagree << " regions where the two disagree; the first: " << first);
    CHECK(refused == 5u);
}

} // TEST_SUITE
