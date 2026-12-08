lesson: 58
title: Reductions and prefix sums
emoji: 🌲
kind: Shader
time: about three hours: ten minutes of warm-up, forty of reading with measurements, then fifteen steps over two apps, each run.

# Warm-up

One fixit from Lesson 57, about ten minutes, and it runs backwards: a bug report describes a broken blur, and the job
is to break the correct one the same way. Before you open a hint, say which of the tile's loads only the last
invocation of a group makes.

@fixit 57a

# Before you start

@outcome
Two of the shapes most GPU questions take, and two apps of yours that use them. A reduction: many values in, one out.
A prefix sum: each value replaced by the sum of everything up to it. Measured first, on the course's GPU: what one
shared total that every invocation adds to gives, what a tree gives with and without its barriers, which of the prefix
sum's barriers the result shows, and two orders of adding the same floats. Then App A finds the brightest star of a sky
of 234,256 pixels with a max reduction, rings it in gold, and checks the GPU's answer against the CPU's own: the green
frame is that check passing. App B stacks 64 ribbons over 121 columns, each column's running totals a prefix sum built
from subgroup operations, and draws them through an index buffer.

**Time:** about three hours: ten minutes of warm-up, forty of reading with measurements, then fifteen steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Many values in, one out {background}

A sum, a maximum, a count of the values that pass a test: a reduction. On the CPU it is a loop. On the GPU each value
is an invocation, and the obvious way to sum a group's 64 is one shared total that every invocation adds its value to.
The values here are 1, 2 and 3 in turn, so the four groups' sums are 127, 128, 129 and 127 (line 1). Measured in a new
device, five runs each way; a second new device gave the same numbers (lines 12 to 21 of the maintainer's
measurement: `renders/measure58.cpp`, run by `renders/make.sh`, which printed `renders/make.out`):

@terminal renders/make.out 1-6

`total = total + v` lost most of them: 15 where 127 belongs. Each invocation reads the total, adds, and writes it back,
and an invocation that read before another wrote overwrites that write. `atomicAdd(total, v)` reads, adds and writes as
one step, and is right: but every invocation of the group then takes its turn at one place.

## Step 2 · A tree {background}

A tree sums without one place that everyone writes. Half the invocations add the value of a partner, stride places to
their right, to their own; then half of those; down to one. Here is a tree over 8 values, group 0's first 8, with
strides 4, 2 and 1; the shader does the same over 64, with strides 32 down to 1:

@figure tree

No two invocations write the same entry in a step, and 64 values take 6 steps: stride 32, 16, 8, 4, 2, 1. Invocation 0
ends with the sum.

## Step 3 · A barrier in every step {background}

Each step reads what the step before it wrote, so each step ends with a [[barrier]]. Without the [[barrier]] in the loop
(line 4 above): 64, 63, 65 and 64, about half of each sum, the same in every run. Unlike Lesson 57's blur, the
mistake shows every time here.

The [[barrier]] goes after the `if`, not inside it. Lesson 57, Step 3: every invocation of the group must reach the same
[[barrier]], so the invocations that added nothing in a step still reach it. So the guard, "is my local x below the
stride?", is around the add alone, and each pass of the loop ends with the [[barrier]], outside the guard, where every
invocation of the group comes, whether it added or not.

Put inside the `if`, the [[barrier]] is reached only by the invocations that added, and Lesson 57, Step 3 quoted the
rule it then breaks: "behavior is undefined unless all invocations within Execution execute the same dynamic instance
of this instruction". On the course's GPU it does not show: the sums came out right in all ten runs, five in each of
two new devices (the second device's line is the same):

@terminal renders/make.out 7-7

So no check of a picture can catch it, here: that the sums come out right rests on what this GPU happens to do with
undefined behaviour, and another GPU need not do the same. App A's tree is the same shape, and the same mistake in it
passes all five of `RunApps`' stages (run a03, Step 7).

## Step 4 · A prefix sum {background}

An inclusive prefix sum replaces each value with the sum of it and every value before it: 1, 2, 3, 1 becomes 1, 3, 6,
7. It is how a GPU finds where each of many results goes in one array: the sum of the counts before it (an exclusive
prefix sum, the inclusive one minus its own count). In shared
memory it takes rounds: at distance d = 1, 2, 4 ... 32, each invocation adds the running total d places to its left.

@figure scan

Before the first round, a [[barrier]] after `running[lx] = v`: round 1 reads the value one place to the left, which
another invocation wrote. Then a round reads an entry that another invocation of the same round writes. So each round
needs two [[barriers]]: one after the read, so that no write of this round lands before every read, and one after the
write, so that the next round reads this round's totals:

@figure rounds

Measured above, with the 256 prefix sums compared with the CPU's:

@terminal renders/make.out 8-11

Without the [[barrier]] after the read, 220 of 256 are wrong, every run. Without the one after the write, none, on this
GPU, and none without the one before the loop. Those two are still needed. Without them, a read of an entry and
another invocation's write of the same entry have nothing ordering them, in round 1 or in the round after a write:
that is a data race (Step 6 quotes the specification's definition), whatever this GPU's schedule happens to do with
it, and on another GPU's schedule the read can come first.

## Step 5 · Floats, and the order of the adds {background}

The tree adds in a different order from a loop. For integers the sum is the same; for floats each add rounds, and the
rounding depends on the order. 64 floats, 0.1, 0.2 and 0.3 in turn, added by the tree on the GPU and in order on the
CPU:

@terminal renders/make.out 22-23

Neither is wrong: each is the sum of the same 64 values rounded at different moments. Lesson 53, Step 4 gave the bound
for a sum in order; a check of a GPU's float sum allows for it, and never compares with `==`. This lesson's two apps
work in whole numbers only, so their answers are exact, and App A's check compares with `==`.

## Step 6 · Two levels, and a data race {background}

A group's tree ends with one value, the group's. App A's sky is 484 by 484 pixels: 31 by 31 groups of 16 by 16, and
nothing in one dispatch lets a group wait for another, since `barrier()` holds the invocations of one group only
([Lesson 57](lesson:57#step-3), Step 3). So a reduction over many groups has two levels. Inside each group, the tree in
shared memory (Steps 2 and 3). Across the groups, one atomic operation each into a single result in a buffer: 961
atomics, where Step 1's one shared total took one for every value. A second dispatch over the 961 group results would
be another way; App A does not need it.

A tree is not only for sums. It works for any operation that gives the same answer in any order of pairing: the sum of
whole numbers, the largest, the smallest. App A's tree keeps the larger of two keys at each step, where Step 2's added
two values, and an invocation with no pixel brings the value that changes nothing: 0, for the largest of unsigned
numbers as for a sum.

A running total over the 64 values of a group meets subgroups ([Lesson 19](lesson:19)): on the course's GPU a subgroup
has 8 lanes ([Lesson 19](lesson:19#step-2), Step 2), so a group of 64 is 8 subgroups. `subgroupInclusiveAdd` gives each
lane the running total of its own subgroup in one operation, with no shared memory and no [[barrier]]. Across the 8
subgroups the totals go through shared memory: one lane of each subgroup writes its subgroup's total, a [[barrier]],
then each lane adds the totals of the subgroups before its own. App B stacks its ribbons this way.

@figure levels

A running total is in order, so each lane must know its place. Vulkan does not promise that a subgroup holds
consecutive invocations: "There is no direct relationship between SubgroupLocalInvocationId and LocalInvocationId or
LocalInvocationIndex". What it does promise, when the subgroups are full, is that "applications can compute their own
local invocation index to serve the same purpose: index = SubgroupLocalInvocationId + SubgroupId × SubgroupSize" (both
from the specification, 1.4.357, at `SubgroupLocalInvocationId`; the same in 1.3.275). Full subgroups hold when the shader's SPIR-V is version
1.6 or later and the group's x size is a multiple of the subgroup's size. Your framework compiles every shader for Vulkan
1.3 ([Lesson 21](lesson:21#step-9), Step 9), which is SPIR-V 1.6. The apps' compute shaders, compiled for the same target
with `glslangValidator` (`renders/spirv.sh`, which printed `renders/spirv.out`):

@terminal renders/spirv.out 1-3

A group of 64 is a multiple of every subgroup size up to 64; Vulkan allows sizes up to 128, so App B asks the GPU its
largest before it runs. [Lesson 62](lesson:62) comes back to this numbering.

Both levels have one more rule in common. Two invocations that touch one location, "at least one of X and Y is a
write", with nothing ordering them, are a data race in the specification's memory model, and it says "Applications
must ensure that no data races occur during the execution of their application" (1.4.357, the memory model appendix; the same in 1.3.275).
Atomic operations are the exception the definition names: "X and Y are not mutually-ordered atomic operations". So the
groups' bests meet through `atomicMax`, never a plain store; and each subgroup's total is written by one lane, then read
only after a [[barrier]].

## Step 7 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every
line of what was said, less the Why and Hint paragraphs under a failed check, is in `renders/appvariants.out`). App A's checks read the picture of frame 1; the verdict is its
frame's colour. Every run had validation layer 1.4.357, with its synchronisation checks on, on lavapipe (llvmpipe, a
software GPU; Vulkan 1.4.318), through the framework's own messenger: it logs each error the layer reports and lets
the call go on, and the run fails at its end when there was any, so `RunApps` stops at stage 4:

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 55 | the groups rounded down, 30 x 30 | stage 5, 0 of 4 | the ring, no ring at the decoy, the last column, the verdict |
| a02 | 58 | no [[barrier]] at the end of the tree's steps | stage 5, 1 of 4 | the ring, no ring at the decoy, the verdict |
| a03 | 58 | the tree's [[barrier]] inside the `if` | passes, 4 of 4 | none |
| a04 | 58 | an invocation past the edge returns before the [[barriers]] | stage 5, 1 of 4 | the ring, no ring at the decoy, the verdict |
| a05 | 58 | an invocation past the edge brings `0xFFFFFFFF`, not 0 | stage 5, 2 of 4 | the ring, the verdict |
| a06 | 58 | a plain store into the result, not `atomicMax` | stage 5, 2 of 4 | the ring, the verdict |
| a07 | 58 | the key without the index | stage 5, 2 of 4 | the ring, the verdict |
| a08 | 58 | the index above the brightness in the key | stage 5, 2 of 4 | the ring, the verdict |
| a09 | 58 | the result never cleared | stage 5, 2 of 4 | the ring, the verdict |
| a10 | 26 | no barrier between the clear and the reduction | stage 4 | a hazard |
| a11 | 26 | no barrier between the reduction and the paint | passes, 4 of 4 | none |
| a12 | 58 | no `barrier()` in the reduction at all | stage 3 | "The tree's steps wait for each other" |
| a13 | 53 | the CPU's index x * 484 + y | stage 5, 3 of 4 | the verdict |
| a14 | 53 | the check in frame 0, before any reduction | stage 5, 3 of 4 | the verdict |
| a15 | 26 | no barrier to the host's read | passes, 4 of 4 | none |
| a16 | 58 | the tree's first stride 64, not 128 | stage 5, 1 of 4 | the ring, no ring at the decoy, the verdict |
| a17 | 26 | the target cleared without its move to `TRANSFER_DST_OPTIMAL` | stage 4 | a validation error (`VUID-vkCmdDraw-None-09600`) |
| a18 | 26 | the target left in `TRANSFER_DST_OPTIMAL` | stage 4 | a validation error (`VUID-vkCmdDraw-None-09600`) |
| a19 | 15 | the result made without transfer destination usage | stage 4 | a validation error (`VUID-vkCmdFillBuffer-dstBuffer-00029`) |
| a20 | 26 | the picture made without storage usage | stage 4 | a validation error (`VUID-vkCmdDispatch-None-08114`) |
| a21 | 26 | no barrier between the clear and the blit | stage 4 | a hazard |
| a22 | 26 | the picture never [[moved]] to `GENERAL` | stage 4 | a validation error (`VUID-vkCmdDraw-None-09600`) |
| b01 | 58 | the lower edge inclusive of its own height | stage 5, 2 of 5 | band 0, band 40, band 63 |
| b02 | 58 | a subgroup counts its own total among those before it | stage 5, 0 of 5 | band 0, band 40, band 63, above the top, one colour |
| b03 | 58 | no `barrier()` after the subgroups' totals | stage 3 | "The subgroups' totals are written before they are read" |
| b04 | 58 | the top of each column never written | stage 5, 4 of 5 | band 63 |
| b05 | 19 | no totals across subgroups | stage 5, 2 of 5 | band 0, band 40, band 63 |
| b06 | 19 | `subgroupAdd` inside the `subgroupElect()` branch | stage 5, 3 of 5 | band 40, band 63 |
| b07 | 19 | the band numbered by `gl_LocalInvocationIndex` | passes, 5 of 5 | none |
| b08 | 19 | the subgroup size written in as 32 | stage 5, 2 of 5 | band 40, band 63, one colour |
| b09 | 22 | the first triangle starting on the upper edge | stage 5, 2 of 5 | band 0, band 40, one colour |
| b10 | 22 | the colour not `flat` | stage 5, 2 of 5 | band 0, band 40, one colour |
| b11 | 22 | the indices bound as `VK_INDEX_TYPE_UINT32` | stage 4 | a validation error (`VUID-vkCmdDrawIndexed-robustBufferAccess2-08798`) |
| b12 | 22 | a triangle strip | stage 5, 4 of 5 | one colour |
| b13 | 26 | no barrier between the scan and the draw | passes, 5 of 5 | none |
| b14 | 22 | back faces culled | passes, 5 of 5 | none |
| b15 | 19 | no subgroup operation: the running totals by loops | stage 3 | "The running totals come from subgroup operations" |
| b16 | 21 | the vertex buffer without vertex usage | stage 4, exit code 134 | the framework's assertion |
| b17 | 21 | the index buffer without index usage | stage 4, exit code 134 | the framework's assertion |
| b18 | 26 | the target never [[moved]] to `COLOR_ATTACHMENT_OPTIMAL` | stage 4 | a validation error (`VUID-vkCmdBeginRendering-pRenderingInfo-09592`) |
| b19 | 26 | the target left in `COLOR_ATTACHMENT_OPTIMAL` | stage 4 | a validation error (`VUID-vkCmdDraw-None-09600`) |
| b20 | 21 | no viewport and scissor | stage 4 | a validation error (`VUID-vkCmdDrawIndexed-None-07832`) |
| b21 | 21 | the store op `DONT_CARE` | passes, 5 of 5 | none |
| b22 | 56 | 120 groups, one column short | passes, 5 of 5 | none |

The VUID in the last column is the one the layer printed. For a17, a18 and b19 it printed
`VUID-vkCmdDraw-None-09600`, whose words are about a descriptor's image at a draw, though App A never draws: the error
itself is the submission's check of the target's layout, quoted in Steps 9 and 17.

The lessons are those each mistake belongs to: this lesson's (58); the older ones the apps use (55, 53, 19 and 22);
Lesson 26 for the barriers and the images' layouts; and Lessons 15, 21 and 56 for a buffer's usage, the draw's
bindings and state, and the group count.

Every check of both apps fails for at least one mistake aimed at it, and every older lesson has at least one mistake
that is caught, by a check of the picture, at stage 3 or at stage 4, but one: Lesson 56, whose only mistake here, the
scan dispatched one column short (b22), passes. Eight pass every stage, measured. Two rest on what this GPU happens to do: the tree's [[barrier]] inside its `if`
(a03, undefined behaviour, as Step 3 found), and the bands numbered by `gl_LocalInvocationIndex` (b07), which agrees
with the subgroup numbering here and is not promised to elsewhere. Three are barriers the validation layer (1.4.357,
with its synchronisation checks on) did not report: between the reduction and the paint shader (a11), to the host's read (a15:
the key was right after the fence all the same, though [Lesson 16](lesson:16#step-4), Step 4 says the barrier is needed
even on coherent memory), and between App B's scan and its draw (b13). The store op `DONT_CARE` (b21) kept the
drawing here. The scan one column short (b22) draws a fan of wrong triangles on the right half, where no check looks.
And one is no mistake here: with back faces culled (b14), every triangle of App B winds the way counted as the front.
Each step's rules say which of its lines are checked only by reading them.

# Part 2 · Where the code goes

## Step 8 · Two apps, five and six files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/58a/Source/` (new) | `main.cpp`, `Starfinder.hpp`, `Starfinder.cpp`, `Shaders/brightest.comp`, `Shaders/sky.comp` | 9 to 16 |
| `Apps/58b/Source/` (new) | `main.cpp`, `Ribbons.hpp`, `Ribbons.cpp`, `Shaders/ribbons.comp`, `Shaders/ribbons.vert`, `Shaders/ribbons.frag` | 17 to 23 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21): `Setup` makes what every frame uses,
`ExecuteIteration` records and submits one frame, and `main.cpp` is the one line that runs it, as in
[Lesson 56](lesson:56)'s two apps. Each app also uses two older lessons, where it needs them:

- App A uses [Lesson 55](lesson:55) (`DispatchFor` for a sky that is not a multiple of the group, `ValidateDispatch`
  and `SharedMemoryFits` against the GPU's limits) and [Lesson 53](lesson:53) (the GPU's answer compared exactly with a
  reference written apart from it, and the verdict drawn).
- App B uses [Lesson 19](lesson:19) (`subgroupInclusiveAdd` and `subgroupAdd`, and the GPU asked what its subgroups can
  do) and [Lesson 22](lesson:22) (a triangle list through an index buffer, each triangle's first vertex chosen for its
  flat colour).

The barriers between their commands are [Lesson 26](lesson:26)'s, as in every app since Lesson 56.

`RunApps 58` runs both apps, App A and then App B, each through the five stages; `RunApps 58a` runs only App A. Run
`RunApps.bat 58a` (Linux: `./RunApps.sh 58a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, and a grey frame {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Starfinder.hpp` and `Starfinder.cpp`. The class
`Apps::Starfinder` makes the device in `Setup` and, each frame, clears the whole target to grey, `4C566A`, the colour the
frame keeps until the check of Step 16 has a verdict, and leaves the target in the layout the framework expects. Its
input is the command line, which the framework reads; its result, a captured frame: grey. A device that cannot be made,
or a submission that fails, comes back from `Setup` or `ExecuteIteration` as an error, which the framework logs before it
ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and the
   frame loop; the app says what it makes and what a frame does. `main.cpp` hands the class to `FRG::Framework::Run`,
   which makes it, parses the options, calls `Setup` once and `ExecuteIteration` once a frame (Lesson 56, Step 8 wrote
   the same shape).
2. **Setup as named steps.** `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order, stops at
   the first failure and logs which step failed and why. The first step is `CreateDevice`, given a `DeviceFeatureSet`
   ([Lesson 06](lesson:6#step-16), Step 16) that asks for a queue family that can also dispatch compute work: both of
   App A's shaders are compute shaders.
3. **The frame starts from nothing.** The target is in `UNDEFINED` at the start of every frame. To clear it, it goes to
   `TRANSFER_DST_OPTIMAL` first, a layout a clear may write in (`TransitionImage`, [Lesson 26](lesson:26#step-14),
   Step 14, which works out the barrier's stages and accesses from the two layouts).
4. **The clear, then the layout the framework reads.** `vkCmdClearColorImage` writes the grey into every pixel. The
   framework captures the target after the frame (or, with a window, presents it) from `FinalLayout()`, so the frame's
   last command puts it there.
5. **One submission.** The frame's command buffer is begun, recorded, ended, and given to `Submit` once; the framework
   then waits for the frame's fence.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Starfinder.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Starfinder`.
2. `Starfinder.hpp`: the class `Starfinder`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`.
3. `Starfinder.cpp`: a constant `kNotChecked`, `0x4C566A`, in an unnamed namespace; the constructor passes the name
   `"Starfinder"` and a one-line brief to `App`.
4. `Setup`: return `RunSteps` of one step, `"device"`, which makes a `DeviceFeatureSet`, calls its
   `ComputeOperations()`, and returns `CreateDevice` given that set, moved in: a feature set cannot be copied.
5. `ExecuteIteration`: take the frame's command buffer and begin it, for one submission.
6. Move the target, the `Image()` of the frame's `Target()`, from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with `TransitionImage`, colour aspect.
7. Clear it with `vkCmdClearColorImage` to `Colour::FromHex()` of `kNotChecked`, as a clear colour, over its one mip
   level and one layer.
8. Move it from `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` to the target's `FinalLayout()`; end the command buffer; return
   what the frame's `Submit` returns.

@rules
the class `Apps::Starfinder`, derived from `FRG::Framework::App`, in `Source/Starfinder.hpp` and `Source/Starfinder.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names: checked only by reading it, since any names that build would run.
a device with `ComputeOperations()` | the shaders are compute shaders: the set asks for a queue family that can also dispatch compute work (`Devices/DeviceFeatureSet.hpp`), and the framework chooses a GPU that has everything the set requires. Checked only by reading it: every queue family of the course's GPU can dispatch compute work.
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`, the same in 1.4.357 and 1.3.275), and the framework starts every frame with the target in `UNDEFINED`. Measured: without the move, stage 4 stops: the submission expects the target "to be in layout VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED" (run a17).
the target left in `FinalLayout()` | the framework reads the target from that layout after the frame (`Framework/App.hpp`, `TargetImage::FinalLayout`). Measured: left in `TRANSFER_DST_OPTIMAL`, stage 4 stops: the framework's own submission expects it "to be in layout VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL" (run a18).
one `Submit` a frame | `Framework/App.hpp`, `Frame::Submit`: a second `Submit` is refused by `Submit` itself, `InvalidArgument`, "Frame::Submit called twice in frame N: a frame submits once", and submits nothing; none is reported by `ExecuteIteration`'s caller, "ExecuteIteration must Submit exactly once; frame N submitted 0 times". Checked only by reading it here.

@checks Stage 3 first looks for `Source/Shaders/brightest.comp`, which Step 12 writes: no check is read until then.

@hint
Lesson 56, Step 8's app is the same shape: the class, `Setup` with `RunSteps` and its steps as lambdas,
`ExecuteIteration` with `frame.CommandBuffer()`, `vkBeginCommandBuffer`, `vkEndCommandBuffer` and `frame.Submit`. The
trap is the same too: `DeviceFeatureSet` cannot be copied, so make it, call `ComputeOperations()` on it, then
`std::move` it in.

@pseudo
main(argc, argv): return Run<Apps::Starfinder>(argc, argv)

Starfinder(): App("Starfinder", "The brightest star of a ...")

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet; features.ComputeOperations()
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST,
                         FromHex(kNotChecked) as a clear colour, all of it)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 12 writes.

## Step 10 · The sky, and the CPU's answer {think}

@job
`Starfinder.hpp` and `Starfinder.cpp` again: a second step of `Setup`, `"sky"`, and the app's two options. `MakeSky`
fills `sky_`, one brightness from 0 to 16383 for each of the sky's 484 by 484 pixels, row after row, exactly as the
README says: the Milky Way, `--stars` random stars from a generator seeded with `--seed`, then the decoy and the
brightest star placed by hand. Then it works out `expected_`, the largest key of the sky, by a plain loop, and logs where
it is. A target smaller than the sky is refused, `InvalidArgument`.

@idea
1. **Options are members.** `AddOption` (`Framework/App.hpp`, [Lesson 37](lesson:37#step-17), Step 17) in the constructor ties `--seed` and `--stars` to members;
   the framework writes the parsed values into them before `Setup`, and the member's starting value is the default.
2. **A sky that is the same everywhere.** `Common::CpuRandom` (`Common/CpuRandom.hpp`, as
   [Lesson 56](lesson:56#step-16)'s App B used it in Step 16): "The same seed gives the same
   numbers on every machine and compiler", so the checks can read pixels at known places. The stars' glow is worked out
   in whole numbers, `peak * 4 / (4 + 3 * d2)`, so no rounding of a float can differ from machine to machine either.
3. **Two stars by hand.** The brightest, 16383 at (482, 141), sits in the last, part-full column of groups (Step 15
   says why there); a decoy, 15000 at (97, 352), is where a reduction that misses the brightest lands. Every random star
   is at most 12862, so both are unique.
4. **One number for brightness and place.** The key of a pixel is its brightness shifted up 18 bits, or'd with its
   index: the largest key is the brightest pixel, and it says where that pixel is (the figure). One `uint32_t`, so one
   `atomicMax` will be able to compare it (Step 12). `Key` is a small function of the class, for the CPU's side.
5. **The reference, written apart.** A plain loop over all 234,256 pixels, `std::max` of their keys: a different program
   from the shader's tree, computing the same answer ([Lesson 53](lesson:53#step-2), Step 2). Step 16 compares the two.

@figure key

@plan
1. `Starfinder.hpp`: a public static function `Key` of a brightness and an index, returning the brightness shifted left
   by 18, or'd with the index; private: `MakeSky`; the options `seed_` (58) and `stars_` (1200), both `uint32_t`; a
   vector `sky_` of `uint32_t`, and `expected_`, 0.
2. `Starfinder.cpp`: the constants `kSky`, 484; the brightest star's place and peak, 482, 141 and 16383; the decoy's,
   97, 352 and 15000. The constructor: `AddOption` of `"seed"` and of `"stars"`, each with a line of help and its member.
3. `Setup`: a second step, `"sky"`, calling `MakeSky()`.
4. `MakeSky`: if `TargetWidth()` or `TargetHeight()` is below 484, return `Failed` with `ErrorCode::InvalidArgument` and
   a sentence. Make `sky_` 484 times 484 zeros.
5. The Milky Way: for every pixel, `d` is how far the sum of its x and y is from 483, never below 0; where `d` is below
   150, the pixel is 150 less `d`, times 6.
6. A lambda `star` of a centre and a peak: for each `dx` and `dy` from -3 to 3 whose squares add to at most 9, and whose
   pixel is inside the sky, the pixel becomes the larger of what it holds and the peak times 4, over 4 plus 3 times `d2`, the sum of the squares.
7. A `CpuRandom` seeded with `seed_`; `stars_` times: `x`, `y` and `u` from `Below()` of 484, 484 and 1000, in that
   order, and a star at (x, y) whose peak is 400 plus `u` cubed over 80000, in whole numbers. Then the decoy's star, then the brightest's.
8. `expected_`: the largest `Key()` of each pixel's brightness and its index. Log the brightness and the place it names
   (`expected_` shifted right 18; the low 18 bits, mask `0x3FFFF`, modulo and divided by 484); return `Ok()`.

@rules
the sky's numbers, and their order, as the README gives them | the checks read pixels whose colour comes from them: "No ring round the next brightest" reads the Milky Way's brightness 624 at the decoy's left, through the colour Step 13 gives it.
the brightest star, 16383 at (482, 141), and the decoy, 15000 at (97, 352), placed after the random stars | the ring and the last-column checks look at those two places; a random star is at most 12862, so neither can be outshone.
the key: brightness in bits 31 to 18, the index `y * 484 + x` in bits 17 to 0 | 16383 needs 14 bits and the largest index, 234255, needs 18: together exactly 32. The shader builds the same key (Step 12), and the check compares them whole (Step 16).
`expected_` from a plain loop over every pixel, not from the shader's code | a reference that shares the code under test shares its mistakes (Lesson 53, Step 2). Measured: with the CPU's index written x * 484 + y, rows and columns swapped, the verdict is red and only "The GPU's brightest is the CPU's" fails (`renders/appvariants.out`, run a13).
a target smaller than 484 either way refused, `InvalidArgument` | the blit (Step 14) would reach past the target's edge: refused at once, with a sentence. Measured with `--width 400 --height 400`: exit code 1, "Setup failed at step 2 of 5, sky: InvalidArgument: the target must be at least 484 pixels each way to hold the sky" (`renders/options.out`).

@checks Still stage 3: the shader is Step 12's.

@hint
`std::max` for both the glow and the reference. Keep the star's loops in `int`, since `dx` and `dy` go
below 0, and turn them to `uint32_t` only for the index. `Below(n)` gives a whole number from 0 to n - 1.

@pseudo
Key(b, i): return (b << 18) | i

MakeSky:
    target smaller than 484 either way: Failed(InvalidArgument, ...)
    sky_ = 484 * 484 zeros
    each (x, y): d = |x + y - 483|
        if d < 150: sky_[y * 484 + x] = (150 - d) * 6
    star(x, y, peak): each dx, dy in -3..3 with d2 = dx*dx + dy*dy <= 9,
        inside the sky: v = max(v, peak * 4 / (4 + 3 * d2))
    random = CpuRandom(seed_)
    stars_ times: x = Below(484); y = Below(484); u = Below(1000)
                  star(x, y, 400 + u * u * u / 80000)
    star(97, 352, 15000); star(482, 141, 16383)
    expected_ = max of Key(sky_[i], i) over every i
    log "the CPU's brightest: brightness <b> at (<x>, <y>)"; return Ok()

@mine

@seen Still stopped at stage 3: the spec names `Shaders/brightest.comp`, which Step 12 writes.

## Step 11 · The buffers, and the picture {quick}

@job
`Starfinder.hpp` and `Starfinder.cpp`: a third step of `Setup`, `"buffers"`, which makes three objects and keeps them as
members. The sky's brightness values in a buffer the shaders read; the result, one key, in a buffer the reduction
writes, each frame clears, and the CPU reads; and the picture, an image of 484 by 484 that the paint shader writes and
the frame blits onto the target. A failure to make any of them comes back as it was.

@idea
1. **The sky, copied once.** `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19) makes a host-visible buffer of
   exactly the data's size, with the usage given, and copies the data in when it is made. `sky_` is filled by the step
   before, so the order of `Setup`'s steps is the order of the work.
2. **The result: a buffer the CPU can read.** One `uint32_t`, host-visible (a `HostBuffer` too), so that after a
   frame's fence the CPU can read it through its mapping (Step 16). Two usages: storage, for the shaders' atomics and
   reads, and transfer destination, for the clear each frame gives it (Step 15).
3. **A starting value that shows a mistake.** The result starts as `0xFFFFFFFF`, larger than any pixel's key
   (16383 << 18 | 234255 is `0xFFFF930F`): no `atomicMax` can lower it, so a frame that forgets to clear the result
   draws no ring at all, where a start of 0 would hide the mistake: every frame finds the same largest key.
4. **The picture: an image of the app's own.** With `--window` the target is a swapchain image, `B8G8R8A8_UNORM`, made
   with transfer usages and no storage usage ([Lesson 37](lesson:37#step-16), Step 16), so no shader may store to it.
   The paint shader writes this image, `R8G8B8A8_UNORM` (its `rgba8`), and the frame blits it: storage usage and
   transfer source usage, as Lesson 56's card had.

@plan
1. `Starfinder.hpp`: private `MakeBuffers`; members `skyBuffer_` and `result_`, each an `std::optional` of
   `Resources::Buffer`, and `picture_`, an `std::optional` of `Resources::Image`.
2. `Setup`: a third step, `"buffers"`, calling `MakeBuffers()`.
3. `MakeBuffers`: `HostBuffer` of `sky_` as a span, `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, the name `"sky"`, moved into
   `skyBuffer_`; return its failure.
4. A local `uint32_t` holding `0xFFFFFFFF`; `HostBuffer` of a span of that one value,
   `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT` and `VK_BUFFER_USAGE_TRANSFER_DST_BIT`, the name `"result"`, into `result_`;
   return its failure.
5. Return `ImageBuilder`: extent 484 by 484, `VK_FORMAT_R8G8B8A8_UNORM`, usage `VK_IMAGE_USAGE_STORAGE_BIT` and
   `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`, the name `"picture"`, built, moved into `picture_`.

@rules
the sky's buffer: storage usage | the shaders read it at binding 0 as a storage buffer: "the buffer member of each element of pBufferInfo must have been created with the VK_BUFFER_USAGE_STORAGE_BUFFER_BIT usage flag set" (`VUID-VkWriteDescriptorSet-descriptorType-00331`, 1.4.357). Checked only by reading it: no run here leaves it out.
the result: storage and transfer destination usage, host-visible | the shaders use it at binding 1 (the same VUID); the frame clears it with `vkCmdFillBuffer`: "dstBuffer must have been created with the VK_BUFFER_USAGE_TRANSFER_DST_BIT usage flag set" (`VUID-vkCmdFillBuffer-dstBuffer-00029`, 1.4.357); the CPU reads it after the fence (Step 16). Measured: without the transfer usage, stage 4 stops on the layer's "vkCmdFillBuffer(): dstBuffer [...] was created with VK_BUFFER_USAGE_2_STORAGE_BUFFER_BIT but requires VK_BUFFER_USAGE_2_TRANSFER_DST_BIT" (run a19).
the result made holding `0xFFFFFFFF` | a frame that does not clear it then shows: measured, without the clear the ring is drawn round (299, 541), off the sky, and the verdict is red (run a09).
the picture: 484 by 484, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer source usage | the paint shader stores to it ("the imageView member of each element of pImageInfo must have been created with the VK_IMAGE_USAGE_STORAGE_BIT usage flag set", `VUID-VkWriteDescriptorSet-descriptorType-00339`, 1.4.357), and the blit reads it ("srcImage must have been created with the VK_IMAGE_USAGE_TRANSFER_SRC_BIT usage flag set", `VUID-vkCmdBlitImage-srcImage-00219`, 1.4.357). Measured: without the storage usage, stage 4 stops: an image made only for copies "can have no view, and View() is null" (`Resources/Image.hpp`), so the layer reports the set's write ("imageView is VK_NULL_HANDLE, and descriptorType is VK_DESCRIPTOR_TYPE_STORAGE_IMAGE") and the dispatch's use of an invalid view (run a20); the transfer source usage is checked only by reading it.

@checks Still stage 3.

@hint
`HostBuffer` has a typed form: give it an `std::span` of `const uint32_t`, of the vector or of the one local value
(`std::span` of a pointer and a count of 1). `ImageBuilder`'s setters are Lesson 26's, as Lesson 56's card used them.

@pseudo
MakeBuffers:
    skyBuffer_ = HostBuffer(span(sky_), STORAGE_BUFFER, "sky")
                                                      (failure: return it)
    unset = 0xFFFFFFFF
    result_ = HostBuffer(span(&unset, 1), STORAGE_BUFFER | TRANSFER_DST,
                         "result")                    (failure: return it)
    return ImageBuilder: 484 x 484, R8G8B8A8_UNORM,
           STORAGE | TRANSFER_SRC, "picture", Build -> picture_

@mine

@seen Still stage 3.

## Step 12 · The tree {think}

@job
`Source/Shaders/brightest.comp`, new: the reduction. One invocation a pixel, in groups of 16 by 16. Each invocation
works out its pixel's key; the group's 256 keys go into shared memory, and a tree leaves the largest in entry 0; one
invocation of the group then raises the result to it with `atomicMax`. Inputs: the sky at set 0, binding 0; the result
at binding 1, which the frame has set to 0 (Step 15). Result: the largest key of all 234,256 in the result. An
invocation past the sky's edge has no pixel, and still takes part.

@idea
1. **One invocation a pixel.** The pixel is `gl_GlobalInvocationID.xy`, as in Lesson 56; the place in the group,
   `gl_LocalInvocationIndex`, 0 to 255, is the invocation's entry of the shared array.
2. **The key** (Step 10's figure): brightness shifted up 18, or'd with `y * 484 + x`.
3. **Past the edge: present, with nothing.** 484 is not a multiple of 16, so the last group of each row and column has
   invocations with no pixel (the figure). They cannot return early: every invocation of the group must reach every
   `barrier()` ([Lesson 57](lesson:57#step-3), Step 3). So each brings the key 0, which no max is [[moved]] by (Step 6).
4. **The tree.** 256 keys, strides 128, 64 down to 1: 8 steps, each keeping the larger of a key and the one a stride
   further on (Steps 2 and 3 of this lesson did the same with sums over 64). A `barrier()` after the keys are written,
   and one at the end of every step, outside the `if`.
5. **One atomic a group.** Entry 0 holds the group's largest key; invocation 0 gives it to `atomicMax` on the result.
   The 961 groups meet there with no data race (Step 6).

@figure edge

@plan
1. The first line names GLSL version 450; local size 16 by 16.
2. Set 0, binding 0: a `readonly` std430 buffer `Sky` of a `uint` array `brightness`, named `sky`; binding 1: a std430
   buffer `Result` of one `uint`, `key`, named `result`. Two constants, `kWidth` and `kHeight`, 484. A `shared` array
   `best` of 256 `uint`.
3. `main`: `p`, the global invocation's x and y; `lane`, the local invocation index.
4. `key` starts at 0; if `p` is inside the sky, the index is its y times `kWidth` plus its x, and the key is its brightness
   shifted left 18, or'd with the index.
5. Write `key` into `best` at `lane`; `barrier()`.
6. A loop: `stride` from 128 while above 0, halved each pass. Inside: if `lane` is below `stride`, `best` at `lane`
   becomes `max()` of itself and the entry `stride` further on; then, outside that `if`, `barrier()`.
7. After the loop, if `lane` is 0: `atomicMax()` of `result.key` and the first entry of `best`.

@rules
`#version 450`, local size 16 by 16 | the C++ counts groups of 16 (Step 14), and the tree is for 256 entries. Checked only by reading it: no run here changes the local size.
bindings 0 and 1 as the README gives them, std430 | the set of Step 14 puts the sky at 0 and the result at 1. Checked only by reading it: no run here [[moves]] a binding.
the key: brightness shifted left 18, or'd with `y * 484 + x` | the paint shader draws the ring round `key & 0x3FFFF`, and the check compares the key with the CPU's. Measured: the brightness alone, the ring goes round (411, 33) (run a07); the index above and the brightness below, round (372, 507) (run a08).
an invocation past the edge brings 0 and reaches every [[barrier]] | measured: bringing `0xFFFFFFFF`, every group with such invocations wins, and the ring goes round (299, 541), off the sky (run a05); returning before the [[barriers]], the ring goes round the decoy (run a04): undefined behaviour, which this GPU happens to show.
a `barrier()` after the keys are written, and at the end of every step, outside the `if` | each step reads entries other invocations wrote. Stage 3's "The tree's steps wait for each other" looks for `OpControlBarrier`: with no [[barrier]] at all, stage 3 stops (run a12). Measured: without the one in the loop, the ring goes round the decoy (run a02). Inside the `if` it is undefined behaviour that this GPU runs right (run a03, as Step 3 found): checked only by reading it.
strides from 128, halving to 1 | 256 entries need 8 steps. Measured: starting at 64, half of each group's keys are never compared, and the ring goes round the decoy (run a16).
`atomicMax` by invocation 0 | measured: a plain store into the result keeps whichever group's store landed last, in run a06 a brightness of 5282 at (472, 482). 961 writes of one place with nothing ordering them are a data race (Step 6): another run may keep another group's.

@checks The shader passes stage 3, and the app runs. Nothing dispatches it yet (Step 15), and nothing paints the sky (Steps 13 and 14): the target is grey, and every check of the picture reads grey.

@hint
`shared uint best[256];` is Lesson 57's shared memory; `gl_LocalInvocationIndex` numbers the group's 256 invocations
from 0. `max()` and `atomicMax()` take two `uint`s. The trap is the edge: a `return` for the invocations with no pixel
skips the [[barriers]] they must reach.

@pseudo
#version 450
local size 16 x 16
binding 0: readonly buffer Sky { uint brightness[] } sky
binding 1: buffer Result { uint key } result
kWidth = kHeight = 484; shared uint best[256]

main:
    p = global invocation id xy; lane = local invocation index
    key = 0
    if p is inside the sky:
        index = p.y * kWidth + p.x
        key = (sky.brightness[index] << 18) | index
    best[lane] = key; barrier()
    for stride = 128, while stride > 0, stride halves:
        if lane < stride: best[lane] = max(best[lane], best[lane + stride])
        barrier()                      (every invocation, outside the if)
    if lane == 0: atomicMax(result.key, best[0])

@mine

@seen Four stages pass: the shader has its [[barriers]], and the app runs without a validation error. The picture is the
grey frame alone, and none of the four checks of the picture passes.

## Step 13 · The paint shader {think}

@job
`Source/Shaders/sky.comp`, new: one invocation a pixel of the sky, in groups of 16 by 16. It colours the pixel by its
brightness and draws the gold ring round the pixel the result's key names, into the picture. Inputs: the sky at set 0,
binding 0, the result at binding 1 (read only here); output: the picture at binding 2. An invocation past the sky's
edge stores nothing. Nothing runs it yet: Step 14 makes its pipeline and records it.

@idea
1. **One invocation a pixel, and nothing to wait for.** The pixel is `gl_GlobalInvocationID.xy` again. This shader has
   no `barrier()`, so an invocation past the edge may return at once, as Lesson 56's did; only the reduction's had to
   keep every invocation (Step 12).
2. **Brightness to colour.** `t` is the square root of the brightness over 16383, which lifts the faint stars; it runs
   from night through a blue glow and white to a warm white for the brightest, a mix between two colours on each
   stretch.
3. **The ring.** The key's low 18 bits are the pixel's index (Step 10's figure): the star is (index modulo 484, index
   over 484). Every pixel from 10 to 13 away from it is gold. While the result still holds `0xFFFFFFFF`, those bits name
   (299, 541), below the sky, and no ring is drawn.
4. **Stored as it is.** The picture is `rgba8`, `R8G8B8A8_UNORM` (Step 11): it stores the numbers the shader gives, with
   no curve, and so do the target and the blit.

@plan
1. Version 450, local size 16 by 16; bindings 0 and 1 as in `brightest.comp` (the result `readonly` here); binding 2:
   the picture, `rgba8`, a `writeonly` `image2D`. Constants: `kWidth` and `kHeight`, 484; the colours `0B1026`,
   `4A6FA5`, white, `FFE6B3` and `FFC300`, each as a `vec3` of its bytes over 255.
2. `main`: `p` the global invocation's x and y; if outside the sky, return. `t` is `sqrt()` of the pixel's brightness
   over 16383.0. Below 0.5, the colour mixes night to glow by `t` over 0.5; below 0.85, glow to white by
   how far `t` is past 0.5, over 0.35; above, white to warm by how far it is past 0.85, over 0.15.
3. The index is `result.key` and `0x3FFFF`; the star is (index modulo 484, index over 484) as a `vec2`; if the
   `distance()` from the pixel is from 10 to 13, the colour is gold. `imageStore()` the colour with alpha 1.

@rules
the colours, and `t` as the square root of the brightness over 16383 | "No ring round the next brightest" reads the Milky Way's 624 there as 36, 53, 88, and "The last column of groups is covered" reads the brightest star, 16383, as warm white, 255, 230, 179 (`renders/numbers.out` has both brightnesses).
the ring: every pixel from 10 to 13 away from the pixel the key's low 18 bits name | "The ring is round the brightest star" reads (484, 155), 12 to the left of the star's (496, 155) on the target.
bindings 0, 1 and 2, the picture `rgba8` | the set of Step 14; checked only by reading it here, since a binding that does not match the set is the layer's to report and no run here [[moves]] one.

@checks Nothing new: the shader is written, and Step 14 runs it.

@hint
`mix()`, `sqrt()` and `distance()` are GLSL's; an `if` and two `else if` choose the stretch of the colour ramp. The
index and its modulo are `uint`; make them `float` for `distance()`.

@pseudo
bindings 0, 1 (readonly) and 2: rgba8 writeonly image2D picture
main:
    p = global xy; outside the sky: return
    t = sqrt(float(sky.brightness[p.y * kWidth + p.x]) / 16383.0)
    colour = t < 0.5 ? mix(night, glow, t / 0.5)
           : t < 0.85 ? mix(glow, white, (t - 0.5) / 0.35)
           : mix(white, warm, (t - 0.85) / 0.15)
    index = result.key & 0x3FFFF
    d = distance(vec2(p), vec2(index % kWidth, index / kWidth))
    if 10.0 <= d <= 13.0: colour = gold
    imageStore(picture, p, vec4(colour, 1.0))

@mine

@seen As at Step 12: the shader exists, and nothing runs it yet.

## Step 14 · The set, the paint, and the picture on the target {think}

@job
`Starfinder`: the set the shaders read, the groups and the paint pipeline (two more steps of `Setup`, `"set"` and
`"pipelines"`), and, in each frame, the paint: the picture written, then blitted onto the middle of the grey target.
The result still holds `0xFFFFFFFF`: nothing reduces yet (Step 15).

@idea
1. **One set for both shaders.** Binding 0 the sky, binding 1 the result, binding 2 the picture: one set layout, one
   set, and both pipelines made with it. The reduction's shader uses only the first two; a pipeline's [[layout]] may hold
   bindings its shader does not use.
2. **The groups, rounded up and checked.** `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) of 484 by 484 for
   16 by 16 rounds up: 31 by 31. `ValidateDispatch` (Step 11 there) checks them against `QueryComputeLimits` (Step 10)
   before anything is recorded, and a failure is `NotSupported` with the first message.
3. **The picture's layouts.** The picture goes from `UNDEFINED` to `GENERAL` (the layout a storage image is written in,
   [Lesson 56](lesson:56#step-3), Step 3), is painted, then goes to `TRANSFER_SRC_OPTIMAL`, a blit's source.
4. **The blit.** The target is cleared as before; a barrier ([Lesson 26](lesson:26#step-25), Step 25) keeps the blit's
   writes after the clear's, and the blit puts the picture at (14, 14), at its own size.

@plan
1. `Starfinder.hpp`: private `MakeSet` and `MakePipelines`; members `setLayout_`, `sets_`, `set_`, `paint_` (an
   `std::optional` of `Pipelines::Pipeline`) and `groups_`, a `Pipelines::DispatchSize`. `Starfinder.cpp`: `kGroup`, 16.
   `Setup`: steps `"set"` and `"pipelines"`.
2. `MakeSet`: a set layout of binding 0 and 1, `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`, and 2,
   `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, all compute stage; an allocator of one set, two storage buffers and one storage
   image; one set; `WriteBuffer` of the sky (its whole `Size()`) and of the result (4 bytes), `WriteImage` of the
   picture's `View()` in `VK_IMAGE_LAYOUT_GENERAL`; `Update`.
3. `MakePipelines`: the limits from `QueryComputeLimits()` of the device's `PhysicalHandle()`; `groups_` is
   `DispatchFor()` of 484 by 484 by 1 for 16 by 16 by 1; `ValidateDispatch()` of them; any message, `Failed` with
   `ErrorCode::NotSupported`. Log the groups. Return a `ComputePipelineBuilder` of `ShaderPath()` of
   `Shaders/sky.comp`, the set layout, built, into `paint_`.
4. `ExecuteIteration`, before the target's lines: the picture from `UNDEFINED` to `GENERAL`; bind `paint_`, bind the
   set at the compute bind point; `vkCmdDispatch()` of `groups_`; the picture from `GENERAL` to
   `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`.
5. After the clear: `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_CLEAR_BIT` and `VK_ACCESS_2_TRANSFER_WRITE_BIT` to
   `VK_PIPELINE_STAGE_2_BLIT_BIT` and the same access; `vkCmdBlitImage()` of the whole picture onto the target at
   ((width - 484) / 2, (height - 484) / 2), its own size, `VK_FILTER_NEAREST`.

@rules
the groups from `DispatchFor`, checked with `ValidateDispatch` | Lesson 55: a count rounded down leaves the sky's last 4 columns and rows unpainted (Step 15 measures it, run a01). `ValidateDispatch`'s refusal never runs here (31 by 31 is far inside every limit): checked only by reading it.
the picture in `GENERAL` for the dispatch | the layout a storage image is written in. Measured: never [[moved]] there, stage 4 stops on the layer's errors (run a22).
the picture to `TRANSFER_SRC_OPTIMAL` for the blit; the target in `TRANSFER_DST_OPTIMAL` for the clear and the blit | the layouts a blit's source and destination are allowed in (Lesson 56's card, the same [[moves]]). The target's move is Step 9's, measured there (run a17).
the barrier between the clear and the blit | both write the target, and nothing else orders them. Measured: without it, stage 4 stops on the layer's "vkCmdBlitImage(): WRITE_AFTER_WRITE hazard detected. vkCmdBlitImage writes to VkImage [...][Starfinder target], which was previously written by vkCmdClearColorImage" (run a21).
the picture at ((width - 484) / 2, (height - 484) / 2) | (14, 14) at the default size: every check's place is measured from there.

@checks

@hint
`DescriptorSetLayoutBuilder`, `DescriptorAllocatorBuilder` and `DescriptorWriter` as Lesson 56's `MakeSet` used them;
`ComputePipelineBuilder` is in `Pipelines/GraphicsPipelineBuilder.hpp`. The blit is Lesson 56's, with 484 for the card's
size.

@pseudo
MakePipelines: limits = QueryComputeLimits(physical device)
    groups_ = DispatchFor({484, 484, 1}, {16, 16, 1})      (31 x 31)
    any ValidateDispatch message: Failed(NotSupported, message)
    paint_ = ComputePipelineBuilder: sky.comp, the set layout, Build
Frame: picture UNDEFINED -> GENERAL; bind paint_, the set; dispatch
    picture -> TRANSFER_SRC; target cleared as before
    barrier CLEAR, TRANSFER_WRITE -> BLIT, TRANSFER_WRITE
    blit the picture to (14, 14), NEAREST; target -> FinalLayout()

@mine

@seen The sky is on the target, its stars and its Milky Way. There is no ring: the result still holds `0xFFFFFFFF`,
whose low 18 bits name (299, 541), below the sky. The frame is grey.

## Step 15 · The reduction in the frame {think}

@job
`Starfinder`: the reduction's pipeline, after a check that its shared memory fits, and, in each frame before the
paint, the reduction itself: the result cleared to 0, a barrier, the dispatch, and the barriers that make its result
ready for the paint shader and for the CPU. The ring then goes round the brightest star.

@idea
1. **Shared memory, asked first.** The tree's array is 256 `uint`s, 1024 bytes; `SharedMemoryFits`
   ([Lesson 55](lesson:55#step-11), Step 11) compares that with `maxComputeSharedMemorySize`, and a GPU without room is
   refused with `NotSupported` before a pipeline is made.
2. **The same groups.** The reduction runs over the same 31 by 31 groups as the paint. The brightest star is at column
   482, in the 31st column of groups (Step 12's figure): only the rounded-up count reaches it.
3. **The result cleared, every frame.** `vkCmdFillBuffer` writes 0, the key no pixel is below, into the result.
   Vulkan treats it "as a 'transfer' operation for the purposes of synchronization barriers" (1.4.357), in the clear stage, so a
   barrier from `CLEAR` and `TRANSFER_WRITE` to the compute shader's reads and writes comes before the dispatch.
4. **After the dispatch, two readers.** The paint shader reads the result: a barrier from the compute shader's writes
   to its reads. The CPU reads it after the fence (Step 16): `RecordHostReadBarrier` ([Lesson 26](lesson:26#step-15),
   Step 15), the first link of Lesson 16's chain of barrier, fence and invalidate ([Lesson 16](lesson:16#step-4), Step 4).

@figure frame_a

@plan
1. `Starfinder.hpp`: a member `brightest_`, an `std::optional` of `Pipelines::Pipeline`.
2. `MakePipelines`, after the log line: if `SharedMemoryFits()` of 16 times 16 times 4 bytes and the limits is false,
   `Failed` with `ErrorCode::NotSupported`. Build a `ComputePipelineBuilder` of `Shaders/brightest.comp` and the set
   layout into `brightest_`, returning its failure; then the paint pipeline as before.
3. `ExecuteIteration`, right after the command buffer is begun: `vkCmdFillBuffer()` of the result's `Handle()`, offset
   0, 4 bytes, the value 0.
4. `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_CLEAR_BIT` and `VK_ACCESS_2_TRANSFER_WRITE_BIT` to
   `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` with `VK_ACCESS_2_SHADER_STORAGE_READ_BIT` and
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`.
5. Bind `brightest_`, bind the set at the compute bind point, `vkCmdDispatch()` of `groups_`.
6. `RecordMemoryBarrier()` from the compute shader stage and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to the compute
   shader stage and `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`; then `RecordHostReadBarrier()` of the compute shader stage
   and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`. The paint follows, as in Step 14.

@rules
`SharedMemoryFits` before the reduction's pipeline is made | Lesson 55: "The validation layer reports a pipeline that asks for more when it is made; the driver need not" (`Pipelines/Compute.hpp`). 1024 bytes fit every GPU (the minimum is 16384): checked only by reading it.
the reduction over `DispatchFor`'s 31 by 31 groups | measured: rounded down to 30 by 30, the ring goes round the decoy, the brightest star's pixel stays black (no group paints it), and all four checks of the picture fail (run a01).
the result cleared to 0 every frame, before the dispatch | the atomics only raise it. Measured: without the clear, the result keeps `0xFFFFFFFF`, the ring goes round (299, 541) off the sky, and the verdict is red (run a09).
a barrier from the clear to the shader's reads and writes | measured: without it, stage 4 stops on the layer's "READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer [...][result], which was previously written by vkCmdFillBuffer" (run a10).
a barrier from the reduction's writes to the paint shader's reads | measured: without it, all five stages pass (run a11): the layer reported nothing, and why it did not was not measured here. The paint shader reads what the reduction's atomics wrote, so the barrier is needed all the same. Checked only by reading it.
`RecordHostReadBarrier` after the reduction | Lesson 16, Step 4: the writes are visible to the host only through a barrier to the host stage, then the fence, and "On coherent memory the flush and the invalidate are not needed, but the barrier is". Measured: without it, all five stages pass (run a15): the layer reported nothing, and on this GPU the key was right after the fence all the same. Needed on every GPU, coherent or not: checked only by reading it.

@checks

@hint
`vkCmdFillBuffer(cb, buffer, offset, size, data)` writes `data` as 4-byte words; `RecordMemoryBarrier` is in
`Sync/Sync.hpp` and `RecordHostReadBarrier` in `Resources/Image.hpp`. Bind the pipeline first, then the set, with that
pipeline's `Layout()`.

@pseudo
MakePipelines, after the log line:
    if !SharedMemoryFits(16 * 16 * 4, limits): Failed(NotSupported, ...)
    brightest_ = ComputePipelineBuilder: brightest.comp, the set layout,
                 Build                                (failure: return it)
    then paint_ as before

ExecuteIteration, after begin:
    vkCmdFillBuffer(cb, result_.Handle(), 0, 4, 0)
    RecordMemoryBarrier(CLEAR, TRANSFER_WRITE,
                        COMPUTE_SHADER, SHADER_STORAGE_READ | WRITE)
    bind brightest_, the set; vkCmdDispatch(groups_)
    RecordMemoryBarrier(COMPUTE_SHADER, SHADER_STORAGE_WRITE,
                        COMPUTE_SHADER, SHADER_STORAGE_READ)
    RecordHostReadBarrier(COMPUTE_SHADER, SHADER_STORAGE_WRITE)
    then the paint, as in Step 14

@mine

@seen The gold ring is round the brightest star, at the sky's right edge; the ring is cut by the edge, since its star
is 2 pixels from it. Three of the four checks pass; the frame is still grey: nothing has been checked.

## Step 16 · The check {think}

@job
At the start of every frame from frame 1, before anything is recorded, the app reads the key the frame before left in
the result, compares it with `expected_`, logs what the GPU found and whether it is the CPU's, and keeps the verdict: a
match or a mismatch. From then on the frame's clear colour is the verdict's: `2E9E5B` for a match, `D62828` for a
mismatch, the grey before. A failure to invalidate comes back as an error, and the frame with it.

@idea
1. **When the result is there.** Frame 0 reduces. Before frame 1 starts, the framework has waited for frame 0's fence,
   so the GPU is done with it: the check runs then, on the CPU, before frame 1 records anything; frame 1 then clears the
   result and reduces again, and its capture shows the verdict.
2. **Reading it.** The result is host-visible and mapped: `Invalidate` ([Lesson 16](lesson:16#step-13), Step 13), the
   last link of the chain (it returns at once on this GPU's coherent memory), then a copy of 4 bytes from
   `MappedData()`.
3. **Exact, because it is a whole number.** A key is the GPU's or it is wrong ([Lesson 53](lesson:53#step-1), Step 1):
   `==`, no tolerance. It compares the brightness and the place at once.
4. **The result made visible.** A check reads pixels, so the verdict becomes the frame's colour; the log line says the
   numbers behind it.

@figure check

@plan
1. `Starfinder.hpp`: private `Check`; a scoped enum `Verdict` of `NotChecked`, `Match` and `Mismatch`, and a member
   `verdict_`, `NotChecked`. `Starfinder.cpp`: `kMatch`, `0x2E9E5B`, and `kMismatch`, `0xD62828`.
2. `Check`: `Invalidate()` the result, returning a failure. Copy 4 bytes from its `MappedData()` into a `uint32_t` with
   `std::memcpy`.
3. `verdict_` is `Match` when it equals `expected_`, else `Mismatch`. Log the GPU's brightness and place (as `MakeSky`
   logs the CPU's) and whether they are the CPU's; return `Ok()`.
4. `ExecuteIteration`, first: if the frame's `Index()` is 1 or more, call `Check`, and return its failure.
5. The clear's colour: `kMatch` for `Match`, `kMismatch` for `Mismatch`, else `kNotChecked`.

@rules
the check at the start of a frame from frame 1, before recording | it reads what the frame before wrote, after the framework waited for its fence. Measured: checked in frame 0 instead, before any reduction has run, it reads the `0xFFFFFFFF` the result was made with, and the verdict is red (run a14).
`Invalidate` before reading the mapping | Lesson 16, Step 4: on memory that is not coherent, the CPU's cache may hold old bytes. Checked only by reading it: this GPU's one memory type is coherent.
the key compared with `==` | a whole number: exact (Lesson 53, Step 1). Measured: the mistakes on the GPU's side turn the frame red (runs a01, a02, a04 to a09, a16), and so does the CPU's index swapped (run a13).
green `2E9E5B` for a match, red `D62828` for a mismatch, grey `4C566A` before | "The GPU's brightest is the CPU's" reads 46, 158, 91 at (5, 5), and `RunApps` runs the app with `--frames 2` (the spec's `args` line), so the capture is frame 1's.

@checks

@hint
`Buffer::Invalidate` and `MappedData` are in `Resources/Buffer.hpp`. Two `?:` choose the colour.

@pseudo
Check:
    result_.Invalidate()                              (failure: return it)
    gpu = 4 bytes from result_.MappedData() (memcpy)
    verdict_ = gpu == expected_ ? Match : Mismatch
    log "the GPU's brightest: brightness <b> at (<x>, <y>),
         the same as the CPU's" (or "not the CPU's")
ExecuteIteration, first: if frame.Index() >= 1: Check()
    clear colour = Match: kMatch, Mismatch: kMismatch, else kNotChecked

@mine

@seen

## Step 17 · App B: the app, and the background {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Ribbons.hpp` and `Ribbons.cpp`. The class
`Apps::Ribbons` makes the device in `Setup` and, each frame, [[moves]] the target to the layout a colour attachment is
drawn in, begins a rendering into it that clears it to the background, `12141C`, ends the rendering, and leaves the
target in the layout the framework expects. Its result, a captured frame: the background alone. Failures come back as
in Step 9.

@idea
1. **The same frame of an app.** The class, `main`, `RunSteps` and the device as in Step 9: `ComputeOperations()` here
   too, since the ribbons' edges come from a compute shader (Step 20); a queue that can draw is the feature set's
   default.
2. **Drawing without a render pass object.** `vkCmdBeginRendering` and `vkCmdEndRendering` (met in [Lesson 45](lesson:45) and
   [Lesson 57](lesson:57)) are core Vulkan 1.3, and your framework's device has dynamic rendering on (`Devices/Device.hpp`). The rendering names its colour attachment:
   the target's `View()`, the layout it is in, what happens to it first (`loadOp` clear, to the background) and last
   (`storeOp` store: the framework reads it after the frame).
3. **The target's layouts.** `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL` before the rendering (`TransitionImage`, Lesson
   26, Step 14), and to `FinalLayout()` after it.

@plan
1. `main.cpp`, `Ribbons.hpp`: as Step 9's, for the class `Ribbons`; `Ribbons.cpp`: a constant `kBackground`,
   `0x12141C`; the constructor passes `"Ribbons"` and a one-line brief to `App`.
2. `Setup`: `RunSteps` of one step, `"device"`: a `DeviceFeatureSet` with `ComputeOperations()`, moved into
   `CreateDevice`.
3. `ExecuteIteration`: begin the frame's command buffer; the target from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL` with `TransitionImage`.
4. A `VkRenderingAttachmentInfo`: the target's `View()`, `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`,
   `VK_ATTACHMENT_LOAD_OP_CLEAR`, `VK_ATTACHMENT_STORE_OP_STORE`, the clear value `Colour::FromHex()` of `kBackground`
   as `AsClearValue()`.
5. A `VkRenderingInfo`: the render area, the target's `Area()`; one layer; the one colour attachment.
   `vkCmdBeginRendering()`, then `vkCmdEndRendering()`.
6. The target from `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL` to its `FinalLayout()`; end; return `Submit`.

@rules
the class `Apps::Ribbons` in `Source/Ribbons.hpp` and `Source/Ribbons.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program, and the README asks for these names.
the target in `COLOR_ATTACHMENT_OPTIMAL` during the rendering | the attachment info names the layout the image is in, and the framework starts every frame in `UNDEFINED`. Measured: never moved there, stage 4 stops: the submission expects the target "to be in layout VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED" (run b18).
the load op clear, to `12141C`; the store op store | "Nothing above the column's total" reads 18, 20, 28 above the chart; without the store, what the rendering wrote need not reach the image. Measured: with the store op `DONT_CARE`, all five checks pass (run b21): this GPU kept what was drawn all the same. Checked only by reading it.
the target left in `FinalLayout()` | the framework reads it there (`TargetImage::FinalLayout`). Measured: left in `COLOR_ATTACHMENT_OPTIMAL`, stage 4 stops: the framework's submission expects it "to be in layout VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL" (run b19).

@checks Stage 3 waits for `Source/Shaders/ribbons.comp`, which Step 20 writes.

@hint
Both structures start with their `sType` (`VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO` and
`VK_STRUCTURE_TYPE_RENDERING_INFO`); every field not set is zero, which is right for the rest. `frame.Target()` gives
the `TargetImage`, with `Image()`, `View()` and `Area()`.

@pseudo
ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target()
    TransitionImage(cb, target.Image(), colour,
                    UNDEFINED -> COLOR_ATTACHMENT_OPTIMAL)
    colour = { view target.View(), COLOR_ATTACHMENT_OPTIMAL,
               load CLEAR, store STORE, FromHex(kBackground) }
    rendering = { area target.Area(), 1 layer, the one attachment }
    vkCmdBeginRendering(cb, rendering); vkCmdEndRendering(cb)
    TransitionImage(cb, target.Image(), colour,
                    COLOR_ATTACHMENT_OPTIMAL -> target.FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen Stopped at stage 3: the spec names `Shaders/ribbons.comp`, which Step 20 writes.

## Step 18 · What the subgroups can do, and the heights {think}

@job
`Ribbons.hpp` and `Ribbons.cpp`: two more steps of `Setup` and the option `--seed`. `"subgroups"` asks the GPU what
its subgroups can do, and refuses, `NotSupported`, a GPU whose compute shaders have no subgroup arithmetic or whose
subgroups can be wider than a group of 64. `"heights"` makes the bar heights, 64 bands at each of 121 columns, from a
generator seeded with `--seed`, exactly as the README says, logs the tallest column, and puts them in a buffer the scan
reads.

@idea
1. **Asked, not assumed.** Vulkan promises only the basic subgroup operations, and only in compute shaders
   ([Lesson 19](lesson:19#step-2), Step 2): arithmetic, `subgroupInclusiveAdd` and `subgroupAdd`, is a bit of
   `VkPhysicalDeviceSubgroupProperties::supportedOperations`, and the compute stage a bit of its `supportedStages`.
2. **Full subgroups need a size.** The bands are numbered by subgroup (Step 6), which is promised only when the group of
   64 holds whole subgroups. `VkPhysicalDeviceVulkan13Properties::maxSubgroupSize` is the widest a subgroup can be on
   this GPU; at most 64, every size it can have divides 64.
3. **Both in one call.** `vkGetPhysicalDeviceProperties2` fills a chain of structures: the subgroup properties and the
   1.3 properties hang from its `pNext`, each from the one before.
4. **Heights the same everywhere.** `CpuRandom` again (Step 10): band by band, a start from 1 to 11, then a step of
   -1, 0 or +1 a column, kept from 1 to 11: wavy ribbons whose columns add up to between 312 and 404 pixels here (`renders/numbers.sh` works the page's
   numbers out from the same data, and printed `renders/numbers.out`).

@plan
1. `Ribbons.hpp`: private `CheckSubgroups` and `MakeHeights`; the option `seed_`, 58; a vector `heights_` of
   `uint32_t`; `heightBuffer_`, an `std::optional` of `Resources::Buffer`. `Ribbons.cpp`: `kBands`, 64, and `kColumns`,
   121; the constructor's `AddOption` of `"seed"`.
2. `Setup`: steps `"subgroups"` and `"heights"`.
3. `CheckSubgroups`: a `VkPhysicalDeviceVulkan13Properties`, a `VkPhysicalDeviceSubgroupProperties` whose `pNext` is
   it, a `VkPhysicalDeviceProperties2` whose `pNext` is that, each with its `sType`; `vkGetPhysicalDeviceProperties2()`
   of the device's `PhysicalHandle()`.
4. If `supportedOperations` lacks `VK_SUBGROUP_FEATURE_ARITHMETIC_BIT`, or `supportedStages` lacks
   `VK_SHADER_STAGE_COMPUTE_BIT`: `Failed`, `ErrorCode::NotSupported`. If `maxSubgroupSize` is over 64: the same, with
   the size in the sentence. Log the subgroup size and how many make a column; return `Ok()`.
5. `MakeHeights`: a `CpuRandom` of `seed_`; `heights_` is 121 times 64 zeros. For each band: `h` is 1 plus `Below()`
   of 11; for each column, after the first, `h` becomes `std::clamp()` of `h` plus `Below()` of 3, between 2 and 12,
   less 1; store `h` at the column times 64 plus the band.
6. Sum each column, log the tallest; return `HostBuffer` of `heights_`, `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, the name
   `"heights"`, moved into `heightBuffer_`.

@rules
arithmetic in compute shaders asked for, else `NotSupported` | the scan uses `subgroupInclusiveAdd` and `subgroupAdd` in a compute shader; Vulkan promises neither (Lesson 19, Step 2). Checked only by reading it: the course's GPU has both, so the refusal never runs here.
`maxSubgroupSize` at most 64, else `NotSupported` | the bands' numbering is promised only with full subgroups (Step 6); Vulkan allows up to 128. Checked only by reading it: this GPU's subgroups are 8 wide, the smallest and the largest it allows (the app's log: "subgroups of 8: 8 a column", `renders/appvariants.out`; the 8 is the `subgroupSize` the GPU reports; a SPIR-V 1.6 shader may run with any size from the smallest to the largest, which here are both 8, as Lesson 19's Going deeper measured).
the heights as the README gives them, band after band, column after column inside each band | every check of the picture reads a band at a place these heights put it: band 40 of column 52 sits on 219 units of the bands under it, and column 3's total is 393 (`renders/numbers.out`).

@checks Still stage 3.

@hint
`std::clamp` keeps it in range; adding `Below(3)` and then taking 1 off keeps the arithmetic unsigned. The three
structures' `sType`s are `VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_PROPERTIES`,
`VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES` and `VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2`.

@pseudo
CheckSubgroups:
    v13 = Vulkan13Properties; subgroups = SubgroupProperties, pNext v13
    properties = Properties2, pNext subgroups
    vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), properties)
    no ARITHMETIC in supportedOperations, or no COMPUTE in supportedStages:
        Failed(NotSupported, "... no subgroup arithmetic ...")
    v13.maxSubgroupSize > 64: Failed(NotSupported, "... <n> wide ...")
    log "subgroups of <size>: <64 / size> a column"; return Ok()

MakeHeights:
    random = CpuRandom(seed_); heights_ = 121 * 64 zeros
    each band k: h = 1 + Below(11)
        each column c: if c > 0: h = clamp(h + Below(3), 2, 12) - 1
                       heights_[c * 64 + k] = h
    log the largest column total
    return HostBuffer(span(heights_), STORAGE_BUFFER, "heights")
           -> heightBuffer_

@mine

@seen Still stage 3.

## Step 19 · The vertices and the indices {think}

@job
`Ribbons.hpp` and `Ribbons.cpp`: a step `"geometry"` that makes the two buffers the draw reads. The vertices: 65 a
column, 121 columns, each a pair of floats the scan writes every frame; made holding zeros. The indices: two triangles
for each band between each two neighbouring columns, six 16-bit indices a [[quad]], each triangle starting on its band's
lower edge.

@idea
1. **Shared edges, written once.** Band k's upper edge is band k + 1's lower edge, and column c's vertices are both
   the end of the quads to their left and the start of those to their right. So each edge vertex is written once, by
   the scan, and the index buffer says which vertices make each triangle ([Lesson 22](lesson:22)): 7,865 vertices,
   where a triangle list without indices would need 46,080.
2. **A list, not a strip.** A strip starts each triangle at the next vertex, so its first vertices alternate between
   the two edges ([Lesson 22](lesson:22#step-2), Steps 2 and 4: "for a strip, vertex i of triangle i"). In a list each triangle's first index is chosen freely.
3. **The first vertex picks the colour.** A `flat` output takes the provoking vertex's value, the first of the triangle
   ([Lesson 22](lesson:22#step-4), Step 4). With `b0, b1, t0` and `b1, t1, t0` both triangles of band k's [[quad]] start on
   its lower edge (the figure): the whole [[quad]] is band k's colour.
4. **16 bits are enough.** The largest index is 7,864; `VK_INDEX_TYPE_UINT16` holds up to 65,535, and halves the
   buffer.
5. **Zeros to start.** A vertex the scan forgets is drawn at (0, 0) in clip space, the middle of the target, where it
   shows (the same idea as App A's result made holding `0xFFFFFFFF`).

@figure quad

@plan
1. `Ribbons.hpp`: private `MakeGeometry`; a vector `indices_` of `uint16_t`; `vertices_` and `indexBuffer_`, each an
   `std::optional` of `Resources::Buffer`. `Ribbons.cpp`: `kEdges`, 65. `Setup`: a step `"geometry"`.
2. `MakeGeometry`: a vector of 121 times 65 times 2 floats, all 0; `HostBuffer` of it,
   `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT` and `VK_BUFFER_USAGE_VERTEX_BUFFER_BIT`, the name `"vertices"`, into
   `vertices_`; return its failure.
3. For each column from 0 to 119 and each band from 0 to 63: `b0` is the column times 65 plus the band; `t0` is `b0`
   plus 1; `b1` is `b0` plus 65; `t1` is `b1` plus 1. Append `b0`, `b1`, `t0`, `b1`, `t1`, `t0` to `indices_`.
4. Return `HostBuffer` of `indices_`, `VK_BUFFER_USAGE_INDEX_BUFFER_BIT`, the name `"indices"`, into `indexBuffer_`.

@rules
vertex `c * 65 + e` for edge e of column c, two floats | the scan writes there (Step 20) and the vertex shader reads the edge from `gl_VertexIndex % 65` (Step 22).
the vertex buffer: storage and vertex usage | the scan writes it as a storage buffer (`VUID-VkWriteDescriptorSet-descriptorType-00331`), and the draw binds it: "All elements of pBuffers must have been created with the VK_BUFFER_USAGE_VERTEX_BUFFER_BIT flag" (`VUID-vkCmdBindVertexBuffers-pBuffers-00627`, the same in 1.4.357 and 1.3.275). Measured: without the vertex usage, the framework's `BindAsVertexBuffer` stops the run on its assertion, "a buffer made without VK_BUFFER_USAGE_VERTEX_BUFFER_BIT bound as a vertex buffer", exit code 134 (run b16).
the vertices made holding zeros | measured: with the top edge never written, the top ribbon's triangles reach to the middle of the target, and "The top ribbon is band 63" fails (run b04).
each triangle's first index on the band's lower edge: `b0, b1, t0` and `b1, t1, t0` | measured: with the first triangle `t0, b0, b1`, it takes band k + 1's colour; half of each [[quad]] of the bottom band and of band 40 is in the colour of the band above, and three checks fail (run b09).
16-bit indices, index usage | 7,864 fits; the draw binds the buffer as `VK_INDEX_TYPE_UINT16` (Step 23), and "buffer must have been created with the VK_BUFFER_USAGE_INDEX_BUFFER_BIT usage flag set" (`VUID-vkCmdBindIndexBuffer-buffer-08784`, 1.4.357). Measured: made with storage usage instead, `BindAsIndexBuffer` stops the run on its assertion, "a buffer made without VK_BUFFER_USAGE_INDEX_BUFFER_BIT bound as an index buffer", exit code 134 (run b17).

@checks Still stage 3.

@hint
`indices_.insert(indices_.end(), {...})` appends six at once; cast each index to `uint16_t`. `HostBuffer`'s typed form
takes an `std::span` of `const float` or `const uint16_t`.

@pseudo
MakeGeometry:
    zeros = 121 * 65 * 2 floats, all 0
    vertices_ = HostBuffer(span(zeros), STORAGE_BUFFER | VERTEX_BUFFER,
                           "vertices")                (failure: return it)
    each column c in 0..119, each band k in 0..63:
        b0 = c * 65 + k; t0 = b0 + 1; b1 = b0 + 65; t1 = b1 + 1
        indices_ += b0, b1, t0,  b1, t1, t0
    return HostBuffer(span(indices_), INDEX_BUFFER, "indices")
           -> indexBuffer_

@mine

@seen Still stage 3.

## Step 20 · The scan {think}

@job
`Source/Shaders/ribbons.comp`, new: one group a column, one invocation a band. Each invocation finds its band's place
from its subgroup, reads its height, and works out the sum of the heights of every band under it: inside its subgroup
with `subgroupInclusiveAdd`, across the subgroups through shared memory. It writes its band's lower edge into the
vertex buffer; the invocation of band 63 also writes the column's top. Inputs: the heights at binding 0; result: every
vertex at binding 1.

@idea
1. **The band from the subgroup.** `gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID`: the numbering Vulkan
   promises with full subgroups (Step 6), 0 to 63 in the order the subgroup operations add.
2. **Inside the subgroup, two operations.** `subgroupInclusiveAdd(height)` gives each lane the sum of its own height and
   those of the lanes before it in its subgroup; `subgroupAdd(height)` gives every lane the subgroup's whole total. Both
   outside any `if`: inside one, only the lanes that went in take part ([Lesson 19](lesson:19#step-6), Step 6).
3. **Across subgroups.** One lane a subgroup, the one `subgroupElect()` picks, writes the total into a shared array at
   the subgroup's index; a `barrier()`; each lane adds the totals of the subgroups before its own (the figure, with the
   first 16 bands of column 0).
4. **Exclusive from inclusive.** A band's lower edge is the sum of the bands under it: the running total less its own
   height. The top of the column is the last band's running total with its own height: one more vertex.
5. **Pixels to clip space.** Edge e of column c is at x = 16 + 4c and y = 488 minus its total, in pixels of a
   512 by 512 target: over 256, less 1, in clip space, so another target size scales the chart with it.

@figure bscan

@plan
1. Version 450 and the extension `GL_KHR_shader_subgroup_arithmetic`, required; local size 64.
2. Set 0, binding 0: a `readonly` std430 buffer `Heights` of a `uint` array `height`, named `heights`; binding 1: a
   `writeonly` std430 buffer `Vertices` of a `vec2` array `position`, named `vertices`. `kBands` 64, `kEdges` 65; a
   `shared` array `subgroupTotal` of 64 `uint`.
3. A function `Place` of a column and a total: the `vec2` of 16 plus 4 times the column, and 488.0 less the total,
   over 256.0, less 1.0.
4. `main`: `column` is the work group's x; `band` is `gl_SubgroupID` times `gl_SubgroupSize` plus
   `gl_SubgroupInvocationID`; `height` is the heights at the column times 64 plus the band.
5. `upToHere` is `subgroupInclusiveAdd()` of the height; `total` is `subgroupAdd()` of it. If `subgroupElect()`, the
   shared array at `gl_SubgroupID` is the total. `barrier()`.
6. `before` starts at 0 and adds the shared array's entries from 0 while below `gl_SubgroupID`.
7. The vertex at the column times 65 plus the band is `Place()` of the column and `before` plus `upToHere` less
   `height`. If the band is 63, the vertex at the column times 65 plus 64 is `Place()` of the column and `before` plus
   `upToHere`.

@rules
`#version 450`, `GL_KHR_shader_subgroup_arithmetic`, local size 64 | the extension turns on the arithmetic set (Lesson 19, Step 2); 64 is a multiple of every subgroup size the app accepts, so the subgroups are full (Step 6).
the band from `gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID` | Vulkan's promised numbering (Step 6). Measured: with the size written in as 32, bands are read and written at the wrong places, and three checks fail (run b08). Numbered by `gl_LocalInvocationIndex` instead, it passes here (run b07): on this GPU the two agree, which Vulkan does not promise. Checked only by reading it.
`subgroupInclusiveAdd` and `subgroupAdd`, outside any `if` | stage 3's "The running totals come from subgroup operations" looks for `OpGroupNonUniformIAdd`: with both running totals worked out by loops over the heights instead, stage 3 stops (run b15). Measured too: `subgroupAdd` inside the `subgroupElect()` branch adds one lane's height only, and every band above the first subgroup [[sinks]] (run b06).
one lane a subgroup writes its total; then `barrier()` | stage 3's "The subgroups' totals are written before they are read" looks for `OpControlBarrier`: without it, stage 3 stops (run b03). Several lanes writing one entry with nothing ordering them is a data race (Step 6).
the totals of the subgroups before this one, not its own | measured: counting its own too lifts every band (run b02); counting none, each subgroup stacks from the baseline (run b05).
the lower edge: the running total less the band's own height | measured: the inclusive total as the lower edge lifts every band by its own height, leaves the baseline bare and squeezes band 63 to nothing (run b01).
the top, vertex 64 of the column, by the invocation of band 63 | measured: never written, it stays at the zeros of Step 19 and the top ribbon reaches to the middle of the target (run b04).
`Place`: x = 16 + 4c, y = 488 - total, over 256, less 1 | every check's place is worked out from it at 512 by 512: band 40 of column 52 from y = 269 up to 258, the top of column 3 at y = 95.

@checks The shader passes stage 3, and the app runs. Nothing dispatches it yet (Step 21), and nothing draws (Step 23):
the picture is the background alone.

@hint
`gl_SubgroupID`, `gl_SubgroupSize`, `gl_SubgroupInvocationID` and `subgroupElect()` come with the basic set, which the
arithmetic extension turns on with it. Work `before + upToHere - height` in `uint`: it is never below 0.

@pseudo
#version 450
#extension GL_KHR_shader_subgroup_arithmetic : require
local size 64
binding 0: readonly Heights { uint height[] } heights
binding 1: writeonly Vertices { vec2 position[] } vertices
shared uint subgroupTotal[64]
Place(column, total) = vec2(16 + 4 * column, 488.0 - total) / 256.0 - 1.0

main:
    column = work group id x
    band = gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID
    height = heights.height[column * 64 + band]
    upToHere = subgroupInclusiveAdd(height); total = subgroupAdd(height)
    if subgroupElect(): subgroupTotal[gl_SubgroupID] = total
    barrier()
    before = sum of subgroupTotal[s] for s < gl_SubgroupID
    vertices.position[column * 65 + band] =
        Place(column, before + upToHere - height)
    if band == 63:
        vertices.position[column * 65 + 64] =
            Place(column, before + upToHere)

@mine

@seen Four stages pass: the shader has its subgroup operations and its [[barrier]]. The picture is the background: two of
the five checks pass, both of them about places nothing covers yet.

## Step 21 · The set, and the scan in the frame {quick}

@job
`Ribbons`: the set the scan reads (the heights at binding 0, the vertices at binding 1), the scan's pipeline (steps
`"set"` and `"pipelines"` of `Setup`), and in each frame, first, the scan: 121 groups, then a barrier that makes its
writes visible to the vertex input of the draw to come.

@idea
1. **The set.** Two storage buffers, both whole, at bindings 0 and 1, as Step 14's set was made.
2. **One group a column.** 121 groups of 64 along x, exactly: the column is the group, so there is no edge to round.
3. **Written by a shader, read as vertices.** The scan writes with storage writes in the compute stage; the draw reads
   with vertex attribute reads at the vertex input stage. A barrier from the first to the second
   (`RecordMemoryBarrier`, Lesson 26, Step 25) orders them.

@plan
1. `Ribbons.hpp`: private `MakeSet` and `MakePipelines`; `setLayout_`, `sets_`, `set_` and `scan_`. `Setup`: steps
   `"set"` and `"pipelines"`.
2. `MakeSet`: a set layout of bindings 0 and 1, `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`, compute stage; an allocator of one
   set and two storage buffers; one set; `WriteBuffer` of the heights and of the vertices, each its whole `Size()`;
   `Update`.
3. `MakePipelines`: return a `ComputePipelineBuilder` of `Shaders/ribbons.comp` and the set layout, built, into `scan_`.
4. `ExecuteIteration`, right after the command buffer is begun: bind `scan_`, bind the set at the compute bind point;
   `vkCmdDispatch()` of 121, 1, 1.
5. `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to
   `VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT` and `VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT`.

@rules
121 groups, one a column | the scan's column is its group's x; every column is drawn (Step 23). Measured: with 120 groups, all five checks pass (run b22), though the picture is plainly wrong: the last column's vertices stay at the buffer's zeros, and its ribbons' last quads fan out to the middle of the target, on the right half, where no check looks. Checked only by reading it (and by looking).
the barrier from the scan's storage writes to the vertex attribute reads | the draw reads what the scan wrote. Measured: without it, all five stages pass (run b13): the layer reported nothing. Checked only by reading it.

@checks

@hint
Step 14's `MakeSet` has the shape, with two buffers and no image. The barrier's stage and access are named for what
reads: `VERTEX_ATTRIBUTE_INPUT`, not the vertex shader.

@pseudo
MakeSet: layout of bindings 0 and 1, STORAGE_BUFFER, COMPUTE
    allocator: 1 set, 2 storage buffers; set_ = Allocate(layout)
    WriteBuffer(0, heights, whole); WriteBuffer(1, vertices, whole); Update
MakePipelines: return ComputePipelineBuilder: ribbons.comp,
               the set layout, Build -> scan_
ExecuteIteration, after begin:
    bind scan_, the set; vkCmdDispatch(cb, 121, 1, 1)
    RecordMemoryBarrier(COMPUTE_SHADER, SHADER_STORAGE_WRITE,
                        VERTEX_ATTRIBUTE_INPUT, VERTEX_ATTRIBUTE_READ)

@mine

@seen As at Step 20: the scan writes the vertices, and nothing draws them yet.

## Step 22 · The ribbons' two shaders {think}

@job
`Source/Shaders/ribbons.vert` and `ribbons.frag`, new. The vertex shader takes a vertex's position as the scan wrote
it, and gives the vertex the colour of its edge's band as a `flat` output; the fragment shader writes that colour.
Nothing draws with them yet: Step 23 makes their pipeline and records the draw.

@idea
1. **A vertex's colour is its edge's band.** With indices, `gl_VertexIndex` is the index the index buffer gave:
   `c * 65 + e`, so the edge is that modulo 65. Edge e is band e's lower edge (edge 64, the top, takes band 63's colour
   and is never a first vertex).
2. **The colour ramp.** Four stops from the bottom band to the top, plum, magenta, orange and pale gold, at bands 0, 21,
   42 and 63; every odd band 0.8 times as bright, so neighbours part.
3. **Flat, where it counts.** The fragment shader's input is `flat`: every pixel of a triangle takes its provoking
   vertex's colour, and Step 19's indices made that the band's own. The vertex shader's output says `flat` too, for the
   reader: "Interpolation decorations can be present on input and output variables in pre-rasterization shaders but
   have no effect on the interpolation performed" (1.4.357, Interpolation Decorations; the same in 1.3.275).
4. **The position as it is.** The scan wrote clip-space positions (Step 20), so `gl_Position` is the position with 0
   and 1.

@plan
1. `ribbons.vert`: version 450; input 0, a `vec2` `position`; output 0, a `flat` `vec3` `colour`. `kEdges`, 65; four
   stops, `5A2A82`, `C2357F`, `F28C28` and `FFE8A3`, each a `vec3` of its bytes over 255.
2. `main`: the band is `min()` of `gl_VertexIndex` modulo 65 and 63; `t` is the band over 63, times 3; `i` is `min()` of
   `t` as a whole number and 2. The colour mixes stop `i` and the next by `t` less `i`, times 0.8 for an odd band.
   `gl_Position` is the position with 0 and 1.
3. `ribbons.frag`: input 0, the `flat` `vec3` colour; output 0 a `vec4` of it with alpha 1.

@rules
the colour: band `min(e, 63)` of the vertex's edge, the four stops, odd bands times 0.8 | the checks read band 0 as 90, 42, 130, band 40 as 237, 132, 48 and band 63 as 204, 186, 130.
`flat` on the fragment shader's input (and, saying the same, on the vertex shader's output) | the fragment shader's input decides how a value is interpolated; the vertex shader's decoration has "no effect on the interpolation performed". Measured: with neither `flat`, each pixel blends the colours of its triangle's vertices, and three checks fail, "Each ribbon is one colour" among them (run b10).

@checks Nothing new: the shaders are written, and Step 23 draws with them.

@hint
`gl_VertexIndex` is an `int`: make it `uint` before `%`. A constant array of four `vec3` holds the stops.

@pseudo
ribbons.vert: in 0: vec2 position; out 0: flat vec3 colour
    stops = 5A2A82, C2357F, F28C28, FFE8A3 (bytes / 255)
    band = min(uint(gl_VertexIndex) % 65, 63)
    t = band / 63 * 3; i = min(uint(t), 2)
    c = mix(stops[i], stops[i + 1], t - i)
    colour = band odd ? c * 0.8 : c; gl_Position = vec4(position, 0, 1)
ribbons.frag: in 0: flat vec3 colour; out 0 = vec4(colour, 1)

@mine

@seen As at Step 21: the shaders exist, and nothing draws yet.

## Step 23 · The pipeline, and the draw {think}

@job
The draw: a graphics pipeline that reads a vertex as two floats and draws a triangle list with no culling into the
target's format; and, inside the frame's rendering, the viewport and scissor, the pipeline, the vertex buffer, the index
buffer as 16-bit indices, and one indexed draw of all 46,080 indices. The chart is the finished picture.

@idea
1. **The pipeline.** Lesson 21's builder: the two shaders, one vertex binding of 8 bytes with one attribute of two
   floats, a triangle list, culling off (the ribbons are flat shapes seen from one side; nothing is behind them), and
   one colour attachment of the target's format.
2. **Viewport and scissor.** They are dynamic, the builder's default: set inside the rendering, before the draw.
3. **The draw.** `BindAsVertexBuffer` and `BindAsIndexBuffer` ([Lesson 21](lesson:21#step-26), Step 26), the index type
   `VK_INDEX_TYPE_UINT16`, and `vkCmdDrawIndexed` of every index, one instance.

@figure frame_b

@plan
1. `Ribbons.hpp`: a member `draw_`. `MakePipelines`: build the scan's pipeline into `scan_`, returning a failure; then
   return a `GraphicsPipelineBuilder` with `AddShader()` of the two files' `ShaderPath()`, `AddVertexBinding()` 0 of 8
   bytes, `AddVertexAttribute()` location 0, binding 0, `VK_FORMAT_R32G32_SFLOAT`, offset 0; `SetTopology()` of
   `VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST`; `SetCullMode()` of `CullMode::None`; `AddColorAttachment()` of
   `TargetFormat()`; built into `draw_`.
2. `ExecuteIteration`, inside the rendering: `SetViewportAndScissor()` of the frame; bind `draw_`; `BindAsVertexBuffer()`
   of the vertices at binding 0; `BindAsIndexBuffer()` of the indices, `VK_INDEX_TYPE_UINT16`; `vkCmdDrawIndexed()` of
   the number of indices, 1 instance, all offsets 0.

@rules
a triangle list | measured: drawn as a strip, every index after the second makes a triangle with the two before it, and "Each ribbon is one colour" fails (run b12).
`VK_INDEX_TYPE_UINT16` | measured: bound as 32-bit, the draw reads twice the buffer's 92,160 bytes, and stage 4 stops: "index size (4) * (firstIndex (0) + indexCount (46080)) + binding offset (0) = an ending offset of 184320 bytes, which is greater than the index buffer size (92160)" (`VUID-vkCmdDrawIndexed-robustBufferAccess2-08798`, run b11).
culling off | a ribbon has no back to hide. Measured: with the builder's default, back faces culled, all five checks still pass (run b14): both triangles of every [[quad]], in Step 19's order, wind the way the builder counts as the front. Checked only by reading it.
viewport and scissor before the draw | the pipeline's viewport and scissor are dynamic (the builder's default), and "vkCmdSetViewport must have been called and not subsequently [[invalidated]] in the current command buffer prior to this drawing command" (`VUID-vkCmdDrawIndexed-None-07831`, 1.4.357; the scissor's is `-07832`). Measured: without them, stage 4 stops on the layer's "Dynamic viewport(s) (0x1) are used by pipeline state object, but were not provided via calls to vkCmdSetViewport()", and the same for the scissor (run b20).

@checks

@hint
`CullMode` is in `Pipelines/GraphicsPipelineBuilder.hpp`; the number of indices is `indices_.size()`, as a `uint32_t`.

@pseudo
MakePipelines: scan_ as before (failure: return it); then
    GraphicsPipelineBuilder: AddShader(vert), AddShader(frag),
        AddVertexBinding(0, 8), AddVertexAttribute(0, 0, R32G32_SFLOAT, 0),
        TRIANGLE_LIST, CullMode::None, AddColorAttachment(TargetFormat())
        Build -> draw_
Inside the rendering: frame.SetViewportAndScissor(cb); bind draw_
    vertices_.BindAsVertexBuffer(cb, 0)
    indexBuffer_.BindAsIndexBuffer(cb, UINT16)
    vkCmdDrawIndexed(cb, indices_.size(), 1, 0, 0, 0)

@mine

@seen

# Run it

## Step 24 · Run it {quick}

```
REM Linux: ./RunApps.sh 58
RunApps.bat 58
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe: llvmpipe,
a software GPU; Vulkan 1.4.318), validation layer 1.4.357, and the course's reference framework in place of yours (What
you see now, at each step). It has not been run on Windows or on
a hardware GPU, and no window was opened: this machine has no display. The nearest it comes is `--headless_surface`,
which runs the window's path (a surface, a swapchain of `B8G8R8A8_UNORM` images as the targets, presenting) with no
display (`renders/window.sh`, with the same layer, as its first line says):

@terminal renders/window.out 1-14

On a GPU with other subgroup sizes App B's numbering is the one Vulkan promises (Step 6), but it was not run on one.
The checks that see the totals across subgroups (band 40 and band 63 among them) need several subgroups in a column:
on a GPU whose subgroups are 64 wide a column is one subgroup, and a mistake in that part (run b05) would pass there.

Then play: App A takes another `--seed` or `--stars` (the two stars placed by hand stay), and App B another `--seed`:
each draws a new sky or a new chart, and App A's check still compares the GPU with the CPU (run it with `--frames 2`).

@box At work
Reductions and prefix sums are under much of what a GPU does besides drawing: the brightness of a frame for its
exposure, the brightest pixel for a light probe, counts of what survived culling, the place in an array of each
survivor. A test of one checks the exact answer for integers and a bound for floats (Lesson 53), with an input whose
values differ, as App A's do: in a sky where every pixel were equally bright, a reduction that compared the wrong
partner would still find "the brightest".
@end

# Where this shows up next

- [Lesson 62](lesson:62) takes subgroups on as a technique: a subgroup's sum in one SPIR-V instruction, and the
  numbering of Step 6, measured.
