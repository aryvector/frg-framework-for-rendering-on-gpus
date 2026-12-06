lesson: 62
title: Subgroups as a technique
emoji: 🌊
kind: Shader
time: about three and a half hours: ten minutes of warm-up, forty-five of reading with measurements, then fourteen steps over two apps, each run.

# Warm-up

One fixit from Lesson 61, about ten minutes. A colleague's pass draws the right picture and the validation layer
objects anyway: before you open a hint, say which format their secondaries are told, and which the pass draws into.

@fixit 61a

# Before you start

@outcome
Two apps of yours that use subgroups the way real code does: each subgroup's part in one operation, and only one value a
subgroup passed on. App A is a night sky in tiles: in each tile the lanes find the brightest star, a subgroup at a time
and then across the subgroups through shared memory, and it sparkles; the subgroup that held it votes, and is underlined
in gold, so you see your GPU's subgroups; Lesson 58's tree finds the same star as a check. App B is a heat map: each
subgroup counts its full cells of a field in one operation, and one of its lanes adds that count to its tile's with one
atomic, and the 56 counts are drawn as diamonds whose edges 4 samples a pixel smooth, in a ramp mixed in light. Measured
first, on the course's GPU: its subgroups, which invocations each one holds, a sum and running totals done this way,
and each likely mistake in the two apps.

**Time:** about three and a half hours: ten minutes of warm-up, forty-five of reading with measurements, then fourteen
steps over two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A subgroup {background}

A GPU runs a workgroup's invocations in subgroups: a few at a time, side by side, on one unit of the hardware (Lesson
19 met them, and Lesson 57 saw the course's GPU run a group as subgroups of 8). Within a subgroup an invocation can read
the others' values directly, without shared memory and without a [[barrier]]: a subgroup operation. Each invocation of a
subgroup is often called a lane, and this page does too. Measured (the maintainer's measurement,
`renders/measure62.cpp`, run by `renders/make.sh`, which printed `renders/make.out`):

@terminal renders/make.out 1-4

Subgroups of 8 here, and only 8: the smallest and largest sizes the device allows are both 8. Vulkan allows any power
of two up to 128: "The maximum number of invocations that an implementation can support per subgroup is 128" (the
1.4.357 specification, at `SubgroupSize`). Other GPUs have other sizes, and some can be asked for one of several; Faith
Ekstrand's article "Does subgroup/wave size matter?" (2020) gives 8, 16 or 32 on Intel, 32 or 64 on AMD, and 32 on
NVIDIA. None of those GPUs was here to measure. Vote and arithmetic are among the operations for compute shaders here;
both are optional, and a device that lacks one reports so in these same properties, which App A reads (Step 10).

@figure subgroups

## Step 2 · Which invocations a subgroup holds {background}

A computation over a group often numbers its values by their place in the group. The obvious place is
`gl_LocalInvocationID.x`, but Vulkan does not promise that a subgroup holds consecutive ones: "There is no direct
relationship between SubgroupLocalInvocationId and LocalInvocationId or LocalInvocationIndex". What it does promise,
when the subgroups are full, is that an application can compute its own index: "index = SubgroupLocalInvocationId +
SubgroupId × SubgroupSize" (both from the 1.4.357 specification, at `SubgroupLocalInvocationId`). Full subgroups hold
when the shader's SPIR-V is version 1.6 or later (or the pipeline asks for them) and the group's x size is a multiple of
the subgroup size. The fourth line of Step 1's output: here the two agree for all 64 invocations. And both apps' compute
shaders compile to SPIR-V 1.6 for Vulkan 1.3, the target your framework compiles for ([Lesson 21](lesson:21#step-9),
Step 9). `renders/spirv.sh` shows it: it compiles the maintainer's answers (which your course does not have) with
`glslangValidator --target-env vulkan1.3`, the same target through another compiler than the framework's shaderc:

@terminal renders/spirv.out 1-1

@terminal renders/spirv.out 8-8

So App A numbers each lane of a tile by that formula, in GLSL's names: the subgroup's index, `gl_SubgroupID`, times the
subgroup's size, `gl_SubgroupSize`, plus the lane's index in its subgroup, `gl_SubgroupInvocationID`. That is the place
Vulkan promises, on a GPU where the local index happens to agree and on one where it does not. A group of 64 is a
multiple of every subgroup size up to 64. Vulkan allows 128 too (Step 1): on a GPU whose subgroups may be 128 wide a
group of 64 would not have full subgroups, and the index would be, in the specification's word, "unreliable". App A
refuses such a GPU, with a sentence (Step 10).

## Step 3 · A subgroup's sum in one operation {background}

`subgroupAdd(v)` gives every invocation of a subgroup the sum of the subgroup's values; for a `uint` it compiles to one
SPIR-V instruction, `OpGroupNonUniformIAdd`, and `subgroupMax` of a `float` to `OpGroupNonUniformFMax`. One subgroup is
not the group, though. The measurement's group sums, 64 values of 1, 2 or 3 in each of 4 groups:

@terminal renders/make.out 5-8

`subgroupAdd` alone gave 15: one subgroup of 8 values, 1, 2, 3, 1, 2, 3, 1, 2. The group's sum takes a second level:
one invocation of each subgroup, `subgroupElect()`, writes its subgroup's sum into shared memory, and after one [[barrier]]
the group's sum is the sum of all `gl_NumSubgroups` of them. Counted as if the subgroups were 32 wide, 64 / 32 = 2, it
is 31: two subgroups' worth, on this GPU, and right on a GPU of 32-wide ones. `gl_NumSubgroups` is the number, on every
GPU.

And a subgroup operation works on the invocations that reach it. Called inside `if (subgroupElect())`, where only the
elected invocation is:

@terminal renders/make.out 17-17

16 for group 0 is one value of each subgroup, 1 + 3 + 2 + 1 + 3 + 2 + 1 + 3: each subgroup's "sum" was its elected
invocation's value alone. The sum is taken where every invocation of the subgroup is, before the `if`.

`subgroupElect` needs no extension of its own: it belongs to `GL_KHR_shader_subgroup_basic` (Lesson 19's table), and
`GL_KHR_shader_subgroup_arithmetic` turns that on. App B's counting shader names only the arithmetic one, and compiles to
both, with `OpGroupNonUniformElect` among its instructions; App A's names the arithmetic and the vote [[extensions]]:

@terminal renders/spirv.out 1-13

@figure two_levels

## Step 4 · Running totals {background}

`subgroupInclusiveAdd(v)` gives each invocation the sum of its own value and those of the invocations before it in its
subgroup, by place: Lesson 58's prefix sum, a subgroup at a time. The running total of the group adds, for each
invocation, the totals of the subgroups before its own, from the same shared array:

@terminal renders/make.out 9-11

Alone, it restarts in every subgroup: 224 of 256 wrong, all but each group's first 8. With the subgroups before it
added, none. With each value at its local index instead, none either, here: the two agree on this GPU (Step 2), which
is exactly what makes that mistake invisible on it. Neither app needs running totals; App B meets
`subgroupInclusiveAdd` as a mistake (Step 7, run b01): in place of `subgroupAdd`, the elected lane, the first, holds only
its own value.

## Step 5 · One barrier {background}

The second level reads totals that other subgroups wrote, so it needs a [[barrier]] between, as Lesson 57's tile did. Without
it, measured in the same device as the rest:

@terminal renders/make.out 12-16

Groups 1, 2 and 3 got 129, 127 and 128 for 128, 129 and 127; group 0 got 127, which is right. The four lines under it
are what each group's place-0 invocation read, `totals[0]` to `totals[7]`, in the run kept in `renders/make.out`. Only `totals[0]` is the group's own: 15, 17, 16 and 15, its first subgroup's sum, which the place-0
invocation's own subgroup had written. Totals 1 to 7 are the ones the group that ran before it left behind: group 1's 129
is 17 + 112, group 0's seven; group 2's 127 is 16 + 111, group 1's; group 3's 128 is 15 + 113, group 2's. Group 0's
seven, 112, match what the measurement's previous dispatch left, whose groups 0 and 3 had these same totals (Lesson
57, Step 5 measured shared memory keeping what an earlier run wrote): its 127 is right by luck. What fits is that here the first
subgroup ran to its end, read included, before the others wrote their totals. Without the [[barrier]], nothing says
the totals a group reads are its own yet. With the [[barrier]], every subgroup's total is in place before any is read,
and the subgroups' part needs no other. App A finds each tile's brightest star both ways, and counts:

@figure barriers

## Step 6 · Passing a subgroup's answer on, and a vote {background}

Both apps take a subgroup's answer in one operation and pass on one value a subgroup, each its own way.

**App A, through shared memory.** A tile of the sky is one group of 64 lanes, one lane a cell. Each subgroup's
brightest comes from `subgroupMax`; one lane of each writes it at its subgroup's index; one [[barrier]]; every lane
takes the largest of the `gl_NumSubgroups` entries: Steps 3 and 5, with `max` for the sum. Then a **vote**:
`subgroupAny(b == brightest)` asks every lane of a subgroup "is the tile's brightest star yours?" and gives all of them
the answer, so the subgroup that holds it knows it as a whole, and underlines itself. On the course's GPU each row of 8
cells is one subgroup:

@figure tile

**App B, one atomic a subgroup.** A tile of the field is 64 by 64 cells, 64 groups of 8 by 8. Each lane holds 1 for a
full cell and 0 for an empty one; `subgroupAdd` gives the subgroup's count; one lane, `subgroupElect`, adds it to the
tile's count with `atomicAdd`. One add a subgroup instead of one a cell: 8 times fewer here, 28672 instead of 229376 for
the field, and up to 32 times fewer on a GPU of 32-wide subgroups. The count is the same whatever the width, since every cell
is in exactly one subgroup and every subgroup adds once:

@figure aggregate

The field's cells are full or empty by whole-number rules (App B's README), so they can be counted again on the CPU:
`renders/counts.py` does, in Python, and compares each of the 56 diamonds in the finished app's picture with the ramp's
colour at the CPU's count:

@terminal renders/counts.out

Both are reductions whose answer does not depend on the order: the largest of 64 numbers, and a count. That is what
makes each picture the same on every GPU, while the subgroups that compute it differ.

Why one lane, and not every lane, when they all hold the same value? In App A, every lane writing its subgroup's
maximum would write the same number to the same place. It is still a data race. Vulkan's memory model (the 1.4.357
specification, appendix "Memory Model") counts each invocation as an agent of its own, and two of them writing one
location, with nothing ordering the writes, is a data race; "A write whose value is the same as what was already in
those memory [[locations]] is still considered to be a write and has all the same effects", and "Applications must
ensure that no data races occur during the execution of their application". `subgroupElect` makes it one write. In App
B there is no such question: every lane adding would add the count 8 times.

**The course's GPU at 4 lanes.** Its subgroups are 8 wide, and only 8 (Step 1). llvmpipe can be asked for narrower
vectors, `LP_NATIVE_VECTOR_WIDTH=128`, with Mesa's shader cache turned off (it would hand back a shader compiled for 8):
its subgroups are then 4 wide (`renders/width4.sh`):

@terminal renders/width4.out 1-3

Both finished apps, run that way through `RunApps`' five stages, pass every check, and App A's log says so
(`renders/appvariants.sh`, last runs):

@terminal renders/appvariants.out 633-651

So the checks do not depend on the width. A count of subgroups written in as 8, this GPU's, passes at 8 and fails at 4,
where a tile has 16:

@terminal renders/appvariants.out 664-693

## Step 7 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every
line of what was said is in `renders/appvariants.out`; run m06 was made again on 22 November, `renders/fence_now.sh`,
because the framework's frame loop of 13 November added a third error to it, a fence "in use", which today's framework
no longer gives). They ran with validation layer 1.4.357 on lavapipe (llvmpipe,
a software GPU; Vulkan 1.4.318), through the framework's own messenger: it logs each report and lets the call go on,
and the run then ends with "The validation layer reported N error(s)" and exit code 1, which is where `RunApps` stops at
stage 4. (The specification's sentences the layer quotes under m02 and m03 are 1.4.357's wording.)

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 62 | no second level: each subgroup's own brightest taken for the tile's | stage 5, 3 of 7 | only the brightest sparkles, the glow, both edges of the tree |
| a02 | 62 | the subgroups counted as if 32 wide: 2 maxima read | stage 5, 1 of 7 | all but the legend |
| a03 | 62 | `subgroupMax` inside `if (subgroupElect())` | stage 5, 1 of 7 | all but the legend |
| a04 | 62 | the vote with `subgroupAll` | stage 3 | "The subgroups vote" |
| a05 | 62 | each lane compared with its subgroup's brightest | stage 5, 6 of 7 | only the brightest sparkles |
| a06 | 62 | every lane writes its subgroup's brightest | stage 3 | "One lane of each subgroup writes its subgroup's brightest" |
| a07 | 62 | no [[barrier]] between the maxima written and read | stage 5, 4 of 7 | the glow, both edges of the tree (a race: the one run recorded) |
| a08 | 62 | the place from `gl_LocalInvocationIndex` | passes, 7 of 7, at 8 lanes and at 4 | none: the two agree on this GPU (Step 2) |
| a09 | 62 | the vote inside `if` of the comparison | stage 5, 6 of 7 | the underline |
| a10 | 62 | 8 subgroups written in, not `gl_NumSubgroups` | passes, 7 of 7; at 4 lanes, stage 5, 1 of 7 | none at 8 lanes; at 4, all but the legend |
| a11 | 62 | no `subgroupMax`: the elected lane writes its own brightness | stage 3 | "Each subgroup finds its brightest in one operation" |
| a12 | 62 | no `barrier()` anywhere | stage 3 | "Shared memory is read after a [[barrier]]" |
| r01 | 58 | the tree without its [[barrier]] in each round | stage 5, 5 of 7 | both edges of the tree |
| r02 | 58 | the tree's first stride 16, not 32 | stage 5, 5 of 7 | both edges of the tree |
| r03 | 58 | the tree adds, where it should take the larger | stage 5, 5 of 7 | both edges of the tree |
| r04 | 58 | the tree's [[barrier]] inside its `if` | passes, 7 of 7 | none: undefined behaviour (below) |
| d01 | 06 | `VkPhysicalDeviceSubgroupSizeControlProperties` not in the chain | stage 5, 6 of 7 | the legend: "between 0 and 0" |
| d02 | 06 | `VkPhysicalDeviceSubgroupProperties` not in the chain | stage 4 | `Setup` refuses the GPU: "no subgroup operations in compute shaders" |
| d03 | 06 | the operations compared with `==`, not `Contains` | stage 4 | `Setup` refuses the GPU, which has all eight: "lack the subgroup operations basic, vote and arithmetic" |
| b01 | 62 | `subgroupInclusiveAdd`, not `subgroupAdd` | stage 5, 4 of 7 | both counts, the edge |
| b02 | 62 | the counts never set to 0 | stage 5, 4 of 7 | both counts, the edge |
| b03 | 62 | every lane adds its subgroup's count | stage 3 | "One lane of each subgroup adds its subgroup's count" |
| b04 | 62 | `+=`, not `atomicAdd` | stage 3 | "The counts are added to atomically" |
| b05 | 62 | no `subgroupAdd`: the elected lane adds its own cell | stage 3 | "Each subgroup adds up its full cells in one operation" |
| b06 | 26 | no barrier between the fill and the dispatch | stage 4 | a `READ_AFTER_WRITE` hazard at `vkCmdDispatch` |
| b07 | 26 | no barrier between the dispatch and the draw | stage 4 | a `READ_AFTER_WRITE` hazard at `vkCmdDraw` |
| m01 | 45 | one sample a pixel, no resolve | stage 5, 6 of 7 | the edge |
| m02 | 45 | the pipeline of 1 sample, the image of 4 | stage 4 | a validation error at every draw |
| m03 | 45 | resolved with `SAMPLE_ZERO` | stage 4 | a validation error |
| m04 | 21 | the builder's default culling left on | stage 5, 1 of 7 | all but the background: nothing is drawn |
| m05 | 26 | the resolved image copied from `COLOR_ATTACHMENT_OPTIMAL` | stage 4 | a layout error and a `READ_AFTER_WRITE` hazard at `vkCmdCopyImage` |
| m06 | 26 | the two images never [[moved]] to `COLOR_ATTACHMENT_OPTIMAL` | stage 4 | two errors: the submission's two layout errors, one for each image |
| g01 | 46 | the stops not decoded | stage 5, 1 of 7 | all but the background |
| g02 | 46 | the images `UNORM`, not `_SRGB` | stage 5, 0 of 7 | all seven |
| g03 | 46 | nothing decoded, nothing encoded | stage 5, 3 of 7 | both counts, the edge, between two stops |
| g04 | 46 | the clear not decoded | stage 5, 5 of 7 | the background, the edge |
| g05 | 46 | the images `UNORM` and the shader encoding | passes, 7 of 7 | none: the edge is 47, 27, 68, which the check allows (Step 22) |

The lessons are those each mistake belongs to: this lesson's (62), the older ones the apps use, and two that every app leans on: [Lesson 21](lesson:21)'s pipeline builder and [Lesson 26](lesson:26)'s layouts and barriers.

Every check of both apps fails for at least one mistake aimed at it, and each older lesson's mistakes are caught: by a
check of the picture, at stage 3, or at stage 4. Four runs pass that are still mistakes, and the checks cannot see them
here:

- **a08, the place from the local index**, is right only where the two happen to agree (Step 2): on this GPU they do,
  at 8 lanes and at 4.
- **a10, 8 subgroups written in**, is right only where a tile has 8 subgroups: at 4 lanes it has 16, and six checks
  fail. A GPU of 16, 32 or 64 lanes has 4, 2 or 1, and the loop would read entries no subgroup wrote this time.
- **r04, the tree's [[barrier]] inside its `if`,** is reached by some lanes only: a [[barrier]] in divergent control
  flow, which Lesson 57, Step 3's rule forbids, so Vulkan promises nothing; on this GPU every tile still agreed, as
  Lesson 58, Step 3 found for its sum. On another GPU it may hang the group or let a lane read an entry not yet written.
- **g05, the shader encoding into `UNORM` images**, draws every count and every stop right; only the resolve differs,
  averaging stored numbers, which Vulkan allows a GPU to do for `_SRGB` images too (Step 22).

Write them right, and check them by reading.

# Part 2 · Where the code goes

## Step 8 · Two apps {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/62a/Source/` (new) | `main.cpp`, `Sparkle.hpp`, `Sparkle.cpp`, `Shaders/sparkle.comp` | 9 to 15 |
| `Apps/62b/Source/` (new) | `main.cpp`, `Heatmap.hpp`, `Heatmap.cpp`, `Shaders/occupancy.comp`, `Shaders/heat.vert`, `Shaders/heat.frag` | 16 to 22 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21), as Lesson 56's were: `Setup` makes what every frame
uses, `ExecuteIteration` records and submits one frame, and `main.cpp` is the one line that runs it. Each app also uses
two older lessons, where it needs them:

- App A uses [Lesson 06](lesson:6) (the device asked, through a pNext chain, what its subgroups can do and how wide they
  may be, and the operations compared as a set) and [Lesson 58](lesson:58) (each tile's brightest found again by the
  tree, as the baseline the subgroups must agree with).
- App B uses [Lesson 45](lesson:45) (4 samples a pixel, chosen for the format, resolved when the rendering ends) and
  [Lesson 46](lesson:46) (a ramp decoded to light, mixed in light, and encoded by an `_SRGB` image).

`RunApps 62` runs both apps, App A and then App B, each through the five stages of Lesson 56, Step 6; `RunApps 62a` runs
only App A. Run `RunApps.bat 62a` (Linux: `./RunApps.sh 62a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, and the night {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Sparkle.hpp` and `Sparkle.cpp`. The class
`Apps::Sparkle` makes the device in `Setup` and, each frame, clears the whole target to the night's colour, `050814`,
and leaves it in the layout the framework expects. Its input is the command line, which the framework reads; its
result, a captured frame: the night alone, until Step 14 puts the sky on it. A device that cannot be made, or a
submission that fails, comes back from `Setup` or `ExecuteIteration` as an error, which the framework logs before it
ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and the
   frame loop; an app says only what it makes and what a frame does. `main.cpp` hands the class to
   `FRG::Framework::Run`, which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame
   ([Lesson 37](lesson:37), Steps 19 and 21; Lesson 56's apps had this same shape).
2. **Setup as named steps.** `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs a list of named steps in order,
   stops at the first failure and logs which step failed and why, once. The first is `CreateDevice`, given a
   `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) that asks for a queue family that can also dispatch
   compute work: the sky is a compute shader's.
3. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame: its contents are gone.
   To clear it, it goes to `TRANSFER_DST_OPTIMAL` first, a layout a clear may write in (`TransitionImage`,
   [Lesson 26](lesson:26#step-14), Step 14, which works out the barrier's stages and accesses from the two layouts).
4. **The clear, then the layout the framework reads.** `vkCmdClearColorImage` writes the night's colour into every
   pixel; the frame's last command [[moves]] the target to `FinalLayout()`, where the framework captures it (or, with a
   window, presents it). One submission, then the framework waits for the frame's fence.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Sparkle.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Sparkle`.
2. `Sparkle.hpp`: the class `Sparkle`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`.
3. `Sparkle.cpp`: the constructor passes the name `"Sparkle"` and a one-line brief to `App`.
4. `Setup`: return `RunSteps` of one step, `"device"`, which makes a `DeviceFeatureSet`, calls its
   `ComputeOperations()`, and returns `CreateDevice` given that set, moved in: a feature set cannot be copied.
5. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
6. Move the frame's target `Image()` from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with
   `TransitionImage`, colour aspect.
7. Clear it with `vkCmdClearColorImage` to `Colour::FromHex()` of `0x050814`, made a clear colour by its `AsClearColor()`, over its one mip level
   and one layer.
8. Move it from `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` to the target's `FinalLayout()`; end the command buffer; return
   what the frame's `Submit` returns.

@rules
the class `Apps::Sparkle`, derived from `FRG::Framework::App`, in `Source/Sparkle.hpp` and `Source/Sparkle.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
a device with `ComputeOperations()` | the sky is drawn by a compute shader: the set asks for a queue family that can also dispatch compute work (`Devices/DeviceFeatureSet.hpp`), and the framework chooses a GPU that has everything the set requires.
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`), and the framework starts every frame with the target in `UNDEFINED`.
the target left in `FinalLayout()`, and one `Submit` | the framework reads the target from that layout after the frame (`Framework/App.hpp`, `TargetImage::FinalLayout`), and `Frame::Submit` once a frame (`Framework/App.hpp`): a second call is refused by `Submit` itself ("Frame::Submit called twice in frame N: a frame submits once"), and none is reported by `ExecuteIteration`'s caller ("ExecuteIteration must Submit exactly once; frame N submitted 0 times"). Lesson 56, Step 5 measured the target left in the wrong layout: stage 4 stops.

@checks Stage 3 first looks for `Source/Shaders/sparkle.comp`, which Step 12 writes: no check is read until then.

@hint
The sample in `Framework/App.hpp`'s comment is the shape: the class, `Setup` with `RunSteps` and its steps as lambdas,
`ExecuteIteration` with `frame.CommandBuffer()`, `vkBeginCommandBuffer`, `vkEndCommandBuffer` and `frame.Submit`.
`Resources::TransitionImage` is in `Resources/Image.hpp`; `Common::Colour` in `Common/Colour.hpp`. The trap:
`DeviceFeatureSet` cannot be copied, so make it, call `ComputeOperations()` on it, then `std::move` it in.

@pseudo
main(argc, argv): return Run<Apps::Sparkle>(argc, argv)

Sparkle(): App("Sparkle", "A sky of tiles: in each, the subgroups ...")

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet; features.ComputeOperations()
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST,
                         FromHex(0x050814) as a clear colour, all of it)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 12 writes.

## Step 10 · Asking the device about its subgroups {think}

@job
A second step of `Setup`, `"subgroups"`, and the app's one option. It asks the device two things through one call:
what its subgroups can do (the shader stages that have subgroup operations, and which operations) and how wide they may
be (the smallest and the largest size). It refuses, `NotSupported` with a sentence, a GPU without subgroup operations in
compute shaders, without all three of basic, vote and arithmetic, or whose subgroups may be wider than 64 lanes.
Otherwise it keeps the two sizes and the seed, the 12 bytes the shader will get as push constants, and logs
`subgroups: 8 lanes, between 8 and 8` (on the course's GPU).

@idea
1. **Properties ride a pNext chain.** `vkGetPhysicalDeviceProperties2` fills a `VkPhysicalDeviceProperties2` and every
   structure chained behind it ([Lesson 06](lesson:6#step-5), Step 5). You did this once already: `DescribePhysicalDevice`
   chains `VkPhysicalDeviceSubgroupProperties` the same way ([Lesson 10](lesson:10#step-27), Step 27). Here
   `VkPhysicalDeviceSubgroupProperties` (Vulkan
   1.1: `subgroupSize`, `supportedStages`, `supportedOperations`) and `VkPhysicalDeviceSubgroupSizeControlProperties`
   (Vulkan 1.3: `minSubgroupSize`, `maxSubgroupSize`). A structure left out of the chain is never filled: its numbers
   stay 0, and nothing says so.
2. **Linking, once.** `LinkExtensionStructs` ([Lesson 06](lesson:6#step-14), Step 14) sets each structure's `pNext` to
   the next one's and returns the first: the head the outer structure points at.
3. **Operations are a set.** `supportedOperations` is a mask of bits; `SubgroupOps::FromMask` makes it Lesson 06's
   `Flags` ([Lesson 06](lesson:6#step-8), Step 8), and `Contains` answers "is every operation asked for there?": more is
   fine. `==` would ask for exactly these three, and the course's GPU has eight (Step 1). Lesson 06, Step 10 made the same
   choice for device selection.
4. **Whole subgroups in a tile.** A tile is one group of 64 lanes, and Step 2's place is promised only for full
   subgroups: 64 must be a multiple of every size the device may use, so the largest must be at most 64.
5. **The sizes go to the shader.** The shader can read its own `gl_SubgroupSize`; the device's smallest and largest are
   the app's to give it. The legend (Step 13) is green when the shader's size lies between them: the device's answer
   and the shader's, checked against each other.

@plan
1. `Sparkle.hpp`: a public struct `Lanes` of three `uint32_t`, `fewest`, `most` and `seed`; a private function
   `AskSubgroups`; members `seed_` (62) and `lanes_`.
2. The constructor: `AddOption` of `"seed"`, a line of help, and `seed_`.
3. `Setup`: a second step, `"subgroups"`, calling `AskSubgroups()`.
4. `AskSubgroups`: a `VkPhysicalDeviceSubgroupProperties`, a `VkPhysicalDeviceSubgroupSizeControlProperties` and a
   `VkPhysicalDeviceProperties2`, each with its own `sType`; the last one's `pNext` is `LinkExtensionStructs()` of the
   first two; call `vkGetPhysicalDeviceProperties2()` with the device's `PhysicalHandle()`.
5. If `supportedStages` has no `VK_SHADER_STAGE_COMPUTE_BIT`, return `Failed` with `ErrorCode::NotSupported` and a
   sentence. If `SubgroupOps::FromMask()` of `supportedOperations` does not `Contains()` basic, vote and arithmetic
   together, the same.
6. A constant for the tile's lanes, 64, in the unnamed namespace; if `maxSubgroupSize` is above it, the same, saying how
   wide the subgroups may be.
7. Keep `minSubgroupSize`, `maxSubgroupSize` and `seed_` in `lanes_`; log the three sizes at Info; return `Ok()`.

@rules
both property structures in the chain, each with its `sType` | a structure not chained is not filled. Measured: without `VkPhysicalDeviceSubgroupSizeControlProperties` in the chain, both sizes stay 0, the legend is red, and "The shader's subgroups are a size the device said it may use" fails (`renders/appvariants.out`, run d01); without `VkPhysicalDeviceSubgroupProperties`, the stages and operations are 0, and `Setup` refuses the GPU: stage 4 stops (run d02).
the operations compared with `Contains` | more operations than asked for is fine. Measured: compared with `==`, the course's GPU, which has eight, is refused, and stage 4 stops (run d03).
basic, vote and arithmetic, in compute shaders | the shader uses `subgroupElect` (basic), `subgroupAny` (vote) and `subgroupMax` (arithmetic), in a compute shader; a GPU without them could not run it ([Lesson 19](lesson:19)'s table). Every GPU this course has met has all three: the refusal is checked only by reading it.
a largest size above 64 refused | Step 2: the place is reliable only for full subgroups. No GPU here has wider subgroups: checked only by reading it.
`Lanes`: three `uint32_t`, in the order `fewest`, `most`, `seed` | the shader's push-constant block is three `uint`s in that order (Step 12): 12 bytes, each at a multiple of 4. Checked only by reading it: no run here reorders them.

@checks Still stage 3: the shader is Step 12's.

@hint
`LinkExtensionStructs` is in `Devices/FeatureChain.hpp`; `SubgroupOps` and `SubgroupOp` in `Devices/PhysicalDevice.hpp`.
A structure's `sType` can be given where it is made: `VkPhysicalDeviceSubgroupProperties subgroups{VK_STRUCTURE_TYPE_...}`
sets the first member and zeroes the rest. `SubgroupOp::Basic | SubgroupOp::Vote` is a `SubgroupOps` (Lesson 06, Step 9).

@pseudo
AskSubgroups:
    subgroups = VkPhysicalDeviceSubgroupProperties, its sType
    sizes = VkPhysicalDeviceSubgroupSizeControlProperties, its sType
    properties = VkPhysicalDeviceProperties2, its sType
    properties.pNext = LinkExtensionStructs({&subgroups, &sizes})
    vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties)
    needed = Basic | Vote | Arithmetic
    if subgroups.supportedStages has no COMPUTE bit: Failed(NotSupported..)
    if not FromMask(subgroups.supportedOperations).Contains(needed):
        return Failed(NotSupported, "... lack basic, vote and arithmetic")
    if sizes.maxSubgroupSize > 64: return Failed(NotSupported, "...")
    lanes_ = {sizes.minSubgroupSize, sizes.maxSubgroupSize, seed_}
    log "subgroups: <subgroupSize> lanes, between <min> and <max>"

@mine

@seen Still stage 3. The new step runs first at Step 12, when the shader is there; its log line is then in
`Output/RunApps/Sparkle.log`: `subgroups: 8 lanes, between 8 and 8`.

## Step 11 · The sky, its set, and the pipeline {quick}

@job
Three more steps of `Setup`. `"sky"` makes the image the shader paints: 512 by 512, `R8G8B8A8_UNORM`, usable as a
storage image and as a blit's source. `"set"` makes a descriptor set [[layout]] of one storage image at binding 0, a
pool for one such set, the set, and writes the sky's view into it in `GENERAL`. `"pipeline"` builds the compute
pipeline from `Shaders/sparkle.comp` with that [[layout]] and a push-constant range of 12 bytes for the compute stage.
Failures come back as they were.

@idea
1. **An image of the app's own.** The target cannot be a storage image with `--window` (Lesson 56, Step 3): the shader
   paints the sky, and the frame blits it onto the target (Step 14). `ImageBuilder` ([Lesson 26](lesson:26#step-16),
   Step 16) with storage and transfer-source usage; `MoveInto` puts it in an `std::optional` member.
2. **A set the shader can find.** One storage image at binding 0, as App 56a's card was. `DescriptorSetLayoutBuilder`
   ([Lesson 30](lesson:30#step-11), Step 11) returns the set [[layout]]; `DescriptorAllocatorBuilder` (Lesson 30, Step 18)
   a pool that gives sets, and its `Allocate` the set; `DescriptorWriter` ([Lesson 31](lesson:31#step-11), Step 11)
   writes the sky's view into it.
3. **Push constants for the small things.** The two sizes and the seed are 12 bytes, set each frame by
   `vkCmdPushConstants`; the pipeline's [[layout]] must have a range that covers them, for the stage that reads them
   (the compute builder's `AddPushConstantRange`, [Lesson 21](lesson:21#step-25), Step 25).
4. **The group's size is the shader's.** 64 lanes, one a cell of a tile; 8 by 8 groups cover 8 by 7 tiles and the
   legend's row. No counting needed: 512 is a multiple of 64.

@plan
1. `Sparkle.hpp`: functions `MakeSky`, `MakeSet` and `MakePipeline`; members `sky_` (an `std::optional` of
   `Resources::Image`), `setLayout_` and `sets_` (of `Descriptors::DescriptorSetLayout` and
   `Descriptors::DescriptorAllocator`), `set_` (a `VkDescriptorSet`), `pipeline_` (of `Pipelines::Pipeline`).
2. `Sparkle.cpp`: the sky's size, 512 and 512, as constants beside the tile's 64 lanes. `Setup`: three more steps,
   `"sky"`, `"set"` and `"pipeline"`.
3. `MakeSky`: `ImageBuilder` with that extent, `VK_FORMAT_R8G8B8A8_UNORM`, usage `VK_IMAGE_USAGE_STORAGE_BIT` and
   `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`, the name `"sky"`; built, moved into `sky_`.
4. `MakeSet`: a set [[layout]] with one `AddBinding`, 0, `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, `VK_SHADER_STAGE_COMPUTE_BIT`;
   an allocator of one set a pool and one storage image a set; `Allocate` a set; `DescriptorWriter` with `WriteImage` at 0
   of the sky's `View()`, no sampler, `VK_IMAGE_LAYOUT_GENERAL`, storage image; `Update` the set. Each failure returned.
5. `MakePipeline`: `ComputePipelineBuilder` with `SetShader` of `ShaderPath()` of `"Shaders/sparkle.comp"`,
   `AddDescriptorSetLayout` of the [[layout]], `AddPushConstantRange` for `VK_SHADER_STAGE_COMPUTE_BIT` from 0 of the
   size of `Lanes`; built, moved into `pipeline_`.

@rules
the sky: 512 by 512, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer-source usage | the checks read the sky's pixels at known places, blitted pixel for pixel onto the 512 by 512 target; `rgba8` in the shader is this format; the shader stores to it (`VUID-VkWriteDescriptorSet-descriptorType-00339`) and the blit reads it (`VUID-vkCmdBlitImage-srcImage-00219`). Checked only by reading it: no run here changes the sky's size, format or usage.
binding 0: a storage image for the compute stage, written as the sky's view in `GENERAL` | it must say what the shader declares (Step 12); a storage image is used in `GENERAL`, the layout the frame moves the sky to before the dispatch (Step 14). Checked only by reading it here; Lesson 56, Step 5 measured a card left out of `GENERAL`: stage 4 stops.
a push-constant range for `VK_SHADER_STAGE_COMPUTE_BIT`, offset 0, the size of `Lanes` | `vkCmdPushConstants` may only write what a range of the pipeline's [[layout]] covers, for the stages it names (Lesson 21, Step 25). Checked only by reading it: no run here leaves the range out.

@checks Nothing new: the pipeline exists, and Step 14 records the dispatch that uses it.

@hint
Lesson 56's App A made its card, set and pipeline the same way; the only new call is `AddPushConstantRange`, on the
`ComputePipelineBuilder` (`Pipelines/GraphicsPipelineBuilder.hpp`). `sizeof(Lanes)` is 12.

@pseudo
constants: sky 512 x 512, a tile 64 lanes

MakeSky: ImageBuilder: extent 512 x 512, R8G8B8A8_UNORM,
         usage STORAGE | TRANSFER_SRC, name "sky"
         .Build(Device(), Allocator()).MoveInto(sky_)

MakeSet:
    setLayout_ = DescriptorSetLayoutBuilder:
        AddBinding(0, STORAGE_IMAGE, COMPUTE); Build(Device())
    sets_ = DescriptorAllocatorBuilder: 1 set a pool, 1 STORAGE_IMAGE a set
    set_ = sets_.Allocate(setLayout_)
    DescriptorWriter: WriteImage(0, sky_.View(), no sampler, GENERAL,
        STORAGE_IMAGE); Update(Device(), set_)

MakePipeline: ComputePipelineBuilder: SetShader(ShaderPath("Shaders/...")),
    AddDescriptorSetLayout(setLayout_),
    AddPushConstantRange(COMPUTE, 0, sizeof(Lanes)); Build into pipeline_

@mine

@seen Still stage 3.

## Step 12 · The shader: the tiles, and their subgroups {think}

@job
`Source/Shaders/sparkle.comp`, new: the compute shader, in a form that paints the tiles. One group a tile, one lane a
cell. Each lane works out its place in the tile and so its cell, the star's brightness there, the tile's brightest
(each subgroup's maximum in one operation, then across the subgroups through shared memory), whether its own star is
that one, and its subgroup's vote; then it paints its cell's 8 by 8 pixels. Until Step 15 a tile cannot know whether
Lesson 58's tree agrees, so every tile's edge is red. The eighth row of groups, the legend's, returns at once for now
(Step 13 paints it). Its inputs: the sky at set 0, binding 0, and the push constants.

@idea
1. **A lane's place, and its cell.** Step 2's formula, `gl_SubgroupID` × `gl_SubgroupSize` + `gl_SubgroupInvocationID`:
   0 to 63, in the order Vulkan promises. Its cell in the tile is the place's column, place % 8, and row, place / 8; on
   the course's GPU each row of 8 cells is then one subgroup (the figure).
2. **The star.** A hash of the cell and the seed gives 24 random bits, `u` from 0 to 1; a band across the sky dims the
   stars away from it. The same cell, the same brightness, in every run and in both of the tile's ways of finding the
   brightest (Step 15).
3. **Two levels.** `subgroupMax` gives every lane its subgroup's brightest; the elected lane writes it into a shared
   array at the subgroup's index; one [[barrier]]; then every lane takes the largest of the first `gl_NumSubgroups`
   entries (Steps 3 and 5). The array has 64 entries, the most subgroups 64 lanes can make. The answer is the largest of
   the 64 values whatever the size of the subgroups.
4. **The vote.** `subgroupAny` of "my star is the tile's brightest" gives every lane of a subgroup the same answer: does
   it hold the star? Taken where every lane of the subgroup is, as every subgroup operation must be (Step 3).
5. **The cell's pixels.** In order, each replacing what came before where it applies: the night plus the tile's glow;
   a gold underline in the cell's last row of pixels if its subgroup voted yes; the star's dot; the sparkle's arms if it
   is the brightest; the tile's edge, red for now.

@figure tile

@plan
1. GLSL version 450, with the [[extensions]] `GL_KHR_shader_subgroup_arithmetic` and `GL_KHR_shader_subgroup_vote`, each
   `require`; a local size of 64 along x; the sky at set 0, binding 0, `rgba8`, `writeonly`, an `image2D`; a push-constant
   block of three `uint`s, `fewest`, `most`, `seed`.
2. A shared array `maxima` of 64 `float`s. The colours and the hash as the README gives them; a function `Brightness` of a
   cell: `u` from the hash's top 24 bits over 2 to the 24th, times 0.2 plus 0.8 times `exp()` of minus the band's
   distance squared.
3. `main`: if the group's y is 7 (the legend's row), return.
4. The place, the tile (the group's x and y), the cell (the tile times 8 plus the place's column and row), and `b`.
5. The subgroup's brightest from `subgroupMax()`; inside an `if` of `subgroupElect()`, write it at `gl_SubgroupID`;
   `barrier()`; the tile's brightest, the largest of `maxima` from 0 to `gl_NumSubgroups` less 1.
6. Whether `b` equals it; the vote, `subgroupAny()` of that. Until Step 15, the tree "agrees" is false.
7. For each of the cell's 8 by 8 pixels: the colour by the README's rules, at most 1 in each channel, `imageStore()`d.

@rules
the [[extensions]] `GL_KHR_shader_subgroup_arithmetic` and `GL_KHR_shader_subgroup_vote`, `require` | `subgroupMax` is arithmetic's, `subgroupAny` vote's; arithmetic turns basic on, whose `subgroupElect` and built-ins the shader uses (Step 3). The [[extensions]] and capabilities it compiles to: `renders/spirv.out`, lines 1 to 7 (Step 3).
the place from `gl_SubgroupID`, `gl_SubgroupSize` and `gl_SubgroupInvocationID` | Step 2: the index Vulkan promises for full subgroups. Checked only by reading it: from `gl_LocalInvocationIndex` it passes here, at 8 lanes and at 4 (`renders/appvariants.out`, runs a08), since the two agree on this GPU.
every lane: `subgroupMax` of its `b`, before any `if` | Step 3: a subgroup operation works on the lanes that reach it. Measured: inside `if (subgroupElect())`, each subgroup's "brightest" is one lane's value, and six checks fail (run a03). Stage 3's "Each subgroup finds its brightest in one operation" looks for `OpGroupNonUniformFMax`: without `subgroupMax`, stage 3 stops (run a11).
one lane of each subgroup, the one `subgroupElect()` picks, writes into `maxima` | one write a subgroup: every lane writing the same value is still a data race (Step 6). Stage 3's "One lane of each subgroup writes its subgroup's brightest" looks for `OpGroupNonUniformElect` (run a06).
`barrier()` after that `if`, before the loop that reads `maxima`, where every lane reaches it | Step 5. Measured: without it, three checks fail (run a07). Stage 3's "Shared memory is read after a [[barrier]]" looks for `OpControlBarrier`, which Step 15's tree also has: this check sees only a shader with no `barrier()` at all (run a12), and this one missing is caught by the picture.
the tile's brightest: the largest of the first `gl_NumSubgroups` entries | Step 3: the count, read, not worked out from a size. Measured: one subgroup's own brightest in place of the tile's, four checks fail (run a01); 64 / 32 entries, six (run a02); 8 written in, all pass here and six fail when the GPU's subgroups are 4 wide (runs a10).
a lane is the brightest when its `b` equals the tile's brightest exactly | both come from the same 64 floats, unchanged: the largest is one of them, bit for bit. Measured: compared with its subgroup's own brightest, every row's brightest sparkles here, and "Only the brightest star of a tile sparkles" fails (run a05).
the vote: `subgroupAny`, where every lane of the subgroup reaches it | measured: with `subgroupAll`, stage 3 stops (run a04); taken inside `if` of the comparison, only the brightest star's lane votes, its neighbours are not underlined, and "The subgroup that holds the brightest star is underlined" fails (run a09).
the legend's groups return before any `barrier()`; a tile's groups never do | all the lanes of a group take the same way, so each [[barrier]] is reached by every lane of its group or by none: Lesson 57, Step 3's rule. Checked only by reading it.
the cell's colours, in the README's order, each channel at most 1 | the checks read pixels of tile (3, 2): the sparkle's middle, a plain star, the glow, the underline.

@checks The shader passes stage 3, and the app runs. Nothing dispatches the shader yet (Step 14): the picture is still
the night, and no check of the picture passes.

@hint
`gl_WorkGroupID`, `gl_SubgroupID`, `gl_SubgroupSize`, `gl_SubgroupInvocationID` and `gl_NumSubgroups` are `uint`s or
`uvec3`s: convert to `int` for pixels. `float(h >> 8u) / 16777216.0` is the hash's top 24 bits from 0 to 1, exactly. A
`for` over the 8 by 8 pixels, with the colour built up in a `vec3`, then `min(c, vec3(1.0))`. The trap is the order: the
subgroup operations before any `if`, the [[barrier]] after the elected write.

@pseudo
#version 450, the two extensions, local size x 64
binding 0: rgba8 writeonly image2D sky; push constants: fewest, most, seed
shared float maxima[64]

Brightness(cell): u = float(Hash(cell, seed) >> 8) / 16777216.0
    across = (cell.y + 0.6 * cell.x - 44) / 9
    return u * (0.2 + 0.8 * exp(-across * across))

main:
    if gl_WorkGroupID.y == 7: return                  (Step 13: the legend)
    place = gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID
    cell = tile * 8 + (place % 8, place / 8); b = Brightness(cell)
    mine = subgroupMax(b)
    if subgroupElect(): maxima[gl_SubgroupID] = mine
    barrier()
    brightest = max of maxima[0 .. gl_NumSubgroups - 1]
    isBrightest = b == brightest; holdsIt = subgroupAny(isBrightest)
    agree = false                                     (until Step 15)
    for each pixel of the cell: night + glow * brightest^2;
        gold if holdsIt and last row; + star; sparkle arms if
        isBrightest; tile edge: black if agree, else red; store

@mine

@seen All four checks of stage 3 pass, and the app runs without a validation error; the log has
`subgroups: 8 lanes, between 8 and 8`. The picture is still the night: `RunApps` compiled the shader at stage 3, but the
app does not run it yet.

## Step 13 · The shader: the legend {quick}

@job
`sparkle.comp` again: the eighth row of groups paints the legend, the sky's last 64 rows, instead of returning. One lane
a column of pixels: a lamp, green when the shader's `gl_SubgroupSize` lies between the two sizes the app pushed and red
when it does not; a ruler of 64 slots, the first `gl_SubgroupSize` of them gold; white marks under slots `fewest` less 1
and `most` less 1, counting from 0: the eighth slot for a size of 8.

@idea
1. **The device's answer, against the shader's.** The app read the sizes the device may use (Step 10) and pushed them;
   the shader knows the size it runs with. The lamp compares them: a property not filled in (left out of the chain, so
   0) turns it red.
2. **One lane a column.** The 8 groups of the eighth row have 512 lanes, one for each column of pixels: the column is the
   group's x times 64 plus the lane's place. Each lane stores its column's 64 pixels.
3. **The ruler shows the width.** Slot k covers columns 8k to 8k + 7: the first `gl_SubgroupSize` slots are gold, so the
   GPU's subgroup width is there to see (8 slots here, 4 when the course's GPU is asked for 4, Step 6).
4. **No [[barrier]] here.** The legend's groups take this way as a whole and return before the tiles' [[barrier]]s
   (Lesson 57, Step 3's rule).

@plan
1. A function `Legend`: the lane's column x, its group's x times 64 plus its place; whether `gl_SubgroupSize` is at least
   `fewest` and at most `most`; the lamp, the README's green if so and red if not.
2. The slot, x over 8, and the column in it, x modulo 8.
3. For each row y from 448 to 511: the lamp; in rows 468 to 491 and columns 1 to 6 of a slot, gold if the slot is below
   `gl_SubgroupSize`, else the README's grey; in rows 496 to 501 and columns 2 to 5 of the slot `fewest` less 1 or `most`
   less 1, white; `imageStore()` at x and y.
4. `main`: before the return of the legend's row, call `Legend`.

@rules
green when `fewest` ≤ `gl_SubgroupSize` ≤ `most` | "The shader's subgroups are a size the device said it may use" reads the lamp at (300, 455). Measured: with `VkPhysicalDeviceSubgroupSizeControlProperties` left out of the chain, the log says "between 0 and 0", the lamp is red and the check fails (run d01). With SPIR-V 1.6 the size may be any the device allows ("Varying subgroups are allowed if any of the following conditions are true: The shader was created from SPIR-V with version number of 1.6 or higher", the 1.4.357 specification, "Varying Subgroup Size"), so the lamp compares with the range, not with `subgroupSize`.
the ruler's slots and the marks, as the README places them | no check reads them: they show the width, which differs between GPUs. Checked only by reading it.

@checks Nothing new: the shader runs from Step 14.

@hint
`int(gl_SubgroupSize)` for the comparison with a slot. The marks: `slot == int(lanes.fewest) - 1`, or the same with
`most`: the eighth slot for a size of 8.

@pseudo
Legend:
    x = gl_WorkGroupID.x * 64 + place
    lamp = fewest <= gl_SubgroupSize <= most ? green : red
    slot = x / 8; inSlot = x % 8
    for y = 448 to 511:
        c = lamp
        if 468 <= y < 492 and 1 <= inSlot <= 6:
            c = slot < gl_SubgroupSize ? gold : grey
        if 496 <= y < 502 and 2 <= inSlot <= 5 and slot is fewest - 1
           or most - 1: c = white
        imageStore(sky, (x, y), (c, 1))
main: if gl_WorkGroupID.y == 7: Legend(); return

@mine

@seen Still the night, and still no check of the picture: nothing dispatches the shader until Step 14.

## Step 14 · A frame: the dispatch, and the sky on the target {quick}

@job
`ExecuteIteration`, all of it now. Before the target is touched, the sky goes to `GENERAL`, the pipeline, the set and the
push constants are bound, the shader is dispatched over 8 by 8 groups, and the sky goes to `TRANSFER_SRC_OPTIMAL`. The
target's clear of Step 9 gives way to a blit of the whole sky over the whole target. Then, as before, the target goes to
its final layout and the frame is submitted.

@idea
1. **Every user of an image finds it in the layout it expects.** The shader stores to the sky in `GENERAL`, the blit
   reads it in `TRANSFER_SRC_OPTIMAL` and writes the target in `TRANSFER_DST_OPTIMAL`. `TransitionImage`'s barrier also
   makes the blit wait for the shader's stores (Lesson 56, Step 12 measured each one missing).
2. **Push constants are recorded, not made.** `vkCmdPushConstants` copies the 12 bytes of `lanes_` into the command
   buffer; the dispatch after it reads them.
3. **No clear any more.** The blit covers every pixel of the target: `dstOffsets` from (0, 0) to the target's width and
   height. At the default 512 by 512 that is pixel for pixel; another size stretches the sky, `VK_FILTER_NEAREST`.

@plan
1. After beginning the command buffer: move the sky, its `Handle()`, from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_GENERAL`.
2. `Bind()` the pipeline; `vkCmdBindDescriptorSets` at `VK_PIPELINE_BIND_POINT_COMPUTE`, the pipeline's `Layout()`, first
   set 0, the one set; `vkCmdPushConstants` for `VK_SHADER_STAGE_COMPUTE_BIT`, offset 0, the size of `Lanes`, `lanes_`;
   `vkCmdDispatch` of 512 / 64, 512 / 64 and 1.
3. Move the sky from `VK_IMAGE_LAYOUT_GENERAL` to `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`.
4. Keep the target's move to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; in place of the clear, one `VkImageBlit`: colour
   aspect, mip 0, layer 0, one layer, on both sides; the source from 0, 0, 0 to 512, 512, 1; the destination from
   0, 0, 0 to `TargetWidth()`, `TargetHeight()`, 1.
5. `vkCmdBlitImage` from the sky in `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL` to the target in
   `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`, that one region, `VK_FILTER_NEAREST`. Then the last move and the submit, as
   they are.

@rules
the sky in `GENERAL` for the dispatch, then `TRANSFER_SRC_OPTIMAL` for the blit | the layout the set's descriptor names, and the layout the blit names for its source; Lesson 56, Step 5 measured both missing: stage 4 stops.
the push constants recorded before the dispatch, for the compute stage | a dispatch reads the push constants recorded before it, and the range is the compute stage's (Step 11). Checked only by reading it.
`vkCmdDispatch(8, 8, 1)` | one group a tile, 8 by 7, and the legend's row of 8 groups. Checked only by reading it: fewer groups leave tiles unpainted, which the checks of tile (3, 2), the edges and the legend would see only where they fall.
the blit over the whole target, `VK_FILTER_NEAREST` | the checks read the target pixel for pixel at 512 by 512. With no clear, a blit that left any of the target uncovered would leave it as `UNDEFINED` left it. Checked only by reading it: no run here blits less than the whole target.

@checks

@hint
`vkCmdPushConstants(cb, pipeline_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Lanes), &lanes_)`. The blit is App
56a's, its destination the whole target instead of a place on it.

@pseudo
after begin:
    TransitionImage(cb, sky, colour, UNDEFINED -> GENERAL)
    pipeline_.Bind(cb)
    vkCmdBindDescriptorSets(cb, COMPUTE, pipeline_.Layout(), 0, 1 set: set_)
    vkCmdPushConstants(cb, pipeline_.Layout(), COMPUTE, 0, sizeof(Lanes),
                       &lanes_)
    vkCmdDispatch(cb, 512 / 64, 512 / 64, 1)
    TransitionImage(cb, sky, colour, GENERAL -> TRANSFER_SRC)
    (Step 9: the target to TRANSFER_DST)
    blit: colour, mip 0, layer 0, 1 layer, both sides
          src (0, 0, 0) to (512, 512, 1)
          dst (0, 0, 0) to (TargetWidth(), TargetHeight(), 1)
    vkCmdBlitImage(cb, sky, TRANSFER_SRC, target, TRANSFER_DST,
                   1 region: blit, NEAREST)
    (Step 9: the target to FinalLayout(), end, Submit)

@mine

@seen The sky is on the target: the tiles, their glow, the stars, a sparkle and a gold row in each tile, and the legend.
Every tile is framed in red, so the two checks of the edges fail until Step 15.

## Step 15 · The baseline: Lesson 58's tree {think}

@job
`sparkle.comp` again: each tile also finds its brightest star Lesson 58's way, and its edge is black where the two
answers are equal, red where they differ. A second shared array of 64 floats; every lane writes its `b` at its place;
a [[barrier]]; six rounds, strides 32 to 1, the lanes below the stride keeping the larger of their entry and the one a
stride further on, each round ending with a [[barrier]]; then entry 0 compared with the subgroups' answer.

@idea
1. **A baseline you already trust.** [Lesson 58](lesson:58#step-2) (Step 2) built this tree for a sum; `max` in place of
   `+` makes it find the largest. Computed beside the subgroups' answer from the same 64 values, it must give the same
   number, bit for bit: the largest of a set does not depend on the order it is found in.
2. **A [[barrier]] in every round.** Each round reads what the round before wrote ([Lesson 58](lesson:58#step-3),
   Step 3); the [[barrier]] goes after the `if`, where every lane comes, whether it compared or not.
3. **What it costs.** Seven [[barrier]]s each lane reaches, against the subgroups' one (Step 5's figure): the reason the
   subgroups' way is the one real code uses, and the tree the one that checks it here.

@plan
1. Beside `maxima`, a shared array `tree` of 64 `float`s.
2. After the vote, in place of the "agree" that was false: every lane writes `b` into `tree` at its place; `barrier()`.
3. For the stride from 32 while above 0, halving: if the place is below the stride, the entry at the place becomes the
   `max()` of itself and the entry a stride further on; after that `if`, `barrier()`.
4. "agree" is whether entry 0 of `tree` equals the tile's brightest.

@rules
every lane writes its `b` at its place, then a [[barrier]], before the first round | the first round reads entries other lanes wrote. Checked only by reading it: run a12 takes out every `barrier()` (stage 3 stops), and no run takes out this one alone.
strides 32, 16, 8, 4, 2, 1 | 64 values need 6 rounds (Lesson 58, Step 2). Measured: from 16, half the lanes are never compared, and the tiles whose brightest is in the other half disagree: both checks of the edges fail (run r02).
`max`, not `+` | the tree finds the largest. Measured: adding, as Lesson 58's sum did, every tile disagrees (run r03).
`barrier()` at the end of every round, outside the `if` | measured: without it, the tiles disagree and both checks fail (run r01). Inside the `if`, it is reached by some lanes only: undefined behaviour, which on this GPU passes every check (run r04), as Lesson 58, Step 3 found for its sum. Checked only by reading it.
"agree" when entry 0 equals the tile's brightest exactly | the same 64 floats, compared by `max`: the same number, bit for bit (the specification's precision table gives `OpGroupNonUniformFMax` "Correct result", 1.4.357). Checked only by reading it: no run compares with a tolerance.

@checks

@hint
Lesson 58's loop, with `max` in place of `+`, and `place` where Lesson 58 had its local x.

@pseudo
shared float tree[64]
(in place of: agree = false)
tree[place] = b
barrier()
for stride = 32; stride > 0; stride /= 2:
    if place < stride: tree[place] = max(tree[place], tree[place + stride])
    barrier()                          (outside the if: every lane)
agree = tree[0] == brightest

@mine

@seen

## Step 16 · App B: the app, and the background {quick}

@job
App B's three C++ files, in a first form that runs, as App A's did at Step 9: `main.cpp`, `Heatmap.hpp`, `Heatmap.cpp`,
the class `Apps::Heatmap`. `Setup` makes the device; each frame clears the target to the background, `0E1018`, stored
as it is, and leaves it in its final layout.

@idea
1. **The same shape as App A.** One line of `main`, a class derived from `App`, `Setup` as `RunSteps` with the device
   first (compute, for the counting shader), a frame that is one command buffer and one `Submit` (Step 9).
2. **The background, for now.** Until Step 22 draws the heat map, the target is cleared straight to `0E1018`. The target
   is `UNORM`, which stores the clear's numbers as they are: `FromHex` gives the bytes over 255, and the bytes come back.

@plan
1. `main.cpp` runs `Apps::Heatmap`, as App A's runs `Apps::Sparkle`.
2. `Heatmap.hpp`: the class `Heatmap`, final, in the namespace `Apps`, derived from `FRG::Framework::App`: a constructor,
   `Setup`, `ExecuteIteration`.
3. `Heatmap.cpp`: the background, `0x0E1018`, as a constant; the constructor passes `"Heatmap"` and a brief; `Setup` is
   `RunSteps` with the one step `"device"`, compute operations, as App A's.
4. `ExecuteIteration`: begin; the target to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage` to
   `Colour::FromHex()` of the background, as its `AsClearColor()`; the target to its `FinalLayout()`; end; `Submit`.

@rules
the class `Apps::Heatmap`, in `Source/Heatmap.hpp` and `Source/Heatmap.cpp` | the README's names; stage 2 builds every `.cpp` of `Source/`.
the clear to `FromHex` of `0E1018`, stored as it is, until Step 22 | "The background is cleared as the colour it is written as" reads 14, 16, 24 at (5, 5): on the `UNORM` target, these bytes. Step 22 clears an `_SRGB` image instead, and the colour must then be decoded first.

@checks Stage 3 waits for `Source/Shaders/occupancy.comp`, which Step 19 writes.

@hint
Step 9's frame, with another class name and another colour.

@pseudo
main: return Run<Apps::Heatmap>(argc, argv)
Heatmap(): App("Heatmap", "How full each tile of a field is, ...")
Setup: RunSteps("Setup", { "device": features.ComputeOperations();
                           CreateDevice(move(features)) })
ExecuteIteration: begin; target UNDEFINED -> TRANSFER_DST
    vkCmdClearColorImage(target, FromHex(0x0E1018) as a clear colour)
    target TRANSFER_DST -> FinalLayout(); end; Submit

@mine

@seen Stopped at stage 3: the spec names `Shaders/occupancy.comp`, which Step 19 writes.

## Step 17 · Two images: 4 samples, and 1 {think}

@job
A step of `Setup`, `"images"`. It chooses the format, the target's own as `_SRGB` (`R8G8B8A8_UNORM` becomes
`R8G8B8A8_SRGB`, `B8G8R8A8_UNORM` becomes `B8G8R8A8_SRGB`; any other is refused, `NotSupported`), and the number of
samples, the highest up to 4 that the format allows as a colour attachment, refusing anything but 4. Then it makes two
images of the target's size in that format: one of 4 samples a pixel, drawn into, and one of 1, resolved into and
copied from. It logs `drawing with 4 samples a pixel`.

@idea
1. **Why `_SRGB`.** The ramp will be mixed in light, and something must store light with the sRGB curve: an `_SRGB`
   image does it on every write ([Lesson 46](lesson:46#step-5), Step 5). It also does it the other way for the resolve:
   on the course's GPU, the 4 samples are averaged as light and the average encoded (Step 22's rules measure it).
2. **Why a twin of the target's format.** The finished picture reaches the target by `vkCmdCopyImage`, which copies
   bytes as they are: an `_SRGB` image and a `UNORM` one with the same [[layout]] of bytes are "size-compatible", which a copy
   requires (`VUID-vkCmdCopyImage-srcImage-01548`). `R8G8B8A8_SRGB` onto a `B8G8R8A8_UNORM` swapchain image would swap
   red and blue; its twin, `B8G8R8A8_SRGB`, does not.
3. **How many samples.** `ChooseSampleCount` ([Lesson 45](lesson:45#step-13), Step 13) asks the device what the format
   can have as a colour attachment and returns the highest up to the count wanted. The checks are measured at 4, so 4 it
   must be.
4. **Two images.** The 4-sample image is only drawn into and resolved: colour attachment and transient usage (Lesson 45,
   Step 6: its samples need not be stored). The 1-sample image receives the resolve and is copied from: colour
   attachment and transfer source.

@figure samples

@plan
1. `Heatmap.hpp`: a private function `MakeImages`; members `format_` (a `VkFormat`), `samples_` (a
   `VkSampleCountFlagBits`, 1 to start with), `samplesImage_` and `resolved_` (each an `std::optional` of
   `Resources::Image`).
2. `Heatmap.cpp`, in its unnamed namespace: a function `SrgbTwin` of a format, returning `VK_FORMAT_R8G8B8A8_SRGB` for
   `VK_FORMAT_R8G8B8A8_UNORM`, `VK_FORMAT_B8G8R8A8_SRGB` for `VK_FORMAT_B8G8R8A8_UNORM`, and `VK_FORMAT_UNDEFINED`
   otherwise.
3. `Setup`: a second step, `"images"`, calling `MakeImages()`.
4. `MakeImages`: `format_` is `SrgbTwin()` of `TargetFormat()`; undefined is `Failed`, `ErrorCode::NotSupported`.
5. `Rasterizer::ChooseSampleCount()` of the device's `PhysicalHandle()`, an array of the one format, and
   `VK_SAMPLE_COUNT_4_BIT`, moved into `samples_` (a failure returned); anything but 4 is `Failed`, `NotSupported`. Log
   the count.
6. `ImageBuilder`: the target's width and height, `format_`, `SetSamples()` of `samples_`, usage
   `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT` and `VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT`, the name `"samples"`, into
   `samplesImage_`; then the same size and format, 1 sample, `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT` and
   `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`, the name `"resolved"`, into `resolved_`.

@rules
the format: the target's twin in `_SRGB` | the ramp is mixed in light and encoded by the image (Step 18); the copy needs size-compatible formats (`VUID-vkCmdCopyImage-srcImage-01548`). Measured: the images `UNORM`, the light is stored without the curve, everything is too dark, and all seven checks of the picture fail (`renders/appvariants.out`, run g02).
4 samples, from `ChooseSampleCount` | the checks of the diamonds' edges are measured at 4. Measured: drawn with 1 sample, straight into the resolved image, "The diamonds' edges are smoothed by 4 samples" alone fails (run m01).
the two images the same size and format; the resolve's image of 1 sample | "imageView and resolveImageView must have the same VkFormat" (`VUID-VkRenderingAttachmentInfo-imageView-06865`), and the image resolved into has one sample (Lesson 45, Step 14's rules). Checked only by reading it: no run here makes the two differ.
the 4-sample image: colour attachment (and transient); the 1-sample image: colour attachment and transfer source | the first is drawn into, the second is resolved into, as an attachment, and copied from. Checked only by reading it: no run here leaves a usage out (the validation layer would report each at the image's use).

@checks Still stage 3.

@hint
`ChooseSampleCount` is in `Rasterizer/Multisample.hpp`; it takes a `std::span` of formats: a `std::array` of one is fine.
`ImageBuilder::SetSamples` is in `Resources/Image.hpp`.

@pseudo
SrgbTwin(format): R8G8B8A8_UNORM -> R8G8B8A8_SRGB,
                  B8G8R8A8_UNORM -> B8G8R8A8_SRGB, else UNDEFINED
MakeImages:
    format_ = SrgbTwin(TargetFormat()); UNDEFINED: Failed(NotSupported ..)
    samples_ = ChooseSampleCount(PhysicalHandle(), {format_}, 4 samples)
    not 4: Failed(NotSupported, "... cannot draw ... with 4 samples")
    log "drawing with 4 samples a pixel"
    samplesImage_ = ImageBuilder: target's size, format_, 4 samples,
                    COLOR_ATTACHMENT | TRANSIENT_ATTACHMENT, "samples"
    resolved_ = ImageBuilder: target's size, format_, 1 sample,
                COLOR_ATTACHMENT | TRANSFER_SRC, "resolved"

@mine

@seen Still stage 3.

## Step 18 · The counts, the ramp in light, and the set {quick}

@job
Two more steps of `Setup`. `"counts"` decodes the ramp's five stops from sRGB bytes to light, into a `Ramp` the fragment
shader will get as push constants, and makes the counts' buffer: 56 `uint`s, one a tile, usable as a storage buffer and
as the destination of a fill. `"set"` makes a set [[layout]] of one storage buffer at binding 0 for the compute and the
vertex stages, a pool for one set, the set, and writes the whole buffer into it.

@idea
1. **Decode once, on the CPU.** The stops are written as a designer writes colours, sRGB bytes; `FromHex` and then
   `SrgbToLinear` on each channel ([Lesson 46](lesson:46#step-4), Step 4: decode, mix, encode) turn each into light. The
   fragment shader mixes light; the `_SRGB` image encodes.
2. **A buffer the GPU fills.** The counts are the GPU's own work, never written by the CPU: a buffer in device memory
   (`BufferBuilder`, [Lesson 15](lesson:15#step-10), Step 10), set to 0 each frame by `vkCmdFillBuffer` (Step 20), so it needs transfer-destination
   usage as well as storage.
3. **One set, two stages.** The counting shader adds to the counts; the vertex shader reads them to colour the diamonds.
   One binding, visible to both stages.

@plan
1. `Heatmap.hpp`: a public struct `Ramp` of five `glm::vec4`, `stops`; private functions `MakeCounts` and `MakeSet`;
   members `ramp_`, `counts_` (an `std::optional` of `Resources::Buffer`), `setLayout_`, `sets_`, `set_`.
2. `Heatmap.cpp`: the tiles, 8 by 7, as constants; the five stops, `0x1B1A3A`, `0x5E2A7E`, `0xC23B5B`, `0xF2903E`,
   `0xF9E88B`, in a constant array; a function `Linear` of a hex colour: `FromHex()`, then `SrgbToLinear()` of
   each of the three channels, alpha 1, as a `glm::vec4`.
3. `Setup`: two more steps, `"counts"` and `"set"`.
4. `MakeCounts`: each stop through `Linear` into `ramp_.stops`; then `BufferBuilder` of 56 times the size of a `uint32_t`,
   usage `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT` and `VK_BUFFER_USAGE_TRANSFER_DST_BIT`, the name `"counts"`, into `counts_`.
5. `MakeSet`: a set [[layout]] with one `AddBinding`, 0, `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`, for
   `VK_SHADER_STAGE_COMPUTE_BIT` and `VK_SHADER_STAGE_VERTEX_BIT`; an allocator of one set and one storage buffer; the
   set; `WriteBuffer` at 0 of the buffer's `Handle()`, offset 0, `VK_WHOLE_SIZE`, storage buffer; `Update`.

@rules
each stop decoded with `SrgbToLinear`, channel by channel | the fragment shader mixes light and the image encodes it. Measured: the stops left as stored values, the diamonds and the bar are too bright, and every check of the picture but the background's fails (run g01).
`Ramp`: five `glm::vec4` | the fragment shader's push-constant block is `vec4 stops[5]`: 80 bytes, a `vec4` every 16. Checked only by reading it: no run here changes the struct.
the buffer: 56 `uint32_t`, storage and transfer-destination usage | one count a tile, 8 by 7; the shader adds to it as a storage buffer, and `vkCmdFillBuffer` needs transfer-destination usage ("dstBuffer must have been created with the VK_BUFFER_USAGE_TRANSFER_DST_BIT usage flag set", `VUID-vkCmdFillBuffer-dstBuffer-00029`, the 1.4.357 specification). Checked only by reading it.
binding 0: a storage buffer for the compute and the vertex stages | both shaders declare it at set 0, binding 0 (Steps 19 and 21); a stage not in the binding's flags may not use it. Checked only by reading it.

@checks Still stage 3.

@hint
`BufferBuilder` is in `Resources/Buffer.hpp`, built with `Build(Device(), Allocator())` as an `ImageBuilder` is.
`glm::vec4` is in `glm/glm.hpp`; `SrgbToLinear` in `Common/Colour.hpp`.

@pseudo
ramp stops: 0x1B1A3A, 0x5E2A7E, 0xC23B5B, 0xF2903E, 0xF9E88B
Linear(hex): c = FromHex(hex)
             return (SrgbToLinear(c.r), (c.g), (c.b), 1)
MakeCounts: for each stop i: ramp_.stops[i] = Linear(stop i)
    counts_ = BufferBuilder: 56 * 4 bytes, STORAGE_BUFFER | TRANSFER_DST,
              "counts"; Build(Device(), Allocator())
MakeSet: setLayout_ = AddBinding(0, STORAGE_BUFFER, COMPUTE | VERTEX)
    sets_: 1 set, 1 STORAGE_BUFFER; set_ = Allocate(setLayout_)
    DescriptorWriter: WriteBuffer(0, counts_.Handle(), 0, WHOLE_SIZE,
                      STORAGE_BUFFER); Update(Device(), set_)

@mine

@seen Still stage 3.

## Step 19 · Counting, one atomic a subgroup {think}

@job
`Source/Shaders/occupancy.comp`, new, and a step of `Setup`, `"counting"`, that builds its compute pipeline; plus the
option `--seed`. One lane a cell of the 512 by 448 field: whether its cell is full, from the README's hash and chance;
its subgroup's count of full cells, in one operation; and, from one lane of the subgroup, that count added to its tile's
with `atomicAdd`. Nothing records the dispatch yet: Step 20 does.

@idea
1. **Full or empty, in whole numbers.** The chance is an integer out of 65536, the hash's low 16 bits another: the same
   cells are full on every GPU, and on the CPU too. A count of the same field on the CPU gives every diamond's colour
   to within one level (`renders/counts.py`, Step 6).
2. **Subgroup, then atomic.** `subgroupAdd` gives every lane of a subgroup its count; `subgroupElect` lets one lane go on;
   it adds the count to the tile's with `atomicAdd`, which no other add can split. A tile of 4096 cells gets 512 adds
   on the course's GPU instead of 4096 (the figure).
3. **A group never spans two tiles.** 8 by 8 groups tile a 64 by 64 tile exactly, so every subgroup's cells are in one
   tile and its one count belongs to one tile. A group size that did not divide 64 would mix two tiles' cells in one
   sum.
4. **The pipeline, as App A's.** `ComputePipelineBuilder` ([Lesson 21](lesson:21#step-25), Step 25) with the shader, the
   counts' set [[layout]] (Step 18), and a push-constant range of 4 bytes for the seed.

@figure aggregate

@plan
1. `occupancy.comp`: GLSL 450 with `GL_KHR_shader_subgroup_arithmetic`, `require`; local size 8 by 8; a std430 buffer
   `Counts` at set 0, binding 0, an array of `uint`, `count`; push constants, one `uint`, `seed`.
2. `Hash` as App A's; `Chance` of a cell as the README gives it, in `int`s and `uint`s only.
3. `main`: the cell is the global invocation's x and y; full is 1 if the hash's low 16 bits are below the chance, else
   0; the sum is `subgroupAdd()` of it; inside an `if` of `subgroupElect()`: the tile, the cell's y over 64 times 8 plus
   its x over 64, and `atomicAdd()` of the sum to that count.
4. `Heatmap.hpp`: `seed_` (62); a private function `MakeCounting`; a member `count_`, an `std::optional` of
   `Pipelines::Pipeline`. The constructor: `AddOption` of `"seed"`.
5. `Setup`: a step `"counting"`: `ComputePipelineBuilder` of `ShaderPath()` of `"Shaders/occupancy.comp"`, the set
   [[layout]], a push-constant range for `VK_SHADER_STAGE_COMPUTE_BIT` of the size of a `uint32_t`; into `count_`.

@rules
the extension `GL_KHR_shader_subgroup_arithmetic`, `require` | `subgroupAdd` is arithmetic's, and it turns on basic, whose `subgroupElect` the shader uses (Step 3; `renders/spirv.out`, lines 8 to 13).
every lane: `subgroupAdd` of its 0 or 1, before any `if` | the count of the whole subgroup. Stage 3's "Each subgroup adds up its full cells in one operation" looks for `OpGroupNonUniformIAdd`: without `subgroupAdd`, stage 3 stops (run b05). Measured: with `subgroupInclusiveAdd`, the elected lane, the first, holds its own value only, every tile's count is about an eighth, and the two checks of the counts fail, with the edge's, whose pixel is half tile 0's colour (`renders/appvariants.out`, run b01).
one lane of each subgroup, `subgroupElect`, adds | each lane holds the same sum. Measured: every lane adding it, stage 3 stops (run b03); stage 3's "One lane of each subgroup adds its subgroup's count" looks for `OpGroupNonUniformElect`.
`atomicAdd`, not `+=` | 64 groups of 8 subgroups each add to one tile. Measured: with `+=`, stage 3 stops (run b04); stage 3's "The counts are added to atomically" looks for `OpAtomicIAdd`.
the tile: (cell.y / 64) × 8 + cell.x / 64, with groups of 8 by 8 | a group, and so each of its subgroups, never spans two tiles. Checked by the two counts' checks; no run here changes the group size.

@checks The shader passes stage 3, and the app runs its 2 frames. Nothing dispatches it yet: the picture is the
background alone, and its check passes.

@hint
`atomicAdd(counts.count[tile], sum)`. `gl_GlobalInvocationID.xy` is a `uvec2`: an `ivec2` of it is the cell.

@pseudo
occupancy.comp: #version 450, arithmetic extension, local size 8 x 8
    buffer Counts { uint count[]; }; push constants: seed
main:
    cell = global id .xy
    full = (Hash(cell, seed) & 0xFFFF) < Chance(cell) ? 1 : 0
    sum = subgroupAdd(full)
    if subgroupElect():
        tile = (cell.y / 64) * 8 + cell.x / 64
        atomicAdd(counts.count[tile], sum)
Heatmap(): AddOption("seed", ..., seed_)
MakeCounting: ComputePipelineBuilder: SetShader(ShaderPath(...)),
    AddDescriptorSetLayout(setLayout_),
    AddPushConstantRange(COMPUTE, 0, sizeof(uint32_t)); Build into count_

@mine

@seen

## Step 20 · Counting, in the frame {quick}

@job
`ExecuteIteration`: the counting half of the frame, before anything else. The counts set to 0 with `vkCmdFillBuffer`; a
barrier from that clear to the compute shader; the counting pipeline, the set and the seed bound; the dispatch of 64 by
56 groups of 8 by 8; a barrier from the compute shader's writes to the vertex shader's reads, for the diamonds of
Step 22.

@idea
1. **Every frame from 0.** The counts are added to, never set, by the shader: `vkCmdFillBuffer` sets them to 0 first.
2. **Two barriers.** The fill's writes must be done before the shader adds; the shader's adds must be done before the
   vertex shader reads. `RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25) names each pair of stages and
   accesses. A fill is a clear command: its stage is `VK_PIPELINE_STAGE_2_CLEAR_BIT`, its access a transfer write.
3. **The groups.** 512 by 448 cells, 8 by 8 a group: 64 by 56, exactly.

@plan
1. First after beginning: `vkCmdFillBuffer` of the counts' `Handle()`, offset 0, `VK_WHOLE_SIZE`, 0.
2. `RecordMemoryBarrier` from `VK_PIPELINE_STAGE_2_CLEAR_BIT` and `VK_ACCESS_2_TRANSFER_WRITE_BIT` to
   `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and `VK_ACCESS_2_SHADER_STORAGE_READ_BIT` with
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`.
3. `Bind()` the counting pipeline; the set at `VK_PIPELINE_BIND_POINT_COMPUTE`; `vkCmdPushConstants` of `seed_`, compute
   stage, offset 0, 4 bytes; `vkCmdDispatch` of 512 / 8, 448 / 8 and 1 (the tile size and the group size as constants).
4. `RecordMemoryBarrier` from `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to
   `VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT` and `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`.

@rules
`vkCmdFillBuffer` to 0, every frame, before the dispatch | the shader only adds. Measured: without the fill, frame 2's counts include frame 1's, and both checks of the counts fail, with the edge's (run b02; `RunApps` runs 2 frames, the spec's `args` line).
a barrier from the fill to the compute shader | the shader adds to what the fill wrote. Measured: without it, stage 4 stops on a `READ_AFTER_WRITE` hazard at `vkCmdDispatch`: the compute shader "reads VkBuffer ... [counts], which was previously written by vkCmdFillBuffer" (`renders/appvariants.out`, run b06).
a barrier from the compute shader's writes to the vertex shader's reads | the diamonds read the counts (Step 21). Measured: without it, stage 4 stops on a `READ_AFTER_WRITE` hazard at `vkCmdDraw`: the vertex shader "reads VkBuffer ... [counts], which was previously written by vkCmdFillBuffer" (run b07). The layer names the fill, whose write the first barrier made visible to the compute stage only; it does not name the shader's atomic adds. Either way, the vertex shader needs this barrier.

@checks The counts are computed every frame now, and nothing draws them yet (Step 22): the background's check alone
passes.

@hint
`Sync::RecordMemoryBarrier` is in `Sync/Sync.hpp`. The dispatch is one call: the push constants, then
`vkCmdDispatch(cb, kTilesX * kTile / kGroup, ...)` with your constants.

@pseudo
ExecuteIteration, first:
    vkCmdFillBuffer(cb, counts_.Handle(), 0, WHOLE_SIZE, 0)
    RecordMemoryBarrier(CLEAR, TRANSFER_WRITE ->
                        COMPUTE_SHADER, STORAGE_READ | STORAGE_WRITE)
    count_.Bind(cb); bind set_ at COMPUTE; push seed_
    vkCmdDispatch(cb, 512 / 8, 448 / 8, 1)
    RecordMemoryBarrier(COMPUTE_SHADER, STORAGE_WRITE ->
                        VERTEX_SHADER, STORAGE_READ)

@mine

@seen As at Step 19: the background alone. The counts are made, and drawn from Step 22.

## Step 21 · The diamonds' shaders, and their pipeline {think}

@job
`Source/Shaders/heat.vert` and `Source/Shaders/heat.frag`, new, and a step of `Setup`, `"drawing"`, that builds the
graphics pipeline from them. No vertex buffer: the vertex shader makes every corner from its vertex and instance
numbers. Instance i below 56 is tile i's diamond, at `t` = its count over 4096; instance 56 is the ramp's bar, `t` from 0
at its left edge to 1 at its right. The fragment shader gives the ramp's colour at `t`, mixed in light. The pipeline: 4
samples, the `_SRGB` format, no culling, the counts' set, and 80 bytes of push constants for the fragment stage.

@idea
1. **Corners from numbers.** Six vertices an instance, two triangles: a diamond's corners are its centre plus or minus
   28 pixels on x or y; the bar's are the rectangle's. The [[layout]] is in pixels of a 512 by 512 picture, and clip space
   is that over 256, less 1 (Vulkan's y grows down, as the picture's does).
2. **The count, read where it is drawn.** The vertex shader reads the instance's count from the same buffer the counting
   shader added to: the set's binding is the vertex stage's too (Step 18), and the frame's barrier orders the two (Step
   20).
3. **The ramp, mixed in light.** Five stops, four pieces: `t` times 4, as an `int` at most 3, is the piece, and the
   fraction past it mixes the piece's two stops. The stops are light (Step 18), so the mix is of light; the `_SRGB` image
   encodes it as it is written (Lesson 46, Steps 4 and 5).
4. **No culling.** The pipeline builder culls back faces by default, counter-clockwise being the front
   ([Lesson 21](lesson:21#step-12), Step 12, the description's defaults; Step 17 wrote `SetCullMode`). Both triangles
   of every instance are listed clockwise on the screen: by Vulkan's area formula, with y down, each has a negative
   area, so each is a back face. A 2D picture has no back to hide: culling off.
5. **4 samples, both sides.** The pipeline's sample count must be the attachment's (`SetSampleCount`,
   [Lesson 21](lesson:21#step-18), Step 18).

@plan
1. `heat.vert`: GLSL 450; the counts at set 0, binding 0, `readonly`, std430, an array of `uint`; an output `t`, a
   `float` at location 0; two constant arrays of 6 `vec2`, the diamond's corners (0, -28), (28, 0), (0, 28), (0, -28),
   (0, 28), (-28, 0) and the bar's (32.5, 464), (480.5, 464), (480.5, 496), (32.5, 464), (480.5, 496), (32.5, 496).
2. If `gl_InstanceIndex` is below 56: the centre is the instance's column, instance % 8, and row, instance / 8, times 64,
   plus 32; the position, the centre plus the diamond's corner at `gl_VertexIndex`; `t`, the instance's count over 4096.
   Otherwise the position is the bar's corner and `t` its x less 32.5, over 448.
3. `gl_Position`: the position over 256, less 1, with z 0 and w 1.
4. `heat.frag`: push constants, an array of five `vec4`, `stops`; the input `t`; an output `vec4` at location 0. x is `t` clamped to 0 to 1,
   times 4; the piece, x as an `int` but at most 3; the colour, `mix()` of the piece's stop and the next by x less the
   piece, alpha 1.
5. `Heatmap.hpp`: a private function `MakeDrawing`; a member `draw_`. `Setup`: a step `"drawing"`:
   `GraphicsPipelineBuilder` with `AddShader` of each file's `ShaderPath()`, `SetColorFormat()` of `format_`,
   `SetSampleCount()` of `samples_`, `SetCullMode()` of `CullMode::None`, the set [[layout]], and
   `AddPushConstantRange` for `VK_SHADER_STAGE_FRAGMENT_BIT` from 0 of the size of `Ramp`; into `draw_`.

@rules
the pipeline's sample count, `samples_`, the image's | each colour attachment "must have been created with a sample count equal to the value of rasterizationSamples for the bound graphics pipeline" (`VUID-vkCmdDraw-multisampledRenderToSingleSampled-07285`). Measured: the pipeline of 1 sample with the image of 4, stage 4 stops on the validation error (run m02).
the colour format, `format_` | a pipeline for dynamic rendering names its attachments' formats; the rendering's is the image's. Checked only by reading it.
no culling | measured: with the builder's default, back faces culled, every diamond and the bar are culled, the picture is the background alone, and every check but the background's fails (run m04).
the diamonds at the README's centres, 28 pixels to a corner | the checks read the middles of tiles 0 and 44, and pixel (46, 18) on tile 0's edge: its middle is on the line from (32, 4) to (60, 32).
`t`: the count over 4096; the bar's from 0 at x = 32.5 to 1 at x = 480.5 | the checks read the bar at columns 144, 256 and 312: `t` at a pixel's middle, (144.5 - 32.5) / 448 = 0.25, and so on.
the ramp: the piece at most 3, mixed in light | at `t` = 1 the piece would be 4, past the last stop; that half is checked only by reading it: no checked pixel has `t` = 1. Measured: mixed as stored numbers, the colour at 0.625 is wrong while every stop is right (run g03, Step 22's rules).

@checks Nothing new: the pipeline exists, and Step 22 draws with it.

@hint
`gl_VertexIndex` and `gl_InstanceIndex` are `int`s. A `const vec2 name[6] = vec2[6](...)` is a constant array in GLSL.
`SetCullMode` takes `Pipelines::CullMode::None` (`Pipelines/GraphicsPipelineBuilder.hpp`).

@pseudo
heat.vert:
    if gl_InstanceIndex < 56:
        centre = (instance % 8, instance / 8) * 64 + 32
        p = centre + diamond[gl_VertexIndex]
        t = float(counts.count[instance]) / 4096.0
    else: p = bar[gl_VertexIndex]; t = (p.x - 32.5) / 448.0
    gl_Position = (p / 256 - 1, 0, 1)
heat.frag:
    x = clamp(t, 0, 1) * 4; i = min(int(x), 3)
    colour = (mix(stops[i].rgb, stops[i + 1].rgb, x - i), 1)
MakeDrawing: GraphicsPipelineBuilder: AddShader(heat.vert), (heat.frag),
    SetColorFormat(format_), SetSampleCount(samples_),
    SetCullMode(None), AddDescriptorSetLayout(setLayout_),
    AddPushConstantRange(FRAGMENT, 0, sizeof(Ramp)); Build into draw_

@mine

@seen As at Step 20: the pipeline is built, and nothing draws with it yet.

## Step 22 · A frame: the heat map, resolved and copied {think}

@job
`ExecuteIteration`, all of it now. After the counting, the two images go to `COLOR_ATTACHMENT_OPTIMAL`; one rendering
draws into the 4-sample image, cleared first to the background as light, and resolves it into the 1-sample image when it
ends; the pipeline, the viewport and scissor, the set and the ramp's push constants are bound, and `vkCmdDraw` draws 6
vertices for each of 57 [[instances]]. Then the resolved image goes to `TRANSFER_SRC_OPTIMAL`, and in place of Step 16's
clear it is copied, byte for byte, onto the target.

@idea
1. **Clear values are light, for an `_SRGB` image.** The image encodes whatever it is given, the clear too: the
   background, `0E1018`, is decoded first with Step 18's `Linear`, and comes out `0E1018` again.
2. **The resolve is part of the rendering.** `MakeResolvingColorAttachment` ([Lesson 45](lesson:45#step-15), Step 15)
   names the 4-sample view, the 1-sample view to resolve into, the clear, and averaging; when the rendering ends, each
   pixel's 4 samples become one. The samples are not stored: nothing reads them again.
3. **One copy, no conversion.** `vkCmdCopyImage` [[moves]] bytes: the resolved image holds encoded bytes, and so does the
   target afterwards. A blit would decode the `_SRGB` source to light and store light into the `UNORM` target, too dark.
4. **What the checks see.** The counts as the ramp's colours, the bar's stops and the mix between them, the background,
   and one pixel on a diamond's edge, half covered: the figure of Step 17.

@plan
1. After the counting: move the 4-sample image and the resolved image, each from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`.
2. The clear: `Linear()` of the background, as a `VkClearColorValue` of its red, green, blue and 1.
3. The attachment: `Rasterizer::MakeResolvingColorAttachment()` of the 4-sample image's `View()`, the resolved image's
   `View()` and the clear.
4. A `VkRenderingInfo`: the render area, the frame's target's `Area()`; one layer; one colour attachment, that one.
   `vkCmdBeginRendering`.
5. `Bind()` the drawing pipeline; the frame's `SetViewportAndScissor()`; the set at `VK_PIPELINE_BIND_POINT_GRAPHICS`;
   `vkCmdPushConstants` of `ramp_`, fragment stage, offset 0, the size of `Ramp`; `vkCmdDraw` of 6 vertices, 57
   [[instances]], from 0 and 0. `vkCmdEndRendering`.
6. The resolved image from `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL` to `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`.
7. The target to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`, as before; in place of the clear, one `VkImageCopy`: colour
   aspect, mip 0, layer 0, one layer, both sides; the extent the target's width, height and 1; `vkCmdCopyImage` from
   the resolved image to the target. Then the last move and the submit, as they are.

@rules
the images in `COLOR_ATTACHMENT_OPTIMAL` for the rendering | the layout `MakeResolvingColorAttachment` names for both views (`Rasterizer/Multisample.hpp`). Measured: without the two [[moves]], stage 4 stops: the submission expects each image in `COLOR_ATTACHMENT_OPTIMAL`, one error for each (run m06, made again on 22 November: `renders/fence_now.sh`, `renders/fence_now.out`).
the clear value decoded to light | the image encodes it. Measured: given as the stored bytes, the background comes out lighter, 66, 71, 86, and its check fails, with the edge's, whose pixel is half background (run g04).
resolved by averaging | "If imageView is not VK_NULL_HANDLE and has a non-integer color format, resolveMode must be VK_RESOLVE_MODE_NONE or VK_RESOLVE_MODE_CUSTOM_BIT_EXT or VK_RESOLVE_MODE_AVERAGE_BIT" (`VUID-VkRenderingAttachmentInfo-imageView-06129`, the 1.4.357 specification, as the layer's message in `renders/appvariants.out` quotes it; 1.3.275's list has no CUSTOM). Measured: with `SAMPLE_ZERO`, stage 4 stops (run m03).
the images `_SRGB`, the shader writing light | Lesson 46: the image encodes once. Measured: the images `UNORM` and the shader encoding itself, every stop and every count is right, and the resolve then averages stored numbers: the edge's pixel is 47, 27, 68 where this app's is 58, 29, 82, and every check passes (run g05; `appvariants.sh` prints the pixel). Vulkan allows a GPU to resolve an `_SRGB` image that way too: "If the numeric format of the resolve attachment uses sRGB encoding, the implementation should convert samples from nonlinear to linear before averaging samples" (the Vulkan specification, 1.4.357, "Render Pass Multisample Resolve Operations"): should, not must. So the check of the edge accepts both, each 7 from its middle of 8, and only the 4 samples are checked. It assumes the standard sample [[locations]] (Lesson 25, Step 16), which this GPU has (`standardSampleLocations` true); on a GPU without them 1 or 3 samples may be inside, and the check may fail. Mixed as stored numbers throughout, every stop is right, and the colours between stops are not: the two diamonds' (whose counts fall between stops), the edge's, and "Between two stops the ramp is mixed in light", 218, 102, 76 for 220, 112, 78 (run g03).
`vkCmdCopyImage`, not a blit, of the whole target | the bytes as they are (idea 3); the copy's formats are size-compatible twins (Step 17). A blit converts: it decodes the `_SRGB` bytes to light and stores light in the `UNORM` target, too dark; Lesson 46, Step 5 measured it, an `_SRGB` 188 blitted into a `UNORM` image coming out 128. Checked only by reading it: no run here blits.
the resolved image to `TRANSFER_SRC_OPTIMAL` before the copy | the layout the copy names for its source; the barrier also makes the copy wait for the resolve. Measured: without the move, stage 4 stops: the copy's source is not in `TRANSFER_SRC_OPTIMAL`, and the copy has a `READ_AFTER_WRITE` hazard with the resolve (run m05).

@checks

@hint
`VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO}`, then its fields. `frame.SetViewportAndScissor(cb)` covers
the target, which the images match in size. `VkImageCopy` has `srcSubresource`, `srcOffset`, `dstSubresource`,
`dstOffset` and `extent`.

@pseudo
after the counting:
    TransitionImage(samples, UNDEFINED -> COLOR_ATTACHMENT)
    TransitionImage(resolved, UNDEFINED -> COLOR_ATTACHMENT)
    background = Linear(0x0E1018); clear = (background.rgb, 1)
    colour = MakeResolvingColorAttachment(samples' view, resolved's view,
                                          clear)
    rendering: area = frame.Target().Area(), 1 layer, 1 colour: colour
    vkCmdBeginRendering(cb, &rendering)
    draw_.Bind(cb); frame.SetViewportAndScissor(cb); bind set_ at GRAPHICS
    vkCmdPushConstants(cb, draw_.Layout(), FRAGMENT, 0, sizeof(Ramp),
                       &ramp_)
    vkCmdDraw(cb, 6, 57, 0, 0); vkCmdEndRendering(cb)
    TransitionImage(resolved, COLOR_ATTACHMENT -> TRANSFER_SRC)
    (Step 16: the target to TRANSFER_DST)
    copy: colour, mip 0, layer 0, 1 layer, both sides; the target's size
    vkCmdCopyImage(cb, resolved, TRANSFER_SRC, target, TRANSFER_DST, copy)
    (Step 16: the target to FinalLayout(), end, Submit)

@mine

@seen

# Run it

## Step 23 · Run it {quick}

```
REM Linux: ./RunApps.sh 62
RunApps.bat 62
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe, whose
subgroups are 8 wide, and 4 wide when asked as Step 6 did) and the course's reference framework in place of yours (What
you see now, at each step). It has not been run on Windows or on a hardware GPU, so no GPU whose subgroups are 16, 32 or
64 wide has run these apps; every check reads something Step 6 explains is the same at any width, and the 4-wide runs
are the measured part of that. No window was opened: this machine has no display. The framework's
`--headless_surface` runs the window path on a surface with no screen, the targets a swapchain's
`B8G8R8A8_UNORM` images, as the run's "Swapchain created" lines show (so `SrgbTwin` gives App B's images
`B8G8R8A8_SRGB`). Both finished apps, with validation layer 1.4.357 on and no report from it, each capture checked
against its `expected.spec` (`renders/window.sh`):

@terminal renders/window.out

Then play: both apps take `--seed`, a new sky and a new field. And look at App A's gold rows on your own GPU: they are
its subgroups.

@box At work
Reductions in real shaders are written this way: the subgroup's part with one operation, then one value a subgroup
through shared memory or one atomic a subgroup, and the count of subgroups read, never written in. A vote,
`subgroupAny` or `subgroupAll`, lets a whole subgroup take one branch or skip work together. Testing such code needs a
GPU whose subgroups differ from the one it was written on, or a device that can be asked for another width, as
llvmpipe was here.
@end

# Where this shows up next

- [Lesson 63](lesson:63) is the rest of what a subgroup can do: ballots, shuffles and clustered operations.
