// Lesson 41's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 41 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer (answer/src/Descriptors/BindlessIndex.cpp). No trace needs a GPU.
#include <Descriptors/BindlessIndex.hpp>
#include "trace_support.hpp"

#include <cstdint>
#include <optional>

using namespace FRG::Descriptors;

// ---- Step 8: the constructor and the counts
TRACE(step8_counts)
{
    BindlessIndexAllocator slots{4u, 2u};   // a table of 4 slots; a slot given back waits 2 frames
    uint32_t c = slots.Capacity();          // c: 4
    CHECK(c == 4u);
    uint32_t u = slots.InUse();             // u: 0: nothing handed out yet
    CHECK(u == 0u);
    uint32_t p = slots.Pending();           // p: 0: nothing given back yet
    CHECK(p == 0u);
}

TRACE(byhand_step8)
{
    // the constructor keeps only the capacity: made with 0, a slot given back still waits the header's 2 frames
    {
        BindlessIndexAllocator zero{4u, 0u};
        const auto s = zero.Acquire();
        const bool released = zero.Release(*s);
        CHECK(released && zero.Pending() == 0u);
        WRONG("ctor_no_fif", zero.Pending() == 1u);
        zero.EndFrame();
        CHECK(zero.Pending() == 0u);
        WRONG("ctor_no_fif", zero.Pending() == 1u);   // frame 1: still waiting
        zero.EndFrame();
        WRONG("ctor_no_fif", zero.Pending() == 0u);   // frame 2 = 0 + 2: free
    }
    // two of four handed out, one given back with 2 frames in flight: InUse 1, Pending 1; nextUnused_ is 2
    {
        BindlessIndexAllocator slots{4u, 2u};
        const auto a = slots.Acquire();
        const auto b = slots.Acquire();
        const bool released = slots.Release(*a);
        CHECK(b.has_value() && released);
        CHECK(slots.InUse() == 1u && slots.Pending() == 1u);
        WRONG("inuse_ever", slots.InUse() == 2u && slots.Pending() == 1u);
        WRONG("pending_free", slots.InUse() == 1u && slots.Pending() == 0u);
    }
}

// ---- Step 9: Acquire
TRACE(step9_acquire)
{
    BindlessIndexAllocator slots{2u, 0u};          // a table of 2 slots
    std::optional<uint32_t> a = slots.Acquire();   // a: 0, the first slot never handed out.   InUse(): 1
    CHECK(a == 0u && slots.InUse() == 1u);
    WRONG("acq_from1", a == 1u);
    std::optional<uint32_t> b = slots.Acquire();   // b: 1.   InUse(): 2
    CHECK(b == 1u && slots.InUse() == 2u);
    std::optional<uint32_t> c = slots.Acquire();   // c: empty: the table is full
    CHECK(!c.has_value());
    WRONG("acq_full_past", c == 2u);
}

TRACE(byhand_step9)
{
    // one more case: a table of 100, slot 0 given back and safe again, slot 1 never handed out: Acquire gives 0
    {
        BindlessIndexAllocator slots{100u, 1u};
        const auto s = slots.Acquire();
        const bool released = slots.Release(*s);
        slots.EndFrame();
        CHECK(released && s == 0u && slots.Pending() == 0u);
        const auto next = slots.Acquire();
        CHECK(next == 0u);
        WRONG("acq_new_first", next == 1u);
    }
    // the free list's last slot left there: a table of 4, nothing in flight; slot 0 out and back, then two Acquires
    {
        BindlessIndexAllocator slots{4u, 0u};
        const auto s = slots.Acquire();
        const bool released = slots.Release(*s);
        const auto x = slots.Acquire();
        const auto y = slots.Acquire();
        CHECK(released && x.has_value() && y.has_value() && *x != *y);
        WRONG("acq_left_on", x == 0u && y == 0u);
    }
    // held_ never set: Release refuses every slot
    {
        BindlessIndexAllocator slots{4u, 2u};
        const auto s = slots.Acquire();
        const bool released = slots.Release(*s);
        CHECK(released);
        WRONG("acq_no_held", !released);
    }
}

// ---- Step 10: Release
TRACE(step10_release)
{
    BindlessIndexAllocator slots{4u, 2u};          // a slot given back waits 2 frames
    std::optional<uint32_t> a = slots.Acquire();   // a: 0.   InUse(): 1
    CHECK(a == 0u && slots.InUse() == 1u);
    bool ok = slots.Release(*a);                   // ok: true.   InUse(): 0, Pending(): 1
    CHECK(ok && slots.InUse() == 0u && slots.Pending() == 1u);
    bool again = slots.Release(*a);                // again: false: slot 0 is not handed out. Nothing changes
    CHECK(!again && slots.InUse() == 0u && slots.Pending() == 1u);
    WRONG("rel_no_heldcheck", again);
    std::optional<uint32_t> b = slots.Acquire();   // b: 1: slot 0 still waits
    CHECK(b == 1u);
}

TRACE(byhand_step10)
{
    // further cases, each from a new table of 4
    {
        BindlessIndexAllocator slots{4u, 0u};      // 0 frames in flight; slot 0 handed out
        const auto s = slots.Acquire();
        const bool released = slots.Release(*s);
        CHECK(s == 0u && released && slots.Pending() == 0u);
        WRONG("rel_always_pending", slots.Pending() == 1u);
        const auto again = slots.Acquire();
        CHECK(again == 0u);
        WRONG("rel_always_pending", again == 1u);
    }
    {
        BindlessIndexAllocator slots{4u, 2u};      // nothing handed out
        const bool never = slots.Release(3u);
        CHECK(!never);
        const bool outside = slots.Release(4u);
        CHECK(!outside && slots.InUse() == 0u && slots.Pending() == 0u);
    }
    // EndFrame's test with the release frame frame_ itself: true only with 0 frames in flight
    {
        for (uint32_t inFlight : {0u, 1u, 2u, 3u})
        {
            BindlessIndexAllocator slots{4u, inFlight};
            const auto s = slots.Acquire();
            const bool released = slots.Release(*s);
            CHECK(released && slots.Pending() == (inFlight == 0u ? 0u : 1u));
        }
    }
    // no held_ check, 0 frames in flight: released twice, then 0 and 0
    {
        BindlessIndexAllocator slots{4u, 0u};
        const auto s = slots.Acquire();
        const bool first = slots.Release(*s);
        const bool second = slots.Release(*s);
        const auto x = slots.Acquire();
        const auto y = slots.Acquire();
        CHECK(first && !second && x.has_value() && y.has_value() && *x != *y);
        WRONG("rel_no_heldcheck", first && second && x == 0u && y == 0u);
    }
    // inUse_ not counted down: one out and back, then two out: 3 where it should be 2
    {
        BindlessIndexAllocator slots{4u, 0u};
        const auto s = slots.Acquire();
        const bool released = slots.Release(*s);
        const auto x = slots.Acquire();
        const auto y = slots.Acquire();
        CHECK(released && x.has_value() && y.has_value() && slots.InUse() == 2u);
        WRONG("rel_no_dec", slots.InUse() == 3u);
    }
    // the release frame written as 0: released during frame 5 with 2 in flight, free from frame 6, not 7
    {
        BindlessIndexAllocator slots{4u, 2u};
        for (int f = 0; f < 5; ++f) slots.EndFrame();                    // frame 5
        const auto s = slots.Acquire();
        const bool released = slots.Release(*s);
        slots.EndFrame();                                                // frame 6
        CHECK(released && slots.Pending() == 1u);
        WRONG("rel_frame0", slots.Pending() == 0u);
        slots.EndFrame();                                                // frame 7
        CHECK(slots.Pending() == 0u);
    }
}

// ---- Step 11: EndFrame
TRACE(step11_endframe)
{
    BindlessIndexAllocator slots{4u, 2u};          // a slot given back waits 2 frames
    std::optional<uint32_t> a = slots.Acquire();   // a: 0
    CHECK(a == 0u);
    bool ok = slots.Release(*a);                   // released during frame 0.   Pending(): 1
    CHECK(ok && slots.Pending() == 1u);
    slots.EndFrame();                              // frame 1.   Pending(): 1: frame 0 may still be in flight
    CHECK(slots.Pending() == 1u);
    slots.EndFrame();                              // frame 2 = 0 + 2.   Pending(): 0: slot 0 is free
    CHECK(slots.Pending() == 0u);
    WRONG("ef_count_after", slots.Pending() == 1u);
    WRONG("ef_gt", slots.Pending() == 1u);
    std::optional<uint32_t> b = slots.Acquire();   // b: 0, from the free list.   InUse(): 1
    CHECK(b == 0u && slots.InUse() == 1u);
    WRONG("ef_lost", b == 1u);
}

TRACE(byhand_step11)
{
    // inUse_ counted down again for a freed slot: two out, one back, two EndFrames: 0 where it should be 1
    {
        BindlessIndexAllocator slots{8u, 2u};
        const auto a = slots.Acquire();
        const auto b = slots.Acquire();
        const bool released = slots.Release(*a);
        slots.EndFrame();
        slots.EndFrame();
        CHECK(b.has_value() && released && slots.Pending() == 0u && slots.InUse() == 1u);
        WRONG("ef_inuse", slots.InUse() == 0u);
    }
    // erasing while walking: three released in one frame, all safe at once: one stays pending
    {
        BindlessIndexAllocator slots{8u, 1u};
        const auto a = slots.Acquire();
        const auto b = slots.Acquire();
        const auto c = slots.Acquire();
        const bool ra = slots.Release(*a);
        const bool rb = slots.Release(*b);
        const bool rc = slots.Release(*c);
        CHECK(ra && rb && rc && slots.Pending() == 3u);
        slots.EndFrame();
        CHECK(slots.Pending() == 0u);
        WRONG("ef_erase", slots.Pending() == 1u);
    }
}
