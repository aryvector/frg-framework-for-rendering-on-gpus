lesson: 58
title: Reductions and prefix sums
emoji: 🌲
kind: Shader
shape: 4
time: about three hours: ten minutes of warm-up, thirty of reading with measurements, then fifteen steps over two apps, each run.

# Warm-up

One fixit from Lesson 57, about ten minutes, and it runs backwards: a bug report describes a broken blur, and the job
is to break the correct one the same way. Before you open a hint, say which of the tile's loads only the last
invocation of a group makes.

@fixit 57a

# Before you start

@outcome
Two shapes many GPU jobs take, and two apps of yours that use them. A reduction: many values in, one out. A prefix sum:
each value replaced by the sum of everything up to it. App A finds the brightest star of a sky of 484 by 484 pixels with
a max reduction, rings it in gold, and checks the GPU's answer against the CPU's own. The green frame is that check
passing. App B stacks 64 ribbons over 121 columns, each column's running totals a prefix sum built from subgroup
operations, and draws them through an index buffer.

**Time:** about three hours. Ten minutes of warm-up, thirty of reading with measurements, then fifteen steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Many values in, one out {background}

A reduction takes many values and gives one: a sum, a largest, a count. On the CPU it is a loop. On the GPU each value
belongs to an invocation, and the obvious way for a group of 64 to sum is one shared total that each invocation adds its
value to. The maintainer's measurement (`renders/measure58.cpp`, run by `renders/make.py`, which printed
`renders/make.out`) gives four groups of 64 the values 1, 2 and 3 in turn. So the right sums are 127, 128, 129 and 127
(line 1). It runs each way five times in a new device:

@terminal renders/make.out 1-6

`total = total + v` gives 15 where 127 belongs. Each invocation reads the total, adds, and writes it back; one that read
before another wrote overwrites that write. `atomicAdd` reads, adds and writes as one step
([Lesson 57](lesson:57#step-8), Step 8), and is right, but the 64 invocations take turns at one place.

## Step 2 · A tree {background}

A tree sums with no place that everyone writes. Half the invocations each add the value of a partner, stride places to
their right, to their own; then half of those; down to one. Here is a tree over 8 values, group 0's first 8, with
strides 4, 2 and 1:

@figure tree

No two invocations write the same entry in a step. 64 values take 6 steps, strides 32, 16, 8, 4, 2 and 1, and invocation
0 ends with the sum.

## Step 3 · A barrier in every step {background}

Each step reads what the step before wrote, so each step ends with a [[barrier]]. Without the one in the loop (line 4
above), the sums are 64, 63, 65 and 64, about half, the same in every run.

The [[barrier]] goes after the `if`, not inside it: every invocation of the group must reach the same [[barrier]]
([Lesson 57](lesson:57#step-3), Step 3). So the guard, "is my place below the stride?", is round the add alone, and the
[[barrier]] ends each pass of the loop outside it, where every invocation comes, whether it added or not.

Put inside the `if`, the [[barrier]] is reached only by the invocations that added. That breaks the rule Lesson 57,
Step 3 quoted: "behavior is undefined unless all invocations within Execution execute the same dynamic instance of this
instruction". On the course's GPU it does not show. The sums came out right in all ten runs, five in each of two new
devices:

@terminal renders/make.out 7-7

So no check of a picture can catch it here. App A's tree has the same shape, and the same mistake in it passes all five
of `RunApps`' stages (run a03, Step 7). Another GPU need not run it right.

## Step 4 · A prefix sum {background}

An inclusive prefix sum replaces each value with the sum of it and every value before it: 1, 2, 3, 1 becomes 1, 3, 6, 7.
The exclusive one leaves its own value out: 0, 1, 3, 6. A GPU uses it to find where each of many results goes in one
array: at the sum of the counts before it. In shared memory it takes rounds: at distance d = 1, 2, 4 ... 32, each
invocation adds the running total d places to its left.

@figure scan

Round 1 reads the value one place to the left, which another invocation wrote: a [[barrier]] before the first round.
Inside a round, one invocation reads an entry that another writes in the same round. So each round has two [[barriers]]:

- One after the read, so no write of this round lands before every read is done.
- One after the write, so the next round reads this round's totals.

@figure rounds

Measured, the 256 prefix sums compared with the CPU's:

@terminal renders/make.out 8-11

Without the [[barrier]] after the read, 220 of 256 are wrong, every run. Without the one after the write, none, on this
GPU, and none without the one before the loop. Those two are still needed: without them a read of an entry and another
invocation's write of it have nothing ordering them. That is a data race (Step 6), and on another GPU the read can come
first.

## Step 5 · Floats, and the order of the adds {background}

A tree adds in another order than a loop does. For whole numbers the sum is the same. For floats each add rounds, and
the rounding depends on the order. 64 floats, 0.1, 0.2 and 0.3 in turn, added by the tree on the GPU and in order on the
CPU:

@terminal renders/make.out 22-23

Neither is wrong: each is the sum of the same 64 values, rounded at different moments. [Lesson 53](lesson:53#step-4),
Step 4 gave the bound for a sum in order; a check of a GPU's float sum allows for it and never compares with `==`. Both
apps here work in whole numbers, so their answers are exact.

## Step 6 · Two levels, and a data race {background}

A group's tree ends with one value. App A's sky is 484 by 484 pixels, 31 by 31 groups of 16 by 16, and nothing in one
dispatch lets a group wait for another: `barrier()` holds the invocations of one group only. So a reduction over many
groups has two levels. Inside each group, the tree in shared memory. Across the groups, one atomic operation each into
one result in a buffer: 961 atomics, where Step 1's shared total took one for every value.

A tree works for any operation whose answer depends neither on the order nor on the grouping: the sum of whole
numbers, the largest, the smallest. App A's tree keeps the larger of two at each step. An invocation with no pixel
brings the value that changes nothing: 0, for the largest of unsigned numbers as for a sum.

A running total over the 64 values of a group uses subgroups: the lanes that run one instruction stream together
([Lesson 02](lesson:2#step-5), Step 5). On the course's GPU a subgroup has 8 lanes ([Lesson 19](lesson:19#step-2),
Step 2), so a group of 64 is 8 subgroups.
`subgroupInclusiveAdd` gives each lane its subgroup's running total in one operation, with no shared memory
and no [[barrier]]. Across the 8 subgroups the totals go through shared memory: one lane of each writes its subgroup's
total, a [[barrier]], then each lane adds the totals of the subgroups before its own. App B stacks its ribbons this way.

@figure levels

A running total is in order, so each lane must know its place. The specification (1.4.357, at
`SubgroupLocalInvocationId`) says "There is no direct relationship between SubgroupLocalInvocationId and
LocalInvocationId or LocalInvocationIndex". When the subgroups are full, it promises that "applications can
compute their own local invocation index to serve the same purpose: index = SubgroupLocalInvocationId + SubgroupId ×
SubgroupSize". In GLSL these are `gl_SubgroupInvocationID` and `gl_SubgroupSize` ([Lesson 19](lesson:19#step-2),
Step 2), and `gl_SubgroupID`, the subgroup's number in its group. Full subgroups hold when the shader's SPIR-V is
version 1.6 or later and the group's x size is a multiple of the subgroup's size. Your framework compiles every
shader for Vulkan 1.3 ([Lesson 21](lesson:21#step-9), Step 9), which is SPIR-V 1.6; the apps' compute shaders,
compiled the same way by `glslangValidator` (`renders/spirv.out`):

@terminal renders/spirv.out 1-3

A group of 64 is a multiple of every subgroup size up to 64. Vulkan allows sizes up to 128 (the specification, 1.4.357,
at `SubgroupSize`), so App B asks the GPU first.

One rule covers both levels. Two accesses to one location, where "at least one of X and Y is a write" and nothing orders
them, are a data race in the specification's memory model (1.4.357, the memory model appendix). The model adds:
"Applications must ensure that no data races occur during the execution of their application". Atomic operations are
the exception the definition names: "X and Y are not mutually-ordered atomic operations". So the groups' bests meet
through `atomicMax(x, v)`, which sets x to the larger of the two as one atomic step, never a plain store. And each
subgroup's total is written by one lane, then read only after a [[barrier]].

## Step 7 · Measured: what each mistake looks like {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's reference framework.
Each ran on Windows 11 with lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318) and validation layer 1.4.357, its
synchronisation checks on. The mistakes are `renders/variants/*.patch`; every line the runs printed, less the Why and
Hint paragraphs, is in `renders/appvariants.out`. The framework's messenger logs each error the layer
reports and lets the call go on; the app then fails at its end, so `RunApps` stops at stage 4. Each build step's By-hand
answers name these runs.

Eight runs pass every stage (the rows "passes" in the table below): a03, a11, a15, b07, b13, b14, b21 and b22. The step
each belongs to says why, and what is then checked only by reading.

@details Deeper: all 44 runs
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
| a17 | 26 | the target cleared without its move to `TRANSFER_DST_OPTIMAL` | stage 4 | a validation error ({os|`VUID-vkCmdDraw-None-09600`|`VUID-vkCmdClearColorImage-imageLayout-00004`}) |
| a18 | 26 | the target left in `TRANSFER_DST_OPTIMAL` | stage 4 | a validation error ({os|`VUID-vkCmdDraw-None-09600`|`VUID-vkCmdCopyImageToBuffer-srcImageLayout-00189`}) |
| a19 | 15 | the result made without transfer destination usage | stage 4 | a validation error (`VUID-vkCmdFillBuffer-dstBuffer-00029`) |
| a20 | 26 | the picture made without storage usage | stage 4 | a validation error (`VUID-vkCmdDispatch-None-08114`) |
| a21 | 26 | no barrier between the clear and the blit | stage 4 | a hazard |
| a22 | 26 | the picture never [[moved]] to `GENERAL` | stage 4 | a validation error ({os|`VUID-vkCmdDraw-None-09600`|`VUID-VkImageMemoryBarrier2-oldLayout-01197`}) |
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
| b16 | 21 | the vertex buffer without vertex usage | stage 4, exit code -1073740791 | the framework's assertion |
| b17 | 21 | the index buffer without index usage | stage 4, exit code -1073740791 | the framework's assertion |
| b18 | 26 | the target never [[moved]] to `COLOR_ATTACHMENT_OPTIMAL` | stage 4 | a validation error (`VUID-vkCmdBeginRendering-pRenderingInfo-09592`) |
| b19 | 26 | the target left in `COLOR_ATTACHMENT_OPTIMAL` | stage 4 | a validation error ({os|`VUID-vkCmdDraw-None-09600`|`VUID-vkCmdCopyImageToBuffer-srcImageLayout-00189`}) |
| b20 | 21 | no viewport and scissor | stage 4 | a validation error (`VUID-vkCmdDrawIndexed-None-07832`) |
| b21 | 21 | the store op `DONT_CARE` | passes, 5 of 5 | none |
| b22 | 56 | 120 groups, one column short | passes, 5 of 5 | none |

The VUID is the one the layer printed. {os|For a17, a18, a22 and b19 it printed `VUID-vkCmdDraw-None-09600`, whose words are
about a descriptor's image at a draw, though App A never draws. The error itself is the submission's check of an image's
layout.|For a17, a18, a22 and b19 the error is the submission's check of an image's layout. Layer 1.4.370 names the
rule of the first command that uses the image: the clear (a17), the framework's copy of the target (a18, b19), and a
barrier's old layout (a22).} The lessons are those each mistake belongs to:

- This one (58).
- The older ones the apps use (55, 53, 19, 22).
- Lesson 26 for barriers and layouts.
- Lessons 15, 21 and 56 for a buffer's usage, the draw's bindings and state, and the group count.

Every check of both apps fails for at least one mistake aimed at it.
@end

# Part 2 · Where the code goes

## Step 8 · Two apps, five and six files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/58a/Source/` (new) | `main.cpp`, `Starfinder.hpp`, `Starfinder.cpp`, `Shaders/brightest.comp`, `Shaders/sky.comp` | 9 to 16 |
| `Apps/58b/Source/` (new) | `main.cpp`, `Ribbons.hpp`, `Ribbons.cpp`, `Shaders/ribbons.comp`, `Shaders/ribbons.vert`, `Shaders/ribbons.frag` | 17 to 23 |

You get each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21), as in [Lesson 56](lesson:56)'s two apps. App A also
uses [Lesson 55](lesson:55) (the group count and the GPU's limits) and [Lesson 53](lesson:53) (an answer checked
against a reference written apart from it). App B uses [Lesson 19](lesson:19) (subgroup operations) and
[Lesson 22](lesson:22) (a triangle list through an index buffer). The barriers between commands are
[Lesson 26](lesson:26)'s.

`RunApps.bat 58` runs both apps, App A then App B, each through five stages; `RunApps.bat 58a` runs App A alone. Run it
before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, and a grey frame {think sim=9}

App A's first form runs and draws only the frame round the sky: grey, `4C566A`, the colour it keeps until the check of
Step 16 has a verdict. The colour, as the code will give it:

```
Colour grey = Colour::FromHex(0x4C566A);          // grey: r 0.298, g 0.337, b 0.416: each byte over 255
VkClearColorValue clear = grey.AsClearColor();    // clear.float32: 0.298, 0.337, 0.416, 1
```

The target is `R8G8B8A8_UNORM` (the README): it stores 0.298 as 0.298 × 255, rounded, 76. The frame is 76, 86, 106.

**The contract.** `Setup` makes a device whose queue family can also dispatch compute work. Each frame clears the whole
target to `4C566A`, leaves it in `frame.Target().FinalLayout()`, and submits once.

The framework starts every frame with the target in `VK_IMAGE_LAYOUT_UNDEFINED`. A clear may write only in
`TRANSFER_DST_OPTIMAL`, `GENERAL` or `SHARED_PRESENT_KHR` (`VUID-vkCmdClearColorImage-imageLayout-01394`), so the
target [[moves]] first, with `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14).

@byhand
Q: The move before the clear is left out. Where does `RunApps` stop?
A: Stage 4: the layer 1.4.357 reports that the submission expects the target "to be in layout VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED" (run a17).
Q: The last move is left out: the target stays in `TRANSFER_DST_OPTIMAL`. Where does it stop, and why?
A: Stage 4. Offscreen, `FinalLayout()` is `TRANSFER_SRC_OPTIMAL`, where the framework copies the target out; its own submission expects the target "to be in layout VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL" (run a18).
Q: The device cannot be made. What does the framework do?
A: `Setup` returns what `RunSteps` returns: `RunSteps` logs which step failed and why, and the framework ends the run with exit code 1 (`Framework/Run.hpp`). Measured for a failed step, `"sky"` (`renders/options.out`); that a failed device takes the same path is checked only by reading.

**Also required.** The class `Apps::Starfinder` in `Source/Starfinder.hpp` and `Source/Starfinder.cpp`; `main.cpp`
only runs it (the README's names). One `Submit` a frame: `Frame::Submit` refuses a second, and the framework reports a
frame with none (`Framework/App.hpp`). Both checked only by reading.

**Write** `main.cpp`, `Starfinder.hpp` and `Starfinder.cpp`.

@nudge
[Lesson 56](lesson:56#step-8), Step 8 wrote an app of the same shape. Which parts of it change here, besides the
names and the colour?

@nudge
`DeviceFeatureSet` cannot be copied. In what order do you make it, ask it for `ComputeOperations()`, and hand it to
`CreateDevice`?

@mine

@seen The framework and the app build. Stage 3 needs the shader the spec names, which Step 12 writes.

## Step 10 · The sky, and the CPU's answer {think sim=10}

`Setup`'s second step, `"sky"`, fills `sky_` with one brightness from 0 to 16383 for each pixel, row after row. The
README gives the sky: the Milky Way, `--stars` random stars, a decoy at (97, 352) and the brightest star, 16383 at
(482, 141). Then the CPU finds its own answer, the largest key. A pixel's key is its brightness shifted up 18 bits, or'd
with its index:

@figure key

The brightest star's key, and two brightnesses the checks read:

```
uint32_t index = 141 * 484 + 482;                 // 68726: pixel (482, 141), row after row
uint32_t key = Starfinder::Key(16383, index);     // 0xFFFD0C76: 16383 in bits 31 to 18, 68726 in bits 17 to 0
uint32_t brightness = key >> 18;                  // 16383
uint32_t place = key & 0x3FFFF;                   // 68726: (68726 % 484, 68726 / 484) is (482, 141)
uint32_t glow = 16383 * 4 / (4 + 3 * 1);          // 9361: one pixel from the star's centre, d2 = 1
uint32_t milky = (150 - (483 - (85 + 352))) * 6;  // 624: the Milky Way at (85, 352), 46 from its middle line
```

So the largest key is the brightest pixel, and its low 18 bits say where it is: one `uint32_t`, which one `atomicMax`
can compare (Step 12).

**The contract.** `Key`, public and static, builds a key. `MakeSky` fills `sky_` as the README says, sets `expected_` to
the largest key by a plain loop over every pixel and logs where it is; a target smaller than 484 either way is refused,
`InvalidArgument`.

The options `--seed` (58) and `--stars` (1200) are members tied to the command line by `AddOption` in the constructor
([Lesson 37](lesson:37#step-17), Step 17). `CpuRandom` gives the same numbers on every machine
([Lesson 56](lesson:56#step-16), Step 16), and the glow is worked in whole numbers, so the sky is the same everywhere.

@byhand
Q: The CPU's index written `x * 484 + y`. What does the log say, and which check fails?
A: "the CPU's brightest: brightness 16383 at (141, 482)". The reference names the wrong pixel and the GPU's is right, so only "The GPU's brightest is the CPU's" fails: the frame is red (run a13).
Q: Two pixels of brightness 5, at index 9 and index 10. Which key is larger?
A: Index 10's: the brightness bits are equal, so the low bits decide. Between two equally bright pixels, the later one.
Q: Can a random star outshine the decoy?
A: No: u is at most 999, and 400 + 999 × 999 × 999 / 80000 is 12862 in whole numbers, below the decoy's 15000.
Q: `--width 400 --height 400`?
A: Exit code 1: "Setup failed at step 2 of 5, sky: InvalidArgument: the target must be at least 484 pixels each way to hold the sky" (`renders/options.out`). The blit of Step 14 would reach past the target's edge.

**Also required.** `expected_` from its own loop, not from the shader's code: a reference that shares the code under
test shares its mistakes ([Lesson 53](lesson:53#step-2), Step 2).

**Write** `Key`, the two options, `MakeSky` and the step `"sky"`.

@details Need a reminder? Shifts and masks
`b << 18` [[moves]] the bits of `b` 18 places up: 1 becomes 262144. `k >> 18` [[moves]] them down, dropping the low 18.
`a | b` sets every bit set in either. `k & 0x3FFFF` keeps the low 18 bits (0x3FFFF is 18 ones) and clears the rest.
@end

@nudge
A star's loops run `dx` and `dy` from −3 to 3, so a pixel's x can fall below 0. Which type do you add them in, before
you test the edge and make an index?

@nudge
Which `std` function gives the larger of two `uint32_t`s, for both the glow and the loop over the keys?

@mine

@seen Still stage 3: the spec names `Shaders/brightest.comp`, which Step 12 writes.

## Step 11 · The buffers, and the picture {quick sim=11}

`Setup`'s third step, `"buffers"`, makes what the shaders read and write. The sky goes into a buffer. The result is one
key, which each frame clears, the reduction raises, and the CPU reads. The picture is an image of the app's own. With
`--window` the target is a swapchain image made with no storage usage ([Lesson 37](lesson:37#step-16), Step 16). So the
shader paints the picture, and the frame blits it onto the target. `vkCmdBlitImage` copies it there and converts
between the two formats ([Lesson 56](lesson:56#step-3), Step 3).

```
size_t skyBytes = 484 * 484 * sizeof(uint32_t);   // 937024: one brightness of 4 bytes a pixel
uint32_t unset = 0xFFFFFFFF;                      // above every key: a pixel's largest is 0xFFFF930F
uint32_t place = unset & 0x3FFFF;                 // 262143: (299, 541), below the sky's last row, 483
```

**The contract.** The sky in a `HostBuffer` with storage usage; the result, a `HostBuffer` of one `uint32_t` holding
`0xFFFFFFFF`, with storage and transfer destination usage; the picture, 484 by 484, `R8G8B8A8_UNORM`, storage and
transfer source usage. A failure comes back as it was.

`0xFFFFFFFF` is there to show a mistake: no `atomicMax` can lower it, so a frame that forgets to clear the result draws
no ring.

@byhand
Q: The result made without transfer destination usage?
A: Stage 4: the layer 1.4.357 reports at the frame's clear "vkCmdFillBuffer(): dstBuffer (VkBuffer [...][result]) was created with VK_BUFFER_USAGE_2_STORAGE_BUFFER_BIT but requires VK_BUFFER_USAGE_2_TRANSFER_DST_BIT." (run a19).
Q: The picture made without storage usage?
A: Stage 4. An image made only for copies has no view (`Resources/Image.hpp`), so the layer reports the set's write: "pDescriptorWrites[2].pImageInfo[0].imageView is VK_NULL_HANDLE, and descriptorType is VK_DESCRIPTOR_TYPE_STORAGE_IMAGE.", then two errors at `vkCmdDispatch`, `VUID-vkCmdDispatch-None-08114` (run a20).

**Also required.** The sky's storage usage (`VUID-VkWriteDescriptorSet-descriptorType-00331`) and the picture's
transfer source usage (`VUID-vkCmdBlitImage-srcImage-00219`): checked only by reading, no run here leaves them out.

**Write** the step `"buffers"`.

@details Need a reminder? A span of one value
`std::span<const uint32_t>(sky_)` views a whole vector. `std::span<const uint32_t>(&unset, 1u)` views one local value:
a pointer to it and a count of 1. `HostBuffer` copies what the span shows when it makes the buffer.
@end

@mine

@seen Still stage 3.

## Step 12 · The tree {think sim=12}

`Source/Shaders/brightest.comp`: the reduction. One invocation a pixel, in groups of 16 by 16. Each writes its pixel's
key into a shared array `best` of 256, at its place in the group, `gl_LocalInvocationIndex`. A tree leaves the group's
largest key in `best[0]`, and invocation 0 raises the result to it with `atomicMax`. 484 is not a multiple of 16, so the
last column and row of groups have invocations with no pixel:

@figure edge

The brightest star's key, followed through its group's tree on the CPU (`lane` is where the key sits):

```
uint32_t lane = 13 * 16 + 2;   // 210: pixel (482, 141) is (2, 13) in group (30, 8), whose corner is (480, 128)
uint32_t inside = 4 * 16;      // 64: only x 480 to 483 are in the sky; the other 192 lanes bring the key 0
lane = lane % 128;             // 82: stride 128: lane 82 keeps the larger of best[82] and best[210]
lane = lane % 64;              // 18: stride 64
lane = lane % 32;              // 18: stride 32: lane 18 is below it, keeps its key, and reads best[50]
lane = lane % 16;              // 2: stride 16
lane = lane % 4;               // 2: strides 8 and 4 leave it where it is
lane = lane % 1;               // 0: stride 2 moves it to best[0], and stride 1 leaves it there
```

**The contract.** Each invocation writes its key into `best`; the tree, strides 128 down to 1, keeps the larger of two
at each step; invocation 0 raises the result to `best[0]` with `atomicMax`. An invocation past the sky's edge brings the
key 0 and reaches every `barrier()`.

The [[barriers]] are Step 3's: one after the keys are written, and one ending every step of the tree, outside the `if`.
An invocation with no pixel cannot return early, since it must reach them too.

@byhand
Q: The tree starts at stride 64. Where does the star's key go?
A: Nowhere: only lanes 0 to 127 are ever compared, and it sits in lane 210. Its group gives a lesser key, the ring goes round the decoy, and three checks fail (run a16).
Q: An invocation past the edge brings `0xFFFFFFFF`. What does the result hold?
A: `0xFFFFFFFF`: every group with such invocations wins. Its low 18 bits name (299, 541), off the sky, so no ring is drawn, and the GPU's brightness reads 16383 at (299, 541) (run a05).
Q: An invocation past the edge returns at once. What happened, measured?
A: The ring went round the decoy (run a04): undefined behaviour, since those invocations miss the [[barriers]], and this GPU happened to show it.
Q: A plain store into the result, not `atomicMax`?
A: 961 groups write one place with nothing ordering them: a data race. Run a06 kept a brightness of 1569 at (353, 121); each run may keep another group's.
Q: The key without the index, the brightness alone?
A: The ring goes round the pixel 16383 names as an index, (411, 33), and the log reads "brightness 0" (run a07).

**Also required.** Version 450, local size 16 by 16 (the README; the app counts groups of 16, Step 14); bindings 0 and
1 as the README gives them, std430. With no `barrier()` at all, stage 3 stops: "The tree's steps wait for each other"
looks for `OpControlBarrier` (run a12). A [[barrier]] inside the `if` passes here (run a03, Step 3): checked only by
reading.

**Write** `brightest.comp`.

@nudge
The README names the two bindings and their blocks. How does a `shared` array get one entry for each of the group's 256
invocations?

@nudge
Which line must every invocation reach, whatever its pixel? Where does the `if` that guards the add end?

@mine

@seen Four stages pass: the shader has its [[barriers]], and the app runs. Nothing dispatches it yet, and nothing paints
the sky: the picture is the grey frame alone.

## Step 13 · The paint shader {think sim=13}

`Source/Shaders/sky.comp`: one invocation a pixel of the sky, in groups of 16 by 16. It colours the pixel by its
brightness and draws the gold ring round the pixel the result's key names, into the picture. This shader has no
`barrier()`, so an invocation past the edge may return at once. One pixel of the Milky Way, and one of the ring:

```
float t = std::sqrt(624.0f / 16383.0f);            // 0.195: the Milky Way at (85, 352), left of the decoy
float f = t / 0.5f;                                // 0.390: below 0.5, so night to glow, 0.390 of the way
float r = 11.0f + (74.0f - 11.0f) * f;             // 35.6: stored as 36
float g = 16.0f + (111.0f - 16.0f) * f;            // 53.1: stored as 53
float b = 38.0f + (165.0f - 38.0f) * f;            // 87.6: stored as 88
float d = std::hypot(470.0f - 482.0f, 141.0f - 141.0f);   // 12: pixel (470, 141) is on the ring, so gold
```

Night is `0B1026` (11, 16, 38) and glow `4A6FA5` (74, 111, 165). The picture is `rgba8`, `R8G8B8A8_UNORM`: it stores the
numbers the shader gives, with no curve, so "No ring round the next brightest" reads 36, 53, 88 at (85, 352).

**The contract.** An invocation inside the sky stores the colour of t = √(brightness / 16383): night to glow below 0.5,
glow to white below 0.85, white to warm `FFE6B3` above, each a mix across its stretch. It stores gold `FFC300` where its
distance to the pixel `key & 0x3FFFF` names is from 10 to 13. An invocation past the edge returns.

@byhand
Q: The brightest star's own pixel, 16383. Which colour?
A: t = 1, at the end of the last stretch: warm, 255, 230, 179, which "The last column of groups is covered" reads.
Q: A pixel of brightness 4096?
A: t = 0.5 exactly: the second stretch at its start, glow, 74, 111, 165.
Q: Pixels 9 to the left, and (9, 5) away: on the ring?
A: 9 away: no, below 10. (9, 5) away: yes, √106 = 10.30.
Q: The result still holds `0xFFFFFFFF`. Where is the ring?
A: Round (299, 541), below the sky: no pixel of the picture is within 13 of it, so no ring.

**Also required.** Bindings 0 and 1 as in `brightest.comp`, the result `readonly` here; binding 2 the picture, `rgba8`,
a `writeonly image2D`. Checked only by reading: a binding that does not match the set is the layer's to report, and no
run here [[moves]] one.

**Write** `sky.comp`.

@nudge
`mix()`, `sqrt()` and `distance()` are GLSL's. Which of the three stretches does an `if` and two `else if` pick?

@nudge
The index and its modulo are `uint`. What must they become before `distance()` takes them?

@mine

@seen As at Step 12: the shader exists, and nothing runs it yet.

## Step 14 · The set, the paint, and the picture on the target {think sim=14}

Two more steps of `Setup`, `"set"` and `"pipelines"`, and the paint in each frame: the picture written, then blitted
onto the middle of the grey target. The groups and the place:

```
DispatchSize groups = DispatchFor({484, 484, 1}, {16, 16, 1});                      // groups: 31 x 31 x 1
std::vector<std::string> problems = ValidateDispatch(groups, {16, 16, 1}, limits);  // empty: inside every limit
int32_t x0 = (512 - 484) / 2;                     // 14: the picture's left edge on the target, and its top
int32_t sx = x0 + 482, sy = x0 + 141;             // (496, 155): the brightest star on the target
```

`DispatchFor` rounds up and `ValidateDispatch` checks against `limits`, lavapipe's here
([Lesson 55](lesson:55#step-9), Steps 9 to 11). Rounded down instead, 30 by 30, the groups would stop at x 479.

**The contract.** `"set"` makes one set layout and one set for both shaders: binding 0 the sky and 1 the result, storage
buffers; binding 2 the picture's view in `GENERAL`, a storage image. `"pipelines"` counts 31 by 31 groups, refuses a
count past a limit with `NotSupported` and the first message, logs the count, and builds the paint pipeline.

Each frame, before the target's lines: the picture from `UNDEFINED` to `GENERAL`, the paint dispatched, the picture to
`TRANSFER_SRC_OPTIMAL`. After the clear, a barrier from the clear's write to the blit's write
([Lesson 26](lesson:26#step-25), Step 25), then the blit of the whole picture to (x0, y0), its own size,
`VK_FILTER_NEAREST`.

@byhand
Q: The picture never [[moved]] to `GENERAL`?
A: Stage 4: the submission expects the picture "to be in layout VK_IMAGE_LAYOUT_GENERAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED" (run a22).
Q: No barrier between the clear and the blit?
A: Stage 4: "vkCmdBlitImage(): WRITE_AFTER_WRITE hazard detected. vkCmdBlitImage writes to VkImage [...][Starfinder target], which was previously written by vkCmdClearColorImage." (run a21).
Q: May the reduction's pipeline use the same set layout, though `brightest.comp` names no binding 2?
A: Yes: a pipeline's layout may hold bindings its shader does not use. Both pipelines share the one set.

**Also required.** `ValidateDispatch`'s refusal never runs here: 31 by 31 is far inside every limit. Checked only by
reading.

**Write** the steps `"set"` and `"pipelines"`, and the paint and blit in the frame.

@nudge
Lesson 56's `MakeSet` built a layout, an allocator, a set and a writer. What does this set add to it?

@nudge
The blit names two corners on each side. What are the picture's two, and the target's?

@mine

@seen The sky is on the target, its stars and its Milky Way. There is no ring: the result still holds `0xFFFFFFFF`,
whose low 18 bits name (299, 541), below the sky. The frame is grey.

## Step 15 · The reduction in the frame {think sim=15}

The reduction's pipeline, and in each frame, before the paint, the reduction itself. Its shared array and its reach,
with Step 14's `limits` and `groups`:

```
bool fits = SharedMemoryFits(16 * 16 * 4, limits);   // true: 1024 bytes, of lavapipe's 32768
uint32_t reach = groups.x * 16 - 1;                  // 495: the last invocation's x; the star's 482 is inside
```

`SharedMemoryFits` ([Lesson 55](lesson:55#step-11), Step 11) compares the tree's 1024 bytes with the GPU's limit. The
result is cleared to 0, the key no pixel is below, with `vkCmdFillBuffer`, which the specification treats "as a
'transfer' operation for the purposes of synchronization barriers" (1.4.357). As a clear command it writes in the
CLEAR stage ([Lesson 26](lesson:26#step-25), Step 25). After the dispatch two readers wait: the paint shader, and the
CPU after the fence. The CPU needs `RecordHostReadBarrier` ([Lesson 26](lesson:26#step-15), Step 15), the first link
of [Lesson 16](lesson:16#step-4)'s chain of barrier, fence and invalidate (Step 4 there).

@figure frame_a

**The contract.** `"pipelines"` refuses, `NotSupported`, a GPU without room for 1024 bytes of shared memory a group,
then builds the reduction's pipeline. Each frame starts with:

- The result filled with 0.
- A barrier from the clear to the shader's storage reads and writes.
- The reduction over the same groups.
- A barrier from its storage writes to the paint shader's reads.
- `RecordHostReadBarrier` from its writes.

@byhand
Q: The groups rounded down, 30 by 30?
A: The star at x 482 is never reached: the ring goes round the decoy, the star's pixel stays black (no group paints it), and all four checks fail (run a01).
Q: The result never cleared?
A: It keeps `0xFFFFFFFF`: no ring, and the verdict is red (run a09).
Q: No barrier between the clear and the reduction?
A: Stage 4: "vkCmdDispatch(): READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer [...][result], which was previously written by vkCmdFillBuffer." (run a10).
Q: No barrier between the reduction and the paint, or none to the host's read?
A: All five stages pass, both times (runs a11 and a15): the layer reported nothing, and the key was right after the fence. The paint shader reads what the atomics wrote, and Lesson 16, Step 4 says the host barrier is needed even on coherent memory: checked only by reading.

**Also required.** `SharedMemoryFits`' refusal never runs here: 1024 bytes fit every GPU, whose minimum is 16384.
Checked only by reading.

**Write** the reduction's pipeline and its commands in the frame.

@nudge
`vkCmdFillBuffer(cb, buffer, offset, size, data)`: what are the five arguments for one `uint32_t` of 0?

@nudge
Bind the pipeline, then the set. Whose `Layout()` does the set's bind take?

@mine

@seen The gold ring is round the brightest star, at the sky's right edge; the ring is cut by the edge, since its star
is 2 pixels from it. Three of the four checks pass; the frame is still grey: nothing has been checked.

## Step 16 · The check {think sim=16}

Frame 0 reduces. Before frame 1 starts, the framework has waited for frame 0's fence, so the CPU may read the result
then. The check compares it with `expected_` and keeps a verdict, and the verdict becomes the frame's colour:

```
Colour green = Colour::FromHex(0x2E9E5B);         // green: 46, 158, 91 over 255
Colour red = Colour::FromHex(0xD62828);           // red: 214, 40, 40 over 255
uint32_t unset = 0xFFFFFFFF;                      // the result in frame 0, before any reduction has run
bool same = unset == Starfinder::Key(16383, 68726);   // false: a check in frame 0 would be red
```

@figure check

**The contract.** From frame 1, before recording anything, `Check` invalidates the result, copies its 4 bytes,
compares them with `expected_` by `==`. It logs the GPU's brightness and place and whether they are the CPU's, and keeps
the verdict. The frame's clear colour is green `2E9E5B` for a match, red `D62828` for a mismatch, grey before.

A key is a whole number, so the check is exact ([Lesson 53](lesson:53#step-1), Step 1). `Invalidate`
([Lesson 16](lesson:16#step-13), Step 13) is the chain's last link; it returns at once on this GPU's coherent memory.

@byhand
Q: The check made in frame 0 instead?
A: It reads the `0xFFFFFFFF` the result was made with: "the GPU's brightest: brightness 16383 at (299, 541), not the CPU's", red (run a14).
Q: Which frame does `RunApps` capture, and why does that show the verdict?
A: Frame 1: the spec's `args` line runs the app with `--frames 2`, and frame 1 checks frame 0's key before it clears.
Q: Which mistakes turn the frame red?
A: Every GPU-side mistake that changes the key (runs a01, a02, a04 to a09, a16), and the CPU's index swapped (a13).

**Also required.** `Invalidate` before reading: checked only by reading, since this GPU's one memory type is coherent.

**Write** `Check`, the verdict, and the colours in the frame.

@details Need a reminder? std::memcpy
`std::memcpy(&gpu, from, sizeof gpu)` copies that many bytes from `from` into `gpu`, whatever their type. It is the safe
way to read a `uint32_t` out of the bytes behind a `void*`, such as a mapping.
@end

@nudge
`Buffer::Invalidate` and `MappedData` are in `Resources/Buffer.hpp`. Which of them may fail, and what do you return
then?

@nudge
The verdict has three values. Which two `?:` choose the frame's colour from it?

@mine

@seen

## Step 17 · App B: the app, and the background {quick sim=17}

App B's first form draws the background alone, `12141C`, with a rendering. `vkCmdBeginRendering` and
`vkCmdEndRendering`, met in [Lesson 45](lesson:45) and [Lesson 57](lesson:57), are core in Vulkan 1.3 and on in your
framework's device. They name a colour attachment, its layout, and what happens to it first and last, with no render
pass object.

```
Colour background = Colour::FromHex(0x12141C);    // background: 18, 20, 28 over 255
VkClearValue clear = background.AsClearValue();   // clear.color.float32: 0.071, 0.078, 0.110, 1
```

**The contract.** `Setup` makes the device as in Step 9. Each frame:

- The target goes from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL`.
- A rendering into it, its `Area()`, one layer, load op clear to `12141C` and store op store, begins and ends.
- The target goes to its `FinalLayout()`.
- One submit.

@byhand
Q: The target never [[moved]] to `COLOR_ATTACHMENT_OPTIMAL`?
A: Stage 4: the submission expects the target "to be in layout VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED" (run b18).
Q: Left in `COLOR_ATTACHMENT_OPTIMAL`?
A: Stage 4: "to be in layout VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL" (run b19).
Q: The store op `DONT_CARE`?
A: All five checks pass (run b21): this GPU kept what was drawn. Without the store, nothing promises that it reaches the image: checked only by reading.

**Write** `main.cpp`, `Ribbons.hpp` and `Ribbons.cpp`, for the class `Apps::Ribbons`.

@mine

@seen Stopped at stage 3: the spec names `Shaders/ribbons.comp`, which Step 20 writes.

## Step 18 · What the subgroups can do, and the heights {think sim=18}

Two more steps of `Setup` and the option `--seed`. `"subgroups"` asks the GPU what its subgroups can do. Vulkan promises
only the basic subgroup operations, and only in compute shaders ([Lesson 19](lesson:19#step-2), Step 2), so arithmetic
(`subgroupInclusiveAdd`, `subgroupAdd`) is asked for. The bands' numbering needs full subgroups (Step 6), so no
subgroup may be wider than 64. `vkGetPhysicalDeviceProperties2` fills a chain ([Lesson 06](lesson:6#step-5), Step 5):
`VkPhysicalDeviceSubgroupProperties` hangs from its `pNext`, and `VkPhysicalDeviceVulkan13Properties`, which has
`maxSubgroupSize`, from that one's. `"heights"` makes 64 bands at each of 121 columns, as the README says:

```
CpuRandom random(58);                               // the README's generator, seeded with --seed's default
uint32_t h = 1 + random.Below(11);                  // 10: band 0 in column 0 (Below(11) gave 9)
h = std::clamp(h + random.Below(3), 2u, 12u) - 1;   // 9: band 0 in column 1 (Below(3) gave 0: a step down)
```

**The contract.** `"subgroups"` refuses, `NotSupported`, a GPU without `VK_SUBGROUP_FEATURE_ARITHMETIC_BIT` in compute
shaders or whose `maxSubgroupSize` is over 64, and logs the size. `"heights"` fills `heights_` (index `c * 64 + k`),
logs the tallest column, and puts them in a storage `HostBuffer`.

@byhand
Q: A band at height 1 draws a step down. At 11, a step up?
A: clamp(1 + 0, 2, 12) − 1 = 1, and clamp(11 + 2, 2, 12) − 1 = 11: every height stays from 1 to 11.
Q: What does this GPU answer?
A: Subgroups of 8, the smallest and the largest it allows: the log reads "subgroups of 8: 8 a column" (`renders/appvariants.out`). Both refusals are checked only by reading: they never run here.
Q: The tallest column, in the log?
A: "the tallest column: 404 pixels"; the shortest is 312 (`renders/numbers.out`).

**Also required.** Each structure starts with its `sType`. The heights band after band, column after column inside each
band, as the README orders them: every check reads a band at a place these numbers put it.

**Write** the option, `CheckSubgroups`, `MakeHeights` and the two steps.

@details Need a reminder? std::clamp
`std::clamp(v, lo, hi)` gives `lo` when `v` is below it, `hi` when above, else `v`. All three must be the same type:
`2u` and `12u` for a `uint32_t`.
@end

@nudge
Three structures, each with its `sType`, each `pNext` pointing at the next. Which one do you hand to the call?

@nudge
In which order are the random numbers drawn: all of one band first, or all of one column?

@mine

@seen Still stage 3.

## Step 19 · The vertices and the indices {think sim=19}

A step `"geometry"` makes the two buffers the draw reads. Each column has 65 vertices: the lower edge of each band, and
the top. The scan writes them every frame; here they start as zeros. The index buffer says which three vertices make
each triangle ([Lesson 22](lesson:22)): two triangles for each band between two neighbouring columns. One [[quad]]:

```
uint32_t b0 = 52 * 65 + 40;      // 3420: column 52, band 40's lower edge
uint32_t t0 = b0 + 1;            // 3421: its upper edge, which is band 41's lower edge
uint32_t b1 = b0 + 65;           // 3485: the same lower edge, in column 53
uint32_t t1 = b1 + 1;            // 3486
size_t vertices = 121 * 65;      // 7865: 65 a column
size_t indices = 120 * 64 * 6;   // 46080: 6 a quad, 64 quads between each two neighbouring columns
```

@figure quad

A `flat` output takes the value of the triangle's provoking vertex, its first ([Lesson 22](lesson:22#step-4), Step 4).
With `b0, b1, t0` and `b1, t1, t0`, both triangles start on the band's lower edge, so the whole [[quad]] is band 40's
colour. In a list each triangle's first index is free; a strip would alternate it between the two edges.

**The contract.** The vertex buffer holds 121 × 65 vertices of two floats, all 0, with storage and vertex usage. The
index buffer holds, for each column from 0 to 119 and each band, `b0, b1, t0, b1, t1, t0` as `uint16_t`, with index
usage.

@byhand
Q: The first triangle written `t0, b0, b1`?
A: It starts on the upper edge and takes band 41's colour: half of each [[quad]] of band 0 and of band 40 is the colour of the band above, and three checks fail (run b09).
Q: The vertex buffer made without vertex usage?
A: The framework's `BindAsVertexBuffer` stops the run on its assertion, "a buffer made without VK_BUFFER_USAGE_VERTEX_BUFFER_BIT bound as a vertex buffer", and `std::abort()` ends the app with exit code -1073740791, 0xC0000409 ([Lesson 05](lesson:5#step-18), Step 18) (run b16). Without index usage, the same at `BindAsIndexBuffer` (run b17).
Q: Do 16-bit indices hold the largest, and how large is the index buffer?
A: The largest index is 7864, below 65535; 46080 indices of 2 bytes are 92160 bytes.
Q: Why start the vertices at zeros?
A: A vertex the scan forgets is then drawn at (0, 0) in clip space, the middle of the target, where it shows (run b04, Step 20).

**Write** `MakeGeometry` and the step `"geometry"`.

@nudge
Which loop is outside, the columns or the bands, if the indices go column after column?

@nudge
`HostBuffer` takes a span of `const float` or of `const uint16_t`. Which usages does each buffer need for its two users?

@mine

@seen Still stage 3.

## Step 20 · The scan {think sim=20}

`Source/Shaders/ribbons.comp`: one group a column, one invocation a band. Each band's lower edge is the sum of the
heights under it: an exclusive prefix sum (Step 4), worked by subgroups (Step 6). Band 9 of column 0, whose first 16
heights are 10 3 2 8 1 10 6 5 and 4 8 6 6 11 4 1 1 (`renders/numbers.out`):

```
uint32_t band = 1 * 8 + 1;                            // 9: lane 1 of subgroup 1, with subgroups of 8
uint32_t upToHere = 4 + 8;                            // 12: bands 8 and 9, subgroup 1's running total at lane 1
uint32_t before = 10 + 3 + 2 + 8 + 1 + 10 + 6 + 5;    // 45: subgroup 0's total, bands 0 to 7
uint32_t lower = before + upToHere - 8;               // 49: band 9's own height, 8, taken off
float x = (16 + 4 * 0) / 256.0f - 1.0f;               // -0.9375: column 0, 16 pixels from the left
float y = (488 - 49) / 256.0f - 1.0f;                 // 0.715: 439 pixels down
```

@figure bscan

`upToHere` is `subgroupInclusiveAdd(height)` and the subgroup's whole total is `subgroupAdd(height)`, both outside any
`if`: inside one, only the lanes that went in take part ([Lesson 19](lesson:19#step-6), Step 6). The subgroup's total
crosses to the others through a `shared` array, written by the one lane `subgroupElect()` picks.

**The contract.** The band is `gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID`. Vertex `c * 65 + band` is the
place of the sum under the band, x = 16 + 4c and y = 488 − sum, over 256, less 1. Band 63 also writes vertex
`c * 65 + 64`, the top, with its own height in.

@byhand
Q: The lower edge from the inclusive total, its own height left in?
A: Every band rises by its own height: band 0 starts at y = 477, the baseline is bare, and three checks fail (run b01).
Q: A subgroup counts its own total among those before it? Counts none?
A: Its own: every band rises, 0 of 5 pass (run b02). None: each subgroup stacks from the baseline, three fail (run b05).
Q: `subgroupAdd` inside the `subgroupElect()` branch?
A: Only the lane `subgroupElect()` picks takes part ([Lesson 19](lesson:19#step-6), Step 6), so a subgroup's total is that lane's height alone. Every band above the first subgroup [[sinks]]: band 40's pixel and the top's show the background (run b06).
Q: The subgroup size written in as 32? The band numbered by `gl_LocalInvocationIndex`?
A: 32: bands are read and written at the wrong places, three checks fail (run b08). `gl_LocalInvocationIndex`: passes here (run b07), since on this GPU the two numberings agree; Vulkan does not promise that. Checked only by reading.
Q: Band 40 of column 52: where are its edges?
A: 219 under it and 11 its own: from y = 269 up to 258, at x = 224 (`renders/numbers.out`).

**Also required.** `#extension GL_KHR_shader_subgroup_arithmetic : require`, local size 64; bindings as the README
gives them. Stage 3 looks for `OpGroupNonUniformIAdd` (run b15) and for an `OpControlBarrier` anywhere in the shader
(run b03): without either, it stops. Where the [[barrier]] sits, after the totals are written, is checked only by
reading.

**Write** `ribbons.comp`.

@nudge
Which subgroups' totals does band 9 need from the shared array, and which must it leave out?

@nudge
`before + upToHere - height` in `uint`: can it go below 0?

@mine

@seen Four stages pass: the shader has its subgroup operations and its [[barrier]]. The picture is the background: two
of the five checks pass, both about places nothing covers yet.

## Step 21 · The set, and the scan in the frame {quick sim=21}

Steps `"set"` and `"pipelines"`, and the scan at the start of each frame. The column is the group, so 121 groups of 64,
with no edge to round. The scan writes with storage writes in the compute stage; the draw will read with vertex
attribute reads at the vertex input stage, so a barrier from the first to the second orders them.

**The contract.** One set: the heights at binding 0 and the vertices at binding 1, both whole storage buffers. Each
frame first binds the scan's pipeline and the set, dispatches 121 by 1 by 1, then records a barrier from
`COMPUTE_SHADER` storage writes to `VERTEX_ATTRIBUTE_INPUT` vertex attribute reads.

@byhand
Q: 120 groups, one column short?
A: All five checks pass (run b22). Column 120 is never scanned, so its vertices keep the zeros they start with (Step 19), the middle of the target. The last quad of every ribbon reaches from x = 492 to (256, 256). The checks look at x = 28 to 276 (`Apps/58b/expected.spec`), and at x = 276 those quads come no lower than y = 276. Checked only by reading: no picture of this run is kept.
Q: No barrier before the draw?
A: All five stages pass (run b13): the layer reported nothing. The draw reads what the scan wrote: checked only by reading.

**Write** `MakeSet`, `MakePipelines` with the scan's pipeline, and the scan in the frame.

@mine

@seen As at Step 20: the scan writes the vertices, and nothing draws them yet.

## Step 22 · The ribbons' two shaders {think sim=22}

`Source/Shaders/ribbons.vert` and `ribbons.frag`. With indices, `gl_VertexIndex` is the index the index buffer gave,
`c * 65 + e`, so a vertex's edge is that modulo 65, and edge e is band e's lower edge. Four colour stops run from the
bottom band to the top: `5A2A82`, `C2357F`, `F28C28` and `FFE8A3`, at bands 0, 21, 42 and 63. Band 40's colour:

```
uint32_t band = std::min(3420u % 65u, 63u);   // 40: vertex 3420 is column 52's edge 40
float t = band / 63.0f * 3.0f;                // 1.905: between stop 1 (C2357F) and stop 2 (F28C28)
uint32_t i = std::min(uint32_t(t), 2u);       // 1
float r = 194 + (242 - 194) * (t - i);        // 237.4: stored as 237
float g = 53 + (140 - 53) * (t - i);          // 131.7: stored as 132
float b = 127 + (40 - 127) * (t - i);         // 48.3: stored as 48; band 40 is even, so not darkened
```

**The contract.** The vertex shader gives a vertex the colour of band min(e, 63), mixed between stops, times 0.8 for an
odd band, as a `flat` output, and its position with 0 and 1. The fragment shader writes its `flat` input with alpha 1.

The fragment shader's `flat` input decides: "Interpolation decorations can be present on input and output variables in
pre-rasterization shaders but have no effect on the interpolation performed" (1.4.357, Interpolation Decorations). The
vertex shader's says the same, for the reader.

@byhand
Q: Band 63's colour?
A: t = 3, i = 2, the fraction 1: stop 3, 255, 232, 163, times 0.8 since 63 is odd: 204, 186, 130.
Q: The top vertex, edge 64?
A: min(64, 63): band 63's colour. It is never a triangle's first vertex, so it colours nothing.
Q: Neither `flat`?
A: Each pixel blends the colours of its triangle's vertices: three checks fail, "Each ribbon is one colour" among them (run b10).

**Write** `ribbons.vert` and `ribbons.frag`.

@nudge
`gl_VertexIndex` is an `int`. What must it become before `%`?

@nudge
Four stops in a constant array: what is `i + 1` at band 63, and why is that still inside it?

@mine

@seen As at Step 21: the shaders exist, and nothing draws yet.

## Step 23 · The pipeline, and the draw {think sim=23}

The draw: Lesson 21's graphics pipeline builder, and one indexed draw of every index inside the frame's rendering. The
index buffer's size, read as 16-bit indices and as 32-bit:

```
size_t indexBytes = 46080 * sizeof(uint16_t);   // 92160: the index buffer
size_t asUint32 = 46080 * 4;                    // 184320: what a draw of 32-bit indices would read
```

@figure frame_b

**The contract.** `"pipelines"` also builds the draw's pipeline: the two shaders, one vertex binding of 8 bytes with one
attribute of `R32G32_SFLOAT`, a triangle list, `CullMode::None`, one colour attachment of `TargetFormat()`. Inside the
rendering: `SetViewportAndScissor`, the pipeline, `BindAsVertexBuffer`, `BindAsIndexBuffer` as `VK_INDEX_TYPE_UINT16`,
and `vkCmdDrawIndexed` of every index, one instance.

Viewport and scissor are dynamic, the builder's default, so they are set inside the rendering, before the draw.
`BindAsVertexBuffer` and `BindAsIndexBuffer` are [Lesson 21](lesson:21#step-26)'s (Step 26).

@byhand
Q: Bound as `VK_INDEX_TYPE_UINT32`?
A: Stage 4: "vkCmdDrawIndexed(): index size (4) * (firstIndex (0) + indexCount (46080)) + binding offset (0) = an ending offset of 184320 bytes, which is greater than the index buffer size (92160)." (`VUID-vkCmdDrawIndexed-robustBufferAccess2-08798`, run b11).
Q: Drawn as a triangle strip?
A: Every index after the second makes a triangle with the two before it: "Each ribbon is one colour" fails (run b12).
Q: No viewport and scissor?
A: Stage 4: "Dynamic viewport(s) (0x1) are used by pipeline state object, but were not provided via calls to vkCmdSetViewport()", and the same for the scissor (run b20).
Q: Back faces culled, the builder's default?
A: All five checks pass (run b14): in Step 19's order every triangle winds the way the builder counts as the front. Culling off is for a shape with no back: checked only by reading.

**Write** the draw's pipeline and the draw.

@nudge
`CullMode` is in `Pipelines/GraphicsPipelineBuilder.hpp`. Which builder calls name the vertex's one binding and its one
attribute?

@nudge
`vkCmdDrawIndexed` takes a count of indices as a `uint32_t`. Where does that count come from?

@mine

@seen

# Run it

## Step 24 · Run it {quick}

```
RunApps.bat 58
```

**Done when** both apps pass all five stages. `RunApps` was run here on Windows 11, with lavapipe (llvmpipe, a software
GPU; Vulkan 1.4.318), validation layer 1.4.357 and the course's reference framework in place of yours (What you see now,
at each step). It has not been run on a hardware GPU.

`RunApps.bat 58a window` builds the app with a window and runs it with `--window`: the target is then a swapchain image,
presented to a window on the desktop. Both finished apps were run that way, each capture checked against its spec
(`renders/window.out`, with the same layer):

@terminal renders/window.out 1-16

On a GPU with other subgroup sizes App B's numbering is the one Vulkan promises (Step 6), but it was not run on one. On
a GPU whose subgroups are 64 wide a column is one subgroup, so a mistake in the totals across subgroups (run b05) would
pass there.

Then play: App A takes another `--seed` or `--stars` (the two placed stars stay), and App B another `--seed`.

@box At work
Reductions and prefix sums give the brightness of a frame for its exposure, the brightest pixel for a light probe,
counts of what survived culling, the place in an array of each survivor. A test of one checks the exact answer for
integers and a bound for floats (Lesson 53), with an input whose values differ, as App A's do. In a sky where every
pixel were equally bright, a reduction that compared the wrong partner would still find "the brightest".
@end

# Where this shows up next

- [Lesson 62](lesson:62) takes subgroups on as a technique: a subgroup's sum in one SPIR-V instruction, and the
  numbering of Step 6, measured.
