// Lesson 98's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 98 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/FrameGraph/FramePlan.cpp), which is linked first, so the answer's
// definitions are what runs; ResourceLifetimes (Lesson 65) and PlanAliases (Lesson 94) are the reference's. No GPU.
// The page's frame (Steps 1 to 9) is the tests' LessonFrame (frg/tests/Test98FramePlan.cpp): resources 0 gradient,
// 1 mask, 2 debug view, 3 scene, 4 legend. The tables' rows are the tests' inputs.
#include <FrameGraph/FramePlan.hpp>
#include "trace_support.hpp"

#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

using namespace FRG::FrameGraph;

namespace
{
using Lines = std::vector<std::string>;
using Order = std::vector<uint32_t>;

PassDescription P(const char* name, std::vector<ResourceUse> uses) { return {name, std::move(uses)}; }
ResourceUse R(uint32_t r)  { return {r, Access::Read}; }
ResourceUse W(uint32_t r)  { return {r, Access::Write}; }
ResourceUse RW(uint32_t r) { return {r, Access::ReadWrite}; }

std::vector<PassDescription> Frame()
{
    return {P("gradient", {W(0u)}), P("mask", {W(1u)}), P("debug", {R(0u), W(2u)}), P("combine", {R(0u), R(1u), W(3u)}),
            P("legend", {R(0u), R(1u), W(4u)})};
}
const std::vector<VkDeviceSize> kBytes(5, 65536u);

bool SameFrame(const std::vector<PassDescription>& a, const std::vector<PassDescription>& b)
{
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i)
    {
        if (a[i].name != b[i].name || a[i].uses.size() != b[i].uses.size()) return false;
        for (size_t k = 0; k < a[i].uses.size(); ++k)
            if (a[i].uses[k].resource != b[i].uses[k].resource || a[i].uses[k].access != b[i].uses[k].access) return false;
    }
    return true;
}

bool Same(const TargetLifetime& t, uint32_t first, uint32_t last, VkDeviceSize bytes, bool loads)
{
    return t.firstPass == first && t.lastPass == last && t.bytes == bytes && t.loadsPreviousContents == loads;
}

// The history frame of the tests: reproject reads 0 (last frame's) and writes 1; store reads 1 and writes 0; other
// writes 2. Outputs 0 and 2, history 0.
std::vector<PassDescription> HistoryFrame()
{
    return {P("reproject", {R(0u), W(1u)}), P("store", {R(1u), W(0u)}), P("other", {W(2u)})};
}
} // namespace

TRACE(step1)
{
    std::vector<PassDescription> frame = {
        {"gradient", {{0u, Access::Write}}},
        {"mask",     {{1u, Access::Write}}},
        {"debug",    {{0u, Access::Read}, {2u, Access::Write}}},
        {"combine",  {{0u, Access::Read}, {1u, Access::Read}, {3u, Access::Write}}},
        {"legend",   {{0u, Access::Read}, {1u, Access::Read}, {4u, Access::Write}}},
    };
    CHECK(SameFrame(frame, Frame()));
}

// Step 4's table: the walk back over the lesson's frame, by hand (arithmetic: the four rules of Lesson 65, Step 4),
// then the answer agrees on the verdicts.
TRACE(byhand_step4_table)
{
    const std::vector<PassDescription> f = Frame();
    std::set<uint32_t> needed{3u, 4u};
    std::vector<std::set<uint32_t>> after(f.size());
    std::vector<bool> live(f.size(), false);
    for (size_t i = f.size(); i-- > 0;)
    {
        for (const ResourceUse& u : f[i].uses)
            if (u.access != Access::Read && needed.count(u.resource)) live[i] = true;
        if (live[i])
        {
            for (const ResourceUse& u : f[i].uses)
                if (u.access == Access::Write) needed.erase(u.resource);
            for (const ResourceUse& u : f[i].uses)
                if (u.access != Access::Write) needed.insert(u.resource);
        }
        after[i] = needed;
    }
    CHECK(after[4] == std::set<uint32_t>({0u, 1u, 3u}) && live[4]);
    CHECK(after[3] == std::set<uint32_t>({0u, 1u}) && live[3]);
    CHECK(after[2] == std::set<uint32_t>({0u, 1u}) && !live[2]);
    CHECK(after[1] == std::set<uint32_t>({0u}) && live[1]);
    CHECK(after[0].empty() && live[0]);
    CHECK(LivePasses(f, {3u, 4u}, {}) == Order({0u, 1u, 3u, 4u}));
    // the figure's frame: light writes 0 (lit), blur reads and writes 0, tonemap reads 0 and writes 1 (picture)
    const std::vector<PassDescription> blur{P("light", {W(0u)}), P("blur", {R(0u), W(0u)}), P("tonemap", {R(0u), W(1u)})};
    CHECK(LivePasses(blur, {1u}, {}) == Order({0u, 1u, 2u}));
    WRONG("reads_before_writes", LivePasses(blur, {1u}, {}) == Order({1u, 2u}));
}

TRACE(step7)
{
    std::vector<PassDescription> frame = Frame();                                   //~
    std::vector<uint32_t> live = LivePasses(frame, {3u, 4u}, {});       // live: 0 1 3 4. debug, pass 2, culled
    CHECK(live == Order({0u, 1u, 3u, 4u}));
    WRONG("read_only_live", live == Order({0u, 1u, 2u, 3u, 4u}));
    WRONG("first_forward", live == Order({3u, 4u}));
    std::vector<uint32_t> forced = LivePasses(frame, {3u, 4u}, {2u});   // forced: 0 1 2 3 4. debug a side-effect pass
    CHECK(forced == Order({0u, 1u, 2u, 3u, 4u}));
    WRONG("side_effects_ignored", forced == Order({0u, 1u, 3u, 4u}));
    std::vector<uint32_t> none = LivePasses(frame, {}, {});             // none: empty. nothing kept, nothing forced
    CHECK(none.empty());
}

// Step 7's table of further cases, each a test's input.
TRACE(byhand_step7_table)
{
    const std::vector<PassDescription> chain{P("a", {W(0u)}), P("b", {R(0u), W(1u)}), P("c", {R(1u), W(2u)}), P("out", {W(3u)})};
    const Order chainLive = LivePasses(chain, {3u}, {});
    CHECK(chainLive == Order({3u}));
    WRONG("not_live_changes_set", chainLive == Order({0u, 1u, 3u}));
    const std::vector<PassDescription> readback{P("produce", {W(0u)}), P("readback", {R(0u)}), P("out", {W(1u)})};
    const Order rb = LivePasses(readback, {1u}, {1u});
    CHECK(rb == Order({0u, 1u, 2u}));
    WRONG("side_effects_ignored", rb == Order({2u}));
    WRONG("side_reads_not_in", rb == Order({1u, 2u}));
    const std::vector<PassDescription> twice{P("first", {W(0u)}), P("second", {W(0u)}), P("read", {R(0u), W(1u)})};
    CHECK(LivePasses(twice, {1u}, {}) == Order({1u, 2u}));
    const std::vector<PassDescription> inPlace{P("render", {W(0u)}), P("filter", {R(0u), W(0u)})};
    const Order ip = LivePasses(inPlace, {0u}, {});
    CHECK(ip == Order({0u, 1u}));
    WRONG("reads_before_writes", ip == Order({1u}));
    const std::vector<PassDescription> blend{P("clear", {W(0u)}), P("blend", {RW(0u)})};
    CHECK(LivePasses(blend, {0u}, {}) == Order({0u, 1u}));
    const std::vector<PassDescription> accumulate{P("produce", {W(0u)}), P("accumulate", {RW(0u), W(1u)})};
    CHECK(LivePasses(accumulate, {1u}, {}) == Order({0u, 1u}));
}

TRACE(step8_tools)
{
    std::vector<PassDescription> frame = Frame();                                   //~
    std::vector<std::optional<Lifetime>> lives = ResourceLifetimes(frame, {0u, 1u, 3u, 4u});
    // lives: gradient {0, 3}, mask {1, 3}, debug empty, scene {2, 2}, legend {3, 3}: positions in the order
    CHECK(lives.size() == 5u && !lives[2]);
    CHECK(lives[0]->first == 0u && lives[0]->last == 3u && lives[1]->first == 1u && lives[1]->last == 3u);
    CHECK(lives[3]->first == 2u && lives[3]->last == 2u && lives[4]->first == 3u && lives[4]->last == 3u);
    AliasPlan a = PlanAliases({{0u, 3u, 65536u, false}, {1u, 3u, 65536u, false}, {2u, 2u, 65536u, false}, {3u, 3u, 65536u, false}});
    // a.slotOf: 0 1 2 2. the scene is done at 2, so the legend takes its slot     a.totalBytes: 196608
    CHECK(a.slotOf == Order({0u, 1u, 2u, 2u}) && a.slotBytes.size() == 3u && a.totalBytes == 196608u);
}

TRACE(step8)
{
    std::vector<PassDescription> frame = Frame();                                   //~
    std::vector<VkDeviceSize> bytes(5, 65536u);                  // each image 128 x 128 pixels x 4 bytes (Step 2)
    FramePlan plan = PlanFrame(frame, {3u, 4u}, {}, {}, bytes);
    // plan.order: 0 1 3 4                plan.used: yes yes no yes yes
    // plan.lifetimes: gradient {0, 3}, mask {1, 3}, scene {2, 3}, legend {3, 3}, each of 65536 bytes
    // plan.slotOf: 0 1 none 2 3          none is UINT32_MAX: the debug view gets no memory
    // plan.slotBytes: 65536 65536 65536 65536          plan.totalBytes: 262144
    CHECK(plan.order == Order({0u, 1u, 3u, 4u}));
    CHECK(plan.used == std::vector<bool>({true, true, false, true, true}));
    CHECK(plan.lifetimes.size() == 5u && Same(plan.lifetimes[0], 0u, 3u, 65536u, false) && Same(plan.lifetimes[1], 1u, 3u, 65536u, false));
    CHECK(Same(plan.lifetimes[3], 2u, 3u, 65536u, false) && Same(plan.lifetimes[4], 3u, 3u, 65536u, false));
    CHECK(Same(plan.lifetimes[2], 0u, 0u, 0u, false));
    CHECK(plan.slotOf == Order({0u, 1u, UINT32_MAX, 2u, 3u}));
    CHECK(plan.slotBytes == std::vector<VkDeviceSize>(4, 65536u) && plan.totalBytes == 262144u);
    WRONG("output_to_last_write", plan.slotOf == Order({0u, 1u, UINT32_MAX, 2u, 2u}) && plan.slotBytes.size() == 3u &&
                                  plan.totalBytes == 196608u);
    WRONG("positions_as_numbers", plan.lifetimes[0].firstPass == 0u && plan.lifetimes[0].lastPass == 4u);
}

// Step 8's table: each row a test's input, and the empty frame.
TRACE(byhand_step8_table)
{
    const FramePlan h = PlanFrame(HistoryFrame(), {0u, 2u}, {}, {0u}, std::vector<VkDeviceSize>(3, 4096u));
    CHECK(h.order == Order({0u, 1u, 2u}));
    CHECK(Same(h.lifetimes[0], 0u, 2u, 4096u, true) && Same(h.lifetimes[1], 0u, 1u, 4096u, false) && Same(h.lifetimes[2], 2u, 2u, 4096u, false));
    CHECK(h.slotOf == Order({0u, 1u, 1u}) && h.totalBytes == 8192u);
    WRONG("history_ignored", h.slotOf == Order({0u, 1u, 1u}) && !h.lifetimes[0].loadsPreviousContents);
    const FramePlan one = PlanFrame({P("a", {W(0u)})}, {0u}, {}, {}, std::vector<VkDeviceSize>(2, 4096u));
    CHECK(one.used == std::vector<bool>({true, false}) && one.lifetimes.size() == 2u && one.slotOf == Order({0u, UINT32_MAX}));
    WRONG("lengths_from_lifetimes", one.used.size() == 1u && one.lifetimes.size() == 1u && one.slotOf.size() == 1u);
    const FramePlan empty = PlanFrame(Frame(), {}, {}, {}, kBytes);
    CHECK(empty.order.empty() && empty.used == std::vector<bool>(5, false) && empty.slotOf == Order(5, UINT32_MAX));
    CHECK(empty.slotBytes.empty() && empty.totalBytes == 0u);
}

TRACE(step9)
{
    std::vector<PassDescription> frame = Frame();                                   //~
    FramePlan plan = PlanFrame(frame, {3u, 4u}, {}, {}, std::vector<VkDeviceSize>(5, 65536u));   // Step 8's plan
    std::vector<std::string> ok = ValidateFrame(frame, plan, {3u, 4u}, {});   // ok: empty
    CHECK(ok.empty());
    plan.lifetimes[3].lastPass = 2u;   // Step 3's mistake, in the plan's own lives: the scene done at position 2
    plan.slotOf[4] = plan.slotOf[3];   // and the memory that frees given to the legend: slot 2
    std::vector<std::string> lines = ValidateFrame(frame, plan, {3u, 4u}, {});
    // lines[0]: "resources 3 and 4 share slot 2 and are both live in pass 'legend'"
    CHECK(lines == Lines({"resources 3 and 4 share slot 2 and are both live in pass 'legend'"}));
    WRONG("plans_lives", lines.empty());
    WRONG("overlap_strict", lines.empty());
    WRONG("pass_by_number", lines == Lines({"resources 3 and 4 share slot 2 and are both live in pass 'combine'"}));
}

// Step 9's table: each row a test's input.
TRACE(byhand_step9_table)
{
    const std::vector<PassDescription> f = Frame();
    const FramePlan base = PlanFrame(f, {3u, 4u}, {}, {}, kBytes);
    FramePlan s = base;
    s.slotOf.pop_back();
    CHECK(ValidateFrame(f, s, {3u, 4u}, {}) == Lines({"the plan has 4 resources' slots, used for 5"}));
    FramePlan l = base;
    l.lifetimes.pop_back();
    CHECK(ValidateFrame(f, l, {3u, 4u}, {}) == Lines({"the plan has 4 resources' lifetimes, used for 5"}));
    FramePlan far = base;
    far.order.push_back(9u);
    CHECK(ValidateFrame(f, far, {3u, 4u}, {}) == Lines({"the plan runs pass 9, the frame has 5"}));
    FramePlan seven = base;
    seven.slotOf[4] = 7u;
    CHECK(ValidateFrame(f, seven, {3u, 4u}, {}) == Lines({"resource 4 is in slot 7, the plan has 4"}));
    FramePlan small = base;
    small.slotBytes[2] = 32768u;
    CHECK(ValidateFrame(f, small, {3u, 4u}, {}) == Lines({"slot 2 holds 32768 bytes, resource 3 needs 65536"}));
    // reads
    const std::vector<PassDescription> use{P("use", {R(0u), W(1u)})};
    const FramePlan u = PlanFrame(use, {1u}, {}, {}, std::vector<VkDeviceSize>(2, 4096u));
    CHECK(ValidateFrame(use, u, {1u}, {}) == Lines({"pass 'use' reads resource 0, which no live pass before it writes"}));
    CHECK(ValidateFrame(use, u, {1u}, {0u}).empty());
    const std::vector<PassDescription> inPlace{P("filter", {R(0u), W(0u)}), P("out", {R(0u), W(1u)})};
    const FramePlan ip = PlanFrame(inPlace, {1u}, {}, {}, std::vector<VkDeviceSize>(2, 4096u));
    const Lines ipLines = ValidateFrame(inPlace, ip, {1u}, {});
    CHECK(ipLines == Lines({"pass 'filter' reads resource 0, which no live pass before it writes"}));
    WRONG("writes_before_reads", ipLines.empty());
    const std::vector<PassDescription> blend{P("blend", {RW(0u)}), P("out", {R(0u), W(1u)})};
    const FramePlan b = PlanFrame(blend, {1u}, {}, {}, std::vector<VkDeviceSize>(2, 4096u));
    CHECK(ValidateFrame(blend, b, {1u}, {}) == Lines({"pass 'blend' reads resource 0, which no live pass before it writes"}));
    // an output nobody writes
    const std::vector<PassDescription> a{P("a", {W(0u)})};
    const FramePlan ap = PlanFrame(a, {0u}, {}, {}, std::vector<VkDeviceSize>(2, 4096u));
    CHECK(ValidateFrame(a, ap, {0u, 1u}, {}) == Lines({"output 1 is written by no live pass"}));
    // history sharing, both numberings
    FramePlan q = PlanFrame(HistoryFrame(), {0u, 2u}, {}, {0u}, std::vector<VkDeviceSize>(3, 4096u));
    CHECK(q.slotOf[0] == 0u);
    q.slotOf[2] = q.slotOf[0];
    const Lines qLines = ValidateFrame(HistoryFrame(), q, {0u, 2u}, {0u});
    CHECK(qLines == Lines({"resources 0 and 2 share slot 0 and are both live in pass 'other'",
                           "history resource 0 shares slot 0 with resource 2: what it held last frame is lost"}));
    WRONG("history_before_pairs", qLines == Lines({"history resource 0 shares slot 0 with resource 2: what it held last frame is lost",
                                                   "resources 0 and 2 share slot 0 and are both live in pass 'other'"}));
    const std::vector<PassDescription> h2{P("reproject", {R(2u), W(1u)}), P("store", {R(1u), W(2u)}), P("other", {W(0u)})};
    FramePlan q2 = PlanFrame(h2, {2u, 0u}, {}, {2u}, std::vector<VkDeviceSize>(3, 4096u));
    CHECK(q2.slotOf[2] == 1u);
    q2.slotOf[0] = q2.slotOf[2];
    CHECK(ValidateFrame(h2, q2, {2u, 0u}, {2u}) == Lines({"resources 0 and 2 share slot 1 and are both live in pass 'other'",
                                                          "history resource 2 shares slot 1 with resource 0: what it held last frame is lost"}));
}

// Step 9's Deeper: what the check takes from the plan unchecked (renders/used98.out holds the same run).
TRACE(byhand_step9_trust)
{
    const std::vector<PassDescription> f = Frame();
    FramePlan p = PlanFrame(f, {3u, 4u}, {}, {}, kBytes);
    p.slotOf[4] = p.slotOf[3];
    CHECK(ValidateFrame(f, p, {3u, 4u}, {}).size() == 1u);
    p.used[4] = false;
    CHECK(ValidateFrame(f, p, {3u, 4u}, {}).empty());
    FramePlan t = PlanFrame(f, {3u, 4u}, {}, {}, kBytes);
    t.totalBytes = 1u;
    CHECK(ValidateFrame(f, t, {3u, 4u}, {}).empty());
}
