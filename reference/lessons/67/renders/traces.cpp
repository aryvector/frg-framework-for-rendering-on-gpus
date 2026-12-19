// Lesson 67's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 67 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer files (answer/src), which are linked first, so the answer's definitions are what runs.
// Steps 7 to 10, 13 and 14 need no GPU (the handles in 13 and 14 are made-up numbers, never given to Vulkan). Steps 11
// and 12 run on this machine's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits)) with validation layer 1.4.357 and its
// synchronization checks on, as the tests' MakeKit({}, false, true) makes them, through the engine's own Instance,
// Device, allocator, pool and images, under a messenger that answers VK_FALSE, as an app's does: a reported call goes
// on. Step 15 runs an app through RunApp, offscreen, as the test does.
#include <Commands/Command.hpp>
#include <Commands/Secondary.hpp>
#include <Common/Png.hpp>
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/DeviceFeatureSet.hpp>
#include <Devices/Instance.hpp>
#include <FrameGraph/RenderPass.hpp>
#include <Framework/App.hpp>
#include <Framework/Run.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <functional>
#include <initializer_list>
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
using namespace FRG::FrameGraph;
using namespace FRG::Pipelines;

namespace
{
// stdout unbuffered: a wrong version that crashes still shows the checks it failed before it did
const int unbuffered = std::setvbuf(stdout, nullptr, _IONBF, 0);

constexpr VkPipelineStageFlags2 kColourStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
constexpr VkPipelineStageFlags2 kFragment = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
constexpr VkPipelineStageFlags2 kLate = VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
constexpr VkPipelineStageFlags2 kTests = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
constexpr VkAccessFlags2 kColourWrite = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
constexpr VkAccessFlags2 kColourRead = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT;
constexpr VkAccessFlags2 kInput = VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT;
constexpr VkAccessFlags2 kDepthWrite = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

// The tests' Colour(): RGBA8, load CLEAR, the store given, left in TRANSFER_SRC_OPTIMAL for a copy.
AttachmentDesc Colour(VkAttachmentStoreOp store = VK_ATTACHMENT_STORE_OP_STORE)
{
    AttachmentDesc a;
    a.format = VK_FORMAT_R8G8B8A8_UNORM;
    a.store = store;
    a.finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    return a;
}
AttachmentDesc Depth(VkAttachmentStoreOp store = VK_ATTACHMENT_STORE_OP_STORE)
{
    AttachmentDesc a;
    a.format = VK_FORMAT_D32_SFLOAT;
    a.store = store;
    a.finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    return a;
}
// Step 8's render pass, the one Steps 2 to 4 measured: subpass 0 draws A (0); subpass 1 reads A as input, draws B (1).
RenderPassDesc TwoSubpasses()
{
    RenderPassDesc d;
    d.attachments = {Colour(), Colour()};
    SubpassDesc first, second;
    first.colour = {0u};
    second.input = {0u};
    second.colour = {1u};
    d.subpasses = {first, second};
    return d;
}
const DependencyDesc* Find(const std::vector<DependencyDesc>& deps, uint32_t src, uint32_t dst)
{
    for (const DependencyDesc& d : deps)
        if (d.src == src && d.dst == dst) return &d;
    return nullptr;
}
bool Mentions(const std::vector<std::string>& messages, const std::string& words)
{
    for (const std::string& m : messages)
        if (m.find(words) != std::string::npos) return true;
    return false;
}
const std::string kMissing01 = "subpass 1 reads attachment 0, which subpass 0 wrote: A dependency between subpasses 0 and 1 "
                               "must exist but one is not specified";
const std::string k03089 = "dependency 0: a destination access its stages cannot do (VUID-VkSubpassDependency2-dstAccessMask-03089)";

// ---- the layer's reports, kept; VK_FALSE: the call goes on, as under an app's messenger
std::vector<std::string> g_reports;
VKAPI_ATTR VkBool32 VKAPI_CALL Keep(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                    const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (!(severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)) return VK_FALSE;
    g_reports.push_back(data->pMessageIdName ? data->pMessageIdName : "");
    if (*::trace::Variant()) std::printf("  report: %s\n", g_reports.back().c_str());
    return VK_FALSE;
}
bool Reported(const std::string& id)
{
    return std::any_of(g_reports.begin(), g_reports.end(), [&](const std::string& r) { return r.find(id) != std::string::npos; });
}

// ---- a GPU as the tests' MakeKit({}, false, true) makes one: validation with its synchronization checks, the setting
// the framework adds for what a shader reads; then an allocator and a pool of the graphics family
struct Kit
{
    Instance instance;
    Device   device;
    std::optional<MemoryAllocator> allocator;
    std::optional<CommandPool>     pool;
    VkDebugUtilsMessengerEXT       keep{VK_NULL_HANDLE};
    ~Kit()
    {
        (void)device.WaitIdle();
        pool.reset();
        allocator.reset();
        const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance.Handle(), "vkDestroyDebugUtilsMessengerEXT"));
        if (keep && destroy) destroy(instance.Handle(), keep, nullptr);
    }
};
std::unique_ptr<Kit> MakeKit()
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
    ib.SetApplicationName("lesson 67 traces").SetValidation(true);
    ib.AddOptionalExtension("VK_EXT_validation_features").AddExtensionStruct(&features).AddExtensionStruct(&settings);
    auto instance = ib.Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    auto device = DeviceBuilder().SetPresentRequired(false).Build(*instance);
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
    g_reports.clear();
    return kit;
}
// One 16 x 16 RGBA8 image a render pass can draw into, read as input, and a copy can read.
Image Target16(Kit& kit)
{
    return ImageBuilder().SetExtent(16u, 16u).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .Build(kit.device, *kit.allocator).Value();
}
// A primary command buffer of the kit's pool, begun.
VkCommandBuffer Begun(Kit& kit)
{
    VkCommandBuffer cb = kit.pool->AllocatePrimary().Value();
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
    return cb;
}
// Pixel (8, 8) of each image, in TRANSFER_SRC_OPTIMAL, copied into word k of @p out; then cb ended, run, waited for.
void CopyOutAndRun(Kit& kit, VkCommandBuffer cb, std::initializer_list<const Image*> images, const Buffer& out)
{
    uint32_t k = 0;
    for (const Image* i : images)
    {
        VkBufferImageCopy copy{};
        copy.bufferOffset = 4u * k++;
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        copy.imageOffset = {8, 8, 0};
        copy.imageExtent = {1u, 1u, 1u};
        vkCmdCopyImageToBuffer(cb, i->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.Handle(), 1u, &copy);
    }
    RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    vkEndCommandBuffer(cb);
    VkCommandBufferSubmitInfo c{};
    c.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
    c.commandBuffer = cb;
    VkSubmitInfo2 si{};
    si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
    si.commandBufferInfoCount = 1u;
    si.pCommandBufferInfos = &c;
    vkQueueSubmit2(kit.device.GraphicsQueue().Handle(), 1u, &si, VK_NULL_HANDLE);
    (void)kit.device.WaitIdle();
}
Buffer Readback(Kit& kit)
{
    return BufferBuilder().SetSize(8u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(MemoryUsage::HostVisible)
        .Build(kit.device, *kit.allocator).Value();
}
uint32_t Word(const Buffer& b, uint32_t k)
{
    uint32_t w = 0;
    std::memcpy(&w, static_cast<const char*>(b.MappedData()) + 4u * k, 4u);
    return w;
}

// ---- the log, kept in memory
struct Captured
{
    std::shared_ptr<MemorySink> sink = std::make_shared<MemorySink>();
    Captured() { Log::Reset(); Log::AddSink(sink); }
    ~Captured() { Log::ClearSinks(); Log::Reset(); }
    size_t Count(LogLevel level, const std::string& category) const
    {
        size_t n = 0;
        for (const LogRecord& r : sink->Records()) n += r.level == level && r.category == category;
        return n;
    }
};

// ---- Step 14's messages: each names a VUID of vkCmdExecuteCommands or of VkCommandBufferBeginInfo
const std::string kExec = "(VUID-vkCmdExecuteCommands-";
const std::string kNone = "the secondary was begun for no render pass: it cannot run inside one " + kExec + "pBeginInfo-06020)";
const std::string kOther = "the secondary was begun for another render pass than the primary's, which the check cannot "
                           "show to be compatible " + kExec + "pBeginInfo-06020)";
std::string Past(uint32_t s) { return "the secondary was begun for subpass " + std::to_string(s) + " of a render pass of 2 (VUID-VkCommandBufferBeginInfo-flags-06001)"; }
std::string Wrong(uint32_t s) { return "the secondary was begun for subpass " + std::to_string(s) + ", and runs in subpass 1 " + kExec + "pCommandBuffers-06019)"; }
const std::string kFramebuffer = "the secondary was begun for another framebuffer than the primary's " + kExec + "pCommandBuffers-00099)";
} // namespace

// ================================================================ Step 7: what a subpass does with an attachment
TRACE(step7_use)
{
    SubpassDesc s;
    s.colour = {2u};
    s.input = {0u};
    s.depth = 3u;
    AttachmentUse a = UseIn(s, 2u);   // Colour
    CHECK(a == AttachmentUse::Colour);
    AttachmentUse b = UseIn(s, 0u);   // Input
    CHECK(b == AttachmentUse::Input);
    AttachmentUse c = UseIn(s, 3u);   // Depth
    CHECK(c == AttachmentUse::Depth);
    AttachmentUse n = UseIn(s, 1u);   // None: the subpass names attachment 1 nowhere
    CHECK(n == AttachmentUse::None);
}
// Step 7, By hand: one attachment in two lists; a subpass with no depth
TRACE(byhand_step7)
{
    SubpassDesc both;
    both.colour = {0u};
    both.input = {0u};
    CHECK(UseIn(both, 0u) == AttachmentUse::Colour);
    WRONG("input_first", UseIn(both, 0u) == AttachmentUse::Input);
    SubpassDesc none;
    none.colour = {1u};
    CHECK(!none.depth.has_value());
    CHECK(UseIn(none, 0u) == AttachmentUse::None);
}

// ================================================================ Step 8: the dependencies
TRACE(step8_derive)
{
    AttachmentDesc colour;                                        // load CLEAR, store STORE, from UNDEFINED: the defaults
    CHECK(colour.load == VK_ATTACHMENT_LOAD_OP_CLEAR && colour.store == VK_ATTACHMENT_STORE_OP_STORE);
    CHECK(colour.initialLayout == VK_IMAGE_LAYOUT_UNDEFINED);
    colour.format = VK_FORMAT_R8G8B8A8_UNORM;
    colour.finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;    // ready for the copy after the render pass
    RenderPassDesc d;
    d.attachments = {colour, colour};                             // A is attachment 0, B is 1
    SubpassDesc first, second;
    first.colour = {0u};                                          // subpass 0 draws A
    second.input = {0u};                                          // subpass 1 reads A at its pixel ...
    second.colour = {1u};                                         // ... and draws B
    d.subpasses = {first, second};
    std::vector<DependencyDesc> deps = DeriveDependencies(d, Usage::TransferSource);
        // deps.size(): 2
        // deps[0]: 0 to 1, by region. Source: COLOR_ATTACHMENT_OUTPUT, COLOR_ATTACHMENT_WRITE. Destination:
        //          FRAGMENT_SHADER | COLOR_ATTACHMENT_OUTPUT, INPUT_ATTACHMENT_READ | COLOR_ATTACHMENT_WRITE
        // deps[1]: 1 to VK_SUBPASS_EXTERNAL, not by region. Source: COLOR_ATTACHMENT_OUTPUT | FRAGMENT_SHADER,
        //          COLOR_ATTACHMENT_WRITE. Destination: COPY, TRANSFER_READ
    CHECK(deps.size() == 2u);
    CHECK(deps[0].src == 0u && deps[0].dst == 1u && deps[0].byRegion);
    CHECK(deps[0].srcStage == kColourStage && deps[0].srcAccess == kColourWrite);
    CHECK(deps[0].dstStage == (kFragment | kColourStage) && deps[0].dstAccess == (kInput | kColourWrite));
    CHECK(deps[1].src == 1u && deps[1].dst == VK_SUBPASS_EXTERNAL && !deps[1].byRegion);
    CHECK(deps[1].srcStage == (kColourStage | kFragment) && deps[1].srcAccess == kColourWrite);
    CHECK(deps[1].dstStage == VK_PIPELINE_STAGE_2_COPY_BIT && deps[1].dstAccess == VK_ACCESS_2_TRANSFER_READ_BIT);
    WRONG("reads_in_source", deps[0].srcAccess == (kColourRead | kColourWrite));
    WRONG("no_store", deps[0].dstStage == kFragment && deps[0].dstAccess == kInput);
}
// Step 8's further cases, from the tests
TRACE(byhand_step8_cases)
{
    // A written by 0 and by 1, read by 2: colour after colour, and every earlier use
    RenderPassDesc ww;
    ww.attachments = {Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE), Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE)};
    SubpassDesc w0, w1, w2;
    w0.colour = {0u};
    w1.colour = {0u};
    w2.input = {0u};
    w2.colour = {1u};
    ww.subpasses = {w0, w1, w2};
    const auto dww = DeriveDependencies(ww, Usage::TransferSource);
    CHECK(Find(dww, 0u, 1u) && Find(dww, 0u, 1u)->dstStage == kColourStage);
    CHECK(Find(dww, 0u, 1u) && Find(dww, 0u, 1u)->dstAccess == (kColourRead | kColourWrite));
    CHECK(Find(dww, 1u, 2u) != nullptr && Find(dww, 0u, 2u) != nullptr && dww.size() == 3u);
    // both stores DONT_CARE: nothing to external; the store still a write at subpass 1
    RenderPassDesc dc = TwoSubpasses();
    dc.attachments = {Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE), Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE)};
    const auto ddc = DeriveDependencies(dc, Usage::TransferSource);
    CHECK(Find(ddc, 1u, VK_SUBPASS_EXTERNAL) == nullptr);
    CHECK(ddc.size() == 1u && ddc[0].dstStage == (kFragment | kColourStage) && ddc[0].dstAccess == (kInput | kColourWrite));
    // A's store NONE, loaded with LOAD: subpass 0 drew A, so the store writes
    RenderPassDesc none = TwoSubpasses();
    none.attachments[0].store = VK_ATTACHMENT_STORE_OP_NONE;
    none.attachments[0].load = VK_ATTACHMENT_LOAD_OP_LOAD;
    none.attachments[0].initialLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    const auto dn = DeriveDependencies(none, Usage::TransferSource);
    CHECK(Find(dn, 0u, 1u) && Find(dn, 0u, 1u)->dstAccess == (kInput | kColourWrite));
    WRONG("none_never_writes", Find(dn, 0u, 1u) && Find(dn, 0u, 1u)->dstAccess == kInput);
    // depth written by 0, read as input by 1, stored; B DONT_CARE
    RenderPassDesc dep;
    dep.attachments = {Depth(), Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE)};
    SubpassDesc f, s;
    f.depth = 0u;
    s.input = {0u};
    s.colour = {1u};
    dep.subpasses = {f, s};
    const auto dd = DeriveDependencies(dep, Usage::TransferSource);
    CHECK(Find(dd, 0u, 1u) && Find(dd, 0u, 1u)->dstStage == (kFragment | kLate));
    CHECK(Find(dd, 0u, 1u) && Find(dd, 0u, 1u)->dstAccess == (kInput | kDepthWrite));
    CHECK(Find(dd, 0u, 1u) && Find(dd, 0u, 1u)->srcStage == kTests && Find(dd, 0u, 1u)->srcAccess == kDepthWrite);
    CHECK(Find(dd, 1u, VK_SUBPASS_EXTERNAL) && Find(dd, 1u, VK_SUBPASS_EXTERNAL)->srcStage == (kFragment | kLate));
    CHECK(Find(dd, 1u, VK_SUBPASS_EXTERNAL) && Find(dd, 1u, VK_SUBPASS_EXTERNAL)->srcAccess == kDepthWrite);
    // the same, depth's store NONE, loaded: the depth use wrote it
    dep.attachments[0].store = VK_ATTACHMENT_STORE_OP_NONE;
    dep.attachments[0].load = VK_ATTACHMENT_LOAD_OP_LOAD;
    dep.attachments[0].initialLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    const auto dd2 = DeriveDependencies(dep, Usage::TransferSource);
    CHECK(Find(dd2, 0u, 1u) && Find(dd2, 0u, 1u)->dstAccess == (kInput | kDepthWrite));
    // subpasses that share nothing; attachment 2 stored, used by none
    RenderPassDesc apart;
    apart.attachments = {Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE), Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE), Colour()};
    SubpassDesc a0, a1;
    a0.colour = {0u};
    a1.colour = {1u};
    apart.subpasses = {a0, a1};
    CHECK(DeriveDependencies(apart, Usage::TransferSource).empty());
    // colour and depth from 0, both read as input by 1: merged into one
    RenderPassDesc two;
    two.attachments = {Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE), Depth(VK_ATTACHMENT_STORE_OP_DONT_CARE),
                       Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE)};
    SubpassDesc t0, t1;
    t0.colour = {0u};
    t0.depth = 1u;
    t1.input = {0u, 1u};
    t1.colour = {2u};
    two.subpasses = {t0, t1};
    const auto dt = DeriveDependencies(two, Usage::TransferSource);
    CHECK(dt.size() == 1u && dt[0].srcStage == (kColourStage | kTests) && dt[0].srcAccess == (kColourWrite | kDepthWrite));
    CHECK(dt.size() == 1u && dt[0].dstStage == (kFragment | kColourStage | kLate) && dt[0].byRegion);
    // A written by 0, read by 1 and 2, its store NONE
    RenderPassDesc reads;
    reads.attachments = {Colour(VK_ATTACHMENT_STORE_OP_NONE), Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE)};
    SubpassDesc w, r1, r2;
    w.colour = {0u};
    r1.input = {0u};
    r1.colour = {1u};
    r2.input = {0u};
    reads.subpasses = {w, r1, r2};
    const auto dr = DeriveDependencies(reads, Usage::TransferSource);
    CHECK(Find(dr, 0u, 1u) != nullptr && Find(dr, 0u, 2u) != nullptr);
    CHECK(Find(dr, 1u, 2u) && Find(dr, 1u, 2u)->dstAccess == (kInput | kColourWrite) && Find(dr, 1u, 2u)->srcAccess == 0u);
    WRONG("store_everywhere", Find(dr, 1u, 2u) && Find(dr, 1u, 2u)->srcAccess == kColourWrite);
    // the same, but A written by nobody: loaded, read by 1 and 2
    RenderPassDesc kept = reads;
    kept.subpasses[0].colour = {1u};
    kept.attachments[0].load = VK_ATTACHMENT_LOAD_OP_LOAD;
    kept.attachments[0].initialLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    CHECK(Find(DeriveDependencies(kept, Usage::TransferSource), 1u, 2u) == nullptr);
    kept.attachments[0].load = VK_ATTACHMENT_LOAD_OP_CLEAR;
    CHECK(Find(DeriveDependencies(kept, Usage::TransferSource), 1u, 2u) != nullptr);
    kept.attachments[0].load = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    CHECK(Find(DeriveDependencies(kept, Usage::TransferSource), 1u, 2u) != nullptr);
    // the order: attachment 0's 1 to 2 is found before attachment 1's 0 to 1
    RenderPassDesc order;
    order.attachments = {Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE), Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE)};
    SubpassDesc o0, o1, o2;
    o0.colour = {1u};
    o1.colour = {0u};
    o1.input = {1u};
    o2.input = {0u};
    order.subpasses = {o0, o1, o2};
    const auto dor = DeriveDependencies(order, Usage::TransferSource);
    CHECK(dor.size() == 2u && dor[0].src == 0u && dor[0].dst == 1u && dor[1].src == 1u && dor[1].dst == 2u);
    WRONG("unsorted", dor.size() == 2u && dor[0].src == 1u && dor[0].dst == 2u);
    // Present after: the destination is StageAccessFor(Present)'s row
    const auto dp = DeriveDependencies(TwoSubpasses(), Usage::Present);
    const StageAccess present = StageAccessFor(Usage::Present);
    CHECK(Find(dp, 1u, VK_SUBPASS_EXTERNAL) && Find(dp, 1u, VK_SUBPASS_EXTERNAL)->dstStage == present.stage);
    CHECK(Find(dp, 1u, VK_SUBPASS_EXTERNAL) && Find(dp, 1u, VK_SUBPASS_EXTERNAL)->dstAccess == present.access);
}

// ================================================================ Step 9: the checks
TRACE(step9_validate)
{
    RenderPassDesc d = TwoSubpasses(); //~
    std::vector<std::string> m = ValidateRenderPass(d);
        // m: one message, "subpass 1 reads attachment 0, which subpass 0 wrote: A dependency between subpasses
        //    0 and 1 must exist but one is not specified"
    CHECK(m == std::vector<std::string>{kMissing01});
    d.dependencies = DeriveDependencies(d, Usage::TransferSource);
    m = ValidateRenderPass(d);                                                   // m: empty
    CHECK(m.empty());
    d.dependencies[0].dstStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;   // Step 3's case 4
    m = ValidateRenderPass(d);
        // m: "dependency 0: a destination access its stages cannot do
        //    (VUID-VkSubpassDependency2-dstAccessMask-03089)", then the missing dependency's message again
    CHECK(m == (std::vector<std::string>{k03089, kMissing01}));
}
// Step 9's further cases, from the tests, and its By-hand answers
TRACE(byhand_step9)
{
    RenderPassDesc range = TwoSubpasses();
    range.subpasses[1].colour = {5u};
    CHECK(Mentions(ValidateRenderPass(range), "subpass 1: colour attachment 5: there are only 2 attachments"));
    RenderPassDesc noAspect = TwoSubpasses();
    noAspect.subpasses[0].depth = 1u;
    CHECK(Mentions(ValidateRenderPass(noAspect), "subpass 0: depth attachment 1 has a format with no depth aspect"));
    RenderPassDesc depthColour = TwoSubpasses();
    depthColour.attachments[1].format = VK_FORMAT_D32_SFLOAT;
    CHECK(Mentions(ValidateRenderPass(depthColour), "subpass 1: colour attachment 1 has a depth format"));
    RenderPassDesc depthInput;
    depthInput.attachments = {Depth(), Colour()};
    SubpassDesc f, s;
    f.depth = 0u;
    s.input = {0u};
    s.colour = {1u};
    depthInput.subpasses = {f, s};
    depthInput.dependencies = DeriveDependencies(depthInput, Usage::TransferSource);
    CHECK(ValidateRenderPass(depthInput).empty());
    RenderPassDesc feedback = TwoSubpasses();
    feedback.subpasses[1].colour = {0u};
    CHECK(Mentions(ValidateRenderPass(feedback), "subpass 1: attachment 0 is both colour and input: a feedback loop, which this engine does not support"));
    RenderPassDesc back = TwoSubpasses();
    back.dependencies = DeriveDependencies(back, Usage::TransferSource);
    back.dependencies.push_back(DependencyDesc{1u, 0u, kColourStage, kColourWrite, kColourStage, kColourWrite, true});
    CHECK(Mentions(ValidateRenderPass(back), "dependency 2: from subpass 1 to the earlier subpass 0 (VUID-VkSubpassDependency2-srcSubpass-03084)"));
    RenderPassDesc src = TwoSubpasses();
    src.dependencies = DeriveDependencies(src, Usage::TransferSource);
    src.dependencies[0].srcStage = kFragment;
    CHECK(ValidateRenderPass(src) == std::vector<std::string>{"dependency 0: a source access its stages cannot do (VUID-VkSubpassDependency2-srcAccessMask-03088)"});
    RenderPassDesc all = TwoSubpasses();
    all.dependencies = DeriveDependencies(all, Usage::TransferSource);
    all.dependencies[0].dstStage = VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT;
    CHECK(ValidateRenderPass(all).empty());
    WRONG("no_all_graphics", ValidateRenderPass(all) == std::vector<std::string>{k03089});
    RenderPassDesc three;                                         // 0 writes A, 1 writes B, 2 reads A; only 1 to 2
    three.attachments = {Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE), Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE)};
    SubpassDesc s0, s1, s2;
    s0.colour = {0u};
    s1.colour = {1u};
    s2.input = {0u};
    three.subpasses = {s0, s1, s2};
    three.dependencies = {DependencyDesc{1u, 2u, kColourStage, kColourWrite, kFragment, kInput, true}};
    CHECK(Mentions(ValidateRenderPass(three), "A dependency between subpasses 0 and 2 must exist but one is not specified"));
    // By hand: two writers of A, 0 and 1, 2 reads it, and a dependency from 1 to 2 alone
    RenderPassDesc twice = three;
    twice.subpasses[1].colour = {0u};
    const auto mt = ValidateRenderPass(twice);
    CHECK(mt.empty());
    WRONG("first_writer", mt == std::vector<std::string>{"subpass 2 reads attachment 0, which subpass 0 wrote: A dependency "
                                                         "between subpasses 0 and 2 must exist but one is not specified"});
}

// ================================================================ Step 10: the create info
TRACE(step10_create_info)
{
    RenderPassDesc d = TwoSubpasses(); //~
    d.dependencies = DeriveDependencies(d, Usage::TransferSource); //~
    RenderPassStorage out;
    VkRenderPassCreateInfo2 ci = MakeRenderPassCreateInfo(d, out);
        // ci: 2 attachments, 2 subpasses, 2 dependencies, each array the data() of one of out's vectors
    CHECK(ci.sType == VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO_2);
    CHECK(ci.attachmentCount == 2u && ci.subpassCount == 2u && ci.dependencyCount == 2u);
    CHECK(ci.pAttachments == out.attachments.data() && ci.pSubpasses == out.subpasses.data());
    CHECK(ci.pDependencies == out.dependencies.data());
    const VkAttachmentReference2& read = ci.pSubpasses[1].pInputAttachments[0];
        // read: attachment 0, layout SHADER_READ_ONLY_OPTIMAL, aspect COLOR
    CHECK(read.attachment == 0u && read.layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    CHECK(read.aspectMask == VK_IMAGE_ASPECT_COLOR_BIT);
    const VkAttachmentReference2& drawn = ci.pSubpasses[1].pColorAttachments[0];
        // drawn: attachment 1, layout COLOR_ATTACHMENT_OPTIMAL
    CHECK(drawn.attachment == 1u && drawn.layout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    const VkSubpassDependency2& first = ci.pDependencies[0];
        // first: srcSubpass 0, dstSubpass 1, dependencyFlags BY_REGION; its masks in its pNext
    CHECK(first.srcSubpass == 0u && first.dstSubpass == 1u && first.dependencyFlags == VK_DEPENDENCY_BY_REGION_BIT);
    const auto* masks = static_cast<const VkMemoryBarrier2*>(first.pNext);
        // masks: sType MEMORY_BARRIER_2, the four masks of Step 8's deps[0]
    CHECK(masks != nullptr);
    WRONG("no_barrier_chain", masks == nullptr);
    WRONG("no_reserve", ci.pSubpasses[0].pColorAttachments != out.references.data());
    CHECK(ci.pSubpasses[0].pColorAttachments == out.references.data());
    if (masks == nullptr) return; //~
    CHECK(masks->sType == VK_STRUCTURE_TYPE_MEMORY_BARRIER_2);
    CHECK(masks->srcStageMask == kColourStage && masks->srcAccessMask == kColourWrite);
    CHECK(masks->dstStageMask == (kFragment | kColourStage) && masks->dstAccessMask == (kInput | kColourWrite));
}
// Step 10's further cases, from the tests
TRACE(byhand_step10)
{
    RenderPassDesc d = TwoSubpasses();
    d.dependencies = DeriveDependencies(d, Usage::TransferSource);
    RenderPassStorage st;
    const VkRenderPassCreateInfo2 ci = MakeRenderPassCreateInfo(d, st);
    CHECK(ci.pAttachments[0].finalLayout == VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    CHECK(ci.pDependencies[1].dstSubpass == VK_SUBPASS_EXTERNAL && ci.pDependencies[1].dependencyFlags == 0u);
    RenderPassDesc two;
    two.attachments = {Colour(), Colour()};
    SubpassDesc both;
    both.colour = {0u, 1u};
    two.subpasses = {both};
    RenderPassStorage st2;
    const VkRenderPassCreateInfo2 ci2 = MakeRenderPassCreateInfo(two, st2);
    CHECK(ci2.pSubpasses[0].colorAttachmentCount == 2u);
    CHECK(ci2.pSubpasses[0].pColorAttachments[0].attachment == 0u && ci2.pSubpasses[0].pColorAttachments[1].attachment == 1u);
    CHECK(ci2.pSubpasses[0].pDepthStencilAttachment == nullptr);
    RenderPassDesc deep;
    AttachmentDesc depth = Depth();
    depth.load = VK_ATTACHMENT_LOAD_OP_LOAD;
    depth.initialLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    deep.attachments = {Colour(), depth};
    SubpassDesc tested, reads;
    tested.colour = {0u};
    tested.depth = 1u;
    reads.input = {1u};
    reads.colour = {0u};
    deep.subpasses = {tested, reads};
    RenderPassStorage st3;
    const VkRenderPassCreateInfo2 ci3 = MakeRenderPassCreateInfo(deep, st3);
    CHECK(ci3.pAttachments[0].loadOp == VK_ATTACHMENT_LOAD_OP_CLEAR && ci3.pAttachments[1].loadOp == VK_ATTACHMENT_LOAD_OP_LOAD);
    CHECK(ci3.pAttachments[1].initialLayout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
    CHECK(ci3.pAttachments[1].stencilLoadOp == VK_ATTACHMENT_LOAD_OP_DONT_CARE);
    CHECK(ci3.pAttachments[1].stencilStoreOp == VK_ATTACHMENT_STORE_OP_DONT_CARE);
    CHECK(ci3.pSubpasses[0].pDepthStencilAttachment != nullptr);
    if (ci3.pSubpasses[0].pDepthStencilAttachment == nullptr) return;
    CHECK(ci3.pSubpasses[0].pDepthStencilAttachment->attachment == 1u);
    CHECK(ci3.pSubpasses[0].pDepthStencilAttachment->layout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
    CHECK(ci3.pSubpasses[0].pDepthStencilAttachment->aspectMask == VK_IMAGE_ASPECT_DEPTH_BIT);
    CHECK(ci3.pSubpasses[1].pInputAttachments[0].aspectMask == VK_IMAGE_ASPECT_DEPTH_BIT);
    CHECK(ci3.pSubpasses[1].pDepthStencilAttachment == nullptr);
    CHECK(ci3.pSubpasses[0].pipelineBindPoint == VK_PIPELINE_BIND_POINT_GRAPHICS);
}

// ================================================================ Step 11: the objects
TRACE(step11_objects)
{
    if (*trace::Variant() && std::strcmp(trace::Variant(), "no_validation")) return; //~
    auto kit = MakeKit(); //~
    const Device& device = kit->device; //~
    const Image a = Target16(*kit), b = Target16(*kit); //~
    Captured log; //~
    RenderPassDesc d = TwoSubpasses(); //~
    Result<RenderPass> refused = RenderPass::Create(device, d);
        // no value: InvalidArgument, "the render pass is not valid:\n  subpass 1 reads attachment 0, which subpass 0
        // wrote: A dependency between subpasses 0 and 1 must exist but one is not specified"; logged once
    CHECK(!refused.HasValue() && refused.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(!refused.HasValue() && refused.GetError().Detail() == "the render pass is not valid:\n  " + kMissing01);
    CHECK(log.Count(LogLevel::Error, "RenderPass") == 1u);
    WRONG("no_validation", refused.HasValue() && log.Count(LogLevel::Error, "RenderPass") == 0u && g_reports.empty());
    d.dependencies = DeriveDependencies(d, Usage::TransferSource);
    Result<RenderPass> pass = RenderPass::Create(device, d);              // made; pass->SubpassCount(): 2
    CHECK(pass.HasValue() && pass->Handle() != VK_NULL_HANDLE && pass->SubpassCount() == 2u);
    const VkImageView views[2]{a.View(), b.View()};                       // A and B: two 16 x 16 RGBA8 images
    Result<Framebuffer> framebuffer = Framebuffer::Create(device, *pass, views, VkExtent2D{16u, 16u});
        // made; the layer reports nothing
    CHECK(framebuffer.HasValue() && framebuffer->Handle() != VK_NULL_HANDLE);
    CHECK(g_reports.empty());
}

// ================================================================ Step 12: beginning, moving on, ending
TRACE(step12_record)
{
    if (*trace::Variant() && std::strcmp(trace::Variant(), "next_records_nothing") && std::strcmp(trace::Variant(), "one_clear")) return; //~
    auto kit = MakeKit(); //~
    RenderPassDesc d = TwoSubpasses(); //~
    d.dependencies = DeriveDependencies(d, Usage::TransferSource); //~
    const RenderPass pass = RenderPass::Create(kit->device, d).Value(); //~
    const Image a = Target16(*kit), b = Target16(*kit); //~
    const VkImageView views[2]{a.View(), b.View()}; //~
    const Framebuffer framebuffer = Framebuffer::Create(kit->device, pass, views, VkExtent2D{16u, 16u}).Value(); //~
    const Buffer out = Readback(*kit); //~
    VkCommandBuffer cb = Begun(*kit); //~
    VkClearValue clears[2]{};
    clears[0].color = {{0.f, 1.f, 0.f, 1.f}};                             // A: green
    clears[1].color = {{1.f, 0.f, 0.f, 1.f}};                             // B: red
    BeginRenderPass(cb, pass, framebuffer, VkRect2D{{0, 0}, {16u, 16u}}, clears);   // recorded: subpass 0 begins
    NextSubpass(cb);                                                      // recorded: subpass 1 begins
    EndRenderPass(cb);                                                    // recorded: the render pass ends
        // run, then pixel (8, 8) of each copied out: A green, B red; the layer reported nothing
    CopyOutAndRun(*kit, cb, {&a, &b}, out); //~
    CHECK(Word(out, 0u) == 0xFF00FF00u);
    CHECK(Word(out, 1u) == 0xFF0000FFu);
    CHECK(g_reports.empty());
    WRONG("next_records_nothing", Reported("VUID-vkCmdEndRenderPass2-None-03103"));
    WRONG("one_clear", Reported("VUID-VkRenderPassBeginInfo-clearValueCount-00902"));
}

// ================================================================ Step 13: a pipeline for a render pass
TRACE(step13_pipeline)
{
    const VkRenderPass pass = reinterpret_cast<VkRenderPass>(uintptr_t{0x50});   // made up: nothing reaches Vulkan
    GraphicsPipelineBuilder builder;
    builder.AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).SetRenderPass(pass, 1u);
        // builder.Desc(): renderPass 0x50, subpass 1
    CHECK(builder.Desc().renderPass == pass && builder.Desc().subpass == 1u);
    GraphicsPipelineAssembly out;
    AssembleGraphicsPipeline(builder.Desc(), {}, VK_NULL_HANDLE, out);
        // out.info: renderPass 0x50, subpass 1, pNext null: no VkPipelineRenderingCreateInfo
    CHECK(out.info.renderPass == pass && out.info.subpass == 1u);
    CHECK(out.info.pNext == nullptr);
    CHECK(out.colorBlend.attachmentCount == 1u);
    WRONG("rendering_too", out.info.pNext == &out.rendering);
}
// Step 13's further cases
TRACE(byhand_step13)
{
    GraphicsPipelineBuilder plain;
    plain.AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);
    GraphicsPipelineAssembly a;
    AssembleGraphicsPipeline(plain.Desc(), {}, VK_NULL_HANDLE, a);
    CHECK(a.info.pNext == &a.rendering && a.info.renderPass == VK_NULL_HANDLE && a.info.subpass == 0u);
    VkPipelineRobustnessCreateInfo extra{};
    extra.sType = VK_STRUCTURE_TYPE_PIPELINE_ROBUSTNESS_CREATE_INFO;
    GraphicsPipelineBuilder mine;
    mine.AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).AddExtensionStruct(&extra)
        .SetRenderPass(reinterpret_cast<VkRenderPass>(uintptr_t{0x50}), 0u);
    GraphicsPipelineAssembly b;
    AssembleGraphicsPipeline(mine.Desc(), {}, VK_NULL_HANDLE, b);
    CHECK(b.info.pNext == &extra);
    GraphicsPipelineBuilder dflt;
    dflt.SetRenderPass(reinterpret_cast<VkRenderPass>(uintptr_t{0x50}));
    CHECK(dflt.Desc().subpass == 0u);
}

// ================================================================ Step 14: a secondary inside a render pass
TRACE(step14_secondary)
{
    const VkRenderPass pass = reinterpret_cast<VkRenderPass>(uintptr_t{0x10});          // made-up handles:
    const VkFramebuffer framebuffer = reinterpret_cast<VkFramebuffer>(uintptr_t{0x20});  // nothing reaches Vulkan
    VkCommandBufferInheritanceInfo info = MakeInheritanceInfo(InheritedQueries{}, InheritedRenderPass{pass, 1u, framebuffer});
        // info: renderPass 0x10, subpass 1, framebuffer 0x20; pNext null and no queries: Lesson 61's part
    CHECK(info.sType == VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO);
    CHECK(info.renderPass == pass && info.subpass == 1u && info.framebuffer == framebuffer);
    CHECK(info.pNext == nullptr && info.occlusionQueryEnable == VK_FALSE && info.pipelineStatistics == 0u);
    std::vector<AssertionInfo> fired; //~
    SetAssertHandler([&](const AssertionInfo& i) { fired.push_back(i); }); //~
    std::optional<Captured> quiet; //~
    quiet.emplace(); //~
    CommandBuffer cb;                                                     // no buffer at all: it is never reached
    Result<void> refused = BeginSecondary(cb, InheritedRenderPass{});
        // no value: InvalidArgument; AssertionFailed was called once, its condition "a render pass to inherit"
    SetAssertHandler(nullptr); //~
    quiet.reset(); //~
    CHECK(!refused.HasValue() && refused.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(fired.size() == 1u && fired[0].condition == "a render pass to inherit");
    InheritedRenderPass primary{pass, 1u, framebuffer};                  // the primary runs subpass 1 of a render pass of 2
    std::vector<std::string> fits = ValidateSecondaryInRenderPass(primary, 2u, {pass, 1u, VK_NULL_HANDLE});
        // fits: empty: a framebuffer not known when the secondary was recorded is no mistake
    CHECK(fits.empty());
    std::vector<std::string> wrong = ValidateSecondaryInRenderPass(primary, 2u, {pass, 0u, framebuffer});
        // wrong: "the secondary was begun for subpass 0, and runs in subpass 1
        //        (VUID-vkCmdExecuteCommands-pCommandBuffers-06019)"
    CHECK(wrong == std::vector<std::string>{Wrong(0u)});
}
// Step 14's further cases (the test's), and its By-hand answers
TRACE(byhand_step14)
{
    const auto pass = [](uintptr_t v) { return reinterpret_cast<VkRenderPass>(v); };
    const auto frame = [](uintptr_t v) { return reinterpret_cast<VkFramebuffer>(v); };
    const InheritedRenderPass primary{pass(0x10), 1u, frame(0x20)};
    const auto check = [&](const InheritedRenderPass& s) { return ValidateSecondaryInRenderPass(primary, 2u, s); };
    CHECK(check(primary).empty());
    CHECK(check({VK_NULL_HANDLE, 7u, frame(0x21)}) == std::vector<std::string>{kNone});
    WRONG("no_stop_without_pass", check({VK_NULL_HANDLE, 7u, frame(0x21)}) == (std::vector<std::string>{kNone, kOther, Past(7u)}));
    CHECK(check({pass(0x11), 1u, frame(0x20)}) == std::vector<std::string>{kOther});
    CHECK(check({pass(0x10), 2u, frame(0x20)}) == std::vector<std::string>{Past(2u)});
    CHECK(check({pass(0x10), 1u, frame(0x21)}) == std::vector<std::string>{kFramebuffer});
    CHECK(check({pass(0x11), 0u, frame(0x21)}) == (std::vector<std::string>{kOther, Wrong(0u), kFramebuffer}));
    CHECK(check({pass(0x11), 2u, frame(0x21)}) == (std::vector<std::string>{kOther, Past(2u)}));
    WRONG("no_stop_past", check({pass(0x11), 2u, frame(0x21)}) == (std::vector<std::string>{kOther, Past(2u), Wrong(2u), kFramebuffer}));
    // MakeInheritanceInfo with the defaults: subpass 0, framebuffer null
    const VkCommandBufferInheritanceInfo d = MakeInheritanceInfo(InheritedQueries{}, InheritedRenderPass{pass(0x10)});
    CHECK(d.renderPass == pass(0x10) && d.subpass == 0u && d.framebuffer == VK_NULL_HANDLE && d.pNext == nullptr);
}

// ================================================================ Step 15: framebuffers for the app's targets
namespace
{
// The test's PassApp: a render pass whose attachment 0 is the target, cleared to magenta each frame; its framebuffers
// are made by the trace's lines (make).
class PassProbe final : public FRG::Framework::App
{
public:
    PassProbe() : App("PassApp", "A render pass on the app's targets") {}
    using App::MakeTargetFramebuffers;
    using App::TargetImages;
    std::optional<RenderPass> pass;
    std::function<Result<std::vector<Framebuffer>>(PassProbe&)> make;
    std::vector<Framebuffer> framebuffers;
    Result<void> Setup() override
    {
        if (auto made = CreateDevice(DeviceFeatureSet{}); !made) return made;
        RenderPassDesc d;
        AttachmentDesc target;
        target.format = TargetFormat();
        target.finalLayout = TargetImages().front().FinalLayout();
        d.attachments = {target};
        SubpassDesc only;
        only.colour = {0u};
        d.subpasses = {only};
        d.dependencies = DeriveDependencies(d, Usage::TransferSource);
        auto made = RenderPass::Create(Device(), d);
        if (!made) return made.GetError();
        pass.emplace(std::move(made).Value());
        auto f = make(*this);
        if (!f) return f.GetError();
        framebuffers = std::move(f).Value();
        return Ok();
    }
    Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override
    {
        const VkCommandBuffer cb = frame.CommandBuffer();
        VkCommandBufferBeginInfo begin{};
        begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        vkBeginCommandBuffer(cb, &begin);
        VkClearValue magenta{};
        magenta.color.float32[0] = 1.f; magenta.color.float32[2] = 1.f; magenta.color.float32[3] = 1.f;
        BeginRenderPass(cb, *pass, framebuffers[frame.Target().Index()], frame.Target().Area(), std::span<const VkClearValue>(&magenta, 1u));
        EndRenderPass(cb);
        vkEndCommandBuffer(cb);
        return frame.Submit(cb);
    }
};
} // namespace
TRACE(step15_targets)
{
    if (*trace::Variant()) return; //~
    const std::filesystem::path folder = std::filesystem::current_path() / "run-step15"; //~
    std::filesystem::remove_all(folder); //~
    size_t count = 0u, targets = 0u; //~
    const char* argv[]{"passapp", "--frames", "3", "--width", "16", "--height", "16"}; //~
    const int code = FRG::Framework::RunApp([&] { auto p = std::make_unique<PassProbe>(); p->make = [&](PassProbe& app) -> Result<std::vector<Framebuffer>> { //~
    Result<std::vector<Framebuffer>> made = app.MakeTargetFramebuffers(*app.pass);
        // offscreen: one framebuffer, for the one target; frame 2's capture is the clear, magenta
    if (made) count = made->size(); //~
    targets = app.TargetImages().size(); //~
    return made; //~
    }; return std::unique_ptr<FRG::Framework::App>(std::move(p)); }, 7, argv, folder); //~
    CHECK(code == 0);
    CHECK(count == 1u && targets == 1u);
    FRG::Common::Picture picture; //~
    CHECK(FRG::Common::ReadPng(folder / "Output" / "PassApp_frame0002.png", picture));
    CHECK(picture.rgba.size() >= 4u && picture.rgba[0] == 255u && picture.rgba[1] == 0u && picture.rgba[2] == 255u);
}
