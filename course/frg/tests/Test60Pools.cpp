/**
 * @file    Test60Pools.cpp
 * @brief   Lesson 60. One command pool per thread, per frame: the plan's check, and the pools made, used from two
 *          threads at once, and reset a frame at a time on the GPU.
 */
#include "GpuKit.hpp"
#include "TestSupport.hpp"
#include <Commands/CommandPoolSet.hpp>
#include <Sync/Sync.hpp>

#include <cstring>
#include <string>
#include <thread>

using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::Sync;

TEST_SUITE("L60")
{

FRG_TEST("The pool count is threads times frames, not threads plus frames",
         "Four workers at two frames in flight need eight pools. Getting four "
         "means two threads share, and getting six means somebody added when "
         "they should have multiplied.",
         "Multiply. Every (thread, frame) pair needs its own pool.")
{
    const CommandPoolSet set{4u, 2u};
    CHECK(set.Count() == 8u);

    const CommandPoolSet single{1u, 3u};
    CHECK(single.Count() == 3u);
}

FRG_TEST("Distinct thread and frame pairs get distinct pools",
         "This is the whole contract. Any two recordings that could run at the "
         "same time must be given different pools, and the mapping is the only "
         "thing that guarantees it.",
         "A flat index into a two-dimensional space. Which layout you choose "
         "does not matter; that it is injective does.")
{
    const CommandPoolSet set{3u, 2u};
    bool seen[6] = {};
    for (uint32_t frame = 0u; frame < 2u; ++frame) {
        for (uint32_t thread = 0u; thread < 3u; ++thread) {
            const uint32_t pool = set.IndexFor(thread, frame);
            REQUIRE(pool < 6u);
            CHECK_FALSE(seen[pool]);
            seen[pool] = true;
        }
    }
}

FRG_TEST("The same pair always gets the same pool",
         "A mapping that wanders would hand a thread a different pool each "
         "frame, which defeats the point: the pool is reset once per frame and "
         "must be the same one the recording used.",
         "No state. The index is a function of its arguments.")
{
    const CommandPoolSet set{4u, 2u};
    CHECK(set.IndexFor(2u, 1u) == set.IndexFor(2u, 1u));
    CHECK(set.IndexFor(2u, 1u) != set.IndexFor(2u, 0u));
}

FRG_TEST("Frame numbers beyond the ring wrap",
         "The caller passes a monotonically increasing frame number, not a "
         "slot. Frame 100 and frame 102 share a slot when two are in flight, "
         "and must therefore share a pool.",
         "Modulo, exactly as FrameRing does. Deriving both from the same rule "
         "is what keeps them agreeing.")
{
    const CommandPoolSet set{2u, 2u};
    CHECK(set.IndexFor(0u, 100u) == set.IndexFor(0u, 102u));
    CHECK(set.IndexFor(0u, 100u) != set.IndexFor(0u, 101u));
}

FRG_TEST("Zero threads or zero frames is treated as one",
         "A count of 0 would mean no pools at all, and IndexFor's modulo would "
         "divide by zero.",
         "Clamp in the constructor, not in every method.")
{
    const CommandPoolSet set{0u, 0u};
    CHECK(set.Count() == 1u);
    CHECK(set.IndexFor(5u, 5u) == 0u);
}

FRG_TEST("Two threads sharing a pool is rejected",
         "Vulkan requires a pool's use to be externally synchronized. Two "
         "threads recording at once from one pool drew thousands of the "
         "validation layer's threading errors in Lesson 60, and the program "
         "did not crash.",
         "Same pool, different thread, is a conflict.")
{
    CHECK_FALSE(RecordingIsSafe(0u, 0u, 0u, 1u));
    CHECK(RecordingIsSafe(0u, 0u, 1u, 1u));
    CHECK(RecordingIsSafe(0u, 0u, 0u, 0u));
}

FRG_TEST("A plan with a cross-thread conflict is reported",
         "The plan is what a job system produces before any recording happens, "
         "so this is the cheapest place to catch it.",
         "Compare every pair. The message names the pool and says two threads.")
{
    const std::vector<PlannedRecording> plan = {
        {0u, 0u, 0u},
        {1u, 0u, 0u},   // different thread, same pool
    };
    const auto messages = ValidateRecordingPlan(plan);
    REQUIRE(messages.size() == 1u);
    CHECK_MESSAGE(messages[0].find("pool 0") != std::string::npos, messages[0]);
    CHECK_MESSAGE(messages[0].find("two threads") != std::string::npos, messages[0]);
}

FRG_TEST("A plan reusing a pool across frames is reported separately",
         "This one is subtler and the message should say so: the conflict is "
         "not two threads at once, it is that frame N may still be executing "
         "when frame N+1 records.",
         "Same pool, different frame, is also a conflict — and a different "
         "one, worth its own message.")
{
    const std::vector<PlannedRecording> plan = {
        {0u, 0u, 3u},
        {0u, 1u, 3u},   // same thread, same pool, different frame
    };
    const auto messages = ValidateRecordingPlan(plan);
    REQUIRE(messages.size() == 1u);
    CHECK_MESSAGE(messages[0].find("pool 3") != std::string::npos, messages[0]);
    CHECK_MESSAGE(messages[0].find("across frames") != std::string::npos, messages[0]);
}

FRG_TEST("Every conflicting pair is reported, and one thread in one frame is none",
         "A check that stops at the first conflict sends you back for each of the others. Two recordings on one thread "
         "in one frame slot follow one another, and may share a pool.",
         "Every pair i < j, not only neighbours; same thread and same slot adds nothing.")
{
    const std::vector<PlannedRecording> plan = {
        {0u, 0u, 1u},
        {0u, 0u, 1u},   // the same thread and slot: fine
        {2u, 0u, 1u},   // another thread: a conflict with each of the two above
        {0u, 1u, 4u},
        {1u, 1u, 5u},
    };
    CHECK(ValidateRecordingPlan(plan).size() == 2u);
}

FRG_TEST("A correct plan produces nothing",
         "Validation that fires on correct input teaches people to ignore it.",
         "Four threads, two frames, eight pools, every pair distinct.")
{
    const CommandPoolSet set{4u, 2u};
    std::vector<PlannedRecording> plan;
    for (uint32_t frame = 0u; frame < 2u; ++frame) {
        for (uint32_t thread = 0u; thread < 4u; ++thread) {
            plan.push_back({thread, frame, set.IndexFor(thread, frame)});
        }
    }
    CHECK(ValidateRecordingPlan(plan).empty());
}

// ------------------------------------------------------------------ the pools on the GPU

namespace {
// A buffer of `words` words, filled from the host with zeros.
Buffer ZeroedWords(FRG::Test::Kit& kit, uint32_t words)
{
    Buffer b = FRG::Test::MakeBuffer(kit, words * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostVisible);
    std::memset(b.MappedData(), 0, words * 4u);
    return b;
}
// Records a fill of word `word` of b with `value` into a buffer of `pool`, begun and ended. On a failure it says what
// failed in `error` and returns VK_NULL_HANDLE. No REQUIRE in it: it runs on other threads too, where a failing REQUIRE
// throws out of the thread and ends the whole test run (std::terminate); the main thread checks `error` after join().
VkCommandBuffer TryRecordFill(CommandPool& pool, const Buffer& b, uint32_t word, uint32_t value, std::string& error)
{
    auto cb = pool.AllocatePrimary();
    if (!cb) { error = "AllocatePrimary failed: " + cb.GetError().Detail(); return VK_NULL_HANDLE; }
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    if (vkBeginCommandBuffer(*cb, &begin) != VK_SUCCESS) { error = "vkBeginCommandBuffer failed"; return VK_NULL_HANDLE; }
    vkCmdFillBuffer(*cb, b.Handle(), word * 4u, 4u, value);
    if (vkEndCommandBuffer(*cb) != VK_SUCCESS) { error = "vkEndCommandBuffer failed"; return VK_NULL_HANDLE; }
    return *cb;
}
// The same, on the test's own thread, where a REQUIRE is safe.
VkCommandBuffer RecordFill(CommandPool& pool, const Buffer& b, uint32_t word, uint32_t value)
{
    std::string error;
    const VkCommandBuffer cb = TryRecordFill(pool, b, word, value, error);
    REQUIRE_MESSAGE(cb != VK_NULL_HANDLE, error);
    return cb;
}
void RunAll(FRG::Test::Kit& kit, const std::vector<VkCommandBuffer>& buffers)
{
    auto fence = Fence::Create(kit.gpu.device);
    REQUIRE(fence);
    SubmitBuilder submit;
    for (VkCommandBuffer cb : buffers) submit.AddCommandBuffer(cb);
    REQUIRE(submit.Submit(kit.gpu.device.GraphicsQueue(), fence->Handle()));
    REQUIRE(fence->Wait(5'000'000'000ull));
}
} // namespace

FRG_TEST("CreateCommandPools makes a pool for each thread and frame, and each hands out buffers",
         "Threads times frames pools, in IndexFor's order: a renderer looks its pool up with IndexFor and must find a "
         "real one there.",
         "Count() pools, each from CommandPoolBuilder for the queue family given. A pool that cannot allocate means it "
         "was never made (a null handle).")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const CommandPoolSet set{3u, 2u};
        auto pools = CreateCommandPools(kit->gpu.device, set, kit->gpu.device.GraphicsQueue().FamilyIndex());
        REQUIRE_MESSAGE(pools, "CreateCommandPools failed: " << (pools ? "" : pools.GetError().Detail()));
        REQUIRE(pools->size() == 6u);
        for (uint32_t i = 0; i < 6u; ++i)
        {
            CHECK((*pools)[i].Handle() != VK_NULL_HANDLE);
            for (uint32_t j = 0; j < i; ++j) CHECK((*pools)[i].Handle() != (*pools)[j].Handle());
            CHECK((*pools)[i].AllocatePrimary());
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("The pools are reset whole, never a buffer alone",
         "Each pool is reset once a frame, so none is made with RESET_COMMAND_BUFFER: without it, the validation layer "
         "reports a buffer reset on its own (VUID-vkResetCommandBuffer-commandBuffer-00046), which is how this test sees "
         "the flag.",
         "No validation error here means the pools were made resettable: SetResettable(false) on each. (TRANSIENT is not "
         "checked: Vulkan gives no way to read a pool's flags back, and nothing reports a pool made without it.)")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed: nothing reports the reset");
    auto kit = FRG::Test::MakeKit();
    auto pools = CreateCommandPools(kit->gpu.device, CommandPoolSet{1u, 1u}, kit->gpu.device.GraphicsQueue().FamilyIndex());
    REQUIRE(pools);
    REQUIRE_MESSAGE(pools->size() == 1u, pools->size() << " pools for a set of 1");
    auto cb = (*pools)[0].AllocatePrimary();
    REQUIRE(cb);
    auto quiet = std::make_shared<MemorySink>();
    Log::AddSink(quiet);                                // the layer's report is expected here: kept out of the output
    const FRG::Test::ValidationWatch watch;
    // A deliberately invalid call, in the shared test process: the layer reports it and, under the tests' messenger
    // (VK_TRUE, GpuDevice.hpp), stops it, so the driver never sees it. On the course's GPU (lavapipe, layer 1.4.357)
    // the run goes on unharmed, every mutation run of Lesson 60 included.
    // The flag cannot be read back from Vulkan, so the layer's report is the only way to see it.
    vkResetCommandBuffer(*cb, 0u);
    const uint64_t reported = watch.New();
    const std::string last = LastValidationErrorOnThisThread();
    Log::ClearSinks();
    CHECK_MESSAGE(reported == 1u, reported << " validation errors for a buffer reset alone; 1 expected");
    CHECK_MESSAGE(last.find("00046") != std::string::npos, "the error was not 00046: " << last);
}

FRG_TEST("Two threads record at once into their own pools, and their buffers run together",
         "The point of a pool for each thread: recording in parallel with nothing shared, then one submission of "
         "everything. The validation layer checks the threads' use of each pool while they record.",
         "A validation error here names the pool two threads used at once: IndexFor gave two threads one pool, or the "
         "pools were not made in IndexFor's order.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const CommandPoolSet set{2u, 2u};
        auto pools = CreateCommandPools(kit->gpu.device, set, kit->gpu.device.GraphicsQueue().FamilyIndex());
        REQUIRE(pools);
        REQUIRE_MESSAGE(pools->size() == set.Count(), pools->size() << " pools for a set of " << set.Count());
        Buffer b = ZeroedWords(*kit, 2u * 200u);
        std::vector<VkCommandBuffer> recorded[2];
        std::string failed[2];                           // each thread's first failure, checked after join()
        auto work = [&](uint32_t thread)
        {
            CommandPool& pool = (*pools)[set.IndexFor(thread, 0u)];
            for (uint32_t k = 0; k < 200u; ++k)
            {
                const VkCommandBuffer cb = TryRecordFill(pool, b, thread * 200u + k, 1000u * (thread + 1u) + k, failed[thread]);
                if (cb == VK_NULL_HANDLE) return;
                recorded[thread].push_back(cb);
            }
        };
        std::thread first(work, 0u), second(work, 1u);
        first.join();
        second.join();
        REQUIRE_MESSAGE(failed[0].empty(), "thread 0: " << failed[0]);
        REQUIRE_MESSAGE(failed[1].empty(), "thread 1: " << failed[1]);
        std::vector<VkCommandBuffer> all = recorded[0];
        all.insert(all.end(), recorded[1].begin(), recorded[1].end());
        RunAll(*kit, all);
        const auto words = FRG::Test::Words(b, 400u);
        CHECK(words[0] == 1000u);
        CHECK(words[199] == 1199u);
        CHECK(words[200] == 2000u);
        CHECK(words[399] == 2199u);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("ResetFramePools resets one frame's pools, and leaves the other frame's",
         "Once a frame's fence has signalled, its pools are reset whole, one call each, and every buffer from them can "
         "be begun again. The other frame may still be in flight: its buffers must keep what they recorded.",
         "The pools are made without RESET_COMMAND_BUFFER, so a begin on a buffer whose pool was not reset is "
         "VUID-vkBeginCommandBuffer-commandBuffer-00050. A frame 1 buffer that no longer runs means frame 1's pool was "
         "reset too. Frame 2 is slot 0 again.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed: nothing would report a begin without a reset");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const CommandPoolSet set{2u, 2u};
        auto pools = CreateCommandPools(kit->gpu.device, set, kit->gpu.device.GraphicsQueue().FamilyIndex());
        REQUIRE(pools);
        REQUIRE_MESSAGE(pools->size() == set.Count(), pools->size() << " pools for a set of " << set.Count());
        Buffer b = ZeroedWords(*kit, 4u);
        VkCommandBuffer cb[2][2];      // [frame][thread]
        for (uint32_t frame = 0; frame < 2u; ++frame)
            for (uint32_t thread = 0; thread < 2u; ++thread)
                cb[frame][thread] = RecordFill((*pools)[set.IndexFor(thread, frame)], b, frame * 2u + thread, 10u + frame * 2u + thread);
        RunAll(*kit, {cb[0][0], cb[0][1], cb[1][0], cb[1][1]});
        REQUIRE(ResetFramePools(*pools, set, 2u));          // frame 2: slot 0
        for (uint32_t thread = 0; thread < 2u; ++thread)
        {
            VkCommandBufferBeginInfo begin{};
            begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
            REQUIRE(vkBeginCommandBuffer(cb[0][thread], &begin) == VK_SUCCESS);
            vkCmdFillBuffer(cb[0][thread], b.Handle(), thread * 4u, 4u, 20u + thread);
            REQUIRE(vkEndCommandBuffer(cb[0][thread]) == VK_SUCCESS);
        }
        std::memset(b.MappedData(), 0, 16u);
        RunAll(*kit, {cb[0][0], cb[0][1], cb[1][0], cb[1][1]});
        const auto words = FRG::Test::Words(b, 4u);
        CHECK_MESSAGE(words[0] == 20u, "frame 0's first buffer, recorded again after the reset, wrote " << words[0]);
        CHECK(words[1] == 21u);
        CHECK_MESSAGE(words[2] == 12u, "frame 1's buffers, never reset, ran again: word 2 is " << words[2]);
        CHECK(words[3] == 13u);
        // Pools made for another set: these 4, given with a set of 1 thread and 2 frames (2 pools). Every index that set
        // names is inside the 4, so a ResetFramePools without the size check resets a pool, and fails here, rather than
        // reading past the end of the vector.
        const CommandPoolSet other{1u, 2u};
        const auto refused = ResetFramePools(*pools, other, 0u);
        REQUIRE_FALSE_MESSAGE(refused, "ResetFramePools accepted 4 pools for a set of 2");
        CHECK(refused.GetError().Code() == ErrorCode::InvalidArgument);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
