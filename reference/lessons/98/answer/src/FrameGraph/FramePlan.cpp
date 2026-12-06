#include "Pch.hpp"   // the standard library, for this module (frg/src/FrameGraph/Pch.hpp)
#include <FrameGraph/FramePlan.hpp>



namespace FRG::FrameGraph
{

//@@ step 7
std::vector<uint32_t> LivePasses(const std::vector<PassDescription>& passes, const std::vector<uint32_t>& outputs,
                                 const std::vector<uint32_t>& sideEffectPasses)
{
    std::set<uint32_t> needed(outputs.begin(), outputs.end());   // resources whose value is still needed
    std::vector<bool> live(passes.size(), false);
    for (size_t i = passes.size(); i-- > 0;)                     // from the last pass back
    {
        bool isLive = std::find(sideEffectPasses.begin(), sideEffectPasses.end(), uint32_t(i)) != sideEffectPasses.end();
        for (const ResourceUse& u : passes[i].uses)
            if (u.access != Access::Read && needed.count(u.resource)) isLive = true;
        if (!isLive) continue;
        live[i] = true;
        for (const ResourceUse& u : passes[i].uses)   // first what it overwrites: no longer needed from before it
            if (u.access == Access::Write) needed.erase(u.resource);
        for (const ResourceUse& u : passes[i].uses)   // then what it reads: needed from before it
            if (u.access != Access::Write) needed.insert(u.resource);
    }
    std::vector<uint32_t> order;
    for (uint32_t i = 0; i < passes.size(); ++i)
        if (live[i]) order.push_back(i);
    return order;
}
//@@ end

//@@ step 8
FramePlan PlanFrame(const std::vector<PassDescription>& passes, const std::vector<uint32_t>& outputs,
                    const std::vector<uint32_t>& sideEffectPasses, const std::vector<uint32_t>& history,
                    const std::vector<VkDeviceSize>& bytes)
{
    FramePlan plan;
    plan.order = LivePasses(passes, outputs, sideEffectPasses);
    const std::vector<std::optional<Lifetime>> lives = ResourceLifetimes(passes, plan.order);
    const size_t n = bytes.size();
    plan.used.assign(n, false);
    plan.lifetimes.assign(n, TargetLifetime{});
    plan.slotOf.assign(n, UINT32_MAX);
    const uint32_t end = plan.order.empty() ? 0u : uint32_t(plan.order.size() - 1u);
    std::vector<TargetLifetime> targets;   // the used resources only, for PlanAliases
    std::vector<uint32_t> which;
    for (uint32_t r = 0; r < n; ++r)
    {
        if (r >= lives.size() || !lives[r]) continue;
        plan.used[r] = true;
        TargetLifetime t{lives[r]->first, lives[r]->last, bytes[r], false};
        if (std::find(outputs.begin(), outputs.end(), r) != outputs.end()) t.lastPass = end;   // read after the frame
        if (std::find(history.begin(), history.end(), r) != history.end()) t.loadsPreviousContents = true;
        plan.lifetimes[r] = t;
        targets.push_back(t);
        which.push_back(r);
    }
    const AliasPlan aliases = PlanAliases(targets);
    for (size_t k = 0; k < which.size(); ++k) plan.slotOf[which[k]] = aliases.slotOf[k];
    plan.slotBytes = aliases.slotBytes;
    plan.totalBytes = aliases.totalBytes;
    return plan;
}
//@@ end

//@@ step 9
std::vector<std::string> ValidateFrame(const std::vector<PassDescription>& passes, const FramePlan& plan,
                                       const std::vector<uint32_t>& outputs, const std::vector<uint32_t>& history)
{
    std::vector<std::string> problems;
    // The plan's shape first: everything after reads it resource by resource and pass by pass.
    if (plan.slotOf.size() != plan.used.size())
        problems.push_back("the plan has " + std::to_string(plan.slotOf.size()) + " resources' slots, used for " +
                           std::to_string(plan.used.size()));
    if (plan.lifetimes.size() != plan.used.size())
        problems.push_back("the plan has " + std::to_string(plan.lifetimes.size()) + " resources' lifetimes, used for " +
                           std::to_string(plan.used.size()));
    for (const uint32_t p : plan.order)
        if (p >= passes.size())
            problems.push_back("the plan runs pass " + std::to_string(p) + ", the frame has " + std::to_string(passes.size()));
    if (!problems.empty()) return problems;
    // Each used resource in a slot the plan has, and one large enough for it.
    for (size_t r = 0; r < plan.used.size(); ++r)
    {
        if (!plan.used[r]) continue;
        const uint32_t s = plan.slotOf[r];
        if (s >= plan.slotBytes.size())
            problems.push_back("resource " + std::to_string(r) + " is in slot " + std::to_string(s) + ", the plan has " +
                               std::to_string(plan.slotBytes.size()));
        else if (plan.slotBytes[s] < plan.lifetimes[r].bytes)
            problems.push_back("slot " + std::to_string(s) + " holds " + std::to_string(plan.slotBytes[s]) + " bytes, resource " +
                               std::to_string(r) + " needs " + std::to_string(plan.lifetimes[r].bytes));
    }
    std::set<uint32_t> written(history.begin(), history.end());   // history was written last frame
    for (const uint32_t p : plan.order)
    {
        for (const ResourceUse& u : passes[p].uses)
            if (u.access != Access::Write && !written.count(u.resource))
                problems.push_back("pass '" + passes[p].name + "' reads resource " + std::to_string(u.resource) +
                                   ", which no live pass before it writes");
        for (const ResourceUse& u : passes[p].uses)
            if (u.access != Access::Read) written.insert(u.resource);
    }
    for (const uint32_t o : outputs)
        if (!written.count(o))
            problems.push_back("output " + std::to_string(o) + " is written by no live pass");
    // The lives derived again, never the plan's: a planning mistake is in the plan's own.
    const std::vector<std::optional<Lifetime>> lives = ResourceLifetimes(passes, plan.order);
    const uint32_t end = plan.order.empty() ? 0u : uint32_t(plan.order.size() - 1u);
    const size_t n = plan.used.size();
    std::vector<TargetLifetime> t(n);
    std::vector<bool> known(n, false);
    for (size_t r = 0; r < n; ++r)
    {
        if (!plan.used[r] || r >= lives.size() || !lives[r]) continue;
        known[r] = true;
        t[r] = TargetLifetime{lives[r]->first, lives[r]->last, 0u, false};
        if (std::find(outputs.begin(), outputs.end(), uint32_t(r)) != outputs.end()) t[r].lastPass = end;
        if (std::find(history.begin(), history.end(), uint32_t(r)) != history.end()) t[r].loadsPreviousContents = true;
    }
    for (size_t x = 0; x < n; ++x)
        for (size_t y = x + 1; y < n; ++y)
        {
            if (!known[x] || !known[y] || plan.slotOf[x] != plan.slotOf[y]) continue;
            const uint32_t from = std::max(t[x].firstPass, t[y].firstPass), to = std::min(t[x].lastPass, t[y].lastPass);
            if (from <= to)
                problems.push_back("resources " + std::to_string(x) + " and " + std::to_string(y) + " share slot " +
                                   std::to_string(plan.slotOf[x]) + " and are both live in pass '" + passes[plan.order[from]].name + "'");
        }
    for (size_t x = 0; x < n; ++x)
    {
        if (!known[x] || !t[x].loadsPreviousContents) continue;
        for (size_t y = 0; y < n; ++y)
            if (y != x && known[y] && plan.slotOf[y] == plan.slotOf[x])
                problems.push_back("history resource " + std::to_string(x) + " shares slot " + std::to_string(plan.slotOf[x]) +
                                   " with resource " + std::to_string(y) + ": what it held last frame is lost");
    }
    return problems;
}
//@@ end

} // namespace FRG::FrameGraph
