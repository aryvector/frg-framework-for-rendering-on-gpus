// Lesson 69's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 69 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/Sync/Events.cpp), which is linked first, so the answer's definitions
// are what runs.
// The GPU traces run on this machine's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits)) with validation layer 1.4.357 and
// its synchronization checks on (with syncval_shader_accesses_heuristic, as the tests' MakeGpu sets them), through the
// engine's own Instance, Device, allocator, CommandPool, Image, Buffer and ImmediateSubmit. One more messenger keeps
// the id of each error the layer reports and answers VK_TRUE, as the tests' StopReportedCalls (GpuDevice.hpp) does:
// a reported call stops and never reaches the driver. So every GPU trace here runs "in the tests".
#include <Commands/Command.hpp>
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <FrameGraph/RenderGraph.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Sync/Events.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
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
using namespace FRG::FrameGraph;
using namespace FRG::Sync;

// ---- the layer's reports: the message id of each error, kept
static std::vector<std::string> g_reports;
static VKAPI_ATTR VkBool32 VKAPI_CALL Keep(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                           const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (!(severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)) return VK_FALSE;
    g_reports.push_back(std::string(data->pMessageIdName ? data->pMessageIdName : "") + " | " +
                        (data->pMessage ? data->pMessage : ""));
    if (*::trace::Variant()) std::printf("  report: %.900s\n", g_reports.back().c_str());
    return VK_TRUE;   // the tests' messenger: a reported call is stopped
}
static bool Reported(const std::string& part)
{
    return std::any_of(g_reports.begin(), g_reports.end(), [&](const std::string& r) { return r.find(part) != std::string::npos; });
}
static bool Names(const std::vector<std::string>& messages, const char* part)
{
    return std::any_of(messages.begin(), messages.end(), [&](const std::string& m) { return m.find(part) != std::string::npos; });
}
static bool IsVariant(const char* v) { return std::strcmp(::trace::Variant(), v) == 0; }

// ---- what every GPU trace has: an instance with the layer and its synchronization checks, a device, the allocator, a pool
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
    }
};
static std::unique_ptr<Kit> MakeKit()
{
    static VkValidationFeatureEnableEXT sync = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
    static VkValidationFeaturesEXT features{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT, nullptr, 1u, &sync, 0u, nullptr};
    static const VkBool32 on = VK_TRUE;
    static const VkLayerSettingEXT shaderAccesses{"VK_LAYER_KHRONOS_validation", "syncval_shader_accesses_heuristic",
                                                  VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1u, &on};
    static VkLayerSettingsCreateInfoEXT settings{VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT, nullptr, 1u, &shaderAccesses};
    auto instance = InstanceBuilder().SetApplicationName("lesson 69 traces").SetValidation(true)
                        .AddOptionalExtension("VK_EXT_validation_features").AddExtensionStruct(&features)
                        .AddExtensionStruct(&settings).Build();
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
    return kit;
}
#define KIT()                                                                       \
    auto kit = MakeKit();                                                           \
    [[maybe_unused]] const Device& device = kit->device;                            \
    [[maybe_unused]] MemoryAllocator& allocator = *kit->allocator;                  \
    [[maybe_unused]] CommandPool& pool = *kit->pool

// The test's two 16 x 1 images and two 64-byte buffers: source holds 0xFF000000 | 16x at word x.
static Image Row(const Device& device, MemoryAllocator& allocator)
{
    return ImageBuilder().SetExtent(16u, 1u).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(device, allocator).Value();
}
static Buffer Words(const Device& device, MemoryAllocator& allocator, VkBufferUsageFlags usage)
{
    Buffer b = BufferBuilder().SetSize(64u).AddUsage(usage).SetMemory(MemoryUsage::HostVisible).Build(device, allocator).Value();
    std::memset(b.MappedData(), 0, 64u);
    return b;
}
static uint32_t At(const Buffer& b, uint32_t word) { uint32_t v = 0; std::memcpy(&v, static_cast<const char*>(b.MappedData()) + 4u * word, 4u); return v; }

// Step 11's four passes (Test69Events.cpp, Four()).
static std::vector<PassDescription> Four()
{
    return {
        {"a", {{0u, Access::Write}}},
        {"b", {{1u, Access::Write}}},
        {"c", {{0u, Access::Read}, {2u, Access::Write}}},
        {"d", {{1u, Access::Read}, {0u, Access::Read}, {3u, Access::Write}}},
    };
}
static bool Is(const SplitPoint& p, uint32_t writer, uint32_t reader, uint32_t resource, bool split)
{
    return p.writer == writer && p.reader == reader && p.resource == resource && p.split == split;
}
static const char* const kHang = "waits for event 1, which nothing set before it: the GPU waits for ever";
static const char* const kAgain = "sets event 0 again before a reset";
static const char* const kLeft = "event 0 is still set at the end: the next submission's wait finds it set, and waits for nothing";

// =====================================================================================================================
// Step 8: the event
TRACE(step8_event)
{
    KIT();   //~
    Result<Event> made = Event::Create(device);   // holds an Event
    VkEvent handle = made->Handle();              // not VK_NULL_HANDLE: the VkEvent it owns
    CHECK(made.HasValue());
    CHECK(handle != VK_NULL_HANDLE);
    CHECK(g_reports.empty());
    // "device-only": the layer then reports any host call on the event; vkGetEventStatus is one   //~
    const VkResult status = vkGetEventStatus(device.Handle(), handle);   //~
    CHECK(Reported("VUID-vkGetEventStatus-event-03940") && status == VK_ERROR_VALIDATION_FAILED_EXT);
    WRONG("event_not_device_only", handle != VK_NULL_HANDLE && !Reported("VUID-vkGetEventStatus-event-03940") &&
                                   status == VK_EVENT_RESET);
}

// =====================================================================================================================
// Step 9: the commands
TRACE(step9_infos)
{
    KIT();   //~
    Image a = Row(device, allocator);   //~
    const VkImage imageA = a.Handle();   //~
    std::optional<Barrier> copied = BarrierFor(Usage::TransferDest, Usage::TransferSource);
        // srcStage COPY, srcAccess TRANSFER_WRITE, dstStage COPY, dstAccess TRANSFER_READ,
        // oldLayout TRANSFER_DST_OPTIMAL, newLayout TRANSFER_SRC_OPTIMAL
    CHECK(copied.has_value());
    CHECK(copied->srcStage == VK_PIPELINE_STAGE_2_COPY_BIT && copied->srcAccess == VK_ACCESS_2_TRANSFER_WRITE_BIT);
    CHECK(copied->dstStage == VK_PIPELINE_STAGE_2_COPY_BIT && copied->dstAccess == VK_ACCESS_2_TRANSFER_READ_BIT);
    CHECK(copied->oldLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL && copied->newLayout == VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    VkImageMemoryBarrier2 onA[1]{ImageBarrierFor(*copied, a.Handle(), VK_IMAGE_ASPECT_COLOR_BIT)};
        // sType VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2; copied's six fields;
        // both queue families VK_QUEUE_FAMILY_IGNORED; image a's handle;
        // subresourceRange {COLOR, 0, VK_REMAINING_MIP_LEVELS, 0, VK_REMAINING_ARRAY_LAYERS}: all of it
    const VkImageMemoryBarrier2& m = onA[0];   //~
    CHECK(m.sType == VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 && m.pNext == nullptr);
    CHECK(m.srcStageMask == copied->srcStage && m.srcAccessMask == copied->srcAccess);
    CHECK(m.dstStageMask == copied->dstStage && m.dstAccessMask == copied->dstAccess);
    CHECK(m.oldLayout == copied->oldLayout && m.newLayout == copied->newLayout);
    CHECK(m.srcQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED && m.dstQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED);
    CHECK(m.image == imageA);
    CHECK(m.subresourceRange.aspectMask == VK_IMAGE_ASPECT_COLOR_BIT && m.subresourceRange.baseMipLevel == 0u &&
          m.subresourceRange.levelCount == VK_REMAINING_MIP_LEVELS && m.subresourceRange.baseArrayLayer == 0u &&
          m.subresourceRange.layerCount == VK_REMAINING_ARRAY_LAYERS);
    WRONG("src_access_lost", m.srcAccessMask == 0u && m.srcStageMask == VK_PIPELINE_STAGE_2_COPY_BIT);
    WRONG("one_level", m.subresourceRange.levelCount == 1u);
    VkDependencyInfo info = MakeDependencyInfo(onA);
        // sType VK_STRUCTURE_TYPE_DEPENDENCY_INFO; imageMemoryBarrierCount 1, pImageMemoryBarriers onA;
        // no memory or buffer barriers, dependencyFlags 0
    CHECK(info.sType == VK_STRUCTURE_TYPE_DEPENDENCY_INFO && info.pNext == nullptr);
    CHECK(info.imageMemoryBarrierCount == 1u && info.pImageMemoryBarriers == onA);
    CHECK(info.memoryBarrierCount == 0u && info.bufferMemoryBarrierCount == 0u && info.dependencyFlags == 0u);
    WRONG("count_lost", info.imageMemoryBarrierCount == 0u && info.pImageMemoryBarriers == onA);
}

TRACE(byhand_step9_two)
{
    // further case, from the test "A dependency info points at its barriers": two barriers
    VkImageMemoryBarrier2 two[2]{};
    const VkDependencyInfo d = MakeDependencyInfo(two);
    CHECK(d.sType == VK_STRUCTURE_TYPE_DEPENDENCY_INFO && d.imageMemoryBarrierCount == 2u && d.pImageMemoryBarriers == two);
    CHECK(d.memoryBarrierCount == 0u && d.bufferMemoryBarrierCount == 0u);
}

TRACE(step9_recorded)
{
    KIT();   //~
    Event event = Event::Create(device).Value();                                           //~
    Image a = Row(device, allocator);                                                      //~
    Image b = Row(device, allocator);                                                      //~
    Buffer source = Words(device, allocator, VK_BUFFER_USAGE_TRANSFER_SRC_BIT);            //~
    Buffer out = Words(device, allocator, VK_BUFFER_USAGE_TRANSFER_DST_BIT);               //~
    for (uint32_t x = 0; x < 16u; ++x)                                                     //~
        static_cast<uint32_t*>(source.MappedData())[x] = 0xFF000000u | (16u * x);          //~
    VkBufferImageCopy row{};                                                               //~
    row.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};                        //~
    row.imageExtent = {16u, 1u, 1u};                                                       //~
    std::optional<Barrier> copied = BarrierFor(Usage::TransferDest, Usage::TransferSource);   //~
    VkImageMemoryBarrier2 onA[1]{ImageBarrierFor(*copied, a.Handle(), VK_IMAGE_ASPECT_COLOR_BIT)};   //~
    VkDependencyInfo info = MakeDependencyInfo(onA);                                       //~
    g_reports.clear();                                                                     //~
    Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        TransitionImage(cb, a.Handle(), VK_IMAGE_ASPECT_COLOR_BIT,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        TransitionImage(cb, b.Handle(), VK_IMAGE_ASPECT_COLOR_BIT,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        vkCmdCopyBufferToImage(cb, source.Handle(), a.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &row);   // A written
        RecordSetEvent(cb, event, info);                             // the first half: after A's copy
        vkCmdCopyBufferToImage(cb, source.Handle(), b.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &row);   // in neither half
        RecordWaitEvent(cb, event, info);                            // the second half, with the same info
        vkCmdCopyImageToBuffer(cb, a.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.Handle(), 1u, &row);      // A read
        RecordResetEvent(cb, event, VK_PIPELINE_STAGE_2_COPY_BIT);   // unset again, after that copy
        RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);   // for the CPU's read
    });
    // ran: success. The layer reported nothing. Word 5 of out: 0xFF000050, as source's
    CHECK(ran.HasValue());
    CHECK(g_reports.empty());
    CHECK(At(out, 5u) == 0xFF000050u && At(source, 5u) == 0xFF000050u);
    CHECK(At(out, 0u) == 0xFF000000u && At(out, 15u) == 0xFF0000F0u);
    // By hand: a RecordSetEvent that records nothing: the layer reports the wait at the submit, the messenger stops it   //~
    WRONG("set_nothing", !ran.HasValue() && Reported("VUID-vkCmdWaitEvents2-pEvents-03841"));
    // By hand: a RecordWaitEvent that records nothing: the copy out of A reported for its layout, the reset as a race   //~
    WRONG("wait_nothing",
                          Reported("VUID-vkCmdCopyImageToBuffer-srcImageLayout-00189") &&
                          Reported("doesn't match the previous known layout VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL") &&
                          Reported("SYNC-vkCmdResetEvent-set-race") && !Reported("SYNC-HAZARD"));
    // By hand: the reset at no stage: VUID 03832, Step 5's rule   //~
    WRONG("reset_none", Reported("VUID-vkCmdResetEvent2-event-03832") && g_reports.size() == 1u);
    // By hand: an ImageBarrierFor that loses the source access: a write-after-write at the wait (its layout change)   //~
    WRONG("src_access_lost",
                             Reported("vkCmdWaitEvents2(): WRITE_AFTER_WRITE hazard detected. vkCmdWaitEvents2 performs image "
                                      "layout transition") && !Reported("READ_AFTER_WRITE"));
}

// =====================================================================================================================
// Step 10: the check
TRACE(step10_check)
{
    std::vector<EventStep> steps = {
        {EventCommand::Set,  0u, 7u},   // event 0 set, with info 7
        {EventCommand::Wait, 0u, 7u},   // waited for with info 7: its set's
        {EventCommand::Wait, 1u, 0u},   // event 1: nothing set it
        {EventCommand::Set,  0u, 8u},   // event 0 set again, before a reset: it keeps info 7
    };
    std::vector<std::string> once = CheckEventSteps(steps, false);
        // {"waits for event 1, which nothing set before it: the GPU waits for ever",
        //  "sets event 0 again before a reset"}
    CHECK((once == std::vector<std::string>{kHang, kAgain}));
    std::vector<std::string> again = CheckEventSteps(steps, true);
        // once's two, then "event 0 is still set at the end: the next submission's wait finds it set,
        // and waits for nothing"
    CHECK((again == std::vector<std::string>{kHang, kAgain, kLeft}));
    // "it keeps info 7": a wait with 8 after the steps is told its info is not its set's; with 7 it is not   //~
    std::vector<EventStep> more = steps;   //~
    more.push_back({EventCommand::Wait, 0u, 8u});   //~
    CHECK(Names(CheckEventSteps(more, false), "waits for event 0 with another dependency info than its set's"));
    more.back().info = 7u;   //~
    CHECK(!Names(CheckEventSteps(more, false), "another dependency info"));
    WRONG("second_set_replaces", Names(CheckEventSteps(more, false), "waits for event 0 with another dependency info"));
    WRONG("reverse", (once == std::vector<std::string>{kAgain, kHang}));
}

TRACE(byhand_step10_cases)
{
    using S = std::vector<EventStep>;
    const auto W = EventCommand::Wait, St = EventCommand::Set, R = EventCommand::Reset;
    // further cases, from the tests
    CHECK((CheckEventSteps(S{{W, 0u, 0u}}, false) ==
           std::vector<std::string>{"waits for event 0, which nothing set before it: the GPU waits for ever"}));
    CHECK((CheckEventSteps(S{{St, 0u, 0u}, {R, 0u, 0u}, {W, 0u, 0u}}, false) ==
           std::vector<std::string>{"waits for event 0, which nothing set before it: the GPU waits for ever"}));
    CHECK((CheckEventSteps(S{{St, 0u, 7u}, {W, 0u, 8u}}, false) ==
           std::vector<std::string>{"waits for event 0 with another dependency info than its set's"}));
    CHECK(CheckEventSteps(S{{St, 0u, 7u}, {W, 0u, 7u}}, false).empty());
    CHECK((CheckEventSteps(S{{St, 2u, 0u}, {St, 2u, 0u}}, false) == std::vector<std::string>{"sets event 2 again before a reset"}));
    CHECK(CheckEventSteps(S{{St, 2u, 0u}, {W, 2u, 0u}, {R, 2u, 0u}, {St, 2u, 0u}, {W, 2u, 0u}, {R, 2u, 0u}}, false).empty());
    const S setWait{{St, 1u, 0u}, {W, 1u, 0u}};
    CHECK(CheckEventSteps(setWait, false).empty());
    CHECK((CheckEventSteps(setWait, true) == std::vector<std::string>{
        "event 1 is still set at the end: the next submission's wait finds it set, and waits for nothing"}));
    CHECK(CheckEventSteps(S{{St, 1u, 0u}, {W, 1u, 0u}, {R, 1u, 0u}}, true).empty());
    const auto oneByOne = CheckEventSteps(S{{St, 0u, 0u}, {W, 1u, 0u}}, false);
    CHECK((oneByOne == std::vector<std::string>{"waits for event 1, which nothing set before it: the GPU waits for ever"}));
    CHECK(!Names(oneByOne, "event 0"));
    // set 0 with 7, set 0 with 8, wait 0 with 8: set again and another info; the wait with 7: set again alone
    CHECK((CheckEventSteps(S{{St, 0u, 7u}, {St, 0u, 8u}, {W, 0u, 8u}}, false) == std::vector<std::string>{
        "sets event 0 again before a reset", "waits for event 0 with another dependency info than its set's"}));
    CHECK((CheckEventSteps(S{{St, 0u, 7u}, {St, 0u, 8u}, {W, 0u, 7u}}, false) ==
           std::vector<std::string>{"sets event 0 again before a reset"}));
    // the contract's "by number": two events left set, set as 3 then 1; the end's messages for 1, then 3
    const S twoLeft{{St, 3u, 0u}, {St, 1u, 0u}};
    CHECK((CheckEventSteps(twoLeft, true) == std::vector<std::string>{
        "event 1 is still set at the end: the next submission's wait finds it set, and waits for nothing",
        "event 3 is still set at the end: the next submission's wait finds it set, and waits for nothing"}));
    // a version whose end goes down the event numbers: 3, then 1
    WRONG("end_not_by_number", (CheckEventSteps(twoLeft, true) == std::vector<std::string>{
        "event 3 is still set at the end: the next submission's wait finds it set, and waits for nothing",
        "event 1 is still set at the end: the next submission's wait finds it set, and waits for nothing"}));
    // By hand: a wait that lowers the flag: set 1, wait 1, submitted again: no message
    WRONG("wait_lowers", CheckEventSteps(setWait, true).empty());
    // By hand: one state for every event: set 0, wait 1: nothing reported
    WRONG("one_state", oneByOne.empty());
    // By hand: a reset that does nothing: set 0, reset 0, wait 0: nothing reported
    WRONG("reset_ignored", CheckEventSteps(S{{St, 0u, 0u}, {R, 0u, 0u}, {W, 0u, 0u}}, false).empty());
    // By hand: both messages for a wait on an event not set: set 0 with 7, reset 0, wait 0 with 8
    const S both{{St, 0u, 7u}, {R, 0u, 0u}, {W, 0u, 8u}};
    CHECK((CheckEventSteps(both, false) == std::vector<std::string>{"waits for event 0, which nothing set before it: the GPU waits for ever"}));
    WRONG("both_messages", (CheckEventSteps(both, false) == std::vector<std::string>{
        "waits for event 0, which nothing set before it: the GPU waits for ever",
        "waits for event 0 with another dependency info than its set's"}));
}

// =====================================================================================================================
// Step 11: the plan
TRACE(step11_plan)
{
    std::vector<PassDescription> passes = {
        {"a", {{0u, Access::Write}}},
        {"b", {{1u, Access::Write}}},
        {"c", {{0u, Access::Read}, {2u, Access::Write}}},
        {"d", {{1u, Access::Read}, {0u, Access::Read}, {3u, Access::Write}}},
    };
    std::vector<SplitPoint> plan = PlanSplits(passes, {0u, 1u, 2u, 3u});
        // {a, c, 0, split}: b runs between, and does not touch 0
        // {a, d, 0, not split}: c, between, reads 0
        // {b, d, 1, split}: c, between, does not touch 1
    CHECK(plan.size() == 3u && Is(plan[0], 0u, 2u, 0u, true) && Is(plan[1], 0u, 3u, 0u, false) && Is(plan[2], 1u, 3u, 1u, true));
    std::vector<SplitPoint> moved = PlanSplits(passes, {1u, 0u, 2u, 3u});
        // {a, c, 0, not split}: next to each other now, at positions 1 and 2
        // {b, d, 1, split}: d's writers by position, b (at 0) before a (at 1)
        // {a, d, 0, not split}
    CHECK(moved.size() == 3u && Is(moved[0], 0u, 2u, 0u, false) && Is(moved[1], 1u, 3u, 1u, true) && Is(moved[2], 0u, 3u, 0u, false));
    // By hand: pass numbers for positions: a (0) and c (2) look apart in the second order   //~
    WRONG("numbers_not_positions", moved.size() == 3u && Is(moved[0], 0u, 2u, 0u, true));
    // By hand: only split edges planned: one point in the second order   //~
    WRONG("only_split", moved.size() == 1u && Is(moved[0], 1u, 3u, 1u, true));
    // By hand: writer and reader swapped   //~
    WRONG("swapped", plan.size() == 3u && plan[0].writer == 2u && plan[0].reader == 0u);
    // By hand: d's writers by number, not position: a before b in the second order   //~
    WRONG("writers_unsorted", moved.size() == 3u && Is(moved[1], 0u, 3u, 0u, false) && Is(moved[2], 1u, 3u, 1u, true));
    // By hand: the passes between ignored: a to d split in the first order   //~
    WRONG("between_ignored", plan.size() == 3u && Is(plan[1], 0u, 3u, 0u, true));
    (void)Four();   //~
}

TRACE(byhand_step11_cases)
{
    // further cases, from the tests
    {   // the order a, c, b, d: a and c next to each other
        const auto plan = PlanSplits(Four(), {0u, 2u, 1u, 3u});
        bool found = false;
        for (const SplitPoint& p : plan)
            if (p.writer == 0u && p.reader == 2u) { found = true; CHECK(!p.split); }
        CHECK(found);
    }
    {   // c, b, a, d: c before a, not a valid order; the edge a to c still planned, never split
        const auto plan = PlanSplits(Four(), {2u, 1u, 0u, 3u});
        bool found = false;
        for (const SplitPoint& p : plan)
            if (p.writer == 0u && p.reader == 2u) { found = true; CHECK(!p.split); WRONG("wraps", p.split); }
        CHECK(found);
    }
    {   // a writes 0, b reads 0 and writes 1, c writes 0: b between reads 0, no split; with b touching only 1, split
        const std::vector<PassDescription> passes{{"a", {{0u, Access::Write}}}, {"b", {{0u, Access::Read}, {1u, Access::Write}}},
                                                  {"c", {{0u, Access::Write}}}};
        const auto plan = PlanSplits(passes, {0u, 1u, 2u});
        CHECK(plan.size() == 3u && Is(plan[0], 0u, 1u, 0u, false) && Is(plan[1], 0u, 2u, 0u, false) && Is(plan[2], 1u, 2u, 0u, false));
        const std::vector<PassDescription> apart{{"a", {{0u, Access::Write}}}, {"b", {{1u, Access::Write}}}, {"c", {{0u, Access::Write}}}};
        const auto split = PlanSplits(apart, {0u, 1u, 2u});
        CHECK(split.size() == 1u && Is(split[0], 0u, 2u, 0u, true));
    }
    {   // r reads 5; w writes 5 and 4; x writes 6; u reads 5, then 4
        const std::vector<PassDescription> more{{"r", {{5u, Access::Read}}}, {"w", {{5u, Access::Write}, {4u, Access::Write}}},
                                                {"x", {{6u, Access::Write}}}, {"u", {{5u, Access::Read}, {4u, Access::Read}}}};
        const auto e = PlanSplits(more, {0u, 1u, 2u, 3u});
        CHECK(e.size() == 3u && Is(e[0], 0u, 1u, 5u, false) && Is(e[1], 1u, 3u, 4u, true) && Is(e[2], 1u, 3u, 5u, true));
        WRONG("resources_unsorted", e.size() == 3u && e[1].resource == 5u && e[2].resource == 4u);
    }
    {   // e reads 0, as c does, and 2, which c wrote: c to e only on 2
        auto five = Four();
        five.push_back({"e", {{0u, Access::Read}, {2u, Access::Read}}});
        uint32_t fromC = 0u, onTwo = 0u;
        for (const SplitPoint& p : PlanSplits(five, {0u, 1u, 2u, 3u, 4u}))
            if (p.writer == 2u && p.reader == 4u) { ++fromC; if (p.resource == 2u) ++onTwo; }
        CHECK(fromC == 1u && onTwo == 1u);
        WRONG("read_read", fromC == 2u && onTwo == 1u);
        // c and d both only read 0: no point from c to d
        bool cd = false;
        for (const SplitPoint& p : PlanSplits(Four(), {0u, 1u, 2u, 3u})) cd = cd || (p.writer == 2u && p.reader == 3u);
        CHECK(!cd);
    }
}
