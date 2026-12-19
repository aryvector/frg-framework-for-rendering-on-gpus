// Lesson 45's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 45 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer (answer/src). The byhand_ traces check the By-hand answers and the further cases. The GPU
// traces run on the course's GPU (lavapipe), through FRG's own Instance and Device, with the validation layer on and
// FRG's own messenger, which logs what the layer reports and lets the call go on (an app's messenger). The shaders are
// the measurement's (renders/glsl), compiled by FRG at run time.
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Core/VkNames.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Rasterizer/Multisample.hpp>
#include "trace_support.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Pipelines;
using namespace FRG::Rasterizer;

static const std::string kGlsl = FRGP_REPO "/reference/lessons/45/renders/glsl/";

// Every message the layer sent since the last call, through FRG's log (category "Validation").
static std::shared_ptr<MemorySink>& Sink()
{
    static std::shared_ptr<MemorySink> s = [] { auto m = std::make_shared<MemorySink>(); Log::AddSink(m); return m; }();
    return s;
}
static std::string Reported()
{
    std::string all;
    for (const auto& r : Sink()->Records())
        if (r.category == "Validation") all += r.message + "\n";
    Sink()->Clear();
    return all;
}
static bool Has(const std::string& text, const char* part) { return text.find(part) != std::string::npos; }
static bool Has(const std::vector<std::string>& m, const char* part)
{
    for (const auto& s : m) if (Has(s, part)) return true;
    return false;
}

static Instance& TheInstance()
{
    static Instance instance = [] {
        Sink();
        auto made = InstanceBuilder().SetApplicationName("lesson 45 traces").SetValidation(true).Build();
        if (!made) { std::printf("no instance: %s\n", made.GetError().Detail().c_str()); std::exit(2); }
        return std::move(made).Value();
    }();
    return instance;
}
static Device MakeDevice(bool sampleRate, bool alphaToOne)
{
    DeviceBuilder b;
    b.SetPresentRequired(false).SetSampleRateShading(sampleRate).SetAlphaToOne(alphaToOne);
    auto made = b.Build(TheInstance());
    if (!made) { std::printf("no device: %s\n", made.GetError().Detail().c_str()); std::exit(2); }
    return std::move(made).Value();
}
// A device made with neither feature: the course's GPU as a program gets it from DeviceBuilder by default.
static Device& Plain() { static Device d = MakeDevice(false, false); return d; }
// The measurement's pipeline: a vec4 position a vertex, one RGBA8 colour attachment, 4 samples, both faces drawn.
static GraphicsPipelineBuilder Pipe(const char* frag)
{
    GraphicsPipelineBuilder b;
    b.AddShader(std::filesystem::path(kGlsl + "pos4.vert")).AddShader(std::filesystem::path(kGlsl + frag))
     .AddVertexBinding(0u, 16u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32A32_SFLOAT, 0u).SetCullMode(CullMode::None)
     .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM, BlendMode::Opaque).SetSampleCount(VK_SAMPLE_COUNT_4_BIT);
    return b;
}

// =====================================================================================================================
// Step 9: two setters and two rows
TRACE(step9)
{
    const Instance& instance = TheInstance();                                     //~
    DeviceBuilder builder;                   // sampleRateShading false, alphaToOne false
    CHECK(!builder.Desc().features.sampleRateShading && !builder.Desc().features.alphaToOne);
    builder.SetPresentRequired(false);       // no window here: no queue family needs to present (Lesson 10, Step 28)
    builder.SetSampleRateShading(true);      // sampleRateShading true
    CHECK(builder.Desc().features.sampleRateShading && !builder.Desc().features.alphaToOne);
    builder.SetAlphaToOne(true);             // alphaToOne true
    CHECK(builder.Desc().features.alphaToOne);
    WRONG("alpha_setter_nothing", !builder.Desc().features.alphaToOne && builder.Desc().features.sampleRateShading);
    Device device = builder.Build(instance).Value();
                                             // EnabledFeatures(): sampleRateShading true, alphaToOne true
    CHECK(device.EnabledFeatures().sampleRateShading && device.EnabledFeatures().alphaToOne);
    WRONG("row_left_out", !device.EnabledFeatures().sampleRateShading && device.EnabledFeatures().alphaToOne);
    WRONG("name_misspelt", device.EnabledFeatures().sampleRateShading && device.EnabledFeatures().alphaToOne);
    WRONG("alpha_setter_nothing", !device.EnabledFeatures().alphaToOne && device.EnabledFeatures().sampleRateShading);
}
TRACE(byhand_step9)
{
    // the row left out: the gl_SampleID shader of Step 3 on a device made with SetSampleRateShading(true)
    Device device = MakeDevice(true, false);
    Reported();
    auto p = Pipe("sampleid.frag").Build(device);
    const std::string said = Reported();
    CHECK(device.EnabledFeatures().sampleRateShading && p && said.empty());
    WRONG("row_left_out", !device.EnabledFeatures().sampleRateShading && Has(said, "VUID-VkShaderModuleCreateInfo-pCode-08740"));
    // the course's GPU offers both features, so no refusal ever prints a row's name
    VkPhysicalDeviceFeatures offered{};
    vkGetPhysicalDeviceFeatures(device.PhysicalHandle(), &offered);
    CHECK(offered.sampleRateShading == VK_TRUE && offered.alphaToOne == VK_TRUE);
    // both off unless asked for
    CHECK(!Plain().EnabledFeatures().sampleRateShading && !Plain().EnabledFeatures().alphaToOne);
    // SetAlphaToOne(true) alone: sampleRateShading stays off (Test45Multisample.cpp, the alphaToOne test)
    Device alone = MakeDevice(false, true);
    CHECK(alone.EnabledFeatures().alphaToOne && !alone.EnabledFeatures().sampleRateShading);
    WRONG("alpha_sets_both", alone.EnabledFeatures().alphaToOne && alone.EnabledFeatures().sampleRateShading);
}

// =====================================================================================================================
// Step 10: the two rules in MissingDeviceFeatures
TRACE(step10)
{
    DeviceFeatures none;                                // a device with no feature enabled
    GraphicsPipelineBuilder b;
    b.SetSampleShading(true, 1.0f);                     // sample shading on: one run a sample
    std::vector<std::string> missing = MissingDeviceFeatures(b.Desc(), none);
                                                        // missing: one message, "sample shading needs the
                                                        // sampleRateShading feature: DeviceBuilder::SetSampleRateShading(true)"
    CHECK(missing.size() == 1u && missing[0] == "sample shading needs the sampleRateShading feature: DeviceBuilder::SetSampleRateShading(true)");
    WRONG("shading_unchecked", missing.empty());
    b.SetAlphaToOne(true);                              // alpha to one on as well
    std::vector<std::string> both = MissingDeviceFeatures(b.Desc(), none);
                                                        // both: two messages, that one, then "alpha to one needs the
                                                        // alphaToOne feature: DeviceBuilder::SetAlphaToOne(true)"
    CHECK(both.size() == 2u && both[0] == missing[0] && both[1] == "alpha to one needs the alphaToOne feature: DeviceBuilder::SetAlphaToOne(true)");
    WRONG("alpha_else", both.size() == 1u && Has(both, "sampleRateShading"));
}
TRACE(byhand_step10)
{
    DeviceFeatures none, on;
    on.sampleRateShading = on.alphaToOne = true;
    GraphicsPipelineBuilder b;
    b.SetSampleShading(true, 1.0f).SetAlphaToOne(true);
    CHECK(MissingDeviceFeatures(b.Desc(), on).empty());
    GraphicsPipelineBuilder off;
    off.SetSampleShading(false).SetAlphaToOne(false);
    CHECK(MissingDeviceFeatures(off.Desc(), none).empty());
    GraphicsPipelineBuilder four;
    four.SetSampleCount(VK_SAMPLE_COUNT_4_BIT);
    CHECK(MissingDeviceFeatures(four.Desc(), none).empty());
    // Build, on a device made without the feature: refused before any Vulkan call
    Reported();
    auto p = Pipe("white.frag").SetSampleShading(true, 1.0f).Build(Plain());
    const std::string said = Reported();
    CHECK(!p && p.GetError().Code() == ErrorCode::FeatureUnsupported && Has(p.GetError().Detail(), "SetSampleRateShading") && said.empty());
    // the rule left out: Build hands the pipeline to vkCreateGraphicsPipelines, and the layer reports 00784 there
    WRONG("shading_unchecked", Has(said, "VUID-VkPipelineMultisampleStateCreateInfo-sampleShadingEnable-00784"));
}

// =====================================================================================================================
// Step 11: the limits
TRACE(step11)
{
    Device& device = Plain();                                                     //~
    MultisampleLimits limits = ReadMultisampleLimits(device.PhysicalHandle());
        // limits: color, depth and stencil 0x5 (1 and 4); integerColor 0x1 (1);
        //   depthResolveModes and stencilResolveModes SAMPLE_ZERO; independentResolveNone and independentResolve false
    CHECK(limits.color == 0x5u && limits.depth == 0x5u && limits.stencil == 0x5u && limits.integerColor == 0x1u);
    CHECK(limits.depthResolveModes == VK_RESOLVE_MODE_SAMPLE_ZERO_BIT && limits.stencilResolveModes == VK_RESOLVE_MODE_SAMPLE_ZERO_BIT);
    CHECK(!limits.independentResolveNone && !limits.independentResolve);
    CHECK(limits.color == device.Properties().limits.framebufferColorSampleCounts);
    WRONG("not_chained", limits.color == 0x5u && limits.integerColor == 0u && limits.depthResolveModes == 0u && limits.stencilResolveModes == 0u);
    WRONG("depth_from_colour", limits.depth == 0x5u);
    WRONG("integer_from_colour", limits.integerColor == 0x5u);
    WRONG("independent_swapped", !limits.independentResolveNone);
}

// =====================================================================================================================
// Step 12: the highest count, the common counts, integer formats
TRACE(step12)
{
    const VkSampleCountFlags oneFour = VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_4_BIT;   // 0x5: 1 and 4 allowed
    VkSampleCountFlagBits most = HighestSampleCount(oneFour, VK_SAMPLE_COUNT_8_BIT);     // most: 4, the highest not above 8
    CHECK(most == VK_SAMPLE_COUNT_4_BIT);
    const VkSampleCountFlags upToEight = 0xFu;                                           // 1, 2, 4 and 8 allowed
    const VkSampleCountFlags each[] = {upToEight, oneFour, upToEight};
    VkSampleCountFlags common = CommonSampleCounts(each);                                // common: 0x5, what all three allow
    CHECK(common == 0x5u);
    WRONG("common_union", common == 0xFu);
    WRONG("common_last", common == 0xFu);
    WRONG("common_or", common == ~VkSampleCountFlags{0u});
    bool integer = IsIntegerColorFormat(VK_FORMAT_A2B10G10R10_UINT_PACK32);              // integer: true, _UINT before _PACK32
    CHECK(integer);
    WRONG("pack_not_cut", !integer);
    bool stencil = IsIntegerColorFormat(VK_FORMAT_S8_UINT);                              // stencil: false, a stencil format
    CHECK(!stencil);
    WRONG("stencil_not_excluded", stencil);
}
TRACE(byhand_step12)
{
    const VkSampleCountFlags oneFour = VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_4_BIT;
    CHECK(HighestSampleCount(oneFour, VK_SAMPLE_COUNT_2_BIT) == VK_SAMPLE_COUNT_1_BIT);
    WRONG("zero_when_none", HighestSampleCount(oneFour, VK_SAMPLE_COUNT_2_BIT) == VkSampleCountFlagBits(0));
    WRONG("at_most_ignored", HighestSampleCount(oneFour, VK_SAMPLE_COUNT_2_BIT) == VK_SAMPLE_COUNT_4_BIT);
    CHECK(HighestSampleCount(0u, VK_SAMPLE_COUNT_4_BIT) == VK_SAMPLE_COUNT_1_BIT);
    CHECK(HighestSampleCount(0x7Fu, VK_SAMPLE_COUNT_8_BIT) == VK_SAMPLE_COUNT_8_BIT);
    WRONG("at_most_ignored", HighestSampleCount(0x7Fu, VK_SAMPLE_COUNT_8_BIT) == VK_SAMPLE_COUNT_64_BIT);
    CHECK(HighestSampleCount(VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_16_BIT, VK_SAMPLE_COUNT_8_BIT) == VK_SAMPLE_COUNT_1_BIT);
    // "at most" includes the count itself; the top bit, 64, is a count too; at most 1 is 1
    CHECK(HighestSampleCount(oneFour, VK_SAMPLE_COUNT_4_BIT) == VK_SAMPLE_COUNT_4_BIT);
    WRONG("at_most_excluded", HighestSampleCount(oneFour, VK_SAMPLE_COUNT_4_BIT) == VK_SAMPLE_COUNT_1_BIT);
    CHECK(HighestSampleCount(0x7Fu, VK_SAMPLE_COUNT_64_BIT) == VK_SAMPLE_COUNT_64_BIT);
    WRONG("start_at_32", HighestSampleCount(0x7Fu, VK_SAMPLE_COUNT_64_BIT) == VK_SAMPLE_COUNT_32_BIT);
    CHECK(HighestSampleCount(oneFour, VK_SAMPLE_COUNT_1_BIT) == VK_SAMPLE_COUNT_1_BIT);
    CHECK(CommonSampleCounts(std::span<const VkSampleCountFlags>{}) == ~VkSampleCountFlags{0u});
    const VkSampleCountFlags apart[] = {VK_SAMPLE_COUNT_2_BIT, VK_SAMPLE_COUNT_4_BIT};
    CHECK(CommonSampleCounts(apart) == 0u);
    WRONG("common_union", CommonSampleCounts(apart) == 0x6u);
    CHECK(IsIntegerColorFormat(VK_FORMAT_R32_UINT) && IsIntegerColorFormat(VK_FORMAT_R64_SINT));
    CHECK(!IsIntegerColorFormat(VK_FORMAT_R8G8B8A8_UNORM) && !IsIntegerColorFormat(VK_FORMAT_D24_UNORM_S8_UINT));
    WRONG("stencil_not_excluded", IsIntegerColorFormat(VK_FORMAT_D24_UNORM_S8_UINT));
    CHECK(!IsIntegerColorFormat(VK_FORMAT_BC1_RGB_UNORM_BLOCK) && !IsIntegerColorFormat(VK_FORMAT_UNDEFINED));
}

// =====================================================================================================================
// Step 13: one format's counts, and the choice
TRACE(step13)
{
    Device& device = Plain();                                                     //~
    VkPhysicalDevice gpu = device.PhysicalHandle();
    Result<VkSampleCountFlags> rgba = ImageSampleCounts(gpu, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
                                   // rgba: 0x5, 1 and 4
    CHECK(rgba && *rgba == 0x5u);
    Result<VkSampleCountFlags> asDepth = ImageSampleCounts(gpu, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);
                                   // asDepth: NotSupported, "the device cannot make an optimal 2D image
                                   // of VK_FORMAT_R8G8B8A8_UNORM with that usage"
    CHECK(!asDepth && asDepth.GetError().Code() == ErrorCode::NotSupported &&
          asDepth.GetError().Detail() == "the device cannot make an optimal 2D image of VK_FORMAT_R8G8B8A8_UNORM with that usage");
    WRONG("not_told_apart", !asDepth && asDepth.GetError().Code() == ErrorCode::VulkanCallFailed);
    const VkFormat both[] = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_D32_SFLOAT};
    Result<VkSampleCountFlagBits> chosen = ChooseSampleCount(gpu, both, VK_SAMPLE_COUNT_8_BIT);
                                   // chosen: 4, the highest both allow that is not above 8
    CHECK(chosen && *chosen == VK_SAMPLE_COUNT_4_BIT);
    WRONG("colour_always", !chosen && chosen.GetError().Code() == ErrorCode::NotSupported && Has(chosen.GetError().Detail(), "VK_FORMAT_D32_SFLOAT"));
}
TRACE(byhand_step13)
{
    const VkPhysicalDevice gpu = Plain().PhysicalHandle();
    Sink()->Clear();
    const VkFormat both[] = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_D32_SFLOAT};
    auto two = ChooseSampleCount(gpu, both, VK_SAMPLE_COUNT_2_BIT);
    CHECK(two && *two == VK_SAMPLE_COUNT_1_BIT);
    WRONG("wanted_ignored", two && *two == VK_SAMPLE_COUNT_4_BIT);
    auto none = ChooseSampleCount(gpu, std::span<const VkFormat>{}, VK_SAMPLE_COUNT_4_BIT);
    CHECK(!none && none.GetError().Code() == ErrorCode::InvalidArgument && none.GetError().Detail() == "no attachments to choose a sample count for");
    WRONG("empty_not_refused", none && *none == VK_SAMPLE_COUNT_4_BIT);
    const VkFormat stencil[] = {VK_FORMAT_S8_UINT};
    auto s8 = ChooseSampleCount(gpu, stencil, VK_SAMPLE_COUNT_4_BIT);
    CHECK(s8 && *s8 == VK_SAMPLE_COUNT_4_BIT);
    WRONG("depth_only", !s8 && s8.GetError().Code() == ErrorCode::NotSupported && Has(s8.GetError().Detail(), "VK_FORMAT_S8_UINT"));
    const VkFormat compressed[] = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_BC1_RGB_UNORM_BLOCK};
    auto bc1 = ChooseSampleCount(gpu, compressed, VK_SAMPLE_COUNT_4_BIT);
    CHECK(!bc1 && bc1.GetError().Code() == ErrorCode::NotSupported && Has(bc1.GetError().Detail(), "VK_FORMAT_BC1_RGB_UNORM_BLOCK"));
    WRONG("skip_refused", bc1 && *bc1 == VK_SAMPLE_COUNT_4_BIT);
    auto uint = ImageSampleCounts(gpu, VK_FORMAT_R32_UINT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
    CHECK(uint && *uint == 0x5u);
    // neither function logs anything, and the layer says nothing: no log record at all, of any category
    CHECK(Sink()->Records().empty());
    WRONG("logs_counts", !Sink()->Records().empty());
}

// =====================================================================================================================
// Step 14: the resolve rules
TRACE(step14)
{
    MultisampleLimits limits;                                                // every count and mode 0
    limits.depthResolveModes = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT | VK_RESOLVE_MODE_MIN_BIT;   // depth: SAMPLE_ZERO or MIN
    limits.stencilResolveModes = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT;            // stencil: SAMPLE_ZERO only
    ResolveDesc good{VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_4_BIT, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_1_BIT,
                     VK_RESOLVE_MODE_AVERAGE_BIT};
    std::vector<std::string> fine = ResolveProblems(good, limits);           // fine: empty
    CHECK(fine.empty());
    ResolveDesc ids{VK_FORMAT_R32_UINT, VK_SAMPLE_COUNT_4_BIT, VK_FORMAT_R32_UINT, VK_SAMPLE_COUNT_1_BIT,
                    VK_RESOLVE_MODE_AVERAGE_BIT};
    std::vector<std::string> averaged = ResolveProblems(ids, limits);
        // averaged: one message, "an integer colour format is resolved with SAMPLE_ZERO, not AVERAGE
        // (VUID-VkRenderingAttachmentInfo-imageView-06130)"
    CHECK(averaged.size() == 1u && averaged[0] == "an integer colour format is resolved with SAMPLE_ZERO, not AVERAGE (VUID-VkRenderingAttachmentInfo-imageView-06130)");
    WRONG("integer_average_allowed", averaged.empty());
}
TRACE(byhand_step14)
{
    MultisampleLimits limits;
    limits.depthResolveModes = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT | VK_RESOLVE_MODE_MIN_BIT;
    limits.stencilResolveModes = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT;
    const auto x1 = VK_SAMPLE_COUNT_1_BIT, x4 = VK_SAMPLE_COUNT_4_BIT;
    auto P = [&](VkFormat f, VkSampleCountFlagBits s, VkFormat rf, VkSampleCountFlagBits rs, VkResolveModeFlagBits m) {
        return ResolveProblems(ResolveDesc{f, s, rf, rs, m}, limits);
    };
    // NONE, with three other rules broken: nothing
    const auto none = P(VK_FORMAT_R8G8B8A8_UNORM, x1, VK_FORMAT_R8G8B8A8_SRGB, x4, VK_RESOLVE_MODE_NONE);
    CHECK(none.empty());
    WRONG("none_not_exempt", none.size() == 4u && Has(none, "06861") && Has(none, "06864") && Has(none, "06865") &&
                             Has(none, "a colour format that is not integer is resolved with AVERAGE, not NONE"));
    // the same with SAMPLE_ZERO: four messages, in order
    const auto many = P(VK_FORMAT_R8G8B8A8_UNORM, x1, VK_FORMAT_R8G8B8A8_SRGB, x4, VK_RESOLVE_MODE_SAMPLE_ZERO_BIT);
    CHECK(many.size() == 4u);
    if (many.size() == 4u) {
        CHECK(many[0] == "the attachment has 1 sample, so there is nothing to resolve (VUID-VkRenderingAttachmentInfo-imageView-06861)");
        CHECK(many[1] == "the image resolved into has 4 samples; it must have 1 (VUID-VkRenderingAttachmentInfo-imageView-06864)");
        CHECK(many[2] == "the attachment is VK_FORMAT_R8G8B8A8_UNORM and the image resolved into is VK_FORMAT_R8G8B8A8_SRGB; they must be the same (VUID-VkRenderingAttachmentInfo-imageView-06865)");
        CHECK(many[3] == "a colour format that is not integer is resolved with AVERAGE, not SAMPLE_ZERO (VUID-VkRenderingAttachmentInfo-imageView-06129)");
    }
    CHECK(P(VK_FORMAT_R32_UINT, x4, VK_FORMAT_R32_UINT, x1, VK_RESOLVE_MODE_SAMPLE_ZERO_BIT).empty());
    const auto avg = P(VK_FORMAT_D32_SFLOAT, x4, VK_FORMAT_D32_SFLOAT, x1, VK_RESOLVE_MODE_AVERAGE_BIT);
    CHECK(avg.size() == 1u && avg[0] == "the device cannot resolve depth with AVERAGE: it is not in supportedDepthResolveModes (VUID-VkRenderingInfo-pDepthAttachment-06102)");
    CHECK(P(VK_FORMAT_D32_SFLOAT, x4, VK_FORMAT_D32_SFLOAT, x1, VK_RESOLVE_MODE_MIN_BIT).empty());
    const auto dsMin = P(VK_FORMAT_D24_UNORM_S8_UINT, x4, VK_FORMAT_D24_UNORM_S8_UINT, x1, VK_RESOLVE_MODE_MIN_BIT);
    CHECK(dsMin.size() == 1u && dsMin[0] == "the device cannot resolve stencil with MIN: it is not in supportedStencilResolveModes (VUID-VkRenderingInfo-pStencilAttachment-06103)");
    WRONG("stencil_against_depth", dsMin.empty());
    WRONG("min_named_max", dsMin.size() == 1u && dsMin[0] == "the device cannot resolve stencil with MAX: it is not in supportedStencilResolveModes (VUID-VkRenderingInfo-pStencilAttachment-06103)");
    const auto dsMax = P(VK_FORMAT_D24_UNORM_S8_UINT, x4, VK_FORMAT_D24_UNORM_S8_UINT, x1, VK_RESOLVE_MODE_MAX_BIT);
    CHECK(dsMax.size() == 2u && Has(dsMax, "06102") && dsMax[0].find("06102") != std::string::npos && dsMax[1].find("06103") != std::string::npos);
    WRONG("depth_only_format", dsMax.size() == 1u && Has(dsMax, "06103"));
    // a mode no switch case names
    const auto odd = P(VK_FORMAT_R8G8B8A8_UNORM, x4, VK_FORMAT_R8G8B8A8_UNORM, x1, VkResolveModeFlagBits(0x40));
    CHECK(odd.size() == 1u && Has(odd, "resolved with AVERAGE, not an unknown mode"));
}

// =====================================================================================================================
// Step 15: the attachments
TRACE(step15)
{
    VkImageView multisampled = reinterpret_cast<VkImageView>(uintptr_t(0x10));   // a made-up handle: only copied here
    VkImageView resolved = reinterpret_cast<VkImageView>(uintptr_t(0x20));       // another
    VkClearColorValue black{};                                                    // 0, 0, 0, 0
    VkRenderingAttachmentInfo colour = MakeResolvingColorAttachment(multisampled, resolved, black);
        // colour: imageView 0x10, resolveImageView 0x20, both layouts COLOR_ATTACHMENT_OPTIMAL,
        //   resolveMode AVERAGE, loadOp CLEAR to black, storeOp DONT_CARE
    CHECK(colour.sType == VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO && colour.pNext == nullptr);
    CHECK(colour.imageView == multisampled && colour.resolveImageView == resolved);
    CHECK(colour.imageLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL && colour.resolveImageLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    CHECK(colour.resolveMode == VK_RESOLVE_MODE_AVERAGE_BIT && colour.loadOp == VK_ATTACHMENT_LOAD_OP_CLEAR);
    CHECK(colour.storeOp == VK_ATTACHMENT_STORE_OP_DONT_CARE);
    CHECK(colour.clearValue.color.float32[0] == 0.0f && colour.clearValue.color.float32[1] == 0.0f &&
          colour.clearValue.color.float32[2] == 0.0f && colour.clearValue.color.float32[3] == 0.0f);
    WRONG("views_swapped", colour.imageView == resolved && colour.resolveImageView == multisampled);
    WRONG("store_kept", colour.storeOp == VK_ATTACHMENT_STORE_OP_STORE);
    VkRenderingAttachmentInfo depth = MakeResolvingDepthAttachment(multisampled, resolved, 1.0f);
        // depth: the same two views, both layouts DEPTH_ATTACHMENT_OPTIMAL, resolveMode SAMPLE_ZERO,
        //   loadOp CLEAR to depth 1 and stencil 0, storeOp DONT_CARE
    CHECK(depth.sType == VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO && depth.pNext == nullptr);
    CHECK(depth.imageView == multisampled && depth.resolveImageView == resolved);
    CHECK(depth.imageLayout == VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL && depth.resolveImageLayout == VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
    CHECK(depth.resolveMode == VK_RESOLVE_MODE_SAMPLE_ZERO_BIT && depth.loadOp == VK_ATTACHMENT_LOAD_OP_CLEAR);
    CHECK(depth.storeOp == VK_ATTACHMENT_STORE_OP_DONT_CARE);
    CHECK(depth.clearValue.depthStencil.depth == 1.0f && depth.clearValue.depthStencil.stencil == 0u);
}
TRACE(byhand_step15)
{
    const VkImageView a = reinterpret_cast<VkImageView>(uintptr_t(0x10)), b = reinterpret_cast<VkImageView>(uintptr_t(0x20));
    VkClearColorValue clear{};
    clear.float32[0] = 0.25f; clear.float32[3] = 1.0f;
    const VkRenderingAttachmentInfo c = MakeResolvingColorAttachment(a, b, clear, VK_RESOLVE_MODE_SAMPLE_ZERO_BIT);
    CHECK(c.resolveMode == VK_RESOLVE_MODE_SAMPLE_ZERO_BIT && c.clearValue.color.float32[0] == 0.25f && c.clearValue.color.float32[1] == 0.0f &&
          c.clearValue.color.float32[2] == 0.0f && c.clearValue.color.float32[3] == 1.0f);
    WRONG("mode_ignored", c.resolveMode == VK_RESOLVE_MODE_AVERAGE_BIT);
    CHECK(MakeResolvingDepthAttachment(a, b, 0.5f, VK_RESOLVE_MODE_MIN_BIT).resolveMode == VK_RESOLVE_MODE_MIN_BIT);
    // every other field zero
    CHECK(c.resolveImageLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL && c.pNext == nullptr);
}
