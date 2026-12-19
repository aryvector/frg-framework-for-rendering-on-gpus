// Lesson 50's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 50 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer (answer/src/Formats/FormatSupport.cpp), which is linked first, so the answer's
// definitions are what runs. Steps 9's traces need no GPU. Steps 8, 10 and 11's run on this machine's lavapipe
// (llvmpipe, Vulkan 1.4.318) through the framework's own Instance and Device, made with the validation layer on, as the
// tests make theirs: `physical` is the Device's PhysicalHandle().
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <Formats/FormatSupport.hpp>
#include <Resources/Image.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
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
    ib.SetApplicationName("lesson 50 traces").SetValidation(true);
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

// The log, kept in memory while a trace runs: what CheckImageSupport and QueryImageLimits log (nothing, they must).
struct Listen final
{
    std::shared_ptr<MemorySink> sink = std::make_shared<MemorySink>();
    Listen() { Log::Reset(); Log::AddSink(sink); }
    ~Listen() { Log::Reset(); }
    size_t Count() const { return sink->Records().size(); }
};

bool Has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }
std::string Detail(const Result<void>& r) { return r ? std::string("(success)") : r.GetError().Detail(); }

const char* kD16Names = "SAMPLED_IMAGE | DEPTH_STENCIL_ATTACHMENT | BLIT_SRC | BLIT_DST | SAMPLED_IMAGE_FILTER_LINEAR | "
                        "TRANSFER_SRC | TRANSFER_DST | SAMPLED_IMAGE_FILTER_MINMAX | SAMPLED_IMAGE_DEPTH_COMPARISON";
} // namespace

// =====================================================================================================================
// Step 8: a format's features
TRACE(step8_features)
{
    KIT();                                                                       //~
    FormatFeatures d16 = QueryFormatFeatures(physical, VK_FORMAT_D16_UNORM);
        // d16.format VK_FORMAT_D16_UNORM; d16.optimal 0x20001de01, bit 33 among them; d16.linear 0; d16.buffer 0
    CHECK(d16.format == VK_FORMAT_D16_UNORM && d16.optimal == 0x20001de01ull && d16.linear == 0u && d16.buffer == 0u);
    CHECK((d16.optimal & VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_DEPTH_COMPARISON_BIT) != 0u);
    WRONG("read_10", d16.optimal == 0x1de01ull);
    WRONG("no_chain", d16.optimal == 0u);
    VkFormatFeatureFlags2 optimal = TilingFeatures(d16, VK_IMAGE_TILING_OPTIMAL);   // 0x20001de01: d16.optimal
    VkFormatFeatureFlags2 linear = TilingFeatures(d16, VK_IMAGE_TILING_LINEAR);     // 0: d16.linear
    CHECK(optimal == 0x20001de01ull && linear == 0u);
    WRONG("tiling_linear_for_optimal", optimal == 0u);
    std::string names = FormatFeatureNames(optimal);
        // "SAMPLED_IMAGE | DEPTH_STENCIL_ATTACHMENT | BLIT_SRC | BLIT_DST | SAMPLED_IMAGE_FILTER_LINEAR |
        //  TRANSFER_SRC | TRANSFER_DST | SAMPLED_IMAGE_FILTER_MINMAX | SAMPLED_IMAGE_DEPTH_COMPARISON"
    CHECK(names == kD16Names);
}

// Step 8's further cases, and the tiling no set describes
TRACE(byhand_step8_cases)
{
    KIT();
    const FormatFeatures d16 = QueryFormatFeatures(physical, VK_FORMAT_D16_UNORM);
    CHECK(TilingFeatures(d16, VK_IMAGE_TILING_DRM_FORMAT_MODIFIER_EXT) == 0u);
    WRONG("tiling_others_optimal", TilingFeatures(d16, VK_IMAGE_TILING_DRM_FORMAT_MODIFIER_EXT) == 0x20001de01ull);
    CHECK(FormatFeatureNames(0u) == "none");
    CHECK(FormatFeatureNames(VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT | VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT) == "SAMPLED_IMAGE | TRANSFER_DST");
    CHECK(FormatFeatureNames(VK_FORMAT_FEATURE_2_STORAGE_WRITE_WITHOUT_FORMAT_BIT) == "STORAGE_WRITE_WITHOUT_FORMAT");
    CHECK(VK_FORMAT_FEATURE_2_STORAGE_WRITE_WITHOUT_FORMAT_BIT == (VkFormatFeatureFlags2(1) << 32));
    CHECK(VK_FORMAT_FEATURE_2_HOST_IMAGE_TRANSFER_BIT == VkFormatFeatureFlags2(0x400000000000ull));
    CHECK(FormatFeatureNames(VkFormatFeatureFlags2(0x400000000000ull)) == "0x400000000000");
    CHECK(FormatFeatureNames(VK_FORMAT_FEATURE_2_VERTEX_BUFFER_BIT | VkFormatFeatureFlags2(0x400020000000ull)) == "VERTEX_BUFFER | 0x400020000000");
    // By hand: a bit not cleared; no separator; empty not "none"; bit 46 named; the number left out
    WRONG("names_not_cleared", FormatFeatureNames(VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT) == "SAMPLED_IMAGE | 0x1");
    WRONG("names_no_separator", FormatFeatureNames(VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT | VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT) ==
                                    "SAMPLED_IMAGETRANSFER_DST");
    WRONG("names_host_transfer", FormatFeatureNames(VkFormatFeatureFlags2(0x400000000000ull)) == "HOST_IMAGE_TRANSFER");
    WRONG("names_rest_dropped", FormatFeatureNames(VK_FORMAT_FEATURE_2_VERTEX_BUFFER_BIT | VkFormatFeatureFlags2(0x400020000000ull)) ==
                                    "VERTEX_BUFFER" && FormatFeatureNames(VkFormatFeatureFlags2(0x400000000000ull)) == "none");
    // By hand: the 1.0 structure's sets (Step 3's terminal: 0x1de01)
    WRONG("read_10", d16.optimal == 0x1de01ull && FormatFeatureNames(d16.optimal).find("DEPTH_COMPARISON") == std::string::npos);
}

// =====================================================================================================================
// Step 9: what a usage needs, and what a format lacks
TRACE(step9_problems)
{
    VkFormatFeatureFlags2 need = FeaturesForImageUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
        // need: SAMPLED_IMAGE | TRANSFER_DST
    CHECK(need == (VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT));
    ImageDesc desc;                         // 2D, R8G8B8A8_UNORM, OPTIMAL tiling, no usage yet
    CHECK(desc.type == VK_IMAGE_TYPE_2D && desc.format == VK_FORMAT_R8G8B8A8_UNORM && desc.tiling == VK_IMAGE_TILING_OPTIMAL && desc.usage == 0u);
    desc.format = VK_FORMAT_R8G8B8A8_SRGB;
    desc.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT;
    FormatFeatures srgb;                    // linear, optimal and buffer: no features
    CHECK(srgb.linear == 0u && srgb.optimal == 0u && srgb.buffer == 0u);
    srgb.format = VK_FORMAT_R8G8B8A8_SRGB;
    srgb.optimal = VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT;   // optimal: SAMPLED_IMAGE only
    std::vector<std::string> problems = ImageFormatProblems(desc, srgb);
        // problems[0]: "TRANSFER_SRC usage needs the format feature TRANSFER_SRC, which VK_FORMAT_R8G8B8A8_SRGB
        //               with OPTIMAL tiling does not have (VUID-vkCmdCopyImageToBuffer-srcImage-01998)"
        // problems[1]: "STORAGE usage needs the format feature STORAGE_IMAGE, which VK_FORMAT_R8G8B8A8_SRGB
        //               with OPTIMAL tiling does not have (VUID-VkImageViewCreateInfo-usage-02275)"
        // SAMPLED: nothing, the format has SAMPLED_IMAGE
    CHECK(problems.size() == 2u);
    CHECK(problems.size() == 2u && problems[0] == "TRANSFER_SRC usage needs the format feature TRANSFER_SRC, which VK_FORMAT_R8G8B8A8_SRGB "
                                                  "with OPTIMAL tiling does not have (VUID-vkCmdCopyImageToBuffer-srcImage-01998)");
    CHECK(problems.size() == 2u && problems[1] == "STORAGE usage needs the format feature STORAGE_IMAGE, which VK_FORMAT_R8G8B8A8_SRGB "
                                                  "with OPTIMAL tiling does not have (VUID-VkImageViewCreateInfo-usage-02275)");
    WRONG("first_only", problems.size() == 1u && problems[0].find("01998)") != std::string::npos);
}

// Step 9's further cases
TRACE(byhand_step9_cases)
{
    CHECK(FeaturesForImageUsage(0u) == 0u);
    CHECK(FeaturesForImageUsage(VK_IMAGE_USAGE_STORAGE_BIT) == VK_FORMAT_FEATURE_2_STORAGE_IMAGE_BIT);
    CHECK(FeaturesForImageUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT) == VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT);
    CHECK(FeaturesForImageUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT) == VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT);
    CHECK(FeaturesForImageUsage(VK_IMAGE_USAGE_TRANSFER_SRC_BIT) == VK_FORMAT_FEATURE_2_TRANSFER_SRC_BIT);
    CHECK(FeaturesForImageUsage(VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT) == 0u);
    CHECK(FeaturesForImageUsage(VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT) == 0u);
    WRONG("input_as_colour", FeaturesForImageUsage(VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT) == VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT);
    // Linear features only: an OPTIMAL image of it has none; a LINEAR one passes
    ImageDesc sampled;
    sampled.format = VK_FORMAT_R8G8B8_UNORM;
    sampled.usage = VK_IMAGE_USAGE_SAMPLED_BIT;
    FormatFeatures linearOnly;
    linearOnly.format = VK_FORMAT_R8G8B8_UNORM;
    linearOnly.linear = VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT;
    const auto none = ImageFormatProblems(sampled, linearOnly);
    CHECK(none.size() == 1u && none[0] == "VK_FORMAT_R8G8B8_UNORM with OPTIMAL tiling has no features on this device: no image of it can be "
                                          "made (VUID-VkImageCreateInfo-imageCreateMaxMipLevels-02251)");
    WRONG("no_features_check_gone", none.size() == 1u && none[0] == "SAMPLED usage needs the format feature SAMPLED_IMAGE, which "
                                    "VK_FORMAT_R8G8B8_UNORM with OPTIMAL tiling does not have (VUID-VkImageViewCreateInfo-usage-02274)");
    ImageDesc linearImage = sampled;
    linearImage.tiling = VK_IMAGE_TILING_LINEAR;
    CHECK(ImageFormatProblems(linearImage, linearOnly).empty());
    WRONG("always_optimal", ImageFormatProblems(linearImage, linearOnly).size() == 1u &&
                            Has(ImageFormatProblems(linearImage, linearOnly)[0], "VK_FORMAT_R8G8B8_UNORM with LINEAR tiling has no features"));
    // A tiling neither OPTIMAL nor LINEAR is named "another" (the contract's words)
    ImageDesc drmImage = sampled;
    drmImage.tiling = VK_IMAGE_TILING_DRM_FORMAT_MODIFIER_EXT;
    const auto drm = ImageFormatProblems(drmImage, linearOnly);
    CHECK(drm.size() == 1u && Has(drm[0], "VK_FORMAT_R8G8B8_UNORM with another tiling has no features on this device"));
    // Input attachments: either attachment feature will do
    ImageDesc input;
    input.format = VK_FORMAT_D32_SFLOAT;
    input.usage = VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT;
    FormatFeatures depthOnly;
    depthOnly.optimal = VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT;
    CHECK(ImageFormatProblems(input, depthOnly).empty());
    WRONG("input_colour_only", ImageFormatProblems(input, depthOnly).size() == 1u);
    input.format = VK_FORMAT_R8G8B8A8_UNORM;
    FormatFeatures colourOnly;
    colourOnly.optimal = VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT;
    CHECK(ImageFormatProblems(input, colourOnly).empty());
    FormatFeatures sampledOnly;
    sampledOnly.optimal = VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT;
    const auto neither = ImageFormatProblems(input, sampledOnly);
    CHECK(neither.size() == 1u && neither[0] == "INPUT_ATTACHMENT usage needs the format feature COLOR_ATTACHMENT or DEPTH_STENCIL_ATTACHMENT, "
                                                "which VK_FORMAT_R8G8B8A8_UNORM with OPTIMAL tiling does not have (the specification's Format "
                                                "Feature Dependent Usage Flags table)");
    // The six usages each with its VUID, each alone (Step 2's figure), and every feature there: nothing
    struct Case { VkImageUsageFlags usage; VkFormatFeatureFlags2 feature; const char* vuid; };
    const Case cases[] = {
        {VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_FORMAT_FEATURE_2_TRANSFER_SRC_BIT, "VUID-vkCmdCopyImageToBuffer-srcImage-01998)"},
        {VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT, "VUID-vkCmdCopyBufferToImage-dstImage-01997)"},
        {VK_IMAGE_USAGE_SAMPLED_BIT, VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT, "VUID-VkImageViewCreateInfo-usage-02274)"},
        {VK_IMAGE_USAGE_STORAGE_BIT, VK_FORMAT_FEATURE_2_STORAGE_IMAGE_BIT, "VUID-VkImageViewCreateInfo-usage-02275)"},
        {VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT, "VUID-VkImageViewCreateInfo-usage-08931)"},
        {VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT, "VUID-VkImageViewCreateInfo-usage-02277)"},
    };
    const VkFormatFeatureFlags2 every = VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_2_STORAGE_IMAGE_BIT |
                                        VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT | VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT |
                                        VK_FORMAT_FEATURE_2_TRANSFER_SRC_BIT | VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT;
    for (const Case& c : cases)
    {
        ImageDesc d;
        d.usage = c.usage;
        FormatFeatures f;
        f.optimal = every & ~c.feature;
        const auto p = ImageFormatProblems(d, f);
        CHECK(p.size() == 1u && Has(p[0], c.vuid));
        if (c.usage == VK_IMAGE_USAGE_STORAGE_BIT) WRONG("storage_vuid_02274", p.size() == 1u && Has(p[0], "usage-02274)"));
    }
}

// =====================================================================================================================
// Step 10: the limits of a kind of image
TRACE(step10_limits)
{
    KIT();                                                                       //~
    ImageDesc desc;                                     // 2D, R8G8B8A8_UNORM, OPTIMAL tiling, 1 level, 1 layer, 1 sample
    CHECK(desc.mipLevels == 1u && desc.arrayLayers == 1u && desc.samples == VK_SAMPLE_COUNT_1_BIT && desc.flags == 0u);
    desc.extent = {16u, 16u};
    desc.usage = VK_IMAGE_USAGE_SAMPLED_BIT;
    Result<ImageLimits> answer = QueryImageLimits(physical, desc);
        // answer: maxExtent 16384 x 16384 x 1, maxMipLevels 15, maxArrayLayers 2048,
        //         sampleCounts 0x5 (1 and 4), maxResourceSize 4294967295
    CHECK(answer && answer->maxExtent.width == 16384u && answer->maxExtent.height == 16384u && answer->maxExtent.depth == 1u);
    CHECK(answer && answer->maxMipLevels == 15u && answer->maxArrayLayers == 2048u && answer->sampleCounts == 0x5u);
    CHECK(answer && answer->maxResourceSize == 4294967295ull);
    desc.extent.width = 16385u;                         // one texel wider than maxExtent allows
    std::vector<std::string> past = ImageLimitProblems(desc, *answer);
        // past: "the width 16385 is more than this kind of image can have, 16384 (VUID-VkImageCreateInfo-extent-02252)"
    CHECK(past.size() == 1u && past[0] == "the width 16385 is more than this kind of image can have, 16384 (VUID-VkImageCreateInfo-extent-02252)");
    desc.format = VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK;     // no features at all here (Step 1)
    Result<ImageLimits> none = QueryImageLimits(physical, desc);
        // NotSupported: "the device makes no 2D image of VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK with OPTIMAL tiling,
        //   usage SAMPLED and flags 0x0 (vkGetPhysicalDeviceImageFormatProperties2: VK_ERROR_FORMAT_NOT_SUPPORTED)"
    CHECK(!none && none.GetError().Code() == ErrorCode::NotSupported);
    CHECK(!none && none.GetError().Detail() == "the device makes no 2D image of VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK with OPTIMAL tiling, usage "
                                               "SAMPLED and flags 0x0 (vkGetPhysicalDeviceImageFormatProperties2: VK_ERROR_FORMAT_NOT_SUPPORTED)");
    WRONG("refusal_as_failure", !none && none.GetError().Code() == ErrorCode::VulkanCallFailed);
}

// Step 10's further cases: the test's limits, and three kinds of image on the GPU
TRACE(byhand_step10_cases)
{
    ImageLimits limits;
    limits.maxExtent = {64u, 32u, 1u};
    limits.maxMipLevels = 7u;
    limits.maxArrayLayers = 4u;
    limits.sampleCounts = VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_4_BIT;
    ImageDesc fits;
    fits.extent = {64u, 32u};
    fits.mipLevels = 7u;
    fits.arrayLayers = 4u;
    fits.samples = VK_SAMPLE_COUNT_4_BIT;
    CHECK(ImageLimitProblems(fits, limits).empty());
    {
        const auto p = ImageLimitProblems(fits, limits);
        WRONG("equal_refused", p.size() == 5u && Has(p[0], "the width 64 ") && Has(p[1], "the height 32 ") && Has(p[2], "the depth 1 ") &&
                                   Has(p[3], "mipLevels 7 ") && Has(p[4], "arrayLayers 4 "));
    }
    auto one = [&](ImageDesc d, const std::string& text) {
        const auto p = ImageLimitProblems(d, limits);
        return p.size() == 1u && p[0] == text;
    };
    ImageDesc d = fits; d.extent.width = 65u;
    CHECK(one(d, "the width 65 is more than this kind of image can have, 64 (VUID-VkImageCreateInfo-extent-02252)"));
    d = fits; d.extent.height = 33u;
    CHECK(one(d, "the height 33 is more than this kind of image can have, 32 (VUID-VkImageCreateInfo-extent-02253)"));
    d = fits; d.depth = 2u;
    CHECK(one(d, "the depth 2 is more than this kind of image can have, 1 (VUID-VkImageCreateInfo-extent-02254)"));
    d = fits; d.mipLevels = 8u;
    CHECK(one(d, "mipLevels 8 is more than this kind of image can have, 7 (VUID-VkImageCreateInfo-mipLevels-02255)"));
    d = fits; d.arrayLayers = 5u;
    CHECK(one(d, "arrayLayers 5 is more than this kind of image can have, 4 (VUID-VkImageCreateInfo-arrayLayers-02256)"));
    d = fits; d.samples = VK_SAMPLE_COUNT_2_BIT;
    CHECK(one(d, "2 samples is not one of the counts this kind of image can have, 0x5 (VUID-VkImageCreateInfo-samples-02258)"));
    d = fits; d.extent.width = 65u; d.arrayLayers = 5u;
    {
        const auto p = ImageLimitProblems(d, limits);
        CHECK(p.size() == 2u && Has(p[0], "the width 65 ") && Has(p[0], ", 64 (") && Has(p[1], "arrayLayers-02256)"));
    }
    // On the GPU: a LINEAR image's limits, and a cube-compatible image of a format with no features
    KIT();
    ImageDesc linear;
    linear.extent = {16u, 16u};
    linear.usage = VK_IMAGE_USAGE_SAMPLED_BIT;
    linear.tiling = VK_IMAGE_TILING_LINEAR;
    const auto l = QueryImageLimits(physical, linear);
    CHECK(l && l->sampleCounts == 0x1u);
    WRONG("tiling_not_passed", l && l->sampleCounts == 0x5u);
    ImageDesc cube = linear;
    cube.tiling = VK_IMAGE_TILING_OPTIMAL;
    cube.format = VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK;
    cube.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    cube.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
    const auto c = QueryImageLimits(physical, cube);
    CHECK(!c && c.GetError().Detail() == "the device makes no 2D image of VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK with OPTIMAL tiling, usage "
                                         "TRANSFER_DST | SAMPLED and flags 0x10 (vkGetPhysicalDeviceImageFormatProperties2: "
                                         "VK_ERROR_FORMAT_NOT_SUPPORTED)");
    WRONG("flags_decimal", !c && Has(c.GetError().Detail(), "and flags 16 ("));
    // The refusal names a 3D type "3D" (the contract's words)
    ImageDesc deep = cube;
    deep.type = VK_IMAGE_TYPE_3D;
    deep.flags = 0u;
    deep.usage = VK_IMAGE_USAGE_SAMPLED_BIT;
    const auto t = QueryImageLimits(physical, deep);
    CHECK(!t && t.GetError().Detail().rfind("the device makes no 3D image of VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK with OPTIMAL tiling, usage "
                                            "SAMPLED and flags 0x0 (", 0) == 0);
}

// =====================================================================================================================
// Step 11: can this image be made?
TRACE(step11_check)
{
    KIT();                                                                       //~
    Listen log;                                                                  //~
    ImageDesc desc;
    desc.extent = {16u, 16u};
    desc.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    Result<void> yes = CheckImageSupport(physical, desc);   // success: the device can make it
    CHECK(yes);
    WRONG("no_reasons_still_error", !yes && yes.GetError().Detail() == "the image cannot be made on this device: 0 reasons:");
    desc.debugName = "wide";
    desc.extent.width = 65536u;                             // four times maxImageDimension2D, 16384
    Result<void> no = CheckImageSupport(physical, desc);
        // NotSupported: "the image 'wide' cannot be made on this device: 1 reason:\n  the width 65536 is more than
        //   this kind of image can have, 16384 (VUID-VkImageCreateInfo-extent-02252)"
        // nothing is logged
    CHECK(kit->device.Properties().limits.maxImageDimension2D == 16384u);
    CHECK(!no && no.GetError().Code() == ErrorCode::NotSupported);
    CHECK(Detail(no) == "the image 'wide' cannot be made on this device: 1 reason:\n  the width 65536 is more than this kind of image can "
                        "have, 16384 (VUID-VkImageCreateInfo-extent-02252)");
    CHECK(log.Count() == 0u);
    WRONG("limit_problems_ignored", yes && no);
    WRONG("no_debug_name", Detail(no).rfind("the image cannot be made on this device: 1 reason:", 0) == 0);
    WRONG("no_count", Detail(no).rfind("the image 'wide' cannot be made on this device: reasons:", 0) == 0);
    WRONG("refusal_logged", log.Count() == 1u);
}

// Step 11's further cases: a refusal by the features, one by the query, two reasons
TRACE(byhand_step11_cases)
{
    KIT();
    Listen log;
    ImageDesc storage;
    storage.extent = {16u, 16u};
    storage.format = VK_FORMAT_R8G8B8A8_SRGB;
    storage.usage = VK_IMAGE_USAGE_STORAGE_BIT;
    const auto s = CheckImageSupport(physical, storage);
    CHECK(Detail(s) == "the image cannot be made on this device: 1 reason:\n  STORAGE usage needs the format feature STORAGE_IMAGE, which "
                       "VK_FORMAT_R8G8B8A8_SRGB with OPTIMAL tiling does not have (VUID-VkImageViewCreateInfo-usage-02275)");
    std::printf("  step 11 by hand, limits always asked: %s\n", Detail(s).c_str());
    WRONG("limits_always_asked", Detail(s) == "the image cannot be made on this device: 2 reasons:\n  STORAGE usage needs the format feature "
                                 "STORAGE_IMAGE, which VK_FORMAT_R8G8B8A8_SRGB with OPTIMAL tiling does not have "
                                 "(VUID-VkImageViewCreateInfo-usage-02275)\n  the device makes no 2D image of VK_FORMAT_R8G8B8A8_SRGB with "
                                 "OPTIMAL tiling, usage STORAGE and flags 0x0 (vkGetPhysicalDeviceImageFormatProperties2: "
                                 "VK_ERROR_FORMAT_NOT_SUPPORTED) (VUID-VkImageCreateInfo-imageCreateMaxMipLevels-02251)");
    ImageDesc line;
    line.type = VK_IMAGE_TYPE_1D;
    line.extent = {16u, 1u};
    line.format = VK_FORMAT_BC1_RGB_UNORM_BLOCK;
    line.usage = VK_IMAGE_USAGE_SAMPLED_BIT;
    const auto b = CheckImageSupport(physical, line);
    CHECK(Detail(b) == "the image cannot be made on this device: 1 reason:\n  the device makes no 1D image of VK_FORMAT_BC1_RGB_UNORM_BLOCK "
                       "with OPTIMAL tiling, usage SAMPLED and flags 0x0 (vkGetPhysicalDeviceImageFormatProperties2: "
                       "VK_ERROR_FORMAT_NOT_SUPPORTED) (VUID-VkImageCreateInfo-imageCreateMaxMipLevels-02251)");
    WRONG("refusal_not_a_reason", b);
    ImageDesc both;
    both.extent = {65536u, 16u};
    both.arrayLayers = 4096u;
    both.usage = VK_IMAGE_USAGE_SAMPLED_BIT;
    both.debugName = "wide";
    const auto w = CheckImageSupport(physical, both);
    CHECK(Detail(w) == "the image 'wide' cannot be made on this device: 2 reasons:\n  the width 65536 is more than this kind of image can "
                       "have, 16384 (VUID-VkImageCreateInfo-extent-02252)\n  arrayLayers 4096 is more than this kind of image can have, 2048 "
                       "(VUID-VkImageCreateInfo-arrayLayers-02256)");
    CHECK(log.Count() == 0u);
}
