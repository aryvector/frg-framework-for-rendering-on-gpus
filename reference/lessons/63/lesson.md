lesson: 63
title: Ballot, shuffle, clustered
emoji: 🗳️
kind: Shader
shape: 4
time: about three hours: ten minutes of warm-up, thirty of reading with measurements, then twelve steps over two apps, each run.

# Warm-up

One fixit from Lesson 62, about ten minutes. A colleague's running totals start again every eighth place: before you
open a hint, say what `subgroupInclusiveAdd` adds up, and what it leaves out.

@fixit 62a

# Before you start

@outcome
Three more things a subgroup does with its values. A ballot: which invocations pass a test, as one mask that every
invocation holds. A clustered sum, over a few neighbours at a time. A shuffle: an invocation reading another's value.
Then two apps of yours, which `RunApps` checks. App A lays three circles as a mosaic: each tile is one workgroup,
ballots count the tile's points inside each circle, and the counts are the tile's colour. App B draws a ripple of 64
rings, whose widths two shuffles smooth four at a time and a prefix sum turns into radii.

**Time:** about three hours. Ten minutes of warm-up, thirty of reading with measurements, then twelve steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A ballot {background}

`subgroupBallot(condition)` gives every invocation of a subgroup the same mask, a ballot: bit i is set when the
invocation whose index in the subgroup, `gl_SubgroupInvocationID`, is i had the condition true. Three counts are read
from the mask. `subgroupBallotBitCount`: how many bits are set. `subgroupBallotExclusiveBitCount`: how many are set
below this invocation's own bit. `subgroupBallotInclusiveBitCount`: the same, its own bit included. Measured in the
first subgroup of group 0, with Lesson 58's values 1, 2, 3 in turn and the condition `v == 3`. The maintainer's
`renders/measure63.cpp` ran on lavapipe on Windows 11, whose subgroups are 8 lanes ([Lesson 19](lesson:19#step-2),
Step 2). `renders/make.py` ran it, printing `renders/make.out`:

@terminal renders/make.out 1-6

Places 2 and 5 hold 3, so bits 2 and 5 are set: 0x24, a count of 2. The mask is a `uvec4`, 128 bits, because a
subgroup may be up to 128 wide; here only the lowest 8 bits of `.x` are used, and `.y` is 0.

@figure ballot

## Step 2 · A slot for each value kept {background}

A kept invocation's exclusive count is its slot: how many kept invocations come before it. Places 2 and 5 keep their
value; their slots are 0 and 1. Each writes its value at its slot, and the kept values lie in order with no gaps. That
is a stream compaction: how a GPU makes a list of what passed a test, such as the objects left after culling. The
inclusive count is one more for each kept invocation: a running count, not a slot.

A group has several subgroups, so a slot in a subgroup is only part of a place in the group's list. As in
[Lesson 62](lesson:62#step-3), Step 3, one invocation of each subgroup writes its subgroup's count into shared memory;
after one [[barrier]], each kept invocation adds the counts of the subgroups before its own. The measurement keeps the
places whose value is 3, each written as its place plus 1 (so that 0 means "nothing"), from the group's first column:

@figure compaction

The four groups' compactions, compared with the same compaction worked out on the CPU:

@terminal renders/make.out 13-17

Right, all 256 columns agree. With the inclusive count for the slot, each kept value lands one column late: column 0
empty, 3 where 6 belongs. Without the counts of the subgroups before, every subgroup writes from column 0, and the last
one's values, 57, 60 and 63, are what is left there.

Without the [[barrier]], none was wrong in this run. [Lesson 62](lesson:62#step-5), Step 5 measured the same omission
giving wrong sums: there the first subgroup read totals the others had not written yet. Both fit one order, which this
GPU may have run: one subgroup after another, each to its end. No run here shows the order itself. A compaction reads
only the counts of the subgroups before its own, already written in that order. Vulkan promises no such order: the
[[barrier]] is what makes the counts a subgroup reads its own group's, on any GPU.

## Step 3 · A clustered sum {background}

`subgroupClusteredAdd(v, n)` sums `v` over clusters of `n` consecutive invocations of the subgroup, by
`gl_SubgroupInvocationID`, and gives each invocation its cluster's sum. `n` is a constant power of 2:

@terminal renders/make.out 7-9

Clusters of 4 sum places 0 to 3 to 7, and 4 to 7 to 8. Clusters of 8 are the whole subgroup here, 15: what
`subgroupAdd` gives. A cluster wider than the subgroup is undefined. The SPIR-V specification, 1.6 revision 8, says at
`OpGroupNonUniformIAdd`: "If ClusterSize is greater than the size of the scope, executing this instruction results in
undefined behavior". The scope is the subgroup. On a GPU of 4-wide subgroups, clusters of 8 would be undefined.

## Step 4 · A shuffle {background}

`subgroupShuffleXor(v, m)` gives each invocation the `v` of the invocation whose `gl_SubgroupInvocationID` is its own
XOR `m`. With 1, neighbours swap: 0 and 1, 2 and 3. With 2, each reads two places away, in blocks of 4. With 4, four
places away:

@terminal renders/make.out 10-12

@details Need a reminder? XOR
XOR (`^` in C++ and GLSL) compares two whole numbers bit by bit: a bit of the result is 1 where the two numbers' bits
differ, 0 where they match. 5 is 101 in binary, so 5 XOR 1 is 100, 4; 5 XOR 2 is 111, 7; 5 XOR 4 is 001, 1. XOR with
1 flips bit 0, with 2 bit 1, with 4 bit 2, and leaves the other bits as they are.
@end

@figure clusters

Two shuffles in a row make a sum. After `v + subgroupShuffleXor(v, 1)`, each invocation holds its pair's sum: places 0
to 3 hold 3, 3, 4, 4 (line 2's values plus line 10's). Shuffle that sum by 2 and add, and each holds the sum of its
four: 3 + 4 = 7 for places 0 to 3, 8 for places 4 to 7. Line 8's `subgroupClusteredAdd(v, 4)` gave the same. Four
invocations whose indices differ only in their two lowest bits are a [[quad]]. The two exchanges are called a
butterfly, from the shape of its arrows. Drawn for App B's first four rings (Step 6), whose widths are 11, 16, 17 and
13:

@figure butterfly

XOR 1 and XOR 2 change only the two lowest bits of an index, so the partners stay inside the [[quad]], and a subgroup
of 4 or more holds every partner. Vulkan promises 4 or more only to some devices (below), so App B asks the size first.

@details Deeper: why shuffle by hand, and which sizes are promised
A device reports shuffles and clustered operations as separate abilities. `VK_SUBGROUP_FEATURE_SHUFFLE_BIT` "specifies
the device will accept SPIR-V shader modules containing the GroupNonUniformShuffle capability".
`VK_SUBGROUP_FEATURE_CLUSTERED_BIT` says the same of the clustered capability (the specification, 1.4.357, at
`VkSubgroupFeatureFlagBits`). A butterfly runs wherever shuffles do. The size: `subgroupSize` "must be greater than or
equal to 4" if `supportedOperations` includes `VK_SUBGROUP_FEATURE_QUAD_BIT` or the feature
`shaderSubgroupUniformControlFlow` is enabled; otherwise the promise is only that it "is at least 1" (1.4.357, at
`VkPhysicalDeviceSubgroupProperties`).
@end

## Step 5 · What App A draws: a ballot mosaic {background}

The target, 512 by 512, is 32 by 32 tiles of 16 by 16 pixels. A tile is one workgroup of 8 by 8 invocations. Each
invocation owns a block of 2 by 2 pixels and tests one point, the middle of its block, against three circles of radius
150, red, green and blue. Their centres are 80 pixels from the middle, turning 20 degrees a frame. A tile's red is how
many of its 64 points lie inside the red circle, over 64; its green and blue the same for the other two. Where
circles overlap, their colours add: yellow, cyan, magenta, and white where all three meet.

A ballot counts (Step 1), but only within its subgroup, and here a tile of 64 is 8 subgroups. So, as in Step 2, one
invocation of each subgroup writes its subgroup's counts into shared memory ([Lesson 57](lesson:57#step-1), Step 1),
all wait at one [[barrier]], and every invocation adds up the entries. Tile (12, 29) against the green circle in the
captured frame:

@figure tile

Which invocations share a subgroup is the GPU's choice. Run a05 of Step 7 colours each block by its own subgroup's
count instead of the tile's. `renders/rows.out` holds tile (12, 29)'s 8 by 8 blocks read from its capture, each as
its green count out of 64. Each row of the tile is one subgroup here:

@terminal renders/rows.out 1-9

`RunApps` captures frame 3, where the circles have turned 60 degrees. The whole picture, worked out on the CPU
(`renders/model63a.py`), equals the capture at all 262144 of its pixels:

@terminal renders/models.out 1-3

## Step 6 · What App B draws: a shuffle ripple {background}

App B draws 64 rings around the middle of the target, ring 0 at the centre. Ring i is `10 + swell + jitter` pixels
wide: the swell, `round(4 sin(2π i / 16))`, rises and falls every 16 rings; the jitter, -4 to 4, comes from a hash
of the ring and a seed (the README gives the hash). Smoothed, each ring's width becomes the mean of its [[quad]]'s
four, by Step 4's butterfly. Each ring's inner radius is the sum of the widths inside it, an
exclusive prefix sum ([Lesson 58](lesson:58#step-4), Step 4). 64 rings are 8 subgroups here, so that sum goes through
shared memory, in Lesson 58's rounds. Widths and radii are kept in quarter pixels, whole numbers, so every sum is
exact. A width as made is 4 times its pixels. The sum of a [[quad]]'s four widths in pixels is their mean in quarter
pixels.

@figure rings

A fragment shader draws the rings, on one triangle that covers the whole target, from [Lesson 21](lesson:21)'s
builder. Each pixel finds the ring its distance from the centre falls in, as made left of the centre and smoothed
right of it. Where the halves meet, every fourth ring lines up. On the CPU (`renders/model63b.py`), the picture is the
capture to within one level of 255 at every pixel; the 109 pixels one level off are probably a cosine rounded
differently, a cause not measured:

@terminal renders/models.out 4-9

## Step 7 · Measured: what each mistake looks like {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's [[reference]] framework,
on Windows 11 with lavapipe (llvmpipe, a software GPU). Validation layer 1.4.357 had its synchronisation checks on.
The mistakes are `renders/variants/*.patch`. Every line the runs printed, less the Why and Hint paragraphs and the
blank lines, is in `renders/appvariants.out`. Each run there ends with its exit code and two lines of the app's log:
the subgroup size and the first validation error, if any. The framework's messenger logs each error the layer reports
and lets the call go on; the app then fails at its end, so `RunApps` stops at stage 4. Each build step's By-hand answers
name these runs.

Five runs pass every stage: a09, a16, b08, b13 and b16. Two more pass some checks and fail others by what memory held:
a07 and a08 read entries of the shared array that nothing wrote. Each was run four times (`renders/appvariants.out`
and `renders/repeats.out`): a07 passed {os|1 or 3|4, 5 or all 6} of the 6 checks, a08 {os|0 or 1|1 or 2}. The step each belongs to says why, and
what is then checked only by reading.

Both apps were also run at a second subgroup size: llvmpipe with 128-bit vectors (`LP_NATIVE_VECTOR_WIDTH=128`) has
subgroups of 4. Each app logged the size, and both passed every check:

@terminal renders/appvariants.out 19-38

The shaders ran 4 wide, as the device reported. In run a05 at that size, a full tile is 16 of 255, 4 of 64, where 8
wide it is 32 (`renders/appvariants.out`, lines 718 to 744). In `renders/rows.out`, lines 10 to 18, each half row is a
subgroup. Subgroups of 16 to 128, which other GPUs have, could not be tried here.

@details Deeper: all 44 runs
| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 63 | each count from `subgroupBallotExclusiveBitCount` | stage 5, 0 of 6 | all six: every tile black |
| a02 | 63 | each count from `subgroupBallotInclusiveBitCount` | stage 5, 1 of 6 | all but the one hit |
| a03 | 63 | the hits counted with `subgroupAdd`, no ballot | stage 3 | "The hits are counted with a ballot", "The ballot's bits are counted" |
| a04 | 63 | `bitCount` of the mask's `.x` only | stage 3 | "The ballot's bits are counted" |
| a05 | 57 | each block coloured by its own subgroup's count | stage 5, 0 of 6 | all six: a full tile 32 of 255 |
| a06 | 57 | no [[barrier]] | stage 3 | "The subgroups' counts are shared with a [[barrier]]" |
| a06, picture | 57 | the same, with stage 3's [[barrier]] check left out of the spec | stage 5, 1 of 6 | all but the white tile |
| a07 | 57 | all 64 entries added, not `gl_NumSubgroups` | {os|stage 5, 1 or 3 of 6, by run|passes, or stage 5, 4 or 5 of 6, by run} | {os|three to five|none, one or two}: tiles 255 in every channel |
| a08 | 57 | each count written at `gl_SubgroupInvocationID` | stage 5, {os|0 or 1|1 or 2} of 6, by run | {os|five or six|four or five} |
| a09 | 57 | the [[barrier]] inside the `if` on `subgroupElect()` | passes, 6 of 6 | none |
| a10 | 32 | the C++ `Circle` without its padding | stage 4 | a validation error at `vkCreateComputePipelines` |
| a11 | 32 | frame 0's circles pushed every frame | stage 5, 1 of 6 | all but the white tile |
| a12 | 32 | a push range of 16 bytes | stage 4 | validation errors at the pipeline and at each push |
| a13 | 32 | no `vkCmdPushConstants` | stage 4 | a validation error at each dispatch |
| a14 | 32 | the set layout made without the push flag | stage 4 | validation errors at each push and each dispatch |
| a15 | 32 | the device made without `VK_KHR_push_descriptor` | stage 4 | a validation error, and the push refused: exit code 1 |
| a16 | 63 | the groups counted for 8 x 8 pixels: 64 x 64 | passes, 6 of 6 | none |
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
| b08 | 62 | the ring from `gl_LocalInvocationIndex` | passes, 6 of 6 | none |
| b09 | 21 | the triangle's corners at -1 and 1 | stage 5, 2 of 6 | the four right of the centre |
| b10 | 21 | the corners clockwise | stage 5, 0 of 6 | all six: nothing drawn |
| b11 | 21 | the pipeline made for `R8G8B8A8_SRGB` | stage 4 | a validation error at the draw |
| b12 | 26 | no barrier between the dispatch and the draw | stage 4 | a synchronisation hazard at the draw |
| b13 | 58 | no [[barrier]] before round 1 | passes, 6 of 6 | none |
| b14 | 30 | the buffer's binding for the compute stage only | stage 4 | a validation error at the draw pipeline |
| b15 | 30 | the set not bound at the graphics bind point | stage 4 | a validation error at the draw |
| b16 | 45 | the attachment stored with `DONT_CARE` | passes, 6 of 6 | none |
| b17 | 26 | the target never [[moved]] to `COLOR_ATTACHMENT_OPTIMAL` | stage 4 | a validation error at the submission |
| b18 | 26 | the target left in `COLOR_ATTACHMENT_OPTIMAL` | stage 4 | a validation error at the submission |
| b19 | 21 | no viewport, no scissor | stage 4 | validation errors at the draw |

The lessons are those each mistake belongs to: this one (63), and the older ones the apps use. The images' layouts and
b12's barrier are [Lesson 26](lesson:26#step-14)'s (Steps 14 and 25). Runs b14 and b15 are the set's (Lessons 30 and
31), b16 the attachment's store (Lesson 45, Step 15), and b08 Lesson 62's place. Every check of both apps fails for at
least one mistake aimed at it.
@end

# Part 2 · Where the code goes

## Step 8 · Two apps, four and six files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/63a/Source/` (new) | `main.cpp`, `Mosaic.hpp`, `Mosaic.cpp`, `Shaders/mosaic.comp` | 9 to 14 |
| `Apps/63b/Source/` (new) | `main.cpp`, `Ripple.hpp`, `Ripple.cpp`, `Shaders/ripple.comp`, `Shaders/ripple.vert`, `Shaders/ripple.frag` | 15 to 21 |

Given: each app's `README.md` (the whole assignment, with what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21), as in [Lesson 56](lesson:56)'s two apps. App A also
uses [Lesson 57](lesson:57) (shared memory and a [[barrier]]) and [Lesson 32](lesson:32) (a push descriptor, and push
constants). App B uses [Lesson 58](lesson:58) (a prefix sum in rounds) and [Lesson 21](lesson:21) (the graphics
pipeline builder). The barriers between commands are [Lesson 26](lesson:26)'s.

`RunApps.bat 63` runs both apps, App A then App B, each through the five stages of
[Lesson 56](lesson:56#step-6), Step 6; `RunApps.bat 63a` runs App A alone. Stage 3 checks the shader the spec's
`shader` line names: App A's `mosaic.comp`, App B's `ripple.comp`. Run it before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, and a GPU that can take a ballot {think sim=9}

App A's first form runs: `Setup` makes the device and asks whether the GPU's subgroups can take a ballot; each frame
clears the target to black. The question, as the code asks it of this machine's GPU, `physical`:

```
DeviceDescription gpu = DescribePhysicalDevice(physical, VK_NULL_HANDLE);   // gpu.subgroupSize: 8 on lavapipe
SubgroupOps needed = SubgroupOp::Basic | SubgroupOp::Ballot;              // two bits: basic and ballot operations
bool can = gpu.subgroupOps.Contains(needed);                              // true: lavapipe has every subgroup operation
uint32_t perTile = 64 / gpu.subgroupSize;                                 // 8: subgroups in a tile of 64
```

`DescribePhysicalDevice` ([Lesson 10](lesson:10#step-27), Step 27) describes a GPU. Its second argument is a surface
to ask about presenting to; `VK_NULL_HANDLE` is no surface, which is all this question needs. In the app, `physical` is
`Device().PhysicalHandle()`. `subgroupOps` is a `SubgroupOps` set, and `Contains` ([Lesson 06](lesson:6#step-8),
Step 8) is true when every bit asked for is in it. A ballot is an ability the device reports: the device "will accept
SPIR-V shader modules containing the GroupNonUniformBallot capability" only when `VK_SUBGROUP_FEATURE_BALLOT_BIT` is
set (the specification, 1.4.357, at `VkSubgroupFeatureFlagBits`).

**The contract.** `Setup` is `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) of `"device"`, a device that can also
dispatch compute work, with the extension `VK_KHR_push_descriptor`, and `"subgroups"`. That step refuses a GPU without
basic and ballot operations with `NotSupported` and a sentence, or logs "subgroups of 8: 8 in a tile of 64". Each
frame clears the target to black, leaves it in `frame.Target().FinalLayout()`, and submits once.

The device is asked for with a `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16): `ComputeOperations()`, and
`RequireExtension()` of `VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME`, because Step 13 pushes a descriptor, a command of
that extension. Only a device made with it has the command ([Lesson 32](lesson:32#step-5), Step 5). The clear is
[Lesson 56](lesson:56#step-8)'s (Step 8): the target [[moves]] from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`
(`TransitionImage`, [Lesson 26](lesson:26#step-14), Step 14), is cleared, then [[moves]] to `FinalLayout()`.

@byhand
Q: The finished app's device is made without `VK_KHR_push_descriptor`. Where does `RunApps` stop?
A: Stage 4. The layer 1.4.357 reports at `vkCreateDescriptorSetLayout`: "pCreateInfo->flags contains VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT, but the VK_KHR_push_descriptor extension nor VkPhysicalDeviceVulkan14Features::pushDescriptor feature was enabled." The first frame's push is refused: "FeatureUnsupported: vkCmdPushDescriptorSetKHR is not available: the device was made without VK_KHR_push_descriptor (DeviceBuilder::AddRequiredExtension(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME))". The reference framework's `DescriptorWriter` logs it with its place, refimpl.cpp:7659 (run a15).
Q: What does the log line say at subgroups of 4, and what would it say at 32?
A: "subgroups of 4: 16 in a tile of 64", measured (`renders/appvariants.out`, line 28). At 32, "subgroups of 32: 2 in a tile of 64": arithmetic, no GPU here has 32-wide subgroups.
Q: A GPU's subgroups have no ballot. What happens?
A: `"subgroups"` returns `NotSupported`; `RunSteps` logs which step failed and why, and the framework ends the run with exit code 1. Checked only by reading: lavapipe has every subgroup operation.

**Also required.** The class `Apps::Mosaic` in `Source/Mosaic.hpp` and `Source/Mosaic.cpp`; `main.cpp` only runs it (the
README's names). `ComputeOperations()`: no run here leaves it out, so it is checked only by reading.

**Write** `main.cpp`, `Mosaic.hpp` and `Mosaic.cpp`.

@nudge
[Lesson 56](lesson:56#step-8), Step 8 wrote an app of the same shape. Which parts change here, besides the names?

@nudge
`DeviceFeatureSet` cannot be copied. In what order do you make it, ask it for what it needs, and hand it to
`CreateDevice`?

@mine

@seen Stopped at stage 3: the spec names `Shaders/mosaic.comp`, which Step 10 writes.

## Step 10 · The shader: a ballot in each subgroup {think sim=10}

`Source/Shaders/mosaic.comp`, in a first form: one invocation a block of 2 by 2 pixels, in groups of 8 by 8, one group
a tile. Each invocation tests its point against the three pushed circles and takes three ballots, one a circle; their
bit counts are its subgroup's counts, which for now colour its block. Row 4 of tile (12, 29), against the green circle
of frame 3 (centre (256, 336)), on the CPU:

```
int x = 2 * (12 * 8 + 1) + 1, y = 2 * (29 * 8 + 4) + 1;   // (195, 473): the point of invocation (1, 4) of the tile
int dx = x - 256, dy = y - 336;                           // (-61, 137): from the green circle's centre
bool hit = dx * dx + dy * dy <= 150 * 150;                // true: 3721 + 18769 = 22490, at most 22500
uint32_t mask = 0xFE;                                     // row 4's ballot: bits 1 to 7; point 0, at x 193, is outside
uint32_t count = std::popcount(mask);                     // 7: subgroupBallotBitCount, the same in all 8 invocations
uint32_t below = std::popcount(mask & 0x07);              // 2: invocation 3's exclusive count, bits 1 and 2: a slot
```

Invocation (x, y) of the whole dispatch owns the block whose top-left pixel is (2x, 2y); its point is (2x + 1, 2y + 1).
Points and centres are whole numbers, so the test is exact on every GPU. A ballot counts only the invocations that
reach it ([Lesson 62](lesson:62#step-3), Step 3), so every invocation takes all three, before any `if`. One whose block
lies outside the image (none, at 512 by 512) votes `false`.

@details Need a reminder? std::popcount and masks
`std::popcount(m)` (header `<bit>`, C++20) counts the bits set in an unsigned number. A hex digit is 4 bits: 0xFE is
1111 1110, 7 bits. `m & 0x07` keeps bits 0 to 2 and clears the rest.
@end

**The contract.** Each invocation's three hits: its point inside or on each circle, tested exactly. Three ballots, one
a circle, give every invocation its subgroup's three counts. For now the block's colour is those counts over 64. Every
pixel whose x or y is a multiple of 16 is the grout, (0.16, 0.16, 0.19).

@byhand
Q: The hits counted with `subgroupAdd` of 1 for each hit, no ballot?
A: The same number, so no picture can tell. Stage 3 stops: "The hits are counted with a ballot" looks for `OpGroupNonUniformBallot` (run a03).
Q: `bitCount` of the mask's `.x` alone?
A: The same number at 8 wide. Stage 3 stops: "The ballot's bits are counted" looks for `OpGroupNonUniformBallotBitCount` (run a04).
Q: Pixel (264, 248), which "A tile inside all three circles is white" reads: which tile, and is it grout?
A: Tile (16, 15); 264 % 16 and 248 % 16 are both 8: the tile's middle, not grout.

**Also required.** `#extension GL_KHR_shader_subgroup_ballot : require`; local size 8 by 8; binding 0 and the push
block as the README gives them. The return of an invocation outside the image comes after the counts (Step 11 puts a
[[barrier]] before it).

**Write** `mosaic.comp`.

@nudge
The point and the centre are whole numbers. Which comparison tests "inside or on the circle" with no square root?

@nudge
Which lines must every invocation reach, even one whose block lies outside the image?

@mine

@seen Stage 3 runs, and stops at the [[barrier]]'s check, which Step 11 meets. The picture is checked once stage 3
passes.

## Step 11 · The tile's count, through shared memory {think sim=11}

`mosaic.comp` again. Step 10's counts are each subgroup's own. Now one invocation of each subgroup writes its three
counts into a `shared` array at `gl_SubgroupID`, every invocation waits at one `barrier()`, and each adds the entries
of the group's subgroups. Tile (12, 29)'s green, its rows' counts as `renders/rows.out` shows them:

```
uint32_t entry[8] = {8, 8, 8, 8, 7, 4, 2, 0};      // the shared entries 0 to 7: one row of the tile a subgroup, here
uint32_t tile = 0;                                 // the sum starts at 0
for (uint32_t s = 0; s < 8; ++s) tile += entry[s]; // 45: gl_NumSubgroups is 8 here
float green = tile / 64.0f;                        // 0.703: stored as 179, what the second circle's check reads
```

`subgroupElect()` ([Lesson 62](lesson:62#step-3), Step 3) is true in one invocation of the subgroup, so each entry has
one writer. Every invocation holds the same counts, but each writing them would be several writes of one entry with
nothing ordering them: a data race ([Lesson 58](lesson:58#step-6), Step 6). Every entry must be written before any is
read: `barrier()` ([Lesson 57](lesson:57#step-3), Step 3), reached by every invocation of the group, so outside any
`if`. The array has 64 entries: a group of 64 has at most 64 subgroups, of one invocation each.

**The contract.** Each subgroup's three counts reach its own entry of a `shared` array, written once, by one
invocation; every entry is written before any is read, and every invocation reaches that wait. The tile's counts, the
sum of the entries of this group's subgroups, colour every block. The return outside the image comes after the wait.

@byhand
Q: Each count from `subgroupBallotExclusiveBitCount`?
A: The elected invocation is the lowest of its subgroup ([Lesson 62](lesson:62#step-3), Step 3), so no bit lies below its own: its exclusive count is always 0. Every tile is black, and all six checks fail (run a01).
Q: From `subgroupBallotInclusiveBitCount`?
A: The elected invocation's own bit only, 1 or 0 for each subgroup. Tile (16, 15) lies inside all three circles, so each of its 8 subgroups adds 1: the white tile reads 8 of 64, 32 of 255, and five checks fail (run a02).
Q: Step 10's stand-in left in: each block coloured by its own subgroup's count?
A: A full tile is its subgroup's 8 of 64, 32 of 255, and all six checks fail (run a05).
Q: All 64 entries added, not `gl_NumSubgroups`?
A: Entries 8 to 63 are never written, and shared memory "starts with whatever was there" ([Lesson 57](lesson:57#step-5), Step 5). {os|Here they held large numbers: checked tiles read 255 in every channel, and the run passed 1 or 3 of the 6 checks in four runs|In three of four runs here some held large numbers: one or two checked tiles read 255 in every channel, and 4 or 5 of the 6 checks passed. In the other run all 6 passed} (run a07; `renders/repeats.out`).
Q: Each count written at `gl_SubgroupInvocationID`?
A: The elected invocation's index in its subgroup is 0 here, so every subgroup writes entry 0. Entries 1 to 7 are never written: {os|0 or 1|1 or 2} of the 6 checks passed in four runs (run a08; `renders/repeats.out`).
Q: No `barrier()`, with stage 3's check left out of the spec?
A: Five checks fail; the one-hit tile reads 76 where 4 belongs. What fits is an entry read before its subgroup wrote it, still holding another group's count (run a06, picture; the same in three more runs, `renders/repeats.out`).
Q: The [[barrier]] inside the `if`?
A: Only one invocation of each subgroup reaches it: undefined behaviour (Lesson 57, Step 3). This GPU ran it right, and all six checks pass (run a09). Checked only by reading.

**Also required.** With no `barrier()` at all, stage 3 stops: "The subgroups' counts are shared with a [[barrier]]"
looks for `OpControlBarrier` (run a06). At 512 by 512 no invocation is outside the image, so a return before the
[[barrier]] shows nowhere here: checked only by reading.

**Write** the shared array, the elected write, the [[barrier]] and the sum.

@nudge
Where does the `if` on `subgroupElect()` end, and where does the [[barrier]] go?

@nudge
Which built-in says how many subgroups this group has?

@mine

@seen All five stages run, and the picture is black: nothing runs the shader yet (Steps 12 and 13), and the target
holds Step 9's clear.

## Step 12 · The mosaic image, and a pipeline that pushes {think sim=12}

Two more steps of `Setup`: `"mosaic"` makes the image the shader writes, and `"pipeline"` makes a set layout for
pushing, counts the groups and builds the compute pipeline with a push-constant range. The circles' C++ struct must be
laid out as the shader's block, and the groups must cover the target. In the answer, inside the class `Mosaic`, one
circle's struct is `Circle` and the three together are `Circles`; yours may have other names:

```
size_t one = sizeof(Mosaic::Circle);          // 16: centre at 0, radius at 8, padding at 12; the second circle at 16
size_t all = sizeof(Mosaic::Circles);         // 48: the push range, from offset 0
DispatchSize groups = DispatchFor({512, 512, 1}, {16, 16, 1});   // 32 x 32 x 1: one group a tile
```

The shader's block is three `Circle`s laid out by std430: the `vec2` at 0, the `float` at 8, and the struct aligned as
its `vec2`, to 8 bytes, so 12 bytes round up to 16. A C++ struct of a `glm::vec2` and a `float` is 12 bytes, so the
C++ `Circle` adds a padding `float`. `DispatchFor` is [Lesson 55](lesson:55#step-9)'s (Step 9).

The target cannot be stored to with `--window`: a swapchain image is `B8G8R8A8_UNORM`, made without storage usage
([Lesson 56](lesson:56#step-3), Step 3). So the shader writes the mosaic, which Step 14 blits onto the target. Only a
push set layout's set may be pushed ([Lesson 32](lesson:32#step-6), Step 6): no pool, and no set allocated.

**The contract.** `"mosaic"`: an image of the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source.
`"pipeline"`: a set layout of one storage image at binding 0 for the compute stage, made with
`VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR`; the group count from `DispatchFor`, kept and logged. The
compute pipeline uses `Shaders/mosaic.comp`, that set layout, and a push range of the three circles' size from 0
for the compute stage.

@byhand
Q: The C++ `Circle` without its padding?
A: 12 bytes, 36 for the three. Stage 4 stops on the layer 1.4.357's report at `vkCreateComputePipelines`: "pCreateInfos[0].stage shader [VK_SHADER_STAGE_COMPUTE_BIT] has a push constant buffer Block with range [0, 44] which is outside the VkPushConstantRange of [0, 36]." The run goes on to its end: the framework's messenger lets the call through (run a10).
Q: A push range of 16 bytes?
A: The same report with "[0, 16]", and an error at each frame's push (`VUID-vkCmdPushConstants-offset-01795`) (run a12).
Q: The set layout made without the push flag?
A: Stage 4: the push names a set layout "which is not a push descriptor set layout (it was not created with VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT)", and each dispatch finds set 0 never bound (`VUID-vkCmdDispatch-None-08600`) (run a14).
Q: The groups counted for 8 by 8 pixels?
A: 64 by 64 groups. Those past the image have no block inside it and store nothing, so all six checks pass, at four times the groups (run a16). Checked only by reading.

**Also required.** The mosaic's storage usage (`VUID-VkWriteDescriptorSet-descriptorType-00339`) and transfer source
usage (`VUID-vkCmdBlitImage-srcImage-00219`), and binding 0's type and stage: no run here changes them, so each is
checked only by reading.

**Write** the structs, and the `"mosaic"` and `"pipeline"` steps.

@nudge
[Lesson 56](lesson:56#step-11)'s set layout was made with a builder. Which call of the builder adds a flag?

@nudge
Every frame dispatches the group count. Where does the app keep it, and what does the log line need from it?

@mine

@seen The same black picture: `Setup` builds the pipeline now, but no frame uses it until Step 13.

## Step 13 · The circles pushed, and the dispatch {think sim=13}

The app's three options, the circles of a frame, and the first half of each frame. Frame 3's red circle, as the code
works it out:

```
float degrees = 20.0f * 3 + 120.0f * 0;              // 60: --spin 20, frame 3, circle 0
float a = degrees * 3.14159265f / 180.0f;            // 1.047: in radians
float x = std::round(256 + 80 * std::sin(a));        // 325: 256 + 69.28, rounded
float y = std::round(256 - 80 * std::cos(a));        // 216: 256 - 40
```

Angle 0 is straight up, and the image's y grows down, so the angle turns clockwise on the screen. Whole pixels keep the
shader's tests exact. `AddOption` (`Framework/App.hpp`), called in the constructor, ties an option to a member, so the
member's starting value is the default. `vkCmdPushConstants` (push constants, [Lesson 04](lesson:4#step-1), Step 1)
copies the 48 bytes into the command buffer as it is recorded: each frame's circles are its own, with no buffer to
update. `PushDescriptors`
([Lesson 32](lesson:32#step-14), Step 14) records a `DescriptorWriter`'s writes as set 0 the same way.

**The contract.** Options `--radius` (150), `--spread` (80), `--spin` (20). In frame f circle k is at
`spin × f + 120 × k` degrees, centre (w / 2 + spread sin, h / 2 - spread cos), rounded. Each frame, before the target's
lines: the mosaic from `UNDEFINED` to `GENERAL`, the pipeline bound, the mosaic's view pushed as set 0 (`GENERAL`, a
storage image), the frame's circles pushed, the group count dispatched. A failed push is returned.

@byhand
Q: Green and blue in frame 3?
A: Green at 180 degrees, (256, 336); blue at 300 degrees, (187, 216): the spec's three centres.
Q: Frame 0's circles pushed every frame?
A: Frame 3 shows frame 0's circles, and five checks fail (run a11).
Q: No `vkCmdPushConstants`?
A: Stage 4: at each dispatch the shader "uses push-constant statically but vkCmdPushConstants was not called yet for VkPipelineLayout 0xd000000000d bound by vkCmdBindPipeline." (`VUID-vkCmdDispatch-None-08601`) (run a13).
Q: The mosaic never [[moved]] to `GENERAL`?
A: Stage 4: the submission expects the mosaic "to be in layout VK_IMAGE_LAYOUT_GENERAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED" (run a17).

**Also required.** Set 0 is the push set layout's number (`VUID-vkCmdPushDescriptorSet-set-00365`): no run here
pushes another set, so it is checked only by reading.

**Write** the options, the circles of a frame, and the frame's first half.

@nudge
`std::sin` takes radians. What turns degrees into them?

@nudge
`PushDescriptors` may fail. What does the frame do with its result?

@mine

@seen Still black: the shader now runs each frame and writes the mosaic, but the target holds Step 9's clear until
Step 14.

## Step 14 · The mosaic on the target {quick sim=14}

The end of the frame. After the dispatch the mosaic [[moves]] to `TRANSFER_SRC_OPTIMAL`, which also makes the blit wait
for the shader's stores (`TransitionImage`, Lesson 26, Step 14). The target's clear becomes a blit of the whole mosaic
over the whole target, the same size, `VK_FILTER_NEAREST`: each pixel copied once, its format converted where the
target's differs (`B8G8R8A8_UNORM` with `--window`).

@figure frame_a

**The contract.** After the dispatch, the mosaic from `GENERAL` to `TRANSFER_SRC_OPTIMAL`. In place of the clear,
`vkCmdBlitImage` of the whole mosaic onto the whole target with `VK_FILTER_NEAREST`; the target's two moves stay.

@byhand
Q: The mosaic blitted from `GENERAL`, its move left out?
A: Stage 4. The layer reports the blit's source: "Cannot use VkImage 0x90000000009[mosaic] (layer 0, mip 0) with specific layout VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL that doesn't match the previous known layout VK_IMAGE_LAYOUT_GENERAL." It also reports "READ_AFTER_WRITE hazard detected. vkCmdBlitImage reads VkImage 0x90000000009[mosaic], which was previously written by vkCmdDispatch." (run a18).

**Write** the mosaic's last move and the blit.

@mine

@seen Every check passes: frame 3's mosaic, the circles turned 60 degrees, red at the upper right, blue at the upper
left, green below; white where all three meet.

## Step 15 · App B: the app, and a rendering {think sim=15}

App B's first form: the device, the GPU's subgroups asked, and a frame that draws straight into the target, one
rendering that clears it to `2E3440`. The clear, and the sizes as the code reads them:

```
Colour table = Colour::FromHex(0x2E3440);      // r 0.180, g 0.204, b 0.251: stored as 46, 52, 64
uint32_t minSize = 8, maxSize = 8;             // lavapipe's minSubgroupSize and maxSubgroupSize
bool refused = minSize < 4 || maxSize > 64;    // false: a quad fits, and 64 is a whole number of subgroups
```

`Colour::FromHex` ([Lesson 56](lesson:56#step-8), Step 8) turns a hex colour into floats, each byte over 255. A SPIR-V
1.6 shader's subgroups may be any power of two from `minSubgroupSize` to `maxSubgroupSize` (the specification, 1.4.357,
"Varying Subgroup Size"). Your framework compiles every shader for Vulkan 1.3, which is SPIR-V 1.6
([Lesson 21](lesson:21#step-9), Step 9). Both bounds are in `VkPhysicalDeviceSubgroupSizeControlProperties`, chained
behind a `VkPhysicalDeviceProperties2` for `vkGetPhysicalDeviceProperties2` (a pNext chain,
[Lesson 06](lesson:6#step-5), Step 5). Narrower than 4, a subgroup would not hold a [[quad]] (Step 4). Wider than
64, a group of 64 would not hold whole subgroups, and the ring's place would not be promised
([Lesson 62](lesson:62#step-2), Step 2).

A fragment shader writes through a colour attachment, which every target has, so App B needs no image of its own and no
blit. `vkCmdBeginRendering` names the attachment: the target's `View()` in `COLOR_ATTACHMENT_OPTIMAL`, cleared at the
start (`VK_ATTACHMENT_LOAD_OP_CLEAR`) and kept at the end (`VK_ATTACHMENT_STORE_OP_STORE`), over the target's
`Area()`, in the structures of [Lesson 45](lesson:45#step-15), Step 15.

**The contract.** `"device"` with `ComputeOperations()`; `"subgroups"` refuses with `NotSupported` a GPU without basic
and shuffle operations, or whose `minSubgroupSize` is below 4 or `maxSubgroupSize` above 64, else logs the sizes. Each
frame: the target to `COLOR_ATTACHMENT_OPTIMAL`, one rendering that clears it to `2E3440` and stores it, the target to
`FinalLayout()`, one `Submit`.

@byhand
Q: What does the log say at subgroups of 4?
A: "subgroups of 4 (4 to 4): 16 for the 64 rings" (`renders/appvariants.out`, line 38).
Q: The target's move before the rendering left out?
A: Stage 4: the submission expects the target "to be in layout VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED" (run b17).
Q: The target left in `COLOR_ATTACHMENT_OPTIMAL`?
A: Stage 4: offscreen, `FinalLayout()` is `TRANSFER_SRC_OPTIMAL`, and the framework's submission expects the target "to be in layout VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL--instead, current layout is VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL" (run b18).
Q: Stored with `VK_ATTACHMENT_STORE_OP_DONT_CARE`?
A: All six checks pass: this GPU kept the drawn pixels (run b16). After the rendering their contents are undefined (Lesson 45, Step 15): checked only by reading.

**Also required.** The class `Apps::Ripple` in `Source/Ripple.hpp` and `Source/Ripple.cpp`. The refusals never run
here (lavapipe has every operation, 8 to 8, or 4 to 4 at 128-bit vectors): checked only by reading.

**Write** `main.cpp`, `Ripple.hpp` and `Ripple.cpp`.

@nudge
App A's three files are the shape. What does the `"subgroups"` step ask here, beyond the operations?

@nudge
`VkRenderingAttachmentInfo` and `VkRenderingInfo` are plain Vulkan structures. What goes in their braces before any
field is set?

@mine

@seen Stopped at stage 3: the spec names `Shaders/ripple.comp`, which Step 17 writes.

## Step 16 · One triangle over the target {think sim=16}

Two shaders and a graphics pipeline. `ripple.vert` takes no inputs. Vertex k's position is corner k of one triangle,
(-1, -1), (-1, 3) and (3, -1), picked by `gl_VertexIndex` from a constant array. So the draw names 3 vertices and no
vertex buffer. `ripple.frag` writes the trough's colour, (0.02, 0.10, 0.22), until Step 21. The far corner, and which
way round the triangle turns:

```
float x = (508 + 0.5f) / 256 - 1, y = (508 + 0.5f) / 256 - 1;   // (0.986, 0.986): pixel (508, 508)'s middle
bool covered = x + y <= 2;          // true: the triangle's long edge, from (-1, 3) to (3, -1), is x + y = 2
bool half = x + y <= 0;             // false: with corners at -1 and 1 that edge is x + y = 0
int sum = (-1 * 3 - -1 * -1) + (-1 * -1 - 3 * 3) + (3 * -1 - -1 * -1);   // -16: x_i y_(i+1) - x_(i+1) y_i, corners 0 and 1, 1 and 2, 2 and 0
float area = -0.5f * sum;           // 8: positive, so a front face, kept
```

@figure triangle

The specification decides the way round by the sign of the area, `a = -1/2 Σ (x_i y_(i+1) - x_(i+1) y_i)` over the
corners in order, where after the last corner i + 1 is corner 0 again (1.4.357, "Basic Polygon Rasterization"). With
`VK_FRONT_FACE_COUNTER_CLOCKWISE`, "a triangle with positive area is considered front-facing". The builder's default
culls back faces, with counter-clockwise the front ([Lesson 21](lesson:21#step-12), Step 12). A pipeline for dynamic
rendering names the format it draws into (`AddColorAttachment`, [Lesson 21](lesson:21#step-15), Step 15); with
`--window` the target's is the swapchain's, so `TargetFormat()`. The viewport and scissor are dynamic in the builder's
pipelines ([Lesson 21](lesson:21#step-20), Step 20), set by `SetViewportAndScissor` ([Lesson 37](lesson:37#step-12),
Step 12).

**The contract.** `ripple.vert`: vertex k at corner k of (-1, -1), (-1, 3), (3, -1), z 0, w 1. `ripple.frag`: the
trough's colour, alpha 1. `"draw pipeline"`: `GraphicsPipelineBuilder` with both shaders by path and one colour
attachment of `TargetFormat()`. Inside the rendering: the pipeline bound, `SetViewportAndScissor`, `vkCmdDraw` of 3
vertices, 1 instance.

@byhand
Q: The corners in the other order?
A: The area is -8: a back face, culled. Nothing is drawn, and all six checks fail, each pixel the clear's 46, 52, 64 (run b10).
Q: Corners at -1 and 1?
A: The triangle covers half the target. The four checks right of the centre fail, each pixel the clear's 46, 52, 64, "The triangle covers the far corner" among them (run b09).
Q: The pipeline made for `R8G8B8A8_SRGB`?
A: Stage 4: at the draw, "VkRenderingInfo::pColorAttachments[0].imageView format (VK_FORMAT_R8G8B8A8_UNORM) must match the corresponding format in VkPipelineRenderingCreateInfo::pColorAttachmentFormats[0] (VK_FORMAT_R8G8B8A8_SRGB)." (`VUID-vkCmdDraw-dynamicRenderingUnusedAttachments-08910`) (run b11).
Q: No viewport, no scissor?
A: Stage 4: "Dynamic viewport(s) (0x1) are used by pipeline state object, but were not provided via calls to vkCmdSetViewport()", and the same for the scissor (run b19).

**Also required.** The files `Source/Shaders/ripple.vert` and `ripple.frag`: the builder takes the stage from the
extension ([Lesson 21](lesson:21#step-8), Step 8). One draw of 3 vertices: no run here draws another count, so it is
checked only by reading.

**Write** `ripple.vert`, `ripple.frag`, the `"draw pipeline"` step and the draw.

@nudge
A GLSL constant array is `const vec2 corners[3] = vec2[](...)`. Which built-in picks the corner?

@nudge
Which of the frame's calls go inside the rendering, before the draw?

@mine

@seen Still stopped at stage 3: `ripple.comp` is Step 17's.

## Step 17 · The widths, smoothed by two shuffles {think sim=17}

`Source/Shaders/ripple.comp`, in a first form: one group of 64 invocations, one a ring. Each works out its ring's width,
and the sum of its [[quad]]'s four widths by two shuffles, and writes both into the rings' buffer in quarter pixels; the
inner radii are 0 until Step 18. Ring 1's width, then the first [[quad]]'s sum, with seed 63 (`Hash` is the README's
hash, the same lines in C++):

```
uint32_t i = 0 * 8 + 1;                                                // 1: gl_SubgroupID 0, gl_SubgroupInvocationID 1
int swell = int(std::round(4 * std::sin(6.28318530718 * i / 16)));    // 2: 4 sin(π / 8) is 1.531
int jitter = int(Hash(i + 64 * 63) % 9) - 4;                          // 4
uint32_t w = 10 + swell + jitter;                                     // 16 pixels: the README's second width
uint32_t pair = 11 + 16;            // 27: after the shuffle by 1, places 0 and 1 hold it; 2 and 3 hold 17 + 13, 30
uint32_t quad = pair + (17 + 13);   // 57: after the shuffle by 2, all four hold it: 14.25 pixels in quarter pixels
```

The ring is the invocation's place, `gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID`, the index Vulkan
promises with full subgroups ([Lesson 62](lesson:62#step-2), Step 2); the shuffles' partners are counted by it too.
Every invocation takes both shuffles, before any `if`: a shuffle reads another invocation's value, which that
invocation gives only by reaching the shuffle.

**The contract.** Ring i is the place; its width w is `10 + round(4 sin(2π i / 16)) + Hash(i + 64 × seed) % 9 - 4`
pixels. Every invocation of a [[quad]] gets quad, the sum of the quad's four widths, each counted once, by shuffles
alone. Until Step 18 the ring's entry is (0, 4w, 0, quad).

@byhand
Q: Rings 16 to 19 are 6, 11, 13 and 17 pixels. Their smoothed width?
A: 47 quarter pixels each, 11.75 pixels: "Each smoothed ring is its four's mean" reads ring 18.
Q: Rings 8 to 11 are 12, 6, 7 and 8 pixels. Ring 10's smoothed width?
A: 33 quarter pixels, 8.25 pixels: "The smoothing holds near the centre too" reads ring 10. With ring 18's check and the seam's at ring 16, these are the smoothing's three checks.
Q: The second shuffle of the width, not of the pair's sum?
A: Ring 0 gets 11 + 16 + 17 = 44: one width of the four is missing. The smoothing's three checks and the far corner's fail (run b01).
Q: Both shuffles by 1?
A: Each ring gets twice its pair's sum: 54 for rings 0 and 1, 60 for 2 and 3. Each pair keeps its total, so the seam's check passes; the other two smoothing checks and the far corner's fail (run b02).
Q: No shuffles at all?
A: Stage 3 stops: "The widths are smoothed with shuffles" looks for `OpGroupNonUniformShuffleXor` (run b03).
Q: The ring from `gl_LocalInvocationIndex`?
A: All six checks pass (run b08): the two numberings agree on this GPU, which Vulkan does not promise. Checked only by reading.

**Also required.** `GL_KHR_shader_subgroup_basic` and `GL_KHR_shader_subgroup_shuffle`, both `: require`; local size
64; the buffer and the push block as the README gives them.

@details Deeper: the swell, and the precision of sin()
Vulkan bounds the error of `sin()` only from -π to π (the specification, 1.4.357, the precision table of the SPIR-V
environment appendix). The angle here reaches 2π × 63 / 16 = 24.7, and 4 sin(π / 8) = 1.531 is only 0.031 above a
rounding edge. On this GPU the shader's widths are the CPU's (Step 6); a GPU whose `sin()` is coarser could round a
swell otherwise, and the checks, worked out from the CPU's widths, could then fail there.
@end

**Write** `ripple.comp`, in this first form.

@nudge
Which value does the second shuffle exchange: the width, or what the first one made?

@nudge
`%` of a `uint` is a `uint`. Where does the `- 4` go, so that the jitter can be below 0?

@mine

@seen Stage 3 runs on `ripple.comp`, and stops at the [[barrier]]'s check, which Step 18 meets: the shuffles' check
passes.

## Step 18 · The radii: a prefix sum in shared memory {think sim=18}

`ripple.comp` again: each ring's inner radius, both ways, is the sum of the widths of the rings inside it. Ring 20's
needs rings 0 to 19, three subgroups here, so the sum goes through shared memory in
[Lesson 58](lesson:58#step-4)'s rounds (Step 4), on a `uvec2` of both widths at once. Ring 5 as made, through the
rounds; rings 0 to 5 are 44, 64, 68, 52, 40 and 60 quarter pixels:

```
uint32_t sum = 60;          // ring 5's entry: its own width, written before round 1
sum += 40;                  // 100: round d = 1 adds entry 4, ring 4's width
sum += 68 + 52;             // 220: round d = 2 adds entry 3, which round 1 left holding rings 2 and 3
sum += 44 + 64;             // 328: round d = 4 adds entry 1, rings 0 and 1: rings 0 to 5 in all
uint32_t inner = sum - 60;  // 268: less its own width: ring 5's inner radius, 67 pixels
```

Rounds 8, 16 and 32 add nothing to ring 5: it is below each. A round reads entries that others write in the same
round, and round 1 reads what the first writes put there (Lesson 58, Step 4).

**The contract.** A `shared` array of 64 `uvec2`s holds each ring's two widths. Rounds d = 1, 2, 4 ... 32 each add to an
entry the one d places before it (nothing for a ring below d). In each round every read comes before any write, and
every write before the next round's reads; round 1 reads only after every first write. The inner radii are the entry
less the widths; the ring's entry is (inner as made, width as made, inner smoothed, width smoothed).

@byhand
Q: Ring 8's inner radius, both ways?
A: 420 and 420 quarter pixels (`renders/models.out`, lines 6 and 7): a [[quad]] keeps its total, so every fourth ring starts at the same radius.
Q: The inclusive sum for the inner radius?
A: Ring 0 starts at 11 pixels: nothing is drawn nearer, and five checks fail (run b04).
Q: Five rounds, not six?
A: Rings from 32 on miss the widths more than 31 rings in. Only the far corner's check fails, black there (run b06).
Q: No [[barrier]] between a round's read and its write?
A: Five checks fail, every one past ring 0 (run b05).
Q: No [[barrier]] before round 1?
A: All six checks pass (run b13), as Lesson 58's own prefix sum did (Lesson 58, Step 4). A data race all the same (Lesson 58, Step 6): checked only by reading.

**Also required.** Every [[barrier]] outside any `if`. With none at all, stage 3 stops: "The prefix sum's rounds wait
at a [[barrier]]" looks for `OpControlBarrier` (run b07); past stage 3 with that check left out, five checks fail (run
b07, picture).

**Write** the prefix sum, in place of Step 17's last line.

@nudge
Reading the entry before and adding it in one statement: where would the [[barrier]] between them go?

@nudge
What is a `uvec2` zero?

@mine

@seen Stage 3 passes, and the app runs: the picture is Step 16's still water, every pixel the trough's colour, because
nothing dispatches the compute shader or reads its rings yet. One check passes by that alone: "Smoothing keeps each
four's total" expects the trough's colour at ring 16's inner edge.

## Step 19 · The rings' buffer, its set, and the dispatch {quick sim=19}

The option `--seed` (63), and three more steps of `Setup`. `"rings"`: the buffer, 64 `uvec4`s, 64 × 16 = 1024 bytes,
storage usage, device-local, since only the GPU uses it (`BufferBuilder`, [Lesson 15](lesson:15#step-10), Step 10).
`"set"`: one set whose one binding both shaders use, made as [Lesson 56](lesson:56#step-11)'s set was (Step 11).
`"compute pipeline"`: `ripple.comp` with that set layout and a 4-byte push range. Each frame then dispatches one group
of 64.

**The contract.** Binding 0: a storage buffer for the compute and the fragment stage; a pool of one set, the set, the
buffer written into it. Each frame, after the begin: the compute pipeline bound, the set at the compute bind point, the
seed pushed, `vkCmdDispatch` of 1 by 1 by 1.

@byhand
Q: In the finished app, the binding for the compute stage only?
A: Stage 4: at `vkCreateGraphicsPipelines` the fragment shader "uses descriptor [Set 0, Binding 0, variable "rings"] (VK_DESCRIPTOR_TYPE_STORAGE_BUFFER) but the VkDescriptorSetLayoutBinding::stageFlags was VK_SHADER_STAGE_COMPUTE_BIT." (run b14).

**Write** the option, the `"rings"`, `"set"` and `"compute pipeline"` steps, and the dispatch.

@mine

@seen The same still water: the rings are made each frame, and nothing reads them until Step 21.

## Step 20 · A pixel's ring {background}

The fragment shader finds each pixel's ring. A pixel's distance from the centre, in quarter pixels, picks its ring;
`across`, 0 at the ring's inner edge and 1 at its outer, says where in the ring the pixel lies. Pixel (251, 256), which
"The first ring starts at the centre" reads:

```
float d = 4 * std::hypot(251.5f - 256.5f, 256.5f - 256.5f);       // 20: 5 pixels left of the centre, in quarter pixels
float across = (d - 0) / 44;                                       // 0.455: ring 0 as made, inner 0, width 44
```

The centre is the middle of pixel (256, 256), (W / 2 + 0.5, H / 2 + 0.5). `gl_FragCoord` is a pixel's middle, so along
row 256 a pixel's distance is a whole number of pixels, and its quarter pixels meet the rings' whole numbers. A pixel
left of the centre's column reads the rings as made (`.xy`), any other the smoothed ones (`.zw`). Past the last ring,
black. No pixel of 512 by 512 is there: the widths add up to 635 pixels, and the farthest pixel, (0, 0), is 362.04
from the centre (`renders/models.out`, lines 5 and 9).

@details Deeper: why the checks read where they do
Vulkan does not promise `distance()` exact: it is inherited from `length()`, that from `sqrt()`, and `sqrt()` from
1.0 / `inversesqrt()`, 2 ULP (the specification, 1.4.357, the precision table of the SPIR-V environment appendix).
So every check reads row 256 or a corner, inside a ring away from its edges, or at an edge where the rings on both
sides show the trough's colour. In all three places, a few ULP move no checked pixel's colour.
@end

## Step 21 · The ripple drawn {think sim=20}

`ripple.frag`, all of it, and the frame's last pieces. A pixel's colour mixes from the trough's to the crest's, foam
(0.75, 0.95, 1.00) for an even ring and sky (0.20, 0.62, 0.92) for an odd one, by `crest`. It follows `across` and
fades outwards with `1 - i / 80`. Pixel (251, 256), 0.455 across ring 0 (Step 20):

```
float crest = (0.5f - 0.5f * std::cos(6.28318530718f * across)) * (1 - 0 / 80.0f);   // 0.980: near the crest
float r = 0.02f + (0.75f - 0.02f) * crest;                         // 0.735: stored as 187
float g = 0.10f + (0.95f - 0.10f) * crest;                         // 0.933: stored as 238
float b = 0.22f + (1.00f - 0.22f) * crest;                         // 0.984: stored as 251
```

The dispatch writes the buffer and the draw reads it: a barrier from the compute shader's storage writes to the fragment
shader's storage reads (`RecordMemoryBarrier`, [Lesson 26](lesson:26#step-25), Step 25).

@figure frame_b

**The contract.** `ripple.frag` reads the buffer (`readonly`) and a pushed `vec2 centre`; the first ring with inner ≤ 4d
< inner + width gives `mix(trough, crest, (0.5 - 0.5 cos(2π across)) × (1 - i / 80))`, else black. The draw pipeline
gets the set layout and an 8-byte push range for the fragment stage. Each frame: the barrier after the dispatch; in the
rendering, the set bound at the graphics bind point and the centre pushed, before the draw.

@byhand
Q: Pixel (36, 256), 220 pixels left of the centre, in ring 20 as made: inner radius 848, width 64. Its colour?
A: d = 880, across = 0.5, crest = 1 × (1 - 20 / 80) = 0.75, foam: 145, 188, 205, what "The radii add up all the rings inside" expects.
Q: Pixel (421, 256), ring 16's inner edge, 165 pixels from the centre?
A: across 0, crest 0: the trough, 5, 26, 56, on both halves.
Q: No barrier between the dispatch and the draw?
A: Stage 4: "vkCmdDraw(): READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_FRAGMENT_BIT reads VkBuffer 0x90000000009[rings], which was previously written by vkCmdDispatch." (run b12).
Q: The set not bound at the graphics bind point?
A: Stage 4: "vkCmdDraw(): The VkPipeline 0x130000000013 statically uses descriptor set 0, but because a descriptor was never bound, the VkPipelineLayouts are not compatible." The compute bind point's set does not carry over (run b15).

**Write** `ripple.frag`, the draw pipeline's layout and push range, the barrier, the set and the centre.

@nudge
Which bind point does the draw's set go to, and with which pipeline's layout?

@nudge
Does the barrier go before the rendering begins, or inside it?

@mine

@seen Every check passes: the ripple, as made on the left of the centre and smoothed on the right, the halves meeting at
every fourth ring.

# Run it

## Step 22 · Run it {quick}

```
RunApps.bat 63
```

**Done when** both apps pass all five stages. `RunApps` ran on this machine, Windows 11, with lavapipe (llvmpipe, a
software GPU; subgroups 8 wide) and validation layer 1.4.357. The course's [[reference]] framework stood in for yours
(What you see now, at each step). Both apps also passed at subgroups of 4 (Step 7). It has not been run on a
hardware GPU, whose subgroups may be 16 to 128 wide.

`RunApps.bat 63a window` builds the app with a window and runs it with `--window`: the target is then a swapchain image,
presented to a window on the desktop. Both finished apps ran here with `--window`, built as that command builds them but
with the course's [[reference]] framework: framework and app with GLFW, App A for 4 frames and App B for 1. Each capture
was checked against its spec, and FRG's messenger counted the reports of validation layer 1.4.357
(`renders/window.out`):

@terminal renders/window.out 1-16

Then play: App A takes `--frames 18` (the circles turned all the way round but one step), or
`--radius 100 --spread 110` for circles that only just meet; App B takes another `--seed`.

@box At work
GPU culling uses a ballot's compaction: each object tested, the survivors packed into a list that a later
draw reads. App A's count is the same ballot without the slots: how much of a tile a shape covers, which says whether
the tile is empty, full or partly covered. Shuffles move values between neighbours, for [[filters]] and sorts that work
on small blocks; clustered operations sum or compare a few at a time. Each depends on what the subgroup holds, so
Lesson 62's two habits carry over: read the subgroup's size instead of writing it in, and take an invocation's place
from what Vulkan promises. This lesson adds a third habit. Keep every cluster and every shuffle partner inside the
subgroup, and send what must reach past it through shared memory.
@end

# Where this shows up next

- [Lesson 64](lesson:64) puts these operations together into wave-level algorithms.
