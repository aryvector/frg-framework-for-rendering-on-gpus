// Lesson 60's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 60 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/Commands/CommandPoolSet.cpp), which is linked first, so the answer's
// definitions are what runs.
// The GPU traces run on this machine's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits), one queue family) with validation
// layer 1.4.357, through the engine's own Instance, Device (timeline semaphores on, as the tests' kit), allocator and
// Lesson 59's SubmitBuilder. One more messenger keeps the id of each error the layer reports. Every GPU trace here runs
// under the tests' messenger: g_stopReported makes it return VK_TRUE, as the tests' StopReportedCalls (GpuDevice.hpp)
// does, so a reported call stops and never reaches the driver.
#include <Commands/Command.hpp>
#include <Commands/CommandPoolSet.hpp>
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Buffer.hpp>
#include <Sync/Sync.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <memory>
#include <optional>
#include <string>
#include <thread>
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
static std::atomic<bool> g_stopReported{false};   // true: answer VK_TRUE, as the tests' messenger does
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

// ---- what every GPU trace has: an instance with the layer, a device with timeline semaphores, the allocator
struct Kit
{
    Instance instance;   // first: destroyed last
    Device   device;
    std::optional<MemoryAllocator> allocator;
    VkDebugUtilsMessengerEXT       keep{VK_NULL_HANDLE};
    ~Kit()
    {
        (void)device.WaitIdle();
        allocator.reset();
        const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance.Handle(), "vkDestroyDebugUtilsMessengerEXT"));
        if (keep && destroy) destroy(instance.Handle(), keep, nullptr);
        g_stopReported = false;
    }
};
static std::unique_ptr<Kit> MakeKit()
{
    auto instance = InstanceBuilder().SetApplicationName("lesson 60 traces").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    auto device = DeviceBuilder().SetPresentRequired(false).SetTimelineSemaphores(true).Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
    std::unique_ptr<Kit> kit(new Kit{std::move(instance).Value(), std::move(device).Value(), std::nullopt});
    kit->allocator.emplace(MemoryAllocator::Create(kit->device).Value());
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
    [[maybe_unused]] MemoryAllocator& allocator = *kit->allocator

// A host-visible buffer of n words, all 0, that fills on the GPU write (the tests' ZeroedWords).
static Buffer Words(const Device& device, MemoryAllocator& allocator, uint32_t n)
{
    Buffer b = BufferBuilder().SetSize(4u * n).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(MemoryUsage::HostVisible)
                   .Build(device, allocator).Value();
    std::memset(b.MappedData(), 0, 4u * n);
    return b;
}
static uint32_t At(const Buffer& b, uint32_t word) { uint32_t v = 0; std::memcpy(&v, static_cast<const char*>(b.MappedData()) + 4u * word, 4u); return v; }
static void Clear(Buffer& b, uint32_t n) { std::memset(b.MappedData(), 0, 4u * n); }
// A primary buffer from pool, begun, one fill of `word` with `value`, ended (the tests' RecordFill).
static VkCommandBuffer Fill(CommandPool& pool, const Buffer& b, uint32_t word, uint32_t value)
{
    VkCommandBuffer cb = pool.AllocatePrimary().Value();
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    vkBeginCommandBuffer(cb, &begin);
    vkCmdFillBuffer(cb, b.Handle(), 4u * word, 4u, value);
    vkEndCommandBuffer(cb);
    return cb;
}
static VkResult BeginAgain(VkCommandBuffer cb)
{
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    return vkBeginCommandBuffer(cb, &begin);
}
// One submission of the buffers, waited for (the tests' RunAll). False when the submission failed.
static bool Run(const Device& device, const std::vector<VkCommandBuffer>& buffers)
{
    auto fence = Fence::Create(device).Value();
    SubmitBuilder submit;
    for (VkCommandBuffer cb : buffers) submit.AddCommandBuffer(cb);
    if (!submit.Submit(device.GraphicsQueue(), fence.Handle())) return false;
    return static_cast<bool>(fence.Wait(5'000'000'000ull));
}
static bool IsVariant(const char* v) { return std::strcmp(::trace::Variant(), v) == 0; }
// In the build of a wrong version, a GPU trace runs only if it checks that version: a version broken some other way
// could read past a vector or leave work waiting.
static bool Skip(std::initializer_list<const char*> about)
{
    const char* v = ::trace::Variant();
    if (!*v) return false;
    for (const char* a : about)
        if (std::strcmp(a, v) == 0) return false;
    return true;
}

static const std::string kTwoThreads = " is recorded from two threads; a command pool is not internally synchronised";
static const std::string kAcross = " is reused across frames; the earlier frame may still be executing";

// =====================================================================================================================
// Step 2: the grid's numbers (IndexFor and Count, given in CommandPoolSet.hpp)
TRACE(byhand_step2_grid)
{
    const CommandPoolSet set{3u, 2u};
    CHECK(set.Count() == 6u);
    CHECK(set.IndexFor(0u, 0u) == 0u && set.IndexFor(1u, 0u) == 1u && set.IndexFor(2u, 0u) == 2u);
    CHECK(set.IndexFor(0u, 1u) == 3u && set.IndexFor(1u, 1u) == 4u && set.IndexFor(2u, 1u) == 5u);
    CHECK(set.IndexFor(2u, 1u) == (1u % 2u) * 3u + 2u % 3u);
    CHECK(set.IndexFor(0u, 2u) == 0u && set.IndexFor(0u, 4u) == 0u && set.IndexFor(0u, 3u) == 3u);   // frames 0, 2, 4: slot 0
    CHECK(set.IndexFor(1u, 7u) == 4u);                                       // frame 7: slot 1
    CHECK(CommandPoolSet(4u, 2u).Count() == 8u);                             // the product, not the sum (6)
    CHECK(CommandPoolSet(0u, 0u).Count() == 1u);                             // 0 is taken as 1
}

// =====================================================================================================================
// Step 8: the plan's check
TRACE(step8_plan)
{
    std::vector<PlannedRecording> plan = {
        {0u, 0u, 1u},    // {thread, frame slot, pool}: thread 0, slot 0, pool 1
        {0u, 0u, 1u},    // the same thread and slot: it records after the first
        {2u, 0u, 1u},    // thread 2, the same pool: it may record while either of the two does
        {0u, 1u, 4u},
        {1u, 1u, 5u}};
    std::vector<std::string> m = ValidateRecordingPlan(plan);
        // 2 messages, both "pool 1 is recorded from two threads; a command pool is not internally synchronised":
        // one for entries 0 and 2, one for entries 1 and 2
    CHECK(m.size() == 2u);
    CHECK(m.size() == 2u && m[0] == "pool 1" + kTwoThreads && m[1] == "pool 1" + kTwoThreads);
    CHECK(ValidateRecordingPlan({plan[0], plan[2]}).size() == 1u && ValidateRecordingPlan({plan[1], plan[2]}).size() == 1u);   // the two pairs
    CHECK(ValidateRecordingPlan({plan[0], plan[1]}).empty());                // entries 0 and 1: no conflict
    WRONG("plan_neighbours_only", m.size() == 1u);
    WRONG("plan_same_slot_reported", m.size() == 3u);
    WRONG("plan_pools_not_compared", m.size() == 9u);
}

TRACE(byhand_step8_cases)
{
    // further cases: the tests' plans, then this page's two
    const std::vector<std::string> a = ValidateRecordingPlan({{0u, 0u, 0u}, {1u, 0u, 0u}});
    CHECK(a.size() == 1u && a[0] == "pool 0" + kTwoThreads);
    const std::vector<std::string> b = ValidateRecordingPlan({{0u, 0u, 3u}, {0u, 1u, 3u}});
    CHECK(b.size() == 1u && b[0] == "pool 3" + kAcross);
    const CommandPoolSet set{4u, 2u};
    std::vector<PlannedRecording> good;
    for (uint32_t frame = 0u; frame < 2u; ++frame)
        for (uint32_t thread = 0u; thread < 4u; ++thread)
            good.push_back({thread, frame, set.IndexFor(thread, frame)});
    const std::vector<std::string> c = ValidateRecordingPlan(good);
    CHECK(good.size() == 8u && c.empty());
    WRONG("plan_pools_not_compared", c.size() == 28u &&
          std::count_if(c.begin(), c.end(), [](const std::string& s) { return s.find(kAcross) != std::string::npos; }) == 4);
    const std::vector<std::string> d = ValidateRecordingPlan({{0u, 0u, 2u}, {1u, 1u, 2u}});
    CHECK(d.size() == 1u && d[0] == "pool 2" + kTwoThreads);
    WRONG("plan_slot_own_if", d.size() == 2u && d[0] == "pool 2" + kTwoThreads && d[1] == "pool 2" + kAcross);
    CHECK(ValidateRecordingPlan({}).empty());
    CHECK(ValidateRecordingPlan({{3u, 1u, 6u}}).empty());
}

// =====================================================================================================================
// Step 9: the pools
TRACE(step9_pools)
{
    if (Skip({"create_resettable_left"})) return;                                             //~
    KIT();                                                                                     //~
    CommandPoolSet set{3u, 2u};                                     // Count() 6
    uint32_t family = device.GraphicsQueue().FamilyIndex();         // 0: this GPU's only family
    Result<std::vector<CommandPool>> pools = CreateCommandPools(device, set, family);
        // success: 6 pools, six different handles, and each hands out a buffer
    CHECK(set.Count() == 6u && pools && pools->size() == 6u && family == 0u);
    uint32_t families = 0u;                                                                    //~
    vkGetPhysicalDeviceQueueFamilyProperties(device.PhysicalHandle(), &families, nullptr);    //~
    CHECK(families == 1u);                                                  // "this GPU's only family"
    bool distinct = true;                                                                      //~
    for (size_t i = 0; pools && i < pools->size(); ++i)                                        //~
        for (size_t j = 0; j < i; ++j) distinct = distinct && (*pools)[i].Handle() != (*pools)[j].Handle();   //~
    CHECK(distinct);
    bool hands = true;                                                                         //~
    for (size_t i = 0; pools && i < pools->size(); ++i)                                        //~
    {                                                                                          //~
        Result<VkCommandBuffer> one = (*pools)[i].AllocatePrimary();                           //~
        hands = hands && one && *one != VK_NULL_HANDLE;                                        //~
    }                                                                                          //~
    CHECK(hands);
    CommandPool& mine = (*pools)[set.IndexFor(2u, 1u)];             // thread 2, slot 1: pool 5
    CHECK(&mine == &(*pools)[5] && set.IndexFor(2u, 1u) == 5u);
    VkCommandBuffer cb = mine.AllocatePrimary().Value();            // a primary buffer of pool 5
    CHECK(cb != VK_NULL_HANDLE);
    VkResult alone = vkResetCommandBuffer(cb, 0u);
        // VK_ERROR_VALIDATION_FAILED_EXT: the layer reports VUID-vkResetCommandBuffer-commandBuffer-00046
    CHECK(alone == VK_ERROR_VALIDATION_FAILED_EXT && Reported("VUID-vkResetCommandBuffer-commandBuffer-00046"));
    CHECK(g_reports.size() == 1u);
    WRONG("create_resettable_left", alone == VK_SUCCESS && g_reports.empty());
}

TRACE(byhand_step9_cases)
{
    if (Skip({"create_threads_only", "create_failure_skipped", "create_family_ignored"})) return;
    KIT();
    const uint32_t family = device.GraphicsQueue().FamilyIndex();
    {
        auto pools = CreateCommandPools(device, CommandPoolSet{3u, 2u}, family);
        WRONG("create_threads_only", pools && pools->size() == 3u);
    }
    {
        auto one = CreateCommandPools(device, CommandPoolSet{1u, 1u}, family);
        CHECK(one && one->size() == 1u);
        auto zero = CreateCommandPools(device, CommandPoolSet{0u, 0u}, family);
        CHECK(zero && zero->size() == 1u);
    }
    // a family this GPU does not have: 7, under the tests' messenger
    {
        g_reports.clear();
        auto none = CreateCommandPools(device, CommandPoolSet{3u, 2u}, 7u);
        CHECK(!none && none.GetError().Code() == ErrorCode::VulkanCallFailed);
        CHECK(Reported("VUID-vkCreateCommandPool-queueFamilyIndex-01937"));
        CHECK(g_reports.size() == 1u);                                       // the first pool only: none made after it
        if (!none) std::printf("  family 7: %s: %s\n", std::string(NameOf(none.GetError().Code())).c_str(), none.GetError().Detail().c_str());
        WRONG("create_failure_skipped", none && none->empty() && g_reports.size() == 6u);
        WRONG("create_family_ignored", none && none->size() == 6u && g_reports.empty());
    }
}

// Two threads at once, each from its own pool (the test "Two threads record at once ..."): the layer reports nothing.
TRACE(byhand_step9_threads)
{
    if (Skip({})) return;
    KIT();
    const CommandPoolSet set{2u, 2u};
    auto pools = CreateCommandPools(device, set, device.GraphicsQueue().FamilyIndex()).Value();
    Buffer b = Words(device, allocator, 400u);
    std::vector<VkCommandBuffer> recorded[2];
    auto work = [&](uint32_t thread) {
        CommandPool& pool = pools[set.IndexFor(thread, 0u)];
        for (uint32_t k = 0; k < 200u; ++k) recorded[thread].push_back(Fill(pool, b, thread * 200u + k, 1000u * (thread + 1u) + k));
    };
    std::thread first(work, 0u), second(work, 1u);
    first.join();
    second.join();
    std::vector<VkCommandBuffer> all = recorded[0];
    all.insert(all.end(), recorded[1].begin(), recorded[1].end());
    const bool ran = Run(device, all);
    CHECK(ran);
    CHECK(At(b, 0u) == 1000u && At(b, 199u) == 1199u && At(b, 200u) == 2000u && At(b, 399u) == 2199u);
    CHECK(g_reports.empty());
}

// =====================================================================================================================
// Step 10: a frame's pools, reset
TRACE(step10_reset)
{
    if (Skip({"reset_no_size_check", "reset_thread0_only", "reset_both_slots", "reset_nothing"})) return;   //~
    KIT();                                                                                                  //~
    const uint32_t family = device.GraphicsQueue().FamilyIndex();                                           //~
    Buffer b = Words(device, allocator, 4u);                                                                //~
    CommandPoolSet set{2u, 2u};                        // slot 0: pools 0 and 1; slot 1: pools 2 and 3
    std::vector<CommandPool> pools = CreateCommandPools(device, set, family).Value();
    VkCommandBuffer cb[2][2];                                                                               //~
    for (uint32_t frame = 0; frame < 2u; ++frame)                                                           //~
        for (uint32_t thread = 0; thread < 2u; ++thread)                                                    //~
            cb[frame][thread] = Fill(pools[set.IndexFor(thread, frame)], b, frame * 2u + thread, 10u + frame * 2u + thread);   //~
    const bool ran = Run(device, {cb[0][0], cb[0][1], cb[1][0], cb[1][1]});                                 //~
    CHECK(ran && At(b, 0u) == 10u && At(b, 1u) == 11u && At(b, 2u) == 12u && At(b, 3u) == 13u);
    // one buffer from each pool, a fill recorded into it; all four run, and the fence has signalled
    Result<void> other = ResetFramePools(pools, CommandPoolSet{1u, 2u}, 0u);
        // InvalidArgument, "4 pools for a set of 2: they were made for another set"; no pool reset
    CHECK(!other && other.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(!other && other.GetError().Detail() == "4 pools for a set of 2: they were made for another set");
    g_reports.clear();                                                                                      //~
    const VkResult stillThere = BeginAgain(cb[0][0]);                                                       //~
    CHECK(stillThere == VK_ERROR_VALIDATION_FAILED_EXT && Reported("VUID-vkBeginCommandBuffer-commandBuffer-00050"));
    WRONG("reset_no_size_check", other && stillThere == VK_SUCCESS);
    g_reports.clear();                                                                                      //~
    Result<void> r = ResetFramePools(pools, set, 2u);   // success: frame 2 is slot 0, so pools 0 and 1 are reset
        // their buffers are initial, and can be begun; pools 2 and 3 are untouched: their buffers still executable
    CHECK(r && set.IndexFor(0u, 2u) == 0u && set.IndexFor(1u, 2u) == 1u);
    const VkResult b00 = BeginAgain(cb[0][0]);                                                              //~
    const VkResult b01 = BeginAgain(cb[0][1]);                                                              //~
    CHECK(b00 == VK_SUCCESS && b01 == VK_SUCCESS && g_reports.empty());
    WRONG("reset_thread0_only", b00 == VK_SUCCESS && b01 == VK_ERROR_VALIDATION_FAILED_EXT &&
                                Reported("VUID-vkBeginCommandBuffer-commandBuffer-00050"));
    WRONG("reset_nothing", b00 == VK_ERROR_VALIDATION_FAILED_EXT && b01 == VK_ERROR_VALIDATION_FAILED_EXT);
    if (b00 == VK_SUCCESS) vkEndCommandBuffer(cb[0][0]);                                                    //~
    if (b01 == VK_SUCCESS) vkEndCommandBuffer(cb[0][1]);                                                    //~
    Clear(b, 4u);                                                                                           //~
    g_reports.clear();                                                                                      //~
    const bool again = Run(device, {cb[1][0], cb[1][1]});                                                   //~
    CHECK(again && At(b, 2u) == 12u && At(b, 3u) == 13u && g_reports.empty());
    WRONG("reset_both_slots", !again && At(b, 2u) == 0u && Reported("VUID-vkQueueSubmit2-commandBuffer-03874"));
}

// ResetFramePools called while a buffer of the slot is still pending (held by a timeline wait, as in Step 3), under the
// tests' messenger: the layer reports 00040 and stops the reset, and the result says so.
TRACE(byhand_step10_early)
{
    if (Skip({"reset_failure_skipped"})) return;
    KIT();
    const CommandPoolSet set{2u, 2u};
    std::vector<CommandPool> pools = CreateCommandPools(device, set, device.GraphicsQueue().FamilyIndex()).Value();
    Buffer b = Words(device, allocator, 4u);
    VkCommandBuffer held = Fill(pools[set.IndexFor(0u, 0u)], b, 0u, 5u);
    VkCommandBuffer next = Fill(pools[set.IndexFor(1u, 0u)], b, 1u, 6u);   // pool 1: recorded, never submitted
    auto timeline = TimelineSemaphore::Create(device, 0u).Value();
    SubmitBuilder submit;
    submit.AddWait(timeline.Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 1u).AddCommandBuffer(held);
    const bool submitted = static_cast<bool>(submit.Submit(device.GraphicsQueue()));
    CHECK(submitted);
    g_reports.clear();
    Result<void> other = ResetFramePools(pools, set, 3u);               // frame 3: slot 1, pools 2 and 3
    CHECK(other && g_reports.empty() && set.IndexFor(0u, 3u) == 2u && set.IndexFor(1u, 3u) == 3u);
    Result<void> early = ResetFramePools(pools, set, 0u);
    CHECK(!early && early.GetError().Code() == ErrorCode::VulkanCallFailed);
    CHECK(Reported("VUID-vkResetCommandPool-commandPool-00040"));
    CHECK(g_reports.size() == 1u);                                      // pool 0 only: pool 1 was not reached
    if (!early) std::printf("  early: %s: %s\n", std::string(NameOf(early.GetError().Code())).c_str(), early.GetError().Detail().c_str());
    const bool stopped = Reported("VUID-vkResetCommandPool-commandPool-00040");
    g_reports.clear();
    const VkResult pool1 = BeginAgain(next);
    CHECK(pool1 == VK_ERROR_VALIDATION_FAILED_EXT && Reported("VUID-vkBeginCommandBuffer-commandBuffer-00050"));   // pool 1 not reset
    WRONG("reset_failure_skipped", early && stopped && pool1 == VK_SUCCESS && g_reports.empty());   // pool 0 not reset, pool 1 reset
    if (pool1 == VK_SUCCESS) vkEndCommandBuffer(next);
    (void)timeline.Signal(1u);
    (void)device.WaitIdle();
    CHECK(At(b, 0u) == 5u);                                             // the reset was stopped: the fill still ran
}
