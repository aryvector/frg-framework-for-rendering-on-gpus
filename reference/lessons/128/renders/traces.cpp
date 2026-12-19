// Lesson 128's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 128 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/RayTracing/HybridFrame.cpp), which is linked first, so the answer's
// definitions are what runs. Nothing here needs a GPU: the four functions are arithmetic on steps and masks.
#include <RayTracing/HybridFrame.hpp>
#include "trace_support.hpp"

#include <string>
#include <vector>

using namespace FRG::RayTracing;

namespace
{
constexpr VkPipelineStageFlags2 kBuild = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;
constexpr VkPipelineStageFlags2 kFrag = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
constexpr VkPipelineStageFlags2 kComp = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
constexpr VkPipelineStageFlags2 kRt = VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR;
constexpr VkPipelineStageFlags2 kCopy = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
constexpr VkAccessFlags2 kAsRead = VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR;
constexpr VkAccessFlags2 kAsWrite = VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
constexpr VkAccessFlags2 kShaderRead = VK_ACCESS_2_SHADER_READ_BIT;
constexpr VkAccessFlags2 kCopyWrite = VK_ACCESS_2_TRANSFER_WRITE_BIT;
using S = HybridStep;
bool Is(const SyncScope& s, VkPipelineStageFlags2 stage, VkAccessFlags2 access) { return s.stage == stage && s.access == access; }
bool Is(const HybridBarrier& b, uint32_t before, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da)
{
    return b.beforeStep == before && Is(b.src, ss, sa) && Is(b.dst, ds, da);
}
const std::vector<HybridStep> kTwoFrames = {S::WriteInstances, S::BuildTlas, S::TraceFromFragment, S::TraceFromCompute,
                                            S::WriteInstances, S::BuildTlas, S::TraceFromFragment, S::TraceFromCompute};
} // namespace

// ---- Step 1: Vulkan's header gives TRANSFER and ALL_TRANSFER one bit
TRACE(byhand_step1)
{
    CHECK(VK_PIPELINE_STAGE_2_TRANSFER_BIT == VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT);
    CHECK((VK_PIPELINE_STAGE_2_TRANSFER_BIT & VK_PIPELINE_STAGE_2_COPY_BIT) == 0u);   // COPY is a bit of its own
}

// ---- Step 3: the plan's five barriers, as renders/measure128.cpp writes them out (its Plan())
TRACE(byhand_step3)
{
    const std::vector<HybridBarrier> plan = PlanHybridBarriers(kTwoFrames);
    CHECK(plan.size() == 5u);
    CHECK(Is(plan[0], 1u, kCopy, kCopyWrite, kBuild, kShaderRead));
    CHECK(Is(plan[1], 2u, kBuild, kAsWrite, kFrag | kComp, kAsRead));
    CHECK(Is(plan[2], 4u, kBuild | kCopy, kCopyWrite, kCopy, kCopyWrite));
    CHECK(Is(plan[3], 5u, kBuild | kCopy | kFrag | kComp, kAsWrite | kCopyWrite, kBuild, kAsWrite | kShaderRead));
    CHECK(Is(plan[4], 6u, kBuild, kAsWrite, kFrag | kComp, kAsRead));
}

// ---- Step 8
TRACE(step8)
{
    SyncScope a = ReadScope(HybridStep::BuildTlas, AsResource::Instances);        // a: BUILD, SHADER_READ
    CHECK(Is(a, kBuild, kShaderRead));
    SyncScope b = ReadScope(HybridStep::BuildTlas, AsResource::Blas);             // b: BUILD, AS_READ
    CHECK(Is(b, kBuild, kAsRead));
    SyncScope c = ReadScope(HybridStep::TraceFromFragment, AsResource::Tlas);     // c: FRAGMENT_SHADER, AS_READ
    CHECK(Is(c, kFrag, kAsRead));
    SyncScope d = WriteScope(HybridStep::WriteInstances, AsResource::Instances);  // d: TRANSFER, TRANSFER_WRITE
    CHECK(Is(d, kCopy, kCopyWrite));
    SyncScope e = WriteScope(HybridStep::TraceFromFragment, AsResource::Tlas);    // e: stage 0, access 0
    CHECK(Is(e, 0u, 0u));
}

TRACE(byhand_step8)
{
    // the figure's rows, every pair
    CHECK(Is(ReadScope(S::BuildTlas, AsResource::Tlas), 0u, 0u));
    CHECK(Is(WriteScope(S::BuildTlas, AsResource::Tlas), kBuild, kAsWrite));
    CHECK(Is(WriteScope(S::BuildBlas, AsResource::Blas), kBuild, kAsWrite));
    CHECK(Is(WriteScope(S::BuildBlas, AsResource::Tlas), 0u, 0u));
    CHECK(Is(ReadScope(S::BuildBlas, AsResource::Blas), 0u, 0u));
    CHECK(Is(ReadScope(S::WriteInstances, AsResource::Tlas), 0u, 0u));
    CHECK(Is(ReadScope(S::TraceFromCompute, AsResource::Blas), kComp, kAsRead));
    CHECK(Is(ReadScope(S::TraceFromPipeline, AsResource::Tlas), kRt, kAsRead));
    CHECK(Is(ReadScope(S::TraceFromPipeline, AsResource::Instances), 0u, 0u));
    CHECK(Is(WriteScope(S::TraceFromCompute, AsResource::Tlas), 0u, 0u));
    // By hand 1: an update reads all three and writes the top level
    CHECK(Is(ReadScope(S::UpdateTlas, AsResource::Instances), kBuild, kShaderRead));
    CHECK(Is(ReadScope(S::UpdateTlas, AsResource::Blas), kBuild, kAsRead));
    CHECK(Is(ReadScope(S::UpdateTlas, AsResource::Tlas), kBuild, kAsRead));
    CHECK(Is(WriteScope(S::UpdateTlas, AsResource::Tlas), kBuild, kAsWrite));
    CHECK(Is(WriteScope(S::UpdateTlas, AsResource::Blas), 0u, 0u));
    // By hand 2: the fragment trace given the compute stage: Step 3's B2 names COMPUTE_SHADER alone
    const std::vector<HybridBarrier> plan = PlanHybridBarriers(kTwoFrames);
    CHECK(plan.size() == 5u && plan[1].dst.stage == (kFrag | kComp));
    WRONG("frag_as_compute", ReadScope(S::TraceFromFragment, AsResource::Tlas).stage == kComp);
    WRONG("frag_as_compute", plan.size() == 5u && plan[1].dst.stage == kComp && plan[4].dst.stage == kComp);
    WRONG("frag_as_compute", ValidateHybridBarriers(kTwoFrames, plan).empty());
}

// ---- Step 9
TRACE(step9)
{
    std::vector<HybridStep> frame = {HybridStep::WriteInstances, HybridStep::BuildBlas, HybridStep::BuildTlas,
                                     HybridStep::TraceFromFragment};
    std::vector<HybridBarrier> plan = PlanHybridBarriers(frame);
    // plan: 2 barriers
    // plan[0]: beforeStep 2; src TRANSFER|BUILD, TRANSFER_WRITE|AS_WRITE; dst BUILD, SHADER_READ|AS_READ
    // plan[1]: beforeStep 3; src BUILD, AS_WRITE; dst FRAGMENT_SHADER, AS_READ
    CHECK(plan.size() == 2u);
    CHECK(Is(plan[0], 2u, kCopy | kBuild, kCopyWrite | kAsWrite, kBuild, kShaderRead | kAsRead));
    CHECK(Is(plan[1], 3u, kBuild, kAsWrite, kFrag, kAsRead));
    WRONG("other_order", plan.size() == 2u && plan[0].dst.stage == (kBuild | kFrag) && plan[0].dst.access == (kShaderRead | kAsRead));
}

TRACE(byhand_step9)
{
    // the table's rows
    const auto shared = PlanHybridBarriers({S::BuildTlas, S::TraceFromFragment, S::TraceFromCompute});
    CHECK(shared.size() == 1u && Is(shared[0], 1u, kBuild, kAsWrite, kFrag | kComp, kAsRead));
    WRONG("every_reader", shared.size() == 2u && shared[0].beforeStep == 1u && shared[1].beforeStep == 2u);
    const auto twice = PlanHybridBarriers({S::BuildTlas, S::TraceFromCompute, S::TraceFromCompute});
    CHECK(twice.size() == 1u && Is(twice[0], 1u, kBuild, kAsWrite, kComp, kAsRead));
    const auto update = PlanHybridBarriers({S::BuildTlas, S::TraceFromPipeline, S::UpdateTlas});
    CHECK(update.size() == 2u);
    CHECK(Is(update[0], 1u, kBuild, kAsWrite, kRt | kBuild, kAsRead));
    CHECK(Is(update[1], 2u, kRt | kBuild, kAsWrite, kBuild, kAsWrite));
    const std::vector<HybridStep> three = {S::BuildTlas, S::TraceFromFragment, S::BuildTlas, S::TraceFromCompute, S::BuildTlas};
    const auto threePlan = PlanHybridBarriers(three);
    CHECK(threePlan.size() == 4u);
    CHECK(Is(threePlan[1], 2u, kBuild | kFrag, kAsWrite, kBuild, kAsWrite));
    CHECK(Is(threePlan[3], 4u, kBuild | kComp, kAsWrite, kBuild, kAsWrite));
    WRONG("readers_kept", threePlan.size() == 4u && threePlan[3].src.stage == (kBuild | kFrag | kComp));
    CHECK(PlanHybridBarriers({S::BuildBlas, S::WriteInstances}).empty());   // first writes, nothing read: no barrier
}

// ---- Step 10
TRACE(step10)
{
    std::vector<HybridStep> steps = {HybridStep::BuildTlas, HybridStep::TraceFromFragment};
    std::vector<HybridBarrier> plan = PlanHybridBarriers(steps);   // plan: 1 barrier, before step 1: BUILD, AS_WRITE to FRAGMENT_SHADER, AS_READ
    CHECK(plan.size() == 1u && Is(plan[0], 1u, kBuild, kAsWrite, kFrag, kAsRead));
    std::vector<std::string> said = ValidateHybridBarriers(steps, plan);   // said: empty: the plan covers the one hazard
    CHECK(said.empty());
    said = ValidateHybridBarriers(steps, {});
    // said: "step 1 (TraceFromFragment) reads the top level after step 0 (BuildTlas), with no barrier between them"
    CHECK(said.size() == 1u && said[0] == "step 1 (TraceFromFragment) reads the top level after step 0 (BuildTlas), with no barrier between them");
    plan[0].dst.stage = VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR;   // plan[0]: BUILD, AS_WRITE to RAY_TRACING_SHADER, AS_READ
    said = ValidateHybridBarriers(steps, plan);
    // said: "step 1 (TraceFromFragment) reads the top level after step 0 (BuildTlas): it runs in FRAGMENT_SHADER, which
    //        no barrier between them names"
    CHECK(said.size() == 1u && said[0] == "step 1 (TraceFromFragment) reads the top level after step 0 (BuildTlas): it runs in FRAGMENT_SHADER, which no barrier between them names");
    plan[0].dst.stage = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
    plan[0].dst.access = VK_ACCESS_2_SHADER_READ_BIT;                      // plan[0]: BUILD, AS_WRITE to FRAGMENT_SHADER, SHADER_READ
    said = ValidateHybridBarriers(steps, plan);
    // said: "step 1 (TraceFromFragment) reads the top level after step 0 (BuildTlas): the barrier has the stages but not
    //        the access, ACCELERATION_STRUCTURE_WRITE to ACCELERATION_STRUCTURE_READ"
    CHECK(said.size() == 1u && said[0] == "step 1 (TraceFromFragment) reads the top level after step 0 (BuildTlas): the barrier has the stages but not the access, ACCELERATION_STRUCTURE_WRITE to ACCELERATION_STRUCTURE_READ");
}

TRACE(byhand_step10)
{
    const auto B = [](uint32_t before, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da) {
        return HybridBarrier{before, SyncScope{ss, sa}, SyncScope{ds, da}};
    };
    // the table's rows
    const auto waits = ValidateHybridBarriers({S::BuildTlas, S::TraceFromPipeline, S::UpdateTlas},
                                              {B(1u, kBuild, kAsWrite, kRt | kBuild, kAsRead), B(2u, kBuild, kAsWrite, kBuild, kAsWrite)});
    CHECK(waits.size() == 1u && waits[0] == "step 2 (UpdateTlas) rewrites the top level after step 1 (TraceFromPipeline), but no barrier between them waits for RAY_TRACING_SHADER");
    const auto copies = ValidateHybridBarriers({S::WriteInstances, S::WriteInstances}, {B(1u, kCopy, 0u, kCopy, 0u)});
    CHECK(copies.size() == 1u && copies[0] == "step 1 (WriteInstances) rewrites the instance buffer after step 0 (WriteInstances): the barrier has the stages but not the access, TRANSFER_WRITE to TRANSFER_WRITE");
    const auto structure = ValidateHybridBarriers({S::WriteInstances, S::BuildTlas}, {B(1u, kCopy, kCopyWrite, kBuild, kAsRead)});
    CHECK(structure.size() == 1u && structure[0] == "step 1 (BuildTlas) reads the instance buffer after step 0 (WriteInstances): the barrier has the stages but not the access, TRANSFER_WRITE to SHADER_READ");
    const auto source = ValidateHybridBarriers({S::BuildTlas, S::TraceFromCompute}, {B(1u, kBuild, kAsRead, kComp, kAsRead)});
    CHECK(source.size() == 1u && source[0] == "step 1 (TraceFromCompute) reads the top level after step 0 (BuildTlas): the barrier has the stages but not the access, ACCELERATION_STRUCTURE_WRITE to ACCELERATION_STRUCTURE_READ");
    const std::vector<HybridStep> three = {S::BuildTlas, S::TraceFromFragment, S::BuildTlas, S::TraceFromCompute, S::BuildTlas};
    const auto six = ValidateHybridBarriers(three, {});
    CHECK(six.size() == 6u);
    CHECK(six[4] == "step 4 (BuildTlas) rewrites the top level after step 3 (TraceFromCompute), with no barrier between them");
    CHECK(six[5] == "step 4 (BuildTlas) rewrites the top level after step 2 (BuildTlas), with no barrier between them");
    WRONG("readers_kept_check", ValidateHybridBarriers(three, {}).size() == 7u);
    const auto eleven = ValidateHybridBarriers(kTwoFrames, {});
    CHECK(eleven.size() == 11u);
    CHECK(eleven[3] == "step 4 (WriteInstances) rewrites the instance buffer after step 1 (BuildTlas), with no barrier between them");
    CHECK(eleven[4] == "step 4 (WriteInstances) rewrites the instance buffer after step 0 (WriteInstances), with no barrier between them");
    // the contract: within step 5, the read of the instance buffer before the three rewrites of the top level
    CHECK(eleven[5] == "step 5 (BuildTlas) reads the instance buffer after step 4 (WriteInstances), with no barrier between them");
    CHECK(eleven[6] == "step 5 (BuildTlas) rewrites the top level after step 2 (TraceFromFragment), with no barrier between them");
    WRONG("writes_first", eleven.size() == 11u && eleven[5] == "step 5 (BuildTlas) rewrites the top level after step 2 (TraceFromFragment), with no barrier between them");
    // Step 6: a chain of two barriers, build to FRAGMENT_SHADER then FRAGMENT_SHADER to COMPUTE_SHADER, does not count
    const auto chain = ValidateHybridBarriers({S::BuildTlas, S::TraceFromFragment, S::TraceFromCompute},
                                              {B(1u, kBuild, kAsWrite, kFrag, kAsRead), B(2u, kFrag, 0u, kComp, kAsRead)});
    CHECK(chain.size() == 1u && chain[0] == "step 2 (TraceFromCompute) reads the top level after step 0 (BuildTlas), but no barrier between them waits for ACCELERATION_STRUCTURE_BUILD");
    CHECK(ValidateHybridBarriers(kTwoFrames, PlanHybridBarriers(kTwoFrames)).empty());
    // By hand 1: the trace's plan with its barrier recorded before step 0: it orders nothing of the build's work
    {
        const std::vector<HybridStep> steps = {S::BuildTlas, S::TraceFromFragment};
        std::vector<HybridBarrier> plan = PlanHybridBarriers(steps);
        plan[0].beforeStep = 0u;
        const auto said = ValidateHybridBarriers(steps, plan);
        CHECK(said.size() == 1u && said[0] == "step 1 (TraceFromFragment) reads the top level after step 0 (BuildTlas), with no barrier between them");
        // one recorded before step 2, after the query: too late, the same sentence
        plan[0].beforeStep = 2u;
        const auto late = ValidateHybridBarriers(steps, plan);
        CHECK(late.size() == 1u && late[0] == said[0]);
    }
    // By hand 2: a mask test that asks for the same bits exactly
    {
        const std::vector<HybridStep> steps = {S::BuildTlas, S::TraceFromFragment, S::TraceFromCompute};
        const auto said = ValidateHybridBarriers(steps, PlanHybridBarriers(steps));
        CHECK(said.empty());
        WRONG("same_bits", said.size() == 2u &&
              said[0] == "step 1 (TraceFromFragment) reads the top level after step 0 (BuildTlas): it runs in FRAGMENT_SHADER, which no barrier between them names" &&
              said[1] == "step 2 (TraceFromCompute) reads the top level after step 0 (BuildTlas): it runs in COMPUTE_SHADER, which no barrier between them names");
    }
}
