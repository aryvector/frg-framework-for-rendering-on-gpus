lesson: 57
title: Workgroups and shared memory
emoji: 🤝
kind: Shader
shape: 4
time: about three hours: ten minutes of warm-up, thirty of reading with measurements, then fourteen steps over two apps, each run.

# Warm-up

One fixit from Lesson 56, about ten minutes. A colleague's gradient fills only a small square in the corner: before you
open a hint, say which built-in runs from 0 to 7 in every group.

@fixit 56a

# Before you start

@outcome
What a workgroup can do that single invocations cannot: share memory, and wait for one another. App A makes a sky of
stars in one compute pass and blurs it into a glow in a second. Each group copies the sky under it, and a halo around
it, into shared memory once, waits, then averages 169 pixels from the copy. App B paints a sunset, counts its pixels
into 64 bins of brightness, each group in shared memory first, and draws the bins as bars. It checks the count against
the CPU's over a sweep of sizes: the green tiles are those checks passing.

**Time:** about three hours. Ten minutes of warm-up, thirty of reading with measurements, then fourteen steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Memory a group shares {background}

A variable declared `shared` in a compute shader is one variable for each workgroup: every invocation of the group
reads and writes the same one, and no other group can reach it. It lasts as long as the group runs. This is
{{shared memory|shared-memory|shared memory|Memory that one workgroup's invocations share: a variable declared shared in a compute shader, one copy for each group, which only that group reads and writes, and which lasts as long as the group runs.}}.
How much a group may have is a limit [Lesson 55](lesson:55#step-5), Step 5 met, `maxComputeSharedMemorySize`: at
least 16384 bytes on every device. On lavapipe, the course's GPU (`renders/measure57.cpp`, a plain Vulkan program;
`renders/make.py` builds it with cl and runs it):

@terminal renders/make.out 2-2

What it is for: a blur reads each pixel many times, once for itself and once for each neighbour that averages it.
Copied into shared memory, each pixel is fetched once, by one invocation, then read from the copy by the others.

## Step 2 · The tile, and its halo {background}

The smallest blur there is: one row, each pixel the average of three. A group of 64 invocations blurs 64 columns, and
copies them into a tile of shared memory. Its first and last columns need a neighbour outside the group: column 63 for
group 1's first, column 128 for its last. No group can read another's tile, so the group loads those two columns
itself, one more entry at each end, the
{{halo|halo|halo,halos|The entries of a workgroup's tile in shared memory that lie outside the group's own pixels: the neighbours its edge pixels need, loaded by the group itself, because no group can read another's shared memory.}}:

@figure tile

## Step 3 · The barrier {background}

Every invocation writes its own entry, then reads two others. Between the two, every entry must be written, so the
group waits at a
{{workgroup barrier|workgroup-barrier|workgroup barrier,workgroup barriers|A point in a compute shader, barrier() in GLSL, that no invocation of a workgroup passes until every invocation of the group has reached it; the shared memory written before it can be read after it.}}:
`barrier()` in GLSL. It compiles to one SPIR-V instruction, `OpControlBarrier`:

@terminal renders/make.out 69-72

One rule comes with it: every invocation of the group must reach the same `barrier()`. So an invocation whose pixel is
past the picture's edge returns after the [[barrier]], never before it.

@details Deeper: the instruction's three numbers, and the rule's own words
`OpControlBarrier` has three operands. The first, 2, is the execution scope, which invocations wait for one another:
`Workgroup`, the group. The second, 2 again, is the memory scope, whose memory accesses it orders: the group's. The
third, 264, is the memory semantics, which memory and how: 264 is 0x108, `WorkgroupMemory` (0x100), shared memory,
with `AcquireRelease` (0x8), so writes before the [[barrier]] are visible to reads after it. The values are SPIR-V's, in
the Vulkan SDK's `Include/spirv-headers/spirv.hpp`.

The rule, in the SPIR-V specification (version 1.6, revision 7, `OpControlBarrier`): "When Execution is Workgroup or
larger, behavior is undefined unless all invocations within Execution execute the same dynamic instance of this
instruction." A dynamic instance is one execution of the instruction at one point of a run: a `barrier()` in a loop
has one for each pass. An invocation that returns before it never executes that instance.
@end

@details Deeper: an early return, measured
App A at its 512 by 512 has no invocation past the edge: 32 groups of 16 cover 512 exactly. So it was run at 500 by
512, where the last group of each row of groups has 12 columns past its edge, 192 invocations. It ran once with their
return after the [[barrier]] and once before it (`renders/early_return.out`, which also shows the shader around the
[[barrier]] in each run; its end):

@terminal renders/early_return.out 24-27

Not one pixel differs, and the validation layer 1.4.357, with its synchronisation checks, reported nothing in either
run (lines 13 and 25). This GPU happens to run the undefined case right. No check here can see it, so the rule is
checked only by reading.
@end

## Step 4 · Measured: a blur without its barrier {background}

One row of 256 columns in 4 groups of 64, without the workgroup barrier, compared with the same blur on the CPU. Ten
times in a new device, then ten times in another while two threads keep the CPU busy (the validation layer 1.4.357 on):

@terminal renders/make.out 1-24

{os|12 of the 20 runs went wrong|9 of the 20 runs went wrong}, each at its own columns, and the program's second run (lines 35 to 58) at others. So the
picture shows a missing [[barrier]] only sometimes: here at a few columns that change from run to run; on another GPU
anywhere, or never. That is why both apps' `expected.spec` read the compiled shader for `OpControlBarrier` itself, and
`RunApps` stops at stage 3 without it. What fits the measurement:

@figure no_barrier

@details Deeper: why columns 8 × k + 7
Every wrong column is the last of a run of 8: {os|15, 23, 31, 47 and so on|15, 31, 47, 79 and so on}. Lavapipe runs a group as subgroups of 8
(line 2). Column 15 is the last of a subgroup, and its right neighbour, 16, the first of the next. A subgroup that
reads before the next one has written fits every wrong column. Which runs and which subgroups go wrong, the measurement
cannot say.
@end

## Step 5 · What shared memory holds before it is written {background}

A shader that reads its shared array without writing it, run in one device right after five blurs of one row:

@terminal renders/make.out 31-33

The blurs put only two values in their tiles: 0, and 1065353216, the bits of the float 1.0. {os|Here 171 of the 256
entries held one of the two, and the rest held other bits, 3588222720 and 556 among them (in the program's second run,
lines 65 to 67, 244 of 256 did).|Here 142 of the 256
entries held one of the two, and the rest held other bits, 1048590 and 1048592 among them (in the program's second run,
lines 65 to 67, 255 of 256 did).} Shared memory starts with whatever was there, and Vulkan promises nothing about it.
Vulkan 1.3 can zero it, the feature `shaderZeroInitializeWorkgroupMemory`; your framework does not ask for it, so both
apps write every entry before they read it.

## Step 6 · Measured: the halos {background}

The same row with each halo left out:

@terminal renders/make.out 25-30

A missing right halo shows at the last column of groups 0 to 2, black instead of a third: {os|the unwritten entry read 0
here, in both runs.|the unwritten entry read 0
here (in the second run, line 63, at the last column of groups 0 and 1 only).} A missing left halo should bring in black, the column before each group, so where the unwritten
entry also read 0 it shows nowhere. {os|Here it showed at column 0 in the first run, and at columns 0 and 192 in the second
(line 62). Each read bits that are no number a blur wrote.|Here it showed nowhere in the first run, and at column 192 in the second
(line 62). That one read bits that are no number a blur wrote.} Both rest on what an unwritten entry held, in that run. So a
check of a halo needs something bright just across the edge it reaches over. App A's sky has a star just across a
group's edge and another across a group's corner, and its checks read their glow on the near side. Fixit 57a works
backwards from a bug report of the same black columns.

## Step 7 · A tile in two dimensions {background}

App A blurs a picture of 512 by 512 in groups of 16 by 16, each pixel the average of the 13 by 13 pixels around it, 6
on every side. Each group's tile is its 16 by 16 pixels and a [[halo]] of 6 on every side: 28 by 28 entries.

@figure tile2d

Three things are new against Step 2's row:

- **The [[halo]] has corners.** A pixel near a group's corner averages pixels diagonally beyond it, in neither strip
  beside the group.
- **More entries than invocations.** 784 entries, 256 invocations. A loop that starts at the invocation's place in the
  group and steps by 256 fills every entry once, corners with the rest.
- **What sharing saves.** Without the tile each pixel would sample the sky 169 times, 44,302,336 samples a frame. With
  it, the 1024 groups sample 1024 × 784 = 802,816, about 55 times fewer.

Each entry samples the sky, App A's first older topic, [Lesson 28](lesson:28#step-2)'s filtering. The sky is 128 by 128
and the picture 512 by 512: a texel covers 4 by 4 pixels, and an entry samples at its pixel's centre. The coordinate
times the size, less half a texel, falls between two texel centres, and linear filtering mixes the two by how near it
is to each (Lesson 28, Step 2). Along one row, under the white star at texel 14 of row 50:

@figure magnify

A [[halo]] at the picture's edge samples past it, where the sampler's address mode decides
([Lesson 28](lesson:28#step-4), Step 4): clamp to edge gives the edge texel; repeat, the default, the far side's.

## Step 8 · Counting together {background}

App B counts how many pixels of a picture fall in each of 64 bins of brightness: a histogram. `bins[b] += 1` is a read,
an add and a write: two invocations that both read before either writes both write the old value plus one, and one add
is lost. An
{{atomic|atomic-operation|atomic,atomically|An operation on memory that reads, changes and writes a value as one step, so that no other invocation's access to that value can come between: atomicAdd in GLSL, OpAtomicIAdd in SPIR-V.}}
add, `atomicAdd(bins[b], 1u)`, does the three as one step, in shared memory or in a buffer; it compiles to
`OpAtomicIAdd`.

Counted straight into the buffer, the picture's 117,500 pixels would be 117,500 [[atomic]] adds to 64 places every
group shares. Counted by each group into its own 64 shared bins first, the buffer gets at most 64 adds a group. A
group's count, in order:

@figure histogram

Two workgroup barriers, one for each hand-over: 64 invocations zero the bins that all 256 add to, and all 256 add to the
bins that 64 invocations read. The zeroing is Step 5's lesson. An invocation past the edge of the area counted adds
nothing, but does not return: invocations 0 to 63 hand their bin to the buffer after the second [[barrier]], whatever
their own pixel.

Which sizes to check is [Lesson 54](lesson:54#step-2)'s question (Step 2: the edges, chosen on purpose). App B's sweep
has one pixel, less than a group, exactly a group, one past it, a column, a row, neither side a multiple, and the whole
picture.

## Step 9 · Measured: what each mistake looks like {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the reference framework: 37
mistakes, each a `renders/variants/` patch, and `renders/appvariants.out` what `RunApps` said to each. The steps that
write the code name the mistakes that belong to them. Every check of both apps fails for at least one mistake aimed at
it. Four runs pass every stage: two are no mistake (a10, b10), and two are [[barriers]] whose absence nothing
here sees (b13, b20), which the page asks for anyway, checked by reading.{os|| A fifth, the race b06, passed in two of its three runs.}

Runs that read entries nobody wrote, or that race, were made three times each, and some came out differently each
time. What they show is what shared memory held, or how this GPU's invocations happened to fall. On another GPU they
may come out otherwise, or not show at all.

@details Deeper: all 37 mistakes
App A's checks read the filter (55, 201), the glow (50, 201), the group's edge (66, 281), the corner (82, 338) and the
sky's edge (0, 305). App B's read the picture, the tallest bar, above it, the sun's bar, and the eight cases.

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 57 | no `barrier()` | stage 3 | "The tile is whole before anyone reads it" |
| a02 | 57 | no [[halo]]: each invocation its own pixel only | stage 5, {os|1 or 2|2 or 3} of 5 | the group's edge and the corner each time; {os|the glow or the sky's edge in some runs|the sky's edge in two runs of three} |
| a03 | 57 | the [[halo]] as four strips, no corners | stage 5, {os|3|4 or 3} of 5 | {os|the corner, the sky's edge|the corner each time; the sky's edge in one run of three} |
| a04 | 57 | the tile from the group's first pixel, not 6 before it | stage 5, 1 of 5 | all but the sky's edge |
| a05 | 57 | one entry an invocation: the loop steps by 784 | stage 5, {os|2 or 0|2, 1 or 0} of 5 | the filter, the glow, the group's edge; {os|all five in two runs of three|the corner too in one run, all five in another} |
| a06 | 57 | the sum over 13, not 169 | stage 5, 1 of 5 | all but the sky's edge |
| a07 | 28 | nearest filtering | stage 5, 2 of 5 | the filter, the group's edge, the corner |
| a08 | 28 | the pixel's corner, not its centre | stage 5, 1 of 5 | all but the sky's edge |
| a09 | 28 | the address mode left at repeat | stage 5, 4 of 5 | the sky's edge |
| a10 | 28 | `texture()` with no level | passes, 5 of 5 | none: the same instruction (`renders/lod.out`) |
| a17 | 28 | `texelFetch()`: one texel, nothing filtered | stage 3 | "The tile is filled by sampling the sky" |
| a11 | 26 | the sky not [[moved]] to `SHADER_READ_ONLY_OPTIMAL` | stage 4 | a layout and a hazard |
| a12 | 26 | no [[barrier]] between the passes: the sky sampled in `GENERAL` | stage 4 | a hazard |
| a13 | 26 | that move recorded before the sky pass | stage 4 | a layout and two hazards |
| a14 | 26 | the picture never [[moved]] to `TRANSFER_SRC_OPTIMAL`, the blit still naming it | stage 4 | a layout and a hazard |
| a15 | 26 | the sky never [[moved]] to `GENERAL` | stage 4 | a layout |
| b01 | 57 | the bins never set to 0 | stage 5, {os|3|5 or 6} of 12 | above it, and {os|all eight|five or six of the eight} cases; the counts not the same in each run |
| b02 | 57 | no [[barrier]] after the zeroing | stage 5, 4 of 12 | all eight cases |
| b03 | 57 | no [[barrier]] before the adds into the buffer | stage 5, 4 of 12 | the tallest bar, the sun's bar, six cases |
| b04 | 57 | neither [[barrier]] | stage 3 | "The bins are zeroed before anyone counts, and counted before anyone reads them" |
| b05 | 57 | `+=` into the shared bin | stage 5, 4 of 12 | the tallest bar, the sun's bar, six cases |
| b06 | 57 | `+=` into the buffer | {os|stage 5, 11 or 10 of 12|passes in two runs of three; stage 5, 11 of 12, in the other} | the whole picture{os| each time; the column in one run of three|, in that run} |
| b07 | 57 | neither add [[atomic]] | stage 3 | "Each pixel is counted with an atomic add" |
| b08 | 57 | a return past the area's edge, between the [[barriers]] | stage 5, 6 of 12 | six cases |
| b09 | 21 | the counts at `VK_VERTEX_INPUT_RATE_VERTEX` | stage 5, 10 of 12 | the tallest bar, the sun's bar |
| b10 | 21 | culling left at the builder's default | passes, 12 of 12 | none: the bars face the front |
| b11 | 21 | one instance, not 64 | stage 5, 10 of 12 | the tallest bar, the sun's bar |
| b12 | 21 | the whole target's viewport, not the chart's | stage 5, 9 of 12 | the three of the bars |
| b14 | 55 | the groups rounded down | stage 5, 5 of 12 | seven cases: all but 16 by 16 |
| b15 | 54 | no bounds check | stage 5, 5 of 12 | seven cases: all but 16 by 16 |
| b16 | 54 | the bounds of the picture, not of the area | stage 5, 6 of 12 | six cases |
| b17 | 54 | the CPU's reference skips row 0 | stage 5, 4 of 12 | all eight cases |
| b18 | 54 | no fill before a count | stage 5, 4 of 12 | above it, seven cases |
| b13 | 26 | no [[barrier]] from the count to the bars | passes, 12 of 12 | none: Step 23 |
| b19 | 26 | no [[barrier]] after the fill | stage 4 | a hazard at every count |
| b20 | 26 | no [[barrier]] after the paint | passes, 12 of 12 | none: Step 19 |
| b21 | 56 | the picture blitted to (0, 0), not (21, 16) | stage 5, 11 of 12 | the picture |

"Lesson" is the lesson whose idea the mistake gets wrong: this one (57), or the older one that taught that idea. The
older one need not be one of Step 10's four (the groups rounded up are Lesson 55's, the blit's place Lesson 56's). Runs
a02, a03, a05, b01 (unwritten entries) and b02, b03, b05, b06 (races) were made three times each; on this GPU b02, b03
and b05 came out the same each time, the others did not.

A check of App A's README rather than of a mistake. `renders/model57a.py` works the picture out on the CPU, from the
README's rules alone, and compares it with the app's capture, pixel by pixel:

@terminal renders/model57a_run.out

{os|Within 2 levels of 255|Within 1 level of 255} everywhere, at three settings. The run measures only how far apart the two are, not why. The
model works in numpy's doubles and rounds only where the app stores bytes, the sky and the picture;
[Lesson 28](lesson:28#step-5), Step 5 measured this GPU's sampler one level apart from a filter by hand.
@end

# Part 2 · Where the code goes

## Step 10 · Two apps, and where their code goes {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/57a/Source/` (new) | `main.cpp`, `Starfield.hpp`, `Starfield.cpp`, `Shaders/sky.comp`, `Shaders/glow.comp` | 11 to 16 |
| `Apps/57b/Source/` (new) | `main.cpp`, `Poster.hpp`, `Poster.cpp`, `Shaders/paint.comp`, `Shaders/histogram.comp`, `Shaders/bars.vert`, `Shaders/bars.frag` | 17 to 24 |

Given, as in [Lesson 56](lesson:56#step-7), Step 7: each app's `README.md` (the whole assignment: what it draws, its
numbers, its options, its checks) and `expected.spec` (the checks). Each app is a class of yours in `namespace Apps`,
derived from your framework's `FRG::Framework::App`. Each also uses two older lessons:

- App A, [Lesson 28](lesson:28): the sky sampled with linear filtering, at each pixel's centre, clamped at its edge.
- App A, [Lesson 26](lesson:26): the barrier between the two passes, each image in the layout its next user expects.
- App B, [Lesson 21](lesson:21): the bars, a graphics pipeline from your builder, one count an instance as its vertex
  input.
- App B, [Lesson 54](lesson:54): a sweep of sizes at a group's edges, every case checked and reported.

`RunApps` checks each app in five stages ([Lesson 56](lesson:56#step-6), Step 6). Stage 3 reads the compiled shader for
what the picture cannot be trusted to show, a workgroup barrier above all (Step 4); stage 4 fails on any error or hazard
the validation layer reports. Every `RunApps` run on this page was made on Windows 11 with MSVC 19.51 and validation
layer 1.4.357, on lavapipe (llvmpipe, a GPU in software, Vulkan 1.4.318). What the apps need of it, all there (the
Vulkan SDK's `vulkaninfo`, `renders/formats.py`):

@terminal renders/formats.out

`RunApps.bat 57a window` builds an app with a real window (GLFW) and runs it with `--window`. Both finished apps that
way, each capture checked against its `expected.spec`, then App B's picture counted again from its capture:

@terminal renders/window.out

The framework's other window path, `--headless_surface`, {os|cannot run on this machine: its lavapipe has no
`VK_EXT_headless_surface`|needs `VK_EXT_headless_surface`, which lavapipe has on Linux}.

`RunApps.bat 57` runs both apps; `RunApps.bat 57a` runs only App A. Run it before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 11 · App A: the app, and the night {quick sim=11}

App A's first form is [Lesson 56](lesson:56#step-8)'s Step 8 with other names: `main.cpp`, `Starfield.hpp`,
`Starfield.cpp`, the class `Apps::Starfield`. Its frame clears the target to the top of the night sky:

```
Colour night = Colour::FromHex(0x040614);         // night: 4, 6, 20 over 255, the top row of the finished sky
VkClearColorValue clear = night.AsClearColor();   // clear.float32: 0.016, 0.024, 0.078, 1
```

**The contract.** `Setup` makes a device with `ComputeOperations()`, both passes being compute shaders; each frame
clears the whole target to `040614`, leaves it in `frame.Target().FinalLayout()`, and submits once.

The clear is a stand-in: Step 13 replaces it.

**Write** App A's three files.

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 14 writes.

## Step 12 · The sky's shader {think sim=12}

`Source/Shaders/sky.comp`: one invocation a texel of a sky of 128 by 128. Each texel decides alone whether it holds a
star, from a hash of its place and the seed: the README's PCG hash, whole-number arithmetic every GPU does alike. So
the same seed gives the same sky every run, with no list of stars to upload. `Hash` below is the README's three lines
in C++, on `uint32_t`, which wraps at 2^32 as GLSL's `uint` does. Texel (61, 0) at the default seed, 57:

```
uint32_t h = Hash(61u + 128u * 0u + 16384u * 57u);      // h: 3931497005; h % 1000 is 5, below 12: a star
uint32_t bits = (h >> 10) & 255u;                       // 120
float u = bits / 255.0f;                                // 0.471
float brightness = 0.2f + 0.8f * u * u;                 // 0.377
uint32_t kind = (h >> 18) & 3u;                         // 1: white, so texel (61, 0) is 0.377 in every channel
uint32_t fixed = Hash(14u + 128u * 50u + 16384u * 57u) % 1000u;   // 163: no random star at (14, 50)
```

About 12 texels in a thousand hold a star: 213 of 16384 at seed 57. Four more are always there, the README's fixed
stars: white at (14, 50), pale yellow at (15, 70), blue-white at (19, 83) and white at (127, 76). Every check of the
picture reads beside one of them, where no random star of seed 57 reaches.

**The contract.** Texel (x, y) stores, alpha 1, a fixed star's colour at its texel; elsewhere, when
`Hash(x + 128 y + 16384 seed) % 1000` is below `stars`, the README's tint for bits 18 and 19 times
0.2 + 0.8 u², else black. An invocation past 128 either way returns.

@byhand
Q: u is 0, and u is 1. What brightness, and why square u?
A: 0.2 and 1. Squaring pulls the brightnesses down: at u = 0.5, half-way, it is 0.2 + 0.8 × 0.25 = 0.4, so most stars are faint and a few bright.
Q: The hash at (14, 50) gives 163. Is the white star there?
A: Yes: not as a random star, since 163 is not below 12, but as a fixed one, which is set after the random rule and wins over it.
Q: `--stars 0`. What does the sky hold?
A: The four fixed stars alone: no number % 1000 is below 0. Checked only by reading: every run here uses 12.

**Also required.**

- At set 0, binding 0, the sky, `rgba8`, `writeonly`, an `image2D`.
- Local size 8 by 8, which Step 13 counts groups for.
- A `push_constant` block of `seed`, `stars` (`uint`) and `glow` (`float`), in that order: the 12 bytes Step 13
  pushes, of which this shader reads the first two.

**Write** `sky.comp`.

@nudge
The fixed stars must win over a random one in their texel. Which comes last in `main`: the random rule or the fixed
stars?

@nudge
`h % 1000` and `(h >> 10) & 255u` are `uint`. What must the 255 bits become before you divide them, so u is not
0?

@mine

@seen Still stopped at stage 3: `RunApps` checks `glow.comp` before it runs the app, and nothing dispatches `sky.comp`
until Step 13.

## Step 13 · The sky pass {think sim=13}

Two more steps of `Setup`, and the first pass in the frame. The options reach the shader as push constants: `Settings`,
a struct of yours, public in `Starfield`, the same three fields as the shader's block. `AddPushConstantRange` puts the
range into the pipeline's [[layout]] ([Lesson 21](lesson:21#step-20), Step 20); `vkCmdPushConstants`, after the
pipeline is bound, records the bytes into the command buffer, where the dispatch finds them. Until the glow pass
exists, the frame blits the sky onto the target at four times its size, so there is something to see:

```
size_t bytes = sizeof(Starfield::Settings);                 // 12: seed at byte 0, stars at 4, glow at 8
size_t glow = offsetof(Starfield::Settings, glow);          // 8
DispatchSize sky = DispatchFor({128, 128, 1}, {8, 8, 1});   // sky: 16 x 16 x 1, one invocation a texel
int32_t first = 14 * 4, last = 14 * 4 + 3;                  // 56 and 59: at 4 times, texel 14 is columns 56 to 59
```

**The contract.** `"sky"` makes the sky, 128 by 128 `R8G8B8A8_UNORM`; `"sky pass"` makes its set and its pipeline.
Each frame, in place of the clear, writes the sky in 16 by 16 groups and blits it onto the whole target.

@details Need a reminder? sizeof and offsetof
`sizeof(T)` is the bytes a `T` takes; `offsetof(T, member)`, from `<cstddef>`, the byte where a member starts. Three
4-byte fields in a row need no padding between them, so `Settings` is 12 bytes, each field where the shader's block
expects it.
@end

@byhand
Q: The push range is 8 bytes, not 12. Which rule does `vkCmdPushConstants` break?
A: Bytes 8 to 11 are pushed for the compute stage, and no range of the pipeline's [[layout]] holds them (`VUID-vkCmdPushConstants-offset-01795`). Checked only by reading: no run here shortens the range.
Q: `Settings` declared with `glow` first. Which seed does `sky.comp` read at `--glow 4`?
A: The bits of the float 4.0, 1082130432: another sky, and the four fixed stars still in place. Checked only by reading.
Q: Pixel (57, 202) of the stand-in: which texel does it show?
A: (14, 50), the white star: 57 / 4 is 14 and 202 / 4 is 50, in whole numbers.

**Also required.**

- The options `--seed` (57), `--stars` (12) and `--glow` (4), tied to members by `AddOption` in the constructor.
- The sky's usage: storage, sampled, and transfer source for the stand-in blit
  (`VUID-vkCmdBlitImage-srcImage-00219`); Step 16 removes the blit and the transfer source.
- The set: one storage image, the sky in `GENERAL`, the layout it is in while the shader writes it.
- The pipeline from `sky.comp`, with a push range of `sizeof(Settings)` for the compute stage.
- One pool for both passes: 2 sets, a storage image and a combined image sampler a set, so Step 15's set fits
  too; a pool without room fails the allocation ([Lesson 30](lesson:30#step-5), Step 5).
- The blit with `VK_FILTER_NEAREST`, so each texel is a square of 4 by 4 pixels.

**Write** `Settings`, the options, and the steps `"sky"` and `"sky pass"`.

@nudge
Which layout must the sky be in while the shader writes it, and which while the blit reads it?

@nudge
`vkCmdPushConstants` takes a pipeline layout, a stage, an offset, a size and an address. Which object owns the layout?

@mine

@seen Still stopped at stage 3: `RunApps` checks `glow.comp` before it runs the app, so the sky is first seen at Step 14.

## Step 14 · The shader: the tile, its halo, the barrier, the blur {think sim=14}

`Source/Shaders/glow.comp`: one invocation a pixel of the picture, in groups of 16 by 16. The group fills its tile of 28
by 28 entries (Step 7), waits at a workgroup barrier, then each invocation averages the 169 entries around its own.
Group (4, 17), and pixel (66, 281) in it, the pixel "The glow crosses into the next group" reads:

```
int first = 4 * 16 - 6;          // 58: group (4, 17) covers columns 64 to 79; its tile starts 6 before
int top = 17 * 16 - 6;           // 266: and at row 266, 6 above the group's first row, 272
int entries = 28 * 28;           // 784: 3 x 256 + 16
int own = (9 + 6) * 28 + (2 + 6);   // 428: pixel (66, 281) is invocation (2, 9); its entry is (8, 15)
```

Entry i is pixel (i % 28, i / 28) past the tile's first, row after row. The loop that fills them starts at
`gl_LocalInvocationIndex`, the invocation's place in its group counted row after row, 0 to 255
([Lesson 56](lesson:56#step-1), Step 1), and steps by 256. Each entry is one sample of the sky at its pixel's centre,
`textureLod(sky, (pixel + 0.5) / size, 0.0)`. In a fragment shader `texture()` chooses a mip level from how fast the
coordinate changes between neighbouring pixels ([Lesson 28](lesson:28#step-7), Step 7). A compute shader has no such
neighbours, so the level is named: 0, the sky's only one.

**The contract.** The group fills all 784 entries, then `barrier()`, reached by every invocation. Then each invocation
inside the picture stores, alpha 1:

- the night at its row;
- plus its own entry;
- plus the glow times the average of the 169 entries 6 either side of its own, across and down.

The night is `mix((4, 6, 20), (24, 12, 44), y / (height − 1)) / 255`.

The picture is `UNORM`: a channel above 1 is stored as 1, which is how a bright star's middle is white.

@byhand
Q: Which entries does invocation 5 fill? And invocation 20?
A: 5, 261, 517 and 773; then 20, 276 and 532. The first 16 invocations fill four entries, the rest three: 784 is 3 × 256 + 16.
Q: The loop steps by 784, not 256: each invocation fills one entry. What do the checks see?
A: Entries 256 to 783 are never written, so they read what shared memory held (Step 5). {os|In one run of three (55, 201) was the night alone, 12, 8, 29, and three checks failed; in the other two, all five|In all three runs (55, 201) was the night alone, 12, 8, 29. Three checks failed in the first run, four in the second, all five in the third} (run a05).
Q: The tile from the group's first pixel, not 6 before it. What does each pixel show?
A: The sky 6 pixels right of and below its own: four of the five checks fail (run a04).
Q: The sum divided by 13, not 169. What happens near a star?
A: The blur is 13 times too strong. At (50, 201) the glow adds the spec's 39 less the night's 12 in red: 27 / 255 = 0.106 of full, 4 × 0.0265. 13 times that is 1.38, past full, and green (36 less 8) and blue (57 less 29) more: white. Four checks fail (run a06).
Q: The return past the picture's edge, [[moved]] before the [[barrier]]. What does a run here show?
A: Nothing: at 512 no invocation returns, and at 500 the early return changed no pixel (Step 3). The rule is broken all the same: checked only by reading.

**Also required.**

- Local size 16 by 16: the spec's `shader` line names the file, and Step 15 counts groups for 16 by 16.
- Set 0, binding 0: the sky, a `sampler2D`.
- Set 0, binding 1: the picture, `rgba8`, `writeonly`, an `image2D`.
- The `push_constant` block of `sky.comp`.
- The tile `shared`, 784 `vec4`s, 12544 bytes: Step 15 checks that size against the device.
- The `barrier()`: stage 3's "The tile is whole before anyone reads it" looks for `OpControlBarrier`, and stops
  without it (run a01).
- The entries sampled, not fetched: `texelFetch()` compiles to `OpImageFetch`, and stage 3's "The tile is filled by
  sampling the sky" fails (run a17).
- `texture()` with no level compiles here to the same instruction as `textureLod` at 0 (`renders/lod.out`), and
  passes (run a10).

**Write** `glow.comp`.

@nudge
`gl_WorkGroupID.xy` is a `uvec2`. The tile's first pixel can be below 0: which type must the group's place be in
before you take 6 away?

@nudge
The [[barrier]] and the `if` that returns past the picture's edge: which comes first?

@mine

@seen Four stages pass. The picture is Step 13's stand-in: the sky blitted at four times its size, each texel a square of
4 by 4 pixels on black, with no night and no glow; every check of the picture fails.

## Step 15 · The sampler, the picture, and the second pipeline {quick sim=15}

Two more steps of `Setup`: the glow pass's sampler and the picture it writes, then its set and its pipeline. What a
sampler description starts as, and the two limits the step checks:

```
SamplerDesc defaults;                                        // defaults: magFilter Linear, addressU Repeat
bool fits = SharedMemoryFits(28 * 28 * 16, limits);          // true: 12544 bytes, inside lavapipe's 32768
DispatchSize glow = DispatchFor({512, 512, 1}, {16, 16, 1});   // glow: 32 x 32 x 1
std::vector<std::string> problems = ValidateDispatch(glow, {16, 16, 1}, limits);   // empty: inside every limit
```

`limits` is the device's, from `QueryComputeLimits` ([Lesson 55](lesson:55#step-10), Step 10). The tile is asked about
first because a driver need not refuse a pipeline over the limit. Linear filtering is the default and stays; the
address mode is set to clamp to edge, for the [[halo]] past the picture's edge (Step 7).

**The contract.** `"picture"` makes the sampler, linear and clamp to edge, and the picture, the target's size,
`R8G8B8A8_UNORM`, storage and transfer source. `"glow pass"` writes a set from Step 13's pool: the sky with the
sampler in `SHADER_READ_ONLY_OPTIMAL` at binding 0, the picture in `GENERAL` at 1. The step refuses a tile or groups
past the limits with `NotSupported`, logs both, and builds the pipeline from `glow.comp` with the push range.

Measured: with `Filter::Nearest`, (55, 201) is 108 for 192, and three checks fail (run a07). Left at repeat, (0, 305)
is 197 for 16, the star on the sky's right edge shining at its left edge too (run a09).

**Write** the steps `"picture"` and `"glow pass"`.

@mine

@seen The same picture as Step 14. The app's log, `Output/RunApps/Starfield.log`, now has the line `the glow: 32 x 32
groups of 16 x 16, a tile of 28 x 28, 12544 bytes of shared memory a group` (`renders/window.out` shows it from a real
run).

## Step 16 · The frame: two passes, and the barrier between them {think sim=16}

Two dispatches in one command buffer may run at the same time unless something orders them. The glow pass samples what
the sky pass wrote, so a barrier between them must make the glow pass wait for those writes and make them visible to
its reads. App A writes no barrier by hand: each is a layout change. `TransitionImage`
([Lesson 26](lesson:26#step-14), Step 14) records a barrier whose masks `ComputeBarrierMasks` works out from the two
layouts ([Lesson 26](lesson:26#step-13), Step 13's table):

```
VkImageLayout sampled = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;   // where the glow pass samples the sky
VkImageLayout copied = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;        // where the blit reads the picture
BarrierMasks sky = ComputeBarrierMasks(VK_IMAGE_LAYOUT_GENERAL, sampled);
// sky: from ALL_COMMANDS and MEMORY_WRITE, to the vertex, fragment and compute shaders and SHADER_READ
BarrierMasks picture = ComputeBarrierMasks(VK_IMAGE_LAYOUT_GENERAL, copied);
// picture: from ALL_COMMANDS and MEMORY_WRITE, to TRANSFER and TRANSFER_READ
```

The first move waits for every earlier write, the sky pass's among them, and holds the glow pass's reads; it also puts
the sky in the layout the glow set names (Step 15). The second does the same for the picture and the blit.

@figure frame_a

**The contract.** Each frame records the figure: after the sky pass, the glow pass, then the picture blitted onto the
target pixel for pixel. Step 13's blit of the sky goes, and the sky's transfer source usage with it.

@byhand
Q: The sky's move after the sky pass left out. What does stage 4 report?
A: Two errors at the glow pass's dispatch (layer 1.4.357): the sky named in `SHADER_READ_ONLY_OPTIMAL` by the set while it is still in `GENERAL`, and "vkCmdDispatch(): READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkImageView 0xa000000000a, which was previously written by another vkCmdDispatch command." (run a11).
Q: The glow set names `GENERAL` for the sky as well, so no layout is wrong, and the move is left out. What is left?
A: The hazard alone: the missing barrier (run a12).
Q: The move recorded before the sky pass, not after it?
A: The sky is in `SHADER_READ_ONLY_OPTIMAL` while the sky pass writes it: stage 4 stops on its layout and on two hazards (run a13).
Q: The sky's move from `UNDEFINED` to `GENERAL` left out?
A: "vkQueueSubmit2(): pSubmits[0] command buffer VkCommandBuffer 0x1c56b6e8630 expects VkImage 0x90000000009[sky] (subresource: aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, mipLevel = 0, arrayLayer = 0) to be in layout VK_IMAGE_LAYOUT_GENERAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED." (layer 1.4.357, run a15; the command buffer's number, 0x1c56b6e8630, is an address and differs in each run). `UNDEFINED` is right as the old layout: the sky pass writes every texel, so what the sky held is not needed.
Q: The picture never [[moved]] to `TRANSFER_SRC_OPTIMAL`, the blit still naming that layout?
A: Stage 4 stops on the blit's layout and on a `READ_AFTER_WRITE` hazard: nothing made the blit wait for the glow pass (run a14).

**Also required.**

- Each move as the figure names it, the last one to `FinalLayout()`.
- The blit with `VK_FILTER_NEAREST`.
- The glow pass's constants pushed with the glow pipeline's `Layout()`: each pipeline has a [[layout]] of its own,
  and its range is in it.

**Write** the whole frame.

@nudge
The figure is the frame, top to bottom. Which of its moves did Step 13 write already?

@nudge
The blit now copies the picture at its own size. What are the source's two corners, and the destination's?

@mine

@seen

## Step 17 · App B: the app, and the paper {quick sim=17}

App B's first form, Step 11 again with other names: `main.cpp`, `Poster.hpp`, `Poster.cpp`, the class
`Apps::Poster`. Its frame clears the target to the paper's colour:

```
Colour paper = Colour::FromHex(0xEDE3D0);          // paper: 237, 227, 208 over 255
```

**The contract.** `Setup` makes the device with `ComputeOperations()`; each frame clears the whole target to `EDE3D0`,
leaves it in `FinalLayout()`, and submits once.

Unlike App A's night, this clear stays: the picture, the chart and the tiles are put on the paper.

**Write** App B's three files.

@mine

@seen Stopped at stage 3: the spec names `Shaders/histogram.comp`, which Step 20 writes.

## Step 18 · The painting's shader {think sim=18}

`Source/Shaders/paint.comp`: one invocation a pixel of a picture of 470 by 250, the README's sunset. It holds a sky's
gradient, the sun and its glow, three ranges of hills, and a grain from the hash, so no part is one flat colour. Pixel
(319, 125), which the check "The picture is painted and on the poster" reads, worked as the shader works it:

```
float x = (319 + 0.5f) / 470;                                 // 0.680: picture pixel (319, 125), across
float y = (125 + 0.5f) / 250;                                 // 0.502: and down
float d = std::hypot((x - 0.68f) * 470 / 250, y - 0.50f);     // 0.002: inside the sun, under 0.085
float green = 0.96f * 255;                                    // 244.8: the sun's green, stored as 245
```

The sun is (1.0, 0.96, 0.80): 255, 245, 204 as bytes, which the check reads give or take the grain. The size comes from
`imageSize()`, so the shader holds no 470 or 250 of its own.

**The contract.** Pixel (x, y), at ((x + 0.5) / width, (y + 0.5) / height), stores, alpha 1:

- the README's sky plus the sun's glow;
- the sun where d < 0.085;
- each range of hills below its ridge, far to near;
- a grain of up to 3 levels from `Hash(x + 4096 y)`.

An invocation past the picture's edge returns.

@byhand
Q: Step 19 dispatches 30 by 16 groups of 16 by 16. How many columns and rows of invocations fall past the edge?
A: 10 columns, 480 − 470, and 6 rows, 256 − 250. They return at once: `paint.comp` has no `barrier()`, so that is right here.
Q: Why the hills far to near?
A: Each range is painted over the ones before it: the nearest, darkest range must be the last.
Q: The grain is up to 3 levels either way. Why may the check's tolerance be 4?
A: 3 for the grain and 1 for the rounding of 244.8 and the like.

**Also required.** Local size 16 by 16; at set 0, binding 0, the picture, `rgba8`, `writeonly`, an `image2D`: the
picture is `R8G8B8A8_UNORM` (Step 19), and the shader only writes it.

**Write** `paint.comp`.

@nudge
`imageSize()` gives an `ivec2`, and `gl_GlobalInvocationID` a `uvec3`. Which type do you compare them in?

@nudge
A ridge is a function of the range k and of x. Which three numbers does the README give for each range?

@mine

@seen Still stopped at stage 3: `RunApps` checks `histogram.comp` before it runs the app, and nothing dispatches
`paint.comp` until Step 19.

## Step 19 · The painting {think sim=19}

The picture never changes, so it is painted once, in `Setup`, through `ImmediateSubmit`
([Lesson 15](lesson:15#step-16), Step 16), which waits for the GPU. Then it stays in `GENERAL`, a layout every later
user accepts, and each frame blits it onto the paper. Its groups, checked first with `ValidateDispatch`
([Lesson 55](lesson:55#step-11), Step 11) so a GPU that could not run them stops the app before anything is recorded:

```
DispatchSize groups = DispatchFor({470, 250, 1}, {16, 16, 1});   // groups: 30 x 16 x 1
uint32_t idle = groups.x * 16 * groups.y * 16 - 470 * 250;      // 5380: invocations with no pixel
int32_t px = 21 + 319, py = 16 + 125;                            // (340, 141): picture pixel (319, 125) on the poster
```

Waiting for a fence orders the CPU after the GPU. For the paint's writes to be visible to commands in later
submissions, Vulkan asks for a dependency on the GPU: a memory barrier after the dispatch. It goes from the compute
shader's storage writes to every stage's memory reads (`Sync::RecordMemoryBarrier`, [Lesson 26](lesson:26#step-25),
Step 25), which records `vkCmdPipelineBarrier2`. The specification 1.4.357: "When vkCmdPipelineBarrier2 is submitted
to a queue, it defines memory dependencies between commands that were submitted to the same queue before it, and those
submitted to the same queue after it." Left out, it passed every stage here (run b20, below): checked only by reading.

**The contract.** `"picture"` makes the picture, 470 by 250 `R8G8B8A8_UNORM`, and `"paint"` paints it once, in one
`ImmediateSubmit`. Each frame blits it from `GENERAL` onto the poster at (21, 16), at its own size.

@details Need a reminder? A lambda that captures by reference
`ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) { ... })` hands over a function written in place. `[&]` lets
its body use the surrounding function's variables by reference; it runs before `ImmediateSubmit` returns, so they still
exist.
@end

@byhand
Q: The picture blitted to (0, 0), not (21, 16). Which check fails?
A: "The picture is painted and on the poster": (340, 141) is no longer the sun's pixel. 11 of 12 pass (run b21).
Q: The barrier after the paint left out?
A: Every stage passes (run b20): the synchronisation checks reported nothing, and on this GPU the writes were there. Write it anyway: checked only by reading.
Q: Why may the blit read the picture in `GENERAL`?
A: `vkCmdBlitImage`'s source may be in `GENERAL` as well as `TRANSFER_SRC_OPTIMAL`; so may the count's `imageLoad` and Step 24's `ReadBack`, which is given the layout.
Q: The clear and the blit both write the target. What orders them?
A: A barrier from the clear's transfer write to the blit's transfer write, as in [Lesson 56](lesson:56#step-12), Step 12: they change no layout between them.

**Also required.**

- A target under 512 by 512 refused with `InvalidArgument`, because the poster's places are fixed pixels: checked
  only by reading, every run here is 512.
- Groups past the limits refused with `NotSupported`, and the groups logged: `the picture: 30 x 16 groups of 16 x 16`.
- The picture's usage: storage, and transfer source for the blit.
- In the `ImmediateSubmit`: the picture [[moved]] from `UNDEFINED` to `GENERAL`, the dispatch, then that barrier.
- The blit after the clear and a barrier from it, `VK_FILTER_NEAREST`.
- The pool: 2 sets, a storage image and a storage buffer a set, so Step 21's set fits.

**Write** the steps `"picture"` and `"paint"`, and the picture in the frame.

@nudge
`ImmediateSubmit` takes a function of the command buffer. Which four things does it record here?

@nudge
App A's blit had the same size on both sides. Which of this blit's corners move?

@mine

@seen Still stage 3, as at Step 18: `RunApps` runs the app only once stage 3 passes, at Step 20, so the painting is
first seen there.

## Step 20 · The shader: counting in shared memory {think sim=20}

`Source/Shaders/histogram.comp`: the histogram of the picture's top-left `size.x` by `size.y` pixels, the area the push
constants give, in three parts with two workgroup barriers (Step 8's figure, again below). A pixel's bin is the sum of
its three stored bytes over 12, in whole numbers. `imageLoad` of an `rgba8` image gives each byte over 255; times 255,
rounded, it is the byte again, exactly. The sun's pixel:

```
float loaded = 245.0f / 255.0f;                           // 0.961: what imageLoad gives for a stored 245
uint32_t byte = uint32_t(std::round(loaded * 255.0f));    // 245: the byte again, exactly
uint32_t bin = (255u + byte + 204u) / 12u;                // 58: the sun's bin
uint32_t last = (255u + 255u + 255u) / 12u;               // 63: white, the last of the 64
```

The CPU will count the read-back bytes the same way (Step 24), so the two counts can be compared exactly.

@figure histogram

**The contract.** Each group counts its pixels inside the area into 64 shared bins, in the figure's three parts, and
adds each bin that is not 0 into the buffer's `counts`. No invocation returns.

@byhand
Q: The bins never set to 0. What does the sweep see?
A: Each group adds to what its bins held: case 470 by 250 counted {os|2103680860, 785516220 and 1621895340 of 117500 in three runs, and all eight cases fail each time|987979484, 48076220 and 2533281828 of 117500 in three runs. Six of the eight cases fail in the first run, five in the others} (run b01).
Q: Zeroed, but no `barrier()` after the zeroing?
A: The counts fit zeroing that came after some counting on this GPU, the same in three runs: case 1 by 1 counts 0 of 1, and all eight cases fail (run b02). Stage 3 cannot see one missing `barrier()` while the other is there; the sweep did.
Q: No `barrier()` before the adds into the buffer?
A: Invocations 0 to 63 hand on their bins before the rest have counted: case 16 by 16 counts 16 of 256, and six cases and two bars fail (run b03).
Q: `+=` in place of `atomicAdd`, first into the shared bin, then into the buffer?
A: Into the shared bin, adds are lost: case 16 by 16 counts 74 of 256 in all three runs (run b05). Into the buffer, two groups' adds to one count collide now and then: case 470 by 250 counted {os|117326, 117499 and 117244 of 117500|117500, 117500 and 117288 of 117500: right twice, and wrong in the third run} (run b06). Stage 3 sees only that some add is atomic; here the whole picture's case caught it{os|,| in one run of three;} on another GPU it may not.
Q: A return past the area's edge, after the first `barrier()`?
A: Invocations 0 to 63 that return take their bins' counts with them: case 1 by 1 counts 0 of 1, and six cases fail (run b08).
Q: No bounds check, or the picture's bounds in place of the area's?
A: Every invocation of the dispatch counts its pixel: case 1 by 1 counts 256 of 1 in both, and seven and six cases fail (runs b15, b16).

**Also required.**

- Local size 16 by 16, in the spec's `shader` file.
- Set 0, binding 0: the picture, `rgba8`, `readonly`, `image2D`.
- Set 0, binding 1: a std430 buffer, `counts`, of 64 `uint`.
- Push constants `uvec2 size`, the 8 bytes Step 21 pushes.
- Both adds with `atomicAdd`: stage 3 looks for `OpAtomicIAdd`, and with no [[atomic]] add `RunApps` stops there
  (run b07).
- Both `barrier()`s: stage 3 looks for `OpControlBarrier`, and with neither `RunApps` stops there (run b04).

**Write** `histogram.comp`.

@nudge
`gl_LocalInvocationIndex` is a `uint`, 0 to 255. Which invocations zero the bins, and which hand them on?

@nudge
Lesson 56's shaders returned past the edge. What must an invocation with no pixel still do here?

@mine

@seen Four stages pass, and the first check of the poster: the sunset on the paper. The bars and the tiles are Steps 23
and 24's. The app's log, `Output/RunApps/Poster.log`, has Step 19's line `the picture: 30 x 16 groups of 16 x 16`
(`renders/window.out` shows it from a real run).

## Step 21 · The count, each frame {quick sim=21}

A `Setup` step `"counting"`, and `RecordCount`, a function of the app's that records one count of a given area. The
groups of three of the sweep's areas, and the buffer:

```
DispatchSize one = DispatchFor({1, 1, 1}, {16, 16, 1});       // one: 1 x 1 x 1, 255 invocations with no pixel
DispatchSize less = DispatchFor({15, 15, 1}, {16, 16, 1});    // less: 1 x 1 x 1; rounded down it would be 0
DispatchSize odd = DispatchFor({33, 47, 1}, {16, 16, 1});     // odd: 3 x 3 x 1
size_t bytes = 64 * sizeof(uint32_t);                         // 256: the counts buffer
```

The shader only adds to the counts, so each count starts with `vkCmdFillBuffer` writing 0, and a barrier from that
write to the shader's reads and writes ([Lesson 26](lesson:26#step-25), Step 25).

**The contract.** `"counting"` makes the counts buffer, its set and the count's pipeline. `RecordCount(cb, width,
height)` records one count of that area from zero; each frame starts with a count of 470 by 250.

**Also required.**

- The buffer from `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19), 64 zeros, usage storage, vertex and transfer
  destination.
- The set: the picture in `GENERAL`, and the whole buffer.
- The pipeline from `histogram.comp`, with an 8-byte push range.
- The area pushed, and `DispatchFor` of it dispatched, after the fill and its barrier.

Measured: rounded down, case 15 by 15 has no group and counts 0 of 225, and every case but 16 by 16 fails (run b14).
With no fill, each count adds to the one before: case 16 by 16 counts 482 of 256 (run b18). With no barrier after the
fill, stage 4 stops on a hazard at every count: "vkCmdDispatch(): READ_AFTER_WRITE hazard detected. Shader stage
VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer 0x120000000012[counts], which was previously written by vkCmdFillBuffer."
(run b19).

**Write** the step `"counting"`, `RecordCount`, and the count in the frame.

@mine

@seen As at Step 20: every frame now counts the picture, and nothing draws the counts yet.

## Step 22 · The bars' shaders {think sim=22}

`Source/Shaders/bars.vert` and `bars.frag`: one bar a bin, each bar one [[instance]] of the draw. `vkCmdDraw`'s
instance count draws the same six vertices that many times, and `gl_InstanceIndex` tells the shader which repeat it is
in. [[Instance]] k is bin k: six vertices, two triangles, their corners from `gl_VertexIndex`, and the count arriving as
its one vertex input, `uint count` at location 0 (Step 23). Step 23 also sets the viewport to the chart, 448 by 150, so
the shader works in the chart's own units: x from 0 to 1 across it, the bar's height a fraction of it. The tallest
bar, bin 15, with 12394 pixels (`renders/window.out`):

```
float up = std::min(std::sqrt(12394.0f) / 128.0f, 1.0f);   // 0.870: bin 15's 12394 pixels, of the chart's height
float rows = up * 150.0f;                                   // 130.5: the bar is rows 305 to 434
float across = 15.0f / 64.0f;                               // 0.234: its left edge, of the chart's width
float t = 15.0f / 63.0f;                                    // 0.238: its colour, from violet toward amber
float red = 0.42f + (1.0f - 0.42f) * t;                     // 0.558: 142 as a byte
```

A square root, so the sun's 866 shows beside the hills' thousands. Clip space's y points down in Vulkan, so a
height `up` is the clip-space y `1 − 2 up`, from the chart's bottom row.

**The contract.** Vertex k of instance i is corner k of (0, 0), (1, 0), (1, 1), (0, 0), (1, 1), (0, 1). It sits across
`(i + corner.x × 6 / 7) / 64`, up `corner.y × min(sqrt(count) / 128, 1)`, at clip (across × 2 − 1, 1 − up × 2, 0, 1),
and hands the bin on, `flat`. The fragment shader paints `mix((0.42, 0.36, 0.85), (1.0, 0.82, 0.35), bin / 63)`.

@byhand
Q: The sun's bin, 58, holds 866. How high is its bar, and at which columns?
A: sqrt(866) / 128 × 150 = 34.5 rows, rows 401 to 434; columns 32 + 7 × 58 = 438 to 443. "The sun has its bar" reads (440, 405).
Q: Why 6 / 7 of the bar's place?
A: 448 pixels over 64 bins is 7 a bin: the bar is the first 6, and the seventh is the gap between bars.
Q: Bin 15's colour in full?
A: 142, 120, 186, which "The tallest bar reaches its count" reads at (139, 310).
Q: Why `flat`?
A: GLSL refuses an integer input to a fragment shader that is not `flat`: there is nothing between two whole numbers to interpolate. The vertex shader's output says `flat` too, so the two declarations read the same.

**Also required.** Both shaders meet at location 0: `bars.vert`'s output and `bars.frag`'s input, a `flat uint`.

**Write** `bars.vert` and `bars.frag`.

@nudge
Which built-in tells the vertex shader which bar it is drawing, and which tells it which corner?

@nudge
A count of 16384 fills the chart. What is `sqrt(16384) / 128`?

@mine

@seen As at Step 21: the two shaders compile, and nothing draws with them yet.

## Step 23 · The bars {think sim=23}

A `Setup` step `"bars"`, a graphics pipeline from your builder ([Lesson 21](lesson:21#step-16), Step 16 for vertex
input), and the chart in every frame. The counts buffer is vertex binding 0 at `VK_VERTEX_INPUT_RATE_INSTANCE`, so the
input [[moves]] on one `uint32_t` an [[instance]], not a vertex: every vertex of bar k reads count k. Clip space's -1 to 1
maps onto the viewport; bar 15's left edge through two viewports:

```
float clip = 0.234375f * 2.0f - 1.0f;                  // -0.531: bar 15's left edge in clip space
float chart = 32.0f + (clip + 1.0f) / 2.0f * 448.0f;   // 137: on the poster, with the chart's viewport
float whole = 0.0f + (clip + 1.0f) / 2.0f * 512.0f;    // 120: with the whole target's viewport
```

The chart sits on a dark panel. A rendering clears its render area, and only it: "Values in imageView are loaded and
stored according to the values of loadOp and storeOp, within the render area for each device specified in
VkRenderingInfo." (the specification 1.4.357, `VkRenderingAttachmentInfo`). So a rendering over the panel with
`VK_ATTACHMENT_LOAD_OP_CLEAR` clears the panel and keeps the picture above it; the attachment is the structure
[Lesson 45](lesson:45#step-15), Step 15 fills.

@figure bars

**The contract.** `"bars"` builds the pipeline from the two shaders. Each frame, after the blit, draws the counts as 64
[[instances]] of 6 vertices, in a rendering over the panel cleared to `1B1E2B`, with the chart's viewport.

@byhand
Q: The counts at `VK_VERTEX_INPUT_RATE_VERTEX`. What do the bars read?
A: Each bar's six vertices read counts 0 to 5, all 0 here (bins 0 to 5 are empty, `renders/window.out`): the bars vanish, and two checks of the bars fail (run b09).
Q: One instance, not 64?
A: Only bin 0's bar is drawn, and it is empty: the same two checks fail (run b11).
Q: The whole target's viewport, not the chart's?
A: The bars spread over 512 by 512, bar 15 from column 120: three checks of the bars fail (run b12).
Q: Culling left at the builder's default, back faces culled?
A: The bars are drawn all the same (run b10): their corners, in the shader's order, go counter-clockwise on the screen, which the default counts as the front ([Lesson 21](lesson:21#step-17), Step 17).
Q: No barrier from the count to the bars?
A: Every stage passed (run b13): the synchronisation checks did not report it, and the bars were right here. Write it anyway: checked only by reading.

**Also required.**

- Vertex binding 0, stride 4, at the instance rate; attribute 0, `VK_FORMAT_R32_UINT`, at offset 0.
- Cull mode none, and one colour attachment of the target's format.
- After the count, a barrier from compute storage writes to vertex attribute reads.
- The target to `COLOR_ATTACHMENT_OPTIMAL` before the rendering, and to `FinalLayout()` after it.
- The panel: (21, 280), 470 by 160. The chart's viewport and scissor: (32, 285), 448 by 150.
- The viewport and the scissor set after the pipeline is bound, inside the rendering: the builder makes them dynamic.
- The counts buffer bound as the vertex buffer: it has vertex buffer usage since Step 21
  (`VUID-vkCmdBindVertexBuffers-pBuffers-00627`).

**Write** the step `"bars"`, a helper that begins a rendering over a rectangle cleared to a colour, and the chart in the
frame.

@nudge
`AddVertexBinding` takes a binding, a stride and an input rate. What is the stride of one count?

@nudge
After the blit the target is in `TRANSFER_DST_OPTIMAL`. Which layout does a rendering's attachment need, and which does
the framework need at the end?

@mine

@seen

## Step 24 · The sweep {think sim=24}

The check of Step 8's sizes: a right answer worked out another way, the CPU's histogram of the same bytes, compared
exactly ([Lesson 53](lesson:53#step-2), Step 2). Write it as `Poster::Count`, a public static function, so it can be
tried on a small picture, as Lesson 56 tried `Life::Step`. The function takes the bytes four a pixel, the stride in
pixels, the area's width and height. On a picture of 2 by 2 pixels:

```
std::vector<std::byte> rgba(2 * 2 * 4, std::byte{0});          // 2 x 2 pixels, every byte 0: black
rgba[4] = rgba[5] = rgba[6] = std::byte{255};                    // pixel (1, 0) white
std::array<uint32_t, 64> all = Poster::Count(rgba, 2, 2, 2);     // all[0]: 3, all[63]: 1
std::array<uint32_t, 64> left = Poster::Count(rgba, 2, 1, 2);    // left[0]: 2, left[63]: 0: column 0 only
int32_t tile = 21 + 60 * 7;                                      // 441: tile 7, the whole picture's, starts at 441
```

The bytes come from `ReadBack` ([Lesson 26](lesson:26#step-26), Step 26), once. Each case is then one `ImmediateSubmit`
of `RecordCount`, with a barrier to the host's read after it (`RecordHostReadBarrier`, [Lesson 26](lesson:26#step-15),
Step 15), and `Invalidate` ([Lesson 16](lesson:16#step-13), Step 13) before the CPU reads the mapping.

@figure sweep

**The contract.** `Count` returns the 64 bins of `(r + g + b) / 12` over the area's pixels. `"sweep"` checks each of
the README's eight cases, the GPU's 64 bins against `Count`'s, and each frame shows one tile a case: its verdict.

@byhand
Q: The reference starts at row 1, not row 0. What does the sweep say?
A: Every tile is red, though the GPU counted 1 of 1, 225 of 225 and so on (run b17): a wrong reference fails a right result.
Q: With no fill inside `RecordCount`, what do the cases do?
A: Each adds to the one before: seven of the eight cases fail (run b18).
Q: The host-read barrier left out. What does a run here show?
A: Nothing: [Lesson 26](lesson:26#step-6), Step 6 measured that this GPU gives the CPU the writes with the barrier or without, and the synchronisation checks do not report it. Checked only by reading.
Q: Why compare all 64 bins and not the totals?
A: A count is a whole number, right or wrong ([Lesson 53](lesson:53#step-1), Step 1); two mistakes can keep the total and move pixels between bins.

**Also required.**

- The picture read back once, before the cases.
- Each case logged, `case W x H: counted T of W·H, D of 64 bins differ`, then `the sweep: M of 8 cases match`.
- Tile c at (21 + 60c, 452), 50 by 36, drawn after the bars: a rendering cleared to green `2E9E5B` for a match, red
  `D62828` for a miss, or grey `4C566A` before the sweep.
- The tile's middle, (46 + 60c, 470), is what each case's check reads: tile 0's at (46, 470).

**Write** `Count`, the step `"sweep"`, and the tiles in the frame.

@details Need a reminder? std::array and std::byte
`std::array<uint32_t, 64> bins{}` is 64 numbers in one value, all 0 with the `{}`; it can be returned and compared with
`==`. `std::byte` is a byte that is not a number: `std::to_integer<uint32_t>(b)` or `static_cast<uint32_t>(b)` makes it
one before you add.
@end

@nudge
A pixel's four bytes start at `(row × stride + column) × 4`. Which of the three is the stride, the picture's width or
the area's?

@nudge
`ImmediateSubmit` waits for the GPU. After it, which call makes the GPU's writes visible through the mapping?

@mine

@seen

# Run it

## Step 25 · Run it {quick}

```
RunApps.bat 57
```

**Done when** both apps pass all five stages. Every What you see now on this page is from `RunApps` run here, on
Windows 11 with MSVC 19.51 and lavapipe, with the course's reference framework in place of yours. No run here used a
hardware GPU. To see an app in a real window, add the word `window`: `RunApps.bat 57a window`.

Then play: App A takes another `--seed`, more `--stars`, or `--glow 0` to see the sharp sky alone. App B has no options
of its own: change one of its sweep's cases in `Poster.cpp`, and its tile and its line of the log say how the count
did. No run here changed a case: the eight in the README are the ones measured.

@box At work
A missing [[barrier]] can pass every check on one GPU. Without its workgroup barrier the row blur came out right in 8 of
20 runs here (Step 4), and b13 and b20, two missing pipeline barriers, passed every stage (Step 9). So can a [[halo]]
whose missing value happens to read as the right one for the test's input. A test of such code needs an input that tells
the mistakes apart (App A's stars sit just across a group's edge and corner for that). It also needs a check of the
method where the output cannot see it, as both `expected.spec` files check for the [[barrier]].
@end

# Where this shows up next

- [Lesson 58](lesson:58) sums a workgroup's values through shared memory, a [[barrier]] between each step.
