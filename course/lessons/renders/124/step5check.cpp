// Lesson 124, Step 5: what the plan's check says of the three plans measured there. No GPU is used.
// Built and run by step5check.sh, with the lesson's answer file; what it printed is step5check.out.
#include <RayTracing/HitRecordPlan.hpp>

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

using namespace FRG::RayTracing;

static void Say(const char* name, const HitRecordPlan& plan, const std::vector<InstanceHitRequest>& instances)
{
    std::printf("%s: ray types %u, offsets", name, plan.rayTypes);
    for (const uint32_t offset : plan.instanceOffsets) std::printf(" %u", offset);
    std::printf(", %u records\n", plan.recordCount);
    const std::vector<std::string> said = ValidateHitPlan(plan, instances);
    for (const std::string& sentence : said) std::printf("  ValidateHitPlan: %s\n", sentence.c_str());
    std::printf("  ValidateHitPlan: %zu sentences\n", said.size());
}

int main()
{
    // Three arrows, each a bottom level of two geometries (head, shaft), two ray types.
    const std::vector<InstanceHitRequest> shared(3, InstanceHitRequest{2u, 0u});
    const std::vector<InstanceHitRequest> own(3, InstanceHitRequest{2u, kUniqueBlock});
    Say("one shared block, planned by PlanHitRecords", PlanHitRecords(shared, 2u), shared);
    Say("blocks of their own, planned by PlanHitRecords", PlanHitRecords(own, 2u), own);
    // Step 5's wrong plan, made by hand: offsets planned for one ray type, over a table of 12 records.
    Say("offsets 0, 2 and 4 given by hand", HitRecordPlan{2u, {0u, 2u, 4u}, 12u}, own);
    return 0;
}
