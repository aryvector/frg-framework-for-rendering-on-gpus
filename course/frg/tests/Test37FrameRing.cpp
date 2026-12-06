/**
 * @file    Test37FrameRing.cpp
 * @brief   Lesson 37. Which per-frame slot a frame uses, and what it waits on.
 */
#include "TestSupport.hpp"
#include <Presentation/FrameRing.hpp>

using namespace FRG::Presentation;

TEST_SUITE("L37")
{

FRG_TEST("Slots cycle with the frame number",
         "The whole point of a ring: frame N uses slot N modulo the slot count, "
         "so the CPU can record ahead while the GPU reads behind.",
         "One modulo. The interesting part is everything else in this file.")
{
    const FrameRing ring{2u};
    CHECK(ring.SlotFor(0u) == 0u);
    CHECK(ring.SlotFor(1u) == 1u);
    CHECK(ring.SlotFor(2u) == 0u);
    CHECK(ring.SlotFor(3u) == 1u);
}

FRG_TEST("Three slots cycle over three frames",
         "Triple buffering. The same rule, and a check that you did not hard "
         "code two anywhere.",
         "If this fails while the previous passes, a 2 is written down "
         "somewhere it should be slots_.")
{
    const FrameRing ring{3u};
    CHECK(ring.SlotFor(0u) == 0u);
    CHECK(ring.SlotFor(2u) == 2u);
    CHECK(ring.SlotFor(3u) == 0u);
    CHECK(ring.SlotFor(7u) == 1u);
}

FRG_TEST("The first frames in each slot wait for nothing",
         "At startup no slot has been used, so waiting on its fence would "
         "block for ever. Every renderer either special-cases this or creates "
         "its fences already signalled.",
         "The first slotCount frames are the ones with no predecessor.")
{
    const FrameRing ring{2u};
    CHECK(ring.IsFirstUseOfSlot(0u));
    CHECK(ring.IsFirstUseOfSlot(1u));
    CHECK_FALSE(ring.IsFirstUseOfSlot(2u));
    CHECK(FrameRing{3u}.IsFirstUseOfSlot(2u));          // the slot count, not a 2 written down
    CHECK_FALSE(FrameRing{1u}.IsFirstUseOfSlot(1u));
}

FRG_TEST("A frame waits for the one that shared its slot",
         "Frame N reuses slot N modulo count, which frame N minus count last "
         "used. That is the frame whose GPU work must have finished.",
         "Subtract the slot count, and report through hasPrevious when there "
         "is no such frame, and return 0 then.")
{
    const FrameRing ring{2u};
    bool has = false;
    CHECK(ring.FrameToWaitFor(4u, has) == 2u);
    CHECK(has);
    // Frame 1 has no earlier frame in its slot: hasPrevious says so, and the
    // number returned is only a filler. It is 0, a frame that exists, so a
    // caller who forgets hasPrevious waits for frame 0, not for 1 - 2 wrapped
    // round to a frame about 2^64 away.
    CHECK(ring.FrameToWaitFor(1u, has) == 0u);
    CHECK_FALSE(has);
}

FRG_TEST("A single slot means every frame waits for the one before it",
         "Slots of one is no pipelining at all: the CPU cannot start a frame "
         "until the GPU has finished the last. Correct, and slow, and it must "
         "still be correct.",
         "The general rule should produce this without a special case.")
{
    const FrameRing ring{1u};
    bool has = false;
    CHECK(ring.SlotFor(5u) == 0u);
    CHECK(ring.FrameToWaitFor(5u, has) == 4u);
    CHECK(has);
    has = false;
    CHECK(ring.FrameToWaitFor(1u, has) == 0u);          // frame 1 waits for frame 0: with one slot, it has a predecessor
    CHECK(has);
}

FRG_TEST("Slot arithmetic survives a long run",
         "A frame counter at sixty frames a second reaches 2^32 (about 4.3 "
         "billion) after about 828 days, where a 32-bit counter wraps to 0; the "
         "frame number here is 64-bit for that reason.",
         "Nothing to do if you used the parameter type as given. This check "
         "exists so that narrowing it later fails loudly.")
{
    const FrameRing ring{3u};
    const uint64_t huge = 5'000'000'002ull;   // above 2^32: a narrowed counter, or a cast before the modulo, fails
    CHECK(ring.SlotFor(huge) == static_cast<uint32_t>(huge % 3ull));
    bool has = false;
    CHECK(ring.FrameToWaitFor(huge, has) == huge - 3ull);
}

FRG_TEST("Wait statistics keep the mean, the worst and the count",
         "How long the CPU waited on each slot's fence answers the two-or-three question: with two slots, a mean near "
         "zero says the CPU is the slower side, so a third slot would buy a frame of latency for nothing. Both numbers are needed: a "
         "mean alone hides the single stall somebody reported as a hitch.",
         "Accumulate total and count for the mean, and track the largest separately. With no samples the mean is "
         "zero, not a division by it.")
{
    FrameRing ring{2u};
    CHECK(ring.MeanWaitNs() == 0u);        // must not divide by zero
    CHECK(ring.WorstWaitNs() == 0u);
    CHECK(ring.WaitSamples() == 0u);

    ring.RecordWait(1000u);
    ring.RecordWait(3000u);
    ring.RecordWait(200000u);              // one long stall among short waits

    CHECK(ring.WaitSamples() == 3u);
    CHECK(ring.MeanWaitNs() == 68000u);
    CHECK(ring.WorstWaitNs() == 200000u);
}

} // TEST_SUITE
