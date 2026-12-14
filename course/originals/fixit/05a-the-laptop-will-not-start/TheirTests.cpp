// TheirTests.cpp - the tools team's tests. All of them pass on their code.
#include "Check.hpp"
#include "UnderTest.hpp"

TEST("everything available: required first, then optional")
{
    const ExtensionPlan plan = PlanExtensions({"VK_KHR_surface", "VK_KHR_win32_surface", "VK_EXT_swapchain_colorspace"},
                                              {"VK_KHR_surface", "VK_KHR_win32_surface"},
                                              {"VK_EXT_swapchain_colorspace"});
    CHECK(plan.Ok());
    CHECK(plan.enable.size() == 3);
    CHECK(plan.enable[0] == "VK_KHR_surface");
    CHECK(plan.enable[2] == "VK_EXT_swapchain_colorspace");
    CHECK(plan.missingRequired.empty());
}
TEST("a required extension missing stops the start")
{
    const ExtensionPlan plan = PlanExtensions({"VK_KHR_surface"}, {"VK_KHR_surface", "VK_KHR_win32_surface"}, {});
    CHECK(!plan.Ok());
    CHECK(plan.missingRequired.size() == 1);
    CHECK(plan.missingRequired[0] == "VK_KHR_win32_surface");
}
TEST("a name in both lists is enabled once")
{
    const ExtensionPlan plan = PlanExtensions({"VK_KHR_surface"}, {"VK_KHR_surface"}, {"VK_KHR_surface"});
    CHECK(plan.Ok());
    CHECK(plan.enable.size() == 1);
}
