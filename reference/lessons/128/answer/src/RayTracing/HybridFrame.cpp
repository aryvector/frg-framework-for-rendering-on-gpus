// Hybrid pass orchestration: the barriers between the steps that write and read acceleration structures.
#include "Pch.hpp"   // the standard library, for this module (frg/src/RayTracing/Pch.hpp)
#include <RayTracing/HybridFrame.hpp>



namespace FRG::RayTracing
{

//@@ step 8
namespace
{
constexpr VkPipelineStageFlags2 kAsBuild = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;

// The stage a trace's shader runs in; 0 for a step that is not a trace.
VkPipelineStageFlags2 TraceStage(HybridStep step)
{
    switch (step)
    {
    case HybridStep::TraceFromFragment: return VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
    case HybridStep::TraceFromCompute: return VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    case HybridStep::TraceFromPipeline: return VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR;
    default: return 0u;
    }
}
} // namespace

SyncScope ReadScope(HybridStep step, AsResource resource) noexcept
{
    switch (step)
    {
    case HybridStep::BuildTlas:
        if (resource == AsResource::Instances) return {kAsBuild, VK_ACCESS_2_SHADER_READ_BIT};
        if (resource == AsResource::Blas) return {kAsBuild, VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR};
        return {};
    case HybridStep::UpdateTlas:
        if (resource == AsResource::Instances) return {kAsBuild, VK_ACCESS_2_SHADER_READ_BIT};
        return {kAsBuild, VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR};      // the bottom levels, and the top level it refits
    case HybridStep::TraceFromFragment:
    case HybridStep::TraceFromCompute:
    case HybridStep::TraceFromPipeline:
        if (resource == AsResource::Instances) return {};
        return {TraceStage(step), VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR};
    default: return {};
    }
}

SyncScope WriteScope(HybridStep step, AsResource resource) noexcept
{
    if (step == HybridStep::WriteInstances && resource == AsResource::Instances)
        return {VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT};
    if (step == HybridStep::BuildBlas && resource == AsResource::Blas) return {kAsBuild, VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR};
    if ((step == HybridStep::BuildTlas || step == HybridStep::UpdateTlas) && resource == AsResource::Tlas)
        return {kAsBuild, VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR};
    return {};
}
//@@ end

//@@ step 9
namespace
{
// The top level first, so a trace's barrier is the one its top level gets.
constexpr AsResource kOrder[] = {AsResource::Tlas, AsResource::Blas, AsResource::Instances};
} // namespace

std::vector<HybridBarrier> PlanHybridBarriers(const std::vector<HybridStep>& steps)
{
    std::vector<HybridBarrier> barriers;
    struct Track { int lastWrite = -1; SyncScope written; VkPipelineStageFlags2 readStages = 0u; };
    Track tracks[3];
    // The barrier recorded before step, made if there is none.
    auto before = [&](uint32_t step) -> HybridBarrier& {
        for (HybridBarrier& b : barriers)
            if (b.beforeStep == step) return b;
        barriers.push_back(HybridBarrier{step, {}, {}});
        return barriers.back();
    };
    // The latest barrier after step `after` and no later than `upTo`, if any: a reader shares its writer's first one.
    auto latestSince = [&](int after, uint32_t upTo) -> HybridBarrier* {
        HybridBarrier* best = nullptr;
        for (HybridBarrier& b : barriers)
            if (int(b.beforeStep) > after && b.beforeStep <= upTo && (!best || b.beforeStep > best->beforeStep)) best = &b;
        return best;
    };
    for (uint32_t i = 0; i < steps.size(); ++i)
    {
        for (AsResource r : kOrder)                               // reads: made visible after the last write
        {
            const SyncScope read = ReadScope(steps[i], r);
            Track& t = tracks[size_t(r)];
            if (!read.stage || t.lastWrite < 0) continue;
            HybridBarrier* b = latestSince(t.lastWrite, i);
            if (!b) b = &before(i);
            b->src.stage |= t.written.stage;
            b->src.access |= t.written.access;
            b->dst.stage |= read.stage;
            b->dst.access |= read.access;
        }
        for (AsResource r : kOrder)                               // writes: wait for the reads since, and the write before
        {
            const SyncScope write = WriteScope(steps[i], r);
            Track& t = tracks[size_t(r)];
            if (!write.stage || (!t.readStages && t.lastWrite < 0)) continue;
            HybridBarrier& b = before(i);
            b.src.stage |= t.readStages;
            if (t.lastWrite >= 0)
            {
                b.src.stage |= t.written.stage;
                b.src.access |= t.written.access;
            }
            b.dst.stage |= write.stage;
            b.dst.access |= write.access;
        }
        for (AsResource r : kOrder)                               // then this step's own write, or reads, become history
        {
            Track& t = tracks[size_t(r)];
            const SyncScope write = WriteScope(steps[i], r), read = ReadScope(steps[i], r);
            if (write.stage)
            {
                t.lastWrite = int(i);
                t.written = write;
                t.readStages = 0u;
            }
            else if (read.stage) t.readStages |= read.stage;
        }
    }
    return barriers;
}
//@@ end

//@@ step 10
namespace
{
const char* StepName(HybridStep s)
{
    static const char* names[] = {"WriteInstances", "BuildBlas", "BuildTlas", "UpdateTlas", "TraceFromFragment", "TraceFromCompute",
                                  "TraceFromPipeline"};
    return names[size_t(s)];
}
const char* ResourceName(AsResource r)
{
    return r == AsResource::Instances ? "instance buffer" : r == AsResource::Blas ? "bottom levels" : "top level";
}
// The names of the bits in a mask, joined by |; "none" for none.
std::string StageNames(VkPipelineStageFlags2 f)
{
    std::string s;
    auto add = [&](VkPipelineStageFlags2 bit, const char* name) {
        if (f & bit) s += (s.empty() ? "" : "|") + std::string(name);
    };
    add(VK_PIPELINE_STAGE_2_TRANSFER_BIT, "TRANSFER");
    add(kAsBuild, "ACCELERATION_STRUCTURE_BUILD");
    add(VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, "FRAGMENT_SHADER");
    add(VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, "COMPUTE_SHADER");
    add(VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR, "RAY_TRACING_SHADER");
    return s.empty() ? "none" : s;
}
std::string AccessNames(VkAccessFlags2 f)
{
    std::string s;
    auto add = [&](VkAccessFlags2 bit, const char* name) {
        if (f & bit) s += (s.empty() ? "" : "|") + std::string(name);
    };
    add(VK_ACCESS_2_TRANSFER_WRITE_BIT, "TRANSFER_WRITE");
    add(VK_ACCESS_2_SHADER_READ_BIT, "SHADER_READ");
    add(VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR, "ACCELERATION_STRUCTURE_READ");
    add(VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR, "ACCELERATION_STRUCTURE_WRITE");
    return s.empty() ? "none" : s;
}
bool Covers(VkFlags64 have, VkFlags64 need) { return (have & need) == need; }
} // namespace

std::vector<std::string> ValidateHybridBarriers(const std::vector<HybridStep>& steps, const std::vector<HybridBarrier>& barriers)
{
    std::vector<std::string> problems;
    auto name = [&](uint32_t i) { return "step " + std::to_string(i) + " (" + StepName(steps[i]) + ")"; };
    // One hazard: some single barrier recorded after step a, and before step b or at it, must cover src to dst.
    auto check = [&](uint32_t a, uint32_t b, SyncScope src, SyncScope dst, bool accessMatters, AsResource r, const char* what) {
        bool any = false, stages = false;
        for (const HybridBarrier& h : barriers)
        {
            if (h.beforeStep <= a || h.beforeStep > b) continue;
            any = true;
            const bool both = Covers(h.src.stage, src.stage) && Covers(h.dst.stage, dst.stage);
            stages = stages || both;
            if (both && (!accessMatters || (Covers(h.src.access, src.access) && Covers(h.dst.access, dst.access)))) return;
        }
        const std::string head = name(b) + " " + what + " the " + ResourceName(r) + " after " + name(a);
        if (!any)
        {
            problems.push_back(head + ", with no barrier between them");
            return;
        }
        if (!stages)
        {
            bool reader = false;
            for (const HybridBarrier& h : barriers)
                if (h.beforeStep > a && h.beforeStep <= b && Covers(h.dst.stage, dst.stage)) reader = true;
            problems.push_back(reader ? head + ", but no barrier between them waits for " + StageNames(src.stage)
                                      : head + ": it runs in " + StageNames(dst.stage) + ", which no barrier between them names");
            return;
        }
        problems.push_back(head + ": the barrier has the stages but not the access, " + AccessNames(src.access) + " to " +
                           AccessNames(dst.access));
    };
    struct Track { int lastWrite = -1; std::vector<uint32_t> readersSince; };
    Track tracks[3];
    for (uint32_t i = 0; i < steps.size(); ++i)
    {
        for (AsResource r : kOrder)                               // read after write
        {
            const SyncScope read = ReadScope(steps[i], r);
            const Track& t = tracks[size_t(r)];
            if (read.stage && t.lastWrite >= 0) check(uint32_t(t.lastWrite), i, WriteScope(steps[size_t(t.lastWrite)], r), read, true, r, "reads");
        }
        for (AsResource r : kOrder)                               // write after read, an execution dependency; write after write
        {
            const SyncScope write = WriteScope(steps[i], r);
            const Track& t = tracks[size_t(r)];
            if (!write.stage) continue;
            for (uint32_t c : t.readersSince) check(c, i, SyncScope{ReadScope(steps[c], r).stage, 0u}, SyncScope{write.stage, 0u}, false, r, "rewrites");
            if (t.lastWrite >= 0) check(uint32_t(t.lastWrite), i, WriteScope(steps[size_t(t.lastWrite)], r), write, true, r, "rewrites");
        }
        for (AsResource r : kOrder)
        {
            Track& t = tracks[size_t(r)];
            if (WriteScope(steps[i], r).stage)
            {
                t.lastWrite = int(i);
                t.readersSince.clear();
            }
            else if (ReadScope(steps[i], r).stage) t.readersSince.push_back(i);
        }
    }
    return problems;
}
//@@ end

} // namespace FRG::RayTracing
