// Lesson 65's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 65 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py.
#include <FrameGraph/RenderGraph.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <vector>

using namespace FRG::FrameGraph;

namespace
{
// The tests' three-pass frame (Test65Graph.cpp, Simple()), as Step 8 shows it.
std::vector<PassDescription> ThreePass()
{
    return {
        {"shadow",   {{0u, Access::Write}}},
        {"gbuffer",  {{1u, Access::Write}}},
        {"lighting", {{0u, Access::Read}, {1u, Access::Read}, {2u, Access::Write}}}};
}
// Step 1's frame (renders/graph65.cpp).
std::vector<PassDescription> Frame()
{
    return {
        {"shadow",   {{0u, Access::Write}}},
        {"gbuffer",  {{1u, Access::Write}, {2u, Access::Write}}},
        {"ao",       {{2u, Access::Read}, {3u, Access::Write}}},
        {"lighting", {{0u, Access::Read}, {1u, Access::Read}, {3u, Access::Read}, {4u, Access::Write}}},
        {"debug",    {{2u, Access::Read}, {5u, Access::Write}}},
        {"tonemap",  {{4u, Access::Read}, {6u, Access::Write}}},
    };
}
using U = std::vector<uint32_t>;
using B = std::vector<bool>;
using Lives = std::vector<std::optional<Lifetime>>;
using Slots = std::vector<std::optional<uint32_t>>;
bool Is(const std::optional<Lifetime>& l, uint32_t first, uint32_t last) { return l && l->first == first && l->last == last; }
bool SlotsAre(const Slots& s, const std::vector<int>& want)   // -1: empty
{
    if (s.size() != want.size()) return false;
    for (size_t i = 0; i < s.size(); ++i)
        if (want[i] < 0 ? s[i].has_value() : (!s[i] || *s[i] != static_cast<uint32_t>(want[i]))) return false;
    return true;
}
} // namespace

TRACE(step1_frame)
{
    const std::vector<PassDescription> passes = {
        {"shadow",   {{0u, Access::Write}}},
        {"gbuffer",  {{1u, Access::Write}, {2u, Access::Write}}},
        {"ao",       {{2u, Access::Read}, {3u, Access::Write}}},
        {"lighting", {{0u, Access::Read}, {1u, Access::Read}, {3u, Access::Read}, {4u, Access::Write}}},
        {"debug",    {{2u, Access::Read}, {5u, Access::Write}}},
        {"tonemap",  {{4u, Access::Read}, {6u, Access::Write}}},
    };
    CHECK(passes.size() == 6u);   // "six passes and seven resources"
    std::set<uint32_t> ids;                                                                  //~
    for (const auto& p : passes) for (const auto& u : p.uses) ids.insert(u.resource);       //~
    CHECK(ids.size() == 7u && *ids.rbegin() == 6u);
    CHECK(DependenciesOf(passes, 0u).empty());   // the figure's arrows and Step 2's edges (make.out 20-26)
    CHECK(DependenciesOf(passes, 1u).empty());
    CHECK((DependenciesOf(passes, 2u) == U{1u}));
    CHECK((DependenciesOf(passes, 3u) == U{0u, 1u, 2u}));
    CHECK((DependenciesOf(passes, 4u) == U{1u}));
    CHECK((DependenciesOf(passes, 5u) == U{3u}));
    CHECK(passes[5].uses[1].resource == 6u && passes[5].uses[1].access == Access::Write);   // final: the last pass's write
}

TRACE(byhand_step2)
{
    // "the order the passes were declared in keeps every edge", for the frame and the three-pass frame
    CHECK(OrderIsValid(Frame(), U{0u, 1u, 2u, 3u, 4u, 5u}));
    CHECK(OrderIsValid(ThreePass(), U{0u, 1u, 2u}));
    // "ao and debug both read depth, and neither depends on the other": read after read is no edge
    const std::vector<PassDescription> f = Frame();
    CHECK(f[2].uses[0].resource == 2u && f[2].uses[0].access == Access::Read);
    CHECK(f[4].uses[0].resource == 2u && f[4].uses[0].access == Access::Read);
}

TRACE(byhand_step3_kahn)
{
    // Step 3's table: Kahn's algorithm on Step 1's frame, taking the last pass that became ready, written out with
    // each round recorded; its order must be the answer's TopologicalOrder (make.out 27).
    const std::vector<PassDescription> f = Frame();
    const uint32_t n = 6u;
    std::vector<U> after(n);
    U waiting(n, 0u);
    for (uint32_t p = 0; p < n; ++p)
        for (uint32_t d : DependenciesOf(f, p)) { after[d].push_back(p); ++waiting[p]; }
    // "lighting waits for 3, ao, debug and tonemap for 1 each, and shadow and gbuffer are ready"
    CHECK((waiting == U{0u, 0u, 1u, 3u, 1u, 1u}));
    U ready;
    for (uint32_t p = 0; p < n; ++p) if (waiting[p] == 0u) ready.push_back(p);
    std::vector<U> readyRows;
    U taken, order;
    std::vector<std::vector<std::pair<uint32_t, uint32_t>>> released;   // (pass, its count after)
    while (!ready.empty())
    {
        readyRows.push_back(ready);
        const uint32_t p = ready.back();
        ready.pop_back();
        taken.push_back(p);
        order.push_back(p);
        released.emplace_back();
        for (uint32_t next : after[p])
        {
            --waiting[next];
            released.back().push_back({next, waiting[next]});
            if (waiting[next] == 0u) ready.push_back(next);
        }
    }
    CHECK(readyRows.size() == 6u);
    CHECK((readyRows[0] == U{0u, 1u}) && (readyRows[1] == U{0u, 2u, 4u}) && (readyRows[2] == U{0u, 2u}));
    CHECK((readyRows[3] == U{0u}) && (readyRows[4] == U{3u}) && (readyRows[5] == U{5u}));
    CHECK((taken == U{1u, 4u, 2u, 0u, 3u, 5u}));
    using R = std::vector<std::pair<uint32_t, uint32_t>>;
    CHECK((released[0] == R{{2u, 0u}, {3u, 2u}, {4u, 0u}}));
    CHECK(released[1].empty());
    CHECK((released[2] == R{{3u, 1u}}));
    CHECK((released[3] == R{{3u, 0u}}));
    CHECK((released[4] == R{{5u, 0u}}));
    CHECK(released[5].empty());
    const U answer = TopologicalOrder(f);
    CHECK(answer == order);
    WRONG("topo_first_ready", answer != order);   // the table bites: a first-ready Kahn is not the answer's order
    // the terminal's three lines: the answer's order and the declared order valid, lighting before ao not
    CHECK(OrderIsValid(f, answer));
    CHECK(!OrderIsValid(f, U{0u, 1u, 3u, 2u, 4u, 5u}));
}

TRACE(byhand_step4_needed)
{
    // Step 4's figure: the walk from the last pass back, the set after each pass, written out; the answer's
    // PassesNeeded must agree (make.out 30: debug alone not needed).
    const std::vector<PassDescription> f = Frame();
    std::set<uint32_t> live{6u};
    std::vector<std::set<uint32_t>> after(6);
    B mine(6, false);
    for (size_t i = 6; i-- > 0;)
    {
        bool need = false;
        for (const auto& u : f[i].uses) if (u.access != Access::Read && live.count(u.resource)) need = true;
        if (need)
        {
            mine[i] = true;
            for (const auto& u : f[i].uses) if (u.access == Access::Write) live.erase(u.resource);
            for (const auto& u : f[i].uses) if (u.access != Access::Write) live.insert(u.resource);
        }
        after[i] = live;
    }
    CHECK((after[5] == std::set<uint32_t>{4u}));          // tonemap: final out, lit in
    CHECK((after[4] == std::set<uint32_t>{4u}));          // debug: nothing changes
    CHECK((after[3] == std::set<uint32_t>{0u, 1u, 3u}));  // lighting: lit out; 0, 1, 3 in
    CHECK((after[2] == std::set<uint32_t>{0u, 1u, 2u}));  // ao: ao out, depth in
    CHECK((after[1] == std::set<uint32_t>{0u}));          // gbuffer: both out
    CHECK(after[0].empty());                              // shadow: it out
    const B answer = PassesNeeded(f, U{6u});
    CHECK(answer == mine);
    WRONG("needed_forward", answer != mine);   // the figure bites: a forward walk disagrees with it
    CHECK((answer == B{true, true, true, true, false, true}));
}

TRACE(byhand_step5_slots)
{
    // make.out 31-38 and the slots figure: lives over the needed passes in declared order, and their slots
    const std::vector<PassDescription> f = Frame();
    const U kept{0u, 1u, 2u, 3u, 5u};
    const Lives l = ResourceLifetimes(f, kept);
    CHECK(l.size() == 7u);
    CHECK(Is(l[0], 0u, 3u) && Is(l[1], 1u, 3u) && Is(l[2], 1u, 2u) && Is(l[3], 2u, 3u) && Is(l[4], 3u, 4u));
    CHECK(!l[5].has_value() && Is(l[6], 4u, 4u));
    const Slots s = AssignMemorySlots(l);
    CHECK(SlotsAre(s, {0, 1, 2, 3, 2, -1, 0}));
    // "Six resources in four slots: at positions 2 and 3 four are alive at once"
    U alive(5, 0u);
    for (uint32_t pos = 0; pos < 5u; ++pos)
        for (const auto& life : l) if (life && life->first <= pos && pos <= life->last) ++alive[pos];
    CHECK((alive == U{1u, 3u, 4u, 4u, 2u}));
    // the slots and the alive counts bite: lives that touch sharing a slot, and lives by pass number
    WRONG("slots_touching", !SlotsAre(s, {0, 1, 2, 3, 2, -1, 0}) && SlotsAre(s, {0, 1, 2, 2, 0, -1, 0}));
    WRONG("life_pass_number", (alive != U{1u, 3u, 4u, 4u, 2u}));
    CHECK(std::count_if(s.begin(), s.end(), [](const auto& x) { return x.has_value(); }) == 6);
    // The figure: "Lit takes depth's slot, which is free from position 3; final takes the shadow map's, free from 4."
    CHECK(*s[4] == *s[2] && l[2]->last < 3u && *s[6] == *s[0] && l[0]->last < 4u);
    // CanAlias: "only when one ends strictly before the other starts"; lives that meet at one position overlap
    CHECK(CanAlias(Lifetime{0u, 2u}, Lifetime{3u, 5u}) && !CanAlias(Lifetime{0u, 3u}, Lifetime{3u, 5u}));
}

TRACE(byhand_step5_deeper)
{
    // Step 5's Deeper box: taken by first use, the slots are never more than the most resources alive at one
    // position. Checked here on 2000 random sets of lives (the argument on the page is the proof; this is a spot check).
    std::mt19937 rng(65u);
    bool all = true;
    for (int t = 0; t < 2000; ++t)
    {
        Lives l(1u + rng() % 9u);
        for (auto& life : l)
        {
            if (rng() % 5u == 0u) continue;
            const uint32_t a = rng() % 8u, b = a + rng() % 4u;
            life = Lifetime{a, b};
        }
        const Slots s = AssignMemorySlots(l);
        uint32_t slots = 0u, most = 0u;
        for (const auto& x : s) if (x) slots = std::max(slots, *x + 1u);
        for (uint32_t pos = 0; pos < 12u; ++pos)
        {
            uint32_t alive = 0u;
            for (const auto& life : l) if (life && life->first <= pos && pos <= life->last) ++alive;
            most = std::max(most, alive);
        }
        all = all && slots == most;
    }
    CHECK(all);
}

TRACE(step8_edges)
{
    std::vector<PassDescription> passes = {
        {"shadow",   {{0u, Access::Write}}},
        {"gbuffer",  {{1u, Access::Write}}},
        {"lighting", {{0u, Access::Read}, {1u, Access::Read}, {2u, Access::Write}}}};
    std::vector<uint32_t> a = DependenciesOf(passes, 2u);   // {0, 1}: lighting reads what shadow and gbuffer wrote
    CHECK((a == U{0u, 1u}));
    std::vector<uint32_t> b = DependenciesOf(passes, 1u);   // {}: gbuffer shares nothing with shadow
    CHECK(b.empty());
    std::vector<uint32_t> c = DependenciesOf(passes, 0u);   // {}: no pass comes before shadow
    CHECK(c.empty());
}

TRACE(byhand_step8)
{
    // "Many of the tests use this three-pass frame": Test65Graph.cpp calls Simple() in seven of its 16 tests (counted
    // by hand: reads what another wrote, no shared resources, the order, invalid order, lifetimes, every pass once,
    // nothing uses: checked only by reading).
    // Further cases
    const std::vector<PassDescription> rar = {{"a", {{0u, Access::Read}}}, {"b", {{0u, Access::Read}}}};
    CHECK(DependenciesOf(rar, 1u).empty());
    const std::vector<PassDescription> war = {{"reader", {{0u, Access::Read}}}, {"writer", {{0u, Access::Write}}}};
    const U writer = DependenciesOf(war, 1u);
    CHECK((writer == U{0u}));
    const std::vector<PassDescription> fwd = {{"a", {{0u, Access::Write}, {1u, Access::Read}}},
                                              {"b", {{1u, Access::Write}, {0u, Access::Read}}}};
    const U fa = DependenciesOf(fwd, 0u);
    const U fb = DependenciesOf(fwd, 1u);
    CHECK(fa.empty());
    CHECK((fb == U{0u}));
    const std::vector<PassDescription> rw = {{"x", {{0u, Access::Read}}}, {"y", {{0u, Access::ReadWrite}}}};
    const U y = DependenciesOf(rw, 1u);
    CHECK((y == U{0u}));
    const std::vector<PassDescription> waw = {{"x", {{0u, Access::Write}}}, {"y", {{0u, Access::Write}}}};
    CHECK((DependenciesOf(waw, 1u) == U{0u}));
    // By hand
    WRONG("deps_their_write_only", writer.empty());
    WRONG("deps_later_too", (fa == U{1u}) && (fb == U{0u}));
    WRONG("deps_per_pair", (fb == U{0u, 0u}));
    WRONG("deps_write_only", y.empty());
}

TRACE(step9_order)
{
    std::vector<PassDescription> passes = ThreePass();   //~
    std::vector<uint32_t> order = TopologicalOrder(passes);   // {1, 0, 2} with my code: any valid order will do
    CHECK((order == U{1u, 0u, 2u}));
    bool ok    = OrderIsValid(passes, order);                 // true
    CHECK(ok);
    bool early = OrderIsValid(passes, {2u, 0u, 1u});          // false: lighting before what it reads
    CHECK(!early);
    bool swap  = OrderIsValid(passes, {1u, 0u, 2u});          // true: shadow and gbuffer share nothing
    CHECK(swap);
}

TRACE(byhand_step9)
{
    const std::vector<PassDescription> p = ThreePass();
    // Further cases
    CHECK(!OrderIsValid(p, U{0u, 1u}));
    CHECK(!OrderIsValid(p, U{0u, 0u, 1u, 2u}));
    CHECK(!OrderIsValid(p, U{0u, 1u, 1u}));
    CHECK(!OrderIsValid(p, U{0u, 1u, 7u}));
    const bool shortOne = OrderIsValid(p, U{0u, 2u});
    CHECK(!shortOne);
    const bool twice = OrderIsValid(p, U{1u, 1u, 2u});
    CHECK(!twice);
    const bool seven = OrderIsValid(p, U{0u, 1u, 7u});
    CHECK(!seven);
    const std::vector<PassDescription> fwd = {{"a", {{0u, Access::Write}, {1u, Access::Read}}},
                                              {"b", {{1u, Access::Write}, {0u, Access::Read}}}};
    const U fo = TopologicalOrder(fwd);
    CHECK((fo == U{0u, 1u}) && OrderIsValid(fwd, fo));
    // By hand: the first pass that became ready, on Step 1's frame
    const U frameOrder = TopologicalOrder(Frame());
    WRONG("topo_first_ready", (frameOrder == U{0u, 1u, 2u, 4u, 3u, 5u}) && OrderIsValid(Frame(), frameOrder));
    // ... and on the two frames the tests give TopologicalOrder (Test65Graph.cpp: the three-pass frame, and Step 8's
    // third further case), {0, 1, 2} and {0, 1}, both valid and the right size: all the tests ask of it
    const U threeOrder = TopologicalOrder(p);
    WRONG("topo_first_ready", (threeOrder == U{0u, 1u, 2u}) && OrderIsValid(p, threeOrder));
    WRONG("topo_first_ready", (fo == U{0u, 1u}) && OrderIsValid(fwd, fo));
    WRONG("valid_no_length", shortOne);
    WRONG("valid_no_seen", twice);
    WRONG("valid_skip_out_of_range", !seven);
}

TRACE(step10_needed)
{
    std::vector<PassDescription> passes = ThreePass();   //~
    passes.push_back({"debug", {{1u, Access::Read}, {3u, Access::Write}}});
    std::vector<bool> forTwo   = PassesNeeded(passes, {2u});   // {true, true, true, false}: nothing reads debug's 3
    CHECK((forTwo == B{true, true, true, false}));
    std::vector<bool> forThree = PassesNeeded(passes, {3u});   // {false, true, false, true}: debug, and gbuffer for 1
    CHECK((forThree == B{false, true, false, true}));
    WRONG("needed_unneeded_changes", (forThree == B{true, true, false, true}));
}

TRACE(byhand_step10)
{
    const std::vector<PassDescription> cd = {{"clear", {{0u, Access::Write}}}, {"draw", {{0u, Access::Write}}}};
    const B clearDraw = PassesNeeded(cd, U{0u});
    CHECK((clearDraw == B{false, true}));
    const std::vector<PassDescription> ot = {{"opaque", {{0u, Access::Write}}}, {"transparent", {{0u, Access::ReadWrite}}}};
    const B blendKept = PassesNeeded(ot, U{0u});
    CHECK((blendKept == B{true, true}));
    CHECK((PassesNeeded(ot, U{}) == B{false, false}));
    const std::vector<PassDescription> counted = {{"clear", {{0u, Access::Write}}},
                                                  {"accumulate", {{0u, Access::ReadWrite}, {1u, Access::Write}}}};
    CHECK((PassesNeeded(counted, U{1u}) == B{true, true}));
    const std::vector<PassDescription> blended = {{"opaque", {{0u, Access::Write}}},
                                                  {"blend", {{0u, Access::Read}, {0u, Access::Write}}}};
    const B blend = PassesNeeded(blended, U{0u});
    CHECK((blend == B{true, true}));
    // By hand
    WRONG("needed_in_first", (blend == B{false, true}));
    WRONG("needed_forward", (clearDraw == B{true, false}));
    WRONG("needed_write_only", (blendKept == B{true, false}));
}

TRACE(step11_lifetimes)
{
    std::vector<PassDescription> passes = ThreePass();   //~
    std::vector<std::optional<Lifetime>> lives = ResourceLifetimes(passes, {1u, 0u, 2u});
        // 3 entries: 0 is {1, 2} (shadow is at position 1), 1 is {0, 2}, 2 is {2, 2}
    CHECK(lives.size() == 3u && Is(lives[0], 1u, 2u) && Is(lives[1], 0u, 2u) && Is(lives[2], 2u, 2u));
    WRONG("life_pass_number", Is(lives[0], 0u, 2u));
    std::vector<std::optional<Lifetime>> alone = ResourceLifetimes(passes, {1u});
        // still 3 entries: 1 is {0, 0}; 0 and 2 are empty: gbuffer touches neither
    CHECK(alone.size() == 3u && Is(alone[1], 0u, 0u) && !alone[0] && !alone[2]);
    WRONG("life_largest_over_order", alone.size() == 2u);
}

TRACE(byhand_step11)
{
    const Lives l = ResourceLifetimes(ThreePass(), U{0u, 1u, 2u});
    CHECK(Is(l[0], 0u, 2u) && Is(l[2], 2u, 2u));
    const std::vector<PassDescription> none = {{"a", {}}, {"b", {}}};
    const Lives n = ResourceLifetimes(none, U{0u, 1u});
    CHECK(n.size() == 1u && !n[0]);
}

TRACE(step12_slots)
{
    std::vector<std::optional<Lifetime>> lifetimes = {
        Lifetime{0u, 1u}, Lifetime{2u, 3u}, Lifetime{4u, 5u}, Lifetime{1u, 4u}, std::nullopt};
    std::vector<std::optional<uint32_t>> slots = AssignMemorySlots(lifetimes);
        // {0, 0, 0, 1, empty}: 0, 1 and 2 live in turn in slot 0; 3 meets 0 at position 1, so slot 1
    CHECK(SlotsAre(slots, {0, 0, 0, 1, -1}));
    CHECK(!CanAlias(*lifetimes[3], *lifetimes[0]) && lifetimes[3]->first == 1u && lifetimes[0]->last == 1u);
    WRONG("slots_sort", SlotsAre(slots, {0, 0, 0, 1, -1}));
}

TRACE(byhand_step12)
{
    const Lives touch = {Lifetime{0u, 2u}, Lifetime{2u, 4u}, Lifetime{5u, 6u}, Lifetime{3u, 6u}};
    const Slots t = AssignMemorySlots(touch);
    CHECK(SlotsAre(t, {0, 1, 1, 0}));
    const Lives tied = {Lifetime{0u, 1u}, Lifetime{0u, 1u}, Lifetime{2u, 3u}};
    const Slots ti = AssignMemorySlots(tied);
    CHECK(SlotsAre(ti, {0, 1, 0}));
    // By hand
    WRONG("slots_by_id", SlotsAre(t, {0, 1, 0, 2}));
    WRONG("slots_touching", SlotsAre(t, {0, 0, 0, 1}));
    WRONG("slots_first_only", SlotsAre(t, {0, 1, 0, 0}));
    WRONG("slots_tie_higher", SlotsAre(ti, {1, 0, 0}));
    // "Also required": MSVC's std::sort gives the same slots on these cases
    WRONG("slots_sort", SlotsAre(t, {0, 1, 1, 0}) && SlotsAre(ti, {0, 1, 0}));
}
