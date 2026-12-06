// Lesson 98, Step 9: does ValidateFrame see a plan that marks a live resource unused, or a wrong totalBytes?
// The lesson's frame (Step 2), planned by PlanFrame, then changed by hand. Run by used98.sh; output in used98.out.
#include "Pch.hpp"
#include <FrameGraph/FramePlan.hpp>
using namespace FRG::FrameGraph;
int main()
{
    auto P = [](const char* n, std::vector<ResourceUse> u) { return PassDescription{n, std::move(u)}; };
    const ResourceUse W0{0u, Access::Write}, W1{1u, Access::Write}, W2{2u, Access::Write}, W3{3u, Access::Write}, W4{4u, Access::Write};
    const ResourceUse R0{0u, Access::Read}, R1{1u, Access::Read};
    const std::vector<PassDescription> f{P("gradient", {W0}), P("mask", {W1}), P("debug", {R0, W2}), P("combine", {R0, R1, W3}),
                                         P("legend", {R0, R1, W4})};
    FramePlan plan = PlanFrame(f, {3u, 4u}, {}, {}, std::vector<VkDeviceSize>(5, 65536u));
    auto Show = [&](const char* what)
    {
        const std::vector<std::string> p = ValidateFrame(f, plan, {3u, 4u}, {});
        std::printf("%s: %zu problems\n", what, p.size());
        for (const std::string& l : p) std::printf("    %s\n", l.c_str());
    };
    Show("the plan as PlanFrame made it");
    plan.slotOf[4] = plan.slotOf[3];
    Show("the legend in the scene's slot");
    plan.used[4] = false;
    Show("the same, the legend marked unused");
    plan.slotOf[4] = UINT32_MAX;
    Show("the legend marked unused, with no slot");
    plan = PlanFrame(f, {3u, 4u}, {}, {}, std::vector<VkDeviceSize>(5, 65536u));
    plan.totalBytes = 1u;
    Show("the plan as made, totalBytes set to 1");
}
