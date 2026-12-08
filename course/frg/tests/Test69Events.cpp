/**
 * @file    Test69Events.cpp
 * @brief   Lesson 69. Events, and the barriers they split.
 */
#include "GpuKit.hpp"
#include "GpuSupport.hpp"
#include "TestSupport.hpp"
#include <Sync/Events.hpp>
#include <Resources/Image.hpp>
#include <Sync/Sync.hpp>

#include <cstdio>
#include <cstdlib>

using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Sync;
using namespace FRG::FrameGraph;

TEST_SUITE("L69")
{

namespace
{
bool Mentions(const std::vector<std::string>& messages, const std::string& words)
{
    for (const std::string& m : messages)
        if (m.find(words) != std::string::npos) return true;
    return false;
}

/// Records, submits with a fence, and waits at most five seconds, where FRG::Test::Run would wait for ever. A wait for an
/// event that nothing set never ends (Lesson 69, Step 4 measured the fence still unsignalled after 2 seconds), and
/// then the GPU is still running commands that use everything the test made: nothing may be destroyed, so the test
/// says what happened and the run ends here, a failure, not a hang.
void RunBounded(FRG::Test::Kit& kit, const std::function<void(VkCommandBuffer)>& record)
{
    auto allocated = kit.pool->AllocatePrimary();
    REQUIRE_MESSAGE(allocated, "no command buffer: " << (allocated ? "" : allocated.GetError().Detail()));
    const VkCommandBuffer cb = *allocated;
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    REQUIRE(vkBeginCommandBuffer(cb, &begin) == VK_SUCCESS);
    record(cb);
    REQUIRE(vkEndCommandBuffer(cb) == VK_SUCCESS);
    auto fence = Fence::Create(kit.gpu.device);
    REQUIRE_MESSAGE(fence, "no fence: " << (fence ? "" : fence.GetError().Detail()));
    VkCommandBufferSubmitInfo one{};
    one.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
    one.commandBuffer = cb;
    VkSubmitInfo2 submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
    submit.commandBufferInfoCount = 1u;
    submit.pCommandBufferInfos = &one;
    const auto sent = kit.gpu.device.GraphicsQueue().Submit(submit, fence->Handle());
    REQUIRE_MESSAGE((sent || sent.GetError().Code() == ErrorCode::ValidationFailed),
                    "the submit failed: " << (sent ? "" : sent.GetError().Detail()));
    const auto waited = fence->Wait(5'000'000'000ull);
    if (!waited && waited.GetError().Code() == ErrorCode::Timeout)
    {
        std::printf("  FAILED   %s\n"
                    "           the commands were still running after 5 seconds. A wait for an event that nothing\n"
                    "           set waits for ever (Lesson 69, Step 4): does RecordSetEvent record vkCmdSetEvent2,\n"
                    "           with this event and this dependency info? The GPU is still running the commands,\n"
                    "           so nothing they use may be destroyed: the run stops here, and the tests after\n"
                    "           this one did not run.\n",
                    FRG::Test::CurrentTitle().c_str());
        std::fflush(stdout);
        std::_Exit(1);
    }
    REQUIRE_MESSAGE(waited, "the wait failed: " << (waited ? "" : waited.GetError().Detail()));
    vkFreeCommandBuffers(kit.gpu.device.Handle(), kit.pool->Handle(), 1u, &cb);
}

/// Four passes: a writes 0; b writes 1, sharing nothing with a; c reads 0; d reads 1 and 0.
std::vector<PassDescription> Four()
{
    return {
        {"a", {{0u, Access::Write}}},
        {"b", {{1u, Access::Write}}},
        {"c", {{0u, Access::Read}, {2u, Access::Write}}},
        {"d", {{1u, Access::Read}, {0u, Access::Read}, {3u, Access::Write}}},
    };
}
} // namespace

FRG_TEST("An image barrier carries a Lesson 66 barrier whole",
         "The event's two halves must be the barrier the table derived; a field lost here is a hazard the table cannot "
         "see.",
         "The six fields; IGNORED queue families; the whole image, every level and layer.")
{
    const auto b = BarrierFor(Usage::TransferDest, Usage::TransferSource);
    REQUIRE(b.has_value());
    const VkImage image = reinterpret_cast<VkImage>(uintptr_t(0x1234));
    const VkImageMemoryBarrier2 m = ImageBarrierFor(*b, image, VK_IMAGE_ASPECT_COLOR_BIT);
    CHECK(m.sType == VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2);
    CHECK(m.srcStageMask == b->srcStage);
    CHECK(m.srcAccessMask == b->srcAccess);
    CHECK(m.dstStageMask == b->dstStage);
    CHECK(m.dstAccessMask == b->dstAccess);
    CHECK(m.oldLayout == b->oldLayout);
    CHECK(m.newLayout == b->newLayout);
    CHECK(m.srcQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED);
    CHECK(m.dstQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED);
    CHECK(m.image == image);
    CHECK(m.subresourceRange.aspectMask == VK_IMAGE_ASPECT_COLOR_BIT);
    CHECK(m.subresourceRange.levelCount == VK_REMAINING_MIP_LEVELS);
    CHECK(m.subresourceRange.layerCount == VK_REMAINING_ARRAY_LAYERS);
}

FRG_TEST("A dependency info points at its barriers",
         "The set and the wait take the same info: one function makes both, so they cannot differ by accident.",
         "Its sType, the count and the pointer of the span; no memory or buffer barriers.")
{
    VkImageMemoryBarrier2 two[2]{};
    const VkDependencyInfo d = MakeDependencyInfo(two);
    CHECK(d.sType == VK_STRUCTURE_TYPE_DEPENDENCY_INFO);
    CHECK(d.imageMemoryBarrierCount == 2u);
    CHECK(d.pImageMemoryBarriers == two);
    CHECK(d.memoryBarrierCount == 0u);
    CHECK(d.bufferMemoryBarrierCount == 0u);
}

FRG_TEST("A wait for an event nothing set is reported",
         "Lesson 69 measured it: the GPU waited, and the fence timed out after 2 seconds. A check before recording "
         "turns a hang into a message.",
         "Keep, for each event, whether it is set; a Wait on one that is not set is the first message.")
{
    const auto m = CheckEventSteps({{EventCommand::Wait, 0u, 0u}}, false);
    CHECK(Mentions(m, "waits for event 0, which nothing set before it: the GPU waits for ever"));
    CHECK(Mentions(CheckEventSteps({{EventCommand::Set, 0u, 0u}, {EventCommand::Reset, 0u, 0u}, {EventCommand::Wait, 0u, 0u}}, false),
                   "waits for event 0, which nothing set before it"));
}

FRG_TEST("A wait must use its set's dependency info",
         "The specification asks for them exactly equal. Lesson 69 measured a wait whose destination stage differed: "
         "layer 1.4.357 reported the hazard and the mismatch, but only after recording; the check names it before.",
         "Remember the info a Set used; a Wait with another is the second message.")
{
    const auto m = CheckEventSteps({{EventCommand::Set, 0u, 7u}, {EventCommand::Wait, 0u, 8u}}, false);
    CHECK(Mentions(m, "waits for event 0 with another dependency info than its set's"));
    CHECK(CheckEventSteps({{EventCommand::Set, 0u, 7u}, {EventCommand::Wait, 0u, 7u}}, false).empty());
}

FRG_TEST("An event set twice before a reset is reported",
         "A set of an event already set has no effect (the specification): the event keeps the first set's info, and a "
         "wait is held to that one. Lesson 69 measured two sets with no reset between: layer 1.4.357 reports them as a race.",
         "A Set on an event already set is the third message, and changes nothing: the info stays the first Set's.")
{
    const auto m = CheckEventSteps({{EventCommand::Set, 2u, 0u}, {EventCommand::Set, 2u, 0u}}, false);
    CHECK(Mentions(m, "sets event 2 again before a reset"));
    const auto second = CheckEventSteps({{EventCommand::Set, 0u, 7u}, {EventCommand::Set, 0u, 8u}, {EventCommand::Wait, 0u, 8u}}, false);
    CHECK_MESSAGE(Mentions(second, "waits for event 0 with another dependency info than its set's"),
                  "set with info 7, set again with 8, waited for with 8: the second set has no effect, so the event's info is still 7");
    const auto first = CheckEventSteps({{EventCommand::Set, 0u, 7u}, {EventCommand::Set, 0u, 8u}, {EventCommand::Wait, 0u, 7u}}, false);
    CHECK(Mentions(first, "sets event 0 again before a reset"));
    CHECK_FALSE_MESSAGE(Mentions(first, "another dependency info"),
                        "set with info 7, set again with 8, waited for with 7: 7 is the info of the set that set the event");
    CHECK(CheckEventSteps({{EventCommand::Set, 2u, 0u}, {EventCommand::Wait, 2u, 0u}, {EventCommand::Reset, 2u, 0u},
                           {EventCommand::Set, 2u, 0u}, {EventCommand::Wait, 2u, 0u}, {EventCommand::Reset, 2u, 0u}}, false).empty());
}

FRG_TEST("An event left set is reported when the recording is submitted again",
         "An event is one flag. Left set, the next run's wait can find it set by the run before, ahead of this run's "
         "set, and wait for nothing. Lesson 69 submitted one twice: the layer said nothing. Submitted once, it is harmless.",
         "With resubmitted, each event still set at the end.")
{
    const std::vector<EventStep> steps{{EventCommand::Set, 1u, 0u}, {EventCommand::Wait, 1u, 0u}};
    CHECK(CheckEventSteps(steps, false).empty());
    CHECK(Mentions(CheckEventSteps(steps, true), "event 1 is still set at the end"));
    std::vector<EventStep> reset = steps;
    reset.push_back({EventCommand::Reset, 1u, 0u});
    CHECK(CheckEventSteps(reset, true).empty());
}

FRG_TEST("Events are checked one by one",
         "A set of one event does not let another's wait go: each is its own flag.",
         "One state for each event number.")
{
    const auto m = CheckEventSteps({{EventCommand::Set, 0u, 0u}, {EventCommand::Wait, 1u, 0u}}, false);
    CHECK(Mentions(m, "waits for event 1, which nothing set before it"));
    CHECK_FALSE(Mentions(m, "event 0"));
}

FRG_TEST("A barrier with work between its two passes can be split",
         "Pass b shares nothing with a or c: with the barrier split, b runs while a's write is made ready for c.",
         "Split when at least one pass runs between writer and reader in the order. Compare positions with >, not by "
         "subtracting: an order that is not valid puts the reader first, and an unsigned difference wraps round.")
{
    const auto plan = PlanSplits(Four(), {0u, 1u, 2u, 3u});
    bool found = false;
    for (const SplitPoint& p : plan)
        if (p.writer == 0u && p.reader == 2u && p.resource == 0u) { found = true; CHECK(p.split); }
    CHECK(found);

    bool backwards = false;                                      // c before a: not a valid order (Lesson 65)
    for (const SplitPoint& p : PlanSplits(Four(), {2u, 1u, 0u, 3u}))
        if (p.writer == 0u && p.reader == 2u) { backwards = true; CHECK_FALSE_MESSAGE(p.split, "c runs before a: no split"); }
    CHECK(backwards);
}

FRG_TEST("Work between that touches the resource keeps the barrier whole",
         "Work between a set and its wait must not touch what the event guards: Lesson 69 measured a write there, and "
         "the read after the wait saw it. A pass between that only reads is kept out as well: a split barrier changes the "
         "image's layout at its set (the specification), before that pass runs. Here b reads what a wrote, before c "
         "writes it again.",
         "No split when a pass between the two, in the order, uses the resource at all.")
{
    const std::vector<PassDescription> passes{
        {"a", {{0u, Access::Write}}},
        {"b", {{0u, Access::Read}, {1u, Access::Write}}},
        {"c", {{0u, Access::Write}}},
    };
    const auto plan = PlanSplits(passes, {0u, 1u, 2u});
    bool found = false;
    for (const SplitPoint& p : plan)
        if (p.writer == 0u && p.reader == 2u && p.resource == 0u)
        {
            found = true;
            CHECK_FALSE_MESSAGE(p.split, "b, between a and c, reads resource 0");
        }
    CHECK(found);

    const std::vector<PassDescription> apart{
        {"a", {{0u, Access::Write}}},
        {"b", {{1u, Access::Write}}},
        {"c", {{0u, Access::Write}}},
    };
    for (const SplitPoint& p : PlanSplits(apart, {0u, 1u, 2u}))
        if (p.writer == 0u && p.reader == 2u)
            CHECK_MESSAGE(p.split, "b, between, touches only resource 1: split");
}

FRG_TEST("Two passes next to each other get one barrier",
         "Nothing runs between them, so there is nothing for the split to let through.",
         "Adjacent in the order: split false.")
{
    const auto plan = PlanSplits(Four(), {0u, 2u, 1u, 3u});
    bool found = false;
    for (const SplitPoint& p : plan)
        if (p.writer == 0u && p.reader == 2u) { found = true; CHECK_FALSE(p.split); }
    CHECK(found);
}

FRG_TEST("Every edge is planned, on every resource it shares",
         "d waits for b on resource 1 and for a on resource 0: each its own barrier, on its own image.",
         "Each pass's DependenciesOf, each shared resource where one of the two writes; in order of reader, writer, "
         "resource. Positions in the order, not pass numbers.")
{
    const auto plan = PlanSplits(Four(), {1u, 0u, 2u, 3u});
    REQUIRE(plan.size() == 3u);
    CHECK(plan[0].writer == 0u);
    CHECK(plan[0].reader == 2u);
    CHECK_FALSE_MESSAGE(plan[0].split, "a is at position 1, c at 2: adjacent");
    CHECK_MESSAGE(plan[1].writer == 1u, "d's writers by position: b at 0 first, then a at 1");
    CHECK(plan[1].reader == 3u);
    CHECK(plan[1].resource == 1u);
    CHECK(plan[1].split);
    CHECK(plan[2].writer == 0u);
    CHECK(plan[2].resource == 0u);
    CHECK_FALSE_MESSAGE(plan[2].split, "a at 1, d at 3: c runs between, and reads resource 0");

    const std::vector<PassDescription> more{
        {"r", {{5u, Access::Read}}},                             // reads 5
        {"w", {{5u, Access::Write}, {4u, Access::Write}}},       // writes 5 after r read it: write after read
        {"x", {{6u, Access::Write}}},                            // between, on its own
        {"u", {{5u, Access::Read}, {4u, Access::Read}}},         // reads what w wrote, 5 named before 4
    };
    const auto edges = PlanSplits(more, {0u, 1u, 2u, 3u});
    REQUIRE(edges.size() == 3u);
    CHECK_MESSAGE(edges[0].writer == 0u, "a write-after-read edge: its first pass, r, only reads");
    CHECK(edges[0].reader == 1u);
    CHECK(edges[0].resource == 5u);
    CHECK(edges[1].writer == 1u);
    CHECK(edges[1].reader == 3u);
    CHECK_MESSAGE(edges[1].resource == 4u, "one edge, two resources: in resource order, 4 before 5");
    CHECK(edges[2].resource == 5u);
    CHECK_MESSAGE(edges[1].split, "x, between w and u, touches neither");
}

FRG_TEST("Two reads of one resource need no event",
         "c and d both read resource 0: no edge between them, so nothing to split.",
         "Only DependenciesOf's edges, and only resources where one of the two writes.")
{
    for (const SplitPoint& p : PlanSplits(Four(), {0u, 1u, 2u, 3u}))
        CHECK_FALSE((p.writer == 2u && p.reader == 3u));

    auto five = Four();
    five.push_back({"e", {{0u, Access::Read}, {2u, Access::Read}}});   // reads 0 as c does, and what c wrote
    uint32_t fromC = 0u;
    for (const SplitPoint& p : PlanSplits(five, {0u, 1u, 2u, 3u, 4u}))
        if (p.writer == 2u && p.reader == 4u)
        {
            ++fromC;
            CHECK_MESSAGE(p.resource == 2u, "c and e share resource 0 too, and both only read it: no barrier on it");
        }
    CHECK(fromC == 1u);
}

FRG_TEST("An event can be made",
         "Device-only: the commands set, wait for and reset it, and the host never does (Lesson 69, the host's set).",
         "vkCreateEvent with VK_EVENT_CREATE_DEVICE_ONLY_BIT.")
{
    FRG_REQUIRE_GPU();
    auto kit = FRG::Test::MakeKit();
    auto event = Event::Create(kit->gpu.device);
    REQUIRE_MESSAGE(event, "no event: " << (event ? "" : event.GetError().Detail()));
    CHECK(event->Handle() != VK_NULL_HANDLE);
}

FRG_TEST("A split barrier orders a copy after the write it waits for, with other work between",
         "Lesson 69's measurement, with copies: A written, the event set, B written, the event waited for, A read. The "
         "synchronization checks report nothing, and what is read is what was written.",
         "One dependency info of one ImageBarrierFor, Lesson 66's BarrierFor(TransferDest, TransferSource), for both "
         "the set and the wait; then a reset. A wait for an event that nothing set: validation layer 1.4.357 reports it "
         "(VUID-vkCmdWaitEvents2-pEvents-03841) and the tests' messenger stops the submit; where the submit goes through, "
         "commands still running after five seconds end the run with a message.")
{
    FRG_REQUIRE_GPU();
    auto kit = FRG::Test::MakeKit({}, false, true);
    auto event = Event::Create(kit->gpu.device);
    REQUIRE(event);
    std::vector<Image> images;
    for (int k = 0; k < 2; ++k)
    {
        auto i = ImageBuilder().SetExtent(16u, 1u).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                     .AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(kit->gpu.device, *kit->allocator);
        REQUIRE_MESSAGE(i, "no image: " << (i ? "" : i.GetError().Detail()));
        images.push_back(std::move(i).Value());
    }
    Buffer source = FRG::Test::MakeBuffer(*kit, 64u, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
    Buffer out = FRG::Test::MakeBuffer(*kit, 64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostVisible);
    for (uint32_t x = 0; x < 16u; ++x)
        static_cast<uint32_t*>(source.MappedData())[x] = 0xFF000000u | (16u * x);
    const auto split = BarrierFor(Usage::TransferDest, Usage::TransferSource);
    REQUIRE(split.has_value());
    const VkImageMemoryBarrier2 onA[1]{ImageBarrierFor(*split, images[0].Handle(), VK_IMAGE_ASPECT_COLOR_BIT)};
    const VkDependencyInfo info = MakeDependencyInfo(onA);
    const FRG::Test::ValidationWatch watch;
    RunBounded(*kit, [&](VkCommandBuffer cb) {
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        copy.imageExtent = {16u, 1u, 1u};
        for (const Image& image : images)
        {
            const VkImageMemoryBarrier2 into[1]{ImageBarrierFor(
                Barrier{VK_PIPELINE_STAGE_2_NONE, 0u, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL}, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT)};
            const VkDependencyInfo d = MakeDependencyInfo(into);
            vkCmdPipelineBarrier2(cb, &d);
        }
        vkCmdCopyBufferToImage(cb, source.Handle(), images[0].Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &copy);   // A written
        RecordSetEvent(cb, *event, info);
        vkCmdCopyBufferToImage(cb, source.Handle(), images[1].Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &copy);   // B, between
        RecordWaitEvent(cb, *event, info);
        vkCmdCopyImageToBuffer(cb, images[0].Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.Handle(), 1u, &copy);      // A read
        RecordResetEvent(cb, *event, VK_PIPELINE_STAGE_2_COPY_BIT);
        RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);   // read on the host
    });
    CHECK_MESSAGE(watch.New() == 0u, "the validation layer reported " << watch.New() << " errors");
    const auto words = FRG::Test::Words(out, 16u);
    CHECK_MESSAGE(words[5] == (0xFF000000u | 80u), "A's pixel 5 holds 80: 0x" << std::hex << words[5]);
}

} // TEST_SUITE
