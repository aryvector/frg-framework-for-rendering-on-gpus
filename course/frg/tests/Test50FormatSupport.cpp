/**
 * @file    Test50FormatSupport.cpp
 * @brief   Lesson 50. Format support: a format's features with each tiling and in buffers, what each image usage
 *          needs, the limits of a kind of image, and every reason an image cannot be made, checked against the
 *          specification's required formats and the validation layer.
 */
#include "GpuKit.hpp"
#include "TestSupport.hpp"
#include <Formats/FormatSupport.hpp>
#include <Formats/FormatTable.hpp>
#include <Core/Log.hpp>
#include <Core/VkNames.hpp>

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Formats;

TEST_SUITE("L50")
{

namespace
{
ImageDesc Desc(VkFormat format, VkImageUsageFlags usage, VkImageTiling tiling = VK_IMAGE_TILING_OPTIMAL)
{
    ImageDesc d;
    d.format = format;
    d.usage = usage;
    d.tiling = tiling;
    d.extent = {16u, 16u};
    return d;
}
// A format with every feature but those in @p missing, for the problems the checks find without a GPU.
FormatFeatures AllBut(VkFormat format, VkFormatFeatureFlags2 missing)
{
    const VkFormatFeatureFlags2 every = VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_2_STORAGE_IMAGE_BIT |
                                        VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT | VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT |
                                        VK_FORMAT_FEATURE_2_TRANSFER_SRC_BIT | VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT;
    FormatFeatures f;
    f.format = format;
    f.optimal = every & ~missing;
    f.linear = every & ~missing;
    return f;
}
std::string All(const std::vector<std::string>& p)
{
    std::string s;
    for (const std::string& x : p) s += "\n  " + x;
    return s.empty() ? " (none)" : s;
}
bool OnlyVuid(const std::vector<std::string>& p, const std::string& vuid)
{
    return p.size() == 1u && p[0].find(vuid + ")") != std::string::npos;
}
} // namespace

FRG_TEST("FormatFeatureNames names each feature, in the order of the bits",
         "A refusal that says \"0x10000\" sends the reader to the headers; one that says SAMPLED_IMAGE_FILTER_MINMAX "
         "does not.",
         "Each of Vulkan 1.3's bits by its name without VK_FORMAT_FEATURE_2_ and _BIT, joined with \" | \" from the lowest "
         "bit up; \"none\" for none; the bits it does not name together as one hexadecimal number, last.")
{
    CHECK(FormatFeatureNames(0u) == "none");
    CHECK(FormatFeatureNames(VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT) == "SAMPLED_IMAGE");
    CHECK(FormatFeatureNames(VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT | VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT) == "SAMPLED_IMAGE | TRANSFER_DST");
    CHECK(FormatFeatureNames(VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_DEPTH_COMPARISON_BIT) == "SAMPLED_IMAGE_DEPTH_COMPARISON");
    CHECK(FormatFeatureNames(VK_FORMAT_FEATURE_2_STORAGE_WRITE_WITHOUT_FORMAT_BIT) == "STORAGE_WRITE_WITHOUT_FORMAT");
    CHECK(FormatFeatureNames(VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT | VK_FORMAT_FEATURE_2_BLIT_SRC_BIT) ==
          "DEPTH_STENCIL_ATTACHMENT | BLIT_SRC");
    CHECK(FormatFeatureNames(VkFormatFeatureFlags2(0x400000000000ull)) == "0x400000000000");
    CHECK(FormatFeatureNames(VK_FORMAT_FEATURE_2_VERTEX_BUFFER_BIT | VkFormatFeatureFlags2(0x400020000000ull)) ==
          "VERTEX_BUFFER | 0x400020000000");
}

FRG_TEST("TilingFeatures picks a tiling's features; FeaturesForImageUsage a usage's",
         "An image of OPTIMAL tiling has the optimal features, not the linear ones; and each usage needs a feature of its "
         "own: the specification's Format Feature Dependent Usage Flags table.",
         "TilingFeatures: OPTIMAL gives optimal, LINEAR linear, any other tiling none. FeaturesForImageUsage: SAMPLED "
         "SAMPLED_IMAGE, STORAGE STORAGE_IMAGE, COLOR_ATTACHMENT and DEPTH_STENCIL_ATTACHMENT their own, TRANSFER_SRC "
         "and TRANSFER_DST their own; INPUT_ATTACHMENT nothing (either of two), TRANSIENT_ATTACHMENT nothing.")
{
    FormatFeatures f;
    f.optimal = VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT;
    f.linear = VK_FORMAT_FEATURE_2_TRANSFER_SRC_BIT;
    f.buffer = VK_FORMAT_FEATURE_2_VERTEX_BUFFER_BIT;
    CHECK(TilingFeatures(f, VK_IMAGE_TILING_OPTIMAL) == VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT);
    CHECK(TilingFeatures(f, VK_IMAGE_TILING_LINEAR) == VK_FORMAT_FEATURE_2_TRANSFER_SRC_BIT);
    CHECK(TilingFeatures(f, VK_IMAGE_TILING_DRM_FORMAT_MODIFIER_EXT) == 0u);
    CHECK(FeaturesForImageUsage(0u) == 0u);
    CHECK(FeaturesForImageUsage(VK_IMAGE_USAGE_SAMPLED_BIT) == VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT);
    CHECK(FeaturesForImageUsage(VK_IMAGE_USAGE_STORAGE_BIT) == VK_FORMAT_FEATURE_2_STORAGE_IMAGE_BIT);
    CHECK(FeaturesForImageUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT) == VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT);
    CHECK(FeaturesForImageUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT) == VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT);
    CHECK(FeaturesForImageUsage(VK_IMAGE_USAGE_TRANSFER_SRC_BIT) == VK_FORMAT_FEATURE_2_TRANSFER_SRC_BIT);
    CHECK(FeaturesForImageUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT) == VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT);
    CHECK(FeaturesForImageUsage(VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT) == 0u);
    CHECK(FeaturesForImageUsage(VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT) == 0u);
    CHECK(FeaturesForImageUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT) ==
          (VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT));
}

FRG_TEST("ImageFormatProblems names each usage the format cannot serve",
         "An image whose format lacks a feature its usage needs is invalid: the validation layer refuses it, and without "
         "the layer Vulkan does not say what happens. Each missing feature is its own mistake, and the message should say "
         "which usage needs what.",
         "With the tiling's features: a format with none is one message (02251). Otherwise, per usage bit in order: "
         "TRANSFER_SRC 01998, TRANSFER_DST 01997, SAMPLED 02274, STORAGE 02275, COLOR_ATTACHMENT 08931, "
         "DEPTH_STENCIL_ATTACHMENT 02277, each naming the usage, the feature, the format and the tiling; "
         "INPUT_ATTACHMENT needs COLOR_ATTACHMENT or DEPTH_STENCIL_ATTACHMENT.")
{
    const VkImageUsageFlags all = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT |
                                  VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT;
    CHECK_MESSAGE(ImageFormatProblems(Desc(VK_FORMAT_R8G8B8A8_UNORM, all), AllBut(VK_FORMAT_R8G8B8A8_UNORM, 0u)).empty(),
                  "every feature there:" << All(ImageFormatProblems(Desc(VK_FORMAT_R8G8B8A8_UNORM, all), AllBut(VK_FORMAT_R8G8B8A8_UNORM, 0u))));
    struct Case { VkImageUsageFlags usage; VkFormatFeatureFlags2 missing; const char* vuid; const char* words; };
    const Case cases[] = {
        {VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_FORMAT_FEATURE_2_TRANSFER_SRC_BIT, "01998", "TRANSFER_SRC usage needs the format feature TRANSFER_SRC"},
        {VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT, "01997", "TRANSFER_DST usage needs the format feature TRANSFER_DST"},
        {VK_IMAGE_USAGE_SAMPLED_BIT, VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT, "02274", "SAMPLED usage needs the format feature SAMPLED_IMAGE"},
        {VK_IMAGE_USAGE_STORAGE_BIT, VK_FORMAT_FEATURE_2_STORAGE_IMAGE_BIT, "02275", "STORAGE usage needs the format feature STORAGE_IMAGE"},
        {VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT, "08931",
         "COLOR_ATTACHMENT usage needs the format feature COLOR_ATTACHMENT"},
        {VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT, "02277",
         "DEPTH_STENCIL_ATTACHMENT usage needs the format feature DEPTH_STENCIL_ATTACHMENT"},
    };
    for (const Case& c : cases)
    {
        const auto p = ImageFormatProblems(Desc(VK_FORMAT_R8G8B8A8_SRGB, c.usage), AllBut(VK_FORMAT_R8G8B8A8_SRGB, c.missing));
        CHECK_MESSAGE(OnlyVuid(p, c.vuid), c.words << ":" << All(p));
        if (p.size() == 1u)
        {
            CHECK_MESSAGE(p[0].find(c.words) != std::string::npos, p[0]);
            CHECK_MESSAGE(p[0].find("VK_FORMAT_R8G8B8A8_SRGB with OPTIMAL tiling") != std::string::npos, p[0]);
        }
    }
    const auto two = ImageFormatProblems(Desc(VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT),
                                         AllBut(VK_FORMAT_R8G8B8A8_SRGB, VK_FORMAT_FEATURE_2_STORAGE_IMAGE_BIT | VK_FORMAT_FEATURE_2_TRANSFER_SRC_BIT));
    CHECK_MESSAGE((two.size() == 2u && two[0].find("01998)") != std::string::npos && two[1].find("02275)") != std::string::npos),
                  "two usages missing, in the order of the bits:" << All(two));
    FormatFeatures depthOnly;
    depthOnly.optimal = VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT;
    CHECK_MESSAGE(ImageFormatProblems(Desc(VK_FORMAT_D32_SFLOAT, VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT), depthOnly).empty(),
                  "an input attachment of a depth format");
    FormatFeatures colourOnly;
    colourOnly.optimal = VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT;
    CHECK_MESSAGE(ImageFormatProblems(Desc(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT), colourOnly).empty(),
                  "an input attachment of a colour format");
    FormatFeatures sampledOnly;
    sampledOnly.optimal = VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT;
    const auto input = ImageFormatProblems(Desc(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT), sampledOnly);
    CHECK_MESSAGE((input.size() == 1u && input[0].find("COLOR_ATTACHMENT or DEPTH_STENCIL_ATTACHMENT") != std::string::npos),
                  "an input attachment of a format that is neither:" << All(input));
    FormatFeatures linearOnly;
    linearOnly.linear = VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT;
    const auto none = ImageFormatProblems(Desc(VK_FORMAT_R8G8B8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT), linearOnly);
    CHECK_MESSAGE(OnlyVuid(none, "02251"), "optimal tiling of a format with only linear features:" << All(none));
    CHECK_MESSAGE(ImageFormatProblems(Desc(VK_FORMAT_R8G8B8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_TILING_LINEAR), linearOnly).empty(),
                  "linear tiling of the same format, which has the feature there");
}

FRG_TEST("ImageLimitProblems names each limit the image goes past",
         "The largest image of a kind is the device's to say, per format, tiling and usage; past it, vkCreateImage is "
         "asked for what the device has said it cannot do.",
         "Width, height, depth against maxExtent (02252, 02253, 02254), mipLevels (02255), arrayLayers (02256), and "
         "samples, which must be one of sampleCounts (02258), in that order; a value equal to the limit is allowed.")
{
    ImageLimits limits;
    limits.maxExtent = {64u, 32u, 1u};
    limits.maxMipLevels = 7u;
    limits.maxArrayLayers = 4u;
    limits.sampleCounts = VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_4_BIT;
    ImageDesc fits = Desc(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT);
    fits.extent = {64u, 32u};
    fits.mipLevels = 7u;
    fits.arrayLayers = 4u;
    fits.samples = VK_SAMPLE_COUNT_4_BIT;
    CHECK_MESSAGE(ImageLimitProblems(fits, limits).empty(), "at every limit:" << All(ImageLimitProblems(fits, limits)));
    struct Case { const char* what; ImageDesc desc; const char* vuid; };
    auto with = [&](auto change) { ImageDesc d = fits; change(d); return d; };
    const Case cases[] = {
        {"width 65", with([](ImageDesc& d) { d.extent.width = 65u; }), "02252"},
        {"height 33", with([](ImageDesc& d) { d.extent.height = 33u; }), "02253"},
        {"depth 2", with([](ImageDesc& d) { d.depth = 2u; }), "02254"},
        {"8 levels", with([](ImageDesc& d) { d.mipLevels = 8u; }), "02255"},
        {"5 layers", with([](ImageDesc& d) { d.arrayLayers = 5u; }), "02256"},
        {"2 samples", with([](ImageDesc& d) { d.samples = VK_SAMPLE_COUNT_2_BIT; }), "02258"},
    };
    for (const Case& c : cases)
    {
        const auto p = ImageLimitProblems(c.desc, limits);
        CHECK_MESSAGE(OnlyVuid(p, c.vuid), c.what << ":" << All(p));
    }
    const auto both = ImageLimitProblems(with([](ImageDesc& d) { d.extent.width = 65u; d.arrayLayers = 5u; }), limits);
    CHECK_MESSAGE((both.size() == 2u && both[0].find("02252)") != std::string::npos && both[1].find("02256)") != std::string::npos),
                  "too wide and too many layers, both in that order:" << All(both));
    if (both.size() == 2u) CHECK_MESSAGE((both[0].find("65") != std::string::npos && both[0].find("64") != std::string::npos), both[0]);
}

// ------------------------------------------------------------------ on the GPU

FRG_TEST("QueryFormatFeatures reads Vulkan 1.3's 64-bit features",
         "Vulkan 1.0's VkFormatProperties has 32 bits; features such as SAMPLED_IMAGE_DEPTH_COMPARISON are above them, "
         "and a depth format that samples must have it on a Vulkan 1.3 device.",
         "vkGetPhysicalDeviceFormatProperties2 with a VkFormatProperties3 in its chain; the three sets from the "
         "VkFormatProperties3. Every bit of the 1.0 call must be among them, and D16_UNORM's optimal features must hold "
         "SAMPLED_IMAGE_DEPTH_COMPARISON (bit 33) as well as SAMPLED_IMAGE.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const VkPhysicalDevice physical = kit->gpu.device.PhysicalHandle();
        for (VkFormat format : {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_D16_UNORM, VK_FORMAT_R32_SFLOAT, VK_FORMAT_BC1_RGB_UNORM_BLOCK})
        {
            const FormatFeatures f = QueryFormatFeatures(physical, format);
            CHECK(f.format == format);
            VkFormatProperties one{};
            vkGetPhysicalDeviceFormatProperties(physical, format, &one);
            CHECK_MESSAGE((f.optimal & one.optimalTilingFeatures) == one.optimalTilingFeatures, NameOf(format) << ": optimal");
            CHECK_MESSAGE((f.linear & one.linearTilingFeatures) == one.linearTilingFeatures, NameOf(format) << ": linear");
            CHECK_MESSAGE((f.buffer & one.bufferFeatures) == one.bufferFeatures, NameOf(format) << ": buffer");
        }
        const FormatFeatures d16 = QueryFormatFeatures(physical, VK_FORMAT_D16_UNORM);
        CHECK_MESSAGE((d16.optimal & VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT) != 0u, "D16_UNORM: " << FormatFeatureNames(d16.optimal));
        CHECK_MESSAGE((d16.optimal & VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_DEPTH_COMPARISON_BIT) != 0u,
                      "D16_UNORM's optimal features have no SAMPLED_IMAGE_DEPTH_COMPARISON (read from the 32-bit VkFormatProperties?): "
                          << FormatFeatureNames(d16.optimal));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("The formats Vulkan requires have the features it requires",
         "\"Implementations must support at least the following set of features on the listed formats\": what every "
         "device has, and so what an engine may use without asking. A device without them is not a Vulkan device.",
         "From the specification's Required Format Support: R8G8B8A8_UNORM's optimal features hold SAMPLED_IMAGE, "
         "BLIT_SRC, SAMPLED_IMAGE_FILTER_LINEAR, STORAGE_IMAGE, COLOR_ATTACHMENT, BLIT_DST, COLOR_ATTACHMENT_BLEND, "
         "TRANSFER_SRC and TRANSFER_DST, and its buffer features VERTEX_BUFFER, UNIFORM_TEXEL_BUFFER and "
         "STORAGE_TEXEL_BUFFER; D16_UNORM's optimal SAMPLED_IMAGE, BLIT_SRC and DEPTH_STENCIL_ATTACHMENT; one of "
         "X8_D24 and D32_SFLOAT, and one of D24_UNORM_S8_UINT and D32_SFLOAT_S8_UINT, DEPTH_STENCIL_ATTACHMENT; no depth "
         "format any buffer features. A failure here, on a real device, is QueryFormatFeatures reading the wrong set.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const VkPhysicalDevice physical = kit->gpu.device.PhysicalHandle();
        const FormatFeatures rgba = QueryFormatFeatures(physical, VK_FORMAT_R8G8B8A8_UNORM);
        const VkFormatFeatureFlags2 rgbaOptimal =
            VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_2_BLIT_SRC_BIT | VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT |
            VK_FORMAT_FEATURE_2_STORAGE_IMAGE_BIT | VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT | VK_FORMAT_FEATURE_2_BLIT_DST_BIT |
            VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BLEND_BIT | VK_FORMAT_FEATURE_2_TRANSFER_SRC_BIT | VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT;
        const VkFormatFeatureFlags2 rgbaBuffer =
            VK_FORMAT_FEATURE_2_VERTEX_BUFFER_BIT | VK_FORMAT_FEATURE_2_UNIFORM_TEXEL_BUFFER_BIT | VK_FORMAT_FEATURE_2_STORAGE_TEXEL_BUFFER_BIT;
        CHECK_MESSAGE((rgba.optimal & rgbaOptimal) == rgbaOptimal, "R8G8B8A8_UNORM lacks " << FormatFeatureNames(rgbaOptimal & ~rgba.optimal));
        CHECK_MESSAGE((rgba.buffer & rgbaBuffer) == rgbaBuffer, "R8G8B8A8_UNORM's buffers lack " << FormatFeatureNames(rgbaBuffer & ~rgba.buffer));
        const VkFormatFeatureFlags2 d16Optimal =
            VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_2_BLIT_SRC_BIT | VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT;
        const FormatFeatures d16 = QueryFormatFeatures(physical, VK_FORMAT_D16_UNORM);
        CHECK_MESSAGE((d16.optimal & d16Optimal) == d16Optimal, "D16_UNORM lacks " << FormatFeatureNames(d16Optimal & ~d16.optimal));
        auto depth = [&](VkFormat f) { return (QueryFormatFeatures(physical, f).optimal & VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT) != 0u; };
        CHECK_MESSAGE((depth(VK_FORMAT_X8_D24_UNORM_PACK32) || depth(VK_FORMAT_D32_SFLOAT)), "neither X8_D24 nor D32_SFLOAT is a depth attachment");
        CHECK_MESSAGE((depth(VK_FORMAT_D24_UNORM_S8_UINT) || depth(VK_FORMAT_D32_SFLOAT_S8_UINT)), "neither D24S8 nor D32S8 is a depth attachment");
        // The buffer features a buffer can use on their own. An AMD Radeon RX 9070 XT (9 November) also reports
        // STORAGE_READ_WITHOUT_FORMAT and STORAGE_WRITE_WITHOUT_FORMAT for these formats' buffers: bits that only qualify
        // a storage texel buffer, which none of these formats can be, so they give a buffer nothing.
        const VkFormatFeatureFlags2 usable = VK_FORMAT_FEATURE_2_UNIFORM_TEXEL_BUFFER_BIT | VK_FORMAT_FEATURE_2_STORAGE_TEXEL_BUFFER_BIT |
            VK_FORMAT_FEATURE_2_STORAGE_TEXEL_BUFFER_ATOMIC_BIT | VK_FORMAT_FEATURE_2_VERTEX_BUFFER_BIT |
            VK_FORMAT_FEATURE_2_ACCELERATION_STRUCTURE_VERTEX_BUFFER_BIT_KHR;
        for (VkFormat f : {VK_FORMAT_D16_UNORM, VK_FORMAT_X8_D24_UNORM_PACK32, VK_FORMAT_D32_SFLOAT, VK_FORMAT_S8_UINT, VK_FORMAT_D16_UNORM_S8_UINT,
                           VK_FORMAT_D24_UNORM_S8_UINT, VK_FORMAT_D32_SFLOAT_S8_UINT})
            CHECK_MESSAGE((QueryFormatFeatures(physical, f).buffer & usable) == 0u, NameOf(f) << " has buffer features: "
                          << FormatFeatureNames(QueryFormatFeatures(physical, f).buffer & usable));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("QueryImageLimits gives a kind of image's limits, or says there are none",
         "The largest image the device can make differs by format, tiling and usage; the device's own limits are only a "
         "floor. A kind it cannot make at all is an answer, not a failure.",
         "vkGetPhysicalDeviceImageFormatProperties2 with the description's format, type, tiling, usage and flags. A 2D "
         "R8G8B8A8_UNORM image of OPTIMAL tiling: maxExtent at least maxImageDimension2D, the full mip chain of it, "
         "layers at least maxImageArrayLayers, one sample, maxResourceSize at least 2^31; with LINEAR tiling or "
         "CUBE_COMPATIBLE, the 1.0 call's answer for the same. VK_ERROR_FORMAT_NOT_SUPPORTED is NotSupported naming the "
         "format, the type, the tiling, the usage and the flags (\"flags 0x10\").")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const VkPhysicalDevice physical = kit->gpu.device.PhysicalHandle();
        const VkPhysicalDeviceLimits& device = kit->gpu.device.Properties().limits;
        auto limits = QueryImageLimits(physical, Desc(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT));
        REQUIRE_MESSAGE(limits, (limits ? "" : limits.GetError().Detail()));
        CHECK(limits->maxExtent.width >= device.maxImageDimension2D);
        CHECK(limits->maxExtent.height >= device.maxImageDimension2D);
        CHECK(limits->maxExtent.depth == 1u);
        uint32_t chain = 1u;
        for (uint32_t m = std::max(limits->maxExtent.width, limits->maxExtent.height); m > 1u; m /= 2u) ++chain;
        CHECK_MESSAGE(limits->maxMipLevels == chain, "maxMipLevels " << limits->maxMipLevels << ", the full chain " << chain);
        CHECK(limits->maxArrayLayers >= device.maxImageArrayLayers);
        CHECK((limits->sampleCounts & VK_SAMPLE_COUNT_1_BIT) != 0u);
        CHECK(limits->maxResourceSize >= (VkDeviceSize{1} << 31));
        // The tiling and the flags reach the query: each answer is the 1.0 call's with the same five arguments.
        struct Kind { VkImageTiling tiling; VkImageCreateFlags flags; };
        for (const Kind k : {Kind{VK_IMAGE_TILING_LINEAR, 0u}, Kind{VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT}})
        {
            ImageDesc d = Desc(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT, k.tiling);
            d.flags = k.flags;
            VkImageFormatProperties one{};
            const VkResult r = vkGetPhysicalDeviceImageFormatProperties(physical, d.format, d.type, d.tiling, d.usage, d.flags, &one);
            auto two = QueryImageLimits(physical, d);
            CHECK_MESSAGE((r == VK_SUCCESS) == bool(two), "tiling " << int(k.tiling) << ", flags " << k.flags);
            if (r == VK_SUCCESS && two)
                CHECK_MESSAGE((two->sampleCounts == one.sampleCounts && two->maxArrayLayers == one.maxArrayLayers &&
                               two->maxExtent.width == one.maxExtent.width && two->maxMipLevels == one.maxMipLevels),
                              "tiling " << int(k.tiling) << ", flags " << k.flags << ": not the 1.0 call's answer (are they passed on?)");
        }
        // A format with no optimal-tiling features at all is no supported image format: refused, not failed.
        VkFormat without = VK_FORMAT_UNDEFINED;
        for (const FormatInfo& f : AllFormats())
            if (QueryFormatFeatures(physical, f.format).optimal == 0u) { without = f.format; break; }
        if (without != VK_FORMAT_UNDEFINED)
        {
            ImageDesc cubeOfIt = Desc(without, VK_IMAGE_USAGE_SAMPLED_BIT);
            cubeOfIt.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
            auto none = QueryImageLimits(physical, cubeOfIt);
            CHECK_MESSAGE(!none, NameOf(without) << " has no features, yet has limits");
            if (!none)
            {
                CHECK(none.GetError().Code() == ErrorCode::NotSupported);
                for (const std::string& part : {std::string(NameOf(without)), std::string("2D"), std::string("OPTIMAL"), std::string("SAMPLED"),
                                                std::string("flags 0x10")})
                    CHECK_MESSAGE(none.GetError().Detail().find(part) != std::string::npos, "no " << part << " in: " << none.GetError().Detail());
            }
        }
        else
            MESSAGE("every format in the table has optimal-tiling features here: the refusal was not tried");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("CheckImageSupport passes what the device can make and names why not",
         "Ask before you make: one call that says yes, or lists every reason in words, before vkCreateImage is asked for "
         "something the device has said it cannot do.",
         "ImageFormatProblems with QueryFormatFeatures first; only if it finds none, QueryImageLimits (NotSupported is "
         "a reason, with 02251) and ImageLimitProblems. NotSupported starting \"the image 'name' cannot be made on this "
         "device: N reasons:\", each on a line of its own; nothing when there are none. Nothing is logged: a refusal is an "
         "answer.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const VkPhysicalDevice physical = kit->gpu.device.PhysicalHandle();
        ImageDesc good = Desc(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
        auto yes = CheckImageSupport(physical, good);
        CHECK_MESSAGE(yes, "R8G8B8A8_UNORM, sampled, a copy's destination and an attachment, refused: " << (yes ? "" : yes.GetError().Detail()));
        ImageDesc wide = good;
        wide.debugName = "wide";
        wide.extent.width = kit->gpu.device.Properties().limits.maxImageDimension2D * 4u;
        auto limits = QueryImageLimits(physical, good);
        REQUIRE(limits);
        if (wide.extent.width > limits->maxExtent.width)
        {
            auto no = CheckImageSupport(physical, wide);
            CHECK_MESSAGE(!no, "an image " << wide.extent.width << " wide was allowed");
            if (!no)
            {
                CHECK(no.GetError().Code() == ErrorCode::NotSupported);
                CHECK_MESSAGE(no.GetError().Detail().rfind("the image 'wide' cannot be made on this device: 1 reason:", 0) == 0, no.GetError().Detail());
                CHECK_MESSAGE(no.GetError().Detail().find("02252)") != std::string::npos, no.GetError().Detail());
            }
        }
        // A kind of image the features allow but the device makes none of: QueryImageLimits's refusal is the reason.
        // On the course's GPU, a 1D image of BC1: BC1 can be sampled, but only in 2D and 3D images.
        ImageDesc line = Desc(VK_FORMAT_BC1_RGB_UNORM_BLOCK, VK_IMAGE_USAGE_SAMPLED_BIT);
        line.type = VK_IMAGE_TYPE_1D;
        line.extent = {16u, 1u};
        if (ImageFormatProblems(line, QueryFormatFeatures(physical, line.format)).empty() && !QueryImageLimits(physical, line))
        {
            auto no = CheckImageSupport(physical, line);
            CHECK_MESSAGE(!no, "a 1D BC1 image, which the device makes none of, was allowed");
            if (!no)
            {
                CHECK_MESSAGE(no.GetError().Detail().rfind("the image cannot be made on this device: 1 reason:\n  the device makes no 1D image", 0) == 0,
                              no.GetError().Detail());
                CHECK_MESSAGE(no.GetError().Detail().find("02251)") != std::string::npos, no.GetError().Detail());
            }
        }
        else
            MESSAGE("this device makes 1D images of BC1, or cannot sample BC1: the refusal by the limits is not checked here");
        // A usage the format cannot serve, if this device has such a format: the features' reasons, not the limits'.
        auto sink = std::make_shared<MemorySink>();
        Log::AddSink(sink);
        for (const FormatInfo& f : AllFormats())
        {
            const FormatFeatures ff = QueryFormatFeatures(physical, f.format);
            if ((ff.optimal & VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT) == 0u || (ff.optimal & VK_FORMAT_FEATURE_2_STORAGE_IMAGE_BIT) != 0u) continue;
            auto no = CheckImageSupport(physical, Desc(f.format, VK_IMAGE_USAGE_STORAGE_BIT));
            CHECK_MESSAGE(!no, f.name << " has no STORAGE_IMAGE, yet a storage image of it was allowed");
            if (!no)
            {
                CHECK_MESSAGE(no.GetError().Detail().rfind("the image cannot be made on this device: 1 reason:\n  ", 0) == 0, no.GetError().Detail());
                CHECK_MESSAGE(no.GetError().Detail().find("02275)") != std::string::npos, no.GetError().Detail());
            }
            break;
        }
        (void)CheckImageSupport(physical, wide);
        Log::ClearSinks();
        CHECK_MESSAGE(sink->Records().empty(), "CheckImageSupport logged a refusal: " << sink->Records().front().message);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("CheckImageSupport refuses what the validation layer would object to",
         "The refusal is only worth having if it is the same answer Vulkan's own checks give: an image it passes must "
         "draw no validation error, made and viewed, and one it refuses must draw one, at the image or at its view.",
         "Each image in turn: CheckImageSupport, then a plain vkCreateImage and, when that is made, its memory and a "
         "view of it, counting the validation layer's errors. If they disagree, a rule is checked wrongly or not at "
         "all: the message names the image and what each said.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed: there is nothing to agree with");
    auto kit = FRG::Test::MakeKit();
    const VkPhysicalDevice physical = kit->gpu.device.PhysicalHandle();
    const VkDevice device = kit->gpu.device.Handle();
    std::vector<std::pair<std::string, ImageDesc>> images;
    for (VkFormat f : {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R8G8B8A8_SRGB, VK_FORMAT_R8G8B8_UNORM, VK_FORMAT_D32_SFLOAT, VK_FORMAT_BC1_RGB_UNORM_BLOCK,
                       VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK, VK_FORMAT_R16G16B16A16_SFLOAT})
        for (VkImageUsageFlags u : {VkImageUsageFlags(VK_IMAGE_USAGE_SAMPLED_BIT), VkImageUsageFlags(VK_IMAGE_USAGE_STORAGE_BIT),
                                    VkImageUsageFlags(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)})
            for (VkImageTiling t : {VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_TILING_LINEAR})
                images.emplace_back(std::string(NameOf(f)) + " usage " + std::to_string(u) + (t == VK_IMAGE_TILING_LINEAR ? " linear" : ""), Desc(f, u, t));
    ImageDesc wide = Desc(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT);
    if (auto l = QueryImageLimits(physical, wide))
    {
        wide.extent.width = l->maxExtent.width + 1u;
        images.emplace_back("R8G8B8A8_UNORM one texel too wide", wide);
    }
    uint32_t refused = 0u, disagree = 0u;
    std::string first;
    auto quiet = std::make_shared<MemorySink>();   // the expected errors, kept out of the console
    Log::AddSink(quiet);
    for (const auto& [what, desc] : images)
    {
        const bool allowed = bool(CheckImageSupport(physical, desc));
        refused += !allowed;
        const FRG::Test::ValidationWatch made;
        const VkImageCreateInfo ci = MakeImageCreateInfo(desc);
        VkImage image = VK_NULL_HANDLE;
        const VkResult r = vkCreateImage(device, &ci, nullptr, &image);
        if (image != VK_NULL_HANDLE && made.New() == 0u)
        {
            // The usage rules of Step 2 are stated at a view: make the one the image would have.
            VkMemoryRequirements need{};
            vkGetImageMemoryRequirements(device, image, &need);
            auto memory = kit->allocator->Allocate(need.size, need.alignment, need.memoryTypeBits, MemoryUsage::DeviceLocal);
            if (memory && vkBindImageMemory(device, image, memory->memory, memory->offset) == VK_SUCCESS)
            {
                VkImageViewCreateInfo vi{};
                vi.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
                vi.image = image;
                vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
                vi.format = desc.format;
                vi.subresourceRange = {AspectFromFormat(desc.format), 0u, 1u, 0u, 1u};
                VkImageView view = VK_NULL_HANDLE;
                if (vkCreateImageView(device, &vi, nullptr, &view) == VK_SUCCESS) vkDestroyImageView(device, view, nullptr);
            }
            vkDestroyImage(device, image, nullptr);
            image = VK_NULL_HANDLE;
            if (memory) kit->allocator->Free(*memory);
        }
        if (image != VK_NULL_HANDLE) vkDestroyImage(device, image, nullptr);
        const bool objected = made.New() != 0u || r != VK_SUCCESS;
        if (allowed == objected)
        {
            ++disagree;
            if (first.empty()) first = what + ": CheckImageSupport " + (allowed ? "allowed it" : "refused it") + ", the validation layer " +
                                       (objected ? "objected" : "did not");
        }
    }
    Log::ClearSinks();
    MESSAGE(images.size() << " images, " << refused << " refused");
    CHECK_MESSAGE(disagree == 0u, disagree << " images where the two disagree; the first: " << first);
    CHECK_MESSAGE(refused >= 1u, "nothing was refused: the comparison showed nothing");
}

} // TEST_SUITE
