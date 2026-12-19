// Lesson 106's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 106 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/GpuDriven/SceneUpdate.cpp), which is linked first, so the answer's
// definitions are what runs. No GPU: the four functions are the CPU's. The tables' rows are the tests' own inputs
// (frg/tests/Test106SceneUpdate.cpp).
#include <GpuDriven/SceneUpdate.hpp>
#include "trace_support.hpp"

#include <cstdint>
#include <string>
#include <vector>

using namespace FRG::GpuDriven;

namespace
{
using Lines = std::vector<std::string>;

// An object's bits as the page writes them, the highest slot first: "10" is stale in slot 1 only.
std::string Bits(const DirtyTracker& t, uint32_t object, uint32_t slots)
{
    std::string s;
    for (uint32_t k = slots; k-- > 0u;) s += t.IsStale(object, k) ? '1' : '0';
    return s;
}

bool Same(const std::vector<CopyRange>& r, const std::vector<CopyRange>& want)
{
    if (r.size() != want.size()) return false;
    for (size_t i = 0; i < r.size(); ++i)
        if (r[i].offset != want[i].offset || r[i].size != want[i].size) return false;
    return true;
}

bool NoneStale(const DirtyTracker& t, uint32_t objects)   // a two-slot tracker's objects, each 00
{
    for (uint32_t o = 0; o < objects; ++o)
        if (Bits(t, o, 2u) != "00") return false;
    return true;
}
} // namespace

// Step 1's table: object 2 of Step 2's scene (moves when (2 + f) mod 3 is 0: frames 1 and 4), its bits before and after
// each frame's upload, with Step 2's maxGap 1 and objects of 16 bytes.
TRACE(byhand_step1)
{
    DirtyTracker t(16u, 2u);
    for (uint32_t o = 0; o < 16u; ++o) t.MarkDirty(o);
    const char* before[6] = {"11", "11", "01", "00", "11", "10"};
    const char* after[6] = {"10", "01", "00", "00", "10", "00"};
    CHECK(((2 + 1) % 3 == 0 && (2 + 4) % 3 == 0 && (2 + 0) % 3 != 0 && (2 + 2) % 3 != 0 && (2 + 3) % 3 != 0 && (2 + 5) % 3 != 0));
    for (uint32_t f = 0; f < 6u; ++f)
    {
        for (uint32_t i = 0; i < 16u; ++i)
            if (f > 0u && (i + f) % 3u == 0u) t.MarkDirty(i);
        CHECK((Bits(t, 2u, 2u) == before[f]));
        (void)t.TakeUploads(f % 2u, 16u, 1u);
        CHECK((Bits(t, 2u, 2u) == after[f]));
    }
}

// Step 7's trace.
TRACE(step7)
{
    DirtyTracker t(8u, 2u);              // 8 objects, 2 slots: every object's bits 00, stale nowhere
    CHECK((NoneStale(t, 8u)));
    bool marked = t.MarkDirty(3u);       // marked true; object 3's bits 11: stale in slots 0 and 1
    CHECK((marked && Bits(t, 3u, 2u) == "11"));
    bool a = t.IsStale(3u, 1u);          // a true: slot 1's copy is missing object 3
    CHECK((a));
    bool b = t.IsStale(2u, 0u);          // b false: object 2 never changed
    CHECK((!b && Bits(t, 2u, 2u) == "00" && Bits(t, 4u, 2u) == "00"));
    bool c = t.IsStale(3u, 2u);          // c false: there is no slot 2
    CHECK((!c));
    bool refused = t.MarkDirty(8u);      // refused false: there is no object 8, and nothing changed
    CHECK((!refused && t.TakeUploads(0u, 64u, 0u).size() == 1u));
}

// Step 7's table: the tests' trackers.
TRACE(byhand_step7_table)
{
    DirtyTracker none(4u, 0u);           // 0 slots, taken as 1
    none.MarkDirty(2u);
    CHECK((none.IsStale(2u, 0u) && !none.IsStale(2u, 1u) && none.TakeUploads(0u, 64u, 0u).size() == 1u));
    DirtyTracker many(4u, 40u);          // 40 slots, taken as 32
    many.MarkDirty(1u);
    CHECK((many.IsStale(1u, 0u) && many.IsStale(1u, 31u) && !many.IsStale(1u, 32u)));
    CHECK((many.TakeUploads(32u, 64u, 0u).empty()));
    DirtyTracker t(8u, 2u);
    CHECK((!t.IsStale(8u, 0u)));         // no object 8
    t.MarkDirty(4u);
    CHECK((!t.IsStale(4u, 2u) && !t.IsStale(4u, 32u) && !t.IsStale(4u, 40u)));
    CHECK((!t.IsStale(8u, 0u)));
    DirtyTracker again(10u, 2u);         // a mark after slot 0 uploaded: stale in both again
    again.MarkDirty(5u);
    (void)again.TakeUploads(0u, 64u, 0u);
    CHECK((Bits(again, 5u, 2u) == "10"));
    again.MarkDirty(5u);
    CHECK((Bits(again, 5u, 2u) == "11"));
    WRONG("mark_skipped_while_stale", (Bits(again, 5u, 2u) == "10"));
}

// Step 7's By hand.
TRACE(byhand_step7)
{
    // 3 slots: one shifted left by 3 is 8, less 1 is 7, binary 111 (arithmetic)
    CHECK(((1u << 3) - 1u == 7u));
    DirtyTracker three(4u, 3u);
    three.MarkDirty(0u);
    CHECK((Bits(three, 0u, 3u) == "111"));
    // 32 slots, the mask made by shifting: in this build the shift by 32 came out as a shift by 0, the mask 0
    DirtyTracker all(4u, 32u);
    all.MarkDirty(1u);
    CHECK((all.IsStale(1u, 0u) && all.IsStale(1u, 31u)));
    WRONG("no_32_case", (!all.IsStale(1u, 0u) && !all.IsStale(1u, 31u)));
    // the slot not checked in IsStale: slot 32 of two reads slot 0's bit in this build
    DirtyTracker t(10u, 2u);
    t.MarkDirty(4u);
    CHECK((!t.IsStale(4u, 32u)));
    WRONG("stale_slot_unchecked", (t.IsStale(4u, 32u)));
    // the bits flipped (^=): two marks undo each other
    DirtyTracker twice(10u, 2u);
    twice.MarkDirty(2u);
    twice.MarkDirty(2u);
    CHECK((Bits(twice, 2u, 2u) == "11"));
    WRONG("mark_flips", (Bits(twice, 2u, 2u) == "00"));
}

// Step 8's trace.
TRACE(step8)
{
    DirtyTracker t(100u, 2u);                                // 100 objects, 2 slots
    t.MarkDirty(10u);                                        // object 10's bits 11
    t.MarkDirty(12u);                                        // object 12's bits 11; object 11 is clean
    CHECK((Bits(t, 10u, 2u) == "11" && Bits(t, 12u, 2u) == "11" && Bits(t, 11u, 2u) == "00"));
    std::vector<CopyRange> r = t.TakeUploads(0u, 64u, 1u);   // r: {640, 192}, objects 10 to 12, the clean 11 copied too
    CHECK((Same(r, {{640u, 192u}})));
    WRONG("grow_by_one", (Same(r, {{640u, 128u}})));
    bool a = t.IsStale(12u, 0u);                             // a false: slot 0's copy has it now; bits 10
    CHECK((!a && Bits(t, 12u, 2u) == "10" && Bits(t, 10u, 2u) == "10"));
    bool b = t.IsStale(12u, 1u);                             // b true: slot 1's copy still lacks it
    CHECK((b));
    WRONG("clears_every", (!b));
    std::vector<CopyRange> again = t.TakeUploads(0u, 64u, 1u);   // again: empty
    CHECK((again.empty()));
}

// Step 8's table: the tests' inputs.
TRACE(byhand_step8_table)
{
    DirtyTracker n(100u, 2u);
    CHECK((n.TakeUploads(0u, 64u, 0u).empty()));
    DirtyTracker one(100u, 2u);
    one.MarkDirty(7u);
    CHECK((Same(one.TakeUploads(0u, 64u, 0u), {{448u, 64u}})));
    DirtyTracker nb(100u, 2u);
    nb.MarkDirty(3u); nb.MarkDirty(5u); nb.MarkDirty(4u);
    CHECK((Same(nb.TakeUploads(0u, 64u, 0u), {{192u, 192u}})));
    DirtyTracker g0(100u, 1u);
    g0.MarkDirty(10u); g0.MarkDirty(12u);
    CHECK((Same(g0.TakeUploads(0u, 64u, 0u), {{640u, 64u}, {768u, 64u}})));
    DirtyTracker far(100u, 1u);
    far.MarkDirty(10u); far.MarkDirty(20u);
    CHECK((Same(far.TakeUploads(0u, 64u, 1u), {{640u, 64u}, {1280u, 64u}})));
    DirtyTracker zero(4u, 1u);
    zero.MarkDirty(0u); zero.MarkDirty(2u);
    CHECK((Same(zero.TakeUploads(0u, 64u, 1u), {{0u, 192u}})));
    DirtyTracker ord(100u, 1u);
    for (uint32_t o : {50u, 2u, 70u, 3u, 90u}) ord.MarkDirty(o);
    CHECK((Same(ord.TakeUploads(0u, 64u, 0u), {{128u, 128u}, {3200u, 64u}, {4480u, 64u}, {5760u, 64u}})));
    DirtyTracker slot(10u, 2u);
    slot.MarkDirty(4u);
    CHECK((slot.TakeUploads(2u, 64u, 0u).empty() && slot.TakeUploads(32u, 64u, 0u).empty() && slot.TakeUploads(40u, 64u, 0u).empty()));
    CHECK((Bits(slot, 4u, 2u) == "11"));
    DirtyTracker twice(10u, 1u);
    twice.MarkDirty(2u); twice.MarkDirty(2u);
    CHECK((Same(twice.TakeUploads(0u, 64u, 0u), {{128u, 64u}})));
    DirtyTracker both(100u, 2u);                       // slot 0 takes, slot 1 still has it, then both empty
    both.MarkDirty(42u);
    CHECK((both.TakeUploads(0u, 64u, 0u).size() == 1u && both.TakeUploads(1u, 64u, 0u).size() == 1u));
    CHECK((both.TakeUploads(0u, 64u, 0u).empty() && both.TakeUploads(1u, 64u, 0u).empty()));
}

// Step 8's By hand.
TRACE(byhand_step8)
{
    // the first stale object, the gap asked anyway: 0 - (-1) - 1 = 0 clean objects (arithmetic)
    CHECK((int64_t(0) - int64_t(-1) - 1 == 0));
    // the slot not checked: slot 32 of two answers with slot 0's ranges and clears slot 0's bit, in this build
    DirtyTracker t(10u, 2u);
    t.MarkDirty(4u);
    std::vector<CopyRange> r = t.TakeUploads(32u, 64u, 0u);
    CHECK((r.empty() && Bits(t, 4u, 2u) == "11"));
    WRONG("take_slot_unchecked", (Same(r, {{256u, 64u}}) && Bits(t, 4u, 2u) == "10"));
}

// Step 9's trace.
TRACE(step9)
{
    std::vector<CopyRange> ranges = {{0u, 0u}, {900u, 200u}, {950u, 100u}};   // each {offset, size}
    VkDeviceSize bytes = UploadBytes(ranges);                                 // bytes: 300
    CHECK((bytes == 300u));
    std::vector<std::string> problems = ValidateRanges(ranges, 1024u);
    // problems[0]: "range 0 is empty"
    // problems[1]: "range 1, bytes 900 to 1100, runs past the buffer's 1024"
    // problems[2]: "range 2, bytes 950 to 1050, runs past the buffer's 1024"
    // problems[3]: "ranges 1 and 2 both write bytes 950 to 1050"
    CHECK((problems == Lines{"range 0 is empty", "range 1, bytes 900 to 1100, runs past the buffer's 1024",
                            "range 2, bytes 950 to 1050, runs past the buffer's 1024", "ranges 1 and 2 both write bytes 950 to 1050"}));
}

// Step 9's table: the tests' inputs, and the two rows no single test holds.
TRACE(byhand_step9_table)
{
    CHECK((UploadBytes({{0u, 64u}, {128u, 192u}}) == 256u && UploadBytes({}) == 0u));
    CHECK((ValidateRanges({{0u, 128u}, {64u, 64u}}, 1024u) == Lines{"ranges 0 and 1 both write bytes 64 to 128"}));
    CHECK((ValidateRanges({{960u, 128u}}, 1024u) == Lines{"range 0, bytes 960 to 1088, runs past the buffer's 1024"}));
    CHECK((ValidateRanges({{960u, 64u}}, 1024u).empty()));
    CHECK((ValidateRanges({{0u, 64u}, {64u, 64u}}, 1024u).empty()));
    CHECK((ValidateRanges({{0u, 2048u}}, 1024u) == Lines{"range 0, bytes 0 to 2048, runs past the buffer's 1024"}));
    CHECK((ValidateRanges({{128u, 64u}, {0u, 64u}}, 1024u).empty()));
    WRONG("second_not_asked", (ValidateRanges({{128u, 64u}, {0u, 64u}}, 1024u) == Lines{"ranges 0 and 1 both write bytes 128 to 192"}));
    CHECK((ValidateRanges({{0u, 128u}, {64u, 0u}}, 1024u) == Lines{"range 1 is empty"}));
    CHECK((ValidateRanges({{0xFFFFFFFFFFFFFFC0ull, 128u}, {0xFFFFFFFFFFFFFFD0ull, 96u}}, 1024u) ==
          Lines{"range 0, bytes 18446744073709551552 to 18446744073709551680, runs past the buffer's 1024",
                "range 1, bytes 18446744073709551568 to 18446744073709551664, runs past the buffer's 1024",
                "ranges 0 and 1 both write bytes 18446744073709551568 to 18446744073709551664"}));
    CHECK((ValidateRanges({}, 1024u).empty()));
    // the lesson's scene test: object 999 of 1000 is in the last range, which ends at 64000, the buffer's end
    DirtyTracker t(1000u, 2u);
    for (uint32_t o = 100u; o < 112u; ++o) t.MarkDirty(o);
    for (uint32_t o = 400u; o < 430u; o += 2u) t.MarkDirty(o);
    for (uint32_t o : {7u, 250u, 251u, 600u, 601u, 602u, 800u, 950u, 951u, 999u}) t.MarkDirty(o);
    const auto r = t.TakeUploads(0u, 64u, 2u);
    CHECK((r.back().offset + r.back().size == 64000u && ValidateRanges(r, 64000u).empty()));
}

// Step 9's By hand.
TRACE(byhand_step9)
{
    // the end of range 0 near 2^64, by hand: the sum wraps to 64; last = 6 + 4 = 10; tens 1844674407370955161 + 6 + 1
    const VkDeviceSize sum = 0xFFFFFFFFFFFFFFC0ull + 128u;
    CHECK((sum == 64u));
    const VkDeviceSize last = 6u + sum % 10u;
    CHECK((last == 10u && 1844674407370955161u + sum / 10u + last / 10u == 1844674407370955168u && last % 10u == 0u));
    const Lines wraps = ValidateRanges({{0xFFFFFFFFFFFFFFC0ull, 128u}, {0xFFFFFFFFFFFFFFD0ull, 96u}}, 1024u);
    WRONG("end_wraps", (wraps == Lines{"ranges 0 and 1 both write bytes 18446744073709551568 to 18446744073709551664"}));
    WRONG("carry_dropped", (wraps.size() == 3u && wraps[0] == "range 0, bytes 18446744073709551552 to 184467440737095516710, runs past the buffer's 1024"));
    // two ranges that meet, asked with <=
    const Lines meet = ValidateRanges({{0u, 64u}, {64u, 64u}}, 1024u);
    CHECK((meet.empty()));
    WRONG("touching", (meet == Lines{"ranges 0 and 1 both write bytes 64 to 64"}));
}
