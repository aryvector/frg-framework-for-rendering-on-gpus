// Lesson 124's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 124 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/RayTracing/HitRecordPlan.cpp), which is linked first, so the answer's
// definitions are what runs; the reference engine supplies the earlier lessons (HitRecordIndex, Lesson 123's, is
// constexpr in ShaderBindingTable.hpp). No GPU is used: every function of this lesson is arithmetic on its arguments.
#include <RayTracing/HitRecordPlan.hpp>
#include "trace_support.hpp"

#include <cstdint>
#include <string>
#include <vector>

using namespace FRG::RayTracing;

namespace
{
using V = std::vector<std::string>;
using U = std::vector<uint32_t>;
std::vector<InstanceHitRequest> Scene(std::initializer_list<uint32_t> geometryCounts)   // each kUniqueBlock
{
    std::vector<InstanceHitRequest> v;
    for (uint32_t g : geometryCounts) v.push_back(InstanceHitRequest{g, kUniqueBlock});
    return v;
}
} // namespace

// ---------------------------------------------------------------- Step 8: the plan and a record
TRACE(step8)
{
    std::vector<InstanceHitRequest> scene = {{2u, kUniqueBlock}, {1u, kUniqueBlock}, {3u, kUniqueBlock}};
    HitRecordPlan plan = PlanHitRecords(scene, 2u);   // plan: rayTypes 2, offsets 0, 4 and 6, recordCount 12
    CHECK(plan.rayTypes == 2u && plan.instanceOffsets == U({0u, 4u, 6u}) && plan.recordCount == 12u);
    WRONG("offset_after", plan.instanceOffsets == U({4u, 6u, 12u}) && plan.recordCount == 12u);
    uint32_t a = RecordFor(plan, 2u, 1u, 1u);         // a: 9 = 6 + 1 * 2 + 1
    CHECK(a == 9u && a == 6u + 1u * 2u + 1u);
    uint32_t b = RecordFor(plan, 3u, 0u, 0u);         // b: kNoRecord: the plan has no instance 3
    CHECK(b == kNoRecord && plan.instanceOffsets.size() == 3u);
}

TRACE(byhand_step8)
{
    // The table: sharing
    const std::vector<InstanceHitRequest> shared = {{2u, 7u}, {1u, kUniqueBlock}, {2u, 7u}, {2u, 7u}};
    const auto s = PlanHitRecords(shared, 2u);
    CHECK(s.instanceOffsets == U({0u, 4u, 0u, 0u}) && s.recordCount == 6u);
    // The table: three unshared instances of one geometry, one ray type
    const auto u = PlanHitRecords(Scene({1, 1, 1}), 1u);
    CHECK(u.instanceOffsets == U({0u, 1u, 2u}) && u.recordCount == 3u);
    WRONG("unique_as_key", u.instanceOffsets == U({0u, 0u, 0u}) && u.recordCount == 1u);
    // The table: ray types kept as given, 16 and 0
    const auto sixteen = PlanHitRecords(Scene({2}), 16u);
    CHECK(sixteen.rayTypes == 16u && sixteen.instanceOffsets == U({0u}) && sixteen.recordCount == 32u);
    const auto zero = PlanHitRecords(Scene({2}), 0u);
    CHECK(zero.rayTypes == 0u && zero.instanceOffsets == U({0u}) && zero.recordCount == 0u);
    // By hand 1: offset taken after the block, the trace's scene: offsets 4, 6 and 12
    // (checked in step8's WRONG line)
    // By hand 2: kUniqueBlock looked up like a key: the second row gives offsets 0, 0 and 0, and 1 record
    // (checked above)
    // By hand 3: the trace's plan, instance 1, ray type 1: record 5 = 4 + 0 * 2 + 1
    const auto plan = PlanHitRecords(Scene({2, 1, 3}), 2u);
    CHECK(RecordFor(plan, 1u, 0u, 1u) == 5u);
}

// ---------------------------------------------------------------- Step 9: the check
TRACE(step9)
{
    std::vector<InstanceHitRequest> arrows(3, InstanceHitRequest{2u, kUniqueBlock});   // three arrows, 2 geometries each
    HitRecordPlan good = PlanHitRecords(arrows, 2u);                 // offsets 0, 4 and 8; 12 records
    CHECK(good.instanceOffsets == U({0u, 4u, 8u}) && good.recordCount == 12u);
    std::vector<std::string> none = ValidateHitPlan(good, arrows);   // none: empty
    CHECK(none.empty());
    WRONG("touching", none == V({"instances 0 and 1: their records overlap", "instances 1 and 2: their records overlap"}));
    HitRecordPlan bad{2u, {0u, 2u, 4u}, 12u};                        // Step 5's offsets: blocks [0, 4), [2, 6) and [4, 8)
    std::vector<std::string> said = ValidateHitPlan(bad, arrows);
        // said: "instances 0 and 1: their records overlap", then "instances 1 and 2: their records overlap"
    CHECK(said == V({"instances 0 and 1: their records overlap", "instances 1 and 2: their records overlap"}));
}

TRACE(byhand_step9)
{
    const auto two = Scene({2});
    // Rows: ray types 0, 15, 16
    CHECK(ValidateHitPlan(PlanHitRecords(two, 0u), two) == V({"rayTypes is 0: every trace needs at least one ray type"}));
    CHECK(ValidateHitPlan(PlanHitRecords(two, 15u), two).empty());
    CHECK(ValidateHitPlan(PlanHitRecords(two, 16u), two) ==
          V({"16 ray types: only 4 bits of sbtRecordOffset and sbtRecordStride are used, so the stride 16 would be read as 0"}));
    // Row: a plan for another scene, said alone (instance 2's empty block is not said)
    CHECK(ValidateHitPlan(PlanHitRecords(Scene({1, 1}), 1u), Scene({1, 1, 0})) == V({"the plan has 2 offsets for 3 instances"}));
    // Row: no geometries
    const auto gap = Scene({1, 0, 1});
    CHECK(ValidateHitPlan(PlanHitRecords(gap, 1u), gap) == V({"instance 1 has no geometries"}));
    // Row: 24 bits, 16777215 fits
    const HitRecordPlan wide{1u, {(1u << 24) - 1u, 1u << 24}, (1u << 24) + 1u};
    CHECK(ValidateHitPlan(wide, Scene({1, 1})) ==
          V({"instance 1: offset 16777216 does not fit the 24-bit instanceShaderBindingTableRecordOffset"}));
    // Row: past the table, and the same with 10 records
    const auto twoThree = Scene({2, 3});
    CHECK(ValidateHitPlan(HitRecordPlan{2u, {0u, 4u}, 9u}, twoThree) ==
          V({"instance 1: records 4 to 9 run past the table's 9 records"}));
    CHECK(ValidateHitPlan(HitRecordPlan{2u, {0u, 4u}, 10u}, twoThree).empty());
    // Row: 2^31 geometries, two ray types, 4 records
    const auto huge = Scene({0x80000000u});
    const auto hugeSaid = ValidateHitPlan(HitRecordPlan{2u, {0u}, 4u}, huge);
    CHECK(hugeSaid == V({"instance 0: records 0 to 4294967295 run past the table's 4 records"}));
    WRONG("end32", hugeSaid.empty());   // By hand 2: worked in 32 bits, the end is 0 and nothing is said
    // Row: a sharer's count
    const std::vector<InstanceHitRequest> fewer = {{2u, 7u}, {1u, kUniqueBlock}, {1u, 7u}};
    CHECK(ValidateHitPlan(PlanHitRecords(fewer, 2u), fewer) == V({"instance 2 shares key 7 with 2 geometries but has 1"}));
    // Row: a sharer's offset, plan made by hand
    const std::vector<InstanceHitRequest> pair = {{2u, 7u}, {2u, 7u}};
    CHECK(ValidateHitPlan(HitRecordPlan{2u, {0u, 4u}, 8u}, pair) == V({"instance 1 shares key 7 at offset 4, not the key's 0"}));
    // Row: copies sharing on purpose
    const std::vector<InstanceHitRequest> shared = {{2u, 7u}, {1u, kUniqueBlock}, {2u, 7u}, {2u, 7u}};
    CHECK(ValidateHitPlan(PlanHitRecords(shared, 2u), shared).empty());
    // By hand 1: the six faults
    const std::vector<InstanceHitRequest> six = {{2u, 5u}, {0u, kUniqueBlock}, {3u, 5u}, {1u, kUniqueBlock}};
    const auto p = ValidateHitPlan(HitRecordPlan{17u, {0u, 1u, 0u, 20u}, 50u}, six);
    CHECK(p == V({"17 ray types: only 4 bits of sbtRecordOffset and sbtRecordStride are used, so the stride 17 would be read as 1",
                  "instance 1 has no geometries", "instance 2: records 0 to 50 run past the table's 50 records",
                  "instance 2 shares key 5 with 2 geometries but has 3", "instances 0 and 3: their records overlap",
                  "instances 2 and 3: their records overlap"}));
    // By hand 3: touching taken to meet: checked in step9's WRONG line
}

// ---------------------------------------------------------------- Step 10: the hit list
TRACE(step10)
{
    std::vector<InstanceHitRequest> scene = {{2u, 4u}, {1u, kUniqueBlock}, {2u, 4u}};   // the first and third share key 4
    HitRecordPlan plan = PlanHitRecords(scene, 2u);   // offsets 0, 4 and 0; 6 records
    CHECK(plan.instanceOffsets == U({0u, 4u, 0u}) && plan.recordCount == 6u);
    std::vector<uint32_t> asked;                      // the instance of each question, in order
    auto groupOf = [&](uint32_t i, uint32_t g, uint32_t r) {
        asked.push_back(i);
        return r == 1u ? 9u : 10u * i + g;            // ray type 1: group 9; ray type 0: 10 * instance + geometry
    };
    std::vector<uint32_t> groups = HitGroupsFor(plan, scene, groupOf);
        // groups: 0, 9, 1, 9, 10, 9
        // asked: 0, 0, 0, 0, 1, 1: instance 2 shares instance 0's block, and is never asked
    CHECK(groups == U({0u, 9u, 1u, 9u, 10u, 9u}));
    CHECK(asked == U({0u, 0u, 0u, 0u, 1u, 1u}));
    WRONG("asked_again", asked == U({0u, 0u, 0u, 0u, 1u, 1u, 2u, 2u, 2u, 2u}) && groups == U({20u, 9u, 21u, 9u, 10u, 9u}));
}

TRACE(byhand_step10)
{
    std::vector<uint32_t> asked;
    auto five = [&](uint32_t i, uint32_t, uint32_t) { asked.push_back(i); return 5u; };
    // Row: a plan made by hand, instance 1's record 1 past a list of 1
    const auto past = HitGroupsFor(HitRecordPlan{1u, {0u, 1u}, 1u}, Scene({1, 1}), five);
    CHECK(past == U({5u}) && asked == U({0u}));
    // Row: record 1 reached by nobody keeps 0
    asked.clear();
    const auto gap = HitGroupsFor(HitRecordPlan{1u, {0u, 2u}, 3u}, Scene({1, 1}), five);
    CHECK(gap == U({5u, 0u, 5u}) && asked == U({0u, 1u}));
}
