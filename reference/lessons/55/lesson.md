lesson: 55
title: Compute pipelines
emoji: 🧮
kind: Engine
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then five steps, each checked.

# Warm-up

One fixit from Lesson 54, about ten minutes. A colleague's sweep passes on a planted bug: before you open a hint, write
down which formats their `continue` leaves out, and whether `PlanUpload` counts those formats' bytes differently.

@fixit 54a

# Before you start

@outcome
Work that is not drawing: a pipeline of one shader, run as a grid of workgroups. How a problem's size becomes a number
of groups, why the count must round up and how the textbook rounding wraps near 2³², what the device allows a dispatch
and a group, and who tells you when a limit is passed. Measured on the course's GPU: its limits, a dispatch rounded down
and rounded up, with and without a bounds check, and each limit passed with the validation layer and without it. The
framework gains `Compute.hpp`'s four functions (the rounding, the device's limits, and the checks) and the rest of Lesson
21's `ComputePipelineBuilder`: every way of giving it a shader, its setters, and `Build`. 22 tests, 9 of which need a
GPU.

**Time:** about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then five steps, each
checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A pipeline with one stage {background}

Lesson 21's graphics pipeline is mostly state for fixed-function hardware: how vertices are read, how triangles become
pixels, how depth is tested and colours blended, which attachments are drawn into. A compute pipeline has none of it.
It is one shader and the [[layout]] of what that shader can reach:

@figure one_stage

Its description, `ComputePipelineDesc`, is given in `GraphicsPipelineBuilder.hpp`, and [Lesson 21](lesson:21#step-25), Step 25 wrote
`MakeComputePipelineCreateInfo`, which turns that description into a `VkComputePipelineCreateInfo`: one stage, always `VK_SHADER_STAGE_COMPUTE_BIT`, its module, its
entry point, its flags; the [[layout]]; your structures in `pNext`. What it did not write is everything this lesson needs to
run one: the other ways to give the shader, the [[layout]], `Build`, and what a dispatch must fit inside. A compute
pipeline is the same `Pipeline` type as a graphics one, bound with the same `Bind`, at the other bind point,
`VK_PIPELINE_BIND_POINT_COMPUTE`.

## Step 2 · Groups and invocations {background}

A compute shader runs as a grid. The shader says how large one workgroup is, `layout(local_size_x = 64) in;`, and
`vkCmdDispatch(commandBuffer, x, y, z)` says how many workgroups: "a global workgroup consisting of groupCountX ×
groupCountY × groupCountZ local workgroups is assembled", in the specification's words. Every invocation runs `main()`
once, and knows where it is:

@figure grid

So a problem of so many items, pixels or particles, becomes two numbers: the local size, fixed in the shader, and the
group count, worked out for each dispatch from the problem's size. Lesson 56 is the dispatch model from the shader's
side; this lesson is the arithmetic, and the checks the framework gives a program to make before it records one.

## Step 3 · Measured: rounding down, rounding up {background}

1000 items at 64 a group is 15.6 groups. A dispatch takes whole groups, so the count is 15 or 16. A compute shader that
writes `i + 1` into word `i` of a buffer of 1100 words, `i` its `gl_GlobalInvocationID.x`, dispatched both ways:

@terminal renders/make.out 6-9

@figure rounding

Rounded down, 40 items are never run, and nothing says so: the last 40 words are whatever was there before. Rounded up,
every item runs, and so do 24 invocations past the end of the problem, which write the 24 words after it: words the
dispatch was never meant to touch, in a real program another object's. So the count rounds up, and the shader has a bounds check: `if (i >= count) return;`, the count given to it in
a push constant. The two go together. The rounding is the framework's (Step 9); the check is the shader's, and a shader
without one is a bug no count can fix.

## Step 4 · The rounding that wraps {background}

The usual way to round up is `(n + local - 1) / local`. It adds before it divides, and a `uint32_t` sum past 2³² − 1
wraps to a small number. Near the top of the range, on the CPU:

@terminal renders/make.out 10-12

4,294,967,295 items at 64 a group: the sum wraps to 62, and 62 / 64 is 0 groups, a dispatch that does nothing. Dividing
first and adding one for a remainder, `n / local + (n % local != 0)`, never adds past `n`, and gives 67,108,864. No real
image is that large, but a count read from a file or worked out from other counts can be anything, and the wrong
rounding fails without a word. FRG's `DispatchFor` divides first.

## Step 5 · What the device allows {background}

A dispatch must fit four limits of `VkPhysicalDeviceLimits`: the groups on each axis, `maxComputeWorkGroupCount`; the
local size on each axis, `maxComputeWorkGroupSize`; the invocations of one group, all three sizes multiplied,
`maxComputeWorkGroupInvocations`; and the shared memory one group declares, `maxComputeSharedMemorySize`. The course's
GPU:

@terminal renders/make.out 1-5

Every device has at least the specification's minimums ("Required Limits"): 65535 groups on each axis; a local size of
128, 128 and 64; 128 invocations a group in core Vulkan, 256 from Vulkan 1.4 (and the Roadmap 2022 profile), whose
local size is 256, 256 and 64; 16384 bytes of shared memory, 32768 under the Roadmap 2026 profile. The framework accepts a
Vulkan 1.3 device ([Lesson 06](lesson:6)), so the core numbers are all it can count on. The product is a limit of its own: 32 by 32
by 1 is inside every per-axis limit of a device whose `maxComputeWorkGroupInvocations` is 256, and is 1024 invocations.
A shader written against the minimums runs everywhere; one written against this GPU's 1024 may not.

## Step 6 · Measured: passing a limit {background}

Each limit passed in turn on the course's GPU, with the validation layer (1.4.357, the course's), which quotes the rule
it found broken:

@terminal renders/make.out 13-32

@terminal renders/make.out 36-58

The layer finds each one: a group count when the dispatch is recorded (the command buffer here was never submitted); a
group size, the product and the shared memory when the pipeline is made. At exactly the shared memory limit it says
nothing, and a test of this lesson finds the same for a group count at its limit.

The program above keeps only each message's VUID and the specification's words. The layer's whole message says more:
it names the call, the value and the limit. The same program, printing each message whole (renders/whole.out, layer
1.4.357, this program's messenger): the dispatch, the 1025 x 1 pipeline's size on x, and the shared memory. Each message
then goes on to quote the specification, as above.

@terminal renders/whole.out 15-18

@terminal renders/whole.out 33-36

@terminal renders/whole.out 96-99

Each pipeline above still says `VK_SUCCESS` because this program's messenger lets a reported call go on to the driver
(it returns `VK_FALSE`). The tests' messenger returns `VK_TRUE`, which makes the layer stop the call. Run that way, the
same program got `VK_ERROR_VALIDATION_FAILED` from `vkCreateComputePipelines` for each of the five pipelines past a
limit, and `VK_SUCCESS` for the one at the limit (renders/stop.out, layer 1.4.357):

@terminal renders/stop.out 15-17

Then two of the six pipelines without the
layer: the 1025 x 1 one, past both the size of x and the invocations of a group at once, and the one of 32772 bytes
of shared memory:

@terminal renders/make.out 61-65

The driver returned `VK_SUCCESS` for both. A pipeline or a dispatch past a limit is not an error Vulkan reports; it is
invalid usage, and what a driver does with it is undefined. A dispatch of too many groups was never submitted here, with the layer or
without: undefined means that running it would show only what this one driver happens to do. So the framework gives the checks (Steps 10 and 11), for a program to
call before it records a dispatch or builds a pipeline, with messages that name the axis, the number, the limit and the
rule. Nothing in FRG calls them for you: `Build` (Step 13) does not, and FRG records no dispatch of its own; the apps of
later lessons ([Lesson 56](lesson:56) is the first) call them before they dispatch.

@figure who_reports

## Step 7 · A size from the device {background}

A local size in the shader is fixed when the shader is compiled. To let the device choose it, the shader gives it as a
specialization constant, `layout(local_size_x_id = 0) in;`, and the pipeline sets constant 0 when it is built, through
Lesson 21's `Specialization`. How glslang writes that size depends on the Vulkan version it compiles for:

@terminal renders/make.out 66-70

For Vulkan 1.2 it is `LocalSize` and a `WorkgroupSize` built-in; for 1.3 it is `LocalSizeId`, and of that the
specification says: "If Execution Mode LocalSizeId is used, maintenance4 must be enabled"
(VUID-RuntimeSpirv-LocalSizeId-06434). FRG's `CompileGlsl` compiles for Vulkan 1.3, and the framework does not enable
`maintenance4`. A pipeline whose size comes from `local_size_x_id`, compiled for Vulkan 1.3 and made on a device
without `maintenance4`, under the validation layer (1.4.357) and this program's messenger (it returns `VK_FALSE`); then
the rule, as the layer quotes it:

@terminal renders/make.out 33-35

@terminal renders/make.out 59-60

The layer reports it when the shader module is made, before there is a pipeline. Its whole message (renders/whole.out,
the same run):

@terminal renders/whole.out 111-113

Under the tests' messenger (it returns `VK_TRUE`) the layer stops that call, so no module is made, and the pipeline is
then given a null module: a second error, 08771, "module must be a valid VkShaderModule" (renders/stop.out, layer
1.4.357; its whole message is renders/whole.out, lines 263 to 266):

@terminal renders/stop.out 33-35

So in FRG, under the tests' messenger, it is the module that fails: `ShaderModule::Create`, inside `Build`, gets the
refusal and returns `VulkanCallFailed`. That is read from the code, not run: no test builds this pipeline without
`maintenance4`.

Enable `maintenance4` as [Lesson 47](lesson:47#step-7), Step 7 enabled `pipelineCreationCacheControl`: set it in a
`VkPhysicalDeviceVulkan13Features` of your own and give that to `DeviceBuilder::AddExtensionStruct`
([Lesson 06](lesson:6)). Then the layer is quiet; the test "A workgroup size from a specialization constant needs
maintenance4, and works with it" does exactly that. A size from a plain `local_size_x = 64` needs nothing.

# Part 2 · Where the code goes

## Step 8 · Two files {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Pipelines/Compute.cpp` (new) | `DispatchFor`, `QueryComputeLimits`, `ValidateDispatch`, `SharedMemoryFits` | 9 to 11 |
| `frg/src/Pipelines/GraphicsPipelineBuilder.cpp` (yours, from Lesson 21) | the rest of `ComputePipelineBuilder`, after Lesson 21's part of it | 12, 13 |

Both files belong to the [[Pipelines]] module, so every function of this lesson goes inside its namespace,
`FRG::Pipelines` (frg/src/README.md: every `.cpp` puts its definitions in its module's namespace, and names the other
modules it uses with `using namespace` lines above it). `Compute.cpp` starts as that README shows: the module's
`Pch.hpp`, then its own header, `Pipelines/Compute.hpp`. Its four functions use nothing of another module, so it needs
no `using` line. `GraphicsPipelineBuilder.cpp` already has at its top everything Steps 12 and 13 use: the headers and the
`using` lines for `FRG::Core`, `FRG::Devices` and `FRG::Shaders` from Lesson 21, the set layout's header and the line
for `FRG::Descriptors` from [Lesson 30](lesson:30), and `Pipelines/Pipeline.hpp`, for `PipelineCache`, from
[Lesson 47](lesson:47).

`Compute.hpp` is given, with `ComputeLimits` and `DispatchSize`. Run `TestEngine.bat 55` (Linux: `./TestEngine.sh
55`) before writing anything. All 22 tests wait, for nineteen functions, each named with the file it goes in:

@terminal sim/step-0.txt 53-81

Thirteen of the tests need no GPU; nine need one.

# Part 3 · Build it

## Step 9 · Rounding a problem into workgroups {quick} `DispatchSize DispatchFor(DispatchSize problem, DispatchSize localSize) noexcept;`

@job
Given a problem of so many items on each axis, and the local size of one workgroup, return the number of workgroups to
dispatch on each axis: enough to cover every item (Step 3). It cannot fail; a local size of 0 on an axis gives 0 groups
on that axis. It goes in `frg/src/Pipelines/Compute.cpp`, a new file.

@idea
1. **One axis at a time.** The three axes have their own sizes (a picture is rarely square), so the same small sum is
   worked once for each axis, on that axis's two numbers: its items and its local size. One helper for one axis, used
   three times, keeps the three identical. The three answers make the `DispatchSize` returned.
2. **A local size of 0 first.** The division and its remainder both divide by the local size, and a division by 0
   stops the program. No work per group means no groups: that axis gets 0, and the other axes their usual counts. (A
   `DispatchSize` left at its defaults is 1 on each axis, so a 0 comes from a size worked out wrong, or copied from
   something that held 0.)
3. **Round up, never down.** Rounded down, the tail of the problem is never run, and nothing says so: Step 3 lost 40 of
   1000 items. Rounded up, a few invocations run past the end of the problem, and the shader's bounds check stops them.
4. **Divide first, then add one for a remainder.** The textbook rounding of Step 4 adds before it divides, and near
   2³² the sum wraps to a small number: 0 groups. Dividing first never makes a number larger than the items: the
   quotient, and one more when the division left something over.
5. **Nothing can fail.** Once 0 is handled this is arithmetic on two numbers. The header declares `DispatchFor`
   `noexcept`, and the definition must say so too: a definition whose exception specification differs from the
   declaration's does not compile.

@plan
1. In the new `Compute.cpp`, inside the module's namespace, `FRG::Pipelines`: write a small helper, a lambda, that takes
   a number of items and a local size, both `uint32_t`, and gives a number of groups.
2. In the helper: if the local size is `0u`, give `0u`.
3. Otherwise give the items divided by the local size, plus `1u` when the remainder of that division is not `0u`.
4. Return a `DispatchSize` made of the helper's answer for x (the problem's x and the local size's x), then for y, then
   for z.

@rules
every axis rounds up: the items divided by the local size, and one more when something is left over | the header's "What must hold": "Every axis is rounded up"; Step 3: rounded down, the tail is never run and nothing says so. The tests expect 32 groups for 250 items at 8 a group, on x and on y; 16 for 1000 at 64; 1 for 1 item at 8; and exactly 32 for 256 at 8. Rounding down is caught (renders/mutations.out).
never by adding first | the header's "What must hold": the textbook rounding "wraps for a problem within local of 2^32 and gives 0 groups" (Step 4). The test expects 67,108,864 groups for 4,294,967,295 items at 64 a group, and for 2³² − 63 items (the first count to wrap) too; 4,294,967,295 for as many items at 1 a group. The textbook rounding is caught (renders/mutations.out).
each axis from its own two numbers | the test asks the same question of y and of z alone, with 67,108,864 expected on each. Y worked out with x's local size, and z always 1, are each caught (renders/mutations.out).
a local size of 0 gives 0 groups on that axis, and the other axes their usual counts | the header's warning: "the tests expect a count of zero rather than a crash". The test expects x 0 and y 32 for a local size of 0 x 8, and z 0 for a local size of 8 x 8 x 0. One group for a local size of 0 is caught (renders/mutations.out).

@checks

@hint
One small lambda that rounds one axis, called three times, keeps the three axes identical. Check for a local size of 0
before you divide or take a remainder: both divide by it. `DispatchSize` is three `uint32_t`s, `x`, `y` and `z`, so
the result can be made with braces.

@pseudo
groups(items, local):
    if local == 0: return 0
    return items / local, plus 1 if items % local != 0

return { groups(problem.x, localSize.x),
         groups(problem.y, localSize.y),
         groups(problem.z, localSize.z) }

@mine

@seen

## Step 10 · The device's limits {quick} `ComputeLimits QueryComputeLimits(VkPhysicalDevice physical) noexcept;`

@job
Read a physical device's four compute limits (Step 5) into a `ComputeLimits`: the most groups a dispatch may have on
each axis, the largest local size on each axis, the most invocations one group may have, and the most shared memory one
group may declare. It cannot fail. In `Compute.cpp`.

@idea
1. **One call reads them all.** `vkGetPhysicalDeviceProperties` fills a `VkPhysicalDeviceProperties` for the physical
   device; its `limits` member, a `VkPhysicalDeviceLimits`, holds the four compute limits of Step 5. A physical
   device's properties are always there to read, so nothing can fail: the header declares the function `noexcept`, and
   it returns the limits themselves, not a `Result`.
2. **Copied into the framework's own small struct.** `ComputeLimits` (given, in `Compute.hpp`) holds those four limits
   and nothing else of the device: exactly what Step 11's checks need. That is why the tests can hand the checks
   made-up numbers, with no GPU, and an app can hand them the device's.
3. **Per axis, each from its own.** Two of the limits are three numbers each: the group count and the local size, on x,
   y and z. Each axis of the result comes from the same axis of the device's, because the axes differ: the
   specification's minimum local size is 128, 128 and 64, and a device's z is often smaller than its x and y. One loop
   over the three axes copies both.
4. **Then the two single numbers.** The most invocations a group may have, and the most shared memory it may declare,
   each one number.

@plan
1. In `Compute.cpp`: make a value-initialised `VkPhysicalDeviceProperties` and fill it with
   `vkGetPhysicalDeviceProperties` for the physical device given.
2. Make a `ComputeLimits`. For each axis, `0` to `2`: copy the device limits' `maxComputeWorkGroupCount` of that axis
   into `maxWorkGroupCount` of the same axis, and its `maxComputeWorkGroupSize` of that axis into `maxWorkGroupSize` of
   the same axis.
3. Copy `maxComputeWorkGroupInvocations` into `maxWorkGroupInvocations`, and `maxComputeSharedMemorySize` into
   `maxSharedMemorySize`.
4. Return the `ComputeLimits`.

@rules
`maxWorkGroupCount` and `maxWorkGroupSize` are the device's `maxComputeWorkGroupCount` and `maxComputeWorkGroupSize` | the header: "from vkGetPhysicalDeviceProperties: maxComputeWorkGroupCount, maxComputeWorkGroupSize, ...". The test compares every field, on every axis, with what `vkGetPhysicalDeviceProperties` itself reports, and checks each is at least the specification's minimum. The count read from the size's field is caught (renders/mutations.out).
each axis from the same axis of the device's | the axes have their own limits, and a device's z is often smaller. The course's GPU cannot show it: its local size limit is 1024 on all three axes and its group count limit 65535 on all three (Step 5), so x's size copied to all three axes, and x's count copied to all three, each pass every test here (renders/mutations.out). On a GPU whose axes differ (a z size of 64, an x count of 2³¹ − 1) the test would catch each; that was not run here. Checked only by reading it.
`maxWorkGroupInvocations` is `maxComputeWorkGroupInvocations`, and `maxSharedMemorySize` is `maxComputeSharedMemorySize` | the header; the same test compares both with the device's, and each with the specification's minimum: 128 invocations, 16384 bytes. Either one left at 0 is caught (renders/mutations.out).

@checks

@hint
`vkGetPhysicalDeviceProperties` fills a `VkPhysicalDeviceProperties`; the limits are its `limits` member. The two
per-axis fields of `ComputeLimits` are plain arrays of three, so one loop over the axes sets both.

@pseudo
properties = vkGetPhysicalDeviceProperties(physical)
l = properties.limits
for each axis 0, 1, 2:
    maxWorkGroupCount[axis] = l.maxComputeWorkGroupCount[axis]
    maxWorkGroupSize[axis]  = l.maxComputeWorkGroupSize[axis]
maxWorkGroupInvocations = l.maxComputeWorkGroupInvocations
maxSharedMemorySize     = l.maxComputeSharedMemorySize
return the four

@mine

@seen

## Step 11 · Checking a dispatch {think} `std::vector<std::string> ValidateDispatch(DispatchSize groups, DispatchSize localSize, const ComputeLimits& limits);   bool SharedMemoryFits(uint32_t bytesPerGroup, const ComputeLimits& limits) noexcept;`

@job
`ValidateDispatch` says why a dispatch does not fit the device: every limit of Step 5 that its group count or its local
size passes, one message each, naming the axis, the value, the limit and the rule; an empty list when it fits.
`SharedMemoryFits` says whether the shared memory one group declares fits the device's limit. Without the validation
layer nothing else says either (Step 6). In `Compute.cpp`.

@idea
1. **Three kinds of limit.** The group count on each axis, the local size on each axis, and the product of the three
   local sizes, which is a limit of its own: 32 x 32 x 1 passes every per-axis check of a device whose invocation limit
   is 256, and is 1024 invocations (Step 5). The header calls the product "the one people miss".
2. **Every problem, collected.** A dispatch can break three rules at once. A list of all of them means one run shows
   every fix; returning at the first would show one fix a run. So nothing returns early: each problem adds a message to
   the list, and the list is returned at the end, empty when the dispatch fits.
3. **In a fixed order.** The group counts, x, y, z; then the local sizes, x, y, z; then the product. The figure is that
   order.
4. **At the limit fits.** Each of the specification's rules says "less than or equal to", so only a value above its
   limit is a problem. That is also where the validation layer objects (Step 6): quiet at a limit, an error one above.
5. **Messages that say what to change.** The layer's message names the value and the limit too, but only while the
   layer is on (Step 6). `ValidateDispatch` says the same without it: each message names the axis, the value, the
   limit, by its Vulkan name and index, and the rule's VUID, so a search finds the rule: for the counts
   `VUID-vkCmdDispatch-groupCountX-00386`, `-groupCountY-00387` and `-groupCountZ-00388`; for the sizes
   `VUID-RuntimeSpirv-x-06429`, `-y-06430` and `-z-06431`; for the product `VUID-RuntimeSpirv-x-06432`. The header's
   comment gives the three kinds of message word for word.
6. **The product in 64 bits.** Three `uint32_t` sizes multiplied in 32 bits wrap past 2³² − 1: 65536 x 65536 x 1 is
   2³², which wraps to 0, and 0 passes every limit. Make the first factor a `uint64_t`, and every multiplication after
   it is in 64 bits.
7. **Shared memory: one comparison.** `SharedMemoryFits` compares the bytes one group declares with the limit, "less
   than or equal to" again (VUID-RuntimeSpirv-Workgroup-06530). A comparison cannot fail: the header declares it
   `noexcept`.

@figure validate_flow

@plan
1. In `Compute.cpp`, `ValidateDispatch`: start an empty list of messages.
2. For each axis in turn, x, y, z (index `0` to `2`): if the group count on that axis is more than the limits'
   `maxWorkGroupCount` of that axis, add a message made of `"group count "`, the axis's letter, a space, the count,
   `" is more than maxComputeWorkGroupCount["`, the index, `"], "`, the limit, `" (VUID-vkCmdDispatch-"`, the axis's
   ending and `")"`. The endings: `"groupCountX-00386"`, `"groupCountY-00387"`, `"groupCountZ-00388"`.
3. Then for each axis in turn: if the local size on that axis is more than `maxWorkGroupSize` of that axis, add
   `"local size "`, the letter, a space, the size, `" is more than maxComputeWorkGroupSize["`, the index, `"], "`, the
   limit, `" (VUID-RuntimeSpirv-"`, the axis's ending and `")"`. The endings: `"x-06429"`, `"y-06430"`, `"z-06431"`.
4. Then multiply the three local sizes as 64-bit numbers. If the product is more than `maxWorkGroupInvocations`, add
   `"local size "`, the x size, `" x "`, the y size, `" x "`, the z size, `" is "`, the product,
   `" invocations, more than maxComputeWorkGroupInvocations, "`, the limit and `" (VUID-RuntimeSpirv-x-06432)"`.
5. Return the list. Every number is written in decimal, with `std::to_string`.
6. `SharedMemoryFits`: return whether the bytes given are at most the limits' `maxSharedMemorySize`.

@rules
the messages come in this order: the group counts, x, y, z; then the local sizes, x, y, z; then the product | the test of three violations (70000 groups on x and on y, a local size of 32 x 32 x 1 against 64 invocations) expects three messages, beginning `group count x`, `group count y` and `local size 32 x 32 x 1`. The product's message put first is caught (renders/mutations.out).
every problem, not the first | the header: "One message per violation, so a caller sees all of them at once"; the test with three violations expects all three. Returning before the product once any message was given is caught (renders/mutations.out).
a value at its limit fits; only one above it is a problem | "less than or equal to", in each rule's words. The test expects no message for 65535 groups on every axis, for a local size of 1024 x 1 x 1, or for 16 x 1 x 64 against a z limit of 64; and a GPU test records a dispatch of the device's own limit, and of one more, on each axis, and expects `ValidateDispatch` and the validation layer to agree on each. A count at its limit refused, and a product at its limit refused, are each caught (renders/mutations.out).
a group count above its axis's limit: `group count x 70000 is more than maxComputeWorkGroupCount[0], 65535 (VUID-vkCmdDispatch-groupCountX-00386)`, with `groupCountY-00387` for y and `groupCountZ-00388` for z | the header gives the form. The test compares the message for x whole; for y it looks for `group count y 65536`, `maxComputeWorkGroupCount[1], 65535` and `groupCountY-00387`; for z, `group count z 70000` and `groupCountZ-00388`. Y's VUID written as x's, and the count written where the limit goes, are each caught (renders/mutations.out).
a local size above its axis's limit: `local size x 1025 is more than maxComputeWorkGroupSize[0], 1024 (VUID-RuntimeSpirv-x-06429)`, with `y-06430` for y and `z-06431` for z | the header gives the form. The test looks for the x and y messages whole, and, for z, `local size z 65 is more than maxComputeWorkGroupSize[2], 64` and `z-06431`. Y's VUID written as x's, and the sizes not checked at all, are each caught (renders/mutations.out).
each axis against its own limit | the header: "Each axis against maxWorkGroupCount, each local size against maxWorkGroupSize". The test gives limits of 65535, 100 and 10 groups: 200 groups on x is no problem, 200 on y and 11 on z are, each naming its own limit; and a z size of 65 against a z limit of 64. Every count held to x's limit, and every size held to x's, are each caught (renders/mutations.out).
the product of the three local sizes, in 64 bits, above `maxWorkGroupInvocations`: `local size 32 x 32 x 1 is 1024 invocations, more than maxComputeWorkGroupInvocations, 256 (VUID-RuntimeSpirv-x-06432)` | the header: "the product of the local sizes against maxWorkGroupInvocations". The test compares the message whole, expects nothing at a limit of 1024, and, with every per-axis size limit at 2³² − 1, expects 65536 x 65536 x 1 to say `is 4294967296 invocations`. The product in 32 bits, the product not checked, and its VUID written as 06429 are each caught (renders/mutations.out).
`SharedMemoryFits` is the bytes at most `maxSharedMemorySize` | the header; VUID-RuntimeSpirv-Workgroup-06530 says "less than or equal to". The test expects 16384 and 32768 bytes to fit a limit of 32768, and 32769 and 49152 not to. Refusing at the limit is caught (renders/mutations.out).

@checks The test that compares `ValidateDispatch` with the validation layer, "ValidateDispatch refuses what the validation layer objects to", builds a pipeline to record its dispatches with, so it passes once Step 13 is written.

@hint
Three small arrays of text (the axis names, the count VUIDs, the size VUIDs) and two of numbers (the three counts, the
three sizes) turn six checks into two loops. Make the product from `uint64_t(localSize.x)`, so that every multiplication
after it is in 64 bits. `std::to_string` takes a `uint64_t` as well as a `uint32_t`.

@pseudo
ValidateDispatch(groups, localSize, limits):
    axis = "x", "y", "z"
    countVuid = "groupCountX-00386", "groupCountY-00387",
                "groupCountZ-00388"
    sizeVuid  = "x-06429", "y-06430", "z-06431"
    problems = empty
    for each axis i:
        if count[i] > limits.maxWorkGroupCount[i]:
            "group count x 70000 is more than maxComputeWorkGroupCount[0],
             65535 (VUID-vkCmdDispatch-groupCountX-00386)"
    for each axis i:
        if size[i] > limits.maxWorkGroupSize[i]:
            "local size x 1025 is more than maxComputeWorkGroupSize[0],
             1024 (VUID-RuntimeSpirv-x-06429)"
    invocations = x * y * z of localSize, in 64 bits
    if invocations > limits.maxWorkGroupInvocations:
        "local size 32 x 32 x 1 is 1024 invocations, more than
         maxComputeWorkGroupInvocations, 256 (VUID-RuntimeSpirv-x-06432)"
    return problems

SharedMemoryFits(bytes, limits) = bytes <= limits.maxSharedMemorySize

@mine

@seen

## Step 12 · The rest of the builder's setters {quick} `ComputePipelineBuilder& SetShader(std::span<const uint32_t> spirv);   ComputePipelineBuilder& SetShader(const Shaders::ShaderCode& code);   ComputePipelineBuilder& SetShader(VkShaderModule module);   ComputePipelineBuilder& SetShader(const Shaders::ShaderModule& module);   ComputePipelineBuilder& SetSpecialization(const Shaders::Specialization& specialization);   ComputePipelineBuilder& AddStageFlags(VkPipelineShaderStageCreateFlags flags);   ComputePipelineBuilder& AddDescriptorSetLayout(VkDescriptorSetLayout layout);   ComputePipelineBuilder& AddDescriptorSetLayout(const Descriptors::DescriptorSetLayout& layout);   ComputePipelineBuilder& AddLayoutFromReflection(const Shaders::ReflectionResult& reflection);   ComputePipelineBuilder& SetLayout(VkPipelineLayout layout);   ComputePipelineBuilder& SetCache(VkPipelineCache cache);   ComputePipelineBuilder& SetCache(const PipelineCache& cache);   ComputePipelineBuilder& SetDebugName(std::string name);   ComputePipelineBuilder& Reset();`

@job
The setters of `ComputePipelineBuilder` that Lesson 21 did not write, each filling its `ComputePipelineDesc`: three more
ways to give the one shader (SPIR-V words, a `ShaderCode`, a module of yours, as a handle or a `ShaderModule`), its
specialization and stage flags, the [[layout]]'s pieces (set layouts, push-constant ranges from reflection, or a whole
[[layout]] of yours), a pipeline cache, a name, and `Reset`. Each returns the builder. They go in
`frg/src/Pipelines/GraphicsPipelineBuilder.cpp`, after Lesson 21's compute setters.

@idea
1. **One shader, replaced whole.** A compute pipeline has one shader, so a `SetShader` does not add a stage, as the
   graphics builder's `AddShader` does: it puts a fresh `ShaderStageDesc` in place of the old one. Nothing of an earlier
   shader is left behind for `Build` to find. That matters because `Build` (Step 13) tries a module before words or a
   file: a module left from an earlier call would win over words given later.
2. **Fresh means compute, and first.** A `ShaderStageDesc` made fresh is of stage `ShaderStage::Vertex`, its default,
   so each `SetShader` sets the stage to `ShaderStage::Compute` after replacing it. Replacing also resets what belongs
   to the shader: its entry point, its specialization and its stage flags. So those are set after `SetShader`, as the
   header says; Lesson 21's `SetShader` from a file ([Lesson 21](lesson:21#step-25), Step 25) already works this way.
3. **What each form keeps.** Words are copied into the shader's `spirv`. A `ShaderCode`, what `LoadShaderCode` or
   `CompileGlsl` gives ([Lesson 21](lesson:21#step-10), Steps 10 and 9: the code, or an error), has its `spirv` copied
   the same way. A `VkShaderModule` is kept in `module` as it is: yours,
   used by `Build` and never destroyed, so one module can serve many pipelines. The `ShaderModule` form is the handle
   form, given the module's `Handle()`.
4. **A pointer, flags, a list.** `SetSpecialization` keeps a pointer to your `Specialization`: Lesson 21's
   `ShaderStageDesc` holds a pointer, so the data must live until `Build` returns, as the header says. `AddStageFlags`
   adds its bits to those already there. `AddDescriptorSetLayout` appends to the set layouts, and Vulkan numbers the
   sets by their place in that list: the first added is set 0. Its `DescriptorSetLayout` form calls the handle form
   with `Handle()`, as [Lesson 30](lesson:30#step-16), Step 16 wrote the graphics builder's.
5. **Push constants from reflection.** `ReflectSpirv` ([Lesson 17](lesson:17#step-14), Step 14) gives a
   `ReflectionResult`, whose `pushConstantSize` is the bytes of the shader's push block, 0 when it has none. A compute
   pipeline has one stage, so the range is the compute stage's, from offset 0, and `AddPushConstantRange` (Lesson 21,
   Step 25) adds it. A range of 0 bytes is invalid (VUID-VkPushConstantRange-size-00296), so a shader with no push block
   adds nothing.
6. **One field each, and Reset.** `SetLayout`, both `SetCache`s and `SetDebugName` store one field each; the
   `PipelineCache` form stores the cache's `Handle()` ([Lesson 47](lesson:47#step-10), Step 10, which gives the
   `VkPipelineCache`), as [Lesson 47](lesson:47#step-13), Step 13 did for the graphics builder. `Reset` puts back a default `ComputePipelineDesc`, whose shader is of stage `ShaderStage::Compute` already,
   so one builder can make many pipelines. Every setter returns the builder, so the calls chain.

@plan
1. In `GraphicsPipelineBuilder.cpp`, after Lesson 21's compute setters. `SetShader` from words: replace the
   description's shader with a new `ShaderStageDesc`, set its stage to `ShaderStage::Compute`, and copy the words into
   its `spirv`.
2. `SetShader` from a `ShaderCode`: the same, copying the code's `spirv`. `SetShader` from a `VkShaderModule`: the
   same, keeping the handle in the shader's `module`.
3. `SetShader` from a `ShaderModule`: return what the handle form gives for the module's `Handle()`.
4. `SetSpecialization`: store the address of the specialization given in the shader's `specialization`.
   `AddStageFlags`: OR the flags given into the shader's `flags`.
5. `AddDescriptorSetLayout` of a handle: append it to the description's `setLayouts`. Of a `DescriptorSetLayout`:
   return what the handle form gives for its `Handle()`.
6. `AddLayoutFromReflection`: if the reflection's `pushConstantSize` is `0u`, change nothing. Otherwise call
   `AddPushConstantRange` with `VK_SHADER_STAGE_COMPUTE_BIT`, offset `0u` and that size.
7. `SetLayout`, `SetCache` of a handle and `SetDebugName`: store what was given in the description's `layout`, `cache`
   and `debugName` (move the name in). `SetCache` of a `PipelineCache`: return what the handle form gives for its
   `Handle()`.
8. `Reset`: make the description a default `ComputePipelineDesc`.
9. Every setter returns the builder itself.

@rules
each `SetShader` that takes words, code or a handle replaces the shader with a fresh `ShaderStageDesc` before storing what it was given | the header: "Each SetShader replaces the shader". A module left behind would win over the words given later (Step 13 tries the module first). The test gives a module and then words, and expects no module; a file and then a module, and expects no file. Words, code and a module that each keep the earlier shader are each caught (renders/mutations.out).
the shader's stage is `ShaderStage::Compute` | a fresh `ShaderStageDesc` is of stage `ShaderStage::Vertex`. The test reads the stage after `SetShader` with words. The stage left at Vertex is caught (renders/mutations.out).
so `SetShader` comes first: it resets the entry point, the specialization and the stage flags | the header: "Each SetShader replaces the shader, and with it the entry point, the specialization and the stage flags: call it first, then those." So `SetShader(words).SetSpecialization(s)` keeps the specialization, and `SetSpecialization(s).SetShader(words)` loses it. The test sets all three, then gives words, and expects the entry point `main`, no specialization and no flags. Words that keep the specialization are caught (renders/mutations.out).
words are copied into `spirv`; a `ShaderCode`'s `spirv` is copied into `spirv`; a `VkShaderModule` is kept in `module` | the header: "Code from LoadShaderCode or CompileGlsl: its SPIR-V is kept, as words are." The test checks each: the words' count, the code's words, the handle. The code's words not kept is caught (renders/mutations.out).
`SetShader(const ShaderModule&)` is the handle form with the module's `Handle()` | a module kept as a handle is yours: `Build` uses it and never destroys it. The test of Step 13 builds with a `ShaderModule` and runs the pipeline. That form ignoring its module is caught (renders/mutations.out).
`SetSpecialization` keeps a pointer to it | the header: "Keep specialization alive until Build returns". The test checks the pointer is the address of its own `Specialization`. A `SetSpecialization` that stores nothing is caught (renders/mutations.out).
`AddStageFlags` adds to the flags | the test adds two flags and expects both, in the description and in `MakeComputePipelineCreateInfo`'s stage. Flags that replace those there are caught (renders/mutations.out).
`AddDescriptorSetLayout` appends to `setLayouts`; the `DescriptorSetLayout` form calls the handle form with `Handle()` | the specification numbers the sets by their place in `pSetLayouts`. The description test reads a handle back; the GPU tests give the set layout as a `DescriptorSetLayout` and run the pipeline through it. A set layout that is never stored is caught (renders/mutations.out).
`AddLayoutFromReflection` adds one push-constant range, stage `VK_SHADER_STAGE_COMPUTE_BIT`, offset 0, of `pushConstantSize` bytes, and nothing when that size is 0 | the header: "Push-constant ranges from reflection". A range of 0 bytes is invalid (VUID-VkPushConstantRange-size-00296). The test reflects a shader with 4 bytes and expects one range of the compute stage and 4 bytes, and one with no push block and expects no range. The reflection ignored, and an empty range added, are each caught (renders/mutations.out).
`SetLayout`, both `SetCache`s and `SetDebugName` each store one field; the `PipelineCache` form stores its `Handle()` | the test reads each back: the [[layout]], the name, the cache handle, and a real cache's handle. Each of the four ignoring what it was given is caught (renders/mutations.out).
`Reset` makes the description a default `ComputePipelineDesc` | the test expects the push ranges and the set layouts empty, the [[layout]] and the cache null, no name, no flags, no specialization, and the stage `ShaderStage::Compute`. A `Reset` that does nothing is caught (renders/mutations.out).

@checks `SetShader(const ShaderModule&)` is checked by building with it, at Step 13: "A compute pipeline builds from each way of giving its shader".

@hint
A default `ShaderStageDesc{}` is of stage `ShaderStage::Vertex`: after replacing the shader, set the stage. A span's
words go into the vector with `assign` from its `begin()` to its `end()`. `AddPushConstantRange` (Lesson 21) adds a
range, so `AddLayoutFromReflection` can call it. `SetDebugName` takes its `std::string` by value: move it in.

@pseudo
SetShader(words):  shader = ShaderStageDesc{}; stage = Compute
                   shader.spirv = a copy of the words
SetShader(code):   shader = ShaderStageDesc{}; stage = Compute
                   shader.spirv = code.spirv
SetShader(module): shader = ShaderStageDesc{}; stage = Compute
                   shader.module = module          (yours: kept as is)
SetShader(ShaderModule m) = SetShader(m.Handle())

SetSpecialization(s): shader.specialization = &s
AddStageFlags(f):     shader.flags |= f
AddDescriptorSetLayout(handle): setLayouts += handle
AddDescriptorSetLayout(DescriptorSetLayout l) = the handle form, l.Handle()
AddLayoutFromReflection(r):
    if r.pushConstantSize == 0: nothing
    else: AddPushConstantRange(COMPUTE, 0, r.pushConstantSize)
SetLayout(l): layout = l       SetCache(c): cache = c
SetCache(PipelineCache c) = SetCache(c.Handle())
SetDebugName(n): debugName = n, moved in
Reset: desc_ = ComputePipelineDesc{}
every setter returns *this

@mine

@seen

## Step 13 · Build {think} `Core::Result<Pipeline> Build(const Devices::Device& device) const;`

@job
Make the compute pipeline the description says: the shader module, made here from the words or the file unless one
was given; the pipeline [[layout]], made here from the set layouts and push-constant ranges unless one was given; and
the pipeline, through the cache if one was set, named, and logged in one line saying what it was built from and how
long it took. It fails with `InvalidArgument` when there is no shader at all, and with the error of whatever Vulkan call
or shader load failed. In `GraphicsPipelineBuilder.cpp`, after Step 12's setters.

@idea
1. **The module: yours, or made here.** A module you gave (Step 12 kept its handle) is used as it is. With no module,
   no words and no file there is nothing to build: the caller's mistake, refused with `InvalidArgument` before the
   driver is handed a null module. With words or a file, `ModuleFor` ([Lesson 21](lesson:21#step-24), Step 24, a
   helper in this same file) gives a `ShaderModule`, or an error: words through `ShaderModule::Create` (Lesson 21, Step 11: a module, or an error), a file
   through `LoadShaderCode` (Lesson 21, Step 10: a `.spv` as it is, GLSL compiled), then `ShaderModule::Create`. That error was logged where it happened, so `Build` adds only its context,
   with `Error::Context` ([Lesson 10](lesson:10#step-15), Step 15, which adds a line saying what was being done).
2. **Who owns which module.** A module of yours is never destroyed here: the same module may build the next pipeline.
   A module made here is needed only until the pipeline exists ("A shader module can be destroyed while pipelines
   created using its shaders are still in use", in the specification's words), so it is kept in a `std::optional`
   declared in `Build`, which destroys it when `Build` returns, and is empty when the module was yours.
3. **The pipeline object, at the compute bind point.** `Pipeline`'s bind point is graphics by default. A compute
   pipeline bound there binds nothing at the compute point, and the dispatch has no pipeline. `ComputePipelineBuilder`
   is a friend of `Pipeline` ([Lesson 21](lesson:21#step-23), Step 23, whose members hold the bind point, the [[layout]]
   and the handle), so `Build` sets the bind point, and later the [[layout]] and the handle, itself.
4. **The [[layout]]: yours, or made here and owned.** A [[layout]] of yours goes into the pipeline with a
   `LayoutDeleter` (Lesson 21, Step 23, which destroys the [[layout]] only when it has a device) that has no device, so
   the pipeline never destroys it. Otherwise `vkCreatePipelineLayout` makes one
   from the set layouts and the push-constant ranges, and a `LayoutDeleter` with the device destroys it with the
   pipeline. This is Lesson 21's graphics `Build` again (Step 24).
5. **The create info, and what it points at.** `MakeComputePipelineCreateInfo` ([Lesson 21](lesson:21#step-25), Step
   25) gives the create info: the one stage, its entry point, its stage flags, your structures. A specialization
   reaches Vulkan through a pointer, the stage's `pSpecializationInfo`, to a `VkSpecializationInfo` that the
   `Specialization`'s `Info()` ([Lesson 21](lesson:21#step-12), Step 12) gives. Vulkan reads it during `vkCreateComputePipelines`, so it is declared in `Build`
   itself, where it outlives that call, not in a smaller block that ends before it.
6. **Through the cache, named, logged.** `vkCreateComputePipelines` is given the description's cache: a pipeline built
   through a cache leaves its code there for the next run ([Lesson 47](lesson:47)). The device's `SetObjectName`
   ([Lesson 15](lesson:15#step-11), Step 11, which does nothing for an empty name) names the pipeline. One Info line in
   the builder's category says what the shader came from and how long the build took: what a slow start or a wrong
   shader is found by, as the graphics builder's "Pipeline built" line is. A failure of `Build`'s own (no shader, a
   Vulkan call refused) gets the context "Could not build the compute pipeline" and is logged once, at Error, as the
   graphics builder's are with "Could not build the pipeline". The figure is the order.

@figure build_flow

@plan
1. Note the start time with `std::chrono::steady_clock`. Make a helper, a lambda, that adds the context
   `"Could not build the compute pipeline"` to an error, logs it with `LogError()` in the builder's category, and
   returns it.
2. Start from the shader's module, and the text `"a shader module"` for the log line. If there is no module: with no
   words and no file, return the helper's error of `ErrorCode::InvalidArgument` with
   `"the compute pipeline has no shader: SetShader with a file, SPIR-V or a module"`.
3. Otherwise call `ModuleFor` with the device and the shader (Lesson 21's helper; if you made the module inline there,
   move that code into a helper first). If it fails, add the same context to its error and return it, without logging
   it. If it works, the log text becomes `"SPIR-V, "`, the number of words and `" words"`, or for a file its path as
   given to `SetShader`, with `string()`; move the module into a `std::optional` declared in `Build`, and use its handle.
4. Make a `Pipeline`, and set its bind point to `VK_PIPELINE_BIND_POINT_COMPUTE`.
5. With a [[layout]] of yours, put it in the pipeline's [[layout]] holder with a `LayoutDeleter` that has no device.
   Otherwise call `vkCreatePipelineLayout` with the set layouts and the push-constant ranges; on a negative result,
   return the helper's error of `ErrorCode::VulkanCallFailed` naming `"vkCreatePipelineLayout"` with the result; else
   hold the new [[layout]] with a `LayoutDeleter` that has the device.
6. Make the create info with `MakeComputePipelineCreateInfo`, from the description, the module and the [[layout]].
   Declare a `VkSpecializationInfo` here, in `Build`'s own body. If the shader has a specialization, fill it from the
   specialization's `Info()` and point the create info's stage at it.
7. Call `vkCreateComputePipelines` with the device, the description's cache and the one create info. On a negative
   result, return the helper's error of `ErrorCode::VulkanCallFailed` naming `"vkCreateComputePipelines"` with the
   result.
8. Hold the new pipeline with a `PipelineDeleter` that has the device, and name it with the device's `SetObjectName`
   and the description's debug name.
9. Log one line with `LogInfo()` in the builder's category: `"Compute pipeline built: "`, the log text, and the time in
   milliseconds to one decimal, in brackets after a space (`" (0.6 ms)"`, say). Return the pipeline; a module made here is
   destroyed as `Build` returns.

@rules
a module of yours is used as it is; otherwise the words or the file become a module (`ModuleFor`) | the header: "The module (made here from the file or the SPIR-V, unless one was given, and destroyed here)". The test builds from a `ShaderCode`, a `ShaderModule`, a `VkShaderModule` and a `.spv` file, and each pipeline must write the shader's values. A module of yours ignored is caught (renders/mutations.out).
a module of yours is never destroyed | the header: only a module made here is "destroyed here". The test builds again with the same module after the first `Build`, inside a check for validation errors. A module of yours destroyed by `Build` is caught (renders/mutations.out).
a module made here is destroyed when `Build` returns | the header ("destroyed here"); the specification allows it while the pipeline lives. A module made here and never destroyed is caught: exactly the five tests that check for validation errors once their device is destroyed fail, while the test that compares with the layer, which also builds from words but does not make that check, passes (renders/mutations.out). What catches it is the layer's report when the test's device is destroyed; under layer 1.4.357, kept whole in renders/leak.out (that mutation run alone, with its full output), the first failing test's report reads `vkDestroyDevice(): VkDevice 0x55edd5137560 has 3 leaked objects that have not been destroyed.` then `VkShaderModule 0x110000000011, VkShaderModule 0x90000000009, VkShaderModule 0xe000000000e.`, citing VUID-vkDestroyDevice-device-05137 ("All child objects created on device that can be destroyed or freed must have been destroyed or freed prior to destroying device"). The handle values differ from run to run.
no module, no words and no file is `InvalidArgument`, logged once at Error | the header: "No shader is InvalidArgument", and a failure is logged once. The test expects the code and exactly one Error record. The refusal returned without being logged is caught (renders/mutations.out).
the bind point is `VK_PIPELINE_BIND_POINT_COMPUTE` | `Pipeline`'s default is graphics; bound there, a compute pipeline binds nothing at the compute point, and the dispatch has no pipeline. The test reads `BindPoint()`, and four tests run a pipeline. The graphics bind point is caught (renders/mutations.out).
a [[layout]] of yours is held with a `LayoutDeleter` that has no device, so the pipeline never destroys it; otherwise `vkCreatePipelineLayout` makes one from the set layouts and the push-constant ranges, owned by the pipeline | the header: "the [[layout]], yours or made from the set layouts and push-constant ranges". The test builds twice with a [[layout]] of its own, expects `Layout()` to be it each time, destroys it itself afterwards, and fails on any validation error, a [[layout]] destroyed twice among them; and the push constant another test pushes reaches the shader only if the range is in the [[layout]]. A [[layout]] of yours destroyed, a [[layout]] of yours ignored, and the push ranges left out of a [[layout]] made here, are each caught (renders/mutations.out).
with a specialization, the stage's `pSpecializationInfo` points at a `VkSpecializationInfo` made from its `Info()`, alive until `vkCreateComputePipelines` returns | the header: the create info "with the specialization"; the specification: `pSpecializationInfo` "must be a valid pointer to a valid VkSpecializationInfo structure" (VUID-VkPipelineShaderStageCreateInfo-pSpecializationInfo-parameter). The tests give constant 0 as 3 and expect `i * 3 + 100` in the buffer (the shader's default is 1), and give a local size of 32 through it and expect exactly the first 128 words written. The specialization left out is caught (renders/mutations.out). That it lives long enough is checked only by reading it: a pointer to memory that has gone may still read right.
`vkCreateComputePipelines` is given the description's cache | the header: "through the cache if one was set". On the course's GPU a pipeline built through a cache and one built without are the same, and its cache keeps nothing ([Lesson 47](lesson:47#step-2), Step 2), so a `Build` that passes no cache passes every test here (renders/mutations.out). Checked only by reading it.
a refused `vkCreatePipelineLayout` or `vkCreateComputePipelines` (a negative result) is `VulkanCallFailed`, naming the call, logged once at Error | the header: a failure is logged once. No test makes either call fail: a refused `vkCreateComputePipelines` returned without being logged passes every test (renders/mutations.out). For `vkCreatePipelineLayout` no mutation was run; no test makes it fail either. So this is checked only by reading it.
a shader that fails to load or compile is not logged again | the header: a failure is logged once, and it was, where it failed (`LoadShaderCode`, `CompileGlsl` or `ShaderModule::Create`); `Build` adds its context and returns it. No test of this lesson gives a shader that fails: one logged again passes every test (renders/mutations.out), so this is checked only by reading it.
on success, one line at Info, in the builder's category, "ComputePipeline": `Compute pipeline built: SPIR-V, 211 words (0.6 ms)` (a line of the simulation's run; the time differs from run to run); for a file, its path in place of `SPIR-V, 211 words`: the path as given to `SetShader`, its `string()`, which the test compares exactly; for a module of yours, `a shader module` | the header: it "Logs "Compute pipeline built: shaders/blur.comp (1.2 ms)" at Info (the file, or "SPIR-V, 812 words", or "a shader module")". The test looks for an Info record beginning with each of the three forms (with the count of 32-bit words, not of bytes); for the SPIR-V one it also expects the category "ComputePipeline" and `" ms)"` in it. A module logged as words, a file logged as words, no line, bytes in place of words, and the line at Debug, are each caught (renders/mutations.out).

@checks Six of the tests that start passing here fail on any validation error, so a [[layout]] or a module destroyed by mistake shows as an error, not only as a wrong value; five of them run the pipeline and read what it wrote. One of them checks a function you do not write: `RecordPushConstants`, given whole in `Commands/Recording.hpp`. It records `vkCmdPushConstants` with `sizeof(T)` as the size, so the size always matches the value pushed. A pointer or a span (it would push the address), a type that is not trivially copyable, one that is not a whole number of 4-byte words, or one over 128 bytes, does not compile. An offset that is not a multiple of 4, or bytes past 128 (the least push-constant room any Vulkan device has; a Vulkan 1.4 device has at least 256), is an assertion, and nothing is recorded. The push-constant range stays yours to add: `AddPushConstantRange` (Lesson 21).

@hint
`ComputePipelineBuilder` is a friend of `Pipeline`, so `Build` sets its `bindPoint_`, `layout_` and `pipeline_`
directly, as Lesson 21's graphics `Build` does. `LayoutDeleter{}` has no device and destroys nothing;
`LayoutDeleter{device.Handle()}` destroys. `SetObjectName` takes the handle as `reinterpret_cast<uint64_t>(handle)`. Log as Lesson 21's `Build` does, `LogInfo() << LogCategory() << ... << End()`:
`LogCategory()` is the builder's own: the header writes it out, returning "ComputePipeline". A
lambda that adds the context, logs and returns an error serves every failure of `Build`'s own. The time is
`std::chrono::steady_clock` read at the start and at the end; `"%.1f"` gives one decimal.

@pseudo
start = now
fail(e): e.Context("Could not build the compute pipeline");
         log e at Error; return e

module = desc_.shader.module;  what = "a shader module"
if module is null:
    if no words and no file:
        return fail(Error(InvalidArgument, "the compute pipeline has
                    no shader: SetShader with a file, SPIR-V or a module"))
    m = ModuleFor(device, desc_.shader)
    on failure: add the context and return it      (not logged again)
    what = "SPIR-V, N words", or the file's path
    keep m in a std::optional (destroyed when Build returns)
    module = m's handle

pipeline: bindPoint_ = COMPUTE
if desc_.layout: pipeline.layout_ = it, with an empty LayoutDeleter
else: layout = vkCreatePipelineLayout(set layouts, push ranges)
      on failure: return fail(Error(VulkanCallFailed, ...))
      pipeline.layout_ = it, with LayoutDeleter{device}

info = MakeComputePipelineCreateInfo(desc_, module, layout)
specialization = a VkSpecializationInfo, declared here
if desc_.shader.specialization:
    specialization = its Info()
    info.stage.pSpecializationInfo = &specialization
handle = vkCreateComputePipelines(device, desc_.cache, 1, &info)
on failure: return fail(Error(VulkanCallFailed, ...))
pipeline.pipeline_ = handle; name it with desc_.debugName
log at Info: "Compute pipeline built: " + what + " (0.6 ms)"
return pipeline

@mine

@seen

# Run the tests

## Step 14 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 55)
TestEngine.bat 55
REM this lesson and every one before it
TestEngine.bat 55 upto
```

@tests
An exact multiple needs exactly that many groups | the easy case
A remainder rounds up, never down | Step 3's rounding
One item still needs one group | the smallest problem
Rounding up does not overflow near the top of the range | Step 4's wrap, on every axis
A local size of zero does not divide by zero | 0 groups
QueryComputeLimits reads the device's limits, at least the specification's minimums | against the device
A dispatch within every limit produces no messages | the limits themselves pass
Too many groups on one axis is reported, with the numbers and the rule | the whole message
Each axis is checked against its own limit | y and z, counts and sizes
The invocation product is a separate limit | the product, in 64 bits
Several violations are all reported | all, in order
Shared memory is checked against its own limit | at the limit, a byte over
ValidateDispatch refuses what the validation layer objects to | against Vulkan's checks
The remaining compute setters land in the description, and Reset clears them | every setter
Each SetShader replaces the shader, and keeps what it was given | the four forms
A compute builder takes a real pipeline cache | `SetCache` with a cache
A compute pipeline built by the engine dispatches, and writes what its shader says | `Build` on the GPU
A compute pipeline builds from each way of giving its shader | words, code, modules, a file
A specialization constant and a push constant both reach a compute shader | both reach the shader
RecordPushConstants pushes a typed value, its size from its type | given: your Build makes the pipeline it pushes to
A workgroup size from a specialization constant needs maintenance4, and works with it | Step 7, on the GPU
Build says what it built, and refuses a pipeline with no shader | the log, and the refusal

**Done when** all 22 pass, and `TestEngine.bat 55 upto` passes too. Nine need a GPU; on a machine without one they are
skipped, and say so. The validation-layer test is skipped when the layer is not installed, and the `maintenance4` one on
a device without it.

@box At work
A compute dispatch in a renderer is worked out every frame: the size of a post-process pass from the render resolution,
which changes when the window does; a culling pass from the number of objects, which changes as they come and go. The
rounding runs each time, and the checks are cheapest where the size is decided. The rule to keep: write shaders against
the specification's minimums unless the device was asked first (`QueryComputeLimits`, Step 10), and when it was, choose
the size from what it answered.
@end

# Where this shows up next

- [Lesson 56](lesson:56) is the dispatch model from the shader's side: the built-ins, and which invocation does what.
- [Lesson 57](lesson:57) is workgroups and shared memory: memory a workgroup shares, as much as Step 5's
  `maxComputeSharedMemorySize` allows (at least 16384 bytes on every device).
