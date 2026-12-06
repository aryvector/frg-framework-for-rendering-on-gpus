kind: test
title: Their tests pass, and the laptop will not start
whose: a colleague's code

The tools team's editor plans its instance extensions with their own `PlanExtensions`, the same job as yours from
Lesson 05: required names, optional names, and what the machine has. `VK_EXT_swapchain_colorspace` is optional: with
it, the editor can show HDR colours; without it, it should start anyway in ordinary colours. Their three tests pass.
But on a laptop whose driver lacks that extension, the editor refuses to start: "missing required extension
VK_EXT_swapchain_colorspace".

It builds on your Lesson 05, so FixIt runs it only once `TestEngine 5` has passed. Do not fix their planner. Write
**one test** in `MyTest.cpp` that proves the bug: it must fail on their `PlanExtensions` and pass on your
`FRG::Devices::PlanExtensions`. FixIt builds the tests twice, once against each. As shipped, `MyTest.cpp` checks nothing, so
it passes on both:

@output
A test that fails on both is not proof of their bug either: it checks something your planner is right not to do.

@hint1
Their tests try a machine with everything, and a machine missing a required name. Which kind of machine is the
laptop? Build that case: the laptop's `available` list, the editor's two lists, and what a right plan says about it.

@hint2
Read their `PlanExtensions`: it calls `PlanList` once per list. Which vector does the second call write a missing
name into? Then check, on the plan for the laptop, `Ok()` and where the missing name went.

@answer
```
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
```

Their second call is `PlanList(available, optional, plan.enable, plan.missingRequired)`: a copy of the first line
with only the list changed, so a missing optional name lands in `missingRequired` and `Ok()` says no. All three
`CHECK`s fail on their code and pass on yours, which keeps the two lists apart (Lesson 05, Step 10).

Why compare the whole vector rather than check `missingOptional[0]`: `CHECK` records a failure and carries on, so on
their code, where `missingOptional` is empty, reading element 0 is undefined behaviour, and here (MSVC 19.51 on
Windows) it crashed the test run instead of failing it: FixIt says `The program did not fail: it crashed (exit code
-1073741819, an exception such as an access violation).` A test must fail cleanly on the code it catches.
