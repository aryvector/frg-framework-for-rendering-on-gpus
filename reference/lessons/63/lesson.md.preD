lesson: 63
title: Ballot, shuffle, clustered
emoji: 🗳️
kind: Shader
time: about three hours: ten minutes of warm-up, forty of reading with measurements, then twelve steps over two apps, each run.

# Warm-up

One fixit from Lesson 62, about ten minutes. A colleague's running totals start again every eighth place: before you
open a hint, say what `subgroupInclusiveAdd` adds up, and what it leaves out.

@fixit 62a

# Before you start

@outcome
Three more things a subgroup does with its values. A ballot: which invocations pass a test, as a mask every invocation
holds, and from its bits, each passing invocation's place among them: a stream compaction, the values that pass packed
in order with no gaps, which is how a GPU makes a list of the objects that survived culling. A clustered sum, over a
few neighbours at a time. And a shuffle, an invocation reading another's value; two of them in a row, a butterfly,
give four invocations the sum of their four values. Then two apps of yours, which `RunApps` checks. App A lays three
circles as a mosaic: each tile is one workgroup, a ballot in each of its subgroups counts the points inside each
circle, and the tile's colour is the count. App B draws a ripple of 64 rings whose widths a butterfly of shuffles
smooths, four at a time, and a prefix sum turns into radii: as made on the left, smoothed on the right. Measured first,
on the course's GPU: what each operation gives in one subgroup, and what each likely mistake in the two apps looks like
to the checks.

**Time:** about three hours: ten minutes of warm-up, forty of reading with measurements, then twelve steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A ballot {background}

`subgroupBallot(condition)` gives every invocation of a subgroup the same mask: bit i set when the invocation at index
i of the subgroup, `gl_SubgroupInvocationID`, had the condition true. Its counts follow: `subgroupBallotBitCount`, how
many bits are set; `subgroupBallotExclusiveBitCount`, how many below this invocation's own; and the inclusive count,
its own as well. Measured in the first subgroup of group 0, Lesson 58's values, for the condition `v == 3` (the
maintainer's measurement, `renders/measure63.cpp`, run by `renders/make.sh`, which printed `renders/make.out`):

@terminal renders/make.out 1-6

The mask is a `uvec4`, 128 bits, because a subgroup may be up to 128 wide; on this GPU only the lowest 8 bits of `.x`
are used, and `.y` is 0.

@figure ballot

## Step 2 · A slot for each value kept {background}

A kept invocation's exclusive count is its slot: the number of kept invocations before it. Places 2 and 5 keep their
value; their slots are 0 and 1, and written at their slots, the kept values are packed in order with no gaps. The
inclusive count is one more for each kept invocation: a running count, not a slot.

A group has several subgroups, so the slot in a subgroup is only part of a place in the group's list. As in Lesson 62,
one invocation of each subgroup writes its subgroup's count, `subgroupBallotBitCount`, into shared memory; after one
[[barrier]], each kept invocation adds the counts of the subgroups before its own. The values kept are the places whose
value is 3, each written as its place plus 1 (so that 0 means nothing), from the group's first column. The order:

@figure compaction

## Step 3 · Measured: a compaction, and its mistakes {background}

The four groups' compactions, compared with the same compaction worked out on the CPU:

@terminal renders/make.out 13-17

Right, every one of the 256 columns agreed. With the inclusive count for the slot, each kept value landed one column
late: column 0 empty, 3 where 6 belongs. Without the counts of the subgroups before, every subgroup wrote from column 0,
and the last one's values, 57, 60 and 63, are what was left there.

Without the [[barrier]], none was wrong, in this run, where Lesson 62, Step 5 measured the same omission giving wrong
sums. What fits both is the order this GPU ran the subgroups in, with nothing to make them wait: one after another,
each to its end (Lesson 62, Step 5: the first subgroup read the totals before the others had written theirs; Lesson
57, Step 4: "A subgroup that reads before the next subgroup has written"). Lesson 62's sum was read by the first
subgroup, before the others wrote, so it went wrong. A compaction reads only the counts of the subgroups before its
own, which in that order are already written, so it came out right. That is an order this GPU happened to run, not one
Vulkan promises: the [[barrier]] is what makes the counts a subgroup reads its group's own, on any GPU.

## Step 4 · A clustered sum {background}

`subgroupClusteredAdd(v, n)` sums `v` over clusters of `n` consecutive invocations of the subgroup, by
`gl_SubgroupInvocationID`, and gives each invocation its cluster's sum. `n` must be a constant, a power of 2; and, in
the SPIR-V specification's words as rust-gpu's documentation of the instruction quotes them, "If ClusterSize is greater
than the size of the group, executing this instruction results in undefined behavior" (the Khronos text itself could
not be reached here to check):

@terminal renders/make.out 7-9

Clusters of 4 summed places 0 to 3 to 7, and 4 to 7 to 8; clusters of 8 are the whole subgroup here, 15, which is
`subgroupAdd`. On a GPU of 4-wide subgroups, clusters of 8 would be undefined.

## Step 5 · A shuffle {background}

`subgroupShuffleXor(v, m)` gives each invocation the `v` of the invocation whose `gl_SubgroupInvocationID` is its own
XOR `m`: with 1, pairs swap; with 2, each reads two places away, in blocks of 4; with 4, four places away:

@terminal renders/make.out 10-12

@figure clusters


Two shuffles in a row make a sum. After `v + subgroupShuffleXor(v, 1)`, each invocation holds its pair's sum: places 0
to 3 hold 3, 3, 4, 4 (line 2's values plus line 10's). Shuffle that sum by 2 and add, and each holds the sum of its
four: 3 + 4 = 7 for places 0 to 3, and 8 for places 4 to 7, what `subgroupClusteredAdd(v, 4)` gave on line 8. The
pattern is called a butterfly, from the shape of its arrows. Drawn for App B's first four rings (Step 6), whose widths
are 11, 16, 17 and 13:

@figure butterfly

Why write by hand what one call does? A device reports the two as separate abilities: in the specification's words
(Vulkan-Docs 1.4.357, `VkSubgroupFeatureFlagBits`), `VK_SUBGROUP_FEATURE_SHUFFLE_BIT` "specifies the device will accept SPIR-V shader modules containing the
GroupNonUniformShuffle capability", and `VK_SUBGROUP_FEATURE_CLUSTERED_BIT` the same for the clustered capability. A
butterfly runs where shuffles do. And each arrow is one value read from one other invocation: the shuffle, seen
working. Both exchanges stay inside the four: XOR 1 and XOR 2 change only the two lowest bits of an invocation's index,
so a subgroup of 4 or more holds every partner. Vulkan promises 4 or more to a device with [[quad]] operations, or with
subgroup uniform control flow enabled: `subgroupSize` "must be greater than or equal to 4" if `supportedOperations`
includes `VK_SUBGROUP_FEATURE_QUAD_BIT` or `shaderSubgroupUniformControlFlow` is enabled (Vulkan-Docs
1.4.357, `VkPhysicalDeviceSubgroupProperties`); to any other, only that it "is at least 1". So App B asks the size before it
relies on it.

## Step 6 · What the two apps draw {background}

**App A, a ballot mosaic.** The target, 512 by 512, is 32 by 32 tiles of 16 by 16 pixels. A tile is one workgroup of
8 by 8 invocations; each owns a block of 2 by 2 pixels and tests one point, the middle of its block, against three
circles of radius 150, red, green and blue, whose centres are 80 pixels from the middle and turn 20 degrees a frame.
A tile's red is the number of its 64 points inside the red circle, over 64; its green and blue the same for the other
two. Where circles overlap, their colours add: yellow, cyan, magenta, and white where all three meet.

Counting is a ballot's work: each invocation's "my point is inside", one mask for the subgroup, its bits counted
(Step 1). But a ballot reaches only its own subgroup, and on this GPU a tile of 64 is 8 subgroups: App A logs
"subgroups of 8: 8 in a tile of 64". So the subgroups' counts go through shared memory, as Step 2's did: one
invocation of each writes its subgroup's counts at its subgroup's index, every invocation waits at one [[barrier]],
and every invocation adds up the entries. That is [Lesson 57](lesson:57)'s shared memory, for what a subgroup cannot
reach. One of the checked tiles, (12, 29), against the green circle in the captured frame:

@figure tile

Which invocations share a subgroup is the GPU's to choose. Measured here with a mistake of Step 7's table, run a05,
where each block shows its own subgroup's count instead of the tile's (`renders/rows.sh`): each row of the tile is one
subgroup, and with subgroups of 4 (Step 7), each half row (`renders/rows.out`, lines 10 to 18).

@terminal renders/rows.out 1-9

The circles reach the shader with no buffer: 48 bytes of push constants, recorded into each frame's command buffer,
so that each frame has its own circles. And the mosaic image reaches it with no descriptor set: a push descriptor,
recorded the same way. Both are [Lesson 32](lesson:32)'s: what a shader reads, put in the command buffer itself.
`RunApps` captures frame 3, where the circles have turned 60 degrees: a frame that pushes frame 0's circles is wrong
there. The whole picture, on the CPU (`renders/model63a.py`, which the maintainer wrote to work out every count a
check expects), equals the capture at every one of its 262144 pixels:

@terminal renders/models.out 1-3

**App B, a shuffle ripple.** 64 rings around the middle of the target, ring 0 at the centre, as on water after a stone.
Ring i is `10 + swell + jitter` pixels wide: the swell, `round(4 sin(2π i / 16))`, rises and falls every 16 rings, and
the jitter, -4 to 4, comes from a hash of the ring and a seed. Smoothed, each ring's width becomes the mean of its four,
by Step 5's butterfly. Each ring's inner radius is the sum of the widths inside it, an exclusive prefix sum: 64 rings
are 8 subgroups here, so the sum goes through shared memory, in [Lesson 58](lesson:58)'s rounds. Widths and radii are
kept in quarter pixels, so every sum is a whole number and exact: a width as made is 4 times its pixels, and the sum of
a [[quad]]'s four pixel widths is their mean in quarter pixels.

@figure rings

A fragment shader draws the rings, on one triangle that covers the whole target, a graphics pipeline from
[Lesson 21](lesson:21)'s builder: each pixel finds the ring its distance from the centre falls in, left of the centre
as made and right of it smoothed, and is a crest in the middle of its ring, a trough at its edges. Where the halves
meet, every fourth ring lines up. On the CPU (`renders/model63b.py`), the picture is the capture to within one level
of 255 at every pixel, the rest being the rounding of a cosine:

@terminal renders/models.out 4-9

## Step 7 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; what
`RunApps` said is in `renders/appvariants.out`, without the "Why this matters" and "Hint" paragraphs under each failed
check, and without blank lines; runs a17 and b17 were made again on 22 November, `renders/fence_now.sh`, because the
framework's frame loop of 13 November added a second error to each, at `vkResetFences`, which today's framework no
longer gives: `renders/fence_now.out`). Stage 4 ran under validation layer 1.4.357, on lavapipe (llvmpipe, a software GPU;
Vulkan 1.4.318): run a15's message names `VkPhysicalDeviceVulkan14Features`, a structure of Vulkan 1.4, which layer 1.3.275 does not know. The
framework's own messenger logs each report and lets the call go on, so a run with a report still draws its frames, and
`RunApps` stops at stage 4 when the run ends with errors. App A has 6 checks of the picture, App B 6:

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 63 | each count from `subgroupBallotExclusiveBitCount` | stage 5, 0 of 6 | all six: every tile black |
| a02 | 63 | each count from `subgroupBallotInclusiveBitCount` | stage 5, 1 of 6 | all but the one hit |
| a03 | 63 | the hits counted with `subgroupAdd`, no ballot | stage 3 | "The hits are counted with a ballot", "The ballot's bits are counted" |
| a04 | 63 | `bitCount` of the mask's `.x` only | stage 3 | "The ballot's bits are counted" |
| a05 | 57 | each block coloured by its own subgroup's count | stage 5, 0 of 6 | all six: a full tile 32 of 255 |
| a06 | 57 | no [[barrier]] | stage 3 | "The subgroups' counts are shared with a [[barrier]]" |
| a06, picture | 57 | the same, with stage 3's [[barrier]] check left out of the spec | stage 5, 1 of 6 | all but the white tile |
| a07 | 57 | all 64 entries added, not `gl_NumSubgroups` | passes, 6 of 6 | none: below |
| a08 | 57 | each count written at `gl_SubgroupInvocationID` | stage 5, 1 of 6 | all but the one hit |
| a09 | 57 | the [[barrier]] inside `if (subgroupElect())` | passes, 6 of 6 | none: below |
| a10 | 32 | the C++ `Circle` without its padding | stage 4 | a validation error at `vkCreateComputePipelines` |
| a11 | 32 | frame 0's circles pushed every frame | stage 5, 1 of 6 | all but the white tile |
| a12 | 32 | a push range of 16 bytes | stage 4 | validation errors at the pipeline and at each push |
| a13 | 32 | no `vkCmdPushConstants` | stage 4 | a validation error at each dispatch |
| a14 | 32 | the set layout made without the push flag | stage 4 | validation errors at each push and each dispatch |
| a15 | 32 | the device made without `VK_KHR_push_descriptor` | stage 4 | a validation error, and the push refused: exit code 1 |
| a16 | 63 | the groups counted for 8 x 8 pixels: 64 x 64 | passes, 6 of 6 | none: below |
| a17 | 26 | the mosaic never [[moved]] to `GENERAL` | stage 4 | a validation error at the submission |
| a18 | 26 | the mosaic blitted from `GENERAL` | stage 4 | validation errors and a synchronisation hazard at the blit |
| b01 | 63 | the second shuffle of the width, not the pair's sum | stage 5, 2 of 6 | the smoothing's three, the far corner |
| b02 | 63 | both shuffles by 1 | stage 5, 3 of 6 | the smoothing's two, the far corner |
| b03 | 63 | no shuffles | stage 3 | "The widths are smoothed with shuffles" |
| b04 | 58 | the inclusive sum for the inner radius | stage 5, 1 of 6 | all but the seam's |
| b05 | 58 | no [[barrier]] between a round's reads and its writes | stage 5, 1 of 6 | all but the first ring's |
| b06 | 58 | five rounds, not six | stage 5, 5 of 6 | the far corner |
| b07 | 58 | no [[barrier]] in the prefix sum | stage 3 | "The prefix sum's rounds wait at a [[barrier]]" |
| b07, picture | 58 | the same, with that check left out of the spec | stage 5, 1 of 6 | all but the first ring's |
| b13 | 58 | no [[barrier]] before round 1 | passes, 6 of 6 | none: below |
| b08 | 62 | the ring from `gl_LocalInvocationIndex` | passes, 6 of 6 | none: below |
| b09 | 21 | the triangle's corners at -1 and 1 | stage 5, 2 of 6 | the four right of the centre |
| b10 | 21 | the corners clockwise | stage 5, 0 of 6 | all six: nothing drawn |
| b11 | 21 | the pipeline made for `R8G8B8A8_SRGB` | stage 4 | a validation error at the draw |
| b12 | 26 | no barrier between the dispatch and the draw | stage 4 | a synchronisation hazard at the draw |
| b14 | 30 | the buffer's binding for the compute stage only | stage 4 | a validation error at the draw pipeline |
| b15 | 30 | the set not bound at the graphics bind point | stage 4 | a validation error at the draw |
| b16 | 45 | the attachment stored with `DONT_CARE` | passes, 6 of 6 | none: below |
| b17 | 26 | the target never [[moved]] to `COLOR_ATTACHMENT_OPTIMAL` | stage 4 | a validation error at the submission |
| b18 | 26 | the target left in `COLOR_ATTACHMENT_OPTIMAL` | stage 4 | a validation error at the submission |
| b19 | 21 | no viewport, no scissor | stage 4 | validation errors at the draw |

The lessons are those each mistake belongs to: this lesson's (63), and the older ones the apps use. The images'
layouts and b12's barrier are Lesson 26's ([Lesson 26](lesson:26#step-14), Steps 14 and 25), which both apps need;
b14 and b15 are the set's (Lessons 30 and 31), b16 the attachment's store (Lesson 45, Step 15), and b08 Lesson 62's
place.

Every check of both apps fails for at least one mistake aimed at it, and each older lesson's mistakes are caught: by a
check of the picture, by stage 3, or at stage 4, where every push done wrong (a10, a12 to a15), every layout done wrong (a17, a18, b17,
b18), the set's mistakes (b14, b15), the missing viewport (b19) and the pipeline made for the wrong format (b11) stop.
Six runs pass, and each is a mistake all the same, or a cost:

- **a07**: entries 8 to 63 of the shared array were never written, and added nothing here. Shared memory "starts with
  whatever was there" (Lesson 57, Step 5): on another run, or another GPU, they may hold another group's counts.
- **a09**: a [[barrier]] that only one invocation of each subgroup reaches, in divergent control flow, is undefined
  behaviour (Lesson 57, Step 3). This GPU ran it right; another may hang the group, or let a subgroup read a count not
  yet written.
- **b13**: without the [[barrier]] before round 1, a read of round 1 and another invocation's first write of the same
  entry have nothing ordering them: a data race (Lesson 58, Step 6), which this GPU's order hides, as Lesson 58, Step 4
  measured for its own prefix sum.
- **b08**: the local index and the place agree on this GPU (Lesson 62, Step 2), which Vulkan does not promise.
- **b16**: an attachment stored with `DONT_CARE` has undefined contents after the rendering (Lesson 45, Step 15);
  this GPU kept them.
- **a16**: 64 by 64 groups for 32 by 32 tiles: the groups past the image store nothing (Step 10's `inside`), so the
  picture is right, at four times the groups.

All six are checked only by reading them. Without the [[barrier]] at all, the picture shows it here (a06 and b07,
picture), but stage 3 stops you first. Both apps were also run at a second subgroup size: llvmpipe with 128-bit
vectors (`LP_NATIVE_VECTOR_WIDTH=128`, and Mesa's shader cache off, so that no shader compiled for 8-wide subgroups is
reused) has subgroups of 4. Each app logged the size, and both passed every check:

@terminal renders/appvariants.out 19-38

That the shaders really ran 4 wide, and not just the device's report, shows in run a05 at that size: a full tile, each
block coloured by its own subgroup's count, is 16 of 255 there, 4 of 64, where 8 wide it is 32 (`renders/appvariants.out`,
lines 692 to 718; `renders/rows.out`). Subgroups of 16 to 128, which other GPUs have, could not be tried here.

# Part 2 · Where the code goes

## Step 8 · Two apps, four and six files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/63a/Source/` (new) | `main.cpp`, `Mosaic.hpp`, `Mosaic.cpp`, `Shaders/mosaic.comp` | 9 to 14 |
| `Apps/63b/Source/` (new) | `main.cpp`, `Ripple.hpp`, `Ripple.cpp`, `Shaders/ripple.comp`, `Shaders/ripple.vert`, `Shaders/ripple.frag` | 15 to 20 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21), as Lesson 56's two are: `Setup` makes what every frame
uses, `ExecuteIteration` records and submits one frame, and `main.cpp` runs the class. Each app also uses two older
lessons, where it needs them:

- App A uses [Lesson 57](lesson:57) (shared memory and a [[barrier]]: the tile's subgroups add up their counts) and
  [Lesson 32](lesson:32) (a push descriptor for the mosaic, push constants for the circles: what the shader reads, in
  the command buffer).
- App B uses [Lesson 58](lesson:58) (a prefix sum in shared memory, in rounds: the radii) and [Lesson 21](lesson:21)
  (the graphics pipeline builder: one triangle over the target, drawn into it).

`RunApps 63` runs both apps, App A and then App B, each through the five stages of [Lesson 56](lesson:56#step-6),
Step 6; `RunApps 63a` runs only App A. Stage 3 checks the shader the spec's `shader` line names: App A's
`mosaic.comp`, App B's `ripple.comp`. Run `RunApps.bat 63a` (Linux: `./RunApps.sh 63a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, and a GPU that can take a ballot {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Mosaic.hpp` and `Mosaic.cpp`, the class
`Apps::Mosaic`. `Setup` makes the device, with a queue family that can also dispatch compute work and the extension
`VK_KHR_push_descriptor`, then asks the GPU whether its subgroups can take a ballot: if not, it refuses with
`NotSupported` and a sentence; if so, it logs the subgroup size and how many subgroups a tile of 64 holds. Each frame,
for now, clears the target to black and leaves it in the layout the framework expects; the mosaic replaces the clear
at Step 14. A device that cannot be made, or a submission that fails, comes back as an error, which the framework logs
before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and the
   frame loop ([Lesson 37](lesson:37), Steps 11 to 21); an app says what it makes and what a frame does. `main.cpp`
   hands the class to `FRG::Framework::Run`, as Lesson 56's apps do ([Lesson 56](lesson:56#step-8), Step 8).
2. **Setup as named steps.** `RunSteps` (Lesson 37, Step 11) runs a list of named steps in order, stops at the first
   failure and logs which one failed and why. The first is `CreateDevice`, given a `DeviceFeatureSet`
   ([Lesson 06](lesson:6#step-16), Step 16): `ComputeOperations()` for the compute shader, and
   `RequireExtension()` of `VK_KHR_push_descriptor`, because Step 13 pushes the image's descriptor, and a push is a
   command of that extension, found only on a device made with it ([Lesson 32](lesson:32#step-5), Step 5). The framework
   then chooses a GPU that has everything the set requires.
3. **Ask before relying on it.** A ballot is an ability the device reports, not one every GPU has: a device "will
   accept SPIR-V shader modules containing the GroupNonUniformBallot capability" only when its `supportedOperations`
   has `VK_SUBGROUP_FEATURE_BALLOT_BIT` (Step 5's source, `VkSubgroupFeatureFlagBits`). `DescribePhysicalDevice`
   ([Lesson 10](lesson:10#step-27), Step 27) returns a `DeviceDescription` of the device's GPU, with its
   `subgroupSize` and its `subgroupOps`, a `SubgroupOps` set; `Contains` ([Lesson 06](lesson:6#step-8), Step 8) says
   whether every bit asked for is in it. Basic and ballot: refused at once, with a sentence, rather than a shader the
   driver may reject later.
4. **Say what the GPU is.** The log line names the subgroup size and 64 over it, the subgroups in one tile: on this
   GPU, "subgroups of 8: 8 in a tile of 64". That number is why Step 11 exists.
5. **A frame that runs.** Until the mosaic is drawn, the frame clears the target: `UNDEFINED` to
   `TRANSFER_DST_OPTIMAL` (`TransitionImage`, [Lesson 26](lesson:26#step-14), Step 14), `vkCmdClearColorImage` to
   black, then `FinalLayout()`, one command buffer, one `Submit`: Lesson 56, Step 8's frame.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Mosaic.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Mosaic`.
2. `Mosaic.hpp`: the class `Mosaic`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the two overrides `Setup` and `ExecuteIteration`, and a private `CheckSubgroups`.
3. `Mosaic.cpp`: in an unnamed namespace the group's side, `kGroup`, 8.
   The constructor passes `"Mosaic"` and a one-line brief to `App`.
4. `Setup`: return `RunSteps` of two steps. `"device"`: a `DeviceFeatureSet`, its `ComputeOperations()`, its
   `RequireExtension()` of `VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME`, then `CreateDevice` given the set, moved in.
   `"subgroups"`: `CheckSubgroups()`.
5. `CheckSubgroups`: `DescribePhysicalDevice` of the device's `PhysicalHandle()`, with no surface. If its
   `subgroupOps` does not `Contains` both `SubgroupOp::Basic` and `SubgroupOp::Ballot`, return `Failed` with
   `ErrorCode::NotSupported` and a sentence. Otherwise log the size and 64 over it at Info, and return `Ok()`.
6. `ExecuteIteration`: begin the frame's command buffer for one submission; move the target from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; clear it to black, alpha 1, over its one level
   and layer; move it to the target's `FinalLayout()`; end; return what `Submit` returns.

@rules
the class `Apps::Mosaic` in `Source/Mosaic.hpp` and `Source/Mosaic.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README names them.
a device with `ComputeOperations()` | the shader is a compute shader: the set asks for a queue family that can also dispatch compute work. The course's GPU has one queue family, which draws, dispatches and copies (vulkaninfo), so no run here can leave it out: checked only by reading it.
the extension `VK_KHR_push_descriptor`, required | `PushDescriptors` refuses on a device made without it: "FeatureUnsupported, logged, when the device has no vkCmdPushDescriptorSetKHR" (`Descriptors/DescriptorCommands.hpp`). Measured: without it, the layer reports the push flag of Step 12's set layout, the first frame's push is refused with that `FeatureUnsupported`, and stage 4 stops (`renders/appvariants.out`, run a15).
the GPU refused with `NotSupported` when its subgroups lack basic or ballot operations | the shader's ballot needs the capability `VK_SUBGROUP_FEATURE_BALLOT_BIT` stands for (Step 5's source). The course's GPU has every subgroup operation, so this is checked only by reading it.
the stand-in: the target cleared, then `FinalLayout()`, one `Submit` | Lesson 56, Step 8's rules, for the same reasons: the target starts every frame in `UNDEFINED`, the framework reads it in `FinalLayout()`, and "ExecuteIteration must Submit exactly once" (`Framework/App.hpp`).

@checks Stage 3 first looks for `Source/Shaders/mosaic.comp`, which Step 10 writes: no check is read until then.

@hint
Lesson 56's `Postcard` files are the shape: change the names, add the extension to the feature set, and add the
second step. `DescribePhysicalDevice` and the `SubgroupOp` values are in `Devices/PhysicalDevice.hpp`; two values
joined with `|` make a `SubgroupOps` set. The trap: `DeviceFeatureSet` cannot be copied, so call its setters first,
then `std::move` it into `CreateDevice`.

@pseudo
main(argc, argv): return Run<Apps::Mosaic>(argc, argv)

Setup: return RunSteps("Setup", {
    "device":    features = DeviceFeatureSet
                 features.ComputeOperations()
                 .RequireExtension(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME)
                 return CreateDevice(move(features))
    "subgroups": return CheckSubgroups() })

CheckSubgroups:
    gpu = DescribePhysicalDevice(Device().PhysicalHandle(), no surface)
    if not gpu.subgroupOps.Contains(Basic | Ballot):
        return Failed(NotSupported, "this GPU's subgroups cannot take ...")
    log "subgroups of " gpu.subgroupSize ": " 64 / size " in a tile of 64"
    return Ok()

ExecuteIteration(frame): begin cb; target UNDEFINED -> TRANSFER_DST
    clear it to black; target -> FinalLayout(); end; return Submit(cb)

@mine

@seen Stopped at stage 3: the spec names `Shaders/mosaic.comp`, which Step 10 writes.

## Step 10 · The shader: a ballot in each subgroup {think}

@job
`Source/Shaders/mosaic.comp`, new: the compute shader, in a first form. One invocation a block of 2 by 2 pixels: it
works out its point, tests it against the three circles of the push constants, and takes three ballots, one a circle,
whose bit counts are its subgroup's three counts. For now it colours its block by those counts over 64; Step 11 makes
them the tile's. Pixels in a tile's first row or column are the grout's colour instead. Its inputs: the mosaic image at
set 0, binding 0, and the circles, pushed.

@idea
1. **One tile, one group.** A group of 8 by 8 invocations covers 16 by 16 pixels, two each way: invocation (x, y) of
   the whole dispatch owns the block whose top-left pixel is (2x, 2y), and its point is the block's middle, the corner
   its four pixels share, (2x + 1, 2y + 1). The points are whole numbers, and so are the centres (Step 13): the test is
   exact, the same on every GPU.
2. **Inside a circle.** The squared distance from the centre, at most the radius squared. Three circles, three tests.
3. **The ballot, everyone.** A ballot gives every invocation of the subgroup the same mask, a bit for each invocation
   whose condition was true (Step 1). It counts only the invocations that reach it ([Lesson 62](lesson:62#step-3), Step
   3), so it is taken by every invocation, before any `if`; an invocation whose block lies outside the image (none, at
   512 by 512) votes `false` instead of leaving.
4. **The count.** `subgroupBallotBitCount` of the mask is the number of bits set: the subgroup's count, the same in all
   its invocations (Step 1, line 4). Not the exclusive or the inclusive count: those are a slot (Step 2), the bits below
   an invocation's own.
5. **The colour.** Red, green and blue are the three counts over 64, so a full tile is 255. Pixels whose x or y is a
   multiple of 16 are grout, (0.16, 0.16, 0.19), the lines between the tiles.

@plan
1. GLSL version 450, the extension `GL_KHR_shader_subgroup_ballot`, required; local size 8 by 8; the mosaic at set 0,
   binding 0, `rgba8`, `writeonly`, an `image2D`.
2. A struct `Circle`: a `vec2` `centre` and a `float` `radius`. A push-constant block of three of them, named `push`.
3. A constant `kGrout`, (0.16, 0.16, 0.19).
4. `main`: the image's size from `imageSize()`; the block's top-left pixel, the global invocation [[id]]'s x and y,
   times 2; the point, that plus 1, in floats; `inside` when the block's x and y are both below the size's.
5. For each circle k: the hit is `inside` and the `dot()` of the point less the centre with itself at most the radius
   squared.
6. The three counts: `subgroupBallotBitCount()` of `subgroupBallot()` of each hit, in a `uvec3`.
7. Until Step 11: the tile's counts are these counts.
8. If not `inside`, return. Otherwise the colour is the counts over 64.0; for each of the block's four pixels,
   `imageStore()` the grout where the pixel's x or y is a multiple of 16, else the colour, alpha 1.

@rules
the file `Source/Shaders/mosaic.comp` | the spec's `shader` line names it for stage 3, and the app loads it by that path (Step 12).
the extension `GL_KHR_shader_subgroup_ballot`, `: require` | the ballot and its counts are its (Step 1).
local size 8 by 8, a block of 2 by 2 pixels each | a tile is 16 by 16 pixels and 64 points: the checks read tiles at (16 tx + 8, 16 ty + 8), and every count they expect is out of 64.
binding 0: `rgba8`, `writeonly`, `image2D`; the push block: three `Circle`s of a `vec2` and a `float` | the push set layout of Step 12 has a storage image at binding 0, the mosaic's format is `R8G8B8A8_UNORM`, and the C++ `Circles` (Step 12) is laid out as this block.
the point: the block's middle, 2 × the global [[id]] + 1 | every count the checks expect was worked out from these points, on the CPU, and equals the capture at every pixel (Step 6).
a hit: `dot(d, d)` at most the radius squared | the same: the edge of a circle belongs to it.
the three ballots taken by every invocation, before any `if`; an invocation outside the image votes `false` | Lesson 62, Step 3: a subgroup operation counts only the invocations that reach it.
each count: `subgroupBallotBitCount` | the subgroup's count. Measured: with `subgroupBallotExclusiveBitCount`, every tile is black, and all six checks of the picture fail (run a01); with the inclusive count, five fail, and the white tile is 32 of 255, 8 of 64 (run a02). The count Step 11 stores is the elected invocation's, the lowest active one of its subgroup: its exclusive count is always 0, and its inclusive count only its own bit.
a ballot, and its bits counted, in the compiled shader | Stage 3's "The ballot's bits are counted" looks for `OpGroupNonUniformBallotBitCount` (the three forms compile to it); "The hits are counted with a ballot" looks for `OpGroupNonUniformBallot`. Measured: counted with `subgroupAdd` instead, stage 3 stops (run a03), before any picture is checked. `subgroupAdd` of 1 for each hit is the same number, so only stage 3 can tell.
the colour: each count over 64, the grout where x or y is a multiple of 16 | a check reads a count n as n × 255 / 64, rounded: 45 is 179.
the return, only after the counts | Step 11 puts a [[barrier]] before it, which every invocation must reach.

@checks Stage 3 now runs: the ballot's two checks pass, and "The subgroups' counts are shared with a [[barrier]]" waits for Step 11.

@hint
`gl_GlobalInvocationID` is a `uvec3`: `ivec2(gl_GlobalInvocationID.xy) * 2` is the block. A `bvec3` holds three hits,
and `uvec3(a, b, c)` three counts; `vec3(counts) / 64.0` is the colour. `subgroupBallot` returns a `uvec4`, which
`subgroupBallotBitCount` takes. The trap: `return` for an invocation outside the image before the ballots.

@pseudo
#version 450, GL_KHR_shader_subgroup_ballot : require
layout: local size 8 x 8
binding 0: rgba8 writeonly image2D mosaic
struct Circle { vec2 centre; float radius; }
push constants: Circle circle[3]          (named push)

main:
    size = imageSize(mosaic); block = ivec2(global id .xy) * 2
    point = vec2(block) + 1.0
    inside = block.x < size.x and block.y < size.y
    for k in 0..2: d = point - push.circle[k].centre
                   hit[k] = inside and dot(d, d) <= radius * radius
    count = (subgroupBallotBitCount(subgroupBallot(hit.x)), ... y, ... z)
    tile = count                                       (until Step 11)
    if not inside: return
    colour = vec3(tile) / 64.0
    for each of the block's 4 pixels p:
        imageStore(mosaic, p, grout if p.x % 16 == 0 or p.y % 16 == 0,
                   else colour; alpha 1)

@mine

@seen Stage 3 runs, and stops at the [[barrier]]'s check, which Step 11 meets: the ballot's two checks pass. The
picture is checked once stage 3 passes.

## Step 11 · The tile's count, through shared memory {think}

@job
`mosaic.comp` again: replace Step 10's stand-in. One invocation of each subgroup writes its subgroup's three counts into
a shared array, at its subgroup's index; every invocation waits at one [[barrier]]; then every invocation adds up the
entries of all the group's subgroups. That sum is the tile's counts, which colour every block of the tile.

@idea
1. **A ballot stops at its subgroup.** No subgroup operation reaches past the subgroup, and on this GPU a tile of 64 is
   8 subgroups (Step 9's log). Step 10's colours are each subgroup's count of its own invocations: at most 8, 32 of 255.
   What a subgroup cannot reach, its group can: shared memory ([Lesson 57](lesson:57#step-1), Step 1).
2. **One entry a subgroup.** An array of 64 `uvec3`s, indexed by `gl_SubgroupID`: a group of 64 has at most 64
   subgroups, of one invocation each, so it is big enough on any GPU.
3. **One writer a subgroup.** `subgroupElect()` is true in one invocation: "Result is true only in the active invocation
   with the lowest [[id]] in the group", in rust-gpu's documentation of `subgroup_elect`, its function for SPIR-V's
   `OpGroupNonUniformElect`. That invocation writes the counts. All of the subgroup's invocations hold
   the same counts, but each writing them would be several writes of one entry with nothing ordering them: a data race
   ([Lesson 58](lesson:58#step-6), Step 6 quotes the definition).
4. **Wait, then read.** Every entry must be written before any is read: `barrier()` (Lesson 57, Step 3), where every
   invocation of the group reaches it, outside any `if`. That is why Step 10's return comes after: an invocation
   outside the image returns only past the [[barrier]].
5. **Only what was written.** Add the entries 0 to `gl_NumSubgroups` less 1. The others were never written this run,
   and shared memory "starts with whatever was there" (Lesson 57, Step 5).

@figure tile

@plan
1. Above `main`: a `shared` array `subgroupHits` of 64 `uvec3`s.
2. In place of Step 10's stand-in: if `subgroupElect()`, write the three counts at the entry `gl_SubgroupID`.
3. Then `barrier()`, outside the `if`.
4. The tile's counts start at 0; for each subgroup s from 0 while below `gl_NumSubgroups`, add its entry.
5. The rest stays: the return outside the image, the colour, the stores.

@rules
a `shared` array of 64 `uvec3`s, one entry a subgroup, at `gl_SubgroupID` | a tile of 64 has at most 64 subgroups. Measured: written at `gl_SubgroupInvocationID`, the elected invocation's index in its subgroup, every subgroup writes entry 0, and the others, never written, added nothing here: a full tile sums to 8 of 64, and five checks fail (run a08).
the counts written inside `if (subgroupElect())` | one write an entry: several invocations writing it with nothing ordering them is a data race, which the specification forbids (Lesson 58, Step 6).
one `barrier()` after that `if`, where every invocation of the group reaches it | every count is written before any is read (Lesson 57, Step 3). Stage 3's "The subgroups' counts are shared with a [[barrier]]" looks for `OpControlBarrier`: without it, `RunApps` stops at stage 3 (run a06); run past stage 3 with that check left out of the spec, five of the six checks of the picture fail, the one-hit tile reading 76 for 4: what fits is an entry read before its subgroup wrote it, still holding an earlier group's count (Lesson 57, Steps 4 and 5) (run a06, picture).
the [[barrier]] outside the `if`, not inside it | inside the `if`, only one invocation of each subgroup reaches it: undefined behaviour, a [[barrier]] in divergent control flow (Lesson 57, Step 3), which this GPU ran right: all six checks pass (Step 7, run a09). Checked only by reading it.
the tile's counts: the sum of entries 0 to `gl_NumSubgroups` less 1 | what one subgroup cannot count, the group adds. Measured: each block coloured by its own subgroup's count instead, a full tile is its own subgroup's 8 of 64, 32 of 255, and all six checks of the picture fail (run a05). All 64 entries added, every check passes: entries 8 to 63, never written, added nothing here (Step 7, run a07). Lesson 57, Step 5's warning still holds: checked only by reading it.
the return only after the [[barrier]] | Lesson 57, Step 3: "behavior is undefined unless all invocations within Execution execute the same dynamic instance of this instruction". At 512 by 512 no invocation is outside the image, so nothing here can see it: checked only by reading it.

@checks

@hint
`shared uvec3 subgroupHits[64];` at the top of the file, beside the push block. `gl_SubgroupID` and `gl_NumSubgroups`
are `uint`s, built in with the ballot's extension. The trap: the [[barrier]] inside the `if` compiles, and on this
GPU the picture still came out right (run a09).

@pseudo
shared uvec3 subgroupHits[64]

in main, in place of: tile = count
    if subgroupElect(): subgroupHits[gl_SubgroupID] = count
    barrier()                                  (after the if: everyone)
    tile = 0
    for s in 0 .. gl_NumSubgroups - 1: tile += subgroupHits[s]

@mine

@seen All five stages run now, and the picture is black: the app does not run the shader yet (Steps 12 and 13), nor put the
mosaic on the target (Step 14), so the target holds Step 9's clear, and every check of the picture fails.

## Step 12 · The mosaic image, and a pipeline that pushes {think}

@job
`Mosaic.hpp` and `Mosaic.cpp`: two more steps of `Setup`, and the C++ side of the push constants. `"mosaic"` makes the
image the shader writes: the target's size, `R8G8B8A8_UNORM`, usable as a storage image and as a blit's source.
`"pipeline"` makes a set layout for pushing (one storage image at binding 0, for the compute stage), counts the
groups, and builds the compute pipeline from `Shaders/mosaic.comp` with that set layout and a push-constant range of 48
bytes. The structs `Circle` and `Circles` are the push block's [[layout]] in C++. Failures come back as they were.

@idea
1. **The mosaic: an image of the app's own.** The target cannot be stored to with `--window`: a swapchain image is
   `B8G8R8A8_UNORM` with no storage usage ([Lesson 56](lesson:56#step-3), Step 3). So the shader writes the mosaic,
   which Step 14 blits onto the target: storage usage for the shader, transfer source for the blit (`ImageBuilder`,
   [Lesson 26](lesson:26)).
2. **A set layout for pushing.** A push set layout is made with
   `VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR` (Lesson 32, Step 6): no pool, no set allocated from it. Its
   descriptors are recorded into the command buffer by each frame (Step 13).
3. **A range for the push constants.** The pipeline [[layout]] says how many bytes may be pushed, and to which stages:
   `AddPushConstantRange` ([Lesson 21](lesson:21#step-20), Step 20) adds one range, here 48 bytes from offset 0, for
   the compute stage. Every device takes at least 128 bytes of push constants, this one 256 (Lesson 32, "Dynamic
   offsets and push constants").
4. **One struct, laid out twice.** The shader's block is three `Circle`s, laid out by std430: a `vec2` at 0, the
   `float` at 8, and the struct aligned as its `vec2`, to 8 bytes, so 12 bytes round up to 16: the second circle starts
   at 16, the third at 32. The C++ `Circle` is a `glm::vec2`, a `float` and a padding `float`: 16 bytes,
   and `Circles` 48. Without the padding, C++ puts the second circle at 12.
5. **The groups.** `DispatchFor` ([Lesson 55](lesson:55#step-9), Step 9) of the target's size, for 16 by 16 pixels a
   group: 32 by 32 tiles at 512. The app logs them.

@plan
1. `Mosaic.hpp`: public structs `Circle` (`centre`, a `glm::vec2`; `radius` and `padding`, `float`s) and `Circles`
   (`circle`, three `Circle`s). Private: `MakeMosaic` and `MakePipeline`; members `mosaic_`, `setLayout_` and
   `pipeline_`, an `std::optional` of `Resources::Image`, `Descriptors::DescriptorSetLayout` and `Pipelines::Pipeline`;
   `groups_`, a `Pipelines::DispatchSize`.
2. `Mosaic.cpp`: beside `kGroup`, `kBlock`, 2. `Setup`: after `"subgroups"`, the steps `"mosaic"` and `"pipeline"`.
3. `MakeMosaic`: `ImageBuilder` with the extent `TargetWidth()` by `TargetHeight()`, `VK_FORMAT_R8G8B8A8_UNORM`, usage
   `VK_IMAGE_USAGE_STORAGE_BIT` and `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`, the name `"mosaic"`; built, moved into `mosaic_`.
4. `MakePipeline`: a `DescriptorSetLayoutBuilder` with one binding, 0, `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`,
   `VK_SHADER_STAGE_COMPUTE_BIT`, and the flag `VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR`; built into
   `setLayout_`; on failure, return it.
5. `groups_` is `DispatchFor` of the target's width, height and 1, for `kGroup` times `kBlock` each way and 1. Log
   them at Info.
6. Return `ComputePipelineBuilder` with `SetShader` of `ShaderPath()` of `"Shaders/mosaic.comp"`,
   `AddDescriptorSetLayout` of the set layout, `AddPushConstantRange` of `VK_SHADER_STAGE_COMPUTE_BIT`, offset 0, the
   size of `Circles`; built, moved into `pipeline_`.

@rules
the mosaic: the target's size, `VK_FORMAT_R8G8B8A8_UNORM`, usage storage and transfer source | the shader stores to it (`VUID-VkWriteDescriptorSet-descriptorType-00339`, Lesson 56, Step 9) and the blit reads it (`VUID-vkCmdBlitImage-srcImage-00219`); `rgba8` in the shader is this format.
the set layout made with `VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR` | only a push set layout's set may be pushed (Lesson 32, Step 5, `VUID-vkCmdPushDescriptorSet-set-00365`, 1.4.357). Measured: without the flag, stage 4 stops: the push names a set layout "which is not a push descriptor set layout", and each dispatch finds set 0 never bound (`VUID-vkCmdDispatch-None-08600`) (run a14).
binding 0, a storage image, for the compute stage | what the shader declares (Step 10). Checked only by reading it: no run here changes the binding.
a push range of `sizeof(Circles)`, 48 bytes, offset 0, for the compute stage | the shader reads bytes 0 to 44 (the third radius ends there, in the layer's words below), and Step 13 pushes all 48. Measured: a range of 16 bytes, stage 4 stops on the same report, "[0, 16]", and on each frame's push (`VUID-vkCmdPushConstants-offset-01795`) (run a12).
`Circle`: `glm::vec2` `centre`, `float` `radius`, `float` `padding`, 16 bytes | std430 steps the shader's array 16 bytes a circle. Measured: without the padding, the layer reports at `vkCreateComputePipelines` the shader's "push constant buffer Block with range [0, 44] which is outside the VkPushConstantRange of [0, 36]"; the run goes on to its end (the framework's messenger lets the call through), and stage 4 stops on that error (run a10).
the groups: `DispatchFor` of the target's size for 16 by 16 pixels | one group a tile: 32 by 32 at 512 by 512, every tile once. Measured: counted for 8 by 8 pixels, 64 by 64 groups, every check passes: the extra groups lie past the image, where no block is `inside`, and store nothing (Step 10); four times the groups for the same picture. Checked only by reading it (run a16).

@checks Nothing new: the pipeline exists, and Step 13 records the frame that uses it.

@hint
`DescriptorSetLayoutBuilder` is in `Descriptors/DescriptorSetLayout.hpp`, `ComputePipelineBuilder` in
`Pipelines/GraphicsPipelineBuilder.hpp`, `DispatchFor` in `Pipelines/Compute.hpp`. A `static_assert` that
`sizeof(Circles)` is 48 keeps the struct honest, if you like. The trap: a struct of a `glm::vec2` and a `float` is 12
bytes in C++ and 16 in the shader's array.

@pseudo
struct Circle  { glm::vec2 centre; float radius; float padding; }  16 bytes
struct Circles { Circle circle[3]; }                                48 bytes

Setup: ... "subgroups", then "mosaic": MakeMosaic(),
           "pipeline": MakePipeline()

MakeMosaic: return ImageBuilder: extent TargetWidth() x TargetHeight(),
    R8G8B8A8_UNORM, usage STORAGE | TRANSFER_SRC, name "mosaic"
    .Build(Device(), Allocator()).MoveInto(mosaic_)

MakePipeline:
    setLayout_ = DescriptorSetLayoutBuilder: AddBinding(0, STORAGE_IMAGE,
        COMPUTE), AddFlags(PUSH_DESCRIPTOR); Build   (on failure: return it)
    groups_ = DispatchFor((width, height, 1), (8 * 2, 8 * 2, 1)); log it
    return ComputePipelineBuilder: SetShader(ShaderPath(
        "Shaders/mosaic.comp")), AddDescriptorSetLayout(setLayout_),
        AddPushConstantRange(COMPUTE, 0, sizeof(Circles))
        .Build(Device()).MoveInto(pipeline_)

@mine

@seen The same black picture: `Setup` builds the pipeline now, but no frame uses it until Step 13.

## Step 13 · The circles pushed, and the dispatch {think}

@job
`Mosaic.hpp` and `Mosaic.cpp`: the app's three options, the circles of a frame, and the first half of the frame.
`--radius` (150), `--spread` (80) and `--spin` (20) are members, declared in the constructor. `CirclesFor` works out
the three circles of frame f: circle k at `spin × f + 120 × k` degrees, clockwise from straight up, `spread` pixels from
the middle of the target, its centre rounded to a whole pixel, radius `radius`. Each frame, before the target is
touched: the mosaic goes to `GENERAL`, the pipeline is bound, the mosaic's view is pushed as set 0, this frame's
circles are pushed as push constants, and the shader is dispatched. A push that fails comes back as its error. The
target still gets Step 9's clear: Step 14 puts the mosaic on it.

@idea
1. **Options are members.** `AddOption` (`Framework/App.hpp`) in the constructor ties `--radius` and the rest to
   members, written before `Setup`: their starting values are the defaults.
2. **A frame's circles.** Each frame turns them `spin` degrees: frame f's angle is `spin × f`, plus 120 for each next
   circle. `x = middle + spread × sin(angle)`, `y = middle - spread × cos(angle)`: angle 0 is straight up, and the
   image's y grows down, so the angle turns clockwise on the screen. Rounded to whole pixels, every test in the shader
   is exact.
3. **Data in the command buffer.** `vkCmdPushConstants` copies the 48 bytes into the command buffer when it is
   recorded: each frame's circles are that frame's own, with no buffer to update and nothing for an earlier frame to be
   still reading (Lesson 32, "Dynamic offsets and push constants"). `RunApps` captures frame 3, turned 60 degrees: a
   frame that pushed frame 0's circles is wrong there.
4. **A descriptor in the command buffer.** `PushDescriptors` (Lesson 32, Step 14) records a `DescriptorWriter`'s
   writes as set 0 of the pipeline's [[layout]]: the mosaic's view, `GENERAL`, a storage image. No pool, no set.
5. **The mosaic in `GENERAL`.** A storage image is written in `GENERAL`; it starts each frame from `UNDEFINED`, as the
   shader writes every pixel (`TransitionImage`, Lesson 26, Step 14).

@plan
1. `Mosaic.hpp`: private `CirclesFor`, given a `uint64_t` frame index, returning `Circles`, `const`; members `radius_`
   (150), `spread_` (80) and `spin_` (20), `float`s.
2. The constructor: `AddOption` of `"radius"`, `"spread"` and `"spin"`, each with a line of help and its member.
3. `CirclesFor`: the middle is half the target's width and height. For k from 0 to 2: the angle in degrees is
   `spin_` times the frame index plus 120 times k, then in radians; the centre is the middle's x plus `spread_` times
   the `sin()`, and the middle's y less `spread_` times the `cos()`, each through `std::round()`; the radius is
   `radius_`.
4. `ExecuteIteration`, after the begin: move the mosaic's `Handle()` from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_GENERAL`; `Bind()` the pipeline.
5. A `DescriptorWriter` with `WriteImage` at 0 of the mosaic's `View()`, no sampler, `VK_IMAGE_LAYOUT_GENERAL`,
   `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`; `PushDescriptors` of the device, the command buffer,
   `VK_PIPELINE_BIND_POINT_COMPUTE`, the pipeline's `Layout()`, set 0 and the writer; if it failed, return it.
6. The circles: `CirclesFor` of the frame's `Index()`; `vkCmdPushConstants` with the pipeline's `Layout()`,
   `VK_SHADER_STAGE_COMPUTE_BIT`, offset 0, the size of `Circles`, the circles.
7. `vkCmdDispatch` with `groups_`. The rest of the frame stays as Step 9 wrote it.

@rules
three options, `--radius`, `--spread`, `--spin`, defaults 150, 80, 20 | the README's; the checks run with the defaults, and other values put the circles, and every checked count, elsewhere.
circle k of frame f at `spin × f + 120 × k` degrees, centre `(w / 2 + spread × sin, h / 2 - spread × cos)`, rounded | the checks expect frame 3's circles: red at (325, 216), green at (256, 336), blue at (187, 216).
the circles worked out for `frame.Index()` and pushed in that frame | Measured: frame 0's circles pushed every frame, frame 3 shows frame 0's circles, and five of the six checks fail (run a11). Never pushed at all, stage 4 stops: at each dispatch the shader "uses push-constant statically but vkCmdPushConstants was not called yet" (`VUID-vkCmdDispatch-None-08601`) (run a13).
the push constants: the pipeline's [[layout]], the compute stage, offset 0, 48 bytes | the range of Step 12, whose runs a10 and a12 measure a range too small.
the mosaic's view pushed as set 0 of the pipeline's [[layout]], `GENERAL`, a storage image, before the dispatch | set 0 is the push set layout's number (`VUID-vkCmdPushDescriptorSet-set-00365`, 1.4.357); the shader stores to the mosaic in `GENERAL`. Checked only by reading it: no run here pushes another set or [[layout]] (a14 measures the set layout made without the push flag).
the mosaic from `UNDEFINED` to `GENERAL` before the dispatch | the layout the shader's descriptor names. Measured: without the move, stage 4 stops: the submission "expects VkImage ... [mosaic] ... to be in layout VK_IMAGE_LAYOUT_GENERAL" (run a17).

@checks Nothing new: the mosaic is drawn each frame, and Step 14 puts it on the target.

@hint
`DescriptorWriter` and `PushDescriptors` are in `Descriptors/DescriptorSetLayout.hpp` and
`Descriptors/DescriptorCommands.hpp`. `std::sin`, `std::cos` and `std::round` do the trigonometry and the rounding.
Degrees to radians: times pi over 180.

@pseudo
CirclesFor(f):
    for k in 0..2: a = (spin_ * f + 120 * k) in radians
        circle[k].centre = (round(w / 2 + spread_ * sin(a)),
                            round(h / 2 - spread_ * cos(a)))
        circle[k].radius = radius_

after begin:
    TransitionImage(cb, mosaic, colour, UNDEFINED -> GENERAL)
    pipeline_.Bind(cb)
    writer.WriteImage(0, mosaic_.View(), no sampler, GENERAL, STORAGE_IMAGE)
    PushDescriptors(Device(), cb, COMPUTE, pipeline_.Layout(), 0, writer)
        (if it failed: return it)
    circles = CirclesFor(frame.Index())
    vkCmdPushConstants(cb, pipeline_.Layout(), COMPUTE, 0, 48, &circles)
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z)
    (then Step 9's target lines, as they are)

@mine

@seen Still black: the shader now runs each frame and writes the mosaic, but the target holds Step 9's clear until
Step 14 puts the mosaic on it.

## Step 14 · The mosaic on the target {think}

@job
`Mosaic.cpp`, the end of the frame: after the dispatch, the mosaic goes to `TRANSFER_SRC_OPTIMAL`; the target's clear
of Step 9 becomes a blit of the whole mosaic over the whole target, at the same size. The target's [[moves]] to
`TRANSFER_DST_OPTIMAL` and to its final layout stay as they are.

@idea
1. **Each user finds the image in the layout it expects.** The shader wrote the mosaic in `GENERAL`; the blit reads it
   in `TRANSFER_SRC_OPTIMAL`; the move between also makes the blit wait for the shader's stores (`TransitionImage`,
   Lesson 26, Step 14).
2. **The blit.** At the same size, `VK_FILTER_NEAREST`, each pixel is copied once, its format converted where the
   target's differs (Lesson 56, Step 3: with `--window`, `B8G8R8A8_UNORM`). It covers the whole target, so the clear is
   no longer needed.

@figure frame_a

@plan
1. After the dispatch: move the mosaic from `VK_IMAGE_LAYOUT_GENERAL` to `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`.
2. The target: keep its move to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; in place of the clear, one `VkImageBlit` of the
   whole mosaic onto the whole target (colour aspect, mip 0, layer 0, one layer; from 0, 0, 0 to width, height, 1 on
   both sides) and `vkCmdBlitImage` with `VK_FILTER_NEAREST`.
3. Then Step 9's last move, the end and the submit, as they are.

@rules
the mosaic from `GENERAL` to `TRANSFER_SRC_OPTIMAL` after the dispatch, before the blit | the blit names that layout for its source, and the move waits for the shader's stores. Measured: without it, stage 4 stops: the blit's source "doesn't match the previous known layout VK_IMAGE_LAYOUT_GENERAL", and a `READ_AFTER_WRITE` hazard: nothing made the blit wait for the shader (run a18).
the blit: the whole mosaic onto the whole target, the same size, `VK_FILTER_NEAREST` | each pixel copied once: the checks read the target where the shader wrote the mosaic. Checked only by reading it: no run here blits another rectangle.

@checks

@hint
`VkImageBlit` has `srcSubresource`, `srcOffsets[2]`, `dstSubresource` and `dstOffsets[2]`: the two offsets of each side
are opposite corners, and the far corner's z is 1. The order of the frame is the figure's, top to bottom.

@pseudo
after the dispatch:
    TransitionImage(cb, mosaic, colour, GENERAL -> TRANSFER_SRC)
    target UNDEFINED -> TRANSFER_DST                         (as it was)
    in place of the clear:
    vkCmdBlitImage(cb, mosaic, TRANSFER_SRC, target, TRANSFER_DST,
                   all of it onto all of it, NEAREST)
    target -> FinalLayout(); end; Submit                     (as it was)

@mine

@seen Every check passes: frame 3's mosaic, the circles turned 60 degrees, red at the upper right, blue at the upper
left, green below; white where all three meet, each colour's edge in tiles of its counts.

## Step 15 · App B: the app, and a rendering {think}

@job
App B's three C++ files, in a first form that runs: `main.cpp`, `Ripple.hpp`, `Ripple.cpp`, the class `Apps::Ripple`.
`Setup` makes the device and asks the GPU about its subgroups: it refuses, with `NotSupported` and a sentence, a GPU
whose subgroups cannot shuffle, or whose compute shaders may get subgroups narrower than 4 or wider than 64; otherwise
it logs the sizes. Each frame draws into the target directly: the target goes to `COLOR_ATTACHMENT_OPTIMAL`, one
rendering clears it to `2E3440` and stores it, and it goes to its final layout.

@idea
1. **The same shape as App A.** One line of `main`, a class derived from `App`, `Setup` as `RunSteps` with the device
   first, a frame that is one command buffer and one `Submit` (Step 9). The device needs `ComputeOperations()` for the
   compute shader; drawing is on by default (`GraphicsOperations`, Lesson 06, Step 16).
2. **Which sizes a shader may get.** The framework compiles shaders for Vulkan 1.3, to SPIR-V 1.6 (Lesson 62, Step 2),
   and for such a module `SubgroupSize` "must be between minSubgroupSize and maxSubgroupSize" (Vulkan-Docs 1.4.357, `SubgroupSize`, for a
   shader that allows varying subgroup sizes; its section "Varying Subgroup Size" counts SPIR-V 1.6 as allowing them).
   Both are in `VkPhysicalDeviceSubgroupSizeControlProperties`, chained behind `VkPhysicalDeviceProperties2` for
   `vkGetPhysicalDeviceProperties2`.
3. **Too narrow, too wide.** The smoothing exchanges values within fours (Step 5): a subgroup narrower than 4 would
   not hold a [[quad]]. The ring of an invocation is its place, which Vulkan promises only when the subgroups are full,
   and a group of 64 holds full subgroups only when their size divides 64 (Lesson 62, Step 2): at 128 it would not.
   The operations are asked as App A asks them (Step 9): basic and shuffle.
4. **Drawing straight into the target.** A fragment shader writes through a colour attachment, which every target has:
   the offscreen image is made "usable as a colour attachment" (`Framework/App.hpp`, `CreateDevice`), and a swapchain's
   description starts with the colour attachment usage (`Presentation/Swapchain.hpp`, `SwapchainDesc`), to which
   [Lesson 37](lesson:37#step-16), Step 16 adds the two transfer usages. So App B needs no image of its own and no
   blit, and with `--window` its pipeline's format is the swapchain's, `TargetFormat()`.
5. **A rendering.** `vkCmdBeginRendering` names the attachment: the target's `View()`, in `COLOR_ATTACHMENT_OPTIMAL`,
   cleared when the rendering begins (`VK_ATTACHMENT_LOAD_OP_CLEAR`) and kept when it ends
   (`VK_ATTACHMENT_STORE_OP_STORE`), over the target's `Area()`: the same structure Lesson 45 builds for its resolves
   ([Lesson 45](lesson:45#step-15), Step 15). The clear's colour, `2E3440`, is one no pixel of the ripple can be: the
   check of the far corner (Step 16) tells "drawn" from "not drawn" by it.

@plan
1. `main.cpp`, `Ripple.hpp` and `Ripple.cpp` as App A's at Step 9, named `Ripple`: the constructor passes `"Ripple"`
   and a brief; `Setup` has the steps `"device"` (with `ComputeOperations()` only) and `"subgroups"`, which calls
   `CheckSubgroups()`.
2. In the unnamed namespace: `kRings`, 64, and `kTable`, `0x2E3440`.
3. `CheckSubgroups`: `DescribePhysicalDevice` as in Step 9; refuse unless its `subgroupOps` contains
   `SubgroupOp::Basic` and `SubgroupOp::Shuffle`.
4. A `VkPhysicalDeviceSubgroupSizeControlProperties` with its `sType`, as the `pNext` of a
   `VkPhysicalDeviceProperties2` with its own; `vkGetPhysicalDeviceProperties2()` of the device's `PhysicalHandle()`.
5. If its `minSubgroupSize` is below 4, or its `maxSubgroupSize` above `kRings`, return `Failed` with
   `ErrorCode::NotSupported` and a sentence naming the size. Otherwise log the size, the two bounds and 64 over the
   size; return `Ok()`.
6. `ExecuteIteration`: begin; move the target from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`.
7. A `VkRenderingAttachmentInfo`: the target's `View()`, `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`,
   `VK_ATTACHMENT_LOAD_OP_CLEAR`, `VK_ATTACHMENT_STORE_OP_STORE`, the clear colour `Colour::FromHex()` of `kTable`, its `AsClearColor()`. A
   `VkRenderingInfo`: the target's `Area()`, one layer, that one colour attachment.
8. `vkCmdBeginRendering()`, then `vkCmdEndRendering()`; move the target from
   `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL` to its `FinalLayout()`; end; return what `Submit` returns.

@rules
the class `Apps::Ripple` in `Source/Ripple.hpp` and `Source/Ripple.cpp` | the README's names; `RunApps` builds every `.cpp` of `Source/`.
refused unless the subgroups have basic and shuffle operations | `VK_SUBGROUP_FEATURE_SHUFFLE_BIT` is what lets a device accept the shuffle's capability (Step 5). The course's GPU has every operation: checked only by reading it.
refused when `minSubgroupSize` is below 4 or `maxSubgroupSize` above 64 | a [[quad]] must fit in a subgroup, and the place needs full subgroups (Lesson 62, Step 2). The course's GPU reports 8 and 8 (4 and 4 at 128-bit vectors, Step 7): checked only by reading it.
the target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL` before the rendering | a rendering's colour attachment is used in the layout its `imageLayout` names; the framework starts every frame with the target in `UNDEFINED`. Measured: without the move, stage 4 stops: the submission expects the target "to be in layout VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED" (run b17).
cleared to `2E3440` and stored | a clear at the start is what a `LOAD_OP_CLEAR` attachment does; without `STORE` the drawn pixels need not reach the image. The far corner's check (Step 16) expects any colour but this one. Measured: stored with `VK_ATTACHMENT_STORE_OP_DONT_CARE`, every check passes: this GPU kept the drawn pixels anyway. With `DONT_CARE` their contents after the rendering are undefined (Lesson 45, Step 15): checked only by reading it (run b16).
the target left in `FinalLayout()`; one `Submit` | Lesson 56, Step 8's rules. Measured: left in `COLOR_ATTACHMENT_OPTIMAL`, stage 4 stops: the framework's submission expects it "to be in layout VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL" (run b18).

@checks Stage 3 first looks for `Source/Shaders/ripple.comp`, which Step 17 writes.

@hint
App A's three files are the shape. `VkPhysicalDeviceSubgroupSizeControlProperties` and `VkRenderingAttachmentInfo` are
plain Vulkan structures: set their `sType` (in the braces), then the fields. `frame.Target()` has `View()` and
`Area()`. `Common::Colour` is in `Common/Colour.hpp`, as for Lesson 56's table.

@pseudo
Setup: RunSteps("Setup", { "device": ComputeOperations(), CreateDevice,
                           "subgroups": CheckSubgroups() })
CheckSubgroups:
    gpu = DescribePhysicalDevice(...); refuse unless Basic | Shuffle
    sizes = VkPhysicalDeviceSubgroupSizeControlProperties
    properties2.pNext = &sizes; vkGetPhysicalDeviceProperties2(gpu, ...)
    if sizes.minSubgroupSize < 4 or sizes.maxSubgroupSize > 64:
        return Failed(NotSupported, "this GPU's subgroups may be N ...")
    log "subgroups of " size " (" min " to " max "): " 64 / size ...
ExecuteIteration(frame): begin; target UNDEFINED -> COLOR_ATTACHMENT
    colour = { target view, COLOR_ATTACHMENT, CLEAR, STORE, 0x2E3440 }
    vkCmdBeginRendering(cb, { target area, 1 layer, colour })
    vkCmdEndRendering(cb)
    target -> FinalLayout(); end; return Submit(cb)

@mine

@seen Stopped at stage 3: the spec names `Shaders/ripple.comp`, which Step 17 writes.

## Step 16 · One triangle over the target {think}

@job
Two shaders and a graphics pipeline. `Source/Shaders/ripple.vert`: no inputs; vertex k's position is a corner of one
triangle that covers the whole target. `Source/Shaders/ripple.frag`, in a first form: every pixel the trough's colour,
(0.02, 0.10, 0.22), still water until Step 20. A `Setup` step `"draw pipeline"` builds them into a pipeline whose one
colour attachment has the target's format, and each frame binds it inside the rendering, sets the viewport and the
scissor, and draws 3 vertices.

@idea
1. **Every pixel, once.** A fragment shader runs for each pixel a triangle covers. One triangle with corners at (-1, -1),
   (-1, 3) and (3, -1) covers the square from -1 to 1, the whole target: its long edge passes through (1, 1). Two
   triangles of a square would do too; one is enough.
2. **Corners from the index.** The vertex shader needs no vertex buffer: `gl_VertexIndex` picks its corner from a
   constant array, and the draw names 3 vertices.
3. **Which way round.** The builder's default culls back faces, with counter-clockwise the front
   ([Lesson 21](lesson:21#step-12), Step 12). In Vulkan's coordinates y grows down, so (-1, -1), (-1, 3), (3, -1) turn
   counter-clockwise on the screen: kept. The other order is a back face, culled, and nothing is drawn.
4. **The pipeline.** `GraphicsPipelineBuilder` (Lesson 21) with the two shaders by path (`AddShader`, Step 14, which
   takes the stage from the file's extension) and one colour attachment of `TargetFormat()` (`AddColorAttachment`,
   Step 15): a pipeline for dynamic rendering says the format it draws into, and it must be the target's.
5. **Inside the rendering.** Bind, `SetViewportAndScissor` of the frame (the whole target, [Lesson 37](lesson:37#step-12),
   Step 12), draw 3 vertices, 1 instance.

@figure triangle

@plan
1. `ripple.vert`: GLSL 450; in `main`, a constant array of three `vec2` corners, (-1, -1), (-1, 3), (3, -1); the
   position is the corner at `gl_VertexIndex`, with z 0 and w 1.
2. `ripple.frag`: GLSL 450; an output at location 0, a `vec4` named `colour`; a constant `kTrough`, (0.02, 0.10,
   0.22); `main` writes it with alpha 1.
3. `Ripple.hpp`: `MakeDrawPipeline`, and `draw_`, an `std::optional` of `Pipelines::Pipeline`.
4. `Setup`: a step named draw pipeline, after `"subgroups"`, which calls `MakeDrawPipeline()`.
5. `MakeDrawPipeline`: `GraphicsPipelineBuilder` with `AddShader` of `ShaderPath()` of `"Shaders/ripple.vert"`, then of
   `"Shaders/ripple.frag"`, `AddColorAttachment` of `TargetFormat()`; built, moved into `draw_`.
6. In the frame, between the rendering's begin and end: `Bind()` the pipeline, the frame's `SetViewportAndScissor`,
   `vkCmdDraw` of 3 vertices, 1 instance, from 0 and 0.

@rules
the files `Source/Shaders/ripple.vert` and `ripple.frag` | the app loads them by those paths; the builder takes the stage from the extension.
corners (-1, -1), (-1, 3), (3, -1), in that order | Measured: corners at -1 and 1, the triangle covers half the target: four checks fail, each pixel the clear's `2E3440`, "The triangle covers the far corner" among them (run b09); in the other order, the triangle is a back face, culled: nothing is drawn, and all six checks fail (run b10).
one colour attachment of `TargetFormat()` | a pipeline for dynamic rendering must be made for the format it draws into. Measured: made for `R8G8B8A8_SRGB`, stage 4 stops: at the draw, the target's format "must match the corresponding format in VkPipelineRenderingCreateInfo::pColorAttachmentFormats[0]" (`VUID-vkCmdDraw-dynamicRenderingUnusedAttachments-08910`) (run b11).
bound, the viewport and scissor set, inside the rendering | a draw needs both, set dynamically by the builder's pipelines (Lesson 21, Step 20's `AddDynamicState`, "the viewport and the scissor are in the list already"). Measured: without them, the layer reports at `vkCmdDraw`: "Dynamic viewport(s) (0x1) are used by pipeline state object, but were not provided via calls to vkCmdSetViewport()", and the same for the scissor; the run goes on, and stage 4 stops (run b19).
`vkCmdDraw` of 3 vertices, 1 instance | one triangle. Checked only by reading it: no run here draws another count.

@checks Still stage 3: `ripple.comp` is Step 17's.

@hint
`GraphicsPipelineBuilder` is in `Pipelines/GraphicsPipelineBuilder.hpp`. A GLSL constant array: `const vec2 corners[3] =
vec2[](...)`. `gl_Position` is a `vec4`.

@pseudo
ripple.vert:  corners = (-1, -1), (-1, 3), (3, -1)
              gl_Position = vec4(corners[gl_VertexIndex], 0, 1)
ripple.frag:  out vec4 colour (location 0); colour = (0.02, 0.10, 0.22, 1)

Setup: ... "subgroups", "draw pipeline": MakeDrawPipeline()
MakeDrawPipeline: return GraphicsPipelineBuilder:
    AddShader(ShaderPath("Shaders/ripple.vert")), the same for .frag,
    AddColorAttachment(TargetFormat()).Build(Device()).MoveInto(draw_)
frame, inside the rendering: draw_.Bind(cb)
    frame.SetViewportAndScissor(cb); vkCmdDraw(cb, 3, 1, 0, 0)

@mine

@seen Still stage 3, as Step 15.

## Step 17 · The widths, smoothed by two shuffles {think}

@job
`Source/Shaders/ripple.comp`, new, in a first form: one group of 64 invocations, one a ring. Each works out its ring's
width in pixels, a swell and a jitter around 10, and the smoothed width, the sum of its [[quad]]'s four widths, by two
shuffles. It writes both widths into the rings' buffer, in quarter pixels; the inner radii are 0 until Step 18. Its
inputs: the seed, pushed; its output: the buffer at set 0, binding 0.

@idea
1. **Which ring.** The invocation's place, `gl_SubgroupID` × `gl_SubgroupSize` + `gl_SubgroupInvocationID`, the index
   Vulkan promises with full subgroups (Lesson 62, Step 2), and the one the shuffles' partners are counted by: XOR 1
   of a place is the place next to it.
2. **A width.** `10 + swell + jitter` pixels. The swell, `round(4 sin(2π i / 16))`, rises and falls every 16 rings; the
   jitter, -4 to 4, comes from a 32-bit integer hash of the ring and the seed, whose bits are the same on every GPU:
   from 2 to 18 pixels in all. The swell is not promised the same: Vulkan bounds the error of `sin()` only from -π to
   π (Vulkan-Docs 1.4.357, the precision table), the angle here reaches 24.7, and `4 sin(π / 8)` is 1.531, only 0.031
   above a rounding edge. On this GPU the shader's widths are the CPU's (Step 6); a GPU whose `sin()` is coarser could
   round a swell otherwise, and the checks, worked out from the CPU's widths, could then fail there.
3. **The butterfly.** `subgroupShuffleXor` of the width by 1, added: each pair's sum. Of that sum by 2, added: each
   [[quad]]'s sum, in all four (Step 5). Every invocation takes both shuffles, before any `if`: a shuffle reads another
   invocation's value, which that invocation must reach the shuffle to give.
4. **Quarter pixels.** The [[quad]]'s sum of four widths in pixels is their mean in quarter pixels: 57 for 14.25 pixels.
   As made, a width is 4 times its pixels. Whole numbers both, so Step 18's sums are exact.
5. **Both, side by side.** The buffer holds, for each ring, a `uvec4`: inner radius and width as made, inner radius and
   width smoothed. The picture shows both (Step 20).

@plan
1. GLSL 450 with the [[extensions]] `GL_KHR_shader_subgroup_basic` and `GL_KHR_shader_subgroup_shuffle`, required; local
   size 64.
2. At set 0, binding 0, a `writeonly` std430 buffer `Rings` of 64 `uvec4`s named `ring`, the block named `rings`. A
   push-constant block `Wave` of one `uint` `seed`, named `wave`.
3. A function `Hash` of a `uint`, the README's lowbias32: shift right 16 and XOR, times `0x7feb352d`; shift right 15
   and XOR, times `0x846ca68b`; shift right 16 and XOR.
4. `main`: the ring i is the place. The swell is `round()` of 4 times `sin()` of 2π i over 16, as an `int`; the jitter
   is `Hash` of i plus 64 times the seed, modulo 9, less 4; the width is 10 plus both, as a `uint`.
5. The [[quad]]'s sum: the width plus `subgroupShuffleXor()` of the width by 1; then that plus `subgroupShuffleXor()` of
   that by 2.
6. Until Step 18: write the ring's entry as 0, 4 times the width, 0, the [[quad]]'s sum.

@rules
the [[extensions]] `GL_KHR_shader_subgroup_basic` and `GL_KHR_shader_subgroup_shuffle` | the place's built-ins and the shuffles are theirs.
the ring: `gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID` | the place Vulkan promises (Lesson 62, Step 2). Measured: from `gl_LocalInvocationIndex`, all six checks pass (run b08): on this GPU the two agree, which Vulkan does not promise. Checked only by reading it.
the width: `10 + round(4 sin(2π i / 16)) + Hash(i + 64 seed) % 9 - 4`, the README's hash | every check's colour was worked out from these widths on the CPU, and equals the capture to within 1 at every pixel (Step 6).
`quad = w + subgroupShuffleXor(w, 1)`, then `quad += subgroupShuffleXor(quad, 2)`, by every invocation | Step 5's butterfly. Stage 3's "The widths are smoothed with shuffles" looks for `OpGroupNonUniformShuffleXor`: without the shuffles it stops there (run b03). Measured: the second shuffle of the width, not of the pair's sum, the smoothing's three checks and the far corner's fail (run b01); both shuffles by 1, the smoothing's two checks and the far corner's fail; the seam's check passes: each pair keeps its own total, so each four keeps theirs (run b02).
both widths in quarter pixels: 4 × w as made, the [[quad]]'s sum smoothed | the fragment shader reads quarter pixels (Step 20); whole numbers keep the sums exact. Checked only by reading it: no run here changes the units.

@checks Stage 3 now runs on `ripple.comp`: the shuffles' check passes; the [[barrier]]'s waits for Step 18.

@hint
`gl_SubgroupID`, `gl_SubgroupSize` and `gl_SubgroupInvocationID` are `uint`s. `int(round(...))` and `uint(...)` convert;
`%` of a `uint` is a `uint`, so take the jitter's `% 9u` first and the `- 4` as an `int`. The trap: the second
shuffle exchanges `quad`, not `w`.

@pseudo
#version 450; GL_KHR_shader_subgroup_basic, ..._shuffle : require
layout: local size 64
binding 0: writeonly std430 buffer Rings { uvec4 ring[64]; } rings
push constants: Wave { uint seed; } wave
Hash(x): x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15
         x *= 0x846ca68bu; x ^= x >> 16; return x
main:
    i = gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID
    swell = int(round(4 * sin(2 pi * i / 16)))
    jitter = int(Hash(i + 64 * wave.seed) % 9) - 4
    w = uint(10 + swell + jitter)
    quad = w + subgroupShuffleXor(w, 1); quad += subgroupShuffleXor(quad, 2)
    width = (4 * w, quad)
    rings.ring[i] = (0, width.x, 0, width.y)            (until Step 18)

@mine

@seen Stage 3 runs on `ripple.comp`, and stops at the [[barrier]]'s check, which Step 18 meets: the shuffles' check
passes.

## Step 18 · The radii: a prefix sum in shared memory {think}

@job
`ripple.comp` again: each ring's inner radius, both ways, is the sum of the widths of the rings inside it. Lesson 58's
inclusive prefix sum, of the two widths at once, in a shared array of 64 `uvec2`s, in six rounds; less the ring's own
width, the exclusive sum: the inner radius. The ring's entry is then its inner radius and width as made, its inner
radius and width smoothed.

@idea
1. **Past the subgroup again.** Ring 20's radius needs rings 0 to 19, and here those are three subgroups. A subgroup
   operation stops at its subgroup (Step 11's reason too), so the sum goes through shared memory: Lesson 58's way.
2. **Rounds.** At distance d = 1, 2, 4 ... 32, each invocation adds the running total d places before it; after the
   round at 32 each entry holds everything up to it ([Lesson 58](lesson:58#step-4), Step 4).
3. **Two waits a round, and one before.** A round reads entries others write in the same round: read, [[barrier]],
   write, [[barrier]]. And round 1 reads what the first write put there: a [[barrier]] after it (Lesson 58, Step 4).
4. **Two sums at once.** A `uvec2` holds both widths; `+` adds both: one pass for both halves of the picture.
5. **Inside, not up to.** The inclusive sum counts the ring's own width; the inner radius is the widths inside it, so
   less its own (Step 2's slot, in sums): ring 0 starts at 0, the centre.

@plan
1. Above `main`: a `shared` array `running` of 64 `uvec2`s.
2. In place of Step 17's last line: write the widths into the ring's entry; `barrier()`.
3. For d from 1 while below 64, doubling: the entry d places before, or 0 for a ring below d, into a local; `barrier()`;
   add the local to the ring's entry; `barrier()`.
4. The inner radii are the ring's entry less the widths; write the ring's entry as the inner radius as made, the width
   as made, the inner radius smoothed, the width smoothed.

@rules
a `shared` array of 64 `uvec2`s | one entry a ring, both widths.
the widths written, then a [[barrier]], before round 1 | round 1 reads the entry before, which another invocation wrote. Measured: without it, all six checks pass (run b13), as Lesson 58's own prefix sum did (Lesson 58, Step 4); a data race all the same (Lesson 58, Step 6). Checked only by reading it.
rounds d = 1, 2, 4, 8, 16, 32 | six rounds reach 63 rings back. Measured: five, only the far corner's check fails, black there: rings from 32 on miss the widths more than 31 rings in (run b06).
in each round: read into a local, [[barrier]], add, [[barrier]], all outside any `if` | Lesson 58, Step 4. Stage 3's "The prefix sum's rounds wait at a [[barrier]]" looks for `OpControlBarrier`: with none, `RunApps` stops there (run b07); past stage 3 with that check left out, five checks fail (run b07, picture). Without the [[barrier]] after the read, five checks fail, every one past ring 0 (run b05).
the inner radius: the inclusive sum less the ring's own width | ring 0 starts at the centre. Measured: the inclusive sum, nothing is drawn nearer than ring 0's 11 pixels, and five checks fail (run b04).

@checks

@hint
Lesson 58's prefix sum, with `uvec2` for `uint`: `uvec2(0u)` is the zero. The trap is the one Lesson 58 named:
reading the entry before and adding it in one statement leaves no place for the [[barrier]] between.

@pseudo
shared uvec2 running[64]

in main, in place of Step 17's write:
    running[i] = width; barrier()
    for d = 1, 2, 4 ... 32:
        inside = running[i - d] if i >= d, else (0, 0)
        barrier()                          (every read of the round done)
        running[i] += inside
        barrier()                          (every write before the next)
    inner = running[i] - width
    rings.ring[i] = (inner.x, width.x, inner.y, width.y)

@mine

@seen Stage 3 passes, and the app runs: the picture is Step 16's still water, every pixel the trough's colour, because
nothing dispatches the compute shader or reads its rings yet. One check passes by that alone: "Smoothing keeps each
four's total" expects the trough's colour at ring 16's inner edge, which still water has everywhere. It means
something only once the rings are drawn, at Step 20.

## Step 19 · The rings' buffer, its set, and the dispatch {think}

@job
`Ripple.hpp` and `Ripple.cpp`: the option `--seed` (63), and three more steps of `Setup`. `"rings"` makes the buffer
of 64 `uvec4`s, 1024 bytes, storage usage, device-local. `"set"` makes a set layout of one storage buffer at binding
0 for the compute and the fragment stage, a pool for one set, the set, and writes the buffer into it. `"compute
pipeline"` builds `Shaders/ripple.comp` with that set layout and a push range of 4 bytes. Each frame, before the
rendering: the compute pipeline bound, the set bound, the seed pushed, one group dispatched. Failures come back as they
were.

@idea
1. **Device-local.** Only the GPU reads and writes the rings, so the buffer needs no host access (`BufferBuilder`,
   [Lesson 15](lesson:15)).
2. **One set for two stages.** The compute shader writes the buffer and the fragment shader reads it: one binding,
   visible to both stages, in one set that both pipelines' [[layouts]] name. `DescriptorSetLayoutBuilder`,
   `DescriptorAllocatorBuilder` and `DescriptorWriter` as in Lesson 56, Step 11 (Lessons 30 and 31).
3. **The seed, pushed.** Four bytes, recorded with the dispatch: App A's push constants, smaller.
4. **One group.** 64 rings are one group of 64: a dispatch of 1 by 1 by 1. Nothing reads the buffer yet; Step 20
   draws it.

@plan
1. `Ripple.hpp`: `MakeRings`, `MakeSet`, `MakeComputePipeline`; members `seed_` (63, a `uint32_t`), `rings_` (an
   `std::optional` of `Resources::Buffer`), `setLayout_`, `sets_`, `set_` (a `VkDescriptorSet`), `compute_`.
2. The constructor: `AddOption` of `"seed"`. `Setup`: `"rings"`, `"set"` and the step named compute pipeline after
   `"subgroups"`, before the draw pipeline's.
3. `MakeRings`: `BufferBuilder` of 64 times 4 `uint32_t`s, `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`,
   `MemoryUsage::DeviceLocal`, the name `"rings"`; built, moved into `rings_`.
4. `MakeSet`: a set layout of binding 0, `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`, for `VK_SHADER_STAGE_COMPUTE_BIT` and
   `VK_SHADER_STAGE_FRAGMENT_BIT`; an allocator of one set a pool, one storage buffer a set; `Allocate` the set;
   `WriteBuffer` at 0 of the buffer's `Handle()`, offset 0, its size, storage buffer; `Update`. Each failure returned.
5. `MakeComputePipeline`: `ComputePipelineBuilder` with `SetShader` of `ShaderPath()` of `"Shaders/ripple.comp"`, the set
   layout, `AddPushConstantRange` of `VK_SHADER_STAGE_COMPUTE_BIT`, 0, the size of a `uint32_t`.
6. The frame, after the begin: `Bind()` the compute pipeline; `vkCmdBindDescriptorSets` at
   `VK_PIPELINE_BIND_POINT_COMPUTE`, its `Layout()`, set 0, the one set; `vkCmdPushConstants` of `seed_`;
   `vkCmdDispatch` of 1, 1, 1.

@rules
the buffer: 64 `uvec4`s, 1024 bytes, storage usage | the shaders' block; a storage buffer's descriptor needs the usage (`VUID-VkWriteDescriptorSet-descriptorType-00331`, Lesson 56, Step 9). Checked only by reading it: no run here changes the buffer.
binding 0 for both the compute and the fragment stage | the two shaders declare it at set 0, binding 0; a stage not in the binding's stage flags may not use it. Measured: for the compute stage only, the layer reports at `vkCreateGraphicsPipelines` that the fragment shader "uses descriptor [Set 0, Binding 0, variable "rings"] (VK_DESCRIPTOR_TYPE_STORAGE_BUFFER) but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_COMPUTE_BIT"; the pipeline is still built, the run goes on to its end, and stage 4 stops (run b14).
the push range: 4 bytes for the compute stage; the seed pushed before the dispatch | the shader's block is one `uint`. Every check's widths were worked out for seed 63. Checked only by reading it: no run here changes the range.
one dispatch of 1 by 1 by 1 | 64 rings, one group of 64. Checked only by reading it: no run here dispatches another count.

@checks Nothing new: the rings are made each frame, and Step 20 draws them.

@hint
`BufferBuilder` is in `Resources/Buffer.hpp`, `MemoryUsage` in `GpuMemory/MemoryAllocator.hpp` (through it). Lesson 56's
`MakeSet` is the shape, with one binding of a buffer and two stages ORed.

@pseudo
MakeRings: BufferBuilder: size 64 * 4 * 4, STORAGE_BUFFER, DeviceLocal,
           name "rings" .Build(Device(), Allocator()).MoveInto(rings_)
MakeSet:   setLayout_ = binding 0, STORAGE_BUFFER, COMPUTE | FRAGMENT
           sets_ = 1 set a pool, 1 STORAGE_BUFFER a set; set_ = Allocate
           DescriptorWriter: WriteBuffer(0, rings_.Handle(), 0, 1024,
                             STORAGE_BUFFER).Update(Device(), set_)
MakeComputePipeline: ComputePipelineBuilder: ShaderPath(".../ripple.comp"),
    setLayout_, AddPushConstantRange(COMPUTE, 0, 4) .Build .MoveInto
frame, after begin: compute_.Bind(cb); bind set_ at COMPUTE, set 0
    vkCmdPushConstants(cb, compute_.Layout(), COMPUTE, 0, 4, &seed_)
    vkCmdDispatch(cb, 1, 1, 1)

@mine

@seen The same still water: the rings are made each frame, and nothing reads them until Step 20.

## Step 20 · The ripple drawn {think}

@job
`ripple.frag`, all of it, and the frame's last pieces. The fragment shader reads the rings' buffer and a pushed centre:
each pixel finds the ring its distance from the centre falls in, as made left of the centre's column and smoothed from
it rightwards, and is coloured as a crest in the middle of the ring and a trough at its edges, fading outwards. The draw
pipeline gets the set's [[layout]] and a push range of 8 bytes for the fragment stage. Each frame, a barrier between the
dispatch and the rendering; inside the rendering, the set bound and the centre pushed before the draw.

@idea
1. **The centre.** The middle of pixel (256, 256): (W / 2 + 0.5, H / 2 + 0.5). `gl_FragCoord` is a pixel's middle, so
   along row 256 a pixel's distance from the centre is, in exact arithmetic, a whole number of pixels, and its quarter
   pixels meet the rings' whole numbers. Vulkan does not promise `distance()` exact: it is inherited from `sqrt()`,
   whose error is that of 1.0 / `inversesqrt()`, 2 ULP (Vulkan-Docs 1.4.357, the precision table of the SPIR-V
   environment appendix). So every check reads row 256 or a corner, inside a ring away from its edges, or at an edge
   where the rings on both sides show the trough's colour: a few ULP move no checked pixel's colour.
2. **Which ring.** The ring with inner ≤ 4d < inner + width: a loop over the 64, the first that holds. `across`, from 0
   at the inner edge to 1 at the outer, is where in the ring.
3. **A crest.** `0.5 - 0.5 cos(2π across)`: 0 at both edges, 1 in the middle; times `1 - i / 80`, so the rings fade
   outwards. Mixed from the trough's colour to the crest's, two crests by turns: even rings foam, odd ones sky.
4. **Two halves.** A pixel left of the centre reads the rings as made (`.xy`), any other the smoothed ones (`.zw`).
   Every fourth ring starts at the same radius both ways (Step 6), which the seam shows.
5. **The barrier.** The dispatch writes the buffer; the draw reads it. Nothing orders a later command after an earlier
   one's writes but a barrier: `RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25) from the compute
   shader's storage writes to the fragment shader's storage reads.

@figure frame_b

@plan
1. `ripple.frag`, in place of the stand-in: the same buffer block as `ripple.comp`, `readonly`; a push-constant block
   `Centre` of one `vec2` `centre`, named `push`; the output; constants `kTrough`, `kFoam` (0.75, 0.95, 1.00) and
   `kSky` (0.20, 0.62, 0.92).
2. `main`: d is 4 times the `distance()` from `gl_FragCoord.xy` to the centre; the half is smoothed when
   `gl_FragCoord.x` is at least the centre's x.
3. For each ring i from 0 to 63: its inner radius and width, `.zw` of its entry when smoothed, else `.xy`, as floats.
   If d is at least the inner radius and below inner plus width: `across` is d less inner over width; the crest is
   0.5 less 0.5 times `cos()` of 2π `across`, times 1 less i over 80; the colour is `mix()` of the trough and, for an
   even i, the foam, else the sky, by the crest, alpha 1; return.
4. After the loop: black, alpha 1.
5. `MakeDrawPipeline`: also `AddDescriptorSetLayout` of the set layout and `AddPushConstantRange` of
   `VK_SHADER_STAGE_FRAGMENT_BIT`, 0, the size of a `glm::vec2`.
6. The frame: after the dispatch, `RecordMemoryBarrier` from `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to `VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT` and
   `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`.
7. Inside the rendering, after the viewport and scissor: `vkCmdBindDescriptorSets` at `VK_PIPELINE_BIND_POINT_GRAPHICS`
   with the draw pipeline's `Layout()`, set 0; the centre, half the target's width and height plus 0.5 each, pushed for
   the fragment stage; then the draw.

@rules
the centre: the middle of pixel (W / 2, H / 2) | the checks are on row 256, at whole distances: (251, 256) is 5 pixels from it.
the ring: inner ≤ 4d < inner + width, in quarter pixels | the compute shader's units (Step 17).
left of the centre's column the rings as made, from it on the smoothed | the two checks of the radii, "The first ring starts at the centre" and "The radii add up all the rings inside", read the left half; the smoothing's three and the far corner's read the right.
the colour: `mix(trough, crest, (0.5 - 0.5 cos(2π across)) × (1 - i / 80))`, foam for even rings, sky for odd | the README's; every check's colour was worked out from it on the CPU.
past the last ring: black | no pixel of 512 by 512 is: the widths add up to 635 pixels, and the far corner is 362.04 from the centre (`renders/models.out`, lines 5 and 9).
the barrier from the compute shader's storage writes to the fragment shader's storage reads | Measured: without it, stage 4 stops on a `READ_AFTER_WRITE` hazard at `vkCmdDraw`: the fragment shader "reads VkBuffer ... [rings], which was previously written by vkCmdDispatch" (run b12).
the set bound and the centre pushed at the graphics bind point, with the draw pipeline's [[layout]] | the fragment shader reads both; the compute shader's binding does not carry over to the graphics bind point. Measured: the set not bound there, the layer reports at `vkCmdDraw` that the pipeline "statically uses descriptor set 0, but because a descriptor was never bound, the VkPipelineLayouts are not compatible"; the run goes on, and stage 4 stops (run b15).

@checks

@hint
`distance(a, b)` and `cos` are GLSL's. A `uvec4`'s `.zw` is a `uvec2`. `Sync::RecordMemoryBarrier` is in `Sync/Sync.hpp`;
`glm::vec2` in `glm/glm.hpp`. The order of the frame is the figure's, top to bottom.

@pseudo
ripple.frag:
    binding 0: readonly std430 buffer Rings { uvec4 ring[64]; } rings
    push constants: Centre { vec2 centre; } push
    d = 4 * distance(gl_FragCoord.xy, push.centre); smoothed = x >= centre.x
    for i in 0..63: r = smoothed ? ring[i].zw : ring[i].xy
        if r.x <= d < r.x + r.y:
            across = (d - r.x) / r.y
            crest = (0.5 - 0.5 * cos(2 pi * across)) * (1 - i / 80)
            colour = mix(trough, i even ? foam : sky, crest); return
    colour = black
frame: after the dispatch: RecordMemoryBarrier(cb, COMPUTE_SHADER,
           SHADER_STORAGE_WRITE, FRAGMENT_SHADER, SHADER_STORAGE_READ)
    in the rendering, after the viewport: bind set_ at GRAPHICS
    centre = (w / 2 + 0.5, h / 2 + 0.5); push it for FRAGMENT; draw

@mine

@seen Every check passes: the ripple, as made on the left of the centre and smoothed on the right, the halves meeting at
every fourth ring.

# Run it

## Step 21 · Run it {quick}

```
REM Linux: ./RunApps.sh 63
RunApps.bat 63
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe, whose
subgroups are 8 wide) and the course's reference framework in place of yours (What you see now, at each step), under validation layer
1.4.357; both
apps also passed at subgroups of 4 (Step 7). It has not been run on Windows or on a hardware GPU, whose subgroups may be
16 to 128 wide, and no window was opened: this machine has no display.

Then play: App A takes `--frames 18` (the circles turned all the way round but one step), or `--radius 100 --spread 110`
for circles that only just meet; App B takes another `--seed`.

@box At work
A ballot's compaction is the heart of GPU culling: each object tested, the survivors packed into a list that a later
draw reads, with no atomics in the subgroup. App A's count is the same ballot without the slots: how many of a tile's
points pass, the coverage of a shape over a tile, which says whether the tile is empty, full or partly covered. Shuffles move values between neighbours, for [[filters]] and sorts that work on small blocks, as App B's
butterfly does; clustered operations sum or compare a few at a time. Each one depends on what the subgroup holds, so the
two habits of Lesson 62 carry over: read the subgroup's size and count instead of writing them in, and take an
invocation's place from what Vulkan promises. This lesson adds a third: no cluster, and no shuffle partner, beyond the
subgroup, and what must reach past it goes through shared memory.
@end

# Where this shows up next

- [Lesson 64](lesson:64) puts these operations together into wave-level algorithms.
