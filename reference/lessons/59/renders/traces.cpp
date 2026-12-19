// Lesson 59's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 59 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer files (answer/src), which are linked first, so the answer's definitions are what runs.
// The GPU traces run on this machine's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits), one queue family) with validation
// layer 1.4.357, through the engine's own Instance, Device (timeline semaphores on, as the tests' TimelineKit), allocator
// and a command pool of the graphics family. They run as an app does, under FRG's messenger, which returns VK_FALSE: a
// reported call goes on. One more messenger keeps the id of each error the layer reports; where the page names the tests'
// messenger, g_stopReported makes it return VK_TRUE, as the tests' StopReportedCalls (GpuDevice.hpp) does.
#include <Commands/Command.hpp>
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/DeviceFeatureSet.hpp>
#include <Devices/Instance.hpp>
#include <Devices/Queues.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Buffer.hpp>
#include <Sync/Sync.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <initializer_list>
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

// ---- the layer's reports: the message id of each error, kept
static std::vector<std::string> g_reports;
static bool g_stopReported = false;   // true: answer as the tests' messenger does, VK_TRUE, so a reported call stops
static VKAPI_ATTR VkBool32 VKAPI_CALL Keep(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                           const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (!(severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)) return VK_FALSE;
    g_reports.push_back(data->pMessageIdName ? data->pMessageIdName : "");
    if (*::trace::Variant()) std::printf("  report: %s\n", g_reports.back().c_str());
    return g_stopReported ? VK_TRUE : VK_FALSE;
}
static bool Reported(const std::string& id)
{
    return std::any_of(g_reports.begin(), g_reports.end(), [&](const std::string& r) { return r.find(id) != std::string::npos; });
}

// ---- a log sink, and an assertion counter, for what the traces claim of them
struct Captured
{
    std::shared_ptr<MemorySink> sink = std::make_shared<MemorySink>();
    Captured() { Log::AddSink(sink); }
    ~Captured() { Log::ClearSinks(); Log::Reset(); }
    size_t Count(LogLevel level, const std::string& category) const
    {
        size_t n = 0;
        for (const LogRecord& r : sink->Records()) n += r.level == level && r.category == category;
        return n;
    }
    size_t AtLeast(LogLevel level) const
    {
        size_t n = 0;
        for (const LogRecord& r : sink->Records()) n += r.level >= level;
        return n;
    }
    std::string First(const std::string& start) const
    {
        for (const LogRecord& r : sink->Records())
            if (r.message.rfind(start, 0) == 0) return r.message;
        return "";
    }
    bool Holds(LogLevel level, const std::string& category, const std::string& part) const
    {
        for (const LogRecord& r : sink->Records())
            if (r.level == level && r.category == category && r.message.find(part) != std::string::npos) return true;
        return false;
    }
};

// ---- what every GPU trace has: an instance with the layer, a device with timeline semaphores, the allocator, a pool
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
    auto instance = InstanceBuilder().SetApplicationName("lesson 59 traces").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    auto device = DeviceBuilder().SetPresentRequired(false).SetTimelineSemaphores(true).Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
    std::unique_ptr<Kit> kit(new Kit{std::move(instance).Value(), std::move(device).Value(), std::nullopt, std::nullopt});
    kit->allocator.emplace(MemoryAllocator::Create(kit->device).Value());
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
#define KIT()                                                                       \
    auto kit = MakeKit();                                                           \
    [[maybe_unused]] const Instance& instance = kit->instance;                      \
    [[maybe_unused]] const Device& device = kit->device;                            \
    [[maybe_unused]] MemoryAllocator& allocator = *kit->allocator

// A host-visible buffer of one word, 0, that a fill on the GPU writes (the tests' MakeBuffer).
static Buffer Word(const Device& device, MemoryAllocator& allocator)
{
    Buffer b = BufferBuilder().SetSize(4u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(MemoryUsage::HostVisible)
                   .Build(device, allocator).Value();
    std::memset(b.MappedData(), 0, 4u);
    return b;
}
static uint32_t Read(const Buffer& b) { uint32_t v = 0; std::memcpy(&v, b.MappedData(), 4u); return v; }
static uint64_t Counter(const Device& device, VkSemaphore s)
{
    uint64_t v = 0;
    vkGetSemaphoreCounterValue(device.Handle(), s, &v);
    return v;
}
template <typename T> static T Fake(uintptr_t n) { return reinterpret_cast<T>(n); }
static bool IsVariant(const char* v) { return std::strcmp(::trace::Variant(), v) == 0; }
// In the build of a wrong version, a GPU trace runs only if it checks that version: a version broken some other way
// could lose the device, or leave work waiting for ever.
static bool Skip(std::initializer_list<const char*> about)
{
    const char* v = ::trace::Variant();
    if (!*v) return false;
    for (const char* a : about)
        if (std::strcmp(a, v) == 0) return false;
    return true;
}

// The made-up families of the tests and of the page
static const VkQueueFlags kAll = VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT;

// =====================================================================================================================
// Step 11: the three choices, on a made-up device of three families and on the course's GPU
TRACE(step11_choices)
{
    std::vector<QueueFamily> three = {
        {0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 1u, true},   // draws, and presents
        {1u, VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 2u, false},                          // computes and copies
        {2u, VK_QUEUE_TRANSFER_BIT, 1u, false}};                                                // copies only
    std::optional<uint32_t> g = FindGraphicsFamily(three);       // 0
    CHECK(g == 0u);
    std::optional<uint32_t> c = FindAsyncComputeFamily(three);   // 1: compute without drawing
    CHECK(c == 1u);
    WRONG("compute_one_pass", c == 0u);
    std::optional<uint32_t> t = FindTransferFamily(three);       // 2: copies and nothing else
    CHECK(t == 2u);
    WRONG("transfer_compute_alone", t == 1u);
    std::vector<QueueFamily> here = {{0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 1u, true}};
    std::optional<uint32_t> c0 = FindAsyncComputeFamily(here);   // 0: the fallback, the graphics family itself
    CHECK(c0 == 0u);
    std::optional<uint32_t> none = FindAsyncComputeFamily({});     // std::nullopt
    CHECK(!none.has_value());
}

// Step 11's further cases (the tests' own) and By-hand answers
TRACE(byhand_step11_cases)
{
    std::vector<QueueFamily> three = {{0u, kAll, 1u, true}, {1u, VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 2u, false},
                                      {2u, VK_QUEUE_TRANSFER_BIT, 1u, false}};
    std::vector<QueueFamily> noPresent = three;
    noPresent[0].supportsPresent = false;
    CHECK(!FindGraphicsFamily(noPresent).has_value());
    WRONG("graphics_no_present", FindGraphicsFamily(noPresent) == 0u);
    const std::vector<QueueFamily> presentFirst{{0u, VK_QUEUE_COMPUTE_BIT, 1u, true}, {1u, kAll, 1u, true}};
    CHECK(FindGraphicsFamily(presentFirst) == 1u);
    WRONG("graphics_or_present", FindGraphicsFamily(presentFirst) == 0u);
    const std::vector<QueueFamily> graphicsOnly{{0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_TRANSFER_BIT, 1u, true}};
    CHECK(!FindAsyncComputeFamily(graphicsOnly).has_value());
    WRONG("compute_none_is_zero", FindAsyncComputeFamily(graphicsOnly) == 0u);
    const std::vector<QueueFamily> course{{0u, kAll, 1u, true}};
    CHECK(FindTransferFamily(course) == 0u);
    const std::vector<QueueFamily> silent{{0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT, 1u, true}};
    CHECK(FindTransferFamily(silent) == 0u);
    WRONG("transfer_bit_only", !FindTransferFamily(silent).has_value());
    const std::vector<QueueFamily> computeOnly{{0u, VK_QUEUE_SPARSE_BINDING_BIT, 1u, false}, {1u, VK_QUEUE_COMPUTE_BIT, 1u, false}};
    CHECK(FindTransferFamily(computeOnly) == 1u);
    const std::vector<QueueFamily> sparse{{0u, VK_QUEUE_SPARSE_BINDING_BIT, 1u, false}};
    CHECK(!FindTransferFamily(sparse).has_value());
}

// =====================================================================================================================
// Step 12: the create-infos, field by field, with made-up handles
TRACE(step12_infos)
{
    CommandPoolDesc pd;                                   // family 0, flags RESET_COMMAND_BUFFER: the defaults
    pd.queueFamily = 3u;
    VkCommandPoolCreateInfo p = MakeCommandPoolCreateInfo(pd);
        // sType COMMAND_POOL_CREATE_INFO, queueFamilyIndex 3, flags RESET_COMMAND_BUFFER, pNext null
    CHECK(p.sType == VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO && p.queueFamilyIndex == 3u &&
          p.flags == VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT && p.pNext == nullptr);
    WRONG("pool_family_lost", p.queueFamilyIndex == 0u);
    VkCommandPool made = reinterpret_cast<VkCommandPool>(uintptr_t{0x70});   // made up: nothing reaches the GPU
    VkCommandBufferAllocateInfo a = MakeCommandBufferAllocateInfo(made, VK_COMMAND_BUFFER_LEVEL_SECONDARY, 4u);
        // commandPool 0x70, level SECONDARY, commandBufferCount 4
    CHECK(a.sType == VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO && a.commandPool == made &&
          a.level == VK_COMMAND_BUFFER_LEVEL_SECONDARY && a.commandBufferCount == 4u);
    VkCommandBufferBeginInfo b = MakeCommandBufferBeginInfo(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);
        // flags ONE_TIME_SUBMIT, pInheritanceInfo null: a primary buffer's
    CHECK(b.sType == VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO && b.flags == VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT &&
          b.pInheritanceInfo == nullptr);
    FenceDesc fd;
    fd.signalled = true;
    VkFenceCreateInfo f = MakeFenceCreateInfo(fd);       // flags SIGNALED, pNext null
    CHECK(f.sType == VK_STRUCTURE_TYPE_FENCE_CREATE_INFO && f.flags == VK_FENCE_CREATE_SIGNALED_BIT && f.pNext == nullptr);
    SemaphoreDesc sd;
    sd.timeline = true;
    sd.initialValue = 40u;
    VkSemaphoreTypeCreateInfo storage{};
    VkSemaphoreCreateInfo s = MakeSemaphoreCreateInfo(sd, storage);
        // s.pNext is &storage; storage: sType SEMAPHORE_TYPE_CREATE_INFO, TIMELINE, initialValue 40, pNext null
    CHECK(s.sType == VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO && s.pNext == &storage);
    CHECK(storage.sType == VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO && storage.semaphoreType == VK_SEMAPHORE_TYPE_TIMELINE &&
          storage.initialValue == 40u && storage.pNext == nullptr);
}

// Step 12's further cases (the tests' own) and By-hand answers
TRACE(byhand_step12_cases)
{
    VkBaseOutStructure extra{};
    CommandPoolDesc pd;
    pd.extensionStructs = {&extra};
    CHECK(MakeCommandPoolCreateInfo(pd).pNext == &extra);
    WRONG("pool_chain_lost", MakeCommandPoolCreateInfo(pd).pNext == nullptr);
    VkCommandBufferInheritanceInfo inherit{};
    inherit.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO;
    const VkCommandBufferBeginInfo b = MakeCommandBufferBeginInfo(
        VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT | VK_COMMAND_BUFFER_USAGE_SIMULTANEOUS_USE_BIT, &inherit);
    CHECK(b.flags == (VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT | VK_COMMAND_BUFFER_USAGE_SIMULTANEOUS_USE_BIT));
    CHECK(b.pInheritanceInfo == &inherit);
    WRONG("inheritance_lost", b.pInheritanceInfo == nullptr);
    CHECK(MakeFenceCreateInfo(FenceDesc{}).flags == 0u);
    VkExportFenceCreateInfo exportFence{};
    exportFence.sType = VK_STRUCTURE_TYPE_EXPORT_FENCE_CREATE_INFO;
    FenceDesc fd;
    fd.extensionStructs = {&exportFence};
    CHECK(MakeFenceCreateInfo(fd).pNext == &exportFence);
    VkExportSemaphoreCreateInfo exportInfo{};
    exportInfo.sType = VK_STRUCTURE_TYPE_EXPORT_SEMAPHORE_CREATE_INFO;
    SemaphoreDesc timeline;
    timeline.timeline = true;
    timeline.initialValue = 40u;
    timeline.extensionStructs = {&exportInfo};
    VkSemaphoreTypeCreateInfo type{};
    const VkSemaphoreCreateInfo t = MakeSemaphoreCreateInfo(timeline, type);
    CHECK(t.pNext == &type && type.pNext == &exportInfo);
    WRONG("yours_lost", t.pNext == &type && type.pNext == nullptr);
    SemaphoreDesc binary;
    binary.extensionStructs = {&exportInfo};
    VkSemaphoreTypeCreateInfo unused{};
    const VkSemaphoreCreateInfo bi = MakeSemaphoreCreateInfo(binary, unused);
    CHECK(bi.pNext == &exportInfo && unused.sType == 0 && unused.pNext == nullptr);
    WRONG("binary_chains_type", bi.pNext == &unused);
}

// =====================================================================================================================
// Step 13: Lessons 15 and 36's Create functions, through Step 12's, on the GPU
TRACE(step13_creates)
{
    if (Skip({"pool_create_flags_lost", "fence_create_signalled_lost"})) return; //~
    KIT(); //~
    CommandPool pool = CommandPool::Create(device, CommandPoolDesc{}).Value();   // flags RESET_COMMAND_BUFFER, family 0
    VkCommandBuffer cb = pool.AllocatePrimary().Value();
    VkResult r = vkResetCommandBuffer(cb, 0u);       // VK_SUCCESS, and no report: the pool allows a reset of one buffer
    CHECK(r == VK_SUCCESS && !Reported("00046"));
    WRONG("pool_create_flags_lost", r == VK_SUCCESS && Reported("VUID-vkResetCommandBuffer-commandBuffer-00046"));
    Fence fence = FenceBuilder().SetSignalled(true).Build(device).Value();   // IsSignalled(): true
    CHECK(fence.IsSignalled());
    WRONG("fence_create_signalled_lost", !fence.IsSignalled());
    SemaphoreDesc sd;
    sd.timeline = true;
    sd.initialValue = 3u;
    Semaphore s = Semaphore::Create(device, sd).Value();   // IsTimeline(): true; its counter, read with Vulkan: 3
    CHECK(s.IsTimeline() && Counter(device, s.Handle()) == 3u && g_reports.empty());
}

// =====================================================================================================================
// Step 14: the command pool builder
TRACE(step14_builder)
{
    CommandPoolBuilder b;                                // flags RESET_COMMAND_BUFFER, the default
    b.SetQueueFamily(3u).SetTransient(true).SetResettable(false);   // flags TRANSIENT: the default bit cleared
    CHECK(b.Desc().flags == VK_COMMAND_POOL_CREATE_TRANSIENT_BIT && b.Desc().queueFamily == 3u);
    WRONG("resettable_cannot_clear",
          b.Desc().flags == (VK_COMMAND_POOL_CREATE_TRANSIENT_BIT | VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT));
    b.SetProtected(true);                                // TRANSIENT | PROTECTED
    CHECK(b.Desc().flags == (VK_COMMAND_POOL_CREATE_TRANSIENT_BIT | VK_COMMAND_POOL_CREATE_PROTECTED_BIT));
    b.AddFlags(VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);   // all three
    CHECK(b.Desc().flags == (VK_COMMAND_POOL_CREATE_TRANSIENT_BIT | VK_COMMAND_POOL_CREATE_PROTECTED_BIT |
                             VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT));
    WRONG("addflags_replaces", b.Desc().flags == VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);
}

// Step 14's further cases (the tests' own), the GPU one, and By-hand answers
TRACE(byhand_step14_cases)
{
    CHECK(CommandPoolBuilder().SetProtected(true).Desc().flags ==
          (VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT | VK_COMMAND_POOL_CREATE_PROTECTED_BIT));
    CommandPoolBuilder p;
    int extra = 0;
    p.AddFlags(VK_COMMAND_POOL_CREATE_TRANSIENT_BIT).AddExtensionStruct(&extra);
    CHECK(p.Desc().flags == (VK_COMMAND_POOL_CREATE_TRANSIENT_BIT | VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT));
    CHECK(p.Desc().extensionStructs == std::vector<void*>{&extra});
    CHECK(MakeCommandPoolCreateInfo(p.Desc()).pNext == &extra);
    WRONG("addflags_replaces", p.Desc().flags == VK_COMMAND_POOL_CREATE_TRANSIENT_BIT);
    if (Skip({"build_default"})) return;
    KIT();
    Result<CommandPool> built = CommandPoolBuilder().SetQueueFamily(device.GraphicsQueue().FamilyIndex())
                                    .AddFlags(VK_COMMAND_POOL_CREATE_TRANSIENT_BIT).Build(device);
    CHECK(built.HasValue() && built->AllocatePrimary().HasValue() && g_reports.empty());
    // A Build that passes a default description: the same pool here (family 0 is the graphics family, and the default)
    CHECK(device.GraphicsQueue().FamilyIndex() == CommandPoolDesc{}.queueFamily);
    WRONG("build_default", built.HasValue() && g_reports.empty());
}

// =====================================================================================================================
// Step 15: the lifecycle, pair by pair
TRACE(step15_lifecycle)
{
    bool a = IsLegalTransition(RecordingState::Initial, RecordingState::Recording);      // true: begin
    CHECK(a);
    bool b = IsLegalTransition(RecordingState::Pending, RecordingState::Executable);     // true: its execution completes
    CHECK(b);
    WRONG("no_completion", !b);
    bool c = IsLegalTransition(RecordingState::Executable, RecordingState::Recording);   // false: not every pool allows it
    CHECK(!c);
    bool d = IsLegalTransition(RecordingState::Pending, RecordingState::Initial);        // false: the GPU may be reading it
    CHECK(!d);
    WRONG("reset_anything", d);
    bool e = IsLegalTransition(RecordingState::Initial, RecordingState::Invalid);        // false: nothing recorded
    CHECK(!e);
}

// Step 15's table: all 25 pairs
TRACE(byhand_step15_table)
{
    using S = RecordingState;
    const S all[] = {S::Initial, S::Recording, S::Executable, S::Pending, S::Invalid};
    // rows: from; columns: to (Initial, Recording, Executable, Pending, Invalid)
    const bool want[5][5] = {{true, true, false, false, false},
                             {true, false, true, false, true},
                             {true, false, false, true, true},
                             {false, false, true, false, true},
                             {true, false, false, false, false}};
    for (int f = 0; f < 5; ++f)
        for (int t = 0; t < 5; ++t)
            CHECK(IsLegalTransition(all[f], all[t]) == want[f][t]);
}

// =====================================================================================================================
// Step 16: a command buffer that knows its state, on the GPU, under FRG's messenger
TRACE(step16_buffer)
{
    if (Skip({"reset_while_pending", "complete_always_executable", "usage_not_kept", "reset_keeps_state", "invalid_needs_no_reset"})) return; //~
    int assertions = 0; //~
    SetAssertHandler([&assertions](const AssertionInfo&) { ++assertions; }); //~
    KIT(); //~
    CommandPool& pool = *kit->pool; //~
    Buffer word = Word(device, allocator); //~
    Fence fence = Fence::Create(device).Value(); //~
    CommandBuffer cb(pool.AllocatePrimary().Value());   // State(): Initial
    CHECK(cb.State() == RecordingState::Initial && cb.Handle() != VK_NULL_HANDLE);
    Result<void> early = cb.End();   // InvalidArgument: "End on a initial command buffer: only a recording one can end"
    CHECK(!early && early.GetError().Code() == ErrorCode::InvalidArgument &&
          early.GetError().Detail().find("End on a initial command buffer: only a recording one can end") != std::string::npos);
    CHECK(cb.State() == RecordingState::Initial);
    Result<void> begun = cb.Begin();                    // Recording, its usage ONE_TIME_SUBMIT (the default)
    CHECK(begun.HasValue() && cb.State() == RecordingState::Recording);
    vkCmdFillBuffer(cb.Handle(), word.Handle(), 0u, VK_WHOLE_SIZE, 7u);
    Result<void> ended = cb.End();                      // Executable
    CHECK(ended.HasValue() && cb.State() == RecordingState::Executable);
    Result<void> again = cb.Begin();    // InvalidArgument: "Begin on a executable command buffer: Reset it first"
    CHECK(!again && again.GetError().Code() == ErrorCode::InvalidArgument &&
          again.GetError().Detail().find("Begin on a executable command buffer: Reset it first") != std::string::npos);
    CHECK(cb.State() == RecordingState::Executable && g_reports.empty());
    VkCommandBufferSubmitInfo one{}; //~
    one.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO; //~
    one.commandBuffer = cb.Handle(); //~
    VkSubmitInfo2 submit{}; //~
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2; //~
    submit.commandBufferInfoCount = 1u; //~
    submit.pCommandBufferInfos = &one; //~
    Result<void> sent = device.GraphicsQueue().Submit(submit, fence.Handle());   // the GPU has it
    CHECK(sent.HasValue());
    cb.MarkSubmitted();                                 // Pending
    CHECK(cb.State() == RecordingState::Pending);
    Result<void> busy = cb.Reset();
        // InvalidArgument: "Reset on a pending command buffer: wait for its execution to complete first"
    CHECK(!busy && busy.GetError().Code() == ErrorCode::InvalidArgument &&
          busy.GetError().Detail().find("Reset on a pending command buffer: wait for its execution to complete first") !=
              std::string::npos);
    CHECK(cb.State() == RecordingState::Pending);
    WRONG("reset_while_pending", Reported("VUID-vkResetCommandBuffer-commandBuffer-00045") || busy.HasValue());
    Result<void> waited = fence.Wait();
    CHECK(waited.HasValue());
    cb.MarkComplete();                                  // Invalid: begun with ONE_TIME_SUBMIT; the word is 7
    CHECK(cb.State() == RecordingState::Invalid && Read(word) == 7u);
    WRONG("complete_always_executable", cb.State() == RecordingState::Executable);
    WRONG("usage_not_kept", cb.State() == RecordingState::Executable);
    Result<void> stale = cb.Begin();    // InvalidArgument: "Begin on a invalid command buffer: Reset it first"
    CHECK(!stale && stale.GetError().Code() == ErrorCode::InvalidArgument &&
          stale.GetError().Detail().find("Begin on a invalid command buffer: Reset it first") != std::string::npos);
    CHECK(cb.State() == RecordingState::Invalid && g_reports.empty());
    WRONG("invalid_needs_no_reset",
          !stale && stale.GetError().Detail().find("Begin on a invalid command buffer: only an initial one can begin") !=
                        std::string::npos);
    Result<void> reset = cb.Reset();                    // Initial
    CHECK(reset.HasValue() && cb.State() == RecordingState::Initial && g_reports.empty());
    WRONG("reset_keeps_state", cb.State() == RecordingState::Invalid);
    CHECK(assertions == 0);
    (void)device.WaitIdle(); //~
    SetAssertHandler(nullptr); //~
}

// Step 16's further cases (the tests' own) and By-hand answers
TRACE(byhand_step16_cases)
{
    int assertions = 0;
    SetAssertHandler([&assertions](const AssertionInfo&) { ++assertions; });
    {
        CommandBuffer made(Fake<VkCommandBuffer>(0x59));   // made up: no Vulkan call is made below
        made.MarkSubmitted();
        CHECK(assertions == 1 && made.State() == RecordingState::Initial);
        WRONG("submitted_from_anything", made.State() == RecordingState::Pending);
        WRONG("submitted_no_assert", assertions == 0);
        made.MarkComplete();
        CHECK(assertions == 2 && made.State() == RecordingState::Initial);
    }
    if (!Skip({"complete_always_invalid"}))
    {
        KIT();
        CommandPool& pool = *kit->pool;
        Buffer word = Word(device, allocator);
        Fence fence = Fence::Create(device).Value();
        CommandBuffer cb(pool.AllocatePrimary().Value());
        const Result<void> begun = cb.Begin(0u);                      // usage 0: not one-time
        CHECK(begun.HasValue());
        const Result<void> twice = cb.Begin();                        // while recording
        CHECK(!twice && twice.GetError().Detail().find("Begin on a recording command buffer: only an initial one can begin") !=
                            std::string::npos);
        vkCmdFillBuffer(cb.Handle(), word.Handle(), 0u, VK_WHOLE_SIZE, 9u);
        const Result<void> ended = cb.End();
        CHECK(ended.HasValue());
        for (int run = 0; run < 2; ++run)
        {
            std::memset(word.MappedData(), 0, 4u);
            const Result<void> reset = fence.Reset();
            CHECK(reset.HasValue());
            VkCommandBufferSubmitInfo one{};
            one.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
            one.commandBuffer = cb.Handle();
            VkSubmitInfo2 submit{};
            submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
            submit.commandBufferInfoCount = 1u;
            submit.pCommandBufferInfos = &one;
            const Result<void> sent = device.GraphicsQueue().Submit(submit, fence.Handle());
            CHECK(sent.HasValue());
            cb.MarkSubmitted();
            const Result<void> waited = fence.Wait();
            CHECK(waited.HasValue());
            const Result<void> pendingBegin = cb.Begin();             // while pending
            CHECK(!pendingBegin && pendingBegin.GetError().Detail().find("Begin on a pending command buffer: only an initial one can begin") !=
                                       std::string::npos);
            cb.MarkComplete();
            CHECK(cb.State() == RecordingState::Executable && Read(word) == 9u);   // executable again, and it ran again
            WRONG("complete_always_invalid", cb.State() == RecordingState::Invalid);
        }
        CHECK(assertions == 2 && g_reports.empty());
        (void)device.WaitIdle();
    }
    SetAssertHandler(nullptr);
}

// =====================================================================================================================
// Step 17: timelines, on the GPU
TRACE(step17_timeline)
{
    if (Skip({"initial_lost", "signal_no_call", "timeout_logged"})) return; //~
    KIT(); //~
    Captured log; //~
    TimelineSemaphore t = TimelineSemaphore::Create(device, 5u).Value();   // a counter at 5
    uint64_t now = t.Value().Value();                                       // 5
    CHECK(now == 5u);
    WRONG("initial_lost", now == 0u);
    Result<void> up = t.Signal(7u);                                         // the counter: 7
    CHECK(up.HasValue() && t.Value().Value() == 7u);
    WRONG("signal_no_call", t.Value().Value() == 5u);
    Result<void> back = t.Signal(7u);       // InvalidArgument: "Signal(7) on a timeline at 7: a timeline only rises"
    CHECK(!back && back.GetError().Code() == ErrorCode::InvalidArgument &&
          back.GetError().Detail().find("Signal(7) on a timeline at 7: a timeline only rises") != std::string::npos);
    CHECK(g_reports.empty());
    Result<void> ready = t.WaitFor(7u, 0u);                                 // success: 7 is reached already
    CHECK(ready.HasValue());
    Result<void> early = t.WaitFor(8u, 1'000'000u);                         // Timeout after 1 ms; nothing logged
    CHECK(!early && early.GetError().Code() == ErrorCode::Timeout && log.AtLeast(LogLevel::Error) == 0u);
    WRONG("timeout_logged", !early && log.AtLeast(LogLevel::Error) == 1u);
    Semaphore s = Semaphore::CreateTimeline(device, 3u).Value();            // IsTimeline(): true
    CHECK(s.IsTimeline());
    Result<void> three = s.WaitValue(3u, 0u);                               // success
    CHECK(three.HasValue());
    Semaphore binary = Semaphore::Create(device).Value();
    Result<void> no = binary.WaitValue(1u, 0u);
        // InvalidArgument: "WaitValue on a binary semaphore: only a timeline has a value to wait for"
    CHECK(!no && no.GetError().Code() == ErrorCode::InvalidArgument &&
          no.GetError().Detail().find("WaitValue on a binary semaphore: only a timeline has a value to wait for") != std::string::npos);
    CHECK(g_reports.empty());
}

// Step 17's further cases and By-hand answers
TRACE(byhand_step17_cases)
{
    if (Skip({"settimeline_value_lost"})) return;
    {
        KIT();
        TimelineSemaphore t = TimelineSemaphore::Create(device, 7u).Value();
        const Result<void> five = t.Signal(5u);
        CHECK(!five && five.GetError().Code() == ErrorCode::InvalidArgument &&
              five.GetError().Detail().find("Signal(5) on a timeline at 7: a timeline only rises") != std::string::npos);
        const Result<void> eight = t.Signal(8u);
        CHECK(eight.HasValue() && t.Value().Value() == 8u && g_reports.empty());
        Semaphore four = Semaphore::CreateTimeline(device, 3u).Value();
        const Result<void> late = four.WaitValue(4u, 1'000'000u);
        CHECK(!late && late.GetError().Code() == ErrorCode::Timeout);
        // SetTimeline and AddExtensionStruct fill the description Step 12's chain test reads
        VkExportSemaphoreCreateInfo exportInfo{};
        exportInfo.sType = VK_STRUCTURE_TYPE_EXPORT_SEMAPHORE_CREATE_INFO;
        const SemaphoreDesc d = SemaphoreBuilder().SetTimeline(40u).AddExtensionStruct(&exportInfo).Desc();
        CHECK(d.timeline && d.initialValue == 40u && d.extensionStructs == std::vector<void*>{&exportInfo});
        WRONG("settimeline_value_lost", d.timeline && d.initialValue == 0u);
    }
}

// =====================================================================================================================
// Step 18: a submission's three lists, with made-up handles
TRACE(step18_lists)
{
    int assertions = 0; //~
    SetAssertHandler([&assertions](const AssertionInfo&) { ++assertions; }); //~
    VkSemaphore imageAvailable = reinterpret_cast<VkSemaphore>(uintptr_t{1});   // made up: nothing reaches the GPU
    VkSemaphore timeline = reinterpret_cast<VkSemaphore>(uintptr_t{2});
    VkCommandBuffer cb = reinterpret_cast<VkCommandBuffer>(uintptr_t{0x10});
    SubmitBuilder b;
    b.AddWait(imageAvailable, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT);   // waits: 1, value 0 (a binary one)
    CHECK(b.Desc().waits.size() == 1u && b.Desc().waits[0].semaphore == imageAvailable && b.Desc().waits[0].value == 0u &&
          b.Desc().waits[0].stageMask == VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT);
    b.AddWait(timeline, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, 17u);             // waits: 2, the second for 17
    CHECK(b.Desc().waits.size() == 2u && b.Desc().waits[1].value == 17u && assertions == 0);
    b.AddCommandBuffer(cb).AddSignal(timeline, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 18u);   // one buffer, one signal
    CHECK(b.Desc().commandBuffers.size() == 1u && b.Desc().signals.size() == 1u && b.Desc().signals[0].value == 18u);
    WRONG("signal_value_lost", b.Desc().signals.size() == 1u && b.Desc().signals[0].value == 0u);
    b.AddWait(timeline, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 20u);               // an assertion; still 2 waits
    CHECK(assertions == 1 && b.Desc().waits.size() == 2u);
    WRONG("wait_twice", assertions == 0 && b.Desc().waits.size() == 3u);
    VkSubmitInfo2 info = MakeSubmitInfo(b.Desc());
        // waitSemaphoreInfoCount 2, commandBufferInfoCount 1, signalSemaphoreInfoCount 1, each pointing into b.Desc()
    CHECK(info.sType == VK_STRUCTURE_TYPE_SUBMIT_INFO_2 && info.waitSemaphoreInfoCount == 2u &&
          info.commandBufferInfoCount == 1u && info.signalSemaphoreInfoCount == 1u);
    CHECK(info.pWaitSemaphoreInfos == b.Desc().waits.data());
    CHECK(info.pCommandBufferInfos == b.Desc().commandBuffers.data());
    CHECK(info.pSignalSemaphoreInfos == b.Desc().signals.data());
    WRONG("waits_not_counted", info.waitSemaphoreInfoCount == 0u);
    SetAssertHandler(nullptr); //~
}

// Step 18 on the GPU: a failed submission, under the tests' messenger
TRACE(step18_failed)
{
    if (Skip({"submit_not_logged"})) return; //~
    KIT(); //~
    g_stopReported = true; //~
    Captured log; //~
    Fence done = FenceBuilder().SetSignalled(true).Build(device).Value();   // already signalled
    Result<void> sent = SubmitBuilder().Submit(device.GraphicsQueue(), done.Handle());
        // VulkanCallFailed, VK_ERROR_VALIDATION_FAILED_EXT: the layer reported 04894, and its answer stopped the call;
        // one Error record in the category "Sync", naming vkQueueSubmit2
    CHECK(!sent && sent.GetError().Code() == ErrorCode::VulkanCallFailed &&
          sent.GetError().Vk() == VK_ERROR_VALIDATION_FAILED_EXT && Reported("VUID-vkQueueSubmit2-fence-04894"));
    CHECK(log.Count(LogLevel::Error, "Sync") == 1u && log.Holds(LogLevel::Error, "Sync", "vkQueueSubmit2"));
    CHECK(log.Count(LogLevel::Error, "Validation") >= 1u);   // the layer's own report, filed by FRG's messenger
    WRONG("submit_not_logged", !sent && log.Count(LogLevel::Error, "Sync") == 0u);
}

// Step 18's further cases on the GPU (the tests' own): a GPU signal, and a GPU wait that holds work back
TRACE(byhand_step18_gpu)
{
    if (Skip({"submit_cb_not_added"})) return;
    KIT();
    CommandPool& pool = *kit->pool;
    Buffer word = Word(device, allocator);
    TimelineSemaphore t = TimelineSemaphore::Create(device, 0u).Value();
    VkCommandBuffer cb = pool.AllocatePrimary().Value();
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    vkBeginCommandBuffer(cb, &begin);
    vkCmdFillBuffer(cb, word.Handle(), 0u, VK_WHOLE_SIZE, 19u);
    vkEndCommandBuffer(cb);
    const Result<void> sent = SubmitBuilder().AddWait(t.Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 10u).AddCommandBuffer(cb)
                                  .AddSignal(t.Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 11u).Submit(device.GraphicsQueue());
    CHECK(sent.HasValue());
    const Result<void> notYet = t.WaitFor(11u, 50'000'000u);   // 50 ms: the work waits for 10
    CHECK(!notYet && Read(word) == 0u);
    const Result<void> raised = t.Signal(10u);
    CHECK(raised.HasValue());
    const Result<void> done = t.WaitFor(11u, 5'000'000'000ull);
    CHECK(done.HasValue() && Read(word) == 19u && g_reports.empty());
    WRONG("submit_cb_not_added", done.HasValue() && Read(word) == 0u);
    if (Counter(device, t.Handle()) < 10u)   // whatever happened, the work must not be left waiting
    {
        VkSemaphoreSignalInfo si{};
        si.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SIGNAL_INFO;
        si.semaphore = t.Handle();
        si.value = 10u;
        vkSignalSemaphore(device.Handle(), &si);
    }
    (void)device.WaitIdle();
}

// =====================================================================================================================
// Step 19: the second queue's family, and the create-infos
TRACE(step19_second)
{
    std::vector<QueueFamily> rx9070 = {                  // your GPU's five families, from your report
        {0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT | VK_QUEUE_SPARSE_BINDING_BIT, 8u, true},
        {1u, VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT | VK_QUEUE_SPARSE_BINDING_BIT, 8u, false},
        {2u, VK_QUEUE_TRANSFER_BIT | VK_QUEUE_SPARSE_BINDING_BIT, 2u, false},
        {3u, VK_QUEUE_VIDEO_ENCODE_BIT_KHR, 1u, false},
        {4u, VK_QUEUE_VIDEO_DECODE_BIT_KHR, 1u, false}};
    std::optional<uint32_t> second = FindSeparateComputeFamily(rx9070, 0u);   // 1: computes without drawing
    CHECK(second == 1u);
    DeviceDesc desc;                                     // queueFamilyIndex 0, queuePriority 1.0: the defaults
    std::vector<VkDeviceQueueCreateInfo> two = MakeQueueCreateInfos(desc, second);
        // 2: family 0, then family 1; queueCount 1 each; both pQueuePriorities &desc.queuePriority
    CHECK(two.size() == 2u && two[0].queueFamilyIndex == 0u && two[1].queueFamilyIndex == 1u && two[0].queueCount == 1u &&
          two[1].queueCount == 1u && two[0].pQueuePriorities == &desc.queuePriority &&
          two[1].pQueuePriorities == &desc.queuePriority);
    WRONG("infos_no_second", two.size() == 1u);
    std::vector<QueueFamily> here = {{0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 1u, true}};
    std::optional<uint32_t> none = FindSeparateComputeFamily(here, 0u);     // std::nullopt: no other family
    CHECK(!none.has_value());
    WRONG("separate_none_is_graphics", none == 0u);
    std::vector<VkDeviceQueueCreateInfo> one = MakeQueueCreateInfos(desc, none);   // 1: family 0 alone
    CHECK(one.size() == 1u && one[0].queueFamilyIndex == 0u);
}

// Step 19's further cases (the tests' own) and By-hand answers
TRACE(byhand_step19_cases)
{
    std::vector<QueueFamily> three = {{0u, kAll, 1u, true}, {1u, VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 2u, false},
                                      {2u, VK_QUEUE_TRANSFER_BIT, 1u, false}};
    CHECK(FindSeparateComputeFamily(three, 0u) == 1u);
    CHECK(FindSeparateComputeFamily(three, 1u) == 0u);
    WRONG("separate_graphics_not_skipped", FindSeparateComputeFamily(three, 1u) == 1u);
    const std::vector<QueueFamily> twoThatDraw{{0u, kAll, 1u, true}, {1u, kAll, 1u, false},
                                               {2u, VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 2u, false}};
    CHECK(FindSeparateComputeFamily(twoThatDraw, 0u) == 2u);
    WRONG("separate_no_preference", FindSeparateComputeFamily(twoThatDraw, 0u) == 1u);
    const std::vector<QueueFamily> bothDraw{{0u, kAll, 1u, true}, {1u, kAll, 1u, true}};
    CHECK(FindSeparateComputeFamily(bothDraw, 0u) == 1u && FindSeparateComputeFamily(bothDraw, 1u) == 0u);
    WRONG("separate_fallback_takes_graphics", FindSeparateComputeFamily(bothDraw, 0u) == 0u);
    const std::vector<QueueFamily> copiesBeside{{0u, kAll, 1u, true}, {1u, VK_QUEUE_TRANSFER_BIT, 2u, false}};
    CHECK(!FindSeparateComputeFamily(copiesBeside, 0u).has_value());
    CHECK(!FindSeparateComputeFamily({}, 0u).has_value());
    DeviceDesc desc;
    desc.queueFamilyIndex = 2u;
    desc.queuePriority = 0.5f;
    const std::vector<VkDeviceQueueCreateInfo> two = MakeQueueCreateInfos(desc, 1u);
    CHECK(two.size() == 2u && two[0].queueFamilyIndex == 2u && two[1].queueFamilyIndex == 1u);
    for (const VkDeviceQueueCreateInfo& i : two)
        CHECK(i.sType == VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO && i.pNext == nullptr && i.flags == 0u &&
              i.queueCount == 1u && i.pQueuePriorities == &desc.queuePriority);
    CHECK(MakeQueueCreateInfos(desc, 2u).size() == 1u);
    WRONG("infos_graphics_twice", MakeQueueCreateInfos(desc, 2u).size() == 2u);
}

// =====================================================================================================================
// Step 20: the device makes the second queue, on this GPU (one family), under FRG's messenger
TRACE(step20_device)
{
    if (Skip({"hasasync_always", "log_always_compute", "computequeue_own", "applyto_drops"})) return; //~
    KIT(); //~
    Captured log; //~
    Device plain = DeviceBuilder().SetPresentRequired(false).Build(instance).Value();
    bool own = plain.HasAsyncComputeQueue();                   // false: not asked for
    CHECK(!own && plain.ComputeQueue().Handle() == plain.GraphicsQueue().Handle());
    WRONG("hasasync_always", own);
    Device asked = DeviceBuilder().SetPresentRequired(false).SetAsyncCompute(true).Build(instance).Value();
        // log: "Device created: llvmpipe (LLVM 21.1.7, 256 bits), 0 extensions, queue family 0"
    CHECK(log.Holds(LogLevel::Info, "Device", "Device created: llvmpipe (LLVM 21.1.7, 256 bits), 0 extensions, queue family 0") &&
          log.First("Device created: ").find("compute queue") == std::string::npos);
    WRONG("log_always_compute", log.First("Device created: ").find(", compute queue family 0") != std::string::npos);
    bool second = asked.HasAsyncComputeQueue();                // false: this GPU has one family
    CHECK(!second);
    VkQueue compute = asked.ComputeQueue().Handle();           // the graphics queue's handle
    CHECK(compute != VK_NULL_HANDLE && compute == asked.GraphicsQueue().Handle() &&
          asked.ComputeQueue().FamilyIndex() == 0u && g_reports.empty());
    WRONG("computequeue_own", compute == VK_NULL_HANDLE);
    DeviceFeatureSet set;
    set.AsyncCompute();
    DeviceBuilder builder;
    Result<void> applied = set.ApplyTo(builder, asked.PhysicalHandle());   // builder.Desc().asyncCompute: true
    CHECK(applied.HasValue() && builder.Desc().asyncCompute);
    WRONG("applyto_drops", !builder.Desc().asyncCompute);
}
