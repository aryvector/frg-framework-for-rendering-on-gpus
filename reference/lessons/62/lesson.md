lesson: 62
title: Subgroups as a technique
emoji: 🌊
kind: Shader
shape: 4
time: about three and a half hours: ten minutes of warm-up, thirty of reading with measurements, then fourteen steps over two apps, each run.

# Warm-up

One fixit from Lesson 61, about ten minutes. A colleague's pass draws the right picture and the validation layer
objects anyway: before you open a hint, say which format their secondaries are told, and which the pass draws into.

@fixit 61a

# Before you start

@outcome
Two apps that use subgroups the way real code does: a subgroup's part of the work in one operation, then one value
passed on for each subgroup. App A is a night sky in tiles. In each tile the lanes find the brightest star, and it
sparkles. The subgroup that held it votes and is underlined in gold, so you see your GPU's subgroups. Lesson 58's tree
finds the same star as a check. App B is a heat map. Each subgroup counts its full cells in one operation. One of its
lanes adds that count to its tile's with one atomic. The 56 counts are drawn as smooth diamonds in a ramp mixed in
light.

**Time:** about three and a half hours: ten minutes of warm-up, thirty of reading with measurements, then fourteen
steps over two apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A subgroup {background}

A GPU runs a workgroup's invocations a few at a time, side by side, as one instruction stream: a subgroup
([Lesson 19](lesson:19#step-1), Step 1). Each invocation of a subgroup is a lane. Within a subgroup a lane can read the
other lanes' values directly, with no shared memory and no [[barrier]]: a subgroup operation. The maintainer's
measurement (`renders/measure62.cpp`, run by `renders/make.py`, which printed `renders/make.out`) asks the course's GPU:

@terminal renders/make.out 1-4

Subgroups of 8, and only 8: the smallest and the largest size the course's GPU allows, `min` and `max`, are both 8.
Vulkan allows any power of two up to 128 (the specification, 1.4.357: the power of two at `subgroupSize` in the limits
chapter, the 128 at `SubgroupSize`); no other GPU was here to measure. The second line lists the kinds of operation the
course's GPU has in compute shaders. This lesson uses three: basic, vote and arithmetic.

A shader turns a kind on with a GLSL [[extension]]: `GL_KHR_shader_subgroup_basic`,
`GL_KHR_shader_subgroup_vote` and `GL_KHR_shader_subgroup_arithmetic`; vote and arithmetic turn on basic too
([Lesson 19](lesson:19#step-2), Step 2). App B's counting shader names only arithmetic; compiled by `glslangValidator`
(`renders/spirv.out`), it carries basic as well:

@terminal renders/spirv.out 12-12

@figure subgroups

## Step 2 · Which invocations a subgroup holds {background}

A computation over a group often numbers its values by their place in the group, 0 to 63. The obvious number is
`gl_LocalInvocationIndex`, but Vulkan does not promise that a subgroup holds consecutive ones: "There is no direct
relationship between SubgroupLocalInvocationId and LocalInvocationId or LocalInvocationIndex". What it promises, when
the subgroups are full, is a number an application can work out: "index = SubgroupLocalInvocationId + SubgroupId ×
SubgroupSize" (both from the specification, 1.4.357, at `SubgroupLocalInvocationId`). In GLSL the three are
`gl_SubgroupInvocationID` (the lane's number in its subgroup), `gl_SubgroupID` (the subgroup's number in its group) and
`gl_SubgroupSize`. Subgroup 2's lane 5 has the place 2 × 8 + 5 = 21. Line 4 above: on the course's GPU the two
numberings agree for all 64 invocations, which no other GPU need do.

Full subgroups hold when the shader's SPIR-V is version 1.6 or later and the group's x size is a multiple of the
subgroup size. Your framework compiles every shader for Vulkan 1.3 ([Lesson 21](lesson:21#step-9), Step 9), which is
SPIR-V 1.6. Both apps' compute shaders, compiled for that target by `glslangValidator` (`renders/spirv.out`):

@terminal renders/spirv.out 1-1

@terminal renders/spirv.out 8-8

A group of 64 is a multiple of every size up to 64. At 128 it would not be, so App A refuses a GPU whose subgroups may
be wider than 64 lanes (Step 10).

## Step 3 · A subgroup's sum in one operation {background}

`subgroupAdd(v)` gives every lane of a subgroup the sum of the subgroup's values: one SPIR-V instruction,
`OpGroupNonUniformIAdd` for a `uint` (`renders/spirv.out`, App B's shader). One subgroup is not the group, though.
The measurement gives four groups of 64 the values 1, 2 and 3 in turn; the first line is each group's right sum:

@terminal renders/make.out 5-8

`subgroupAdd` alone gave 15: one subgroup's 8 values, 1, 2, 3, 1, 2, 3, 1, 2. The group's sum takes a second level. One
lane of each subgroup, the one `subgroupElect()` picks, writes its subgroup's sum into a shared array at
`gl_SubgroupID`. After one [[barrier]], every lane adds the first `gl_NumSubgroups` entries, the number of subgroups
in the group. Read as if the subgroups were 32 wide, 64 / 32 = 2 entries, the sum is 31: right on a GPU of 32-wide
subgroups, wrong here.

`subgroupElect()` is true in one lane of the subgroup and false in all the others: "Only the invocation with the lowest
id in the group will return true" (the specification, 1.4.357, "Basic Group Operations"). With every lane running, that
is lane 0. Every lane holds the same sum, so every lane writing it would write the same number to one place. That is
still a data race ([Lesson 58](lesson:58#step-6), Step 6). "A write whose value is the same as what was already in
those memory [[locations]] is still considered to be a write and has all the same effects" (the specification, 1.4.357,
the memory model appendix). `subgroupElect` makes it one write.

A subgroup operation works on the lanes that reach it. Called inside an `if` on `subgroupElect()`, it sees one lane:
the measurement's `subgroupAdd` placed there sums 16, 15, 17 and 16 for groups 0 to 3 (`renders/make.out`, line 17).

16 for group 0 is one value of each subgroup, 1 + 3 + 2 + 1 + 3 + 2 + 1 + 3. So the sum is taken before the `if`, by
every lane.

@figure two_levels

## Step 4 · Running totals {background}

`subgroupInclusiveAdd(v)` gives each lane the sum of its own value and those of the lanes before it in its subgroup:
Lesson 58's prefix sum ([Lesson 58](lesson:58#step-4), Step 4), a subgroup at a time. The group's running total also
adds the totals of the subgroups before its own, from the same shared array:

@terminal renders/make.out 9-10

Alone, it starts again in every subgroup: 224 of 256 wrong, all but each group's first 8. With the subgroups before it
added, none. Neither app needs running totals; App B meets `subgroupInclusiveAdd` as a mistake (Step 19).

## Step 5 · One barrier {background}

The second level reads totals that other subgroups wrote, so a [[barrier]] goes between the writes and the reads
([Lesson 57](lesson:57#step-3), Step 3). Without it, in the same measurement:

@terminal renders/make.out 12-16

{os|Groups 0 and 2 came out 128 and 2599693500, where 127 and 129 belong.|Groups 1 and 2 came out 129 and 127, where 128 and 129 belong.} The four lines under the sums are what each
group's place 0 read, `totals[0]` to `totals[7]`. `totals[0]` is always its own subgroup's sum: {os|15 for group 0, written
by its own subgroup. The other seven were not group 0's: they are the totals group 2's subgroups write. Group 2 read
numbers no subgroup writes, 397 and 3729875496 among them: whatever that memory held ([Lesson 57](lesson:57#step-5),
Step 5).|17 for group 1, written
by its own subgroup. The other seven were not group 1's: they are the totals group 0's subgroups write, and group 3's,
which are the same numbers. Group 2's other seven are the totals group 1's subgroups write. Each read whatever that
memory held ([Lesson 57](lesson:57#step-5), Step 5).} So here the first subgroup read before the other subgroups of its group had written. {os|Groups 1 and 3 read the
right numbers|Groups 0 and 3 read the
right numbers}, and nothing says whose they were. This is a race: another run may read other numbers. With the
[[barrier]], every total is written before any is read.

App A finds each tile's brightest star twice, with subgroups and with Lesson 58's tree. The [[barriers]] each lane
reaches:

@figure barriers

## Step 6 · One value a subgroup, and a vote {background}

Both apps take a subgroup's answer in one operation, then pass on one value for each subgroup.

**App A, through shared memory.** A tile of the sky is one group of 64 lanes, one lane a cell of 8 by 8 pixels.
`subgroupMax` gives each subgroup its brightest star; the elected lane writes it at `gl_SubgroupID`; one [[barrier]];
every lane takes the largest of the `gl_NumSubgroups` entries. Then a **vote**: `subgroupAny(b == brightest)` asks every
lane of a subgroup "is the tile's brightest star yours?", and gives every lane the same answer, true when any lane's is.
The subgroup that holds the star knows it as a whole, and underlines itself. On the course's GPU each row of 8 cells is
one subgroup:

@figure tile

**App B, one atomic a subgroup.** A tile of the field is 64 by 64 cells. Each lane holds 1 for a full cell and 0 for an
empty one. `subgroupAdd` gives the subgroup's count. The elected lane adds it to the tile's count with `atomicAdd`, an
add no other lane's can split ([Lesson 57](lesson:57#step-8), Step 8). One add for each subgroup instead of one for each
cell: 28672 adds for the field here, not 229376. Every lane adding would count each full cell 8 times.

@figure aggregate

@details Deeper: the same answers at another width
Neither answer depends on the order of its parts: the largest of 64 numbers, and a count. So the brightest stars and
the counts do not depend on how wide the subgroups are; only the subgroups that compute them differ. The picture can
still differ from GPU to GPU where samples are placed or resolved differently (Step 22). App B's cells are full or
empty by whole-number rules (its README). So `renders/counts.py` counts them again on the CPU, in Python. It compares
each diamond of the finished app's picture with the ramp's colour at the CPU's count:

@terminal renders/counts.out

llvmpipe can be asked for narrower vectors with its own setting, `LP_NATIVE_VECTOR_WIDTH=128`; its subgroups are then 4
wide (`renders/width4.py`):

@terminal renders/width4.out 1-3

Both finished apps, run that way through `RunApps`' five stages (`renders/appvariants.out`, the runs
`reference-a-4-wide` and `reference-b-4-wide`), pass every check, and App A's log says
`subgroups: 4 lanes, between 4 and 4`. So the checks do not depend on the width. A count of subgroups written in as 8,
right on the course's GPU, passes at 8 lanes and fails at 4, where a tile has 16 subgroups (run a10, Step 12).
@end

## Step 7 · Measured: what each mistake looks like {background}

Each finished app was changed one way at a time and run as `RunApps` runs it. The runs used the course's reference
framework, Windows 11, lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318) and validation layer 1.4.357 with its
synchronisation checks on. The mistakes are `renders/variants/*.patch`. Every line the runs printed, less the Why and
Hint paragraphs, is in `renders/appvariants.out`. The framework's messenger logs each error the layer reports and lets
the call go on; the app then fails at its end, so `RunApps` stops at stage 4. Each build step's By-hand answers name
these runs.

Four runs pass every stage and are still mistakes: a08, a10, r04 and g05. The step each belongs to says why, and what is
then checked only by reading.

@details Deeper: all 37 runs
| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 62 | no second level: each subgroup's own brightest taken for the tile's | stage 5, 3 of 7 | only the brightest sparkles, the glow, both edges of the tree |
| a02 | 62 | the subgroups counted as if 32 wide: 2 maxima read | stage 5, 1 of 7 | all but the legend |
| a03 | 62 | `subgroupMax` inside the `if` on `subgroupElect()` | stage 5, 1 of 7 | all but the legend |
| a04 | 62 | the vote with `subgroupAll` | stage 3 | "The subgroups vote" |
| a05 | 62 | each lane compared with its subgroup's brightest | stage 5, 6 of 7 | only the brightest sparkles |
| a06 | 62 | every lane writes its subgroup's brightest | stage 3 | "One lane of each subgroup writes its subgroup's brightest" |
| a07 | 62 | no [[barrier]] between the maxima written and read | stage 5, 4 of 7 | the glow, both edges of the tree |
| a08 | 62 | the place from `gl_LocalInvocationIndex` | passes, 7 of 7, at 8 lanes and at 4 | none |
| a09 | 62 | the vote inside `if` of the comparison | stage 5, 6 of 7 | the underline |
| a10 | 62 | 8 subgroups written in, not `gl_NumSubgroups` | passes, 7 of 7; at 4 lanes, stage 5, 1 of 7 | none at 8 lanes; at 4, all but the legend |
| a11 | 62 | no `subgroupMax`: the elected lane writes its own brightness | stage 3 | "Each subgroup finds its brightest in one operation" |
| a12 | 62 | no `barrier()` anywhere | stage 3 | "Shared memory is read after a barrier" |
| r01 | 58 | the tree without its [[barrier]] in each round | stage 5, 5 of 7 | both edges of the tree |
| r02 | 58 | the tree's first stride 16, not 32 | stage 5, 5 of 7 | both edges of the tree |
| r03 | 58 | the tree adds, where it should take the larger | stage 5, 5 of 7 | both edges of the tree |
| r04 | 58 | the tree's [[barrier]] inside its `if` | passes, 7 of 7 | none |
| d01 | 06 | `VkPhysicalDeviceSubgroupSizeControlProperties` not in the chain | stage 5, 6 of 7 | the legend |
| d02 | 06 | `VkPhysicalDeviceSubgroupProperties` not in the chain | stage 4 | `Setup` refuses the GPU |
| d03 | 06 | the operations compared with `==`, not `Contains` | stage 4 | `Setup` refuses the GPU |
| b01 | 62 | `subgroupInclusiveAdd`, not `subgroupAdd` | stage 5, 4 of 7 | both counts, the edge |
| b02 | 62 | the counts never set to 0 | stage 5, 4 of 7 | both counts, the edge |
| b03 | 62 | every lane adds its subgroup's count | stage 3 | "One lane of each subgroup adds its subgroup's count" |
| b04 | 62 | `+=`, not `atomicAdd` | stage 3 | "The counts are added to atomically" |
| b05 | 62 | no `subgroupAdd`: the elected lane adds its own cell | stage 3 | "Each subgroup adds up its full cells in one operation" |
| b06 | 26 | no barrier between the fill and the dispatch | stage 4 | a `READ_AFTER_WRITE` hazard at `vkCmdDispatch` |
| b07 | 26 | no barrier between the dispatch and the draw | stage 4 | a `READ_AFTER_WRITE` hazard at `vkCmdDraw` |
| m01 | 45 | one sample a pixel, no resolve | stage 5, 6 of 7 | the edge |
| m02 | 45 | the pipeline of 1 sample, the image of 4 | stage 4 | a validation error at the draw |
| m03 | 45 | resolved with `SAMPLE_ZERO` | stage 4 | a validation error at `vkCmdBeginRendering` |
| m04 | 21 | the builder's default culling left on | stage 5, 1 of 7 | all but the background |
| m05 | 26 | the resolved image copied from `COLOR_ATTACHMENT_OPTIMAL` | stage 4 | a layout error and a `READ_AFTER_WRITE` hazard at the copy |
| m06 | 26 | the two images never [[moved]] to `COLOR_ATTACHMENT_OPTIMAL` | stage 4 | two layout errors at the submission |
| g01 | 46 | the stops not decoded | stage 5, 1 of 7 | all but the background |
| g02 | 46 | the images `UNORM`, not `_SRGB` | stage 5, 0 of 7 | all seven |
| g03 | 46 | nothing decoded, nothing encoded | stage 5, 3 of 7 | both counts, the edge, between two stops |
| g04 | 46 | the clear not decoded | stage 5, 5 of 7 | the background, the edge |
| g05 | 46 | the images `UNORM` and the shader encoding | passes, 7 of 7 | none |

The lessons are those each mistake belongs to: this one (62), the older ones the apps use (06, 58, 45, 46), and
[Lesson 21](lesson:21)'s pipeline builder and [Lesson 26](lesson:26)'s layouts and barriers. Every check of both apps
fails for at least one mistake aimed at it.
@end

# Part 2 · Where the code goes

## Step 8 · Two apps {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/62a/Source/` (new) | `main.cpp`, `Sparkle.hpp`, `Sparkle.cpp`, `Shaders/sparkle.comp` | 9 to 15 |
| `Apps/62b/Source/` (new) | `main.cpp`, `Heatmap.hpp`, `Heatmap.cpp`, `Shaders/occupancy.comp`, `Shaders/heat.vert`, `Shaders/heat.frag` | 16 to 22 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its options, its checks), and
`expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21), as in [Lesson 56](lesson:56)'s two apps. App A also
uses [Lesson 06](lesson:6) (the device asked, through a pNext chain, what its subgroups can do) and
[Lesson 58](lesson:58) (the tree, as the baseline). App B uses [Lesson 45](lesson:45) (4 samples a pixel, resolved)
and [Lesson 46](lesson:46) (a ramp mixed in light, encoded by an `_SRGB` image).

`RunApps.bat 62` runs both apps, App A then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 62a` runs App A alone. Run it before writing anything; here is
`RunApps.bat 62a`:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, and the night {quick sim=9}

App A's first form runs and clears the whole target to the night, `050814`, the colour it keeps until Step 14 puts the
sky on it. The colour, as the code will give it:

```
Colour night = Colour::FromHex(0x050814);          // night: r 0.020, g 0.031, b 0.078: each byte over 255
VkClearColorValue clear = night.AsClearColor();    // clear.float32: 0.020, 0.031, 0.078, 1
```

Offscreen the framework's target is `R8G8B8A8_UNORM` ([Lesson 37](lesson:37#step-16), Step 16): it stores the
numbers as they are, 5, 8, 20.

**The contract.** `Setup` makes a device whose queue family can also dispatch compute work. Each frame clears the whole
target to `050814`, leaves it in `frame.Target().FinalLayout()`, and submits once.

This is [Lesson 58](lesson:58#step-9), Step 9's first form with another name and another colour: the target
[[moves]] from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear (`TransitionImage`,
[Lesson 26](lesson:26#step-14), Step 14), and to `FinalLayout()` after it.

**Also required.** The class `Apps::Sparkle` in `Source/Sparkle.hpp` and `Source/Sparkle.cpp`; `main.cpp` only runs it
(the README's names). Checked only by reading.

**Write** `main.cpp`, `Sparkle.hpp` and `Sparkle.cpp`.

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 12 writes.

## Step 10 · Asking the device about its subgroups {think sim=10}

A second step of `Setup`, `"subgroups"`, asks the device two things in one call:

- what its subgroups can do, in `VkPhysicalDeviceSubgroupProperties` (`subgroupSize`, `supportedStages`,
  `supportedOperations`);
- how wide they may be, in `VkPhysicalDeviceSubgroupSizeControlProperties` (`minSubgroupSize`, `maxSubgroupSize`).

Both ride the pNext chain of a `VkPhysicalDeviceProperties2`, which `vkGetPhysicalDeviceProperties2` fills
([Lesson 06](lesson:6#step-5), Step 5); `LinkExtensionStructs` ([Lesson 06](lesson:6#step-14), Step 14) links them.
The answers on the course's GPU, and what the app keeps:

```
VkPhysicalDeviceSubgroupSizeControlProperties range{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_SIZE_CONTROL_PROPERTIES};
                                                   // range.minSubgroupSize 0, maxSubgroupSize 0: not filled yet
uint32_t supported = 0x6FF;                        // lavapipe's supportedOperations: 10 bits, basic to rotate clustered
SubgroupOps ops = SubgroupOps::FromMask(supported);
bool enough = ops.Contains(SubgroupOp::Basic | SubgroupOp::Vote | SubgroupOp::Arithmetic);   // true
bool exact = ops == (SubgroupOp::Basic | SubgroupOp::Vote | SubgroupOp::Arithmetic);        // false: 7 more
Sparkle::Lanes lanes{8, 8, 62};                    // 12 bytes: fewest at 0, most at 4, seed at 8
```

`SubgroupOps` is [Lesson 06](lesson:6#step-8)'s `Flags` of `SubgroupOp`: `FromMask` makes the mask a set, and `Contains`
asks "is every one asked for there?". More is fine.

**The contract.** `"subgroups"` fills both structures through one chain. It refuses, `NotSupported` with a sentence, a
GPU with no compute stage in `supportedStages`, operations that do not contain basic, vote and arithmetic, or a
`maxSubgroupSize` above 64. Otherwise it keeps `{minSubgroupSize, maxSubgroupSize, seed_}` in `lanes_` and logs
`subgroups: 8 lanes, between 8 and 8` (here). The constructor adds the option `--seed`, 62 by default.

@byhand
Q: `VkPhysicalDeviceSubgroupSizeControlProperties` is left out of the chain. What does the app keep, and what shows?
A: Both sizes stay 0. The log says "between 0 and 0", and the legend (Step 13) is red. "The shader's subgroups are a size the device said it may use" fails, 6 of 7 (run d01).
Q: `VkPhysicalDeviceSubgroupProperties` is left out instead?
A: `supportedStages` stays 0, so `Setup` refuses the GPU at its first test: "Setup failed at step 2 of 5, subgroups: NotSupported: this GPU has no subgroup operations in compute shaders". `RunApps` stops at stage 4 (run d02).
Q: The operations compared with `==`?
A: The course's GPU, which has all ten, is refused: "this GPU's compute shaders lack the subgroup operations basic, vote and arithmetic" (run d03).
Q: Why must `maxSubgroupSize` be at most 64?
A: A tile is one group of 64 lanes, and Step 2's place holds only for full subgroups: 64 must be a multiple of every size the device may use.

**Also required.** `Lanes` is three `uint32_t` in the order `fewest`, `most`, `seed`: the shader's push-constant block
reads them in that order (Step 12). The refusals for a missing compute stage and for a size above 64 never run here.
Each checked only by reading.

**Write** `Lanes`, `AskSubgroups`, the `"subgroups"` step and the option.

@nudge
A structure's `sType` can be given where it is made:
`VkPhysicalDeviceSubgroupProperties subgroups{VK_STRUCTURE_TYPE_...}`. Which structure's `pNext` takes what
`LinkExtensionStructs` returns?

@nudge
`SubgroupOp::Basic | SubgroupOp::Vote` is already a `SubgroupOps` ([Lesson 06](lesson:6#step-9), Step 9). Which
physical device does `vkGetPhysicalDeviceProperties2` take? (`Device().PhysicalHandle()`.)

@mine

@seen Still stage 3. The new step runs from Step 12, when the shader is there; its line is then in the app's log.

## Step 11 · The sky, its set, and the pipeline {quick sim=11}

Three more steps of `Setup`. The shader cannot paint the target itself: with `--window` the target is a swapchain
image, made without storage usage. So the shader paints an image of the app's own, the sky, and the frame blits it onto
the target (Step 14). Its size, and the push constants:

```
VkDeviceSize skyBytes = 512 * 512 * 4;             // 1048576: R8G8B8A8_UNORM, 4 bytes a pixel, the shader's rgba8
uint32_t range = sizeof(Sparkle::Lanes);           // 12: the push-constant range, compute stage, from offset 0
```

**The contract.** `"sky"` makes the sky: 512 by 512, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer-source usage.
`"set"` makes a set layout of one storage image at binding 0 for the compute stage, a pool for one set, the set, and
writes the sky's view into it in `GENERAL`. `"pipeline"` builds the compute pipeline from `Shaders/sparkle.comp` with
that set layout and a push-constant range of `sizeof(Lanes)` for the compute stage. Failures come back as they were.

This is [Lesson 56](lesson:56#step-11)'s set and pipeline (Step 11 there) with one more call:
`AddPushConstantRange` ([Lesson 21](lesson:21#step-25), Step 25). `vkCmdPushConstants` may write only what a range of
the pipeline layout covers, for the stages it names.

**Also required.** Every usage and the range: no run here leaves one out. Checked only by reading.

**Write** the three steps.

@mine

@seen Still stage 3.

## Step 12 · The shader: the tiles, and their subgroups {think sim=12}

`Source/Shaders/sparkle.comp`: one group a tile, one lane a cell. Each lane works out its place and its cell, its star's
brightness `b`, the tile's brightest (Step 6), whether its own star is that one, and its subgroup's vote. Then it paints
its cell's 8 by 8 pixels. Here is tile (3, 2), which the checks read, worked on the CPU. `Hash` is the README's hash,
and `maxima` holds the 8 values `subgroupMax` gives here, one row of cells each:

```
uint32_t place = 5 * 8 + 7;                        // 47: subgroup 5's lane 7, on this GPU
int cx = 3 * 8 + 47 % 8, cy = 2 * 8 + 47 / 8;      // (31, 21): cell (7, 5) of tile (3, 2)
float u = float(Hash(31, 21, 62) >> 8) / 16777216.0f;      // 0.968: the hash's top 24 bits, from 0 to 1
float across = (21 + 0.6f * 31 - 44) / 9;          // -0.489: how far the cell is from the band's middle
float b = u * (0.2f + 0.8f * std::exp(-across * across));  // 0.803: this cell's star
float maxima[8] = {0.449f, 0.349f, 0.440f, 0.581f, 0.437f, 0.803f, 0.754f, 0.618f};   // rows 0 to 7's brightest
float brightest = *std::max_element(maxima, maxima + 8);   // 0.803: subgroup 5's, the tile's brightest
float red = 0.02f + 0.10f * brightest * brightest; // 0.085: the glow's red, stored as 22 of 255
```

The lane whose `b` equals the brightest, 47, sparkles. Subgroup 5's vote is yes, so its 8 cells get a gold last row.

**The contract.** Each lane of a tile:

- its place (Step 2), its cell, `b`;
- the tile's brightest by Step 6's two levels (a shared array of 64);
- the vote;
- then its cell's pixels in the README's order, the tile's edge red for now.

The eighth row of groups, the legend's, returns at once.

The shader's header is the README's ("The app"): version 450, local size 64, the [[extensions]] arithmetic (for
`subgroupMax`) and vote (for `subgroupAny`), `require`, which bring basic (Step 1). `subgroupElect` is a basic
function ([Lesson 19](lesson:19#step-2), Step 2's table). Then the sky at set 0, binding 0, and the three push
constants.

@byhand
Q: Each subgroup's own brightest taken as the tile's, with no shared array. What does row 1's glow use?
A: 0.349, subgroup 1's, not 0.803: darker, and "The tile glows" fails; the tree disagrees too, 3 of 7 (run a01).
Q: The entries read as if the subgroups were 32 wide: 64 / 32 = 2 of them. Tile (3, 2)'s brightest?
A: 0.449, the larger of rows 0 and 1: the 0.803 star does not sparkle, and all but the legend fail (run a02).
Q: `subgroupMax` inside the `if` on `subgroupElect()`?
A: It sees one lane: each subgroup's "brightest" is its first cell's value, and all but the legend fail (run a03).
Q: Each lane compared with its own subgroup's brightest, not the tile's?
A: Every row's brightest sparkles; cell (6, 6), 0.754, is white where a plain star belongs: "Only the brightest star of a tile sparkles" fails (run a05).
Q: The vote taken inside `if (b == brightest)`?
A: Only lane 47 votes, so only its own cell is underlined; cell (6, 5) is not gold, and the underline's check fails (run a09).
Q: No `barrier()` between the writes to the shared array and the reads?
A: The glow and both edges fail, 4 of 7, in the one run kept (run a07): a race, as Step 5 measured.
Q: The count of subgroups written in as 8?
A: Right here, 7 of 7; at 4 lanes a tile has 16 subgroups, 8 are read, and all but the legend fail (runs a10).

**Also required.** Stage 3 looks for four instructions: `OpGroupNonUniformFMax` (without `subgroupMax`, run a11),
`OpGroupNonUniformElect` (every lane writing, run a06), `OpGroupNonUniformAny` (`subgroupAll` gives
`OpGroupNonUniformAll`, run a04) and `OpControlBarrier` (no `barrier()` anywhere, run a12). The place from
`gl_LocalInvocationIndex` passes here at 8 lanes and at 4 (runs a08): the two numberings agree on the course's GPU, so
no check here catches it. The legend's groups return before any `barrier()`, so every lane of a group reaches each
[[barrier]] or none ([Lesson 57](lesson:57#step-3), Step 3). Both are checked only by reading.

**Write** `sparkle.comp`.

@nudge
`float(h >> 8u) / 16777216.0` is the hash's top 24 bits, from 0 to 1. Which built-ins are `uint`, and where must an
`ivec2` take over for pixels?

@nudge
Which lines must every lane of a subgroup reach, before any `if`? Where does the `barrier()` go?

@mine

@seen All four checks of stage 3 pass, and the app runs without a validation error. The picture is still the night:
`RunApps` compiled the shader at stage 3, but the app does not run it yet.

## Step 13 · The shader: the legend {quick sim=13}

`sparkle.comp` again: the eighth row of groups paints the legend, the sky's last 64 rows, instead of returning. One lane
a column of pixels: 8 groups of 64 lanes are 512 columns. The lamp at the check's pixel, and its slot:

```
int x = 4 * 64 + 44;                               // 300: group 4's place 44
uint32_t fewest = 8, most = 8, size = 8;           // the device's two sizes, pushed, and gl_SubgroupSize, here
bool green = fewest <= size && size <= most;       // true: the lamp is green
int slot = 300 / 8, inSlot = 300 % 8;              // 37 and 4: slot 37 of the ruler's 64, past the first 8
long g = std::lround(0.24f * 255);                 // 61: the lamp's green, 0.06, 0.24, 0.10, stored as 15, 61, 26
```

**The contract.** Each lane of the legend's groups paints its column x of rows 448 to 511:

- the lamp, green when `fewest` ≤ `gl_SubgroupSize` ≤ `most`, else red;
- the ruler's gold and grey slots;
- the two white marks, as the README places them.

The lamp compares the device's answer with the shader's: with SPIR-V 1.6 the size may be any the device allows
("Varying subgroups are allowed if ... The shader was created from SPIR-V with version number of 1.6 or higher", the
specification, 1.4.357, "Varying Subgroup Size"), so it compares with the range.

**Also required.** No check reads the ruler or the marks: checked only by reading.

**Write** the legend.

@mine

@seen Still the night, and still no check of the picture: nothing dispatches the shader until Step 14.

## Step 14 · A frame: the dispatch, and the sky on the target {quick sim=14}

`ExecuteIteration`, all of it now: the sky painted, then blitted over the whole target in place of the clear. The groups
and the blit's corners:

```
uint32_t groupsX = 512 / 64, groupsY = 512 / 64;   // 8 and 8: 8 x 7 tiles, then the legend's row of 8 groups
VkOffset3D skyEnd{512, 512, 1};                    // the blit's source: from (0, 0, 0) to the sky's far corner
VkOffset3D targetEnd{512, 512, 1};                 // its destination: TargetWidth(), TargetHeight(), 1, here the same
```

**The contract.** Before the target is touched: the sky to `GENERAL`, the pipeline, set and `lanes_` bound,
`vkCmdDispatch(8, 8, 1)`, the sky to `TRANSFER_SRC_OPTIMAL`. The target's clear gives way to one blit of the whole sky
over the whole target, `VK_FILTER_NEAREST`.

Each user finds the image in the layout it expects: the shader stores in `GENERAL`, the blit reads its source in
`TRANSFER_SRC_OPTIMAL`. `TransitionImage`'s barrier also makes the blit wait for the shader's stores
([Lesson 26](lesson:26#step-14), Step 14); no run here leaves that barrier out, so this is checked only by reading.

**Also required.** With no clear, the blit must cover every pixel: one left out keeps what `UNDEFINED` left. No run here
blits less, or dispatches fewer groups. Checked only by reading.

**Write** the dispatch and the blit.

@mine

@seen The sky is on the target: the tiles, their glow, the stars, a sparkle and a gold row in each tile, and the legend.
Every tile is framed in red, so the two checks of the edges fail until Step 15.

## Step 15 · The baseline: Lesson 58's tree {think sim=15}

`sparkle.comp` again: each tile also finds its brightest star [Lesson 58](lesson:58#step-2)'s way, a tree in shared
memory with `max` in place of `+`. Its edge is black where the two answers are equal, red where they differ. The
brightest star of tile (3, 2), followed through the tree (`lane` is where its value sits):

```
uint32_t lane = 47;                                // the star's place: tree[47] holds 0.803
lane = lane % 32;                                  // 15: stride 32: lane 15 keeps the larger of tree[15] and tree[47]
lane = lane % 16;                                  // 15: stride 16: lane 15 is below it, keeps its value
lane = lane % 8;                                   // 7: stride 8
lane = lane % 4;                                   // 3: stride 4
lane = lane % 2;                                   // 1: stride 2
lane = lane % 1;                                   // 0: stride 1: tree[0] is 0.803, the subgroups' answer
```

**The contract.** After the vote, every lane writes `b` into a second shared array `tree` at its place; `barrier()`;
rounds of strides 32 to 1, each keeping the `max` and ending with `barrier()` outside its `if`. A tile agrees when
`tree[0] == brightest`.

The two answers are the same 64 floats compared by `max`, so they agree bit for bit: the largest of a set does not
depend on the order it is found in. That is what makes `==` safe here.

@byhand
Q: The tree starts at stride 16. Where does the star's value go?
A: Nowhere: lanes 32 to 63 are never compared, and it sits in lane 47. Tile (3, 2) disagrees, and both edge checks fail (run r02).
Q: The tree adds, as Lesson 58's sum did?
A: `tree[0]` is the tile's sum, not its largest: every tile disagrees, 5 of 7 (run r03).
Q: No `barrier()` in the rounds?
A: Rounds read entries before the round before has written them: the tiles disagree, 5 of 7 (run r01).
Q: The `barrier()` inside the `if`?
A: All seven checks pass here (run r04). It is reached by some lanes only, which Lesson 57, Step 3's rule forbids, so Vulkan promises nothing: checked only by reading.

**Also required.** The [[barrier]] after the first writes: run a12 takes out every `barrier()` (stage 3 stops), and
no run takes out this one alone. Checked only by reading.

**Write** the tree.

@nudge
[Lesson 58](lesson:58#step-12), Step 12 wrote this loop for keys. What replaces its local index, and its first stride?

@nudge
Which line must every lane reach in every round, whatever the `if` decided?

@mine

@seen

## Step 16 · App B: the app, and the background {quick sim=16}

App B's first form, as App A's at Step 9: `main.cpp`, `Heatmap.hpp`, `Heatmap.cpp`, the class `Apps::Heatmap`. Each
frame clears the target to the background, `0E1018`:

```
Colour background = Colour::FromHex(0x0E1018);     // r 0.055, g 0.063, b 0.094: stored as 14, 16, 24
```

**The contract.** `Setup` makes a device with compute operations. Each frame clears the target to `0E1018`, leaves it
in `FinalLayout()`, and submits once.

The target is `UNORM`, which stores the clear's numbers as they are. Step 22 clears an `_SRGB` image instead, and the
colour must then be decoded first.

**Write** `main.cpp`, `Heatmap.hpp` and `Heatmap.cpp`.

@mine

@seen Stopped at stage 3: the spec names `Shaders/occupancy.comp`, which Step 19 writes.

## Step 17 · Two images: 4 samples, and 1 {think sim=17}

A step of `Setup`, `"images"`: two images of the target's size, one of 4 samples a pixel, drawn into, and one of 1,
resolved into and copied onto the target. Their format is the target's twin in `_SRGB`, which stores light with the
sRGB curve on every write ([Lesson 46](lesson:46#step-5), Step 5). The format, and the count of samples on the course's
GPU:

```
VkFormat format = VK_FORMAT_R8G8B8A8_SRGB;         // the twin of the target's R8G8B8A8_UNORM: the same 4 bytes
std::array<VkFormat, 1> formats{format};
auto chosen = ChooseSampleCount(gpu, formats, VK_SAMPLE_COUNT_4_BIT);   // VK_SAMPLE_COUNT_4_BIT: lavapipe allows 4
```

`ChooseSampleCount` ([Lesson 45](lesson:45#step-13), Step 13) asks what the format allows as a colour attachment and
returns the highest count up to the one wanted. The picture reaches the target by `vkCmdCopyImage`, which copies bytes
as they are. A copy needs formats of the same size (`VUID-vkCmdCopyImage-srcImage-01548`). The twin keeps the byte
order too: `R8G8B8A8_SRGB` onto a `B8G8R8A8_UNORM` window's image would swap red and blue, `B8G8R8A8_SRGB` does not.
No run here copies between the two byte orders: checked only by reading.

@figure samples

**The contract.** `"images"` sets `format_` to the twin of `TargetFormat()` (any format but the two `UNORM`s is refused,
`NotSupported`) and `samples_` to `ChooseSampleCount`'s answer, refusing anything but 4, and logs `drawing with 4
samples a pixel`. Then the two images, as the README gives their usages.

@byhand
Q: The images `UNORM`, not `_SRGB`. What happens to the light the shader writes?
A: It is stored without the curve: everything is too dark, and all seven checks fail (run g02).
Q: Drawn with 1 sample, straight into the resolved image?
A: Pixel (46, 18)'s one sample is at its middle, on the diamond's edge; this GPU counts it outside, so the pixel is the background, 14, 16, 24, and only the edge's check fails (run m01).
Q: Why may the 4-sample image be transient?
A: Its samples are drawn and resolved in one rendering, and nothing reads them again ([Lesson 45](lesson:45#step-6), Step 6).

**Also required.** The two images have the same format (`VUID-VkRenderingAttachmentInfo-imageView-06865`) and the
usages above; the refusals of a format and of a count never run here. Checked only by reading.

**Write** `SrgbTwin`, `MakeImages` and the step.

@details Need a reminder? std::array and std::span
`std::array<VkFormat, 1> formats{format}` is a fixed-size array of one element, which knows its size. A function that
takes `std::span<const VkFormat>` accepts it as it is: a span is a [[view]] of elements laid out one after another, a
pointer and a count, and copies nothing.
@end

@nudge
`switch` on the format: which two cases, and what does every other format give?

@nudge
`ChooseSampleCount` returns a `Result`. `MoveInto(samples_)` keeps its value: what do you return when it failed?

@mine

@seen Still stage 3.

## Step 18 · The counts, the ramp in light, and the set {quick sim=18}

Two more steps of `Setup`. `"counts"` decodes the ramp's five stops from sRGB bytes to light, for the fragment shader's
push constants, and makes the counts' buffer. `"set"` makes one storage buffer at binding 0 for the compute and the
vertex stages. The second stop, decoded ([Lesson 46](lesson:46#step-4), Step 4: decode, mix, encode):

```
Colour stop = Colour::FromHex(0x5E2A7E);           // the second stop: 94, 42, 126 over 255
float r = SrgbToLinear(stop.r);                    // 0.112: the light that red byte stands for
size_t ramp = sizeof(Heatmap::Ramp);               // 80: five glm::vec4, one every 16 bytes
VkDeviceSize counts = 56 * sizeof(uint32_t);       // 224: one count a tile, 8 x 7 tiles
```

**The contract.** `"counts"` fills `ramp_.stops` with the README's five stops, each channel through `SrgbToLinear`,
then makes the buffer of 56 counts, storage and transfer destination. `"set"` makes one set of that buffer at binding 0,
for the compute and the vertex stages.

The counts are the GPU's own work: set to 0 each frame by `vkCmdFillBuffer` (Step 20), which needs transfer-destination
usage (`VUID-vkCmdFillBuffer-dstBuffer-00029`). The counting shader adds to them; the vertex shader reads them.

**Also required.** `Ramp` matches the fragment shader's `vec4 stops[5]`; both stages are in the binding's flags. No run
here changes either. Checked only by reading.

**Write** `Ramp`, `Linear`, `MakeCounts`, `MakeSet` and the two steps.

@mine

@seen Still stage 3.

## Step 19 · Counting, one atomic a subgroup {think sim=19}

`Source/Shaders/occupancy.comp`, new, and a step of `Setup`, `"counting"`, that builds its pipeline; plus the option
`--seed`. One lane a cell of the 512 by 448 field, in groups of 8 by 8. `Hash` and `Chance` are the README's, in whole
numbers only, so the same cells are full on every GPU; the last line counts one tile's full cells on the CPU, as
`renders/counts.py` does. The middle of the first warm spot, and tile 0:

```
uint32_t chance = Chance(120, 140);                // 63488 of 65536: 2048, plus 256 * 240 at the spot's middle
uint32_t low = Hash(120, 140, 62) & 0xFFFF;        // 27577: below the chance, so cell (120, 140) is full
uint32_t tile = (140 / 64) * 8 + 120 / 64;         // 17: the cell's tile, row 2, column 1
uint32_t adds = 64 * 64 / 8;                       // 512: subgroups of 8 in a tile, each adding once, not 4096 cells
uint32_t count0 = CountTile(0);                    // 709: tile 0's full cells, counted here on the CPU
```

**The contract.** Each lane of `occupancy.comp` (its header as the README gives it): `full`, 1 or 0, then
`subgroupAdd` of it. The elected lane `atomicAdd`s that sum to tile (y / 64) × 8 + x / 64. `"counting"` builds its
pipeline with the counts' set layout and 4 bytes of push constants.

A group of 8 by 8 never spans two tiles (64 is a multiple of 8), so each subgroup's cells are all in one tile.

@byhand
Q: `subgroupInclusiveAdd` in place of `subgroupAdd`?
A: The elected lane, the first, holds only its own value: every count is about an eighth, and both counts' checks fail with the edge's (run b01).
Q: The counts never set to 0?
A: Frame 2's counts include frame 1's, about twice: both counts and the edge fail (run b02; `RunApps` runs 2 frames).
Q: Every lane adds its subgroup's count?
A: Stage 3 stops: "One lane of each subgroup adds its subgroup's count" looks for `OpGroupNonUniformElect` (run b03).
Q: `+=`, not `atomicAdd`?
A: Stage 3 stops: "The counts are added to atomically" looks for `OpAtomicIAdd` (run b04).

**Also required.** Without `subgroupAdd`, stage 3 stops: its check looks for `OpGroupNonUniformIAdd` (run b05).

**Write** `occupancy.comp`, `MakeCounting`, the step and the option.

@nudge
`gl_GlobalInvocationID.xy` is a `uvec2`. What does `ivec2(...)` of it give, and why does `Chance` want `int`s?

@nudge
Which value does every lane hold after `subgroupAdd`, and which lane may add it?

@mine

@seen The shader passes stage 3, and the app runs its 2 frames. Nothing dispatches it yet: the picture is the background
alone, and its check passes.

## Step 20 · Counting, in the frame {quick sim=20}

`ExecuteIteration`: the counting before anything else. The groups:

```
uint32_t groupsX = 512 / 8, groupsY = 448 / 8;     // 64 and 56: the field, exactly, in groups of 8 x 8
```

**The contract.** First in the frame:

- the counts filled with 0;
- a barrier from the fill to the compute shader's storage reads and writes;
- the counting bound and `vkCmdDispatch(64, 56, 1)`;
- a barrier from its storage writes to the vertex shader's storage reads.

A fill is a clear command: its stage is `VK_PIPELINE_STAGE_2_CLEAR_BIT`, its access a transfer write
(`RecordMemoryBarrier`, [Lesson 26](lesson:26#step-25), Step 25).

@byhand
Q: No barrier between the fill and the dispatch?
A: Stage 4: layer 1.4.357 reports "vkCmdDispatch(): READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer [...][counts], which was previously written by vkCmdFillBuffer." (run b06).
Q: No barrier between the dispatch and the draw?
A: Stage 4: "vkCmdDraw(): READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_VERTEX_BIT reads VkBuffer [...][counts], which was previously written by vkCmdFillBuffer." The layer names the fill, whose write the first barrier made visible to the compute stage only; either way the vertex shader needs this barrier (run b07).

**Write** the counting in the frame.

@mine

@seen As at Step 19: the background alone. The counts are made, and drawn from Step 22.

## Step 21 · The diamonds' shaders, and their pipeline {think sim=21}

`Source/Shaders/heat.vert` and `Source/Shaders/heat.frag`, new, and a step of `Setup`, `"drawing"`. No vertex buffer:
the vertex shader makes every corner from `gl_VertexIndex` and `gl_InstanceIndex`. Instance i below 56 is tile i's
diamond; instance 56 is the ramp's bar. Tile 0's diamond, and the ramp at its count:

```
float cx = 0 % 8 * 64 + 32, cy = 0 / 8 * 64 + 32;  // (32, 32): tile 0's centre, in pixels of the 512 x 512 picture
float top = cy - 28;                               // 4: its first corner (32, 4); clip y = 4 / 256 - 1 = -0.984
float t = 709.0f / 4096.0f;                        // 0.173: tile 0's count over 4096
float x = std::clamp(t, 0.0f, 1.0f) * 4;           // 0.692: past stop 0, before stop 1
int piece = std::min(int(x), 3);                   // 0: mix stops 0 and 1 by 0.692, in light
float area = -0.5f * (0 * 0 - 28 * -28 + 28 * 28 - 0 * 0 + 0 * -28 - 0 * 28);   // -784: a back face
```

`area` is Vulkan's formula for a triangle's area on the screen, y down, applied to the diamond's first triangle,
(0, -28), (28, 0), (0, 28) from its centre. Negative is clockwise: a back face, which the pipeline builder culls by
default ([Lesson 21](lesson:21#step-12), Step 12; `SetCullMode` is Step 17's).

**The contract.** `heat.vert` places instance i below 56 on tile i's diamond and instance 56 on the bar, with `t` and
`gl_Position` as the README gives them; `heat.frag` mixes the two stops around `t` in light. `"drawing"` builds the
pipeline: both shaders, `format_`, `samples_`, no culling, the set layout, `sizeof(Ramp)` for the fragment stage.

@byhand
Q: The builder's default culling left on?
A: Every triangle is a back face: nothing is drawn, the picture is the background, and all but the background's check fail (run m04).
Q: The pipeline of 1 sample with the image of 4?
A: Stage 4: at the draw, layer 1.4.357 reports that the image's sample count, 4, "does not match" the pipeline's (run m02).
Q: The bar's column 144: which `t`, and which colour?
A: At the pixel's middle, (144.5 - 32.5) / 448 = 0.25: exactly the second stop, 94, 42, 126.
Q: Why at most 3?
A: At t = 1, `int(4.0)` is 4, and `stops[5]` is past the last stop. No checked pixel has t = 1: checked only by reading.

**Write** `heat.vert`, `heat.frag`, `MakeDrawing` and the step.

@nudge
`const vec2 kDiamond[6] = vec2[6](...)` is a constant array in GLSL. Which index picks the corner?

@nudge
The stops are light. Where does the `_SRGB` image's curve come in, and how many times?

@mine

@seen As at Step 20: the pipeline is built, and nothing draws with it yet.

## Step 22 · A frame: the heat map, resolved and copied {think sim=22}

`ExecuteIteration`, all of it now. After the counting, one rendering draws the 57 [[instances]] into the 4-sample image
and resolves it into the 1-sample image as it ends. Then the resolved image is copied onto the target, in place of
Step 16's clear. The clear colour, and pixel (46, 18) on tile 0's edge (the figure of Step 17):

```
float bg = SrgbToLinear(14.0f / 255.0f);           // 0.0044: the background's red as light, the clear value
float back = LinearToSrgb(bg) * 255.0f;            // 14: what the _SRGB image stores for it
float diamond = SrgbToLinear(80.0f / 255.0f);      // 0.080: tile 0's red as light, 80 stored
float edge = LinearToSrgb((diamond + bg) / 2) * 255.0f;   // 58: 2 samples of each, averaged as light, encoded
```

The edge's check reads 53, 28, 75 within 8: it accepts this GPU's 58, 29, 82, and 47, 27, 68 from a GPU that averages
the stored numbers instead (run g05, in By hand).

**The contract.** Both images to `COLOR_ATTACHMENT_OPTIMAL`. One rendering whose attachment is
`MakeResolvingColorAttachment` of the two views ([Lesson 45](lesson:45#step-15), Step 15), cleared to the background
as light, drawing `vkCmdDraw(6, 57, 0, 0)` with the ramp pushed. Then the resolved image copied onto the target.

A copy [[moves]] bytes as they are, so the target receives the encoded bytes. A blit would decode the `_SRGB` source to
light and store light in the `UNORM` target: too dark ([Lesson 46](lesson:46#step-5), Step 5 measured 188 coming out
128).

@byhand
Q: The clear given as the stored bytes, not decoded?
A: The image encodes them again: the background comes out lighter, and its check fails with the edge's (run g04).
Q: The images `UNORM`, and the fragment shader encoding itself?
A: Every stop and count is right; the resolve then averages stored numbers, and pixel (46, 18) is 47, 27, 68, which the check also allows: all seven pass (run g05). Vulkan says an implementation "should convert samples from nonlinear to linear before averaging samples" for sRGB (the specification, 1.4.357, "Render Pass Multisample Resolve Operations"): should, not must.
Q: Nothing decoded and nothing encoded?
A: Every stop is right, and the colours between stops are not: "Between two stops the ramp is mixed in light" reads 218, 102, 76 for 220, 112, 78 (run g03).
Q: The resolve mode `SAMPLE_ZERO`?
A: Stage 4: for a colour format that is not an integer one the layer allows only `NONE` or `AVERAGE` here (run m03).
Q: The two images never [[moved]] to `COLOR_ATTACHMENT_OPTIMAL`?
A: Stage 4: two errors at the submission, one for each image, expecting `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL` "instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED" (run m06).

**Also required.** The resolved image [[moves]] to `TRANSFER_SRC_OPTIMAL` before the copy: without it stage 4 stops, a
layout error and a hazard at the copy (run m05). The edge's check assumes the standard sample [[locations]]
([Lesson 25](lesson:25#step-16), Step 16), which this GPU has; on another GPU 1 or 3 samples may be inside. Checked only
by reading.

**Write** the drawing and the copy in the frame.

@nudge
`VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO}`, then its fields: which four does one attachment need?

@nudge
`VkImageCopy` has `srcSubresource`, `srcOffset`, `dstSubresource`, `dstOffset` and `extent`. Which stay 0?

@mine

@seen

# Run it

## Step 23 · Run it {quick}

```
RunApps.bat 62
```

**Done when** both apps pass all five stages. `RunApps` was run here on Windows, with the course's GPU (lavapipe, whose
subgroups are 8 wide, and 4 wide when asked as in Step 6) and the course's reference framework in place of yours. No GPU
whose subgroups are 16, 32 or 64 wide has run these apps; every check reads something that is the same at any width, and
the 4-wide runs are the measured part of that.

`RunApps.bat 62a window` and `RunApps.bat 62b window` show each app in a window. Here both ran in a window with the
course's reference framework, built with GLFW as that command builds it, and run with `--window`: App A for 1 frame,
App B for 2. The targets were a swapchain's 3 `B8G8R8A8_UNORM` images (so `SrgbTwin` gives App B's images
`B8G8R8A8_SRGB`). FRG's messenger counted 0 validation errors and hazards from validation layer 1.4.357, and each
capture passed its `expected.spec` (`renders/window.out`):

@terminal renders/window.out

Then play: both apps take `--seed`, a new sky and a new field. And look at App A's gold rows on your own GPU: they are
its subgroups.

@box At work
Reductions in real shaders are written this way: the subgroup's part in one operation, then one value a subgroup
through shared memory or one atomic a subgroup. The count of subgroups is read, never written in. A vote,
`subgroupAny` or `subgroupAll`, lets a whole subgroup take one branch or skip work together. Testing such code needs a
GPU whose subgroups differ from the one it was written on, or a device that can be asked for another width, as llvmpipe
was here.
@end

# Where this shows up next

- [Lesson 63](lesson:63) is the rest of what a subgroup can do: ballots, shuffles and clustered operations.
