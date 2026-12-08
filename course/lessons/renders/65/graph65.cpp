// Lesson 65: one frame's graph, through the functions of RenderGraph.cpp, printed step by step (make.out, from line 20).
#include <FrameGraph/RenderGraph.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace FRG::FrameGraph;

namespace
{
const char* Names[] = {"shadow map", "albedo", "depth", "ao", "lit", "debug view", "final"};

std::string List(const std::vector<uint32_t>& v, const std::vector<PassDescription>& passes)
{
    std::string s;
    for (uint32_t i : v)
        s += (s.empty() ? "" : ", ") + passes[i].name;
    return s.empty() ? "nothing" : s;
}
} // namespace

int main()
{
    const std::vector<PassDescription> passes = {
        {"shadow",   {{0u, Access::Write}}},
        {"gbuffer",  {{1u, Access::Write}, {2u, Access::Write}}},
        {"ao",       {{2u, Access::Read}, {3u, Access::Write}}},
        {"lighting", {{0u, Access::Read}, {1u, Access::Read}, {3u, Access::Read}, {4u, Access::Write}}},
        {"debug",    {{2u, Access::Read}, {5u, Access::Write}}},
        {"tonemap",  {{4u, Access::Read}, {6u, Access::Write}}},
    };
    std::printf("each pass, and the passes it depends on:\n");
    for (uint32_t p = 0; p < passes.size(); ++p)
        std::printf("    %-9s %s\n", passes[p].name.c_str(), List(DependenciesOf(passes, p), passes).c_str());
    const auto order = TopologicalOrder(passes);
    std::printf("TopologicalOrder: %s; OrderIsValid: %s\n", List(order, passes).c_str(),
                OrderIsValid(passes, order) ? "yes" : "no");
    std::printf("the order as declared, OrderIsValid: %s\n",
                OrderIsValid(passes, {0u, 1u, 2u, 3u, 4u, 5u}) ? "yes" : "no");
    std::printf("lighting before ao, OrderIsValid: %s\n",
                OrderIsValid(passes, {0u, 1u, 3u, 2u, 4u, 5u}) ? "yes" : "no");
    const auto needed = PassesNeeded(passes, {6u});
    std::vector<uint32_t> kept, dropped;
    for (uint32_t p = 0; p < passes.size(); ++p)
        (needed[p] ? kept : dropped).push_back(p);
    std::printf("PassesNeeded for final: %s; not needed: %s\n", List(kept, passes).c_str(), List(dropped, passes).c_str());
    const auto lifetimes = ResourceLifetimes(passes, kept);
    const auto slots = AssignMemorySlots(lifetimes);
    std::printf("over the needed passes, in declared order, each resource's life and slot:\n");
    for (uint32_t r = 0; r < lifetimes.size(); ++r)
    {
        if (lifetimes[r])
            std::printf("    %-10s  positions %u to %u   slot %u\n", Names[r], lifetimes[r]->first, lifetimes[r]->last, *slots[r]);
        else
            std::printf("    %-10s  touched by no needed pass: no slot\n", Names[r]);
    }
    return 0;
}
