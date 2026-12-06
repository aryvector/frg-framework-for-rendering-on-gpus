// Lesson 24's traces, each with a check for every state its comments claim (frgtools/traces.py 24 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson answer's own files (answer/src), which traces.py links first.
// The GPU traces (Steps 9 and 10, Step 14's limits) run on this machine's lavapipe with validation layer 1.4.357,
// through the engine's own Instance and Device, under FRG's own messenger (no StopReportedCalls): none of their
// results depends on a messenger, since no call they make is reported (Step 10's Build refuses before any Vulkan call).
#include <Core/Log.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Rasterizer/Clipping.hpp>
#include <vulkan/vulkan.h>
#include "/home/you/gpud-course/frg/tests/Test24Spirv.hpp"
#include "trace_support.hpp"

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <span>
#include <string>
#include <utility>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Pipelines;
using namespace FRG::Rasterizer;
using namespace FRG::Shaders;

static bool Near(float a, float b, float e = 1e-3f) { return std::fabs(a - b) <= e; }
static bool At(const ClipPosition& p, float x, float y, float z, float w, float e = 1e-3f)
{
    return Near(p.x, x, e) && Near(p.y, y, e) && Near(p.z, z, e) && Near(p.w, w, e);
}
static bool Has(const std::vector<std::string>& m, const char* t)
{
    for (const auto& s : m) if (s.find(t) != std::string::npos) return true;
    return false;
}
static bool HasAt(const std::vector<ClipPosition>& v, float x, float y, float z, float w)
{
    for (const auto& p : v) if (At(p, x, y, z, w)) return true;
    return false;
}
// Whether segments p1-p2 and q1-q2 (x, y only) cross each other.
static bool Cross(const ClipPosition& p1, const ClipPosition& p2, const ClipPosition& q1, const ClipPosition& q2)
{
    auto side = [](const ClipPosition& a, const ClipPosition& b, const ClipPosition& c) {
        return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); };
    return side(p1, p2, q1) * side(p1, p2, q2) < 0.f && side(q1, q2, p1) * side(q1, q2, p2) < 0.f;
}

// A stand-in for the loader's vkCreateDevice (as Lesson 16's traces do for other calls): it keeps the three features
// the device is really made with, from the VkPhysicalDeviceFeatures2 on the chain or pEnabledFeatures, then calls the
// real one: the Vulkan loader's (vulkan-1.dll's) export of that name, found with GetProcAddress.
struct Handed
{
    bool depthClamp = false, shaderClipDistance = false, shaderCullDistance = false;
};
static Handed handed;
extern "C" VKAPI_ATTR VkResult VKAPI_CALL vkCreateDevice(VkPhysicalDevice physical, const VkDeviceCreateInfo* info,
                                                         const VkAllocationCallbacks* allocator, VkDevice* device)
{
    static const auto real = reinterpret_cast<PFN_vkCreateDevice>(GetProcAddress(GetModuleHandleA("vulkan-1.dll"), "vkCreateDevice"));
    handed = Handed{};
    const VkPhysicalDeviceFeatures* f = info->pEnabledFeatures;
    for (auto* n = static_cast<const VkBaseInStructure*>(info->pNext); n; n = n->pNext)
        if (n->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2) f = &reinterpret_cast<const VkPhysicalDeviceFeatures2*>(n)->features;
    if (f) handed = Handed{f->depthClamp == VK_TRUE, f->shaderClipDistance == VK_TRUE, f->shaderCullDistance == VK_TRUE};
    return real(physical, info, allocator, device);
}

// The tests' StopReportedCalls (frg/tests/GpuDevice.hpp), copied: a messenger that answers VK_TRUE to every error the
// validation layer reports, so the call stops in the layer. With it a trace runs as the tests do.
static std::string lastReport;   // the VUID of the last error StopCalls saw
struct StopCalls
{
    VkInstance instance{VK_NULL_HANDLE};
    VkDebugUtilsMessengerEXT messenger{VK_NULL_HANDLE};
    PFN_vkDestroyDebugUtilsMessengerEXT destroy{nullptr};
    explicit StopCalls(VkInstance i) : instance{i}
    {
        const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(i, "vkCreateDebugUtilsMessengerEXT"));
        destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(i, "vkDestroyDebugUtilsMessengerEXT"));
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        mi.pfnUserCallback = [](VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT,
                                const VkDebugUtilsMessengerCallbackDataEXT* d, void*) -> VkBool32 {
            lastReport = d->pMessageIdName ? d->pMessageIdName : "";
            return VK_TRUE; };
        if (!create || create(i, &mi, nullptr, &messenger) != VK_SUCCESS) { std::printf("no stop messenger\n"); std::exit(2); }
    }
    ~StopCalls() { destroy(instance, messenger, nullptr); }
};

// The tests' White(): a pipeline drawing white, a vec4 position (and, for the distance shaders, a float at offset 16).
static GraphicsPipelineBuilder White(std::span<const uint32_t> vertex, bool distance)
{
    GraphicsPipelineBuilder b;
    b.AddShader(vertex, ShaderStage::Vertex)
     .AddShader(std::span<const uint32_t>(test24::k_white_frag), ShaderStage::Fragment)
     .AddVertexBinding(0u, distance ? 20u : 16u)
     .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32A32_SFLOAT, 0u)
     .SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).SetCullMode(CullMode::None)
     .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);
    if (distance) b.AddVertexAttribute(1u, 0u, VK_FORMAT_R32_SFLOAT, 16u);
    return b;
}

size_t ExactClipCount(std::vector<std::array<double, 4>> polygon);   // below, Step 13, exactly

static Instance MakeInstance()
{
    auto instance = InstanceBuilder().SetApplicationName("lesson 24 traces").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    return std::move(instance).Value();
}

// ------------------------------------------------------------------------------------------------ Part 1
TRACE(byhand_step1_and_5)
{
    // Step 1's table and Step 5's arithmetic: (1, -1, 1, 2) -> (0.5, -0.5, 0.5) -> pixel (12, 4), depth 0.5
    const ClipPosition v{1.f, -1.f, 1.f, 2.f};
    CHECK(v.x / v.w == 0.5f && v.y / v.w == -0.5f && v.z / v.w == 0.5f);
    const FramebufferPosition f = ToFramebuffer(v, VkViewport{0.f, 0.f, 16.f, 16.f, 0.f, 1.f});
    CHECK(f.x == 12.f && f.y == 4.f && f.z == 0.5f);
    CHECK(OutsidePlanes(v) == 0u);                                                      // inside: nothing cut
    // Step 1: x = 1 with w = 2 is 0.5, with w = 4 is 0.25
    CHECK(1.f / 2.f == 0.5f && 1.f / 4.f == 0.25f);
    // Step 5: column 4's centre x_d = -0.4375, depth 0.0625; range 0.25 to 0.75 gives 0.28125
    const float xd = (4.f + 0.5f) / 8.f - 1.f;
    CHECK(xd == -0.4375f && 0.5f + xd == 0.0625f);
    CHECK(ToFramebuffer(ClipPosition{xd, 0.f, 0.5f + xd, 1.f}, VkViewport{0.f, 0.f, 16.f, 16.f, 0.25f, 0.75f}).z == 0.28125f);
    // Step 5: flipped, Step 1's y_d = -0.5 lands at 12, 4 rows from the bottom
    CHECK(ToFramebuffer(v, VkViewport{0.f, 16.f, 16.f, -16.f, 0.f, 1.f}).y == 12.f);
    // Step 7: column 5's centre is left of -0.25, column 6's right of it
    CHECK((5.5f / 8.f - 1.f) < -0.25f && (6.5f / 8.f - 1.f) > -0.25f);
}

TRACE(byhand_step2)
{
    CHECK(OutsidePlanes(ClipPosition{1.f, -1.f, 1.f, 2.f}) == 0u);
    CHECK(OutsidePlanes(ClipPosition{3.f, 0.f, 0.5f, 2.f}) == ClipPlane::PlusX);
    CHECK(OutsidePlanes(ClipPosition{0.f, 0.f, -0.1f, 1.f}) == ClipPlane::Near);
    const uint32_t behind = OutsidePlanes(ClipPosition{0.f, 0.f, 0.5f, -1.f});
    CHECK(behind == (ClipPlane::MinusX | ClipPlane::PlusX | ClipPlane::MinusY | ClipPlane::PlusY | ClipPlane::Far));
}

TRACE(byhand_step3)
{
    // the edge from (0.5, -0.5, 0.5, 1) to (0, 2, -0.5, -1), s of the way along: y, w, y / w
    const ClipPosition a{0.5f, -0.5f, 0.5f, 1.f}, b{0.f, 2.f, -0.5f, -1.f};
    auto at = [&](float s) { return ClipPosition{a.x + s * (b.x - a.x), a.y + s * (b.y - a.y), a.z + s * (b.z - a.z), a.w + s * (b.w - a.w)}; };
    CHECK(Near(at(1.f / 3.f).y, 0.333f) && Near(at(1.f / 3.f).w, 0.333f) && Near(at(1.f / 3.f).y / at(1.f / 3.f).w, 1.f));
    CHECK(Near(at(0.45f).y, 0.625f) && Near(at(0.45f).w, 0.1f) && Near(at(0.45f).y / at(0.45f).w, 6.25f, 1e-2f));
    CHECK(Near(at(0.5f).y, 0.75f) && at(0.5f).w == 0.f);
    CHECK(Near(at(0.75f).y, 1.375f) && Near(at(0.75f).w, -0.5f) && Near(at(0.75f).y / at(0.75f).w, -2.75f));
    CHECK(b.y / b.w == -2.f && b.x / b.w == 0.f && b.z / b.w == 0.5f);                    // divided: (0, -2, 0.5)
    // clipped, the edge ends at s = 1/3, w 1/3, at the bottom-right corner (x_d = y_d = 1)
    const std::vector<ClipPosition> cut = ClipPolygon(std::vector<ClipPosition>{{-0.5f, -0.5f, 0.5f, 1.f}, a, b});
    CHECK(HasAt(cut, 1.f / 3.f, 1.f / 3.f, 1.f / 6.f, 1.f / 3.f));
    // Step 4: the far-off triangle is the canvas's upper-left half
    const std::vector<ClipPosition> sides = ClipPolygon(std::vector<ClipPosition>{{-100.f, -1.f, 0.5f, 1.f}, {1.f, -1.f, 0.5f, 1.f}, {-1.f, 1.f, 0.5f, 1.f}});
    CHECK(sides.size() == 3u && At(sides[0], -1.f, -1.f, 0.5f, 1.f) && At(sides[1], 1.f, -1.f, 0.5f, 1.f) && At(sides[2], -1.f, 1.f, 0.5f, 1.f));
}

// ------------------------------------------------------------------------------------------------ Step 9
namespace lesson23
{
using namespace FRG::Devices;
//== block features10
struct Feature10
{
    bool DeviceFeatures::*want;                                 // a pointer to a member: which field, of any DeviceFeatures
    VkBool32 VkPhysicalDeviceFeatures::*vulkan;
    const char* name;
};
constexpr Feature10 kFeatures10[] = {
    {&DeviceFeatures::fillModeNonSolid, &VkPhysicalDeviceFeatures::fillModeNonSolid, "fillModeNonSolid"},
    {&DeviceFeatures::wideLines, &VkPhysicalDeviceFeatures::wideLines, "wideLines"},
    {&DeviceFeatures::largePoints, &VkPhysicalDeviceFeatures::largePoints, "largePoints"},
};
//== end
static_assert(sizeof(kFeatures10) / sizeof(kFeatures10[0]) == 3);
} // namespace lesson23

TRACE(step9)
{
    Instance instance = MakeInstance();                                                   //~
    DeviceBuilder builder;                       // builder.Desc().features: depthClamp, shaderClipDistance and
                                                 // shaderCullDistance all false
    CHECK(!builder.Desc().features.depthClamp && !builder.Desc().features.shaderClipDistance && !builder.Desc().features.shaderCullDistance);
    builder.SetPresentRequired(false);           // no window here: Build need not find a queue that presents
    CHECK(!builder.Requirements().needsPresent);
    builder.SetDepthClamp(true).SetShaderClipDistance(true);
                                                 // depthClamp true, shaderClipDistance true, shaderCullDistance false
    CHECK(builder.Desc().features.depthClamp && builder.Desc().features.shaderClipDistance && !builder.Desc().features.shaderCullDistance);
    Result<Device> made = builder.Build(instance);
                                                 // a device, made with depthClamp and shaderClipDistance turned on
    if (!made) { std::printf("no device: %s\n", made.GetError().Detail().c_str()); std::exit(2); }   //~
    CHECK(handed.depthClamp && handed.shaderClipDistance && !handed.shaderCullDistance);
    const DeviceFeatures& enabled = made.Value().EnabledFeatures();
                                                 // enabled: depthClamp true, shaderClipDistance true,
                                                 // shaderCullDistance false
    CHECK(enabled.depthClamp && enabled.shaderClipDistance && !enabled.shaderCullDistance);
}

TRACE(byhand_step9_rows)
{
    // A row left out: what vkCreateDevice gets, what EnabledFeatures says, and where the tests stop (their messenger)
    Instance instance = MakeInstance();
    StopCalls stop{instance.Handle()};
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    builder.SetDepthClamp(true).SetShaderClipDistance(true).SetShaderCullDistance(true);
    Result<Device> made = builder.Build(instance);
    if (!made) { std::printf("no device: %s\n", made.GetError().Detail().c_str()); std::exit(2); }
    const Device& device = made.Value();
    const DeviceFeatures& enabled = device.EnabledFeatures();
    const uint64_t before = ValidationErrorsOnThisThread();
    const Result<Pipeline> clamp = White(std::span<const uint32_t>(test24::k_pos4_vert), false).SetDepthClamp(true).Build(device);
    const uint64_t clampReports = ValidationErrorsOnThisThread() - before;
    lastReport.clear();
    const Result<Pipeline> clip = White(std::span<const uint32_t>(test24::k_clip_vert), true).Build(device);
    const std::string clipReport = lastReport;
    lastReport.clear();
    const Result<Pipeline> cull = White(std::span<const uint32_t>(test24::k_cull_vert), true).Build(device);
    const std::string cullReport = lastReport;
    CHECK(cull.HasValue() && clipReport.empty() && cullReport.empty());
    CHECK(handed.depthClamp && handed.shaderClipDistance && handed.shaderCullDistance);
    CHECK(enabled.depthClamp && enabled.shaderClipDistance && enabled.shaderCullDistance);
    CHECK(clamp.HasValue() && clampReports == 0u && clip.HasValue());
    // the depthClamp row left out: the device is made without it, EnabledFeatures says false, and Build refuses the
    // pipeline before any Vulkan call, with Step 10's message (no report from the layer)
    WRONG("clamp_row_out", !handed.depthClamp && !enabled.depthClamp && clampReports == 0u && !clamp &&
                           clamp.GetError().Code() == ErrorCode::FeatureUnsupported &&
                           clamp.GetError().Detail().find("depth clamp needs the depthClamp feature") != std::string::npos);
    // the shaderClipDistance row left out: the clip shader's module is stopped
    WRONG("clip_row_out", !handed.shaderClipDistance && !enabled.shaderClipDistance && !clip &&
                          clip.GetError().Detail().find("vkCreateShaderModule") != std::string::npos &&
                          clipReport == "VUID-VkShaderModuleCreateInfo-pCode-08740");
    // SetShaderCullDistance writing shaderClipDistance: the cull feature never asked for, the cull shader's module stopped
    WRONG("cull_sets_clip", !handed.shaderCullDistance && !cull &&
                            cull.GetError().Detail().find("vkCreateShaderModule") != std::string::npos &&
                            cullReport == "VUID-VkShaderModuleCreateInfo-pCode-08740");
}

TRACE(byhand_step9_point)
{
    // Step 9's By-hand Q2 at Step 9's point: a device without depthClamp (as with the row left out), and Build without
    // Step 10's rule (wrong version no_rule_yet): the pipeline reaches Vulkan, the layer reports 00782, and in the
    // tests (their messenger, StopCalls) vkCreateGraphicsPipelines is stopped. With the answer, Build refuses first.
    Instance instance = MakeInstance();
    StopCalls stop{instance.Handle()};
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    Result<Device> made = builder.Build(instance);
    if (!made) { std::printf("no device: %s\n", made.GetError().Detail().c_str()); std::exit(2); }
    CHECK(!made.Value().EnabledFeatures().depthClamp);
    lastReport.clear();
    const Result<Pipeline> clamp = White(std::span<const uint32_t>(test24::k_pos4_vert), false).SetDepthClamp(true).Build(made.Value());
    const std::string report = lastReport;
    CHECK(!clamp && clamp.GetError().Code() == ErrorCode::FeatureUnsupported && report.empty());
    WRONG("no_rule_yet", !clamp && clamp.GetError().Detail().find("vkCreateGraphicsPipelines") != std::string::npos &&
                         report == "VUID-VkPipelineRasterizationStateCreateInfo-depthClampEnable-00782");
}

TRACE(byhand_step9)
{
    // a SetShaderCullDistance that writes shaderClipDistance: after the trace's two lines and SetShaderCullDistance(true)
    DeviceBuilder builder;
    builder.SetDepthClamp(true).SetShaderClipDistance(true);
    builder.SetShaderCullDistance(true);
    const DeviceFeatures& f = builder.Desc().features;
    CHECK(f.depthClamp && f.shaderClipDistance && f.shaderCullDistance);
    WRONG("cull_sets_clip", f.depthClamp && f.shaderClipDistance && !f.shaderCullDistance);
    // the setters chain: each returns the builder itself
    DeviceBuilder chained;
    CHECK(&chained.SetDepthClamp(true) == &chained && &chained.SetShaderClipDistance(true) == &chained && &chained.SetShaderCullDistance(true) == &chained);
}

// ------------------------------------------------------------------------------------------------ Step 10
TRACE(step10)
{
    GraphicsPipelineBuilder clamped;                // a new description: depth clamp off
    CHECK(clamped.Desc().rasterization.depthClampEnable == VK_FALSE);
    clamped.SetDepthClamp(true);                    // clamped's description: depthClampEnable VK_TRUE
    CHECK(clamped.Desc().rasterization.depthClampEnable == VK_TRUE);
    DeviceFeatures without;                         // the defaults: depthClamp false
    CHECK(!without.depthClamp);
    DeviceFeatures with;                            // the defaults: depthClamp false
    CHECK(!with.depthClamp);
    with.depthClamp = true;                         // with: depthClamp true
    std::vector<std::string> missing = MissingDeviceFeatures(clamped.Desc(), without);
                                                    // missing: one message, "depth clamp needs the depthClamp
                                                    // feature: DeviceBuilder::SetDepthClamp(true)"
    CHECK(missing.size() == 1u && missing[0] == "depth clamp needs the depthClamp feature: DeviceBuilder::SetDepthClamp(true)");
    std::vector<std::string> fine = MissingDeviceFeatures(clamped.Desc(), with);
                                                    // fine: empty
    CHECK(fine.empty());
    WRONG("rule_ignores_device", fine.size() == 1u && Has(fine, "depthClamp"));
}

TRACE(byhand_step10)
{
    DeviceFeatures without;
    CHECK(MissingDeviceFeatures(GraphicsPipelineBuilder().Desc(), without).empty());
    GraphicsPipelineBuilder both;
    both.SetDepthClamp(true).SetPolygonMode(PolygonMode::Line);
    const auto two = MissingDeviceFeatures(both.Desc(), without);
    CHECK(two.size() == 2u && two[0].find("fillModeNonSolid") != std::string::npos && two[1].find("depthClamp") != std::string::npos);
    // Build on a device made without depthClamp: FeatureUnsupported, the message in its detail
    Instance instance = MakeInstance();
    DeviceBuilder db;
    db.SetPresentRequired(false);
    Result<Device> device = db.Build(instance);
    if (!device) { std::printf("no device\n"); std::exit(2); }
    GraphicsPipelineBuilder b;
    b.AddShader(std::span<const uint32_t>(test24::k_pos4_vert), ShaderStage::Vertex)
     .AddShader(std::span<const uint32_t>(test24::k_white_frag), ShaderStage::Fragment)
     .AddVertexBinding(0u, 16u)
     .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32A32_SFLOAT, 0u)
     .SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).SetCullMode(CullMode::None)
     .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM)
     .SetDepthClamp(true);
    const Result<Pipeline> pipeline = b.Build(device.Value());
    CHECK(!pipeline && pipeline.GetError().Code() == ErrorCode::FeatureUnsupported &&
          pipeline.GetError().Detail().find("depth clamp needs the depthClamp feature: DeviceBuilder::SetDepthClamp(true)") != std::string::npos);
}

// ------------------------------------------------------------------------------------------------ Step 11
TRACE(step11)
{
    uint32_t corner = OutsidePlanes(ClipPosition{2.f, 2.f, 2.f, 1.f});
                                                  // corner: PlusX | PlusY | Far
    CHECK(corner == (ClipPlane::PlusX | ClipPlane::PlusY | ClipPlane::Far));
    uint32_t nearer = OutsidePlanes(ClipPosition{0.f, 0.f, -0.1f, 1.f}, false);
                                                  // nearer: 0: with depthClip false there is no near plane
    CHECK(nearer == 0u);
    VkViewport range{0.f, 0.f, 16.f, 16.f, 0.25f, 0.75f};
                                                  // range: depth 0.25 to 0.75
    float low = ClampDepth(0.1f, range);          // low: 0.25
    CHECK(low == 0.25f);
}

TRACE(byhand_step11)
{
    CHECK(OutsidePlanes(ClipPosition{1.f, -1.f, 1.f, 1.f}) == 0u);
    CHECK(OutsidePlanes(ClipPosition{0.f, 0.f, 0.f, 1.f}) == 0u);
    WRONG("near_at_most_0", OutsidePlanes(ClipPosition{0.f, 0.f, 0.f, 1.f}) == ClipPlane::Near);
    CHECK(OutsidePlanes(ClipPosition{0.f, 0.f, 1.5f, 2.f}) == 0u);
    CHECK(OutsidePlanes(ClipPosition{0.f, 0.f, 2.5f, 2.f}) == ClipPlane::Far);
    const uint32_t behind = OutsidePlanes(ClipPosition{0.f, 0.f, 0.5f, -1.f});
    CHECK(behind == (ClipPlane::MinusX | ClipPlane::PlusX | ClipPlane::MinusY | ClipPlane::PlusY | ClipPlane::Far));
    WRONG("size_of_w", (behind & (ClipPlane::MinusX | ClipPlane::PlusX)) == 0u);
    CHECK(OutsidePlanes(ClipPosition{-1.5f, 0.f, 5.f, 1.f}, false) == ClipPlane::MinusX);
    const VkViewport range{0.f, 0.f, 16.f, 16.f, 0.25f, 0.75f};
    CHECK(ClampDepth(0.5f, range) == 0.5f && ClampDepth(0.9f, range) == 0.75f);
    const VkViewport reversed{0.f, 0.f, 16.f, 16.f, 1.f, 0.f};
    CHECK(ClampDepth(-0.2f, reversed) == 0.f && ClampDepth(1.3f, reversed) == 1.f && ClampDepth(0.3f, reversed) == 0.3f);
    WRONG("clamp_low_as_is", ClampDepth(0.3f, reversed) == 1.f);
    // the reminder box: PlusX is 2, PlusX | Far is 34
    CHECK(ClipPlane::PlusX == 2u && (ClipPlane::PlusX | ClipPlane::Far) == 34u);
}

// ------------------------------------------------------------------------------------------------ Step 12
TRACE(step12)
{
    VkViewport canvas{0.f, 0.f, 16.f, 16.f, 0.f, 1.f};      // canvas: corner (0, 0), 16 by 16, depth 0 to 1
    FramebufferPosition p = ToFramebuffer(ClipPosition{1.f, -1.f, 1.f, 2.f}, canvas);
                                                            // p: x 12, y 4, z 0.5 (Step 1's vertex)
    CHECK(p.x == 12.f && p.y == 4.f && p.z == 0.5f);
    VkViewport flipped = FlippedViewport(16.f, 16.f);       // flipped: corner (0, 16), 16 by -16, depth 0 to 1
    CHECK(flipped.x == 0.f && flipped.y == 16.f && flipped.width == 16.f && flipped.height == -16.f && flipped.minDepth == 0.f && flipped.maxDepth == 1.f);
    FramebufferPosition q = ToFramebuffer(ClipPosition{1.f, -1.f, 1.f, 2.f}, flipped);
                                                            // q: x 12, y 12, z 0.5: row 4 from the bottom
    CHECK(q.x == 12.f && q.y == 12.f && q.z == 0.5f);
}

TRACE(byhand_step12)
{
    const VkViewport canvas{0.f, 0.f, 16.f, 16.f, 0.f, 1.f};
    const FramebufferPosition a = ToFramebuffer(ClipPosition{1.f, 1.f, 1.f, 1.f}, VkViewport{100.f, 50.f, 200.f, 100.f, 0.25f, 0.75f});
    CHECK(Near(a.x, 300.f, 1e-5f) && Near(a.y, 150.f, 1e-5f) && Near(a.z, 0.75f, 1e-5f));
    const FramebufferPosition b = ToFramebuffer(ClipPosition{-2.f, -2.f, 0.f, 2.f}, canvas);
    CHECK(b.x == 0.f && b.y == 0.f && b.z == 0.f);
    CHECK(ToFramebuffer(ClipPosition{0.f, 0.f, 1.f, 2.f}, canvas).z == 0.5f);
    CHECK(Near(ToFramebuffer(ClipPosition{0.f, 0.f, 0.25f, 1.f}, VkViewport{0.f, 0.f, 16.f, 16.f, 1.f, 0.f}).z, 0.75f, 1e-6f));
    const VkViewport flipped = FlippedViewport(16.f, 16.f);
    CHECK(ToFramebuffer(ClipPosition{0.f, -1.f, 0.5f, 1.f}, flipped).y == 16.f && ToFramebuffer(ClipPosition{0.f, 1.f, 0.5f, 1.f}, flipped).y == 0.f);
    const VkViewport g = FlippedViewport(800.f, 600.f, 0.1f, 0.9f);
    CHECK(g.x == 0.f && g.y == 600.f && g.width == 800.f && g.height == -600.f && g.minDepth == 0.1f && g.maxDepth == 0.9f);
    // (0, 0, 0, 0) passes every plane, and the divide gives NaN
    CHECK(OutsidePlanes(ClipPosition{0.f, 0.f, 0.f, 0.f}) == 0u);
    const FramebufferPosition nan = ToFramebuffer(ClipPosition{0.f, 0.f, 0.f, 0.f}, canvas);
    CHECK(std::isnan(nan.x) && std::isnan(nan.y) && std::isnan(nan.z));
    // wrong versions of By hand
    WRONG("x_as_centre", ToFramebuffer(ClipPosition{0.f, 0.f, 0.5f, 1.f}, canvas).x == 0.f);
    const VkViewport y0 = FlippedViewport(16.f, 16.f);
    WRONG("flipped_y0", ToFramebuffer(ClipPosition{0.f, 1.f, 0.5f, 1.f}, y0).y == -16.f && ToFramebuffer(ClipPosition{0.f, -1.f, 0.5f, 1.f}, y0).y == 0.f);
}

// ------------------------------------------------------------------------------------------------ Step 13
TRACE(step13)
{
    std::vector<ClipPosition> triangle{{-0.8f, -0.8f, 0.5f, 1.f}, {0.8f, -0.8f, 0.5f, 1.f}, {0.f, 0.8f, -0.6f, 1.f}};
                                            // Step 3's triangle across the near plane
    std::vector<ClipPosition> cut = ClipPolygon(triangle);
                                            // cut: 4 vertices, in order: (-0.8, -0.8, 0.5, 1), (0.8, -0.8, 0.5, 1),
                                            // (0.436, -0.073, 0, 1), (-0.436, -0.073, 0, 1)
    CHECK(cut.size() == 4u && At(cut[0], -0.8f, -0.8f, 0.5f, 1.f) && At(cut[1], 0.8f, -0.8f, 0.5f, 1.f) &&
          At(cut[2], 0.436f, -0.073f, 0.f, 1.f) && At(cut[3], -0.436f, -0.073f, 0.f, 1.f));
    WRONG("gl_near", cut.size() == 3u && At(cut[2], 0.f, 0.8f, -0.6f, 1.f));
    WRONG("no_closing_edge", cut.size() == 3u && At(cut[0], -0.8f, -0.8f, 0.5f, 1.f) && At(cut[1], 0.8f, -0.8f, 0.5f, 1.f) && At(cut[2], 0.436f, -0.073f, 0.f, 1.f));
    WRONG("new_before_a", cut.size() == 4u && At(cut[0], -0.8f, -0.8f, 0.5f, 1.f) && At(cut[1], 0.436f, -0.073f, 0.f, 1.f) &&
          At(cut[2], 0.8f, -0.8f, 0.5f, 1.f) && At(cut[3], -0.436f, -0.073f, 0.f, 1.f) && Cross(cut[0], cut[1], cut[2], cut[3]));
    std::vector<ClipPosition> whole = ClipPolygon(triangle, false);
                                            // whole: the 3 vertices as they were: no near plane
    CHECK(whole.size() == 3u && At(whole[0], -0.8f, -0.8f, 0.5f, 1.f) && At(whole[1], 0.8f, -0.8f, 0.5f, 1.f) && At(whole[2], 0.f, 0.8f, -0.6f, 1.f));
}

TRACE(byhand_step13)
{
    // the distances of the table, for (0.5, 0, 0.5, 1)? arithmetic; the one edge: d(a) = 1, d(b) = -2, t = 1/3
    CHECK(1.f / (1.f - (-2.f)) == 1.f / 3.f);
    const std::vector<ClipPosition> inside{{-0.5f, -0.5f, 0.5f, 1.f}, {0.5f, -0.5f, 0.5f, 1.f}, {0.f, 0.5f, 0.5f, 1.f}};
    const auto same = ClipPolygon(inside);
    CHECK(same.size() == 3u && At(same[0], -0.5f, -0.5f, 0.5f, 1.f) && At(same[1], 0.5f, -0.5f, 0.5f, 1.f) && At(same[2], 0.f, 0.5f, 0.5f, 1.f));
    CHECK(ClipPolygon(std::vector<ClipPosition>{{2.f, 2.f, 0.5f, 1.f}, {3.f, 2.f, 0.5f, 1.f}, {2.f, 3.f, 0.5f, 1.f}}).empty());
    const auto kept = ClipPolygon(std::vector<ClipPosition>{{0.f, 0.f, 0.5f, 1.f}, {1.f, 0.f, 0.5f, 1.f}, {2.f, 0.5f, 0.5f, 1.f}, {0.f, 0.5f, 0.5f, 1.f}});
    CHECK(kept.size() == 4u && At(kept[0], 0.f, 0.f, 0.5f, 1.f) && At(kept[1], 1.f, 0.f, 0.5f, 1.f) && At(kept[2], 1.f, 0.5f, 0.5f, 1.f) && At(kept[3], 0.f, 0.5f, 0.5f, 1.f));
    WRONG("loose_crossing", kept.size() == 5u && At(kept[1], 1.f, 0.f, 0.5f, 1.f) && At(kept[2], 1.f, 0.f, 0.5f, 1.f));
    WRONG("keep_only_above_0", kept.size() == 3u && At(kept[0], 0.f, 0.f, 0.5f, 1.f) && At(kept[1], 1.f, 0.5f, 0.5f, 1.f) && At(kept[2], 0.f, 0.5f, 0.5f, 1.f));
    const auto third = ClipPolygon(std::vector<ClipPosition>{{0.f, 0.f, 0.5f, 1.f}, {3.f, 0.f, 0.5f, 1.f}, {0.f, 0.5f, 0.5f, 1.f}});
    CHECK(HasAt(third, 1.f, 0.f, 0.5f, 1.f));
    WRONG("t_from_b", HasAt(third, 2.f, 0.f, 0.5f, 1.f) && !HasAt(third, 1.f, 0.f, 0.5f, 1.f));
    const auto mixed = ClipPolygon(std::vector<ClipPosition>{{0.f, 0.f, 0.5f, 1.f}, {4.f, 0.f, 0.5f, 3.f}, {0.f, 0.5f, 0.5f, 1.f}});
    CHECK(HasAt(mixed, 2.f, 0.f, 0.5f, 2.f));
    WRONG("w_from_a", HasAt(mixed, 2.f, 0.f, 0.5f, 1.f) && !HasAt(mixed, 2.f, 0.f, 0.5f, 2.f));
    CHECK(HasAt(ClipPolygon(std::vector<ClipPosition>{{0.f, 0.f, 0.5f, 1.f}, {0.f, -3.f, 0.5f, 1.f}, {0.5f, 0.f, 0.5f, 1.f}}), 0.f, -1.f, 0.5f, 1.f));
    CHECK(HasAt(ClipPolygon(std::vector<ClipPosition>{{0.f, 0.f, 0.5f, 2.f}, {0.5f, 0.f, 3.f, 2.f}, {0.f, 0.5f, 0.5f, 2.f}}), 0.3f, 0.f, 2.f, 2.f));
    // Step 3's triangle behind the viewer: 6 vertices, w above 0; the two in front, each lower corner twice
    const auto behind = ClipPolygon(std::vector<ClipPosition>{{-0.5f, -0.5f, 0.5f, 1.f}, {0.5f, -0.5f, 0.5f, 1.f}, {0.f, 2.f, -0.5f, -1.f}});
    CHECK(behind.size() == 6u);                     // with my code, in float: each lower corner twice
    CHECK(ExactClipCount({{-0.5, -0.5, 0.5, 1}, {0.5, -0.5, 0.5, 1}, {0, 2, -0.5, -1}}) == 4u);   // worked exactly: once each
    bool positive = true;
    for (const auto& v : behind) positive = positive && v.w > 0.f;
    CHECK(positive);
    if (behind.size() == 6u)                                                               //~
    {
        CHECK(At(behind[0], -0.5f, -0.5f, 0.5f, 1.f) && At(behind[1], 0.5f, -0.5f, 0.5f, 1.f));
        for (int k : {2, 3}) CHECK(Near(behind[k].x / behind[k].w, 1.f) && Near(behind[k].y / behind[k].w, 1.f));
        for (int k : {4, 5}) CHECK(Near(behind[k].x / behind[k].w, -1.f) && Near(behind[k].y / behind[k].w, 1.f));
        // each pair of copies: apart, by a few hundred-millionths
        for (int k : {2, 4})
        {
            const float gap = std::max({std::fabs(behind[k].x - behind[k + 1].x), std::fabs(behind[k].y - behind[k + 1].y),
                                        std::fabs(behind[k].z - behind[k + 1].z), std::fabs(behind[k].w - behind[k + 1].w)});
            CHECK(gap > 0.f && gap < 1e-7f);
        }
    }
    // the reminder box: (i + 1) % n
    CHECK((2 + 1) % 3 == 0 && (0 + 1) % 3 == 1);
}

// ------------------------------------------------------------------------------------------------ Step 13, exactly
// The same walk as the answer's ClipPolygon (planes in the same order, keep d >= 0, strict crossing), in exact
// fractions, for Step 13's last further case: how many vertices correct code gives when nothing is rounded.
struct Q
{
    long long n, d;
    Q(long long a = 0, long long b = 1) : n(a), d(b) { if (d < 0) { n = -n; d = -d; } long long g = std::gcd(n < 0 ? -n : n, d); if (g) { n /= g; d /= g; } }
};
static Q operator+(Q a, Q b) { return Q(a.n * b.d + b.n * a.d, a.d * b.d); }
static Q operator-(Q a, Q b) { return Q(a.n * b.d - b.n * a.d, a.d * b.d); }
static Q operator*(Q a, Q b) { return Q(a.n * b.n, a.d * b.d); }
static Q operator/(Q a, Q b) { return Q(a.n * b.d, a.d * b.n); }
static int Sign(Q a) { return a.n > 0 ? 1 : a.n < 0 ? -1 : 0; }
static Q FromHalf(double v) { return Q(static_cast<long long>(v * 2.0), 2); }   // the inputs are multiples of 1/2
size_t ExactClipCount(std::vector<std::array<double, 4>> polygon)
{
    std::vector<std::array<Q, 4>> in;
    for (const auto& p : polygon) in.push_back({FromHalf(p[0]), FromHalf(p[1]), FromHalf(p[2]), FromHalf(p[3])});
    auto dist = [](const std::array<Q, 4>& p, int k) {
        switch (k) { case 0: return p[3] + p[0]; case 1: return p[3] - p[0]; case 2: return p[3] + p[1];
                     case 3: return p[3] - p[1]; case 4: return p[2]; default: return p[3] - p[2]; } };
    for (int k = 0; k < 6 && !in.empty(); ++k)
    {
        std::vector<std::array<Q, 4>> out;
        for (size_t i = 0; i < in.size(); ++i)
        {
            const auto& a = in[i]; const auto& b = in[(i + 1) % in.size()];
            const Q da = dist(a, k), db = dist(b, k);
            if (Sign(da) >= 0) out.push_back(a);
            if ((Sign(da) > 0 && Sign(db) < 0) || (Sign(da) < 0 && Sign(db) > 0))
            {
                const Q t = da / (da - db);
                out.push_back({a[0] + t * (b[0] - a[0]), a[1] + t * (b[1] - a[1]), a[2] + t * (b[2] - a[2]), a[3] + t * (b[3] - a[3])});
            }
        }
        in = std::move(out);
    }
    return in.size();
}

// The same walk in float, counting the vertices after each plane's pass (Step 13's text: the copies come at the
// bottom plane's pass, plane 3).
static std::vector<size_t> FloatCounts(std::vector<ClipPosition> in)
{
    auto dist = [](const ClipPosition& p, int k) {
        switch (k) { case 0: return p.w + p.x; case 1: return p.w - p.x; case 2: return p.w + p.y;
                     case 3: return p.w - p.y; case 4: return p.z; default: return p.w - p.z; } };
    std::vector<size_t> counts;
    for (int k = 0; k < 6; ++k)
    {
        std::vector<ClipPosition> out;
        for (size_t i = 0; i < in.size(); ++i)
        {
            const ClipPosition& a = in[i]; const ClipPosition& b = in[(i + 1) % in.size()];
            const float da = dist(a, k), db = dist(b, k);
            if (da >= 0.0f) out.push_back(a);
            if ((da > 0.0f && db < 0.0f) || (da < 0.0f && db > 0.0f))
            {
                const float t = da / (da - db);
                out.push_back(ClipPosition{a.x + t * (b.x - a.x), a.y + t * (b.y - a.y), a.z + t * (b.z - a.z), a.w + t * (b.w - a.w)});
            }
        }
        in = std::move(out);
        counts.push_back(in.size());
    }
    return counts;
}
TRACE(byhand_step13_copies)
{
    const std::vector<size_t> c = FloatCounts({{-0.5f, -0.5f, 0.5f, 1.f}, {0.5f, -0.5f, 0.5f, 1.f}, {0.f, 2.f, -0.5f, -1.f}});
    // after the left and right planes: the two front vertices, each lower corner once, and one point near w = 0 below
    // the picture (5); the bottom plane's pass cuts that point away and makes each corner a second time (6)
    CHECK(c[1] == 5u && c[2] == 5u && c[3] == 6u && c[5] == 6u);
    CHECK(c[5] == ClipPolygon(std::vector<ClipPosition>{{-0.5f, -0.5f, 0.5f, 1.f}, {0.5f, -0.5f, 0.5f, 1.f}, {0.f, 2.f, -0.5f, -1.f}}).size());
}

// ------------------------------------------------------------------------------------------------ Step 14
TRACE(step14)
{
    VkPhysicalDeviceLimits limits{};                                                       //~
    limits.maxViewportDimensions[0] = 4096u;                                               //~
    limits.maxViewportDimensions[1] = 4096u;                                               //~
    limits.viewportBoundsRange[0] = -8192.f;                                               //~
    limits.viewportBoundsRange[1] = 8191.f;                                                //~
    std::vector<std::string> fine = ViewportProblems(VkViewport{0.f, 0.f, 1920.f, 1080.f, 0.f, 1.f}, limits);
                                                 // fine: empty
    CHECK(fine.empty());
    std::vector<std::string> wide = ViewportProblems(VkViewport{0.f, 0.f, 5000.f, 1080.f, 0.f, 1.f}, limits);
                                                 // wide: one message, ending "(VUID-VkViewport-width-01771)"
    CHECK(wide.size() == 1u && wide[0].size() >= 29u && wide[0].substr(wide[0].size() - 29u) == "(VUID-VkViewport-width-01771)");
}

TRACE(byhand_step14)
{
    VkPhysicalDeviceLimits limits{};
    limits.maxViewportDimensions[0] = 4096u;
    limits.maxViewportDimensions[1] = 4096u;
    limits.viewportBoundsRange[0] = -8192.f;
    limits.viewportBoundsRange[1] = 8191.f;
    auto P = [&](VkViewport v) { return ViewportProblems(v, limits); };
    // the table: each viewport breaks its own rule
    CHECK(Has(P({0.f, 0.f, 0.f, 1080.f, 0.f, 1.f}), "VUID-VkViewport-width-01770"));
    CHECK(Has(P({0.f, 0.f, std::nanf(""), 1080.f, 0.f, 1.f}), "VUID-VkViewport-width-01770"));
    CHECK(Has(P({0.f, 0.f, 5000.f, 1080.f, 0.f, 1.f}), "VUID-VkViewport-width-01771"));
    CHECK(Has(P({0.f, 0.f, 100.f, -5000.f, 0.f, 1.f}), "VUID-VkViewport-height-01773"));
    CHECK(Has(P({-9000.f, 0.f, 100.f, 100.f, 0.f, 1.f}), "VUID-VkViewport-x-01774"));
    CHECK(Has(P({8100.f, 0.f, 100.f, 100.f, 0.f, 1.f}), "VUID-VkViewport-x-01232"));
    CHECK(Has(P({0.f, -9000.f, 100.f, 100.f, 0.f, 1.f}), "VUID-VkViewport-y-01775"));
    CHECK(Has(P({0.f, 9000.f, 100.f, -100.f, 0.f, 1.f}), "VUID-VkViewport-y-01776"));
    CHECK(Has(P({0.f, -5000.f, 100.f, -4000.f, 0.f, 1.f}), "VUID-VkViewport-y-01777"));
    CHECK(Has(P({0.f, 8100.f, 100.f, 100.f, 0.f, 1.f}), "VUID-VkViewport-y-01233"));
    CHECK(Has(P({0.f, 0.f, 100.f, 100.f, -0.5f, 1.f}), "VUID-VkViewport-minDepth-01234"));
    CHECK(Has(P({0.f, 0.f, 100.f, 100.f, 1.5f, 1.f}), "VUID-VkViewport-minDepth-01234"));
    CHECK(Has(P({0.f, 0.f, 100.f, 100.f, 0.f, 1.5f}), "VUID-VkViewport-maxDepth-01235"));
    CHECK(Has(P({0.f, 0.f, 100.f, 100.f, 0.f, -0.5f}), "VUID-VkViewport-maxDepth-01235"));
    // each message ends with its VUID
    for (const auto& m : P({-9000.f, -9000.f, 0.f, 100.f, -0.5f, 1.5f})) CHECK(m.size() > 2u && m.back() == ')' && m.find("(VUID-VkViewport-") != std::string::npos);
    // further cases: empty
    CHECK(P({0.f, 0.f, 100.f, 100.f, 1.f, 0.f}).empty());
    CHECK(P(FlippedViewport(1920.f, 1080.f)).empty());
    // By hand
    WRONG("nan_width_passes", !Has(P({0.f, 0.f, std::nanf(""), 1080.f, 0.f, 1.f}), "01770"));
    WRONG("negative_height_refused", !P(FlippedViewport(1920.f, 1080.f)).empty());
    const auto both = P({0.f, 0.f, 0.f, 1080.f, -0.5f, 1.f});
    CHECK(Has(both, "01770") && Has(both, "01234"));
    WRONG("else_if", both.size() == 1u && Has(both, "01770"));
    // on the course's GPU's own limits (Step 4)
    Instance instance = MakeInstance();
    DeviceBuilder db;
    db.SetPresentRequired(false);
    Result<Device> device = db.Build(instance);
    if (!device) { std::printf("no device\n"); std::exit(2); }
    const VkPhysicalDeviceLimits& real = device.Value().Properties().limits;
    CHECK(real.maxViewportDimensions[0] == 16384u && real.viewportBoundsRange[0] == -32768.f && real.subPixelPrecisionBits == 8u);
    CHECK(ViewportProblems(FlippedViewport(1920.f, 1080.f), real).empty());
    CHECK(ViewportProblems(VkViewport{0.f, 0.f, 16.f, 16.f, 0.f, 1.f}, real).empty());
}
