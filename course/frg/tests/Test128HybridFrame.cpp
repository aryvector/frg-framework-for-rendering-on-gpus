// Lesson 128 · Hybrid pass orchestration: acceleration structures between passes
#include "GpuKit.hpp"
#include "Test128Spirv.hpp"
#include "TestSupport.hpp"
#include <RayTracing/AccelerationInputs.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <RayTracing/HybridFrame.hpp>
#include <Pipelines/Pipeline.hpp>
#include <array>
#include <cstring>
#include <string>
#include <algorithm>
#include <random>
#include <vector>

using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Descriptors;
using namespace FRG::Pipelines;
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
bool Mentions(const std::vector<std::string>& problems, const char* word)
{
    return std::any_of(problems.begin(), problems.end(),
                       [&](const std::string& p) { return p.find(word) != std::string::npos; });
}
HybridBarrier B(uint32_t before, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da)
{
    return HybridBarrier{before, SyncScope{ss, sa}, SyncScope{ds, da}};
}
using S = HybridStep;
// Whether any device offers the three extensions a ray query needs, asked with plain Vulkan.
bool RayQueriesOffered()
{
    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO; app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO; info.pApplicationInfo = &app;
    VkInstance instance = VK_NULL_HANDLE;
    if (vkCreateInstance(&info, nullptr, &instance) != VK_SUCCESS) return false;
    uint32_t n = 0u;
    vkEnumeratePhysicalDevices(instance, &n, nullptr);
    std::vector<VkPhysicalDevice> devices(n);
    vkEnumeratePhysicalDevices(instance, &n, devices.data());
    bool any = false;
    for (VkPhysicalDevice d : devices)
    {
        uint32_t e = 0u;
        vkEnumerateDeviceExtensionProperties(d, nullptr, &e, nullptr);
        std::vector<VkExtensionProperties> exts(e);
        vkEnumerateDeviceExtensionProperties(d, nullptr, &e, exts.data());
        int found = 0;
        for (const auto& x : exts)
            for (const char* want : {VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME, VK_KHR_RAY_QUERY_EXTENSION_NAME,
                                     VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME})
                found += std::strcmp(x.extensionName, want) == 0;
        any = any || found == 3;
    }
    vkDestroyInstance(instance, nullptr);
    return any;
}
} // namespace

TEST_SUITE("L128") {

FRG_TEST("A build writes its structure in the build stage",
         "The specification: a build's destination structure must be synchronized with the "
         "ACCELERATION_STRUCTURE_BUILD stage and ACCELERATION_STRUCTURE_WRITE access.",
         "WriteScope: the build stage and ACCELERATION_STRUCTURE_WRITE for the structure a build writes.")
{
    CHECK(WriteScope(S::BuildTlas, AsResource::Tlas).stage == kBuild);
    CHECK(WriteScope(S::BuildTlas, AsResource::Tlas).access == kAsWrite);
    CHECK(WriteScope(S::BuildBlas, AsResource::Blas).access == kAsWrite);
    CHECK(WriteScope(S::UpdateTlas, AsResource::Tlas).access == kAsWrite);
}

FRG_TEST("A build reads its instances as SHADER_READ, not as a structure",
         "The specification: the build's input buffers, VkAccelerationStructureGeometryInstancesDataKHR::data among them, "
         "\"must be synchronized with the VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR pipeline stage and an "
         "access type of VK_ACCESS_SHADER_READ_BIT\". The bottom levels are structures: ACCELERATION_STRUCTURE_READ is "
         "\"read access to an acceleration structure as part of a trace, build, or copy command\".",
         "ReadScope(BuildTlas or UpdateTlas, Instances) is the build stage with SHADER_READ; (BuildTlas, Blas) the build "
         "stage with ACCELERATION_STRUCTURE_READ.")
{
    CHECK(ReadScope(S::BuildTlas, AsResource::Instances).stage == kBuild);
    CHECK(ReadScope(S::BuildTlas, AsResource::Instances).access == kShaderRead);
    CHECK(ReadScope(S::BuildTlas, AsResource::Blas).access == kAsRead);
    CHECK(ReadScope(S::UpdateTlas, AsResource::Tlas).access == kAsRead);   // an update reads what it rewrites
    CHECK(ReadScope(S::UpdateTlas, AsResource::Instances).stage == kBuild);   // and the instances, as a build does
    CHECK(ReadScope(S::UpdateTlas, AsResource::Instances).access == kShaderRead);
}

FRG_TEST("A trace reads in the stage of the shader that runs it",
         "With the rayQuery feature enabled, a barrier's ACCELERATION_STRUCTURE_READ may name \"one of the "
         "VK_PIPELINE_STAGE_*_SHADER_BIT stages\" (VUID-VkMemoryBarrier2-dstAccessMask-03927, Vulkan-Docs 1.4.357); "
         "without it, the mask must include RAY_TRACING_SHADER, a build or copy stage, or all commands (-06256): a "
         "fragment shader's ray query reads in "
         "FRAGMENT_SHADER, a compute shader's in COMPUTE_SHADER, a pipeline's in RAY_TRACING_SHADER. It reads both levels.",
         "Choose the stage from the kind of trace; the access is always ACCELERATION_STRUCTURE_READ.")
{
    CHECK(ReadScope(S::TraceFromFragment, AsResource::Tlas).stage == kFrag);
    CHECK(ReadScope(S::TraceFromCompute, AsResource::Tlas).stage == kComp);
    CHECK(ReadScope(S::TraceFromPipeline, AsResource::Tlas).stage == kRt);
    CHECK(ReadScope(S::TraceFromFragment, AsResource::Blas).access == kAsRead);
}

FRG_TEST("Steps that do not touch a resource have empty scopes",
         "A trace writes nothing; writing instances reads no structure; a bottom-level build does "
         "not touch the top level. Empty scopes are what the planner skips.",
         "Return SyncScope{} for every pair not listed above.")
{
    CHECK(WriteScope(S::TraceFromCompute, AsResource::Tlas).stage == 0u);
    CHECK(ReadScope(S::WriteInstances, AsResource::Tlas).stage == 0u);
    CHECK(WriteScope(S::BuildBlas, AsResource::Tlas).stage == 0u);
    CHECK(WriteScope(S::WriteInstances, AsResource::Instances).access == kCopyWrite);
}

FRG_TEST("A frame gets a barrier before the top-level build and one before the trace",
         "Write instances, build the bottom levels, build the top level, trace from a fragment "
         "shader: the build must see the copied instances and the built bottom levels; the trace "
         "must see the built top level, in the fragment stage.",
         "For each read, extend the latest barrier since the resource's last write, or add one before this step.")
{
    const auto plan = PlanHybridBarriers({S::WriteInstances, S::BuildBlas, S::BuildTlas, S::TraceFromFragment});
    REQUIRE(plan.size() == 2u);
    CHECK(plan[0].beforeStep == 2u);
    CHECK(plan[0].src.stage == (kCopy | kBuild));
    CHECK(plan[0].src.access == (kCopyWrite | kAsWrite));
    CHECK(plan[0].dst.stage == kBuild);
    CHECK(plan[0].dst.access == (kShaderRead | kAsRead));
    CHECK(plan[1].beforeStep == 3u);
    CHECK(plan[1].src.stage == kBuild);
    CHECK(plan[1].dst.stage == kFrag);
    CHECK(plan[1].dst.access == kAsRead);
}

FRG_TEST("Readers in several stages share one barrier",
         "A fragment query and a compute query after one build: one barrier, before the first, whose "
         "destination names both stages, and not two barriers.",
         "Extend the barrier since the write with each later reader's stage.")
{
    const auto plan = PlanHybridBarriers({S::BuildTlas, S::TraceFromFragment, S::TraceFromCompute});
    REQUIRE(plan.size() == 1u);
    CHECK(plan[0].beforeStep == 1u);
    CHECK(plan[0].dst.stage == (kFrag | kComp));
}

FRG_TEST("Reads after reads need nothing",
         "Two compute passes tracing the same top level: the first barrier covers both.",
         "No barrier for a read that an existing one already covers.")
{
    CHECK(PlanHybridBarriers({S::BuildTlas, S::TraceFromCompute, S::TraceFromCompute}).size() == 1u);
}

FRG_TEST("An update waits for the traces before it",
         "Updating the top level while a trace may still be reading it is a write after a read: "
         "the update's barrier must wait for the trace's stage. It also waits for the build before it.",
         "Before a write: source stages of every read since the last write (no access needed), and the last write itself.")
{
    const auto plan = PlanHybridBarriers({S::BuildTlas, S::TraceFromPipeline, S::UpdateTlas});
    REQUIRE(plan.size() == 2u);
    CHECK(plan[1].beforeStep == 2u);
    CHECK((plan[1].src.stage & kRt) != 0u);
    CHECK((plan[1].src.stage & kBuild) != 0u);
    CHECK(plan[1].dst.stage == kBuild);
    CHECK((plan[1].dst.access & kAsWrite) != 0u);
    CHECK((plan[0].dst.access & kAsRead) != 0u);          // the trace's read, and the update's: both ACCELERATION_STRUCTURE_READ
    CHECK((plan[0].dst.stage & kBuild) != 0u);            // the update's read joins the first barrier: reads planned before writes
}

FRG_TEST("Every planned frame validates",
         "Three hundred random frames of one to nine steps: the planner's own barriers must "
         "leave nothing for the validator to report.",
         "Plan and validate must agree on every hazard: read after write, write after read, write after write.")
{
    std::mt19937 rng(99u);
    for (int f = 0; f < 300; ++f) {
        std::vector<HybridStep> steps(1u + rng() % 9u);
        for (auto& s : steps) s = HybridStep(rng() % 7u);
        const auto problems = ValidateHybridBarriers(steps, PlanHybridBarriers(steps));
        CHECK_MESSAGE(problems.empty(), (problems.empty() ? "" : problems.front()));
    }
}

FRG_TEST("A missing barrier is reported",
         "A compute pass tracing a top level built just before it, with nothing between them.",
         "Report every hazard with no barrier between its two steps.")
{
    const auto p = ValidateHybridBarriers({S::BuildTlas, S::TraceFromCompute}, {});
    REQUIRE(p.size() == 1u);
    CHECK(p[0] == "step 1 (TraceFromCompute) reads the top level after step 0 (BuildTlas), with no barrier between them");
    CHECK(Mentions(p, "no barrier"));
}

FRG_TEST("A barrier for the ray tracing stage does not cover a fragment shader's query",
         "The barrier after the build names RAY_TRACING_SHADER, as if every read of a structure were a ray tracing "
         "pipeline's; but the reader is a fragment shader, and only the stages a barrier names are in its access scope.",
         "Check the barrier's destination stage against the stage the reader runs in, and name that stage.")
{
    const auto problems = ValidateHybridBarriers({S::BuildTlas, S::TraceFromFragment},
                                                 {B(1u, kBuild, kAsWrite, kRt, kAsRead)});
    REQUIRE(problems.size() == 1u);
    CHECK(problems[0] == "step 1 (TraceFromFragment) reads the top level after step 0 (BuildTlas): it runs in FRAGMENT_SHADER, "
                         "which no barrier between them names");
}

FRG_TEST("The right stage without the right access is reported",
         "An execution dependency alone does not make the build's writes visible to the trace's reads. Both accesses count: "
         "the barrier's source must name the write's access as well as its destination the read's; and a rewrite after a "
         "write needs the accesses too, a copy after a copy as much as a read after a build.",
         "Check the source access and the destination access, for a read after a write and for a write after a write.")
{
    const char* said = "step 1 (TraceFromCompute) reads the top level after step 0 (BuildTlas): the barrier has the stages but "
                       "not the access, ACCELERATION_STRUCTURE_WRITE to ACCELERATION_STRUCTURE_READ";
    const auto problems = ValidateHybridBarriers({S::BuildTlas, S::TraceFromCompute},
                                                 {B(1u, kBuild, kAsWrite, kComp, kShaderRead)});
    REQUIRE(problems.size() == 1u);
    CHECK(problems[0] == said);
    const auto source = ValidateHybridBarriers({S::BuildTlas, S::TraceFromCompute},
                                               {B(1u, kBuild, kAsRead, kComp, kAsRead)});   // the destination right, the source not
    REQUIRE(source.size() == 1u);
    CHECK(source[0] == said);
    const auto rewrite = ValidateHybridBarriers({S::WriteInstances, S::WriteInstances},
                                                {B(1u, kCopy, 0u, kCopy, 0u)});             // the stages only, for a copy after a copy
    REQUIRE(rewrite.size() == 1u);
    CHECK(rewrite[0] == "step 1 (WriteInstances) rewrites the instance buffer after step 0 (WriteInstances): the barrier has the "
                        "stages but not the access, TRANSFER_WRITE to TRANSFER_WRITE");
}

FRG_TEST("An update that does not wait for the trace before it is reported",
         "Rewriting the structure while a ray tracing pass may still be reading it.",
         "A write after a read needs the reader's stage in the barrier's source.")
{
    const auto problems = ValidateHybridBarriers(
        {S::BuildTlas, S::TraceFromPipeline, S::UpdateTlas},
        {B(1u, kBuild, kAsWrite, kRt | kBuild, kAsRead), B(2u, kBuild, kAsWrite, kBuild, kAsWrite)});
    REQUIRE(problems.size() == 1u);
    CHECK(problems[0] == "step 2 (UpdateTlas) rewrites the top level after step 1 (TraceFromPipeline), but no barrier between "
                         "them waits for RAY_TRACING_SHADER");
}

FRG_TEST("Instance data synchronised as a structure is reported",
         "The instance buffer is a build input: SHADER_READ, as the specification says. "
         "ACCELERATION_STRUCTURE_READ does not make the copy visible to the build.",
         "The access check applies to the instance buffer's read like any other.")
{
    const auto problems = ValidateHybridBarriers({S::WriteInstances, S::BuildTlas},
                                                 {B(1u, kCopy, kCopyWrite, kBuild, kAsRead)});
    REQUIRE(problems.size() == 1u);
    CHECK(problems[0] == "step 1 (BuildTlas) reads the instance buffer after step 0 (WriteInstances): the barrier has the stages "
                         "but not the access, TRANSFER_WRITE to SHADER_READ");
}

FRG_TEST("A barrier counts only between the two steps",
         "A barrier recorded before the writer orders nothing of its writes; one recorded after the reader comes too "
         "late. Either way the read has no barrier between them.",
         "A barrier at beforeStep b sits between steps b-1 and b: it counts for a hazard from a to c when a < b <= c.")
{
    const std::vector<HybridStep> steps = {S::WriteInstances, S::BuildTlas, S::TraceFromCompute, S::WriteInstances};
    const char* said = "step 2 (TraceFromCompute) reads the top level after step 1 (BuildTlas), with no barrier between them";
    const HybridBarrier copyToBuild = B(1u, kCopy, kCopyWrite, kBuild, kShaderRead);
    const HybridBarrier buildToCopy = B(3u, kBuild | kCopy, kCopyWrite, kCopy, kCopyWrite);   // the second copy waits for the build and the first copy
    auto atBuild = ValidateHybridBarriers(steps, {copyToBuild, B(1u, kBuild, kAsWrite, kComp, kAsRead), buildToCopy});
    REQUIRE(atBuild.size() == 1u);
    CHECK(atBuild[0] == said);
    auto afterTrace = ValidateHybridBarriers(steps, {copyToBuild, B(3u, kBuild | kCopy, kAsWrite | kCopyWrite, kComp | kCopy, kAsRead | kCopyWrite)});
    REQUIRE(afterTrace.size() == 1u);
    CHECK(afterTrace[0] == said);
    auto between = ValidateHybridBarriers(steps, {copyToBuild, B(2u, kBuild, kAsWrite, kComp, kAsRead), buildToCopy});
    CHECK(between.empty());
}

FRG_TEST("Readers before an earlier write are not waited for again",
         "Three builds of the top level, a fragment trace after the first and a compute trace after the second: the "
         "third build waits for the compute trace, and not for the fragment one, which the second build already "
         "waited for. With no barriers, six hazards, and not a seventh for the fragment trace.",
         "When a step writes a resource, forget the readers since its last write: a later write waits for this one.")
{
    const std::vector<HybridStep> steps = {S::BuildTlas, S::TraceFromFragment, S::BuildTlas, S::TraceFromCompute, S::BuildTlas};
    const auto plan = PlanHybridBarriers(steps);
    REQUIRE(plan.size() == 4u);
    CHECK(plan[1].beforeStep == 2u);
    CHECK(plan[1].src.stage == (kBuild | kFrag));
    CHECK(plan[3].beforeStep == 4u);
    CHECK(plan[3].src.stage == (kBuild | kComp));
    CHECK(ValidateHybridBarriers(steps, plan).empty());
    const auto p = ValidateHybridBarriers(steps, {});
    REQUIRE(p.size() == 6u);
    CHECK(p[4] == "step 4 (BuildTlas) rewrites the top level after step 3 (TraceFromCompute), with no barrier between them");
    CHECK(p[5] == "step 4 (BuildTlas) rewrites the top level after step 2 (BuildTlas), with no barrier between them");
}

FRG_TEST("Two frames: every problem said, in step order",
         "Lesson 128's two frames of {copy, build, fragment trace, compute trace}, with every barrier taken away: eleven "
         "hazards, each with its own sentence, in the order of the step that would go wrong.",
         "Walk the steps in order: each read after the last write, then each rewrite after the reads and the write before.")
{
    const std::vector<HybridStep> steps = {S::WriteInstances, S::BuildTlas, S::TraceFromFragment, S::TraceFromCompute,
                                           S::WriteInstances, S::BuildTlas, S::TraceFromFragment, S::TraceFromCompute};
    const auto p = ValidateHybridBarriers(steps, {});
    REQUIRE(p.size() == 11u);
    CHECK(p[0] == "step 1 (BuildTlas) reads the instance buffer after step 0 (WriteInstances), with no barrier between them");
    CHECK(p[3] == "step 4 (WriteInstances) rewrites the instance buffer after step 1 (BuildTlas), with no barrier between them");
    CHECK(p[4] == "step 4 (WriteInstances) rewrites the instance buffer after step 0 (WriteInstances), with no barrier between them");
    CHECK(p[6] == "step 5 (BuildTlas) rewrites the top level after step 2 (TraceFromFragment), with no barrier between them");
    CHECK(p[8] == "step 5 (BuildTlas) rewrites the top level after step 1 (BuildTlas), with no barrier between them");
    CHECK(p[10] == "step 7 (TraceFromCompute) reads the top level after step 5 (BuildTlas), with no barrier between them");
}

FRG_TEST("The two frames' plan: five barriers, the traces sharing one",
         "Measured (renders/128/make.out, case 1, validation layer 1.4.357 with syncval_shader_accesses_heuristic): this "
         "plan, recorded, drew both frames with nothing from the layer. The fragment and compute traces of a frame share "
         "the barrier after its build.",
         "A read joins the latest barrier since its resource's last write; a write gets the barrier before itself.")
{
    const auto plan = PlanHybridBarriers({S::WriteInstances, S::BuildTlas, S::TraceFromFragment, S::TraceFromCompute,
                                          S::WriteInstances, S::BuildTlas, S::TraceFromFragment, S::TraceFromCompute});
    REQUIRE(plan.size() == 5u);
    CHECK(plan[0].beforeStep == 1u);
    CHECK(plan[0].src.stage == kCopy);
    CHECK(plan[0].dst.access == kShaderRead);
    CHECK(plan[1].beforeStep == 2u);
    CHECK(plan[1].dst.stage == (kFrag | kComp));
    CHECK(plan[1].dst.access == kAsRead);
    CHECK(plan[2].beforeStep == 4u);
    CHECK(plan[2].src.stage == (kBuild | kCopy));
    CHECK(plan[2].dst.stage == kCopy);
    CHECK(plan[3].beforeStep == 5u);
    CHECK(plan[3].src.stage == (kBuild | kCopy | kFrag | kComp));
    CHECK(plan[3].dst.access == (kAsWrite | kShaderRead));
    CHECK(plan[4].beforeStep == 6u);
}

// ------------------------------------------------------------------ the plan recorded on the GPU, two frames in one command buffer

FRG_TEST("Two frames recorded with the plan's barriers trace each frame's own instances",
         "The whole orchestration at once, with synchronization validation on: each frame copies its instance into the "
         "instance buffer, rebuilds the top level, and traces from a compute shader. The second frame must see the second "
         "frame's instance, and the layer must say nothing.",
         "The plan not recorded: the test's own check found a barrier missing or wrong (the lines above say which), and "
         "did not submit it. Frame 2 answering as frame 1 did: the copy, or the build, not ordered before the trace. A "
         "validation error: a hazard the layer found in the recorded plan (its message names the command); the test's "
         "own check passed it, so compare the plan's stages and accesses with Step 8's scopes.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(RayQueriesOffered(), "the GPU lacks VK_KHR_acceleration_structure, VK_KHR_ray_query or VK_KHR_deferred_host_operations");
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed: there is nothing to check the barriers");
    // The steps, the plan and its check, before any GPU work.
    const std::vector<HybridStep> steps = {S::WriteInstances, S::BuildTlas, S::TraceFromCompute,
                                           S::WriteInstances, S::BuildTlas, S::TraceFromCompute};
    const std::vector<HybridBarrier> plan = PlanHybridBarriers(steps);
    // The test's own check of the plan, before anything is recorded: a plan with a barrier missing or wrong would
    // submit a synchronization hazard into this process, which runs every lesson's tests, and could disturb the tests
    // that run after it. So a plan this check refuses fails here, and is never submitted.
    // Every barrier names only these steps' stages, each access with a stage it is allowed in; every hazard (a read
    // after a write, a write after a read or a write) has one barrier after its first step, up to its second, naming
    // both sides' stages, and their accesses but for a write after a read.
    struct Side { VkPipelineStageFlags2 stage; VkAccessFlags2 access; };
    auto writeOf = [](HybridStep s, int r) -> Side {
        if (s == S::WriteInstances && r == 0) return {kCopy, kCopyWrite};
        if (s == S::BuildTlas && r == 1) return {kBuild, kAsWrite};
        return {0u, 0u};
    };
    auto readOf = [](HybridStep s, int r) -> Side {
        if (s == S::BuildTlas && r == 0) return {kBuild, kShaderRead};
        if (s == S::TraceFromCompute && r == 1) return {kComp, kAsRead};
        return {0u, 0u};
    };
    auto sane = [](VkPipelineStageFlags2 stage, VkAccessFlags2 access) {
        if (stage == 0u || (stage & ~(kCopy | kBuild | kComp)) != 0u) return false;
        if ((access & ~(kCopyWrite | kShaderRead | kAsRead | kAsWrite)) != 0u) return false;
        if ((access & kCopyWrite) && !(stage & kCopy)) return false;
        if ((access & (kShaderRead | kAsRead)) && !(stage & (kBuild | kComp))) return false;
        if ((access & kAsWrite) && !(stage & kBuild)) return false;
        return true;
    };
    auto covered = [&](uint32_t a, uint32_t b, Side from, Side to, bool access) {
        for (const HybridBarrier& h : plan)
            if (h.beforeStep > a && h.beforeStep <= b && (h.src.stage & from.stage) == from.stage && (h.dst.stage & to.stage) == to.stage &&
                (!access || ((h.src.access & from.access) == from.access && (h.dst.access & to.access) == to.access)))
                return true;
        return false;
    };
    int refused = 0;
    for (const HybridBarrier& h : plan)
        if (h.beforeStep >= steps.size() || !sane(h.src.stage, h.src.access) || !sane(h.dst.stage, h.dst.access))
        {
            FAIL_CHECK("the barrier before step " << h.beforeStep << " names a stage or an access these steps do not use, or an "
                       "access with a stage it cannot be in");
            ++refused;
        }
    for (int r = 0; r < 2; ++r)                               // 0: the instance buffer; 1: the top level
    {
        int lastWrite = -1;
        std::vector<uint32_t> readers;
        for (uint32_t i = 0; i < steps.size(); ++i)
        {
            const Side read = readOf(steps[i], r), write = writeOf(steps[i], r);
            if (read.stage && lastWrite >= 0 && !covered(uint32_t(lastWrite), i, writeOf(steps[size_t(lastWrite)], r), read, true))
            {
                FAIL_CHECK("step " << i << " reads after step " << lastWrite << " writes, and no planned barrier covers it");
                ++refused;
            }
            if (write.stage)
            {
                for (uint32_t c : readers)
                    if (!covered(c, i, readOf(steps[c], r), write, false))
                    {
                        FAIL_CHECK("step " << i << " rewrites what step " << c << " reads, and no planned barrier waits for it");
                        ++refused;
                    }
                if (lastWrite >= 0 && !covered(uint32_t(lastWrite), i, writeOf(steps[size_t(lastWrite)], r), write, true))
                {
                    FAIL_CHECK("step " << i << " rewrites after step " << lastWrite << " writes, and no planned barrier covers it");
                    ++refused;
                }
                lastWrite = int(i);
                readers.clear();
            }
            else if (read.stage) readers.push_back(i);
        }
    }
    REQUIRE_MESSAGE(refused == 0, "the plan was not recorded: a missing or wrong barrier would put a hazard on the GPU");
    const FRG::Test::ValidationWatch watch;
    {
        VkPhysicalDeviceAccelerationStructureFeaturesKHR asf{};
        asf.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR; asf.accelerationStructure = VK_TRUE;
        VkPhysicalDeviceRayQueryFeaturesKHR rqf{};
        rqf.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR; rqf.rayQuery = VK_TRUE;
        auto kit = FRG::Test::MakeKit([&](DeviceBuilder& b) {
            b.SetComputeRequired(true).SetBufferDeviceAddress(true).AddRequiredExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)
             .AddRequiredExtension(VK_KHR_RAY_QUERY_EXTENSION_NAME).AddRequiredExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)
             .AddExtensionStruct(&asf).AddExtensionStruct(&rqf);
        }, true, true);
        const Device& dev = kit->gpu.device;
        const VkDevice d = dev.Handle();
        auto P = [&](const char* n) { return vkGetDeviceProcAddr(d, n); };
        auto getSizes = reinterpret_cast<PFN_vkGetAccelerationStructureBuildSizesKHR>(P("vkGetAccelerationStructureBuildSizesKHR"));
        auto createAs = reinterpret_cast<PFN_vkCreateAccelerationStructureKHR>(P("vkCreateAccelerationStructureKHR"));
        auto destroyAs = reinterpret_cast<PFN_vkDestroyAccelerationStructureKHR>(P("vkDestroyAccelerationStructureKHR"));
        auto buildAs = reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresKHR>(P("vkCmdBuildAccelerationStructuresKHR"));
        auto asAddress = reinterpret_cast<PFN_vkGetAccelerationStructureDeviceAddressKHR>(P("vkGetAccelerationStructureDeviceAddressKHR"));
        REQUIRE((getSizes && createAs && destroyAs && buildAs && asAddress));
        std::vector<Buffer> keep;
        keep.reserve(16);
        auto hostBuffer = [&](VkDeviceSize size, VkBufferUsageFlags usage, const void* data) -> Buffer& {
            keep.push_back(FRG::Test::MakeBuffer(*kit, size, usage | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, MemoryUsage::HostVisible));
            if (data) std::memcpy(keep.back().MappedData(), data, size_t(size));
            return keep.back();
        };
        std::vector<VkAccelerationStructureKHR> structures;
        // A structure created for a geometry, and the build's info and scratch, to be recorded where the steps say.
        struct Made { VkAccelerationStructureKHR as; VkAccelerationStructureBuildGeometryInfoKHR info; VkDeviceAddress scratch[2]; };
        auto make = [&](VkAccelerationStructureTypeKHR type, const VkAccelerationStructureGeometryKHR& g) {
            Made m{};
            m.info.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR; m.info.type = type;
            m.info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR; m.info.geometryCount = 1u; m.info.pGeometries = &g;
            VkAccelerationStructureBuildSizesInfoKHR sz{};
            sz.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR;
            const uint32_t one = 1u;
            getSizes(d, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &m.info, &one, &sz);
            Buffer& storage = hostBuffer(sz.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR, nullptr);
            VkAccelerationStructureCreateInfoKHR ci{};
            ci.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR; ci.buffer = storage.Handle(); ci.size = sz.accelerationStructureSize; ci.type = type;
            REQUIRE(createAs(d, &ci, nullptr, &m.as) == VK_SUCCESS);
            structures.push_back(m.as);
            m.info.dstAccelerationStructure = m.as;
            for (VkDeviceAddress& s : m.scratch) s = AlignUp(*hostBuffer(sz.buildScratchSize + 256u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, nullptr).DeviceAddress(), 256u);
            return m;
        };
        const VkBufferUsageFlags input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
        // One triangle about the origin, 0.4 across: its bottom level, built at once.
        const float v[] = {-0.2f, -0.2f, 0.f, 0.2f, -0.2f, 0.f, 0.f, 0.2f, 0.f};
        const uint32_t idx[] = {0u, 1u, 2u};
        TriangleMeshDesc mesh;
        mesh.vertexAddress = *hostBuffer(sizeof v, input, v).DeviceAddress(); mesh.vertexCount = 3u; mesh.vertexStride = 12u;
        mesh.indexAddress = *hostBuffer(sizeof idx, input, idx).DeviceAddress(); mesh.indexCount = 3u;
        const BlasGeometry bg = DescribeTriangles(mesh);
        Made blas = make(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, bg.geometry);
        blas.info.scratchData.deviceAddress = blas.scratch[0];
        const VkAccelerationStructureBuildRangeInfoKHR one{1u, 0u, 0u, 0u};
        const auto* ranges = &one;
        FRG::Test::Run(*kit, [&](VkCommandBuffer c) { buildAs(c, 1u, &blas.info, &ranges); });
        VkAccelerationStructureDeviceAddressInfoKHR ai{};
        ai.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR; ai.accelerationStructure = blas.as;
        const VkDeviceAddress blasAddress = asAddress(d, &ai);
        // The two frames' instance records: the triangle at x -0.5, then at x 0.5; the instance buffer the copy fills.
        std::array<VkAccelerationStructureInstanceKHR, 2> records{};
        for (int k = 0; k < 2; ++k)
        {
            AsInstanceDesc id;
            id.transform = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, k == 0 ? -0.5f : 0.5f, 0, 0, 1};
            id.blas = blasAddress;
            const auto made = MakeInstance(id);
            REQUIRE(made);
            records[size_t(k)] = *made;
        }
        Buffer& staging = hostBuffer(sizeof records, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, records.data());
        Buffer& instances = hostBuffer(sizeof records[0], VK_BUFFER_USAGE_TRANSFER_DST_BIT | input, nullptr);
        VkAccelerationStructureGeometryKHR tg{};
        tg.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR; tg.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
        tg.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
        tg.geometry.instances.data.deviceAddress = *instances.DeviceAddress();
        Made tlas = make(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, tg);
        // The compute pass: two rays a frame, the answers at binding 1, the frame in a push constant. Each frame writes
        // a buffer of its own, so the test does not depend on how the layer judges two frames writing different
        // words of one buffer.
        Buffer& answers0 = hostBuffer(16u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, nullptr);
        Buffer& answers1 = hostBuffer(16u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, nullptr);
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_COMPUTE_BIT)
                          .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(dev);
        REQUIRE(layout);
        auto pipeline = ComputePipelineBuilder().SetShader(std::span<const uint32_t>(test128::k_probe_comp)).AddDescriptorSetLayout(*layout)
                            .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, 4u).Build(dev);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        auto sets = DescriptorAllocatorBuilder().SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(dev);
        REQUIRE(sets);
        std::array<VkDescriptorSet, 2> set{};
        for (int k = 0; k < 2; ++k)
        {
            auto made = sets->Allocate(*layout);
            REQUIRE(made);
            set[size_t(k)] = *made;
            DescriptorWriter().WriteAccelerationStructure(0u, tlas.as)
                .WriteBuffer(1u, (k == 0 ? answers0 : answers1).Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(dev, set[size_t(k)]);
        }
        // Each step recorded after its barrier.
        FRG::Test::Run(*kit, [&](VkCommandBuffer c) {
            for (uint32_t i = 0; i < steps.size(); ++i)
            {
                for (const HybridBarrier& h : plan)
                    if (h.beforeStep == i)
                    {
                        VkMemoryBarrier2 mb{};
                        mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
                        mb.srcStageMask = h.src.stage; mb.srcAccessMask = h.src.access; mb.dstStageMask = h.dst.stage; mb.dstAccessMask = h.dst.access;
                        VkDependencyInfo di{};
                        di.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO; di.memoryBarrierCount = 1u; di.pMemoryBarriers = &mb;
                        vkCmdPipelineBarrier2(c, &di);
                    }
                const uint32_t frame = i / 3u;
                if (steps[i] == S::WriteInstances)
                {
                    const VkBufferCopy copy{frame * sizeof records[0], 0u, sizeof records[0]};
                    vkCmdCopyBuffer(c, staging.Handle(), instances.Handle(), 1u, &copy);
                }
                else if (steps[i] == S::BuildTlas)
                {
                    tlas.info.scratchData.deviceAddress = tlas.scratch[frame];
                    buildAs(c, 1u, &tlas.info, &ranges);
                }
                else
                {
                    pipeline->Bind(c);
                    vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline->Layout(), 0u, 1u, &set[frame], 0u, nullptr);
                    vkCmdPushConstants(c, pipeline->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, 4u, &frame);
                    vkCmdDispatch(c, 1u, 1u, 1u);
                }
            }
            VkMemoryBarrier2 mb{};
            mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
            mb.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT; mb.srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
            mb.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT; mb.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
            VkDependencyInfo di{};
            di.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO; di.memoryBarrierCount = 1u; di.pMemoryBarriers = &mb;
            vkCmdPipelineBarrier2(c, &di);
        });
        uint32_t hit[4] = {9u, 9u, 9u, 9u};
        std::memcpy(hit, answers0.MappedData(), 2u * sizeof hit[0]);                         // frame 1 wrote words 0 and 1
        std::memcpy(hit + 2, static_cast<const uint32_t*>(answers1.MappedData()) + 2, 2u * sizeof hit[0]);   // frame 2, 2 and 3
        CHECK_MESSAGE((hit[0] == 1u && hit[1] == 0u), "frame 1 gave " << hit[0] << ", " << hit[1] << ": the triangle at x -0.5 should be hit, x 0.5 not");
        CHECK_MESSAGE((hit[2] == 0u && hit[3] == 1u), "frame 2 gave " << hit[2] << ", " << hit[3] << ": the triangle moved to x 0.5 should be hit there only");
        for (VkAccelerationStructureKHR as : structures) destroyAs(d, as, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
