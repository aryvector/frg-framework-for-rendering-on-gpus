/**
 * @file    Test41Bindless.cpp
 * @brief   Lesson 41. Handing out and reclaiming bindless table slots.
 */
#include "TestSupport.hpp"
#include <Descriptors/BindlessIndex.hpp>

using namespace FRG::Descriptors;

TEST_SUITE("L41")
{

FRG_TEST("Slots are handed out from the start",
         "The ordinary path. Indices go into a push constant, so they should be "
         "small and dense rather than scattered.",
         "Hand out 0, then 1, then 2 while unused space remains.")
{
    BindlessIndexAllocator allocator{4u, 2u};
    CHECK(allocator.Capacity() == 4u);
    CHECK(allocator.Acquire() == 0u);
    CHECK(allocator.Acquire() == 1u);
    CHECK(allocator.InUse() == 2u);
}

FRG_TEST("A full table refuses rather than overflowing",
         "The table has a fixed size declared at creation. Handing out an index "
         "past it makes the shader read outside the descriptor array, which is "
         "undefined behaviour: what the GPU then does is not specified (not measured here).",
         "Return nothing once both the unused space and the free list are "
         "exhausted.")
{
    BindlessIndexAllocator allocator{2u, 2u};
    CHECK(allocator.Acquire().has_value());
    CHECK(allocator.Acquire().has_value());
    CHECK_FALSE(allocator.Acquire().has_value());
}

FRG_TEST("A released slot is not reused immediately",
         "This is the whole reason the class exists. A draw recorded two frames "
         "ago may still be executing with that index in a push constant. Reuse "
         "it now and that draw samples a different texture.",
         "Release must not put the index straight back on the free list. It "
         "goes to pending, with the frame it was released on.")
{
    BindlessIndexAllocator allocator{4u, 2u};
    const auto first = allocator.Acquire();
    REQUIRE(first.has_value());
    CHECK(allocator.Release(*first));
    CHECK(allocator.Pending() == 1u);
    const auto next = allocator.Acquire();
    REQUIRE(next.has_value());
    CHECK(*next != *first);
}

FRG_TEST("A released slot becomes reusable after enough frames",
         "Deferring for ever would be safe and useless. After the frames in "
         "flight have passed, no draw can still hold the index.",
         "EndFrame moves eligible entries from pending to free. Released on "
         "frame N with 2 frames in flight means reusable at frame N+2.")
{
    BindlessIndexAllocator allocator{4u, 2u};
    const auto slot = allocator.Acquire();
    REQUIRE(slot.has_value());
    CHECK(allocator.Release(*slot));
    allocator.EndFrame();
    CHECK(allocator.Pending() == 1u);   // frame N + 1: one frame in flight may still hold it
    allocator.EndFrame();
    CHECK(allocator.Pending() == 0u);
    CHECK(allocator.Acquire() == *slot);
}

FRG_TEST("Reclaimed slots are preferred over unused space",
         "Otherwise a long-running application extends into fresh slots for "
         "ever while reclaimed ones sit idle, and the table fills despite a "
         "constant number of live textures.",
         "Check the free list before extending nextUnused_.")
{
    BindlessIndexAllocator allocator{100u, 1u};
    const auto first = allocator.Acquire();
    REQUIRE(first.has_value());
    CHECK(allocator.Release(*first));
    allocator.EndFrame();
    CHECK(allocator.Acquire() == *first);
}

FRG_TEST("In-use and pending counts stay honest",
         "These are what a tool or a log reports. A slot is in exactly one of "
         "three states, and the counts must reflect that at every moment.",
         "Released decrements in use and increments pending. EndFrame moves "
         "pending to free without touching in use.")
{
    BindlessIndexAllocator allocator{8u, 2u};
    const auto a = allocator.Acquire();
    const auto b = allocator.Acquire();
    REQUIRE(a.has_value()); REQUIRE(b.has_value());
    CHECK(allocator.InUse() == 2u);
    CHECK(allocator.Release(*a));
    CHECK(allocator.InUse() == 1u);
    CHECK(allocator.Pending() == 1u);
    allocator.EndFrame(); allocator.EndFrame();
    CHECK(allocator.Pending() == 0u);
    CHECK(allocator.InUse() == 1u);
}

FRG_TEST("Zero frames in flight reuses immediately",
         "A degenerate but legal configuration — an offline tool with no "
         "overlap. The general rule should produce it without a special case.",
         "Released on frame N, reusable at frame N+0, so the next EndFrame is "
         "not even needed: Release applies the rule EndFrame applies.")
{
    BindlessIndexAllocator allocator{4u, 0u};
    const auto slot = allocator.Acquire();
    REQUIRE(slot.has_value());
    CHECK(allocator.Release(*slot));
    CHECK(allocator.Pending() == 0u);
    CHECK(allocator.Acquire() == *slot);
}

FRG_TEST("A slot that is not in use cannot be released",
         "A second release of one slot would put it on the free list twice, and "
         "two textures would be given it: the one written first draws with the "
         "other's picture. A slot "
         "never handed out, or outside the table, is a caller's bug too.",
         "Keep, per slot, whether it is handed out; Release returns false and "
         "changes nothing unless it is.")
{
    BindlessIndexAllocator allocator{4u, 0u};
    const auto slot = allocator.Acquire();
    REQUIRE(slot.has_value());
    CHECK(allocator.Release(*slot));
    CHECK_FALSE(allocator.Release(*slot));    // twice
    const auto a = allocator.Acquire();       // with the slot on the free list once, two textures get two slots
    const auto b = allocator.Acquire();
    REQUIRE(a.has_value()); REQUIRE(b.has_value());
    CHECK(*a != *b);
    CHECK_FALSE(allocator.Release(3u));       // never handed out
    CHECK_FALSE(allocator.Release(4u));       // outside the table
    CHECK(allocator.InUse() == 2u);
}

} // TEST_SUITE
