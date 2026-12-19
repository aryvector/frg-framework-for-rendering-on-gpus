// Lesson 61's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 61 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/Commands/Secondary.cpp), which is linked first, so the answer's
// definitions are what runs.
// The GPU traces run on this machine's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits)) with validation layer 1.4.357,
// through the engine's own Instance, Device, allocator, CommandPool, CommandBuffer, Image and ImmediateSubmit. One more
// messenger keeps the id of each error the layer reports. Every GPU trace here runs under the tests' messenger:
// g_stopReported makes it return VK_TRUE, as the tests' StopReportedCalls (GpuDevice.hpp) does, so a reported call
// stops and never reaches the driver.
#include <Commands/Command.hpp>
#include <Commands/CommandPoolSet.hpp>
#include <Commands/Secondary.hpp>
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <thread>
#include <utility>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;

// ---- the layer's reports: the message id of each error, kept
static std::vector<std::string> g_reports;
static bool g_stopReported = false;   // true: answer VK_TRUE, as the tests' messenger does
static VKAPI_ATTR VkBool32 VKAPI_CALL Keep(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                           const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (!(severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)) return VK_FALSE;
    g_reports.push_back(std::string(data->pMessageIdName ? data->pMessageIdName : "") + " | " +
                        (data->pMessage ? data->pMessage : ""));
    if (*::trace::Variant()) std::printf("  report: %.200s\n", g_reports.back().c_str());
    return g_stopReported ? VK_TRUE : VK_FALSE;
}
static bool Reported(const std::string& part)
{
    return std::any_of(g_reports.begin(), g_reports.end(), [&](const std::string& r) { return r.find(part) != std::string::npos; });
}
static bool Names(const std::vector<std::string>& messages, const char* part)
{
    return std::any_of(messages.begin(), messages.end(), [&](const std::string& m) { return m.find(part) != std::string::npos; });
}

// ---- what every GPU trace has: an instance with the layer, a device, the allocator, a pool with RESET_COMMAND_BUFFER
struct Kit
{
    Instance instance;   // first: destroyed last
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
        g_stopReported = false;
    }
};
static std::unique_ptr<Kit> MakeKit()
{
    auto instance = InstanceBuilder().SetApplicationName("lesson 61 traces").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    auto device = DeviceBuilder().SetPresentRequired(false).Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
    std::unique_ptr<Kit> kit(new Kit{std::move(instance).Value(), std::move(device).Value(), std::nullopt, std::nullopt});
    kit->allocator.emplace(MemoryAllocator::Create(kit->device).Value());
    kit->pool.emplace(CommandPoolBuilder().SetQueueFamily(kit->device.GraphicsQueue().FamilyIndex()).Build(kit->device).Value());
    VkDebugUtilsMessengerCreateInfoEXT mi{};
    mi.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    mi.pfnUserCallback = Keep;
    const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(kit->instance.Handle(), "vkCreateDebugUtilsMessengerEXT"));
    if (create) create(kit->instance.Handle(), &mi, nullptr, &kit->keep);
    g_reports.clear();
    g_stopReported = true;   // the tests' messenger, for every GPU trace of this lesson
    return kit;
}
#define KIT()                                                                       \
    auto kit = MakeKit();                                                           \
    [[maybe_unused]] const Device& device = kit->device;                            \
    [[maybe_unused]] MemoryAllocator& allocator = *kit->allocator;                  \
    [[maybe_unused]] CommandPool& pool = *kit->pool

static Buffer Words(const Device& device, MemoryAllocator& allocator, uint32_t n)
{
    Buffer b = BufferBuilder().SetSize(4u * n).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(MemoryUsage::HostVisible)
                   .Build(device, allocator).Value();
    std::memset(b.MappedData(), 0, 4u * n);
    return b;
}
static uint32_t At(const Buffer& b, uint32_t word) { uint32_t v = 0; std::memcpy(&v, static_cast<const char*>(b.MappedData()) + 4u * word, 4u); return v; }

// A 64 x 64 R8G8B8A8_UNORM image to render into, and a buffer its row 0 is copied into (the tests' Canvas).
constexpr uint32_t kSide = 64u;
struct Canvas
{
    Image  image;
    Buffer row;
};
static Canvas MakeCanvas(const Device& device, MemoryAllocator& allocator)
{
    Image image = ImageBuilder().SetExtent(kSide, kSide).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                      .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(device, allocator).Value();
    return Canvas{std::move(image), Words(device, allocator, kSide)};
}
// A primary of `pool`, begun, in a rendering of the canvas (cleared black), begun with `flags`.
static VkCommandBuffer BeginCanvas(CommandPool& pool, const Canvas& canvas, VkRenderingFlags flags)
{
    VkCommandBuffer cb = pool.AllocatePrimary().Value();
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    vkBeginCommandBuffer(cb, &begin);
    TransitionImage(cb, canvas.image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo color{};
    color.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    color.imageView = canvas.image.View();
    color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    color.clearValue.color = {{0.f, 0.f, 0.f, 1.f}};
    VkRenderingInfo ri{};
    ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    ri.flags = flags;
    ri.renderArea = {{0, 0}, {kSide, kSide}};
    ri.layerCount = 1u;
    ri.colorAttachmentCount = 1u;
    ri.pColorAttachments = &color;
    vkCmdBeginRendering(cb, &ri);
    return cb;
}
// Ends the rendering, copies row 0 out, ends the primary, submits it and waits. False when the submission failed.
static bool FinishCanvas(const Device& device, const Canvas& canvas, VkCommandBuffer cb)
{
    vkCmdEndRendering(cb);
    TransitionImage(cb, canvas.image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    VkBufferImageCopy copy{};
    copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    copy.imageExtent = {kSide, 1u, 1u};
    vkCmdCopyImageToBuffer(cb, canvas.image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, canvas.row.Handle(), 1u, &copy);
    RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    vkEndCommandBuffer(cb);
    VkCommandBufferSubmitInfo one{};
    one.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
    one.commandBuffer = cb;
    VkSubmitInfo2 submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
    submit.commandBufferInfoCount = 1u;
    submit.pCommandBufferInfos = &one;
    if (vkQueueSubmit2(device.GraphicsQueue().Handle(), 1u, &submit, VK_NULL_HANDLE) != VK_SUCCESS) return false;
    return vkQueueWaitIdle(device.GraphicsQueue().Handle()) == VK_SUCCESS;
}
// A secondary of `pool`, begun with BeginSecondary for one R8G8B8A8_UNORM attachment, that clears columns [x0, x1) to
// `rgba`, ended (the tests' ClearingSecondary). Null if BeginSecondary failed.
static VkCommandBuffer ClearingSecondary(CommandPool& pool, uint32_t x0, uint32_t x1, const float (&rgba)[4])
{
    CommandBuffer cb(pool.AllocateSecondary(1u).Value().front());
    const InheritedRendering one{{VK_FORMAT_R8G8B8A8_UNORM}};
    if (!BeginSecondary(cb, &one)) return VK_NULL_HANDLE;
    VkClearAttachment clear{};
    clear.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    std::memcpy(clear.clearValue.color.float32, rgba, sizeof rgba);
    const VkClearRect rect{{{int32_t(x0), 0}, {x1 - x0, kSide}}, 0u, 1u};
    vkCmdClearAttachments(cb.Handle(), 1u, &clear, 1u, &rect);
    (void)cb.End();
    return cb.Handle();
}
static uint32_t Pixel(const Canvas& canvas, uint32_t x) { return At(canvas.row, x); }
constexpr uint32_t kRed = 0xFF0000FFu, kBlue = 0xFFFF0000u, kGreen = 0xFF00FF00u, kBlack = 0xFF000000u;   // RGBA8, read as one word

constexpr VkRenderingFlags kSecondaries = VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT;
static InheritedRendering OneColour(VkFormat f = VK_FORMAT_R8G8B8A8_UNORM) { InheritedRendering r; r.colorFormats = {f}; return r; }
static bool IsVariant(const char* v) { return std::strcmp(::trace::Variant(), v) == 0; }
// In the build of a wrong version, a GPU trace runs only if it checks that version: a version broken some other way
// could hand Vulkan a structure that ends the run.
static bool Skip(std::initializer_list<const char*> about)
{
    const char* v = ::trace::Variant();
    if (!*v) return false;
    for (const char* a : about)
        if (std::strcmp(a, v) == 0) return false;
    return true;
}

// =====================================================================================================================
// Step 7: the two structures
TRACE(step7_structures)
{
    InheritedRendering r;
    r.colorFormats = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R16G16B16A16_SFLOAT};   // two colour attachments
    r.depthFormat = VK_FORMAT_D32_SFLOAT;           // no stencil: UNDEFINED; samples 1 and view mask 0, the defaults
    VkCommandBufferInheritanceRenderingInfo ri = MakeInheritanceRendering(r);
        // sType ..._INHERITANCE_RENDERING_INFO; colorAttachmentCount 2, pColorAttachmentFormats r.colorFormats.data();
        // depthAttachmentFormat D32_SFLOAT, stencilAttachmentFormat UNDEFINED; rasterizationSamples 1; viewMask 0
    CHECK(ri.sType == VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_RENDERING_INFO);
    CHECK(ri.colorAttachmentCount == 2u && ri.pColorAttachmentFormats == r.colorFormats.data());
    CHECK(ri.depthAttachmentFormat == VK_FORMAT_D32_SFLOAT && ri.stencilAttachmentFormat == VK_FORMAT_UNDEFINED);
    CHECK(ri.rasterizationSamples == VK_SAMPLE_COUNT_1_BIT && ri.viewMask == 0u && ri.flags == 0u && ri.pNext == nullptr);
    WRONG("rendering_own_copy", ri.pColorAttachmentFormats != r.colorFormats.data() && ri.colorAttachmentCount == 2u &&
                                ri.pColorAttachmentFormats[0] == VK_FORMAT_R8G8B8A8_UNORM &&
                                ri.pColorAttachmentFormats[1] == VK_FORMAT_R16G16B16A16_SFLOAT);
    WRONG("rendering_no_stype", ri.sType == VK_STRUCTURE_TYPE_APPLICATION_INFO && static_cast<int>(ri.sType) == 0);
    InheritedQueries q;
    q.occlusion = true;                             // it may run inside an occlusion query; flags 0, statistics 0
    VkCommandBufferInheritanceInfo info = MakeInheritanceInfo(q, &ri);
        // sType ..._INHERITANCE_INFO; pNext &ri; occlusionQueryEnable VK_TRUE, queryFlags 0, pipelineStatistics 0;
        // renderPass VK_NULL_HANDLE, subpass 0, framebuffer VK_NULL_HANDLE
    CHECK(info.sType == VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO && info.pNext == &ri);
    CHECK(info.occlusionQueryEnable == VK_TRUE && info.queryFlags == 0u && info.pipelineStatistics == 0u);
    CHECK(info.renderPass == VK_NULL_HANDLE && info.subpass == 0u && info.framebuffer == VK_NULL_HANDLE);
    WRONG("info_not_chained", info.pNext == nullptr);
}

TRACE(byhand_step7_cases)
{
    // further cases: outside any rendering; the first test's description
    const VkCommandBufferInheritanceInfo outside = MakeInheritanceInfo(InheritedQueries{}, nullptr);
    CHECK(outside.pNext == nullptr && outside.occlusionQueryEnable == VK_FALSE && outside.queryFlags == 0u &&
          outside.pipelineStatistics == 0u && outside.renderPass == VK_NULL_HANDLE);
    InheritedRendering r;
    r.colorFormats = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R16G16B16A16_SFLOAT};
    r.depthFormat = VK_FORMAT_D32_SFLOAT;
    r.stencilFormat = VK_FORMAT_S8_UINT;
    r.samples = VK_SAMPLE_COUNT_4_BIT;
    r.viewMask = 3u;
    const VkCommandBufferInheritanceRenderingInfo ri = MakeInheritanceRendering(r);
    CHECK(ri.colorAttachmentCount == 2u && ri.depthAttachmentFormat == VK_FORMAT_D32_SFLOAT &&
          ri.stencilAttachmentFormat == VK_FORMAT_S8_UINT && ri.rasterizationSamples == VK_SAMPLE_COUNT_4_BIT && ri.viewMask == 3u);
    WRONG("rendering_stencil_from_depth", ri.stencilAttachmentFormat == VK_FORMAT_D32_SFLOAT);
    InheritedQueries q;
    q.occlusion = true;
    q.occlusionFlags = VK_QUERY_CONTROL_PRECISE_BIT;
    q.statistics = VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT;
    const VkCommandBufferInheritanceInfo info = MakeInheritanceInfo(q, &ri);
    CHECK(info.occlusionQueryEnable == VK_TRUE && info.queryFlags == VK_QUERY_CONTROL_PRECISE_BIT &&
          info.pipelineStatistics == VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT);
}

// =====================================================================================================================
// Step 8: beginning a secondary, under the tests' messenger
TRACE(step8_begin)
{
    if (Skip({"begin_no_continue", "begin_continue_always", "begin_rendering_not_passed", "begin_no_info_outside"})) return;   //~
    KIT();                                                                                                                 //~
    Buffer words = Words(device, allocator, 1u);                                                                           //~
    InheritedRendering rendering;
    rendering.colorFormats = {VK_FORMAT_R8G8B8A8_UNORM};            // one colour attachment, 1 sample
    CommandBuffer cb(pool.AllocateSecondary(1u).Value().front());   // a secondary of pool; State(): Initial
    CHECK(cb.State() == RecordingState::Initial);
    Result<void> begun = BeginSecondary(cb, &rendering);            // success; State(): Recording
    CHECK(begun && cb.State() == RecordingState::Recording && g_reports.empty());
    vkCmdFillBuffer(cb.Handle(), words.Handle(), 0u, 4u, 7u);
        // the layer reports VUID-vkCmdFillBuffer-renderpass: a fill must be outside a rendering, and this secondary is inside one
    CHECK(Reported("VUID-vkCmdFillBuffer-renderpass") && g_reports.size() == 1u);
    WRONG("begin_no_continue", begun && g_reports.empty());
    WRONG("begin_rendering_not_passed", !begun && begun.GetError().Code() == ErrorCode::VulkanCallFailed &&
                                        Reported("VUID-VkCommandBufferBeginInfo-flags-06002") && cb.State() == RecordingState::Initial);
    g_reports.clear();                                                                                                     //~
    CommandBuffer fill(pool.AllocateSecondary(1u).Value().front());
    Result<void> outside = BeginSecondary(fill, nullptr);           // success; State(): Recording
    CHECK(outside && fill.State() == RecordingState::Recording && g_reports.empty());
    WRONG("begin_continue_always", !outside && outside.GetError().Code() == ErrorCode::VulkanCallFailed &&
                                   Reported("VUID-VkCommandBufferBeginInfo-flags-06002"));
    WRONG("begin_no_info_outside", !outside && outside.GetError().Code() == ErrorCode::VulkanCallFailed &&
                                   Reported("VUID-vkBeginCommandBuffer-commandBuffer-00051"));
    vkCmdFillBuffer(fill.Handle(), words.Handle(), 0u, 4u, 0x61u);  // the layer says nothing: outside any rendering
    CHECK(g_reports.empty());
    if (begun) (void)cb.End();                                                                                             //~
    if (outside) (void)fill.End();                                                                                         //~
}

// Step 8's further cases: the fill secondary run from a primary; a second begin; the drawing secondary in a rendering.
TRACE(byhand_step8_cases)
{
    if (Skip({})) return;
    KIT();
    Buffer words = Words(device, allocator, 1u);
    CommandBuffer fill(pool.AllocateSecondary(1u).Value().front());
    const Result<void> outside = BeginSecondary(fill, nullptr);
    vkCmdFillBuffer(fill.Handle(), words.Handle(), 0u, 4u, 0x61u);
    const Result<void> ended = fill.End();
    CHECK(outside && ended && g_reports.empty());
    const VkCommandBuffer secondary = fill.Handle();
    Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer primary) {
        (void)ExecuteSecondaries(primary, std::span<const VkCommandBuffer>(&secondary, 1u));
        RecordHostReadBarrier(primary, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });
    CHECK(ran && At(words, 0u) == 0x61u && g_reports.empty());
    // a second BeginSecondary on a buffer already recording: Lesson 59's refusal, with no Vulkan call
    const InheritedRendering rendering = OneColour();
    CommandBuffer twice(pool.AllocateSecondary(1u).Value().front());
    const Result<void> first = BeginSecondary(twice, nullptr);
    Result<void> again = BeginSecondary(twice, &rendering);
    CHECK(first && !again && again.GetError().Code() == ErrorCode::InvalidArgument &&
          again.GetError().Detail() == "Begin on a recording command buffer: only an initial one can begin" && g_reports.empty());
    (void)twice.End();
}

// The secondary BeginSecondary begins for a rendering, run in one: the picture is its clear, and the layer says nothing.
TRACE(byhand_step8_draws)
{
    if (Skip({})) return;
    KIT();
    const Canvas canvas = MakeCanvas(device, allocator);
    const float green[4]{0.f, 1.f, 0.f, 1.f};
    const VkCommandBuffer s = ClearingSecondary(pool, 0u, kSide, green);
    CHECK(s != VK_NULL_HANDLE && g_reports.empty());
    VkCommandBuffer primary = BeginCanvas(pool, canvas, VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT);
    const VkCommandBuffer one[1]{s};
    CHECK(ExecuteSecondaries(primary, one));
    CHECK(FinishCanvas(device, canvas, primary));
    CHECK(Pixel(canvas, 0u) == kGreen && Pixel(canvas, kSide - 1u) == kGreen && g_reports.empty());
}

// =====================================================================================================================
// Step 9: checking the rendering
TRACE(step9_rendering)
{
    InheritedRendering primary;                     // what the rendering has
    primary.colorFormats = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_UNDEFINED};   // attachment 1 has no image view
    primary.depthFormat = VK_FORMAT_D32_SFLOAT;
    InheritedRendering told = primary;              // what the secondary was told
    told.colorFormats = {VK_FORMAT_B8G8R8A8_UNORM, VK_FORMAT_R16G16_SFLOAT};
    told.samples = VK_SAMPLE_COUNT_4_BIT;
    std::vector<std::string> m =
        ValidateSecondaryInRendering(VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT, primary, told);
        // 2 messages: "colour attachment 0: the secondary was told VK_FORMAT_B8G8R8A8_UNORM, the rendering has
        // VK_FORMAT_R8G8B8A8_UNORM (VUID-vkCmdExecuteCommands-imageView-06028)", and "the secondary was told 4 samples,
        // the attachments have 1 (VUID-vkCmdExecuteCommands-pNext-06035, VUID-vkCmdExecuteCommands-pNext-06036)"
    CHECK(m.size() == 2u);
    CHECK(m.size() == 2u && m[0] == "colour attachment 0: the secondary was told VK_FORMAT_B8G8R8A8_UNORM, the rendering has "
                                    "VK_FORMAT_R8G8B8A8_UNORM (VUID-vkCmdExecuteCommands-imageView-06028)");
    CHECK(m.size() == 2u && m[1] == "the secondary was told 4 samples, the attachments have 1 "
                                    "(VUID-vkCmdExecuteCommands-pNext-06035, VUID-vkCmdExecuteCommands-pNext-06036)");
    WRONG("check_undefined_compared", m.size() == 3u && m[1].find("colour attachment 1") == 0u &&
                                      m[1].find("the rendering has VK_FORMAT_UNDEFINED") != std::string::npos);
}

TRACE(byhand_step9_cases)
{
    // further cases, from the tests
    const auto none = ValidateSecondaryInRendering(0u, OneColour(), OneColour());
    CHECK(none.size() == 1u && none[0] == "the rendering was begun without VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT"
                                          " (VUID-vkCmdExecuteCommands-flags-06024)");
    const auto suspending = ValidateSecondaryInRendering(kSecondaries | VK_RENDERING_SUSPENDING_BIT, OneColour(), OneColour());
    CHECK(suspending.size() == 1u && suspending[0] == "the rendering was begun with flags 2 besides CONTENTS_SECONDARY_COMMAND_BUFFERS,"
                                                      " and a secondary is told none (VUID-vkCmdExecuteCommands-flags-06026)");
    const auto resuming = ValidateSecondaryInRendering(VK_RENDERING_RESUMING_BIT, OneColour(), OneColour());
    CHECK(resuming.size() == 2u && Names(resuming, "flags-06024") && Names(resuming, "flags-06026"));
    InheritedRendering two;
    two.colorFormats = {VK_FORMAT_B8G8R8A8_UNORM, VK_FORMAT_R8G8B8A8_UNORM};
    const auto count = ValidateSecondaryInRendering(kSecondaries, OneColour(), two);
    CHECK(count.size() == 1u && count[0].find("the secondary was told 2 colour attachments, the rendering has 1") == 0u &&
          Names(count, "06027") && !Names(count, "imageView-06028"));
    WRONG("check_pairs_after_count", count.size() == 2u && Names(count, "06027") && Names(count, "colour attachment 0"));
    InheritedRendering depthOnly, depthOnly4;
    depthOnly.depthFormat = depthOnly4.depthFormat = VK_FORMAT_D32_SFLOAT;
    depthOnly4.samples = VK_SAMPLE_COUNT_4_BIT;
    const auto d = ValidateSecondaryInRendering(kSecondaries, depthOnly, depthOnly4);
    CHECK(d.size() == 1u && d[0] == "the secondary was told 4 samples, the attachments have 1 (VUID-vkCmdExecuteCommands-pNext-06036)");
    WRONG("check_samples_colour_always", d.size() == 1u && Names(d, "pNext-06035") && Names(d, "pNext-06036"));
    InheritedRendering nothing, nothing4;
    nothing4.samples = VK_SAMPLE_COUNT_4_BIT;
    CHECK(ValidateSecondaryInRendering(kSecondaries, nothing, nothing4).empty());
    InheritedRendering colourAndDepth = OneColour();
    colourAndDepth.depthFormat = VK_FORMAT_D32_SFLOAT;
    CHECK(ValidateSecondaryInRendering(kSecondaries, OneColour(), colourAndDepth).empty());   // a depth the rendering lacks
    InheritedRendering mask = OneColour();
    mask.viewMask = 1u;
    const auto v = ValidateSecondaryInRendering(kSecondaries, OneColour(), mask);
    CHECK(v.size() == 1u && v[0] == "the secondary was told view mask 1, the rendering has 0 (VUID-vkCmdExecuteCommands-viewMask-06031)");
    // the order: depth before stencil (the header's); a version with stencil first passes every test
    InheritedRendering both = OneColour();
    both.depthFormat = VK_FORMAT_D32_SFLOAT;
    both.stencilFormat = VK_FORMAT_S8_UINT;
    const auto ds = ValidateSecondaryInRendering(kSecondaries, both, OneColour());
    CHECK(ds.size() == 2u && ds[0].find("depth: ") == 0u && ds[1].find("stencil: ") == 0u && Names(ds, "06030"));
    WRONG("check_stencil_first", ds.size() == 2u && ds[0].find("stencil: ") == 0u && ds[1].find("depth: ") == 0u);
    // the test's four at once: depth, stencil, samples (all three rules named), view mask
    InheritedRendering p4 = OneColour(), s4 = OneColour();
    p4.depthFormat = VK_FORMAT_D32_SFLOAT;
    p4.stencilFormat = VK_FORMAT_S8_UINT;
    s4.samples = VK_SAMPLE_COUNT_4_BIT;
    s4.viewMask = 1u;
    const auto four = ValidateSecondaryInRendering(kSecondaries, p4, s4);
    CHECK(four.size() == 4u && four[0].find("depth: ") == 0u && four[1].find("stencil: ") == 0u &&
          four[2] == "the secondary was told 4 samples, the attachments have 1 (VUID-vkCmdExecuteCommands-pNext-06035, "
                     "VUID-vkCmdExecuteCommands-pNext-06036, VUID-vkCmdExecuteCommands-pNext-06037)" &&
          four[3].find("viewMask-06031") != std::string::npos);
    // a format NameOf does not know: "format N"
    const auto unknown = ValidateSecondaryInRendering(kSecondaries, OneColour(), OneColour(static_cast<VkFormat>(123456)));
    CHECK(unknown.size() == 1u && unknown[0] == "colour attachment 0: the secondary was told format 123456, the rendering has "
                                                "VK_FORMAT_R8G8B8A8_UNORM (VUID-vkCmdExecuteCommands-imageView-06028)");
    // the stencil-only rendering: the stencil's sample rule alone
    InheritedRendering stencilOnly, stencilOnly4;
    stencilOnly.stencilFormat = stencilOnly4.stencilFormat = VK_FORMAT_S8_UINT;
    stencilOnly4.samples = VK_SAMPLE_COUNT_4_BIT;
    const auto st = ValidateSecondaryInRendering(kSecondaries, stencilOnly, stencilOnly4);
    CHECK(st.size() == 1u && st[0] == "the secondary was told 4 samples, the attachments have 1 (VUID-vkCmdExecuteCommands-pNext-06037)");
    // By-hand: three colour attachments, the rendering's second without an image view, the third told another format
    InheritedRendering three, threeTold;
    three.colorFormats = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_UNDEFINED, VK_FORMAT_R8G8B8A8_UNORM};
    threeTold.colorFormats = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_UNDEFINED, VK_FORMAT_B8G8R8A8_UNORM};
    const auto third = ValidateSecondaryInRendering(kSecondaries, three, threeTold);
    CHECK(third.size() == 1u && third[0].find("colour attachment 2: ") == 0u && Names(third, "imageView-06028"));
    WRONG("check_index_lost", third.size() == 1u && third[0].find("colour attachment 0: ") == 0u &&
                              Names(third, "VK_FORMAT_B8G8R8A8_UNORM") && !Names(third, "colour attachment 2"));
}

// Step 9's reminder: a number as text, an enum's value, and two flag operations.
TRACE(byhand_step9_reminder)
{
    enum Colour { Red, Green, Blue };
    CHECK(std::to_string(42u) == "42");
    CHECK(static_cast<int>(Blue) == 2);
    CHECK((0b1100u & 0b1010u) == 0b1000u);
    CHECK(~0b1010u == 0xFFFFFFF5u && sizeof(~0b1010u) == 4u);
}

// =====================================================================================================================
// Step 10: checking the queries
TRACE(step10_queries)
{
    ActiveQueries active;                           // what the primary has running
    active.occlusion = true;
    active.occlusionFlags = VK_QUERY_CONTROL_PRECISE_BIT;          // an exact count
    InheritedQueries told;                          // what the secondary was told
    told.occlusion = true;                          // occlusionFlags 0, statistics 0
    std::vector<std::string> without = ValidateInheritedQueries(active, told, false);
        // 1 message: "a query is active, and the device has no inheritedQueries
        // (VUID-vkCmdExecuteCommands-commandBuffer-00101)"
    CHECK(without.size() == 1u && without[0] == "a query is active, and the device has no inheritedQueries"
                                                " (VUID-vkCmdExecuteCommands-commandBuffer-00101)");
    WRONG("queries_no_stop", without.size() == 2u && Names(without, "00101") && Names(without, "00103"));
    std::vector<std::string> with = ValidateInheritedQueries(active, told, true);
        // 1 message: "the occlusion query's flags are not all in the secondary's queryFlags
        // (VUID-vkCmdExecuteCommands-commandBuffer-00103)"
    CHECK(with.size() == 1u && with[0] == "the occlusion query's flags are not all in the secondary's queryFlags"
                                          " (VUID-vkCmdExecuteCommands-commandBuffer-00103)");
    WRONG("queries_flags_any", with.size() == 1u && Names(with, "00103"));
}

TRACE(byhand_step10_cases)
{
    // further cases, from the tests
    CHECK(ValidateInheritedQueries(ActiveQueries{}, InheritedQueries{}, false).empty());
    CHECK(ValidateInheritedQueries(ActiveQueries{}, InheritedQueries{}, true).empty());
    ActiveQueries statistics;
    statistics.statistics = VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT;
    const auto alone = ValidateInheritedQueries(statistics, InheritedQueries{}, false);
    CHECK(alone.size() == 1u && Names(alone, "commandBuffer-00101"));
    WRONG("queries_statistics_alone_ignored", alone.empty());
    ActiveQueries a;
    a.occlusion = true;
    a.occlusionFlags = VK_QUERY_CONTROL_PRECISE_BIT;
    a.statistics = VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT | VK_QUERY_PIPELINE_STATISTIC_CLIPPING_INVOCATIONS_BIT;
    const auto all = ValidateInheritedQueries(a, InheritedQueries{}, true);
    CHECK(all.size() == 3u && Names(all, "commandBuffer-00102") && Names(all, "commandBuffer-00103") && Names(all, "commandBuffer-00104"));
    InheritedQueries told;
    told.occlusion = true;
    told.occlusionFlags = VK_QUERY_CONTROL_PRECISE_BIT;
    told.statistics = a.statistics | VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT;
    CHECK(ValidateInheritedQueries(a, told, true).empty());
    told.statistics = VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT;
    const auto oneOfTwo = ValidateInheritedQueries(a, told, true);
    CHECK(oneOfTwo.size() == 1u && Names(oneOfTwo, "commandBuffer-00104"));
    WRONG("queries_statistics_any", oneOfTwo.empty());
    // this page's own: flags given with no occlusion query active, with the feature: no message
    ActiveQueries flagsOnly;
    flagsOnly.occlusionFlags = VK_QUERY_CONTROL_PRECISE_BIT;
    flagsOnly.statistics = VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT;
    InheritedQueries stats;
    stats.statistics = VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT;
    const auto f = ValidateInheritedQueries(flagsOnly, stats, true);
    CHECK(f.empty());
    WRONG("queries_flags_without_occlusion", f.size() == 1u && Names(f, "commandBuffer-00103"));
}

// =====================================================================================================================
// Step 11: running them
TRACE(step11_execute)
{
    if (Skip({"execute_one_only", "execute_empty_allowed"})) return;                                     //~
    KIT();                                                                                              //~
    const Canvas canvas = MakeCanvas(device, allocator);                                                //~
    const float red[4]{1.f, 0.f, 0.f, 1.f}, blue[4]{0.f, 0.f, 1.f, 1.f};                                //~
    const VkCommandBuffer left = ClearingSecondary(pool, 0u, kSide / 2u, red);                          //~
    const VkCommandBuffer right = ClearingSecondary(pool, kSide / 2u, kSide, blue);                     //~
    VkCommandBuffer primary = BeginCanvas(pool, canvas, VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT);   //~
    CHECK(left != VK_NULL_HANDLE && right != VK_NULL_HANDLE && g_reports.empty());
    const VkCommandBuffer halves[2]{left, right};   // two secondaries: columns 0 to 31 red, 32 to 63 blue
    Result<void> none = ExecuteSecondaries(primary, {});
        // InvalidArgument, "ExecuteSecondaries with no secondaries: Vulkan requires at least one"; no Vulkan call
    CHECK(!none && none.GetError().Code() == ErrorCode::InvalidArgument &&
          none.GetError().Detail() == "ExecuteSecondaries with no secondaries: Vulkan requires at least one" && g_reports.empty());
    WRONG("execute_empty_allowed", none && Reported("VUID-vkCmdExecuteCommands-commandBufferCount-arraylength"));
    Result<void> both = ExecuteSecondaries(primary, halves);       // success: one vkCmdExecuteCommands, for the two
    CHECK(both);
    const bool ran = FinishCanvas(device, canvas, primary);                                             //~
    // the rendering ended, the primary submitted and waited for: row 0 red at pixels 0 to 31, blue at 32 to 63
    CHECK(ran && Pixel(canvas, 0u) == kRed && Pixel(canvas, 31u) == kRed && Pixel(canvas, 32u) == kBlue &&
          Pixel(canvas, 63u) == kBlue && g_reports.empty());
    WRONG("execute_one_only", ran && Pixel(canvas, 0u) == kRed && Pixel(canvas, 31u) == kRed && Pixel(canvas, 32u) == kBlack &&
                              Pixel(canvas, 63u) == kBlack);
}

// Step 11's further case: `halves` recorded on two threads, each from its own pool of Lesson 60's CreateCommandPools.
TRACE(byhand_step11_threads)
{
    if (Skip({})) return;
    KIT();
    const Canvas canvas = MakeCanvas(device, allocator);
    const CommandPoolSet set{2u, 1u};
    auto pools = CreateCommandPools(device, set, device.GraphicsQueue().FamilyIndex());
    CHECK(pools && pools->size() == 2u);
    if (!pools || pools->size() != 2u) return;
    const float red[4]{1.f, 0.f, 0.f, 1.f}, blue[4]{0.f, 0.f, 1.f, 1.f};
    VkCommandBuffer halves[2]{};
    std::thread left([&] { halves[0] = ClearingSecondary((*pools)[set.IndexFor(0u, 0u)], 0u, kSide / 2u, red); });
    std::thread right([&] { halves[1] = ClearingSecondary((*pools)[set.IndexFor(1u, 0u)], kSide / 2u, kSide, blue); });
    left.join();
    right.join();
    CHECK(halves[0] != VK_NULL_HANDLE && halves[1] != VK_NULL_HANDLE && g_reports.empty());
    VkCommandBuffer primary = BeginCanvas(pool, canvas, VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT);
    const Result<void> both = ExecuteSecondaries(primary, halves);
    const bool ran = FinishCanvas(device, canvas, primary);
    CHECK(both && ran && Pixel(canvas, 0u) == kRed && Pixel(canvas, 31u) == kRed && Pixel(canvas, 32u) == kBlue &&
          Pixel(canvas, 63u) == kBlue && g_reports.empty());
}
