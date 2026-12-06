/**
 * @file    Test65Graph.cpp
 * @brief   Lesson 65. Dependencies derived from resource use, and what follows.
 */
#include "TestSupport.hpp"
#include <FrameGraph/RenderGraph.hpp>

using namespace FRG::FrameGraph;

TEST_SUITE("L65")
{

namespace
{
/// shadow writes 0; gbuffer writes 1; lighting reads 0 and 1, writes 2.
std::vector<PassDescription> Simple()
{
    return {
        {"shadow",   {{0u, Access::Write}}},
        {"gbuffer",  {{1u, Access::Write}}},
        {"lighting", {{0u, Access::Read}, {1u, Access::Read}, {2u, Access::Write}}},
    };
}
} // namespace

FRG_TEST("A pass that reads what another wrote depends on it",
         "This is the whole idea. Nobody declares an edge; an edge exists "
         "because one pass writes what another reads.",
         "Compare resource ids, and require that at least one side writes.")
{
    const auto deps = DependenciesOf(Simple(), 2u);
    REQUIRE(deps.size() == 2u);
    CHECK(deps[0] == 0u);
    CHECK(deps[1] == 1u);
}

FRG_TEST("A pass with no shared resources depends on nothing",
         "The shadow and gbuffer passes touch different resources, so neither "
         "waits for the other. A graph that serialised them would be correct "
         "and would give up the parallelism it exists to find.",
         "No shared resource means no edge.")
{
    CHECK(DependenciesOf(Simple(), 0u).empty());
    CHECK(DependenciesOf(Simple(), 1u).empty());
}

FRG_TEST("Read after read is not a dependency",
         "Two passes reading the same texture may run in any order or at the "
         "same time. Treating every shared resource as an edge is the common "
         "mistake, and it serialises a graph that had no reason to be serial.",
         "At least one of the two accesses must be a write.")
{
    const std::vector<PassDescription> passes = {
        {"a", {{0u, Access::Read}}},
        {"b", {{0u, Access::Read}}},
    };
    CHECK(DependenciesOf(passes, 1u).empty());
}

FRG_TEST("Write after read is a dependency",
         "The reader must finish before the writer overwrites what it was "
         "reading. Missing this gives a pass stale or half-written data, and "
         "it is the hazard people forget because nothing is 'produced'.",
         "A write against an earlier read is still an edge.")
{
    const std::vector<PassDescription> passes = {
        {"reader", {{0u, Access::Read}}},
        {"writer", {{0u, Access::Write}}},
    };
    REQUIRE(DependenciesOf(passes, 1u).size() == 1u);
    CHECK(DependenciesOf(passes, 1u)[0] == 0u);
}

FRG_TEST("The order satisfies every dependency",
         "There is more than one valid order here, so the test checks the "
         "property rather than a sequence. A test demanding your particular "
         "order would fail a correct implementation.",
         "Any topological sort. OrderIsValid is how you check it.")
{
    const auto passes = Simple();
    const auto order = TopologicalOrder(passes);
    REQUIRE(order.size() == 3u);
    CHECK(OrderIsValid(passes, order));
}

FRG_TEST("An invalid order is rejected",
         "The validator has to actually validate, or the previous test proves "
         "nothing.",
         "Lighting before the passes it depends on.")
{
    const auto passes = Simple();
    CHECK_FALSE(OrderIsValid(passes, {2u, 0u, 1u}));
}

FRG_TEST("Edges always point forward, so the graph cannot cycle",
         "Two passes each touching what the other writes look like a cycle, "
         "and are not one: dependencies are derived only from earlier passes, "
         "so every edge points forward in declaration order.",
         "This is a property of the design rather than something to check for. "
         "A graph allowing arbitrary edges would need cycle detection and would "
         "let a user express something unschedulable; this one cannot.")
{
    const std::vector<PassDescription> passes = {
        {"a", {{0u, Access::Write}, {1u, Access::Read}}},
        {"b", {{1u, Access::Write}, {0u, Access::Read}}},
    };
    // b depends on a. a depends on nothing, because nothing precedes it.
    CHECK(DependenciesOf(passes, 0u).empty());
    REQUIRE(DependenciesOf(passes, 1u).size() == 1u);

    const auto order = TopologicalOrder(passes);
    REQUIRE(order.size() == 2u);
    CHECK(OrderIsValid(passes, order));
}

FRG_TEST("Lifetimes span first to last use in execution order",
         "A resource is only alive between those two points, which is what "
         "makes aliasing possible at all.",
         "Walk the order, recording the first and last position each resource "
         "appears at. Positions in the order, not pass indices. An id that no "
         "pass of the order touches has no lifetime.")
{
    const auto passes = Simple();
    const auto lifetimes = ResourceLifetimes(passes, {0u, 1u, 2u});
    REQUIRE(lifetimes.size() >= 3u);
    REQUIRE(lifetimes[0].has_value());
    CHECK(lifetimes[0]->first == 0u);
    CHECK(lifetimes[0]->last == 2u);
    REQUIRE(lifetimes[2].has_value());
    CHECK(lifetimes[2]->first == 2u);
    CHECK(lifetimes[2]->last == 2u);

    const auto reordered = ResourceLifetimes(passes, {1u, 0u, 2u});
    REQUIRE(reordered.size() >= 2u);
    REQUIRE(reordered[0].has_value());
    CHECK_MESSAGE(reordered[0]->first == 1u, "shadow, pass 0, is at position 1 of the order {1, 0, 2}");
    REQUIRE(reordered[1].has_value());
    CHECK_MESSAGE(reordered[1]->first == 0u, "gbuffer, pass 1, is at position 0 of the order {1, 0, 2}");

    const auto alone = ResourceLifetimes(passes, {1u});
    REQUIRE(alone.size() == 3u);
    REQUIRE(alone[1].has_value());
    CHECK(alone[1]->first == 0u);
    CHECK(alone[1]->last == 0u);
    CHECK_FALSE_MESSAGE(alone[0].has_value(), "the order {1} runs gbuffer alone: nothing in it touches resource 0");
    CHECK_FALSE_MESSAGE(alone[2].has_value(), "the order {1} runs gbuffer alone: nothing in it touches resource 2");
}

FRG_TEST("Resources with disjoint lifetimes may share memory",
         "This is where a graph earns its place: a dozen render targets can "
         "occupy the memory of three, because most of them are dead most of "
         "the time.",
         "Disjoint means one ends strictly before the other begins.")
{
    CHECK(CanAlias(Lifetime{0u, 2u}, Lifetime{3u, 5u}));
    CHECK(CanAlias(Lifetime{3u, 5u}, Lifetime{0u, 2u}));
}

FRG_TEST("Lifetimes touching at one pass may not share memory",
         "At that pass one is read while the other is written, in the same "
         "bytes. Treating a single shared point as disjoint is an off-by-one, "
         "and the specification forbids a copy whose source and destination "
         "overlap in memory; Lesson 65 measured, with layer 1.4.357, that no error is reported.",
         "Strictly less than, not less than or equal.")
{
    CHECK_FALSE(CanAlias(Lifetime{0u, 3u}, Lifetime{3u, 5u}));
}

FRG_TEST("An order must name every pass exactly once",
         "An order that leaves a pass out, or names one twice, satisfies every dependency it mentions and is still not "
         "an order: a pass would never run, or run twice.",
         "Check the size, that every index is a pass, and that none repeats, before the dependencies.")
{
    const auto passes = Simple();
    CHECK_FALSE(OrderIsValid(passes, {0u, 1u}));
    CHECK_FALSE(OrderIsValid(passes, {0u, 0u, 1u, 2u}));
    CHECK_FALSE(OrderIsValid(passes, {0u, 1u, 1u}));
    CHECK_FALSE(OrderIsValid(passes, {0u, 1u, 7u}));
    CHECK_FALSE_MESSAGE(OrderIsValid(passes, {0u, 2u}), "gbuffer is left out: every dependency named is kept, and it never runs");
    CHECK_FALSE_MESSAGE(OrderIsValid(passes, {1u, 1u, 2u}), "gbuffer twice, shadow never: the size is right, and it is not an order");
    CHECK(OrderIsValid(passes, {1u, 0u, 2u}));
}

FRG_TEST("A pass whose result nothing uses is not needed",
         "A debug view left in the graph, a pass written for a feature that is off: it costs a whole pass each frame "
         "and changes nothing on screen. Culling it is the first thing a graph does with what it knows.",
         "From the last pass back: a pass is needed when it writes a resource still needed. Only lighting's 2 is kept "
         "here, so the pass writing 3, which nothing reads, is not needed.")
{
    auto passes = Simple();
    passes.push_back({"debug", {{1u, Access::Read}, {3u, Access::Write}}});
    const auto needed = PassesNeeded(passes, {2u});
    REQUIRE(needed.size() == 4u);
    CHECK(needed[0]);
    CHECK(needed[1]);
    CHECK(needed[2]);
    CHECK_FALSE(needed[3]);
    CHECK(PassesNeeded(passes, {3u}) == std::vector<bool>{false, true, false, true});
}

FRG_TEST("A write that a later write covers is not needed",
         "Clearing a target that a later pass fully overwrites, before anything reads it, is wasted work. The value it "
         "wrote is gone before anyone could use it.",
         "A needed pass that writes with Write takes that resource out of the set: what it held before is not used. "
         "Only Read and ReadWrite put a resource back in.")
{
    const std::vector<PassDescription> passes = {
        {"clear", {{0u, Access::Write}}},
        {"draw",  {{0u, Access::Write}}},
    };
    CHECK(PassesNeeded(passes, {0u}) == std::vector<bool>{false, true});
}

FRG_TEST("A pass that reads and writes keeps what came before it",
         "Blending onto a target reads what is there: the pass that put it there is needed too.",
         "ReadWrite needs the earlier value: the resource goes into the set, or stays in it.")
{
    const std::vector<PassDescription> passes = {
        {"opaque",      {{0u, Access::Write}}},
        {"transparent", {{0u, Access::ReadWrite}}},
    };
    CHECK(PassesNeeded(passes, {0u}) == std::vector<bool>{true, true});
    CHECK(PassesNeeded(passes, {}) == std::vector<bool>{false, false});

    const std::vector<PassDescription> counted = {
        {"clear",      {{0u, Access::Write}}},
        {"accumulate", {{0u, Access::ReadWrite}, {1u, Access::Write}}},
    };
    CHECK_MESSAGE((PassesNeeded(counted, {1u}) == std::vector<bool>{true, true}),
                  "accumulate is needed for 1, and reads 0 as well as writing it: what clear wrote is used");

    const std::vector<PassDescription> blended = {
        {"opaque", {{0u, Access::Write}}},
        {"blend",  {{0u, Access::Read}, {0u, Access::Write}}},
    };
    CHECK_MESSAGE((PassesNeeded(blended, {0u}) == std::vector<bool>{true, true}),
                  "blend uses 0 twice, a Read and a Write: take the Write out first, then put the Read in");
}

FRG_TEST("Resources that never live at once share a memory slot",
         "A, B and C live in turn: one slot holds all three. D lives beside B, so it needs a second. The memory of two "
         "targets holds four.",
         "By first use, and by id for a tie: the lowest slot whose resources all CanAlias with this one; otherwise a "
         "new slot.")
{
    const std::vector<std::optional<Lifetime>> lifetimes = {
        Lifetime{0u, 1u}, Lifetime{2u, 3u}, Lifetime{4u, 5u}, Lifetime{1u, 4u}, std::nullopt,
    };
    const auto slots = AssignMemorySlots(lifetimes);
    REQUIRE(slots.size() == 5u);
    CHECK(slots[0] == 0u);
    CHECK(slots[1] == 0u);
    CHECK(slots[2] == 0u);
    CHECK(slots[3] == 1u);
    CHECK_FALSE(slots[4].has_value());

    const std::vector<std::optional<Lifetime>> tied = {Lifetime{0u, 1u}, Lifetime{0u, 1u}, Lifetime{2u, 3u}};
    CHECK_MESSAGE((AssignMemorySlots(tied) == std::vector<std::optional<uint32_t>>{0u, 1u, 0u}),
                  "resources 0 and 1 are both first used at position 0: by id for a tie, so 0 takes slot 0 and 1 slot 1");
}

FRG_TEST("A resource that touches another at one pass gets another slot",
         "Lifetimes that meet at one pass overlap (CanAlias): in one slot, that pass would read one resource and write "
         "the other in the same bytes.",
         "CanAlias, strictly; and the resources taken by first use, not by id: resource 3 starts before resource 2.")
{
    const std::vector<std::optional<Lifetime>> lifetimes = {Lifetime{0u, 2u}, Lifetime{2u, 4u}, Lifetime{5u, 6u}, Lifetime{3u, 6u}};
    const auto slots = AssignMemorySlots(lifetimes);
    REQUIRE(slots.size() == 4u);
    CHECK(slots[0] == 0u);
    CHECK_MESSAGE(slots[1] == 1u, "resource 1 starts at position 2, where resource 0 ends: not slot 0");
    CHECK_MESSAGE(slots[3] == 0u, "resource 3, first used at position 3, after resource 0 has ended, goes to slot 0");
    CHECK_MESSAGE(slots[2] == 1u, "resource 2, first used at position 5, overlaps resource 3 in slot 0; slot 1 is free by then");
}

} // TEST_SUITE
