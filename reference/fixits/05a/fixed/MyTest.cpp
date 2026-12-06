// MyTest.cpp - yours. Write one test that FAILS on their planner and PASSES on your FRG::Devices::PlanExtensions.
// Both are called the same: PlanExtensions(available, required, optional), returning an ExtensionPlan,
// as in TheirTests.cpp.
#include "Check.hpp"
#include "UnderTest.hpp"

TEST("a missing optional extension does not stop the start")
{
    // The laptop: both surface extensions, no colour-space extension.
    const std::vector<std::string> laptop = {"VK_KHR_surface", "VK_KHR_win32_surface"};
    const ExtensionPlan plan = PlanExtensions(laptop,
                                              {"VK_KHR_surface", "VK_KHR_win32_surface"},
                                              {"VK_EXT_swapchain_colorspace"});
    CHECK(plan.Ok());                       // it starts
    CHECK(plan.missingRequired.empty());
    // and it says what it went without
    CHECK(plan.missingOptional == std::vector<std::string>{"VK_EXT_swapchain_colorspace"});
}
