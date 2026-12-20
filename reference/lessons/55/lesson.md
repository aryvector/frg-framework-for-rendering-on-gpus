lesson: 55
title: Compute pipelines
emoji: 🧮
kind: Engine
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then five build steps. Step 11 is a good place to stop.
shape: 4

# Warm-up

One fixit from Lesson 54, about ten minutes. A colleague's sweep passes on a planted bug: before you open a hint, write
down which formats their `continue` leaves out, and whether `PlanUpload` counts those formats' bytes differently.

@fixit 54a

# Before you start

@outcome
Work that is not drawing: a pipeline of one shader, run as a grid of workgroups. How a problem's size becomes a number
of groups, what the device allows a dispatch and a group, and who tells you when a limit is passed. Your FRG gains
`Compute.hpp`'s four functions (the rounding, the device's limits and two checks) and the rest of Lesson 21's
`ComputePipelineBuilder`: nineteen functions, and 22 tests, 9 of which need your GPU.

**Time:** about two hours. Ten minutes of warm-up, thirty of reading with measurements, then five build steps. Step 11
is a good place to stop.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A pipeline with one stage {background}

**What it is for.** Much of a GPU's work draws nothing: blurring a picture, [[moving]] a hundred thousand particles,
deciding which objects are on screen. [Lesson 30](lesson:30#step-1) ran such work: `fill.comp`, a *compute shader*,
which runs on its own, not as part of a draw, and a *dispatch*, `vkCmdDispatch`, the command that runs it. Each run
wrote `i * 7 + 1` into word `i` of a buffer. The tests made that pipeline with plain Vulkan; this lesson writes FRG's
own builder for it.

**Where it sits.** A graphics pipeline ([Lesson 21](lesson:21#step-1)) is mostly state for fixed-function hardware:
how vertices are read, how triangles become pixels, how colours are blended. A compute pipeline has none of it. It is
one shader and the pipeline layout of what that shader can reach:

@figure one_stage

**One pipeline, by numbers.** Lesson 21 gave its description, `ComputePipelineDesc`, and
[Step 25](lesson:21#step-25) there wrote `MakeComputePipelineCreateInfo`: from the description it fills a
`VkComputePipelineCreateInfo` with one stage, always `VK_SHADER_STAGE_COMPUTE_BIT`, its module, its entry point, and
the [[layout]]. A compute pipeline is the same `Pipeline` type as a graphics one, bound with the same `Bind`, at the
other bind point, `VK_PIPELINE_BIND_POINT_COMPUTE`. What Lesson 21 did not write is what this lesson needs to run one:
the other ways to give the shader, `Build`, and the limits a dispatch must fit.

## Step 2 · Groups and invocations {background}

A compute shader runs as a grid. One run of `main()` is an
{{invocation|invocation|invocations|One run of a shader's main(): for one vertex, one pixel, or one place in a compute dispatch's grid. A compute invocation knows its place from built-ins such as gl_GlobalInvocationID.}}.
Invocations come in groups of a size the shader fixes, `layout(local_size_x = 64) in;`: 64 invocations a group. One
such group is a
{{workgroup|workgroup|workgroups|A group of invocations of a compute shader, of the size the shader declares (its local size, layout(local_size_x = 64) in;). A dispatch runs a number of whole workgroups on each axis.}},
and its size is the *local size*. `vkCmdDispatch(commandBuffer, x, y, z)` says how many workgroups run on each axis:
"a global workgroup consisting of groupCountX × groupCountY × groupCountZ local workgroups is assembled", in the
specification's words. Each invocation knows where it is, from *built-ins*, variables the GPU fills in for each run
([Lesson 02](lesson:2#step-3)):

@figure grid

So a problem of so many items, pixels or particles, becomes two numbers: the local size, fixed in the shader, and the
group count, worked out for each dispatch from the problem's size. [Lesson 56](lesson:56) is the dispatch from the
shader's side; this lesson is the arithmetic, and the checks a program makes before it records a dispatch.

## Step 3 · Measured: rounding down, rounding up {background}

1000 items at 64 a group is 15.6 groups. A dispatch takes whole groups, so the count is 15 or 16. A compute shader
writes `i + 1` into word `i` of a buffer of 1100 words, `i` being `gl_GlobalInvocationID.x`. It is dispatched both ways
on the course's GPU (`renders/measure55.cpp`, a plain Vulkan program; `renders/make.py` builds it with cl and runs it):

@terminal renders/make.out 6-9

@figure rounding

Rounded down, 40 items are never run, and nothing says so: the last 40 words are whatever was there before. Rounded
up, every item runs, and so do 24 invocations past the end of the problem, which write the 24 words after it: in a real
program, another object's. So the count rounds up, and the shader has a *bounds check*, `if (i >= count) return;`,
the count given to it in a push constant, a few bytes handed to the dispatch without a buffer
([Lesson 04](lesson:4#step-1)). The rounding is the framework's (Step 9); the check is the shader's.

## Step 4 · The rounding that wraps {background}

The usual way to round up is `(n + local - 1) / local`. It adds before it divides, and a `uint32_t` sum past 2³² − 1
wraps to a small number. Near the top of the range, on the CPU:

@terminal renders/make.out 10-12

4,294,967,295 items at 64 a group: the sum wraps to 62, and 62 / 64 is 0 groups, a dispatch that does nothing.
Dividing first and adding one for a remainder, `n / local + (n % local != 0)`, never makes a number larger than `n`,
and gives 67,108,864. No real picture is that large, but a count read from a file or worked out from other counts can
be anything, and the wrong rounding fails without a word.

## Step 5 · What the device allows {background}

A dispatch must fit four limits of `VkPhysicalDeviceLimits`:

- the groups on each axis, `maxComputeWorkGroupCount`
- the local size on each axis, `maxComputeWorkGroupSize`
- the invocations of one group, the three sizes multiplied, `maxComputeWorkGroupInvocations`
- the *shared memory* one group declares, `maxComputeSharedMemorySize` (memory the invocations of one group share;
  [Lesson 57](lesson:57) teaches it)

The course's GPU:

@terminal renders/make.out 1-5

Every device has at least the specification's minimums: 65535 groups on each axis; a local size of 128, 128 and 64;
128 invocations a group; 16384 bytes of shared memory. The framework accepts a Vulkan 1.3 device
([Lesson 06](lesson:6)), so those are all it can count on. The product is a limit of its own: 32 by 32 by 1 is inside
every per-axis minimum, and is 1024 invocations, eight times the minimum's 128. A shader written against the minimums
runs everywhere; one written against this GPU's 1024 may not.

@details Deeper: the larger minimums of Vulkan 1.4 and the Roadmap profiles
The specification's "Required Limits" table (1.4.357) raises some of them for a Vulkan 1.4 device and for the Roadmap
2022 profile: 256 invocations a group, and a local size of 256, 256 and 64. The Roadmap 2026 profile asks for 32768
bytes of shared memory. FRG asks only for Vulkan 1.3, so none of these is promised to it.
@end

## Step 6 · Measured: passing a limit {background}

Each limit passed in turn on the course's GPU, with validation layer 1.4.357, the checking layer between a program and
the driver ([Lesson 10](lesson:10#step-5)). It reports to a *messenger*, the function it calls with each message
([Lesson 10, Step 9](lesson:10#step-9)); this program's messenger returns `VK_FALSE`, which lets a reported call go on
to the driver. The dispatch was recorded into a command buffer, a list of commands a queue runs once it is
submitted ([Lesson 15](lesson:15#step-4)); this one never was:

@terminal renders/make.out 13-32

@figure who_reports

The layer finds each one: a group count when the dispatch is recorded; a local size, the product and the shared memory
when the pipeline is made. At exactly the shared memory limit it says nothing, and a test of this lesson finds the same
for a group count at its limit. Each pipeline still says `VK_SUCCESS`, because this messenger lets the call go on.

Without the layer, two of the same pipelines. The 1025 by 1 one is past both the size on x and the invocations of
a group; the other has 32772 bytes of shared memory:

@terminal renders/make.out 61-65

The driver made both. A pipeline or a dispatch past a limit is not an error Vulkan reports: it is invalid usage, and
what a driver does with it is undefined. A dispatch of too many groups was never submitted here: running it would show
only what this one driver does. So the framework reads the limits (Step 10) and checks a dispatch against them
(Step 11), for a program to call before it records a dispatch. The checks' messages name the axis, the number, the
limit and the rule. Nothing in FRG calls them for you: the apps of later lessons ([Lesson 56](lesson:56) is the
first) call them before they dispatch.

@details Deeper: the layer's whole messages, and the tests' messenger
The program above keeps only each message's VUID, the specification's name for the rule broken
([Lesson 03](lesson:3#step-6)). The layer's whole message names the call, the value and the limit. Below, the same
program prints each message whole (`renders/whole.out`, layer 1.4.357): the dispatch, the 1025 by 1 pipeline's size
on x, and the shared memory. Each message then goes on to quote the specification.

@terminal renders/whole.out 15-18

@terminal renders/whole.out 33-36

@terminal renders/whole.out 96-99

The specification's words for each rule, as the layer quotes them:

@terminal renders/make.out 36-58

The tests' messenger returns `VK_TRUE` instead, which makes the layer stop the call it reports. Run that way, the same
program got `VK_ERROR_VALIDATION_FAILED` from `vkCreateComputePipelines` for each of the five pipelines past a limit,
and `VK_SUCCESS` for the one at the limit (`renders/stop.out`, layer 1.4.357):

@terminal renders/stop.out 15-17
@end

## Step 7 · A size from the device {background}

A local size in the shader is fixed when the shader is compiled. To let the device choose it, the shader gives it as a
*specialization constant*, a constant in a shader whose value is chosen when the pipeline is built
([Lesson 21](lesson:21#step-12), Step 12). The shader declares `layout(local_size_x_id = 0) in;`, and the pipeline
sets constant 0 through that lesson's `Specialization`. How glslang writes that size depends on the Vulkan version it
compiles for (`renders/sized.comp`, compiled with the SDK's glslangValidator and disassembled with its `spirv-dis`):

@terminal renders/make.out 66-70

For Vulkan 1.2 it is `LocalSize` and a `WorkgroupSize` built-in; for 1.3 it is `LocalSizeId`, and of that the
specification says: "If Execution Mode LocalSizeId is used, maintenance4 must be enabled"
(VUID-RuntimeSpirv-LocalSizeId-06434). `maintenance4` is a *feature*: an optional capability a device must be asked for
when it is made ([Lesson 06](lesson:6)). FRG's `CompileGlsl` compiles for Vulkan 1.3, and FRG's `DeviceBuilder` does not
ask for `maintenance4`. Such a pipeline, made on a device without it, under the layer and this program's messenger:

@terminal renders/make.out 33-35

The layer reports it when the shader module is made, before there is a pipeline. Under the tests' messenger that call
is stopped, so FRG's `Build` fails there: Step 13's further cases show the error.

To use such a size, ask for `maintenance4` as [Lesson 47](lesson:47#step-7), Step 7 asked for
`pipelineCreationCacheControl`: set it in a `VkPhysicalDeviceVulkan13Features` of your own and give that to
`DeviceBuilder::AddExtensionStruct`. Then the layer is quiet; the test "A workgroup size from a specialization constant
needs maintenance4, and works with it" does exactly that. A size from a plain `local_size_x = 64` needs nothing.

@details Deeper: the module refused, under the tests' messenger
The layer's whole message (`renders/whole.out`, the same run):

@terminal renders/whole.out 111-113

Under the tests' messenger the layer stops `vkCreateShaderModule`, so no module is made. The program then gives
`vkCreateComputePipelines` a null module, which is a second error, 08771 (`renders/stop.out`, layer 1.4.357; its
whole message is `renders/whole.out`, lines 263 to 266):

@terminal renders/stop.out 33-35
@end

# Part 2 · Where the code goes

## Step 8 · Two files {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Pipelines/Compute.cpp` (new) | `DispatchFor`, `QueryComputeLimits`, `ValidateDispatch`, `SharedMemoryFits` | 9 to 11 |
| `frg/src/Pipelines/GraphicsPipelineBuilder.cpp` (yours, from Lesson 21) | the rest of `ComputePipelineBuilder`, after Lesson 21's part of it | 12, 13 |

Both files belong to the [[Pipelines]] module, so every function of this lesson goes inside its namespace,
`FRG::Pipelines`. `Compute.cpp` starts as `frg/src/README.md` says every `.cpp` does: the module's `Pch.hpp`, then its
own header, `Pipelines/Compute.hpp`. Its four functions use nothing of another module, so it needs no `using` line.
`GraphicsPipelineBuilder.cpp` already has at its top everything Steps 12 and 13 use, from Lessons 21, 30 and 47.

`Compute.hpp` is given, with `ComputeLimits` and `DispatchSize`. Run `TestEngine.bat 55` before writing anything. All
22 tests wait, for nineteen functions, each named with the file it goes in:

@terminal sim/step-0.txt 51-79

Thirteen of the tests need no GPU; nine need one. From Step 10 on, `device` in the traces is a `Device` made as the
tests make one: validation layer 1.4.357, under a messenger that returns `VK_TRUE`.

# Part 3 · Build it

## Step 9 · Rounding a problem into workgroups {quick sim=9} `DispatchSize DispatchFor(DispatchSize problem, DispatchSize localSize) noexcept;`

`DispatchFor` turns a problem's size into the group count of a dispatch, axis by axis: rounded up (Step 3), without
the wrap (Step 4). `DispatchSize`, given in `Compute.hpp`, is three `uint32_t`, `x`, `y` and `z`, each 1 unless set:

```
DispatchSize local{64u, 1u, 1u};                              // a group of 64 on x, 1 on y and z
DispatchSize a = DispatchFor({1000u, 1u, 1u}, local);         // x 16, y 1, z 1: 15 groups, one more for the 40 left
DispatchSize b = DispatchFor({1024u, 1u, 1u}, local);         // x 16: exactly 16 groups, nothing left over
DispatchSize c = DispatchFor({4294967295u, 1u, 1u}, local);   // x 67108864, never Step 4's 0
DispatchSize d = DispatchFor({256u, 256u, 1u}, {0u, 8u, 1u}); // x 0, y 32, z 1: no work a group, no groups
```

**The contract.** Each axis is its items divided by its local size, plus one when that leaves a remainder; a local
size of 0 gives 0 groups on that axis. Nothing can fail: it returns the counts themselves.

Each axis is worked from its own two numbers: a picture is rarely square. Further cases, the tests' own:

| Problem | Local size | Groups |
|---|---|---|
| 250 × 250 × 1 | 8 × 8 × 1 | 32 × 32 |
| 256 × 256 × 1 | 8 × 8 × 1 | 32 × 32 |
| 1 × 1 × 1 | 8 × 8 × 1 | 1 × 1 |
| 4294967233 (2³² − 63, the first count the usual rounding wraps) on x | 64 on x | 67108864 on x |
| 4294967295 on x | 1 on x | 4294967295 on x |
| 4294967295 on y alone, then on z alone | 64 on that axis | 67108864 on that axis |
| 256 × 256 × 5 | 8 × 8 × 0 | z 0 |

@byhand
Q: A version that rounds down, the items divided by the local size and nothing more. What is `a`?
A: x 15: the 40 items past 960 never run, as in Step 3. The tests of a remainder, of one item and of the top of the range fail (`renders/mutations.out`, "09 dispatch: rounded down").
Q: A version with the usual rounding, `(items + local - 1) / local`. What is `c`?
A: x 0: the sum wraps (Step 4). Only the test of the top of the range fails: every other case is far from 2³².
Q: A version that rounds y with x's local size. What is `d`?
A: y 0: x's local size is 0. The tests of the top of the range and of a local size of 0 fail.
Q: A version that gives 1 group for a local size of 0. What is `d`?
A: x 1: one group of no work. "A local size of zero does not divide by zero" fails.

**Also required.** The header declares `DispatchFor` `noexcept`, and the definition must say so too. MSVC 19.51
refuses a definition without it, with `error C2382`: "redefinition; different exception specifications".

**Write** `DispatchFor` in `frg/src/Pipelines/Compute.cpp`, a new file (Step 8).

@details Need a reminder? Dividing whole numbers
`1000u / 64u` is 15: the part after the point is dropped. `1000u % 64u` is what is left over, 40. Both divide by the
second number, and in C++ dividing a whole number by 0 is undefined behaviour, never a 0.
@end

@nudge
What are 1000 / 64 and 1000 % 64, and which of the two says a sixteenth group is needed?

@nudge
Which two numbers decide the count on y?

@nudge
Where must the check for a local size of 0 go: before the division, or after it?

@mine

@seen Five: every rounding case, the top of the range on each axis, and a local size of 0.

## Step 10 · The device's limits {quick sim=10} `ComputeLimits QueryComputeLimits(VkPhysicalDevice physical) noexcept;`

`QueryComputeLimits` reads a physical device's four compute limits (Step 5) into a `ComputeLimits`, given in
`Compute.hpp`: `maxWorkGroupCount[3]`, `maxWorkGroupSize[3]`, `maxWorkGroupInvocations` and `maxSharedMemorySize`, every
field 0 until set. `vkGetPhysicalDeviceProperties` fills a `VkPhysicalDeviceProperties`, whose `limits` member, a
`VkPhysicalDeviceLimits`, holds them as `maxComputeWorkGroupCount` and the rest:

```
ComputeLimits limits = QueryComputeLimits(device.PhysicalHandle());
    // maxWorkGroupCount 65535, 65535, 65535; maxWorkGroupSize 1024, 1024, 1024;
    // maxWorkGroupInvocations 1024; maxSharedMemorySize 32768: Step 5's numbers
```

**The contract.** Each field is the device's own, each axis from the same axis of the device's limit. It cannot fail:
a physical device's properties can always be read.

`ComputeLimits` holds these four and nothing else of the device, so Step 11's checks can be given the device's numbers,
or made-up ones with no GPU, as most of the tests do.

@byhand
Q: A version that copies `maxComputeWorkGroupSize` into `maxWorkGroupCount`. What is `limits.maxWorkGroupCount[0]`?
A: 1024, the size's. The test that compares every field with the device's fails, and so does the one that compares `ValidateDispatch` with the validation layer.
Q: A version that copies axis 0 of each limit into all three axes. What is `limits`, and does a test notice?
A: The same as the right one: this GPU's three axes are equal. Every test passes (`renders/mutations.out`, both "of x for all" lines); a GPU whose z size is 64 would catch it. Checked only by reading it.
Q: A version that never sets `maxWorkGroupInvocations`. What is it?
A: 0, the field's start. The test that compares it with the device's 1024 fails.

**Write** `QueryComputeLimits` in `Compute.cpp`.

@nudge
Which member of `VkPhysicalDeviceProperties` holds the limits?

@nudge
Two of the four limits are three numbers each. How do you copy both with one loop?

@mine

@seen Six: the limits, each the device's own and at least the specification's minimum.

## Step 11 · Checking a dispatch {think sim=11} `std::vector<std::string> ValidateDispatch(DispatchSize groups, DispatchSize localSize, const ComputeLimits& limits);   bool SharedMemoryFits(uint32_t bytesPerGroup, const ComputeLimits& limits) noexcept;`

`ValidateDispatch` says why a dispatch does not fit a device: one message for each limit of Step 5 that its group count
or its local size passes, and none when it fits. `SharedMemoryFits` says whether the shared memory one group declares
fits. Without the validation layer, nothing else says either (Step 6). With Step 10's `limits` for the course's
GPU:

```
std::vector<std::string> fits = ValidateDispatch({16u, 1u, 1u}, {64u, 1u, 1u}, limits);   // empty: Step 3's dispatch
std::vector<std::string> edge = ValidateDispatch({65535u, 65535u, 65535u}, {1024u, 1u, 1u}, limits);
    // empty: at a limit fits
std::vector<std::string> big = ValidateDispatch({1u, 1u, 1u}, {1025u, 1u, 1u}, limits);
    // big[0] "local size x 1025 is more than maxComputeWorkGroupSize[0], 1024 (VUID-RuntimeSpirv-x-06429)"
    // big[1] "local size 1025 x 1 x 1 is 1025 invocations, more than maxComputeWorkGroupInvocations, 1024 (VUID-RuntimeSpirv-x-06432)"
std::vector<std::string> three = ValidateDispatch({70000u, 70000u, 1u}, {32u, 64u, 1u}, limits);
    // three[0] "group count x 70000 is more than maxComputeWorkGroupCount[0], 65535 (VUID-vkCmdDispatch-groupCountX-00386)"
    // three[1] "group count y 70000 is more than maxComputeWorkGroupCount[1], 65535 (VUID-vkCmdDispatch-groupCountY-00387)"
    // three[2] "local size 32 x 64 x 1 is 2048 invocations, more than maxComputeWorkGroupInvocations, 1024 (VUID-RuntimeSpirv-x-06432)"
bool atLimit = SharedMemoryFits(32768u, limits);              // true
bool over = SharedMemoryFits(32772u, limits);                 // false: Step 6's 32772 bytes
```

**The contract.** One message for each limit passed, in a fixed order: the group counts x, y, z; the local sizes x,
y, z; the product. A value at its limit fits. `SharedMemoryFits` is whether the bytes are at most the limit.

Each message names the axis, the value, the limit by its
Vulkan name and index, and the rule's VUID, so a search finds the rule. The VUIDs, for x, y and z:

| A message for | VUIDs |
|---|---|
| a group count | `VUID-vkCmdDispatch-groupCountX-00386`, `-groupCountY-00387`, `-groupCountZ-00388` |
| a local size | `VUID-RuntimeSpirv-x-06429`, `-y-06430`, `-z-06431` |
| the product of the three sizes | `VUID-RuntimeSpirv-x-06432`, one rule |

Each rule says "less than or equal to", which is why a value at its limit fits; shared memory's is
VUID-RuntimeSpirv-Workgroup-06530. The product is a limit of its own (Step 5), and it can pass 32 bits: 65536 ×
65536 × 1 is 2³². Further cases, the tests' own, with limits of 65535 groups on each axis, local sizes of 1024, 1024
and 64, 1024 invocations and 32768 bytes, unless the first column changes them:

| Dispatch: groups, local size | Messages |
|---|---|
| 1 × 1 × 1, 16 × 1 × 64 | none: z at its limit |
| 1 × 1 × 1, 1 × 1 × 65 | one: `local size z 65 is more than maxComputeWorkGroupSize[2], 64 (VUID-RuntimeSpirv-z-06431)` |
| 1 × 65536 × 1, 1 × 1 × 1 | one: `group count y 65536 is more than maxComputeWorkGroupCount[1], 65535 (VUID-vkCmdDispatch-groupCountY-00387)` |
| group limits 65535, 100 and 10: 200 × 1 × 1, then 1 × 200 × 1, then 1 × 1 × 11 | none; then `group count y 200 is more than maxComputeWorkGroupCount[1], 100 (...)`; then `group count z 11 is more than maxComputeWorkGroupCount[2], 10 (...)` |
| invocation limit 256: 1 × 1 × 1, 32 × 32 × 1 | one: `local size 32 x 32 x 1 is 1024 invocations, more than maxComputeWorkGroupInvocations, 256 (VUID-RuntimeSpirv-x-06432)`; with a limit of 1024, none |
| every size limit 2³² − 1: 1 × 1 × 1, 65536 × 65536 × 1 | one, which says `is 4294967296 invocations` |
| `SharedMemoryFits` of 16384, 32768, 32769, 49152 | true, true, false, false |

@byhand
Q: A version that compares each group count with `>=`. What is `edge`?
A: Three messages, one for each axis's count: a value at its limit is refused. The test of a dispatch within every limit fails, and so does the one that compares with the validation layer, which is quiet at a limit.
Q: A version that multiplies the three sizes as `uint32_t`. What does the 65536 × 65536 × 1 row give?
A: No message: 2³² wraps to 0, and 0 passes. "The invocation product is a separate limit" fails.
Q: A version that returns the list before the product whenever a count or a size message is already in it. What is `three`?
A: Its two count messages; the product's is missing. "Several violations are all reported" fails.
Q: A version that holds every count to `maxWorkGroupCount[0]`. What do the rows with group limits 65535, 100 and 10 give?
A: No message for any of the three: 200 and 11 are under 65535. "Each axis is checked against its own limit" fails.
Q: A `SharedMemoryFits` that uses `<`. What is `atLimit`?
A: false. "Shared memory is checked against its own limit" fails.

**Also required.** Every number in a message is written in decimal, with `std::to_string`.

**Write** `ValidateDispatch` and `SharedMemoryFits` in `Compute.cpp`.

@details Need a reminder? Joining text, and 64-bit products
`std::string("group count ") + "x" + " " + std::to_string(70000u)` is `"group count x 70000"`: a `std::string` on the
left makes each `+` join text. Two `uint32_t` multiply in 32 bits and wrap past 2³² − 1; once one factor is a
`uint64_t`, as in `uint64_t(a) * b`, the product is worked in 64 bits.
@end

@nudge
`three` breaks three rules at once. What must the function do after it finds the first?

@nudge
At exactly 65535 groups, is a dispatch allowed? Which words of the rule say so?

@nudge
What is 65536 × 65536 as a `uint32_t`?

@mine

@seen Twelve: every message, at and past each limit, in order, and shared memory. A good place to stop.
"ValidateDispatch refuses what the validation layer objects to" waits for Step 13: it builds a pipeline to record its
dispatches with.

## Step 12 · The rest of the builder's setters {quick sim=12} `ComputePipelineBuilder& SetShader(std::span<const uint32_t> spirv);   ComputePipelineBuilder& SetShader(const Shaders::ShaderCode& code);   ComputePipelineBuilder& SetShader(VkShaderModule module);   ComputePipelineBuilder& SetShader(const Shaders::ShaderModule& module);   ComputePipelineBuilder& SetSpecialization(const Shaders::Specialization& specialization);   ComputePipelineBuilder& AddStageFlags(VkPipelineShaderStageCreateFlags flags);   ComputePipelineBuilder& AddDescriptorSetLayout(VkDescriptorSetLayout layout);   ComputePipelineBuilder& AddDescriptorSetLayout(const Descriptors::DescriptorSetLayout& layout);   ComputePipelineBuilder& AddLayoutFromReflection(const Shaders::ReflectionResult& reflection);   ComputePipelineBuilder& SetLayout(VkPipelineLayout layout);   ComputePipelineBuilder& SetCache(VkPipelineCache cache);   ComputePipelineBuilder& SetCache(const PipelineCache& cache);   ComputePipelineBuilder& SetDebugName(std::string name);   ComputePipelineBuilder& Reset();`

Lesson 21 gave `ComputePipelineBuilder` five setters, `SetShader` from a file among them. The rest fill the same
`ComputePipelineDesc`: its `shader`, a `ShaderStageDesc` (Lesson 21: stage, file, `spirv` words, `module`, entry point,
a pointer to a specialization, stage flags), and its `setLayouts`, `pushConstants`, `layout`, `cache` and `debugName`.
Below:

- `fill`: `fill.comp`'s 211 words of SPIR-V
- `module`: a `ShaderModule` made from them ([Lesson 21](lesson:21#step-11), Step 11)
- `three`: a `Specialization` that sets constant 0 to 3
- `setLayout`: a `DescriptorSetLayout` of one storage buffer ([Lesson 30](lesson:30))
- `reflected`: what `ReflectSpirv` ([Lesson 17](lesson:17#step-14), Step 14) gives for a shader with a push block of 4
  bytes
- `cache`: a `PipelineCache` ([Lesson 47](lesson:47#step-10))

```
ComputePipelineBuilder b;            // b.Desc().shader: stage Compute, no file, no words, no module
b.SetShader(fill);                   // shader: stage Compute, spirv 211 words
b.SetSpecialization(three);          // shader.specialization: &three
b.SetShader(module);                 // shader: module module.Handle(); spirv empty, specialization null again
b.AddStageFlags(VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT);   // shader.flags: that bit
b.AddDescriptorSetLayout(setLayout); // setLayouts: setLayout.Handle(), set 0
b.AddLayoutFromReflection(reflected);   // pushConstants: one range, VK_SHADER_STAGE_COMPUTE_BIT, offset 0, 4 bytes
b.SetDebugName("blur").SetCache(cache);  // debugName "blur", cache cache.Handle(): the calls chain
b.Reset();                           // a default ComputePipelineDesc: stage Compute, nothing else set
```

**The contract.** Each `SetShader` puts a fresh `ShaderStageDesc` of stage Compute in place of the shader, then keeps
what it was given: words, or a `ShaderCode`'s words, in `spirv`; a module's handle in `module`. The rest set or add one
field each and return the builder; `Reset` puts back a default `ComputePipelineDesc`.

Fresh, because `Build` (Step 13) tries a module before words or a file: a module left behind by an earlier `SetShader`
would win over words given later. A fresh `ShaderStageDesc` is of stage Vertex, its default, so the stage is set after
it. Fresh also resets the entry point, the specialization and the stage flags: call `SetShader` first, then those, as
the header says. A module you give is yours: `Build` uses it and never destroys it. `SetSpecialization` keeps a
pointer, so the specialization must live until `Build` returns. The first set layout added is set 0. A shader with no
push block reflects a `pushConstantSize` of 0, and a range of 0 bytes is invalid (VUID-VkPushConstantRange-size-00296),
so then no range is added. Each form that takes an FRG object passes its `Handle()` to the form that takes the handle.
Further cases, the tests' own:

| Calls | The description after them |
|---|---|
| `SetShader("cull.comp")`, then `SetShader(module)` | no file |
| `SetShader(code)`, `code` a `ShaderCode` holding another shader's words | `spirv` those words, no module |
| `SetEntryPoint("other")`, `SetSpecialization`, `AddStageFlags`, then `SetShader(fill)` | entry point `main`, no specialization, flags 0 |
| `AddStageFlags` of `ALLOW_VARYING_SUBGROUP_SIZE`, then of `REQUIRE_FULL_SUBGROUPS` | both bits, in the description and in `MakeComputePipelineCreateInfo`'s stage |
| `AddLayoutFromReflection` of `fill.comp`, which has no push block | no range |

@byhand
Q: A `SetShader(words)` that only assigns `spirv`, without a fresh `ShaderStageDesc`. After `b.SetShader(module)` and then `b.SetShader(fill)`, what does the description hold?
A: Both the module and the words: `Build` would use the module. "Each SetShader replaces the shader, and keeps what it was given" fails.
Q: A `SetShader` that makes the shader fresh but never sets its stage. What is the stage after `b.SetShader(fill)`?
A: Vertex. The same test fails.
Q: An `AddStageFlags` that uses `=` in place of `|=`. What do the two flags of the table's fourth row leave?
A: Only `REQUIRE_FULL_SUBGROUPS`. "The remaining compute setters land in the description, and Reset clears them" fails.
Q: An `AddLayoutFromReflection` that adds the range whatever the size. What does `fill.comp`'s reflection add?
A: A range of 0 bytes. A pipeline built with it fails: the layer reports `VUID-VkPushConstantRange-size-00296` at `vkCreatePipelineLayout`, and `Build` returns `VulkanCallFailed`. The same test fails.

**Write** the fourteen setters in `GraphicsPipelineBuilder.cpp`, after Lesson 21's compute setters.

@details Need a reminder? A span into a vector, and a pointer to what was given
`v.assign(words.begin(), words.end())` makes the vector `v` a copy of the span's words. `&three` is the address of the
object `three`; a pointer keeps that address, not a copy, so `three` must still exist when the pointer is read.
@end

@nudge
After `b.SetShader(module)`, what must be gone from the shader, and why does `Build` care?

@nudge
Which of the four `SetShader` forms can be written as a call to another?

@mine

@seen Fifteen: every setter lands in the description, each `SetShader` replaces the shader, and a real cache's handle is
kept.

## Step 13 · Build {think sim=13} `Core::Result<Pipeline> Build(const Devices::Device& device) const;`

`Build` makes the pipeline the description says: the shader module unless you gave one, the pipeline layout unless you
gave one, and the pipeline. It is Lesson 21's graphics `Build` ([Step 24](lesson:21#step-24)) for one stage. `RunFour(p)`
does what Lesson 30's dispatch did. It records `p` bound, a set holding a buffer of 256 words bound, and a dispatch of
4 groups of 64. It submits, waits, and gives back the 256 words:

```
auto pipeline = ComputePipelineBuilder().SetShader(fill).AddDescriptorSetLayout(setLayout).Build(device);
    // a Pipeline: BindPoint() VK_PIPELINE_BIND_POINT_COMPUTE, Layout() a pipeline layout Build made
    // Info, category ComputePipeline: "Compute pipeline built: SPIR-V, 211 words (" then the time and " ms)"
std::vector<uint32_t> words = RunFour(*pipeline);   // words[i] is i * 7 + 1, for all 256: what fill.comp writes
auto none = ComputePipelineBuilder().AddDescriptorSetLayout(setLayout).Build(device);
    // an error: InvalidArgument, "the compute pipeline has no shader: SetShader with a file, SPIR-V or a module",
    // with the context "Could not build the compute pipeline"; one Error record
```

**The contract.** A module and a [[layout]] of yours are used as they are; otherwise `Build` makes them, the module only
until it returns. Then `vkCreateComputePipelines`, through the cache; the pipeline named; one Info line. No shader at
all is `InvalidArgument`; every failure carries the context `Could not build the compute pipeline`, and `Build` logs
only the ones it finds itself.

As in Lesson 21's `Build`, words become a module through `ShaderModule::Create`, a file through `LoadShaderCode`, then
`ShaderModule::Create`. My Lesson 21 code has that as a helper, `ModuleFor`, in this file. If yours made the modules
inline, make a helper both `Build`s use. A module made here may be destroyed as soon as the pipeline exists: "A shader
module can be destroyed while pipelines created using its shaders are still in use" (the specification, 1.4.357).
`Pipeline.hpp` declares `friend class ComputePipelineBuilder;`, which lets the builder use `Pipeline`'s private
members, as `DeviceFeatureSet` uses those of `FeatureStructures` ([Lesson 06](lesson:6#step-17), Step 17). So `Build`
sets them:

- the bind point, graphics by default ([Lesson 21](lesson:21#step-23), Step 23)
- the [[layout]], held with a `LayoutDeleter` that destroys it only if it has the device (a [[layout]] of yours gets
  one without)
- the pipeline

A specialization reaches Vulkan through the stage's `pSpecializationInfo`, a pointer to the `VkSpecializationInfo` that
`Specialization::Info()` gives: Vulkan reads it during `vkCreateComputePipelines`, so it must still exist then. The
Info line says what the shader came from, then the time in brackets, ` (` then the milliseconds to one decimal and
` ms)`:

| The shader, given as | The Info line, up to the time |
|---|---|
| words, or a `ShaderCode` | `Compute pipeline built: SPIR-V, 211 words`: 32-bit words, not bytes |
| a file, `fill.spv` | `Compute pipeline built: fill.spv`: its path as given, `string()` |
| a module of yours | `Compute pipeline built: a shader module` |

Further cases, the tests' own and two more:

| The pipeline built from | What happens |
|---|---|
| a `ShaderCode`, a `ShaderModule`, a `VkShaderModule`, a `.spv` file | each pipeline writes what `fill.comp` writes; the module given builds another pipeline after |
| `SetLayout(mine)`, built twice, `mine` a pipeline layout of yours | `Layout()` is `mine` each time; destroyed by you after both pipelines, with no validation error |
| a shader computing `i * K + add` with `K` constant 0, set to 3 by `SetSpecialization`; a push constant range of 4 bytes, `add` 100 pushed | word 10 is 130, word 255 is 865 |
| Step 7's `local_size_x_id` shader, on a device made without `maintenance4` switched on | an error: `VulkanCallFailed` from `vkCreateShaderModule`, `VK_ERROR_VALIDATION_FAILED`, with the context "Could not build the compute pipeline"; the layer reports 06434; two Error records, the layer's message (category Validation) and `ShaderModule::Create`'s (category Shader), none from `Build` |
| `vkCreatePipelineLayout` or `vkCreateComputePipelines` refused (not run: no test makes the driver refuse) | `VulkanCallFailed` naming the call, logged once by `Build` |

@byhand
Q: A version that leaves the bind point at its default. What does `RunFour` give?
A: 256 zeros. The layer reports the bind, a compute pipeline at the graphics bind point (`VUID-vkCmdBindPipeline-pipelineBindPoint-00779`), and the dispatch, with no compute pipeline bound (`VUID-vkCmdDispatch-None-08606`); the tests' messenger answers `VK_TRUE`, so neither call runs. Six tests fail (`renders/mutations.out`).
Q: A version that keeps every module it makes alive for good. What does the validation layer say, and when?
A: Nothing at once. When a test's device is destroyed, layer 1.4.357 reports `VUID-vkDestroyDevice-device-05137` and names each `VkShaderModule` left. Six tests fail, each when its device is destroyed (`renders/leak.out`).
Q: A version that gives a pipeline layout of yours a `LayoutDeleter` that has the device. What happens to `mine`?
A: The first pipeline destroys it as it goes, and the second `Build` is given a handle that no longer exists: the layer reports `VUID-VkComputePipelineCreateInfo-layout-parameter`, and `Build` returns `VulkanCallFailed` from `vkCreateComputePipelines`. Your own `vkDestroyPipelineLayout` after is reported too (`VUID-vkDestroyPipelineLayout-pipelineLayout-parameter`). One test fails, the one that builds twice with a pipeline layout of its own.
Q: A version that never points the stage at the specialization. What is word 10 in the third row?
A: 110: `K` keeps its default, 1, in the shader.
Q: A version that passes `VK_NULL_HANDLE` in place of the description's cache. What changes here?
A: Nothing: on the course's GPU a cache keeps nothing ([Lesson 47](lesson:47#step-2), Step 2), and every test passes (`renders/mutations.out`). Checked only by reading it.

**Also required.**

- The time is `std::chrono::steady_clock` read at the start and at the end, in milliseconds to one decimal.
- The pipeline is named with the description's debug name through the device's `SetObjectName`
  ([Lesson 15, Step 11](lesson:15#step-11)). No test reads a name back: checked only by reading it.
- An error from making the module was logged where it happened; `Build` adds its context and returns it without
  logging it again. No test gives `Build` a shader that fails to load: logging it twice passes every test
  (`renders/mutations.out`), so this is checked only by reading it. The same holds for a refused
  `vkCreateComputePipelines` left unlogged.
- One of the tests that start passing here checks a function you do not write: `RecordPushConstants`, given whole in
  `Commands/Recording.hpp`, which records `vkCmdPushConstants` with `sizeof` its value as the size.

**Write** `Build` in `GraphicsPipelineBuilder.cpp`, after Step 12's setters.

@details Need a reminder? std::optional, and a number to one decimal
`std::optional<std::string> kept;` holds a `std::string` or nothing; `kept.emplace(std::move(s))` moves one in, and
when `kept` goes out of scope the string in it is destroyed. `std::snprintf(text, sizeof text, " (%.1f ms)", 0.24)`
writes ` (0.2 ms)` into the `char` array `text`.
@end

@nudge
With no module given, where do the words or the file become one, and what keeps it alive until the pipeline exists?

@nudge
`Pipeline`'s bind point starts as graphics. What lets `Build` change it?

@nudge
Vulkan reads the `VkSpecializationInfo` during `vkCreateComputePipelines`. In which block must it be declared?

@mine

@seen All 22: pipelines built from words, code, modules and a file dispatch and write what their shaders say; a
[[layout]] of yours is used and left for you; a specialization constant and a push constant reach the shader; a size
from a specialization constant works with `maintenance4`; `ValidateDispatch` agrees with the validation layer on every
axis; and `Build` logs what it built and refuses a pipeline with no shader.

# Run the tests

## Step 14 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it:

```
cd frg
TestEngine.bat 55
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
RecordPushConstants pushes a typed value, its size from its type | given: your `Build` makes the pipeline it pushes to
A workgroup size from a specialization constant needs maintenance4, and works with it | Step 7, on the GPU
Build says what it built, and refuses a pipeline with no shader | the log, and the refusal

**Done when** all 22 pass, and `TestEngine.bat 55 upto` passes too. Nine need your GPU; on a machine without one they
are skipped, and say so. The validation-layer test is skipped when the layer is not installed, and the `maintenance4`
one on a device without it.

@box At work
A compute dispatch in a renderer is worked out every frame. A post-process pass is sized from the render resolution,
which changes when the window does; a culling pass from the number of objects, which changes as they come and go.
The rounding runs each time, and so do the checks, where the size is decided. The rule to keep: write shaders against
the specification's minimums unless the device was asked first (`QueryComputeLimits`, Step 10), and when it was,
choose the size from what it answered.
@end

# Where this shows up next

- [Lesson 56](lesson:56) is the dispatch from the shader's side: the built-ins, and which invocation does what.
- [Lesson 57](lesson:57) is workgroups and shared memory: memory a workgroup shares, as much as Step 5's
  `maxComputeSharedMemorySize` allows.
