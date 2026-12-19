// Lesson 94's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 94 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/FrameGraph/RenderTargets.cpp), which is linked first, so the answer's
// definitions are what runs. No trace needs a GPU: the GPU's own numbers are in make.out (measure94.cpp).
#include <FrameGraph/RenderTargets.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numeric>
#include <string>
#include <vector>

using namespace FRG::FrameGraph;

namespace
{
using Lines = std::vector<std::string>;
using Slots = std::vector<uint32_t>;
TargetSize Rel(float scale, TargetSize::Rounding r)
{
    TargetSize s;
    s.scale = scale;
    s.rounding = r;
    return s;
}
bool Is(VkExtent2D e, uint32_t w, uint32_t h) { return e.width == w && e.height == h; }
TargetLifetime Life(uint32_t first, uint32_t last, VkDeviceSize bytes, bool loads = false)
{
    TargetLifetime t;
    t.firstPass = first;
    t.lastPass = last;
    t.bytes = bytes;
    t.loadsPreviousContents = loads;
    return t;
}
// Step 4's frame: make.out 46-51, as the test's Deferred()
std::vector<TargetLifetime> Deferred()
{
    return {Life(0u, 1u, 8294400u),  Life(0u, 1u, 16588800u), Life(0u, 3u, 8294400u),
            Life(1u, 2u, 518400u),   Life(2u, 3u, 16588800u), Life(3u, 3u, 16588800u, true)};
}
} // namespace

// Step 1's table and Step 2's and Step 9's sums: arithmetic.
TRACE(byhand_arith)
{
    CHECK(1920u * 1080u * 4u == 8294400u);
    CHECK(127u + 127u - 1u == 253u && 127u * 127u - 95u * 95u == 7104u && 127u - 95u == 32u);
    CHECK(16588800ull + 16588800ull + 8294400ull + 518400ull + 16588800ull == 58579200ull);
    CHECK(8294400ull + 16588800ull + 8294400ull + 518400ull + 16588800ull + 16588800ull == 66873600ull);
    CHECK(58579200ull - 50284800ull == 8294400ull);
}

TRACE(step7)
{
    TargetSize half;                                     // half: relative to the output, scale 1, rounding Up
    CHECK(half.mode == TargetSize::Mode::RelativeToOutput && half.scale == 1.0f && half.rounding == TargetSize::Rounding::Up);
    half.scale = 0.5f;                                   // half: half the output on each axis
    VkExtent2D up = ResolveExtent(half, {127u, 40u});    // up: 64 by 20: 63.5 rounded up, and 20
    CHECK(Is(up, 64u, 20u));
    half.rounding = TargetSize::Rounding::Down;          // half: rounding Down
    VkExtent2D down = ResolveExtent(half, {127u, 40u});  // down: 63 by 20: Step 2's target, a texel short
    CHECK(Is(down, 63u, 20u));
    TargetSize shadow;
    shadow.mode = TargetSize::Mode::Absolute;            // shadow: its own size, whatever the output
    shadow.width = 2048u;                                // shadow: 2048 wide
    shadow.height = 1024u;                               // shadow: 1024 high
    VkExtent2D s = ResolveExtent(shadow, {640u, 480u});  // s: 2048 by 1024
    CHECK(Is(s, 2048u, 1024u));
}

TRACE(step7b)
{
    TargetSize shadow;                                   //~
    shadow.mode = TargetSize::Mode::Absolute;            //~
    shadow.width = 2048u;                                //~
    shadow.height = 1024u;                               //~
    TargetSize half;
    half.scale = 0.5f;                                   // half: half the output, rounding Up
    CHECK(half.rounding == TargetSize::Rounding::Up);
    TargetSize full;                                     // full: the output's own size
    CHECK(Is(ResolveExtent(full, {128u, 130u}), 128u, 130u));
    std::vector<TargetSize> sizes = {half, full, shadow};                             // targets 0, 1 and 2
    std::vector<uint32_t> a = TargetsToRecreate(sizes, {127u, 127u}, {128u, 128u});   // a: 1: half is 64 both times
    CHECK(a == Slots({1u}) && Is(ResolveExtent(half, {127u, 127u}), 64u, 64u) && Is(ResolveExtent(half, {128u, 128u}), 64u, 64u));
    std::vector<uint32_t> b = TargetsToRecreate(sizes, {128u, 128u}, {130u, 130u});   // b: 0, 1: half goes 64 to 65
    CHECK(b == Slots({0u, 1u}) && Is(ResolveExtent(half, {130u, 130u}), 65u, 65u));
    std::vector<uint32_t> c = TargetsToRecreate(sizes, {128u, 128u}, {128u, 130u});   // c: 0, 1: the heights change
    CHECK(c == Slots({0u, 1u}));
    WRONG("width_only", c.empty());
    CHECK(TargetsToRecreate(sizes, {128u, 128u}, {128u, 128u}).empty());
    CHECK(TargetsToRecreate({shadow}, {1u, 1u}, {4000u, 3000u}).empty());
}

// Step 7: the reminder, the further cases, the VUID reason, By hand.
TRACE(byhand_step7)
{
    using R = TargetSize::Rounding;
    CHECK(std::ceil(2.25f) == 3.0f && std::floor(2.25f) == 2.0f && uint32_t(3.0f) == 3u);
    CHECK(Is(ResolveExtent(Rel(0.5f, R::Up), {128u, 128u}), 64u, 64u));
    CHECK(Is(ResolveExtent(Rel(0.5f, R::Down), {128u, 128u}), 64u, 64u));
    const VkExtent2D q = ResolveExtent(Rel(0.25f, R::Up), {125u, 125u});
    CHECK(Is(q, 32u, 32u) && 125.0f * 0.25f == 31.25f);
    WRONG("up_as_round", q.width == 31u && ResolveExtent(Rel(0.5f, R::Up), {127u, 127u}).width == 64u);
    CHECK(Is(ResolveExtent(Rel(0.25f, R::Down), {125u, 125u}), 31u, 31u));
    const VkExtent2D t = ResolveExtent(Rel(0.1f, R::Up), {1920u, 1080u});
    CHECK(Is(t, 192u, 108u));
    WRONG("in_double", t.width == 193u);
    CHECK(ResolveExtent(Rel(1.0f / 3.0f, R::Up), {1920u, 1080u}).width == 640u);
    CHECK(double(1.0f / 3.0f) != 1.0 / 3.0 && 1920.0f * (1.0f / 3.0f) == 640.0f);   // not exact, yet 640.0 in float
    CHECK(Is(ResolveExtent(Rel(0.01f, R::Down), {50u, 1u}), 1u, 1u));
    CHECK(std::floor(50.0f * 0.01f) == 0.0f && std::floor(1.0f * 0.01f) == 0.0f);
    // By hand 1: the arithmetic in double and in float
    const double d = 1920.0 * double(0.1f);
    CHECK(d > 192.0000028 && d < 192.000003 && std::ceil(d) == 193.0 && 1920.0f * 0.1f == 192.0f);
    CHECK(double(0.1f) > 0.10000000149 && double(0.1f) < 0.1000000015);
    // By hand 2: std::round takes 63.5 away from 0, and 31.25 to 31
    CHECK(std::round(63.5f) == 64.0f && std::round(31.25f) == 31.0f);
}

TRACE(step8)
{
    VkImageUsageFlags drawn = RequiredUsage({TargetUse::ColourWrite, TargetUse::Sampled});
                                                         // drawn: COLOR_ATTACHMENT | SAMPLED: Step 3's target, made right
    CHECK(drawn == (VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT));
    VkImageUsageFlags none = RequiredUsage({});          // none: 0
    CHECK(none == 0u);
    std::vector<std::string> both = ValidateUses({TargetUse::ColourWrite, TargetUse::DepthWrite});
                // both: "written as both a colour and a depth attachment: a format is one or the other"
    CHECK(both == Lines({"written as both a colour and a depth attachment: a format is one or the other"}));
}

// Step 8: the table, the further cases, By hand, the reminder.
TRACE(byhand_step8)
{
    CHECK(RequiredUsage({TargetUse::ColourWrite}) == VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
    CHECK(RequiredUsage({TargetUse::DepthWrite}) == VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);
    CHECK(RequiredUsage({TargetUse::Sampled}) == VK_IMAGE_USAGE_SAMPLED_BIT);
    CHECK(RequiredUsage({TargetUse::Storage}) == VK_IMAGE_USAGE_STORAGE_BIT);
    CHECK(RequiredUsage({TargetUse::CopySource}) == VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
    const VkImageUsageFlags twice = RequiredUsage({TargetUse::Storage, TargetUse::Storage});
    CHECK(twice == VK_IMAGE_USAGE_STORAGE_BIT);
    WRONG("plus_storage", twice == 16u && twice == VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
    CHECK(VK_IMAGE_USAGE_STORAGE_BIT == 8u && VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT == 16u);
    CHECK(RequiredUsage({TargetUse::DepthWrite, TargetUse::Sampled, TargetUse::CopySource}) ==
          (VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT));
    CHECK(ValidateUses({}) == Lines({"no use: an image's usage cannot be 0"}));
    CHECK(ValidateUses({TargetUse::ColourWrite, TargetUse::Sampled}).empty());
    const std::vector<int> v = {3, 5};
    CHECK(std::find(v.begin(), v.end(), 5) != v.end() && std::find(v.begin(), v.end(), 4) == v.end());
}

TRACE(step9)
{
    std::vector<TargetLifetime> frame = {
        {.firstPass = 0u, .lastPass = 1u, .bytes = 100u},   // target 0: passes 0 to 1
        {.firstPass = 2u, .lastPass = 3u, .bytes = 300u},   // target 1: passes 2 to 3
    };
    CHECK(frame[0].firstPass == 0u && frame[0].lastPass == 1u && frame[1].firstPass == 2u && frame[1].lastPass == 3u);
    CHECK(!frame[0].loadsPreviousContents && !frame[1].loadsPreviousContents);
    AliasPlan p = PlanAliases(frame);   // p.slotOf: 0, 0; p.slotBytes: 300; p.totalBytes: 300
    CHECK(p.slotOf == Slots({0u, 0u}) && p.slotBytes == std::vector<VkDeviceSize>({300u}) && p.totalBytes == 300u);
}

// Step 9: Step 4's frame row by row, the further cases, the reminder, By hand.
TRACE(byhand_step9)
{
    for (size_t n = 1; n <= 6; ++n)   // the table, a row at a time: the first n targets placed
    {
        const std::vector<TargetLifetime> all = Deferred();
        const AliasPlan p = PlanAliases(std::vector<TargetLifetime>(all.begin(), all.begin() + n));
        const Slots want[] = {{0u}, {0u, 1u}, {0u, 1u, 2u}, {0u, 1u, 2u, 3u}, {0u, 1u, 2u, 3u, 0u}, {0u, 1u, 2u, 3u, 0u, 4u}};
        CHECK(p.slotOf == want[n - 1]);
    }
    const AliasPlan d = PlanAliases(Deferred());
    CHECK(d.slotBytes == std::vector<VkDeviceSize>({16588800u, 16588800u, 8294400u, 518400u, 16588800u}));
    CHECK(d.totalBytes == 58579200u);
    std::vector<TargetLifetime> resized = Deferred();   // Step 9's why: other sizes, the same lives
    for (size_t i = 0; i < resized.size(); ++i)
        resized[i].bytes = 1000u * (resized.size() - i);
    CHECK(PlanAliases(resized).slotOf == d.slotOf);
    WRONG("last_free", d.slotOf == Slots({0u, 1u, 2u, 3u, 1u, 4u}) && d.totalBytes == 50284800u &&
                           ValidateAliases(Deferred(), d).empty());
    // further cases
    const AliasPlan r1 = PlanAliases({Life(0u, 2u, 100u), Life(2u, 3u, 100u)});
    CHECK(r1.slotOf == Slots({0u, 1u}));
    WRONG("same_pass", r1.slotOf == Slots({0u, 0u}));
    const AliasPlan r2 = PlanAliases({Life(0u, 0u, 100u, true), Life(1u, 1u, 100u), Life(2u, 2u, 100u)});
    CHECK(r2.slotOf == Slots({0u, 1u, 1u}) && r2.slotBytes.size() == 2u);
    const AliasPlan r3 = PlanAliases({Life(2u, 3u, 100u), Life(0u, 1u, 100u)});
    CHECK(r3.slotOf == Slots({0u, 0u}));
    WRONG("no_sort", r3.slotOf == Slots({0u, 1u}));
    const AliasPlan r4 = PlanAliases({Life(2u, 2u, 50u), Life(0u, 2u, 100u), Life(0u, 1u, 100u)});
    CHECK(r4.slotOf == Slots({1u, 0u, 1u}));
    WRONG("slot_by_place", r4.slotOf == Slots({0u, 1u, 1u}));
    // the reminder
    std::vector<uint32_t> o(3);
    std::iota(o.begin(), o.end(), 0u);
    CHECK(o == Slots({0u, 1u, 2u}));
    std::vector<std::string> w = {"bb", "a", "cc"};
    std::stable_sort(w.begin(), w.end(), [](const std::string& a, const std::string& b) { return a.size() < b.size(); });
    CHECK(w == Lines({"a", "bb", "cc"}));
}

TRACE(step10)
{
    std::vector<TargetLifetime> frame = {
        {.firstPass = 0u, .lastPass = 1u, .bytes = 100u},   // target 0: passes 0 to 1
        {.firstPass = 1u, .lastPass = 2u, .bytes = 100u},   // target 1: passes 1 to 2
    };
    AliasPlan p = PlanAliases(frame);                          // p.slotOf: 0, 1; two slots of 100; total 200
    CHECK(p.slotOf == Slots({0u, 1u}) && p.slotBytes == std::vector<VkDeviceSize>({100u, 100u}) && p.totalBytes == 200u);
    std::vector<std::string> safe = ValidateAliases(frame, p); // safe: empty
    CHECK(safe.empty());
    p.slotOf[1] = 0u;                                          // p: both targets in slot 0
    CHECK(p.slotOf == Slots({0u, 0u}));
    std::vector<std::string> bad = ValidateAliases(frame, p);
                        // bad: "targets 0 and 1 share slot 0 and are both live in pass 1"
    CHECK(bad == Lines({"targets 0 and 1 share slot 0 and are both live in pass 1"}));
}

// Step 10: the further cases, By hand, the reminder.
TRACE(byhand_step10)
{
    const std::vector<TargetLifetime> t = Deferred();
    CHECK(ValidateAliases(t, PlanAliases(t)).empty());
    AliasPlan a = PlanAliases(t);
    a.slotOf.pop_back();
    CHECK(ValidateAliases(t, a) == Lines({"the plan places 5 targets, the frame has 6"}));
    AliasPlan b = PlanAliases(t);
    b.slotOf[2] = 7u;
    CHECK(ValidateAliases(t, b) == Lines({"target 2 is in slot 7, the plan has 5"}));
    CHECK(t[2].firstPass == 0u && t[2].lastPass == 3u);   // the depth, beside the other five in passes 0 to 3
    uint32_t meet = 0u;
    for (size_t i = 0; i < t.size(); ++i)
        if (i != 2u && std::max(t[i].firstPass, t[2].firstPass) <= std::min(t[i].lastPass, t[2].lastPass))
            ++meet;
    CHECK(meet == 5u);
    b.slotOf[2] = 5u;
    CHECK(ValidateAliases(t, b) == Lines({"target 2 is in slot 5, the plan has 5"}) && b.slotBytes.size() == 5u);
    AliasPlan c = PlanAliases(t);
    c.slotBytes[0] = 8294400u;
    CHECK(ValidateAliases(t, c) == Lines({"slot 0 holds 8294400 bytes, target 4 needs 16588800",
                                          "the plan's total is 58579200 bytes, its slots add to 50284800"}));
    AliasPlan e = PlanAliases(t);
    e.slotOf[3] = 0u;
    const Lines occl = ValidateAliases(t, e);
    CHECK(occl == Lines({"targets 0 and 3 share slot 0 and are both live in pass 1",
                         "targets 3 and 4 share slot 0 and are both live in pass 2"}));
    WRONG("overlap_lt", occl.empty());
    AliasPlan f = PlanAliases(t);
    f.slotOf[5] = 0u;
    CHECK(ValidateAliases(t, f) == Lines({"targets 4 and 5 share slot 0 and are both live in pass 3",
                                          "target 5 loads what it held last frame, and slot 0 holds target 0 too",
                                          "target 5 loads what it held last frame, and slot 0 holds target 4 too"}));
    CHECK(std::max(1u, 2u) == 2u && std::min(1u, 2u) == 1u && std::to_string(7u) == "7");
}
