// Lesson 26's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 26 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer files (answer/src), which are linked first, so the answer's definitions are what runs.
// The GPU traces run on this machine's lavapipe (llvmpipe, Vulkan 1.4.318) with validation layer 1.4.357, through the
// framework's own Instance, Device, MemoryAllocator and CommandPool, made as the tests' MakeKit makes them, and under
// a messenger that answers VK_TRUE, as the tests' StopReportedCalls does: a reported call stops in the layer.
#include <Commands/Command.hpp>
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>
#include <Sync/Sync.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::Sync;


// ---- the layer's reports: the message id of each error, kept; the answer VK_TRUE stops the call, as in the tests
static std::vector<std::string> g_reports;
static VKAPI_ATTR VkBool32 VKAPI_CALL Keep(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                           const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (!(severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)) return VK_FALSE;
    g_reports.push_back(data->pMessageIdName ? data->pMessageIdName : "");
    if (*::trace::Variant()) std::printf("  report: %s\n", g_reports.back().c_str());
    return VK_TRUE;
}
static bool Reported(const std::string& id)
{
    return std::any_of(g_reports.begin(), g_reports.end(), [&](const std::string& r) { return r.find(id) != std::string::npos; });
}

// ---- what every GPU trace has: an instance and device as the tests' MakeGpu makes them, then an allocator and a pool
struct Kit
{
    Instance instance;
    Device   device;
    std::optional<MemoryAllocator> allocator;
    std::optional<CommandPool>     pool;
    VkDebugUtilsMessengerEXT       keep{VK_NULL_HANDLE};
    ~Kit()
    {
        pool.reset();
        allocator.reset();
        const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance.Handle(), "vkDestroyDebugUtilsMessengerEXT"));
        if (keep && destroy) destroy(instance.Handle(), keep, nullptr);
    }
};
static Kit* g_kit = nullptr;
static std::unique_ptr<Kit> MakeKit(bool sync, void (*tweak)(DeviceBuilder&) = nullptr)
{
    static VkValidationFeatureEnableEXT kSync = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
    static VkValidationFeaturesEXT features{};
    features.sType = VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT;
    features.enabledValidationFeatureCount = 1u;
    features.pEnabledValidationFeatures = &kSync;
    static const VkBool32 kOn = VK_TRUE;
    static const VkLayerSettingEXT kShaderAccesses{"VK_LAYER_KHRONOS_validation", "syncval_shader_accesses_heuristic",
                                                   VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1u, &kOn};
    static VkLayerSettingsCreateInfoEXT settings{};
    settings.sType = VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT;
    settings.settingCount = 1u;
    settings.pSettings = &kShaderAccesses;
    InstanceBuilder ib;
    ib.SetApplicationName("lesson 26 traces").SetValidation(true);
    if (sync) ib.AddOptionalExtension("VK_EXT_validation_features").AddExtensionStruct(&features).AddExtensionStruct(&settings);
    auto instance = ib.Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    if (tweak) tweak(builder);
    auto device = builder.Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
    std::unique_ptr<Kit> kit(new Kit{std::move(instance).Value(), std::move(device).Value(), std::nullopt, std::nullopt});
    kit->allocator.emplace(AllocatorBuilder().Build(kit->device).Value());
    CommandPoolDesc desc;
    desc.queueFamily = kit->device.GraphicsQueue().FamilyIndex();
    kit->pool.emplace(CommandPool::Create(kit->device, desc).Value());
    VkDebugUtilsMessengerCreateInfoEXT mi{};
    mi.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    mi.pfnUserCallback = Keep;
    const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(kit->instance.Handle(), "vkCreateDebugUtilsMessengerEXT"));
    if (create) create(kit->instance.Handle(), &mi, nullptr, &kit->keep);
    g_kit = kit.get();
    g_reports.clear();
    return kit;
}
#define KIT(...)                                                                    \
    auto kit = MakeKit(__VA_ARGS__);                                                \
    [[maybe_unused]] const Device& device = kit->device;                            \
    [[maybe_unused]] MemoryAllocator& allocator = *kit->allocator;                  \
    [[maybe_unused]] CommandPool& pool = *kit->pool

// The page's MakeBuffer (Lesson 15's helper): BufferBuilder with that size, usage and memory, then Build and Value().
static Buffer MakeBuffer(VkDeviceSize size, VkBufferUsageFlags usage, MemoryUsage memory = MemoryUsage::HostCached)
{
    return BufferBuilder().SetSize(size).AddUsage(usage).SetMemory(memory).Build(g_kit->device, *g_kit->allocator).Value();
}
// The page's Words: the 32-bit words a host-visible buffer holds (its memory on this machine is coherent).
static std::vector<uint32_t> Words(const Buffer& b, size_t count)
{
    std::vector<uint32_t> out(count);
    std::memcpy(out.data(), b.MappedData(), count * 4u);
    return out;
}
static bool AllAre(const std::vector<uint32_t>& w, uint32_t v) { return std::all_of(w.begin(), w.end(), [&](uint32_t x) { return x == v; }); }
// The page's RawImage: a square 2D R8G8B8A8_UNORM image with its memory, made by hand, as the tests make one before
// the framework's Image exists (Step 14). Destroyed with its memory when it goes.
struct RawImage
{
    VkImage image{VK_NULL_HANDLE};
    Allocation memory;
    RawImage() = default;
    RawImage(const RawImage&) = delete;
    ~RawImage()
    {
        if (image) vkDestroyImage(g_kit->device.Handle(), image, nullptr);
        if (memory.IsValid()) g_kit->allocator->Free(memory);
    }
};
static void MakeRaw(RawImage& out, uint32_t side, VkImageUsageFlags usage, uint32_t mips = 1u)
{
    VkImageCreateInfo ii{};
    ii.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO; ii.imageType = VK_IMAGE_TYPE_2D; ii.format = VK_FORMAT_R8G8B8A8_UNORM;
    ii.extent = {side, side, 1u}; ii.mipLevels = mips; ii.arrayLayers = 1u; ii.samples = VK_SAMPLE_COUNT_1_BIT;
    ii.tiling = VK_IMAGE_TILING_OPTIMAL; ii.usage = usage;
    vkCreateImage(g_kit->device.Handle(), &ii, nullptr, &out.image);
    VkMemoryRequirements req{};
    vkGetImageMemoryRequirements(g_kit->device.Handle(), out.image, &req);
    out.memory = g_kit->allocator->Allocate(req.size, req.alignment, req.memoryTypeBits, MemoryUsage::DeviceLocal).Value();
    vkBindImageMemory(g_kit->device.Handle(), out.image, out.memory.memory, out.memory.offset);
}
// The host-read barrier recorded by hand: Step 14's test needs it before RecordHostReadBarrier exists (Step 15).
static void HostReadBarrierByHand(VkCommandBuffer cb)
{
    VkMemoryBarrier2 m{};
    m.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
    m.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT; m.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    m.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT; m.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
    VkDependencyInfo d{};
    d.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO; d.memoryBarrierCount = 1u; d.pMemoryBarriers = &m;
    vkCmdPipelineBarrier2(cb, &d);
}
// The page's ClearToBlue (Step 19): an image's level 0 moved from UNDEFINED, cleared to blue, and moved to `layout`.
static Result<void> ClearToBlue(VkImage image, VkImageLayout layout)
{
    return ImmediateSubmit(g_kit->device, *g_kit->pool, [&](VkCommandBuffer cb) {
        TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        const VkClearColorValue blue{{0.f, 0.f, 1.f, 1.f}};
        const VkImageSubresourceRange level0{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        vkCmdClearColorImage(cb, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &blue, 1u, &level0);
        TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, layout);
    });
}

// ---- a log sink, and an assertion counter, for what the traces claim of them
struct Captured
{
    std::shared_ptr<MemorySink> sink = std::make_shared<MemorySink>();
    Captured() { Log::AddSink(sink); Log::SetLevel(LogLevel::Debug); }
    ~Captured() { Log::ClearSinks(); Log::Reset(); }
    bool Has(LogLevel level, const std::string& text) const
    {
        for (const LogRecord& r : sink->Records())
            if (r.level == level && r.message == text) return true;
        return false;
    }
    size_t Count(LogLevel level) const
    {
        size_t n = 0;
        for (const LogRecord& r : sink->Records()) n += r.level == level;
        return n;
    }
};
static bool AnyHas(const std::vector<std::string>& v, const char* t)
{
    return std::any_of(v.begin(), v.end(), [&](const std::string& s) { return s.find(t) != std::string::npos; });
}
constexpr VkPipelineStageFlags2 kShaders = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT |
                                           VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
constexpr VkPipelineStageFlags2 kTests = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;

// =====================================================================================================================
// Step 1: one texel's bytes. A 4 x 4 R8G8B8A8_UNORM image cleared to blue, copied into a buffer: 64 bytes, 0 0 255 255.
TRACE(byhand_step1_bytes)
{
    KIT(false);
    RawImage image;
    MakeRaw(image, 4u, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
    const Buffer down = MakeBuffer(64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
    auto ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        TransitionImage(cb, image.image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        const VkClearColorValue blue{{0.f, 0.f, 1.f, 1.f}};
        const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        vkCmdClearColorImage(cb, image.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &blue, 1u, &all);
        TransitionImage(cb, image.image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy r{};
        r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        r.imageExtent = {4u, 4u, 1u};
        vkCmdCopyImageToBuffer(cb, image.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, down.Handle(), 1u, &r);
        HostReadBarrierByHand(cb);
    });
    CHECK(ran);
    const auto* b = static_cast<const uint8_t*>(down.MappedData());
    CHECK(b[0] == 0 && b[1] == 0 && b[2] == 255 && b[3] == 255);
    bool all = true;
    for (int i = 0; i < 64; i += 4) all = all && b[i] == 0 && b[i + 1] == 0 && b[i + 2] == 255 && b[i + 3] == 255;
    CHECK(all);
    CHECK(Words(down, 1u)[0] == 0xFFFF0000u);   // the same four bytes read as one little-endian word
    // 1364 = the bytes of a 16 x 16 RGBA8 image and its four smaller levels: arithmetic
    CHECK(16 * 16 * 4 + 8 * 8 * 4 + 4 * 4 * 4 + 2 * 2 * 4 + 1 * 1 * 4 == 1364);
    CHECK(g_reports.empty());
}

// =====================================================================================================================
// Step 12: mip chains and aspects
TRACE(step12_mips)
{
    uint32_t a = MipLevelCount({1000u, 1000u});   // 10: 1000, 500, 250, 125, 62, 31, 15, 7, 3, 1
    CHECK(a == 10u);
    WRONG("mip_one_long", a == 11u);
    uint32_t b = MipLevelCount({1024u, 256u});    // 11: the longer side, 1024, sets the length
    CHECK(b == 11u);
    WRONG("mip_shorter", b == 9u);
    uint32_t c = MipLevelCount({1u, 1u});         // 1: the image itself
    CHECK(c == 1u);
    VkImageAspectFlags d = AspectFromFormat(VK_FORMAT_D32_SFLOAT);          // DEPTH
    CHECK(d == VK_IMAGE_ASPECT_DEPTH_BIT);
    VkImageAspectFlags e = AspectFromFormat(VK_FORMAT_D24_UNORM_S8_UINT);   // DEPTH | STENCIL
    CHECK(e == (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT));
    VkImageAspectFlags f = AspectFromFormat(VK_FORMAT_R8G8B8A8_UNORM);      // COLOR
    CHECK(f == VK_IMAGE_ASPECT_COLOR_BIT);
}

// Step 12's further cases and By-hand answers
TRACE(byhand_step12_cases)
{
    CHECK(MipLevelCount({256u, 1024u}) == 11u);
    CHECK(MipLevelCount({1920u, 1080u}) == 11u);
    CHECK(MipLevelCount({2u, 1u}) == 2u);
    CHECK(MipLevelCount({3u, 1u}) == 2u);
    CHECK(MipLevelCount({1u, 1000u}) == 10u);
    CHECK(MipLevelCount({1024u, 1024u}) == 11u);
    CHECK(AspectFromFormat(VK_FORMAT_D16_UNORM) == VK_IMAGE_ASPECT_DEPTH_BIT);
    CHECK(AspectFromFormat(VK_FORMAT_X8_D24_UNORM_PACK32) == VK_IMAGE_ASPECT_DEPTH_BIT);
    CHECK(AspectFromFormat(VK_FORMAT_D16_UNORM_S8_UINT) == (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT));
    CHECK(AspectFromFormat(VK_FORMAT_D32_SFLOAT_S8_UINT) == (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT));
    CHECK(AspectFromFormat(VK_FORMAT_S8_UINT) == VK_IMAGE_ASPECT_STENCIL_BIT);
    CHECK(AspectFromFormat(VK_FORMAT_R32_SFLOAT) == VK_IMAGE_ASPECT_COLOR_BIT);
    WRONG("mip_shorter", MipLevelCount({1024u, 1u}) == 1u);
    WRONG("mip_one_long", MipLevelCount({1u, 1u}) == 2u);
    WRONG("stencil_colour", AspectFromFormat(VK_FORMAT_S8_UINT) == VK_IMAGE_ASPECT_COLOR_BIT);
}

// =====================================================================================================================
// Step 13: the barrier table
TRACE(step13_masks)
{
    BarrierMasks up = ComputeBarrierMasks(VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        // valid. source: TRANSFER, TRANSFER_WRITE. destination: the three shader stages, SHADER_READ
    CHECK(up.valid && up.srcStage == VK_PIPELINE_STAGE_2_TRANSFER_BIT && up.srcAccess == VK_ACCESS_2_TRANSFER_WRITE_BIT);
    CHECK(up.dstStage == kShaders && up.dstAccess == VK_ACCESS_2_SHADER_READ_BIT);
    BarrierMasks draw = ComputeBarrierMasks(VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        // valid. source: the three shader stages, NONE. destination: COLOR_ATTACHMENT_OUTPUT,
        // COLOR_ATTACHMENT_READ | COLOR_ATTACHMENT_WRITE
    CHECK(draw.valid && draw.srcStage == kShaders && draw.srcAccess == VK_ACCESS_2_NONE);
    CHECK(draw.dstStage == VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT &&
          draw.dstAccess == (VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT));
    BarrierMasks same = ComputeBarrierMasks(VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL);
        // valid. source: ALL_COMMANDS, MEMORY_WRITE. destination: ALL_COMMANDS, MEMORY_READ | MEMORY_WRITE
    CHECK(same.valid && same.srcStage == VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT && same.srcAccess == VK_ACCESS_2_MEMORY_WRITE_BIT);
    CHECK(same.dstStage == VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT &&
          same.dstAccess == (VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT));
    BarrierMasks bad = ComputeBarrierMasks(VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_UNDEFINED);
        // not valid, and all four masks NONE
    CHECK(!bad.valid && bad.srcStage == VK_PIPELINE_STAGE_2_NONE && bad.dstStage == VK_PIPELINE_STAGE_2_NONE);
    CHECK(bad.srcAccess == VK_ACCESS_2_NONE && bad.dstAccess == VK_ACCESS_2_NONE);
    WRONG("refuse_last", !bad.valid && bad.srcStage == VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT &&
                         bad.srcAccess == VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT && bad.dstStage == VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT);
}

// Step 13: every row of Step 3's table, both halves (the further cases), and the By-hand answers
TRACE(byhand_step13_table)
{
    struct Row { VkImageLayout l; VkPipelineStageFlags2 s; VkAccessFlags2 a; };
    const Row src[] = {
        {VK_IMAGE_LAYOUT_UNDEFINED, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE},
        {VK_IMAGE_LAYOUT_PREINITIALIZED, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE},
        {VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT},
        {VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, kTests, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT},
        {VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, kTests, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT},
        {VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, kShaders, VK_ACCESS_2_NONE},
        {VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL, kTests | kShaders, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT},
        {VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL, kTests | kShaders, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT},
        {VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_NONE},
        {VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT},
        {VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_NONE},
        {VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT},
    };
    for (const Row& r : src)
    {
        const BarrierMasks m = ComputeBarrierMasks(r.l, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        CHECK(m.valid && m.srcStage == r.s && m.srcAccess == r.a);
    }
    const Row dst[] = {
        {VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
         VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT},
        {VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, kTests, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT},
        {VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, kTests, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT},
        {VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, kShaders, VK_ACCESS_2_SHADER_READ_BIT},
        {VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL, kTests | kShaders, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_SHADER_READ_BIT},
        {VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL, kTests | kShaders, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_SHADER_READ_BIT},
        {VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT},
        {VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT},
        {VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_NONE},
        {VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT},
    };
    for (const Row& r : dst)
    {
        const BarrierMasks m = ComputeBarrierMasks(VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, r.l);
        CHECK(m.valid && m.dstStage == r.s && m.dstAccess == r.a);
    }
    // By hand: PRESENT_SRC to COLOR_ATTACHMENT; UNDEFINED to TRANSFER_DST; PREINITIALIZED as the new layout
    const BarrierMasks p = ComputeBarrierMasks(VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    CHECK(p.valid && p.srcStage == VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT && p.srcAccess == VK_ACCESS_2_NONE);
    const BarrierMasks u = ComputeBarrierMasks(VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    CHECK(u.valid && u.srcStage == VK_PIPELINE_STAGE_2_NONE && u.srcAccess == VK_ACCESS_2_NONE);
    const BarrierMasks pre = ComputeBarrierMasks(VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_PREINITIALIZED);
    CHECK(!pre.valid && pre.srcStage == VK_PIPELINE_STAGE_2_NONE);
    // By hand: TRANSFER_DST's source half without its write
    WRONG("dst_no_write", ComputeBarrierMasks(VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL).srcAccess == VK_ACCESS_2_NONE);
}

// =====================================================================================================================
// Step 14: the barrier as a value
TRACE(step14_fields)
{
    VkImage image = reinterpret_cast<VkImage>(uintptr_t{0x42});   // a made-up handle: nothing reaches the GPU
    VkImageMemoryBarrier2 whole = MakeImageBarrier(image, VK_IMAGE_ASPECT_DEPTH_BIT,
                                                   VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        // the four masks ComputeBarrierMasks gives for these two layouts, the two layouts, image 0x42,
        // both queue families VK_QUEUE_FAMILY_IGNORED,
        // subresourceRange {DEPTH, 0, VK_REMAINING_MIP_LEVELS, 0, VK_REMAINING_ARRAY_LAYERS}: all of it
    const BarrierMasks m = ComputeBarrierMasks(VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);   //~
    CHECK(whole.sType == VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 && whole.pNext == nullptr);
    CHECK(whole.srcStageMask == m.srcStage && whole.srcAccessMask == m.srcAccess && whole.dstStageMask == m.dstStage && whole.dstAccessMask == m.dstAccess);
    CHECK(whole.oldLayout == VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL && whole.newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL && whole.image == image);
    CHECK(whole.srcQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED && whole.dstQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED);
    CHECK(whole.subresourceRange.aspectMask == VK_IMAGE_ASPECT_DEPTH_BIT && whole.subresourceRange.baseMipLevel == 0u &&
          whole.subresourceRange.levelCount == VK_REMAINING_MIP_LEVELS && whole.subresourceRange.baseArrayLayer == 0u &&
          whole.subresourceRange.layerCount == VK_REMAINING_ARRAY_LAYERS);
    VkImageSubresourceRange two{VK_IMAGE_ASPECT_COLOR_BIT, 2u, 1u, 3u, 2u};   // level 2 alone, layers 3 and 4
    VkImageMemoryBarrier2 part = MakeImageBarrier(image, two,
                                                  VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        // subresourceRange {COLOR, 2, 1, 3, 2}, as given
    CHECK(part.subresourceRange.aspectMask == VK_IMAGE_ASPECT_COLOR_BIT && part.subresourceRange.baseMipLevel == 2u &&
          part.subresourceRange.levelCount == 1u && part.subresourceRange.baseArrayLayer == 3u && part.subresourceRange.layerCount == 2u);
    WRONG("range_whole", part.subresourceRange.baseMipLevel == 0u && part.subresourceRange.levelCount == VK_REMAINING_MIP_LEVELS &&
                         part.subresourceRange.baseArrayLayer == 0u && part.subresourceRange.layerCount == VK_REMAINING_ARRAY_LAYERS);
    VkImageMemoryBarrier2 refused = MakeImageBarrier(image, VK_IMAGE_ASPECT_COLOR_BIT,
                                                     VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_UNDEFINED);
        // every mask NONE: ComputeBarrierMasks calls this move not valid
    CHECK(refused.srcStageMask == VK_PIPELINE_STAGE_2_NONE && refused.dstStageMask == VK_PIPELINE_STAGE_2_NONE &&
          refused.srcAccessMask == VK_ACCESS_2_NONE && refused.dstAccessMask == VK_ACCESS_2_NONE);
}

// Step 14: recorded, with synchronization validation on
TRACE(step14_gpu)
{
    KIT(true);                                                                   //~
    RawImage image;                                                              //~
    MakeRaw(image, 8u, VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);   //~
    Buffer down = MakeBuffer(256u, VK_BUFFER_USAGE_TRANSFER_DST_BIT);           //~
    const VkClearColorValue blue{{0.f, 0.f, 1.f, 1.f}};                          //~
    const VkImageSubresourceRange level0{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};   //~
    VkBufferImageCopy region{};                                                  //~
    region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};           //~
    region.imageExtent = {8u, 8u, 1u};                                           //~
    Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {   // recorded here; runs at the submit
        TransitionImage(cb, image.image, VK_IMAGE_ASPECT_COLOR_BIT,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        vkCmdClearColorImage(cb, image.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &blue, 1u, &level0);
        TransitionImage(cb, image.image, VK_IMAGE_ASPECT_COLOR_BIT,
                        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        vkCmdCopyImageToBuffer(cb, image.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, down.Handle(), 1u, &region);
        HostReadBarrierByHand(cb);
    });
    // ran: success. down: 64 words, each 0xFFFF0000 (bytes 0, 0, 255, 255). Synchronization validation: no report
    CHECK(ran && AllAre(Words(down, 64u), 0xFFFF0000u) && g_reports.empty());
    WRONG("dst_no_write", Reported("SYNC-HAZARD-WRITE-AFTER-WRITE") && Reported("VUID-vkCmdCopyImageToBuffer-srcImageLayout-00189"));
}

// Step 14, By hand: a move into UNDEFINED, and a mip chain moved whole
TRACE(byhand_step14_refused)
{
    KIT(true);
    RawImage image;
    MakeRaw(image, 16u, VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, 5u);
    int assertions = 0;
    SetAssertHandler([&assertions](const AssertionInfo&) { ++assertions; });
    auto ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        TransitionImage(cb, image.image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        const VkClearColorValue blue{{0.f, 0.f, 1.f, 1.f}};
        const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 5u, 0u, 1u};
        vkCmdClearColorImage(cb, image.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &blue, 1u, &all);   // every level
        TransitionImage(cb, image.image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_UNDEFINED);
    });
    SetAssertHandler(nullptr);
    CHECK(ran && assertions == 1 && g_reports.empty());   // one assertion, nothing recorded, no report
    WRONG("refused_recorded", assertions == 1 && Reported("VUID-VkImageMemoryBarrier2-newLayout-01198"));
}

// =====================================================================================================================
// Step 15: the read-back barrier
TRACE(step15_fields)
{
    VkMemoryBarrier2 copy = MakeHostReadBarrier(VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        // source: COPY, TRANSFER_WRITE, the writes to wait for. destination: HOST, HOST_READ: the CPU reads
    CHECK(copy.sType == VK_STRUCTURE_TYPE_MEMORY_BARRIER_2 && copy.pNext == nullptr);
    CHECK(copy.srcStageMask == VK_PIPELINE_STAGE_2_COPY_BIT && copy.srcAccessMask == VK_ACCESS_2_TRANSFER_WRITE_BIT);
    CHECK(copy.dstStageMask == VK_PIPELINE_STAGE_2_HOST_BIT && copy.dstAccessMask == VK_ACCESS_2_HOST_READ_BIT);
    VkMemoryBarrier2 compute = MakeHostReadBarrier(VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
        // source: COMPUTE_SHADER, SHADER_STORAGE_WRITE. destination: HOST, HOST_READ again
    CHECK(compute.srcStageMask == VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT && compute.srcAccessMask == VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    CHECK(compute.dstStageMask == VK_PIPELINE_STAGE_2_HOST_BIT && compute.dstAccessMask == VK_ACCESS_2_HOST_READ_BIT);
}

TRACE(step15_gpu)
{
    KIT(true);                                                                   //~
    Buffer b = MakeBuffer(64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT);   // 64 bytes the CPU can read
    Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        vkCmdFillBuffer(cb, b.Handle(), 0u, 64u, 0x12345678u);                   // a transfer write
        RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });
    std::vector<uint32_t> words = Words(b, 16u);   // 16 words, each 0x12345678; no report
    CHECK(ran && AllAre(words, 0x12345678u) && g_reports.empty());
    WRONG("host_nothing", ran && AllAre(words, 0x12345678u) && g_reports.empty());
}

// =====================================================================================================================
// Step 16: the builder, and the create info
TRACE(step16_builder)
{
    int assertions = 0;
    SetAssertHandler([&assertions](const AssertionInfo&) { ++assertions; });   // count each one, and carry on
    ImageBuilder builder;                           // 2D, R8G8B8A8_UNORM, aspect COLOR, 1 level, 1 layer
    CHECK(builder.Desc().type == VK_IMAGE_TYPE_2D && builder.Desc().format == VK_FORMAT_R8G8B8A8_UNORM &&
          builder.Desc().aspect == VK_IMAGE_ASPECT_COLOR_BIT && builder.Desc().mipLevels == 1u && builder.Desc().arrayLayers == 1u);
    builder.SetExtent(64u, 32u);                    // extent 64 x 32, depth 1
    CHECK(builder.Desc().extent.width == 64u && builder.Desc().extent.height == 32u && builder.Desc().depth == 1u);
    builder.SetFormat(VK_FORMAT_D32_SFLOAT);        // format D32_SFLOAT, aspect DEPTH
    CHECK(builder.Desc().format == VK_FORMAT_D32_SFLOAT && builder.Desc().aspect == VK_IMAGE_ASPECT_DEPTH_BIT);
    builder.AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT);   // usage SAMPLED
    builder.AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);   // usage SAMPLED | DEPTH_STENCIL_ATTACHMENT
    CHECK(builder.Desc().usage == (VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT));
    WRONG("usage_replaced", builder.Desc().usage == VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);
    builder.SetFullMipChain();                      // mipLevels 7: 64, 32, 16, 8, 4, 2, 1
    CHECK(builder.Desc().mipLevels == 7u);
    builder.SetExtent(0u, 32u);                     // assertions 1. still 64 x 32
    CHECK(assertions == 1 && builder.Desc().extent.width == 64u && builder.Desc().extent.height == 32u);
    builder.SetMipLevels(0u);                       // assertions 2. still 7 levels
    CHECK(assertions == 2 && builder.Desc().mipLevels == 7u);
    SetAssertHandler(nullptr);                      // the default handler again
    VkImageCreateInfo info = MakeImageCreateInfo(builder.Desc());
        // imageType 2D, format D32_SFLOAT, extent {64, 32, 1}, mipLevels 7, arrayLayers 1, usage SAMPLED |
        // DEPTH_STENCIL_ATTACHMENT, samples 1, OPTIMAL, initialLayout UNDEFINED, EXCLUSIVE, no queue families
    CHECK(info.sType == VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO && info.imageType == VK_IMAGE_TYPE_2D && info.format == VK_FORMAT_D32_SFLOAT);
    CHECK(info.extent.width == 64u && info.extent.height == 32u && info.extent.depth == 1u && info.mipLevels == 7u && info.arrayLayers == 1u);
    CHECK(info.usage == (VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT) && info.samples == VK_SAMPLE_COUNT_1_BIT);
    CHECK(info.tiling == VK_IMAGE_TILING_OPTIMAL && info.initialLayout == VK_IMAGE_LAYOUT_UNDEFINED && info.pNext == nullptr);
    CHECK(info.sharingMode == VK_SHARING_MODE_EXCLUSIVE && info.queueFamilyIndexCount == 0u && info.pQueueFamilyIndices == nullptr);
}

// Step 16's further cases and By-hand answers
TRACE(byhand_step16_cases)
{
    int assertions = 0;
    SetAssertHandler([&assertions](const AssertionInfo&) { ++assertions; });
    VkImageFormatListCreateInfo formats{};
    formats.sType = VK_STRUCTURE_TYPE_IMAGE_FORMAT_LIST_CREATE_INFO;
    const ImageDesc volume = ImageBuilder().SetType(VK_IMAGE_TYPE_3D).SetExtent(64u, 32u, 16u).SetTiling(VK_IMAGE_TILING_LINEAR)
                                 .SetInitialLayout(VK_IMAGE_LAYOUT_PREINITIALIZED).AddFlags(VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT)
                                 .AddExtensionStruct(&formats).Desc();
    const VkImageCreateInfo v = MakeImageCreateInfo(volume);
    CHECK(v.imageType == VK_IMAGE_TYPE_3D && v.extent.depth == 16u && v.tiling == VK_IMAGE_TILING_LINEAR);
    CHECK(v.initialLayout == VK_IMAGE_LAYOUT_PREINITIALIZED && v.flags == VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT && v.pNext == &formats);
    WRONG("ext_no_depth", v.extent.depth == 1u);
    CHECK(ImageBuilder().SetFormat(VK_FORMAT_D32_SFLOAT).SetAspect(VK_IMAGE_ASPECT_COLOR_BIT).Desc().aspect == VK_IMAGE_ASPECT_COLOR_BIT);
    CHECK(ImageBuilder().SetExtent(1024u, 256u).SetFullMipChain().Desc().mipLevels == 11u);
    CHECK(ImageBuilder().SetFullMipChain().Desc().mipLevels == 1u);   // before any extent: 0 x 0, the image itself
    CHECK(ImageBuilder().AddFlags(VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT).AddFlags(VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT).Desc().flags ==
          (VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT | VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT));
    const ImageDesc two = ImageBuilder().SetExtent(8u, 8u).AddQueueFamily(0u).AddQueueFamily(1u).Desc();
    const VkImageCreateInfo shared = MakeImageCreateInfo(two);
    CHECK(shared.sharingMode == VK_SHARING_MODE_CONCURRENT && shared.queueFamilyIndexCount == 2u && shared.pQueueFamilyIndices == two.queueFamilies.data());
    const ImageDesc one = ImageBuilder().AddQueueFamily(1u).Desc();
    CHECK(MakeImageCreateInfo(one).sharingMode == VK_SHARING_MODE_EXCLUSIVE && MakeImageCreateInfo(one).queueFamilyIndexCount == 0u);
    const auto bad = ImageBuilder().SetExtent(8u, 8u).SetExtent(8u, 8u, 0u).SetArrayLayers(0u).AddQueueFamily(2u).AddQueueFamily(2u);
    CHECK(assertions == 3 && bad.Desc().depth == 1u && bad.Desc().arrayLayers == 1u && bad.Desc().queueFamilies.size() == 1u);
    CHECK(ImageBuilder().SetDebugName("volume").SetMemory(MemoryUsage::HostVisible).SetSamples(VK_SAMPLE_COUNT_4_BIT).Desc().samples == VK_SAMPLE_COUNT_4_BIT);
    SetAssertHandler(nullptr);
}

// =====================================================================================================================
// Step 17: the view's type, and its create info
TRACE(step17_types)
{
    ImageDesc d;                                    // 2D, 1 layer, no flags, no view type asked for
    VkImageViewType t = ViewTypeFor(d);             // 2D
    CHECK(t == VK_IMAGE_VIEW_TYPE_2D);
    d.arrayLayers = 6u;
    t = ViewTypeFor(d);                             // 2D_ARRAY: six layers, but not cube-compatible
    CHECK(t == VK_IMAGE_VIEW_TYPE_2D_ARRAY);
    d.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
    t = ViewTypeFor(d);                             // CUBE
    CHECK(t == VK_IMAGE_VIEW_TYPE_CUBE);
    d.arrayLayers = 12u;
    t = ViewTypeFor(d);                             // CUBE_ARRAY: two cubes
    CHECK(t == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY);
    d.arrayLayers = 7u;
    t = ViewTypeFor(d);                             // 2D_ARRAY: not a whole number of cubes
    CHECK(t == VK_IMAGE_VIEW_TYPE_2D_ARRAY);
    WRONG("cube_any", t == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY);
    d.arrayLayers = 6u;
    d.viewType = VK_IMAGE_VIEW_TYPE_2D_ARRAY;
    t = ViewTypeFor(d);                             // 2D_ARRAY: asked for, it wins
    CHECK(t == VK_IMAGE_VIEW_TYPE_2D_ARRAY);
    WRONG("asked_ignored", t == VK_IMAGE_VIEW_TYPE_CUBE);
}

TRACE(step17_view)
{
    VkImage image = reinterpret_cast<VkImage>(uintptr_t{0x42});   // a made-up handle
    ImageBuilder builder;
    builder.SetExtent(512u, 512u).SetFullMipChain().SetArrayLayers(3u);   // 10 levels, 3 layers
    VkImageViewCreateInfo view = MakeImageViewCreateInfo(builder.Desc(), image);
        // image 0x42, viewType 2D_ARRAY, format R8G8B8A8_UNORM, components identity,
        // subresourceRange {COLOR, 0, 10, 0, 3}: every level and every layer, as counts
    CHECK(view.sType == VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO && view.image == image && view.viewType == VK_IMAGE_VIEW_TYPE_2D_ARRAY);
    CHECK(view.format == VK_FORMAT_R8G8B8A8_UNORM && view.components.r == VK_COMPONENT_SWIZZLE_IDENTITY && view.components.a == VK_COMPONENT_SWIZZLE_IDENTITY);
    CHECK(view.subresourceRange.aspectMask == VK_IMAGE_ASPECT_COLOR_BIT && view.subresourceRange.baseMipLevel == 0u &&
          view.subresourceRange.levelCount == 10u && view.subresourceRange.baseArrayLayer == 0u && view.subresourceRange.layerCount == 3u);
}

TRACE(byhand_step17_cases)
{
    ImageDesc volume;
    volume.type = VK_IMAGE_TYPE_3D;
    CHECK(ViewTypeFor(volume) == VK_IMAGE_VIEW_TYPE_3D);
    ImageDesc line;
    line.type = VK_IMAGE_TYPE_1D;
    CHECK(ViewTypeFor(line) == VK_IMAGE_VIEW_TYPE_1D);
    line.arrayLayers = 3u;
    CHECK(ViewTypeFor(line) == VK_IMAGE_VIEW_TYPE_1D_ARRAY);
    ImageDesc four;
    four.arrayLayers = 4u;
    CHECK(ViewTypeFor(four) == VK_IMAGE_VIEW_TYPE_2D_ARRAY);
    ImageDesc eighteen;
    eighteen.arrayLayers = 18u;
    eighteen.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
    CHECK(ViewTypeFor(eighteen) == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY);
    const VkImage image = reinterpret_cast<VkImage>(uintptr_t{0x42});
    const VkComponentMapping swizzle{VK_COMPONENT_SWIZZLE_B, VK_COMPONENT_SWIZZLE_G, VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_ONE};
    const VkImageViewCreateInfo s = MakeImageViewCreateInfo(ImageBuilder().SetComponents(swizzle).Desc(), image);
    CHECK(s.components.r == VK_COMPONENT_SWIZZLE_B && s.components.b == VK_COMPONENT_SWIZZLE_R && s.components.a == VK_COMPONENT_SWIZZLE_ONE);
    CHECK(MakeImageViewCreateInfo(ImageBuilder().SetFormat(VK_FORMAT_D32_SFLOAT).Desc(), image).subresourceRange.aspectMask == VK_IMAGE_ASPECT_DEPTH_BIT);
}

// =====================================================================================================================
// Step 18: an image's memory
TRACE(step18_shape)
{
    VkMemoryRequirements small{256u, 64u, 0x1u};    // 256 bytes at a multiple of 64: Step 1's 1 x 1 image
    MemoryShape a = ImageMemoryShape(small, 1024u, VK_IMAGE_TILING_OPTIMAL);   // size 1024, alignment 1024: one page
    CHECK(a.size == 1024u && a.alignment == 1024u);
    MemoryShape b = ImageMemoryShape(small, 64u, VK_IMAGE_TILING_OPTIMAL);     // 256, 64: already four whole pages
    CHECK(b.size == 256u && b.alignment == 64u);
    MemoryShape c = ImageMemoryShape(small, 1024u, VK_IMAGE_TILING_LINEAR);    // 256, 64: linear, as asked
    CHECK(c.size == 256u && c.alignment == 64u);
}

TRACE(byhand_step18_cases)
{
    const MemoryShape b = ImageMemoryShape(VkMemoryRequirements{2304u, 64u, 0x1u}, 1024u, VK_IMAGE_TILING_OPTIMAL);
    CHECK(b.size == 3072u && b.alignment == 1024u);
    const MemoryShape d = ImageMemoryShape(VkMemoryRequirements{4096u, 4096u, 0x1u}, 1024u, VK_IMAGE_TILING_OPTIMAL);
    CHECK(d.size == 4096u && d.alignment == 4096u);
    WRONG("align_page", d.alignment == 1024u);
    const MemoryShape f = ImageMemoryShape(VkMemoryRequirements{1000u, 16u, 0x1u}, 1u, VK_IMAGE_TILING_OPTIMAL);
    CHECK(f.size == 1000u && f.alignment == 16u);
    const MemoryShape g = ImageMemoryShape(VkMemoryRequirements{2304u, 64u, 0x1u}, 64u, VK_IMAGE_TILING_OPTIMAL);
    CHECK(g.size == 2304u && g.alignment == 64u);
    CHECK((2304u + 1024u - 1u) / 1024u * 1024u == 3072u);   // arithmetic: 3327 / 1024 is 3, times 1024
    // Step 26, By hand: 65536 x 65536 x 4 bytes in 32 bits, and as a VkDeviceSize
    const uint32_t side = 65536u, texel = 4u;
    CHECK(uint32_t(side * side * texel) == 0u && VkDeviceSize{side} * side * texel == (VkDeviceSize{1} << 34));
}

// =====================================================================================================================
// Step 19: an image, for real
TRACE(step19_create)
{
    KIT(false);                                                                  //~
    Captured log;                                                                //~
    Image texture = ImageBuilder().SetExtent(8u, 8u).AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
                        .SetDebugName("texture").Build(device, allocator).Value();
        // Handle() and View() not null; Format() R8G8B8A8_UNORM; Extent() 8 x 8      live allocations 1
        // with the log at Debug: Image 'texture': 8 x 8, VK_FORMAT_R8G8B8A8_UNORM, 1 mip level
    CHECK(texture.Handle() != VK_NULL_HANDLE && texture.View() != VK_NULL_HANDLE && texture.Format() == VK_FORMAT_R8G8B8A8_UNORM);
    CHECK(texture.Extent().width == 8u && texture.Extent().height == 8u && allocator.Stats().liveAllocations == 1u);
    CHECK(log.Has(LogLevel::Debug, "Image 'texture': 8 x 8, VK_FORMAT_R8G8B8A8_UNORM, 1 mip level"));
    Image copies = ImageBuilder().SetExtent(8u, 8u).AddUsage(VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
                       .Build(device, allocator).Value();
        // View() null: an image made only for copies can have no view              live allocations 2
    CHECK(copies.Handle() != VK_NULL_HANDLE && copies.View() == VK_NULL_HANDLE && allocator.Stats().liveAllocations == 2u);
    {
        Image moved = std::move(texture);   // moved owns the image, its view and its memory; texture owns nothing
        CHECK(moved.View() != VK_NULL_HANDLE && texture.Handle() == VK_NULL_HANDLE && texture.View() == VK_NULL_HANDLE);
    }                                       // moved's memory goes back                  live allocations 1
    CHECK(allocator.Stats().liveAllocations == 1u && g_reports.empty());
}

// Step 19: assignment, a usage that allows a view, and the accessors
TRACE(step19_assign)
{
    KIT(false);                                                                  //~
    Image target = ImageBuilder().SetExtent(4u, 4u).AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT).Build(device, allocator).Value();
    Image source = ImageBuilder().SetExtent(8u, 8u).SetSamples(VK_SAMPLE_COUNT_4_BIT)
                       .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT).Build(device, allocator).Value();
        // live allocations 2
    CHECK(allocator.Stats().liveAllocations == 2u);
    target = std::move(source);         // the 4 x 4 image is given back now            live allocations 1
        // target: Extent() 8 x 8, Samples() 4, Usage() COLOR_ATTACHMENT. source: nothing
    CHECK(allocator.Stats().liveAllocations == 1u && target.Extent().width == 8u && target.Samples() == VK_SAMPLE_COUNT_4_BIT);
    CHECK(target.Usage() == VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT && source.Handle() == VK_NULL_HANDLE);
    WRONG("assign_keeps_old", allocator.Stats().liveAllocations == 2u);
    CHECK(g_reports.empty());
}

// Step 19, By hand and further cases: the usages that allow a view; the cube-array refusal; the moves in a vector
TRACE(byhand_step19_cases)
{
    KIT(false);
    for (const VkImageUsageFlags u : {VkImageUsageFlags{VK_IMAGE_USAGE_STORAGE_BIT}, VkImageUsageFlags{VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT},
                                      VkImageUsageFlags{VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT}})
    {
        const Image i = ImageBuilder().SetExtent(8u, 8u).AddUsage(u).Build(device, allocator).Value();
        CHECK(i.View() != VK_NULL_HANDLE);
    }
    const VkFormat depthFormat = device.FindSupportedDepthFormat().Value();
    const Image depth = ImageBuilder().SetExtent(8u, 8u).SetFormat(depthFormat).AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)
                            .Build(device, allocator).Value();
    CHECK(depth.View() != VK_NULL_HANDLE && !depth.IsBorrowed());
    {
        Captured log;
        auto cubes = ImageBuilder().SetExtent(16u, 16u).SetArrayLayers(12u).AddFlags(VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT)
                         .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT).Build(device, allocator);
        CHECK(!cubes && cubes.GetError().Code() == ErrorCode::FeatureUnsupported &&
              cubes.GetError().Detail().find("SetImageCubeArray") != std::string::npos && log.Count(LogLevel::Error) == 1u);
        // the same twelve layers with copies only: no view, so nothing to refuse
        auto plain = ImageBuilder().SetExtent(16u, 16u).SetArrayLayers(12u).AddFlags(VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT)
                         .AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT).Build(device, allocator);
        CHECK(plain && plain->View() == VK_NULL_HANDLE);
    }
    {
        std::vector<Image> kept;
        kept.push_back(ImageBuilder().SetExtent(8u, 8u).AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT).Build(device, allocator).Value());
        kept.push_back(ImageBuilder().SetExtent(8u, 8u).AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT).Build(device, allocator).Value());
    }
    CHECK(allocator.Stats().liveAllocations == 1u);   // only depth is left
    CHECK(g_reports.empty());
    // By hand: a move constructor that leaves the source its allocator: the range is given back twice
    {
        Image first = ImageBuilder().SetExtent(8u, 8u).AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT).Build(device, allocator).Value();
        { Image second = std::move(first); }
        CHECK(allocator.Stats().liveAllocations == 1u);
    }
    std::printf("  step 19 by hand: live %llu, used %llu\n", (unsigned long long)allocator.Stats().liveAllocations,
                (unsigned long long)allocator.Stats().usedBytes);
    CHECK(allocator.Stats().liveAllocations == 1u);
    WRONG("move_keeps_allocator", allocator.Stats().liveAllocations == 0u && allocator.Stats().usedBytes > (uint64_t{1} << 63));
}

// =====================================================================================================================
// Step 20: a borrowed image
TRACE(step20_wrap)
{
    KIT(false);                                                                  //~
    Image owner = ImageBuilder().SetExtent(8u, 8u).AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
                      .Build(device, allocator).Value();                          // live allocations 1
    CHECK(allocator.Stats().liveAllocations == 1u);
    ImageDesc desc;
    desc.extent = {8u, 8u};
    desc.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;   // as a swapchain image's
    {
        Image wrapped = Image::Wrap(device, owner.Handle(), desc).Value();
            // IsBorrowed() true; Handle() is owner's image; a view of its own       live allocations still 1
        CHECK(wrapped.IsBorrowed() && wrapped.Handle() == owner.Handle() && wrapped.View() != VK_NULL_HANDLE);
        CHECK(wrapped.View() != owner.View() && wrapped.Format() == VK_FORMAT_R8G8B8A8_UNORM && wrapped.Usage() == desc.usage);
        CHECK(wrapped.Samples() == VK_SAMPLE_COUNT_1_BIT && allocator.Stats().liveAllocations == 1u);
        WRONG("wrap_not_marked", !wrapped.IsBorrowed());
    }                                    // the wrapper goes; owner's image is not destroyed
    Result<void> cleared = ClearToBlue(owner.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);   // success, no report
    CHECK(cleared && g_reports.empty());
    WRONG("wrap_not_marked", cleared && g_reports.empty());
}

// =====================================================================================================================
// Step 21: two setters, and two rows
TRACE(step21_setters)
{
    KIT(false);                                                                  //~
    const Instance& instance = kit->instance;                                    //~
    DeviceBuilder builder;                     // samplerAnisotropy false, imageCubeArray false
    CHECK(!builder.Desc().features.samplerAnisotropy && !builder.Desc().features.imageCubeArray);
    builder.SetPresentRequired(false);         // no window here: no queue family needs to present (Lesson 10, Step 28)
    builder.SetSamplerAnisotropy(true);        // samplerAnisotropy true
    CHECK(builder.Desc().features.samplerAnisotropy && !builder.Desc().features.imageCubeArray);
    builder.SetImageCubeArray(true);           // imageCubeArray true
    CHECK(builder.Desc().features.imageCubeArray);
    Device cubes = builder.Build(instance).Value();
        // EnabledFeatures(): samplerAnisotropy true, imageCubeArray true
    CHECK(cubes.EnabledFeatures().samplerAnisotropy && cubes.EnabledFeatures().imageCubeArray);
    CHECK(!device.EnabledFeatures().imageCubeArray && !device.EnabledFeatures().samplerAnisotropy);
}

// Step 21: the cube array, made on a device with the feature (Step 19's refusal, now passing)
TRACE(byhand_step21_cubes)
{
    KIT(false, [](DeviceBuilder& b) { b.SetImageCubeArray(true); });
    auto made = ImageBuilder().SetExtent(16u, 16u).SetArrayLayers(12u).AddFlags(VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT)
                    .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT).Build(device, allocator);
    CHECK(made && made->View() != VK_NULL_HANDLE && g_reports.empty());
    WRONG("row_missing", !device.EnabledFeatures().imageCubeArray && !made && made.GetError().Code() == ErrorCode::FeatureUnsupported &&
                         made.GetError().Detail().find("SetImageCubeArray") != std::string::npos && g_reports.empty());
}

// =====================================================================================================================
// Step 22: the sampler described
TRACE(step22_builder)
{
    SamplerBuilder builder;                         // Linear filters and mipmapping, Repeat, anisotropy 1,
                                                    // LODs 0 to VK_LOD_CLAMP_NONE
    CHECK(builder.Desc().magFilter == Filter::Linear && builder.Desc().minFilter == Filter::Linear &&
          builder.Desc().mipmapMode == MipmapMode::Linear && builder.Desc().addressU == AddressMode::Repeat &&
          builder.Desc().addressV == AddressMode::Repeat && builder.Desc().addressW == AddressMode::Repeat);
    CHECK(builder.Desc().maxAnisotropy == 1.0f && builder.Desc().minLod == 0.0f && builder.Desc().maxLod == VK_LOD_CLAMP_NONE);
    builder.SetFilter(Filter::Nearest);             // magFilter and minFilter Nearest
    builder.SetAnisotropy(8.0f);                    // maxAnisotropy 8
    VkSamplerCreateInfo info = MakeSamplerCreateInfo(builder.Desc());
        // magFilter, minFilter VK_FILTER_NEAREST; mipmapMode LINEAR; REPEAT three times;
        // anisotropyEnable VK_TRUE, maxAnisotropy 8
    CHECK(info.sType == VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO && info.magFilter == VK_FILTER_NEAREST && info.minFilter == VK_FILTER_NEAREST);
    CHECK(info.mipmapMode == VK_SAMPLER_MIPMAP_MODE_LINEAR && info.addressModeU == VK_SAMPLER_ADDRESS_MODE_REPEAT &&
          info.addressModeV == VK_SAMPLER_ADDRESS_MODE_REPEAT && info.addressModeW == VK_SAMPLER_ADDRESS_MODE_REPEAT);
    CHECK(info.anisotropyEnable == VK_TRUE && info.maxAnisotropy == 8.0f);
    builder.SetAnisotropy(1.0f);
    info = MakeSamplerCreateInfo(builder.Desc());   // anisotropyEnable VK_FALSE: 1 is off
    CHECK(info.anisotropyEnable == VK_FALSE);
    builder.SetUnnormalizedCoordinates(true);
    std::vector<std::string> problems = ValidateSampler(builder.Desc());
        // 3 messages: 01073 (mipmapping is Linear), 01074 (maxLod is not 0), 01075 (U and V repeat)
    CHECK(problems.size() == 3u && AnyHas(problems, "01073") && AnyHas(problems, "01074") && AnyHas(problems, "01075"));
    WRONG("first_only", problems.size() == 1u && AnyHas(problems, "01073"));
}

TRACE(byhand_step22_cases)
{
    int assertions = 0;
    SetAssertHandler([&assertions](const AssertionInfo&) { ++assertions; });
    VkSamplerReductionModeCreateInfo reduction{};
    reduction.sType = VK_STRUCTURE_TYPE_SAMPLER_REDUCTION_MODE_CREATE_INFO;
    const auto b = SamplerBuilder().SetMagFilter(Filter::Nearest).SetMinFilter(Filter::Linear).SetMipmapMode(MipmapMode::Nearest)
        .SetAddressModes(AddressMode::ClampToBorder, AddressMode::MirroredRepeat, AddressMode::ClampToEdge).SetLodBias(-0.5f)
        .SetLodRange(1.0f, 4.0f).SetCompare(true, VK_COMPARE_OP_GREATER_OR_EQUAL).SetBorderColor(VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE)
        .AddExtensionStruct(&reduction);
    const VkSamplerCreateInfo i = MakeSamplerCreateInfo(b.Desc());
    CHECK(i.magFilter == VK_FILTER_NEAREST && i.minFilter == VK_FILTER_LINEAR && i.mipmapMode == VK_SAMPLER_MIPMAP_MODE_NEAREST);
    CHECK(i.addressModeU == VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER && i.addressModeV == VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT &&
          i.addressModeW == VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
    CHECK(i.mipLodBias == -0.5f && i.minLod == 1.0f && i.maxLod == 4.0f && i.compareEnable == VK_TRUE && i.compareOp == VK_COMPARE_OP_GREATER_OR_EQUAL);
    CHECK(i.borderColor == VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE && i.unnormalizedCoordinates == VK_FALSE && i.pNext == &reduction);
    // the six rules, each broken alone, from a description that breaks none (W left at Repeat)
    const SamplerDesc ok = SamplerBuilder().SetUnnormalizedCoordinates(true).SetFilter(Filter::Nearest).SetMipmapMode(MipmapMode::Nearest)
        .SetLodRange(0.0f, 0.0f).SetAddressModes(AddressMode::ClampToEdge, AddressMode::ClampToBorder, AddressMode::Repeat).Desc();
    const auto okProblems = ValidateSampler(ok);
    CHECK(okProblems.empty());
    WRONG("w_too", okProblems.size() == 1u && AnyHas(okProblems, "01075"));
    auto one = [&](void (*change)(SamplerDesc&), const char* vuid) {
        SamplerDesc d = ok; change(d); const auto p = ValidateSampler(d); return p.size() == 1u && AnyHas(p, vuid);
    };
    CHECK(one([](SamplerDesc& d) { d.magFilter = Filter::Linear; }, "01072"));
    CHECK(one([](SamplerDesc& d) { d.mipmapMode = MipmapMode::Linear; }, "01073"));
    CHECK(one([](SamplerDesc& d) { d.minLod = 1.0f; d.maxLod = 1.0f; }, "01074"));
    CHECK(one([](SamplerDesc& d) { d.addressV = AddressMode::MirroredRepeat; }, "01075"));
    CHECK(one([](SamplerDesc& d) { d.maxAnisotropy = 4.0f; }, "01076"));
    CHECK(one([](SamplerDesc& d) { d.compareEnable = true; }, "01077"));
    SamplerDesc all = ok;
    all.magFilter = Filter::Linear; all.mipmapMode = MipmapMode::Linear; all.maxLod = 2.0f; all.addressU = AddressMode::Repeat;
    all.maxAnisotropy = 4.0f; all.compareEnable = true;
    CHECK(ValidateSampler(all).size() == 6u);
    WRONG("first_only", ValidateSampler(all).size() == 1u);
    CHECK(ValidateSampler(all)[0] == "unnormalised coordinates need the same min and mag filter (VUID-VkSamplerCreateInfo-unnormalizedCoordinates-01072)");
    CHECK(ValidateSampler(SamplerDesc{}).empty());
    const auto bad = SamplerBuilder().SetAnisotropy(0.5f).SetLodRange(3.0f, 1.0f);
    CHECK(assertions == 2 && bad.Desc().maxAnisotropy == 1.0f && bad.Desc().minLod == 0.0f && bad.Desc().maxLod == VK_LOD_CLAMP_NONE);
    CHECK(SamplerBuilder().AddFlags(VK_SAMPLER_CREATE_SUBSAMPLED_BIT_EXT).Desc().flags == VK_SAMPLER_CREATE_SUBSAMPLED_BIT_EXT);
    SetAssertHandler(nullptr);
}

// =====================================================================================================================
// Step 23: what a sampler needs of the device
TRACE(step23_support)
{
    VkPhysicalDeviceLimits limits{};
    limits.maxSamplerAnisotropy = 16.0f;            // the course's GPU's limit (Step 10)
    DeviceFeatures none;                            // samplerAnisotropy false
    DeviceFeatures with;
    with.samplerAnisotropy = true;
    SamplerDesc eight = SamplerBuilder().SetAnisotropy(8.0f).Desc();
    std::vector<std::string> a = MissingSamplerSupport(eight, none, limits);
        // 1: "an anisotropy of 8 needs the samplerAnisotropy feature: DeviceBuilder::SetSamplerAnisotropy(true)
        //     (VUID-VkSamplerCreateInfo-anisotropyEnable-01070)"
    CHECK(a.size() == 1u && a[0] == "an anisotropy of 8 needs the samplerAnisotropy feature: DeviceBuilder::SetSamplerAnisotropy(true) "
                                    "(VUID-VkSamplerCreateInfo-anisotropyEnable-01070)");
    std::vector<std::string> b = MissingSamplerSupport(eight, with, limits);   // none
    CHECK(b.empty());
}

TRACE(byhand_step23_cases)
{
    VkPhysicalDeviceLimits limits{};
    limits.maxSamplerAnisotropy = 16.0f;
    DeviceFeatures none, with;
    with.samplerAnisotropy = true;
    CHECK(MissingSamplerSupport(SamplerDesc{}, none, limits).empty());
    const auto sixteen = MissingSamplerSupport(SamplerBuilder().SetAnisotropy(16.0f).Desc(), with, limits);
    CHECK(sixteen.empty());
    WRONG("limit_inclusive", sixteen.size() == 1u && AnyHas(sixteen, "01071"));
    const auto above = MissingSamplerSupport(SamplerBuilder().SetAnisotropy(17.0f).Desc(), with, limits);
    CHECK(above.size() == 1u && above[0] == "an anisotropy of 17 is above the device's maxSamplerAnisotropy, 16 "
                                            "(VUID-VkSamplerCreateInfo-anisotropyEnable-01071)");
    CHECK(MissingSamplerSupport(SamplerBuilder().SetAnisotropy(17.0f).Desc(), none, limits).size() == 2u);
    CHECK(MissingSamplerSupport(SamplerBuilder().SetAnisotropy(2.5f).Desc(), none, limits)[0].find("anisotropy of 2.5 needs") != std::string::npos);
}

// =====================================================================================================================
// Step 24: a sampler, for real
TRACE(step24_build)
{
    KIT(false);                                                                  //~
    Captured log;                                                                //~
    Sampler plain = SamplerBuilder().SetDebugName("plain").Build(device).Value();
        // Handle() not null. The log, at Debug: Sampler 'plain': linear, anisotropy 1
    CHECK(plain.Handle() != VK_NULL_HANDLE && log.Has(LogLevel::Debug, "Sampler 'plain': linear, anisotropy 1"));
    Result<Sampler> sharp = SamplerBuilder().SetAnisotropy(8.0f).Build(device);
        // FeatureUnsupported: this device was made without SetSamplerAnisotropy(true)
    CHECK(!sharp && sharp.GetError().Code() == ErrorCode::FeatureUnsupported && sharp.GetError().Detail().find("SetSamplerAnisotropy") != std::string::npos);
    Result<Sampler> texel = SamplerBuilder().SetUnnormalizedCoordinates(true).Build(device);
        // InvalidArgument: "the sampler is not valid:", then 01073, 01074 and 01075, each on a line of its own
    CHECK(!texel && texel.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(texel.GetError().Detail() ==
          "the sampler is not valid:\n  unnormalised coordinates need Nearest mipmapping (VUID-VkSamplerCreateInfo-unnormalizedCoordinates-01073)"
          "\n  unnormalised coordinates need both LODs to be 0 (VUID-VkSamplerCreateInfo-unnormalizedCoordinates-01074)"
          "\n  unnormalised coordinates need U and V to clamp, to the edge or the border (VUID-VkSamplerCreateInfo-unnormalizedCoordinates-01075)");
    CHECK(log.Count(LogLevel::Error) == 2u && g_reports.empty());
    Result<Sampler> both = SamplerBuilder().SetUnnormalizedCoordinates(true).SetAnisotropy(8.0f).Build(device);   //~
    CHECK(!both && both.GetError().Code() == ErrorCode::InvalidArgument);
    WRONG("build_order", !both && both.GetError().Code() == ErrorCode::FeatureUnsupported);
}

TRACE(byhand_step24_with)
{
    KIT(false, [](DeviceBuilder& b) { b.SetSamplerAnisotropy(true); });
    auto sharp = SamplerBuilder().SetAnisotropy(8.0f).Build(device);
    CHECK(sharp && sharp->Handle() != VK_NULL_HANDLE && g_reports.empty());
    CHECK(device.Properties().limits.maxSamplerAnisotropy == 16.0f);
}

// =====================================================================================================================
// Step 25: a memory barrier, and a buffer barrier
TRACE(step25_memory)
{
    KIT(true);                                                                   //~
    Buffer a = MakeBuffer(64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
    Buffer b = MakeBuffer(64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
    const VkBufferCopy all{0u, 0u, 64u};                                         //~
    Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        vkCmdFillBuffer(cb, a.Handle(), 0u, 64u, 0xCAFEF00Du);                   // a write, at the CLEAR stage
        RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                            VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);   // the copy waits for the fill
        vkCmdCopyBuffer(cb, a.Handle(), b.Handle(), 1u, &all);                   // a read of a, at the COPY stage
        RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });
    // ran: success. b: 16 words, each 0xCAFEF00D. Synchronization validation: no report
    CHECK(ran && AllAre(Words(b, 16u), 0xCAFEF00Du) && g_reports.empty());
    WRONG("membar_nothing", Reported("SYNC-HAZARD-READ-AFTER-WRITE"));
    WRONG("membar_no_src_access", Reported("SYNC-HAZARD-READ-AFTER-WRITE"));
}

TRACE(step25_buffer)
{
    VkBuffer fake = reinterpret_cast<VkBuffer>(uintptr_t{0x42});   // a made-up handle
    VkBufferMemoryBarrier2 f = MakeBufferBarrier(fake, 16u, 32u,
                                                 VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                                 VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT, VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT);
        // buffer 0x42, bytes 16 to 48 (offset 16, size 32), the four masks as given,
        // both queue families VK_QUEUE_FAMILY_IGNORED
    CHECK(f.sType == VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2 && f.pNext == nullptr && f.buffer == fake && f.offset == 16u && f.size == 32u);
    CHECK(f.srcStageMask == VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT && f.srcAccessMask == VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    CHECK(f.dstStageMask == VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT && f.dstAccessMask == VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT);
    CHECK(f.srcQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED && f.dstQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED);
}

// Step 25, By hand: the buffer barrier on the bytes the copy reads, and on bytes it does not
TRACE(byhand_step25_range)
{
    KIT(true);
    const Buffer a = MakeBuffer(64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
    const Buffer b = MakeBuffer(32u, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
    for (const VkDeviceSize start : {VkDeviceSize{16u}, VkDeviceSize{48u}})
    {
        g_reports.clear();
        auto ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
            vkCmdFillBuffer(cb, a.Handle(), 16u, 32u, 0x5EEDu);
            RecordBufferBarrier(cb, a.Handle(), start, start == 16u ? 32u : 16u, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                                VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
            const VkBufferCopy part{16u, 0u, 32u};
            vkCmdCopyBuffer(cb, a.Handle(), b.Handle(), 1u, &part);
            RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        });
        if (start == 16u) CHECK(ran && AllAre(Words(b, 8u), 0x5EEDu) && g_reports.empty());
        else CHECK(Reported("SYNC-HAZARD-READ-AFTER-WRITE"));   // bytes 48 to 64: the copy's bytes are not ordered
    }
}

// =====================================================================================================================
// Step 26: reading an image back
TRACE(step26_readback)
{
    KIT(true);                                                                   //~
    Image image = ImageBuilder().SetExtent(4u, 4u)
                      .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
                      .Build(device, allocator).Value();
    Result<void> blue = ClearToBlue(image.Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);   // blue, ready to sample
    CHECK(blue);
    Result<std::vector<std::byte>> first = ReadBack(device, allocator, pool, image.Handle(),
                                                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, {4u, 4u});
        // 64 bytes: each texel 0, 0, 255, 255. The image is in SHADER_READ_ONLY_OPTIMAL again
    CHECK(first && first->size() == 64u);
    bool allBlue = true;                                                         //~
    for (size_t i = 0; first && i < first->size(); i += 4u)                      //~
        allBlue = allBlue && (*first)[i] == std::byte{0} && (*first)[i + 1] == std::byte{0} && (*first)[i + 2] == std::byte{255} && (*first)[i + 3] == std::byte{255};   //~
    CHECK(allBlue && g_reports.empty());
    Result<std::vector<std::byte>> second = ReadBack(device, allocator, pool, image.Handle(),
                                                     VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, {4u, 4u});
        // the same 64 bytes, and no report: the first read left the image where it found it
    CHECK(second && *second == *first && g_reports.empty());
    WRONG("readback_no_return", !second && second.GetError().Code() == ErrorCode::ValidationFailed && Reported("VUID-vkCmdDraw-None-09600"));
}
