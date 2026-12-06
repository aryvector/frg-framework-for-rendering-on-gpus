lesson: 57
title: Workgroups and shared memory
emoji: 🤝
kind: Shader
time: about three hours: ten minutes of warm-up, forty-five of reading with measurements, then fourteen steps over two apps, each run.

# Warm-up

One fixit from Lesson 56, about ten minutes. A colleague's gradient fills only a small square in the corner: before you
open a hint, say which built-in runs from 0 to 7 in every group.

@fixit 56a

# Before you start

@outcome
What a workgroup can do that single invocations cannot: share memory, and wait for one another. Two apps of yours put it
to work. App A makes a sky of stars in one compute pass and blurs it into a glow in a second, each group copying the sky
under it, and a halo around it, into shared memory once, waiting, and then averaging 169 pixels from the copy. App B
paints a sunset, counts its pixels into 64 bins of brightness, each group in shared memory first, draws the bins as bars
with a graphics pipeline, and checks the count against the CPU's over a sweep of sizes that are not multiples of the
group: the green tiles are those checks passing. Measured first, on the course's GPU: what the [[barrier]] compiles to,
what a blur without it reads, what shared memory holds before anything writes it, and what each likely mistake in the
two apps looks like to the checks.

**Time:** about three hours: ten minutes of warm-up, forty-five of reading with measurements, then fourteen steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Memory a group shares {background}

A variable declared `shared` in a compute shader is one variable for each workgroup: every invocation of the group
reads and writes the same one, and no other group can reach it. It lives as long as the group runs. This is
{{shared memory|shared-memory|shared memory|Memory that one workgroup's invocations share: a variable declared shared in a compute shader, one copy for each group, which only that group reads and writes, and which lasts as long as the group runs.}}.
How much a group may have is a limit Lesson 55 checked, `maxComputeSharedMemorySize`: at least 16384 bytes on every
device, here:

@terminal renders/make.out 2-2

The blur that Steps 2 to 6 measure has a tile of 66 floats, 264 bytes; App A's (Step 7) has 784 entries of four floats,
12544 bytes. A blur reads each column three times, once for itself and once for each neighbour. Through shared memory,
each column is worked out once, by its own invocation (and a group's two edge columns once more, as the halo of the
group beside it), and then read from the tile.

## Step 2 · The tile, and its halo {background}

The blur measured in this Part is the smallest there is: one row, each pixel the average of three. A group of 64
invocations blurs 64 columns. The first and the last of them need a neighbour outside the group: column 63 for group
1's first, column 128 for its last. Another group's tile cannot be read, so the group loads those two columns itself,
one more entry at each end, the
{{halo|halo|halo,halos|The entries of a workgroup's tile in shared memory that lie outside the group's own pixels: the neighbours its edge pixels need, loaded by the group itself, because no group can read another's shared memory.}}:

@figure tile

## Step 3 · The barrier {background}

Every invocation writes its own entry and then reads two others. Between the two, every entry must be written:
`barrier()`. What it compiles to:

@terminal renders/make.out 69-72

`OpControlBarrier` with an execution scope of 2, `Workgroup`: no invocation of the group goes on until all of them have
reached it. Its memory semantics, 264, are 0x108: `AcquireRelease` (0x8) with `WorkgroupMemory` (0x100), so the shared
memory written before it is visible after it (the values are SPIR-V's, in the course machine's `spirv.hpp`). Every
invocation of the group must reach the same [[barrier]]. The SPIR-V specification's words, as rust-gpu's documentation
of the instruction quotes them: "When Execution is Workgroup or larger, behavior is undefined unless all invocations
within Execution execute the same dynamic instance of this instruction." Execution is the instruction's first operand,
here 2, `Workgroup`, so the rule holds for `barrier()`. So both apps' shaders let an invocation past the edge return
after the [[barrier]], never before it.

On the course's GPU the picture cannot show that rule. App A at its 512 by 512 has no invocation past the edge: 32
groups of 16 cover 512 exactly. So App A was run at 500 by 512, where the last group of each row of groups has 4 columns
of picture and 12 columns past its edge, 192 invocations, once with their return after the [[barrier]] and once before
it, with the tile filled first both times, so that only the [[barrier]] differs (`renders/early_return.sh`):

@terminal renders/early_return.out

Not one pixel differs, and the validation layer (1.4.357, with its synchronisation checks, as `RunApps` runs it) reported
nothing: stage 4 passed both times. Undefined behaviour that this GPU happens to run right:
no check can see it in App A, so it is a rule you check by reading. In App B an early return is worse than undefined,
as Step 8 says: there the invocations that would return still have work to do after the [[barrier]].

## Step 4 · Measured: a blur without its barrier {background}

One row of the blur, 256 columns in 4 groups of 64, compared with the same blur worked out on the CPU. Without the
[[barrier]], ten times in a new device, then ten times in another new device while two other threads keep the CPU busy:

@terminal renders/make.out 1-24

In the first new device its first two runs went wrong, always at 15, 31 and 47, and every run after was right; in the
busy one, its first. The whole program run a second time (`renders/make.out`, lines 35 to 58) did not do all the same:
the first device again went wrong in its first two runs; the busy one, not at all. The course's GPU runs a group
as subgroups of 8 (line 2). Columns 15, 31 and 47 are each the last of a subgroup, and each one's right neighbour, 16,
32 and 48, is white. A subgroup that reads before the next subgroup has written fits all three, and the rest of the
row too, where a neighbour not yet written, read as 0, looks the same as a black one. Why the later runs are right, the
measurement cannot say. One reading fits it: an entry read before its writer gets there still holds the stripes an
earlier run of the same blur left in it. But what an entry nobody has written holds is not promised: on this GPU it was
an earlier blur's value in some entries and 0 in others (Steps 5 and 6). What fits the measurement:

@figure no_barrier

So the picture shows a missing [[barrier]] only sometimes: here, in some of a new device's first runs and at three
columns; on another GPU anywhere, or never. That is why both apps' `expected.spec` check the compiled shader for the
[[barrier]] itself, `OpControlBarrier`, and why `RunApps` stops at stage 3 without one.

## Step 5 · What shared memory holds before it is written {background}

A shader that reads its shared array without writing it, the first 64 entries of each group's, run in one device right
after five blurs of one row (the five ways of Step 6, in that device):

@terminal renders/make.out 31-33

1065353216 is 0x3F800000, the bits of the float 1.0: each value is one a blur put in its tile. Shared memory starts
with whatever was there, and Vulkan promises nothing about what that is. It is not always the last value written
either: Step 6's row without its right halo reads 0 from `tile[65]`, an entry the three blurs before it in the same
device had each set to 1.0 in groups 0 to 2. Vulkan 1.3 can zero it for you, as a feature,
`shaderZeroInitializeWorkgroupMemory`, which (in the words of Vulkan-Docs 1.4.357, which every quotation of the Vulkan
specification on this page is from) "specifies whether the implementation supports initializing a variable in
Workgroup storage class"; your framework does not ask for it, and both apps write every entry before they read it:
App B sets its bins to 0 first (Step 8).

## Step 6 · Measured: the halos {background}

The same row with each halo left out, in a device that had run nothing before this table. Its row without the
[[barrier]] was right in this run of the program, and wrong at Step 4's three columns in the second (line 61):

@terminal renders/make.out 25-30

A missing right halo shows at every group's last column, 63, 127 and 191, black instead of a third: the entry never
written read 0 here. A missing left halo shows nowhere: the column before each group, 63, 127 or 191, is black, and the
entry never written read 0 here too. Both rest on what an unwritten entry held on this GPU, in this run (Step 5): on
another GPU, or after other work, either could read something else, and the missing left halo could show. Fixit 57a
works backwards from a bug report of the same black columns, to a cause that does not rest on it.

So a picture of these stripes alone cannot catch a missing left halo: the value that halo brings in is black at every
group's edge, the same as what the unwritten entry read. A check of a halo needs something bright just across the edge
the halo reaches over. App A's sky has a star just across one group's edge and another just across a group's corner,
for that (Step 7), and its checks read their glow on the near side.

## Step 7 · A tile in two dimensions {background}

App A blurs a picture of 512 by 512 in groups of 16 by 16, each pixel the average of the 13 by 13 pixels around it, 6
on every side. Each group's tile is its 16 by 16 pixels and a [[halo]] of 6 on every side: 28 by 28 entries.

@figure tile2d

Three things are new against Step 2's row:

- **The [[halo]] has corners.** A pixel near a group's corner averages pixels diagonally beyond it, in neither of the
  strips beside the group. Four strips are not enough: Step 9 measures a [[halo]] without its corners.
- **More entries than invocations.** 784 entries, 256 invocations. Invocation k fills entries k, k + 256, k + 512 and,
  for k below 16, k + 768 (784 is 3 × 256 + 16): a loop that starts at the invocation's place in the group and steps
  by the group's size. An entry is a pixel, in the group or in the [[halo]]: the loop does not tell them apart, so the
  corners come with the rest.
- **What sharing saves.** Each entry is the sky sampled once. Without the tile each pixel would sample it 169 times:
  512 × 512 × 169 = 44,302,336 samples a frame. With it, the 1024 groups sample 1024 × 784 = 802,816, about 55 times
  fewer, and a pixel's 169 reads are from shared memory.

What each entry samples is App A's first older topic, Lesson 28's filtering. The sky is 128 by 128 and the picture 512
by 512: each texel covers 4 by 4 pixels, and an entry samples the sky at its pixel's centre. Lesson 28, Step 2: the
coordinate times the size, less half a texel, falls between two texel centres, and linear filtering mixes the two by how
near it is to each. Along one row, under the white star at texel 14 of row 50:

@figure magnify

Each weight is a whole number of eighths, so the sum is exact even on a GPU with Vulkan's fewest sub-texel bits, 4
(16 places between two centres; this GPU has 8, `renders/formats.out`, Step 10). A [[halo]] at the picture's edge
samples pixels past it, at coordinates below 0 or above 1, where the sampler's address mode decides (Lesson 28, Step 4):
clamp to edge gives the edge texel; repeat, the sampler's default in your framework, gives the far side's.

## Step 8 · Counting together {background}

App B counts how many pixels of a picture fall in each of 64 bins of brightness: a histogram. Each pixel adds 1 to one
bin, and many pixels add to the same bin at the same moment. `bins[b] += 1` is three operations, a read, an add and a
write: two invocations that both read before either writes both write the old value plus one, and one add is lost. An
{{atomic|atomic-operation|atomic,atomically|An operation on memory that reads, changes and writes a value as one step, so that no other invocation's access to that value can come between: atomicAdd in GLSL, OpAtomicIAdd in SPIR-V.}}
add, `atomicAdd(bins[b], 1u)`, does the three as one step that nothing comes between, in shared memory or in a buffer;
it compiles to `OpAtomicIAdd`.

Why count in shared memory first: the picture's 117,500 pixels, each added straight into the buffer's 64 counts, would
be 117,500 [[atomic]] adds to 64 places that every group shares. Counted by each group into its own 64 bins first, the
buffer gets at most 64 adds a group, one for each bin that is not 0: at most 480 × 64 = 30,720 for the picture's 480
groups of 16 by 16. A group's count, in order:

@figure histogram

Two [[barriers]], each for a hand-over between invocations: 64 invocations zero the bins that all 256 add to, and all
256 add to the bins that 64 invocations read. The zeroing is Step 5's lesson: nothing promises 0. And every invocation
reaches both [[barriers]]. An invocation past the edge of the area counted has no pixel, so it adds nothing, but it does
not return, and here returning would break more than a rule: invocations 0 to 63 add one bin each to the buffer after
the second [[barrier]], whatever their own pixel, so one of them that returned would take its bin's count with it (Step 9,
run b08).

Which sizes to check is Lesson 54's question (its Step 2: the edges, chosen on purpose). The counting is right or wrong
at a group's edges, so App B's sweep has one pixel, less than a group, exactly a group, one past it, a column, a row,
neither side a multiple, and the whole picture.

## Step 9 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every
line of what was said is in `renders/appvariants.out`; run a15 was made again on 22 November, `renders/a15_now.sh`,
because the framework's frame loop of 13 November added a second error to it, a fence "in use", which today's framework
no longer gives). The runs are named by app and number, the checks by what they read: App A's are the filter
(55, 201), the glow (50, 201), the group's edge (66, 281), the corner (82, 338) and the sky's edge (0, 305); App
B's, the picture, the tallest bar, above it, the sun's bar, and the eight cases:

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 57 | no `barrier()` | stage 3 | "The tile is whole before anyone reads it" |
| a02 | 57 | no [[halo]]: each invocation its own pixel only | stage 5, 3 of 5 | the group's edge, the corner |
| a03 | 57 | the [[halo]] as four strips, no corners | stage 5, 4 of 5 | the corner |
| a04 | 57 | the tile from the group's first pixel, not 6 before it | stage 5, 1 of 5 | all but the sky's edge |
| a05 | 57 | one entry an invocation: the loop steps by 784 | stage 5, 2 of 5 | the filter, the glow, the group's edge |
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
| a15 | 26 | the sky never [[moved]] to `GENERAL` | stage 4 | a layout (`renders/a15_now.out`) |
| b01 | 57 | the bins never set to 0 | stage 5, 5 of 12 | above it, and six cases; the counts not the same in each run |
| b02 | 57 | no [[barrier]] after the zeroing | stage 5, 4 of 12 | all eight cases |
| b03 | 57 | no [[barrier]] before the adds into the buffer | stage 5, 4 of 12 | the tallest bar, the sun's bar, six cases |
| b04 | 57 | neither [[barrier]] | stage 3 | "The bins are zeroed before anyone counts, and counted before anyone reads them" |
| b05 | 57 | `+=` into the shared bin | stage 5, 4 of 12 | the tallest bar, the sun's bar, six cases |
| b06 | 57 | `+=` into the buffer | passes, 12 of 12 | none |
| b07 | 57 | neither add [[atomic]] | stage 3 | "Each pixel is counted with an atomic add" |
| b08 | 57 | a return past the area's edge, between the [[barriers]] | stage 5, 6 of 12 | six cases |
| b09 | 21 | the counts at `VK_VERTEX_INPUT_RATE_VERTEX` | stage 5, 10 of 12 | the tallest bar, the sun's bar |
| b10 | 21 | culling left at the builder's default | passes, 12 of 12 | none: the bars face the front |
| b11 | 21 | one instance, not 64 | stage 5, 10 of 12 | the tallest bar, the sun's bar |
| b12 | 21 | the whole target's viewport, not the chart's | stage 5, 9 of 12 | the three of the bars |
| b14 | 54 | the groups rounded down | stage 5, 5 of 12 | seven cases: all but 16 by 16 |
| b15 | 54 | no bounds check | stage 5, 5 of 12 | seven cases: all but 16 by 16 |
| b16 | 54 | the bounds of the picture, not of the area | stage 5, 6 of 12 | six cases |
| b17 | 54 | the CPU's reference skips row 0 | stage 5, 4 of 12 | all eight cases |
| b18 | 54 | no fill before a count | stage 5, 4 of 12 | above it, seven cases |
| b13 | 26 | no [[barrier]] from the count to the bars | passes, 12 of 12 | none: Step 23 |
| b19 | 26 | no [[barrier]] after the fill | stage 4 | a hazard at every count |
| b20 | 26 | no [[barrier]] after the paint | passes, 12 of 12 | none: Step 19 |
| b21 | 56 | the picture blitted to (0, 0), not (21, 16) | stage 5, 11 of 12 | the picture |

The lessons are those each mistake belongs to: this lesson's (57), the older ones the apps use, and Lesson 56's
blit. Every check of both apps fails for at least one mistake aimed at it, and every older lesson the apps use has
mistakes that are caught, by a check of the picture or at stage 4. Five runs pass every stage. Two of them are no mistake at all: `texture()`
with no level compiles, in a compute shader, to what `textureLod()` at level 0 does (a10), and culling left on keeps
bars that face the front (b10). Three are mistakes that nothing here sees: the add into the buffer without `atomicAdd`
(b06), which gave the right counts in three runs, and the [[barriers]] from the count to the bars and after the paint
(b13, b20), which the synchronisation checks did not report. Write them as the page says, and check them by
reading. Runs b01, b02, b03, b05 and b06 were made three times each: b02, b03, b05 and b06 are races, two invocations
reaching one value with nothing to order them, and b01 reads what shared memory held. On this GPU the three runs of each
race came out the same, and b01's did not: what the unwritten bins held changed from run to run (the first run's counts
differ from the other two's). On another GPU the races may not come out the same either.

A second check of App A, of its README rather than of a mistake: `renders/model57a.py` works the picture out on the
CPU, from the README's rules alone, and compares it with the app's capture, pixel by pixel (`renders/model57a.sh`):

@terminal renders/model57a.out

Within 2 levels of 255 everywhere, at three settings: what differs is rounding, the GPU's filter and sums against
numpy's doubles, as Lesson 28, Step 5 found for a filter by hand.

# Part 2 · Where the code goes

## Step 10 · Two apps, and where their code goes {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/57a/Source/` (new) | `main.cpp`, `Starfield.hpp`, `Starfield.cpp`, `Shaders/sky.comp`, `Shaders/glow.comp` | 11 to 16 |
| `Apps/57b/Source/` (new) | `main.cpp`, `Poster.hpp`, `Poster.cpp`, `Shaders/paint.comp`, `Shaders/histogram.comp`, `Shaders/bars.vert`, `Shaders/bars.frag` | 17 to 24 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21), as in Lesson 56. Each also uses two older lessons, where
it needs them:

- App A uses [Lesson 28](lesson:28) (the sky sampled with linear filtering, at each pixel's centre, clamped at its
  edge) and [Lesson 26](lesson:26) (the barrier between the two passes, and each image in the layout its next user
  expects).
- App B uses [Lesson 21](lesson:21) (the bars: a graphics pipeline from your builder, one count an instance as its
  vertex input) and [Lesson 54](lesson:54) (a sweep of sizes at a group's edges, every case checked and reported).

`RunApps` checks each app in five stages and stops at the first that fails ([Lesson 56](lesson:56#step-6), Step 6).
Stage 3 reads the compiled shader for what the picture cannot be trusted to show, a [[barrier]] above all (Step 4);
stage 4 runs the app with the validation layer and its synchronisation checks, and fails on any error or hazard the
layer reports (your framework's messenger logs each one and lets the call go on; the run then ends with code 1); stage 5
reads the picture. Every `RunApps` run on this page, Step 9's and those below, was made with validation layer 1.4.357, on
lavapipe (llvmpipe, a GPU in software, Vulkan 1.4.318). What the two
apps need of the course's GPU, which has all of it (`renders/formats.sh`):

@terminal renders/formats.out

Both apps' groups of 16 by 16 are 256 invocations: Vulkan 1.4's least, more than Vulkan 1.3's 128 (Lesson 55, Step 5),
so each app checks those groups with `ValidateDispatch` before it records anything: App A in its `"glow pass"`
step (Step 15), App B in its `"picture"` step, before the paint (Step 19). No window can be opened here, as this
machine has no display. The framework's `--headless_surface` runs the same window path on a surface with no screen: a
swapchain, its images as the targets, `B8G8R8A8_UNORM`, each frame presented. Both finished apps on it, each capture
checked against its `expected.spec`, with the lines each app logs; then App B's picture counted again from its capture,
the bins the bars of Steps 22 and 23 are drawn from (`renders/window.sh`):

@terminal renders/window.out

`RunApps 57` runs both apps, App A and then App B; `RunApps 57a` runs only App A. Run `RunApps.bat 57a` (Linux:
`./RunApps.sh 57a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 11 · App A: the app, and the night {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Starfield.hpp` and `Starfield.cpp`. The class
`Apps::Starfield` makes the device in `Setup` and, each frame, clears the whole target to `040614`, the top of the night
sky, and leaves it in the layout the framework expects. Its input is the command line, which the framework reads; its
result, a captured frame of that one colour. A device that cannot be made, or a submission that fails, comes back from
`Setup` or `ExecuteIteration` as an error, which the framework logs before it ends the run with code 1.

@idea
1. **Lesson 56's shape.** One line of `main`, a class derived from `FRG::Framework::App`, `Setup` as `RunSteps` with the
   device first, a frame that is one command buffer and one `Submit` ([Lesson 56](lesson:56#step-8), Step 8).
2. **A device for compute work.** Both of this app's passes are compute shaders: `ComputeOperations()` asks for a queue
   family that can also dispatch them (Lesson 06, Step 16); drawing, which the blit of Step 16 needs as well, is on by
   default. `CreateDevice` takes the set moved in: it cannot be copied.
3. **A frame to replace.** The finished app never clears the target: Step 16's blit writes every pixel of it. Until
   then the clear is something to see, and Step 13 replaces it.

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Starfield.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Starfield`.
2. `Starfield.hpp`: the class `Starfield`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor and the two overrides, `Setup` and `ExecuteIteration`.
3. `Starfield.cpp`: the constructor passes the name `"Starfield"` and a one-line brief to `App`. `Setup` returns
   `RunSteps` of one step, `"device"`: a `DeviceFeatureSet`, its `ComputeOperations()`, given to `CreateDevice` moved.
4. `ExecuteIteration`: begin the frame's command buffer for one submission; move the target, the `Image()` of the
   frame's `Target()`, from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with
   `TransitionImage`, colour aspect.
5. Clear it with `vkCmdClearColorImage` to `Colour::FromHex()` of `0x040614`, as a clear colour, over its one level
   and one layer.
6. Move it to the target's `FinalLayout()`; end the command buffer; return what the frame's `Submit` returns.

@rules
the class `Apps::Starfield`, derived from `FRG::Framework::App`, in `Source/Starfield.hpp` and `Source/Starfield.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README's "Files" names these.
a device with `ComputeOperations()` | both passes are compute shaders: the set asks for a queue family that can dispatch them, and the framework chooses a GPU that has everything the set requires.
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL` before the clear, and in `FinalLayout()` at the end | Lesson 56, Step 8's rules, for the same reasons: "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`), and the framework reads the target from `FinalLayout()` after the frame.
one `Submit` a frame | `Frame::Submit` refuses a second ("Frame::Submit called twice in frame N: a frame submits once", `InvalidArgument`), and the caller of `ExecuteIteration` reports none ("ExecuteIteration must Submit exactly once; frame N submitted 0 times") (`Framework/App.hpp`, `Frame::Submit`).

@checks Stage 3 first looks for `Source/Shaders/glow.comp`, which Step 14 writes: no check is read until then.

@hint
Lesson 56's Step 8 files, with the names changed and another clear colour. `Common::Colour` is in `Common/Colour.hpp`;
`Resources::TransitionImage` in `Resources/Image.hpp`. The trap is still `DeviceFeatureSet`: make it, call
`ComputeOperations()` on it, then `std::move` it in.

@pseudo
main(argc, argv): return Run<Apps::Starfield>(argc, argv)

Starfield(): App("Starfield", "A starfield, made by one pass and ...")

Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet; features.ComputeOperations()
              return CreateDevice(move(features)) })

ExecuteIteration(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST,
                         FromHex(0x040614) as a clear colour, all of it)
    TransitionImage(cb, target, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 14 writes.

## Step 12 · The sky's shader {think}

@job
`Source/Shaders/sky.comp`, new: the first pass's shader, one invocation a texel of a sky of 128 by 128. A texel holds a
random star when a hash of its place and the seed says so, with a brightness and a tint from the same hash; four texels
always hold the README's fixed stars; every other texel is black. It stores the colour, alpha 1, into the sky at set 0,
binding 0, and reads the seed and the number of stars from push constants. Nothing runs it until Step 13.

@idea
1. **Stars from a hash.** Each texel decides alone whether it holds a star, from a hash of its place and the seed: the
   PCG hash the README gives, 32-bit unsigned arithmetic that every GPU does the same way. The same seed gives the same
   sky every run, with no list of stars to upload: about 12 texels in a thousand, some 200 stars in 16384 texels.
2. **Four stars that are always there.** The checks read the glow just across a group's edge, just across a group's
   corner, beside a star, and across the sky's edge (Step 7): each beside one of four stars placed at fixed texels,
   where no random star of seed 57 reaches.
3. **The options as push constants.** The block holds `seed`, `stars` and `glow`, in that order: the same 12 bytes
   both shaders read, which Step 13 pushes. This shader reads the first two.

@plan
1. `sky.comp`, new: GLSL version 450; local size 8 by 8; at set 0, binding 0, the sky, `rgba8`, `writeonly`, an `image2D`;
   a `push_constant` block of `seed`, `stars` (`uint`) and `glow` (`float`).
2. A function `Hash` of a `uint`: the README's three lines. The four fixed stars as two constant arrays, their texels
   and their colours.
3. `main`: the texel is the global invocation [[id]]'s x and y; past 128 on either, return. `h` is `Hash` of
   x + 128 × y + 16384 × the seed. When h modulo 1000 is below `stars`: u is h's bits 10 to 17 (shifted right by 10,
   then the low 8 bits) over 255, the brightness 0.2 + 0.8 × u × u, the tint the README's colour for h's bits 18 and
   19, the colour their product; else black. A fixed star's texel takes its colour instead. `imageStore()` it, alpha 1.

@rules
the hash, and the star rule, as the README gives them | the checks read beside the four fixed stars, at places where no random star of seed 57 reaches; another rule may put one there. No check reads a random star itself.
the four fixed stars: white at (14, 50), pale yellow at (15, 70), blue-white at (19, 83), white at (127, 76) | every check of the picture reads beside one of them (Step 7, Step 14).
local size 8 by 8, and a texel past 128 returns | Step 13 dispatches 16 by 16 groups of 8 by 8 for the sky's 128 texels a side, so none is past the edge; `sky.comp` tests anyway, as every shader of Lesson 56 does.
the push block: `seed`, `stars` (`uint`), `glow` (`float`), in that order | Step 13's `Settings` is the same three fields, 12 bytes, and the C++ pushes them as they lie in memory: `seed` at byte 0, `stars` at 4, `glow` at 8.

@checks Still stage 3: `glow.comp` is Step 14's.

@hint
In GLSL, `uint` arithmetic wraps at 2^32 by itself, as the hash needs; a constant array is
`const ivec2 kFixed[4] = ivec2[4](...)`; `p == kFixed[i]` compares both coordinates.

@pseudo
sky.comp: local size 8 x 8; binding 0 rgba8 writeonly image2D sky
    push_constant { uint seed; uint stars; float glow; } settings
    Hash(v): the README's PCG hash
    main: p = global id .xy; if p is outside 128 x 128: return
        h = Hash(p.x + 128 * p.y + 16384 * seed); colour = black
        if h % 1000 < stars: u = ((h >> 10) & 255) / 255
            colour = tint[(h >> 18) & 3] * (0.2 + 0.8 * u * u)
        if p is a fixed star: colour = its colour
        imageStore(sky, p, vec4(colour, 1))

@mine

@seen Still stopped at stage 3: `RunApps` checks `glow.comp` before it runs the app, and nothing dispatches `sky.comp`
until Step 13.

## Step 13 · The sky pass {think}

@job
`Starfield.hpp` and `Starfield.cpp` again: the struct `Settings`, the app's three options, two more steps of `Setup`,
and the first pass in the frame, which runs Step 12's `sky.comp`. `"sky"` makes the sky: 128 by 128,
`R8G8B8A8_UNORM`, usable as a storage image, as a sampled image (Step 15) and, until Step 16, as a blit's source.
`"sky pass"` makes the sky's set layout (one storage image), a pool for both passes' sets, the sky's set, and the
compute pipeline from `sky.comp` with a push-constant range the size of `Settings`. Each frame, in place of Step 11's
clear: the sky to `GENERAL`, the pass dispatched with the options pushed, and, until Step 16, the sky blitted onto the
whole target with `VK_FILTER_NEAREST`, four pixels to a texel. A failure to make anything comes back as it was.

@idea
1. **A sky of its own, and small.** 128 by 128 texels, a star in one texel. The glow pass (Step 14) samples it at every
   pixel of the picture, so the sky does not change with the target's size.
2. **The options as push constants.** Twelve bytes that both shaders read: `Settings`, the same three fields as the
   shaders' `push_constant` block. `AddPushConstantRange` puts the range into the pipeline's [[layout]] (Lesson 21,
   Step 20); `vkCmdPushConstants`, after the pipeline is bound, records the bytes into the command buffer, where the
   dispatch finds them.
3. **One pool for both passes.** The sky's set holds one storage image; Step 15's glow set a combined image sampler and
   a storage image. A pool of 2 sets with one of each kind a set has room for both (Lesson 30, Step 17).
4. **Something to see until the glow pass.** Blitted with nearest filtering at four times its size, each texel of the
   sky becomes a square of 4 by 4 pixels: what Lesson 28 calls nearest filtering, and what the glow pass's linear
   filtering will smooth.

@plan
1. `Starfield.hpp`: the public struct `Settings` of `seed` and `stars` (`uint32_t`) and `glow` (`float`); members
   `seed_` (57), `stars_` (12), `glow_` (4), `sky_` (an `std::optional` of `Resources::Image`), `sets_` (of
   `Descriptors::DescriptorAllocator`), `skyLayout_` (of `Descriptors::DescriptorSetLayout`), `skySet_` (a
   `VkDescriptorSet`), `skyPipeline_` (of `Pipelines::Pipeline`), `skyGroups_` (a `Pipelines::DispatchSize`); the
   functions `MakeSky` and `MakeSkyPass`.
2. The constructor: three `AddOption` calls, `"seed"`, `"stars"` and `"glow"`, each with a line of help and its member.
3. `Setup`: two more steps after `"device"`: `"sky"` and `"sky pass"`, calling `MakeSky()` and `MakeSkyPass()`.
4. `MakeSky`: `ImageBuilder`, extent 128 by 128, `VK_FORMAT_R8G8B8A8_UNORM`, usage `VK_IMAGE_USAGE_STORAGE_BIT`,
   `VK_IMAGE_USAGE_SAMPLED_BIT` and, until Step 16, `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`, the name `"sky"`, built into
   `sky_`.
5. `MakeSkyPass`: a set layout of binding 0, `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, compute stage, into `skyLayout_`; an
   allocator of 2 sets a pool, 1 storage image and 1 `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER` a set, into `sets_`;
   `Allocate` the set into `skySet_`; write binding 0 the sky's `View()`, no sampler, `VK_IMAGE_LAYOUT_GENERAL`, as a
   storage image. Each failure returned.
6. `skyGroups_` is `DispatchFor` of 128, 128, 1 for 8, 8, 1. Return `ComputePipelineBuilder` with `SetShader` of
   `ShaderPath()` of `"Shaders/sky.comp"`, the set layout, and `AddPushConstantRange` for the compute stage, offset 0,
   the size of `Settings`, built into `skyPipeline_`.
7. `ExecuteIteration`, in place of the clear: a `Settings` of the three options; the sky from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_GENERAL`; `Bind()` the pipeline; bind the set at
   `VK_PIPELINE_BIND_POINT_COMPUTE`; `vkCmdPushConstants` with the pipeline's `Layout()`, the compute stage, offset 0,
   the size of `Settings` and its address; `vkCmdDispatch` with `skyGroups_`.
8. Until Step 16: the sky to `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`; the target to
   `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; one `VkImageBlit` from 0, 0, 0 to 128, 128, 1 of the sky onto 0, 0, 0 to
   `TargetWidth()`, `TargetHeight()`, 1 of the target, `VK_FILTER_NEAREST`; the target to `FinalLayout()`.

@rules
the sky: 128 by 128, `VK_FORMAT_R8G8B8A8_UNORM`, storage and sampled | the checks place stars by texel, four pixels to a texel at 512 by 512; `rgba8` in the shader is this format, which may be a storage image and be filtered linearly here (Step 10).
transfer source only until Step 16 | the stand-in blit reads the sky: "srcImage must have been created with the VK_IMAGE_USAGE_TRANSFER_SRC_BIT usage flag set" (`VUID-vkCmdBlitImage-srcImage-00219`). Step 16 removes the blit, and the usage with it.
`Settings`: `uint32_t`, `uint32_t`, `float`, in that order, 12 bytes; a range of its size at offset 0, compute stage, in the pipeline | the shaders' block is `seed` at byte 0, `stars` at 4, `glow` at 8; and "For each byte in the range specified by offset and size and for each shader stage in stageFlags, there must be a push constant range in [[layout]] that includes that byte and that stage" (`VUID-vkCmdPushConstants-offset-01795`).
`vkCmdPushConstants` with the sky pipeline's `Layout()`, before the dispatch | that [[layout]] holds the range the rule above asks for, and the dispatch reads the bytes pushed before it. `sky.comp` reads `seed` and `stars`; `glow` is for `glow.comp` (Step 14).
the pool: 2 sets, a storage image and a combined image sampler a set | the sky's set now, the glow pass's at Step 15; a pool without room fails the allocation (Lesson 30, Step 5).

@checks Still stage 3: `glow.comp` is Step 14's.

@hint
`Pipelines::ComputePipelineBuilder` is in `Pipelines/GraphicsPipelineBuilder.hpp`, and `Pipelines::Pipeline`, the type of
the members that hold the pipelines, in `Pipelines/Pipeline.hpp`; the descriptor builders in
`Descriptors/DescriptorSetLayout.hpp`; `DispatchFor` in `Pipelines/Compute.hpp`. The blit is Lesson 56's, with a source
of 128 by 128 and a destination of the target's size.

@pseudo
Settings { uint32_t seed; uint32_t stars; float glow; }      (12 bytes)
Starfield(): AddOption("seed", ..., seed_), and stars, glow the same way
Setup: ... "device", then "sky": MakeSky(), "sky pass": MakeSkyPass()
MakeSky: ImageBuilder: 128 x 128, R8G8B8A8_UNORM,
         STORAGE | SAMPLED | TRANSFER_SRC (until Step 16), "sky"
MakeSkyPass:
    skyLayout_: binding 0 STORAGE_IMAGE, COMPUTE
    sets_: 2 sets a pool; 1 STORAGE_IMAGE, 1 COMBINED_IMAGE_SAMPLER a set
    skySet_ = Allocate; write 0: sky_.View(), GENERAL, STORAGE_IMAGE
    skyGroups_ = DispatchFor({128, 128, 1}, {8, 8, 1})
    return ComputePipelineBuilder:
        SetShader(ShaderPath("Shaders/sky.comp")), the layout,
        AddPushConstantRange(COMPUTE, 0, sizeof(Settings))
ExecuteIteration, in place of the clear:
    settings = {seed_, stars_, glow_}
    TransitionImage(cb, sky, colour, UNDEFINED -> GENERAL)
    bind skyPipeline_, skySet_; vkCmdPushConstants(cb, layout, COMPUTE,
        0, sizeof(Settings), &settings); vkCmdDispatch(skyGroups_)
    until Step 16: sky GENERAL -> TRANSFER_SRC; target -> TRANSFER_DST;
        blit (0,0)-(128,128) onto (0,0)-(width,height), NEAREST;
        target -> FinalLayout()

@mine

@seen Still stopped at stage 3: `RunApps` checks `glow.comp` before it runs the app, so the sky is first seen at Step 14.

## Step 14 · The shader: the tile, its halo, the barrier, the blur {think}

@job
`Source/Shaders/glow.comp`, new: one invocation a pixel of the picture, in groups of 16 by 16. The group fills its tile
of 28 by 28 entries in shared memory, each entry the sky sampled at one pixel's centre, from 6 pixels before the group's
first pixel to 6 after its last, across and down. It waits at a [[barrier]]. Then each invocation inside the picture
averages the 169 entries around its own, from 6 before to 6 after across and down, and stores the night plus its own
entry plus the glow times that average. Its inputs: the sky at set 0, binding 0, as a `sampler2D`; the picture at
binding 1; the push constants.

@idea
1. **Where the tile lies.** Group (gx, gy) covers the pixels from (16 gx, 16 gy) to 15 further on; its tile starts 6
   before, at 16 × the group's [[id]] less 6, and entry i is (i % 28, i / 28) from there, row after row (Step 7).
2. **Filling it together.** A loop from `gl_LocalInvocationIndex`, the invocation's place in the group counted row
   after row, 0 to 255 ([Lesson 56](lesson:56#step-1), Step 1), up to 784, stepping by 256: every entry once,
   corners and all.
3. **Each entry, one sample.** At the pixel's centre, (pixel + 0.5) over the picture's size (Lesson 28, Step 2;
   Step 7's figure), with `textureLod` at level 0. In a fragment shader, `texture()` chooses a mip level from how fast
   the coordinate changes from pixel to pixel (Lesson 28, Step 7); a compute shader has no such neighbours, so the level
   is named: 0, the sky's only one. (`texture()` in a compute shader compiles to the same, level 0:
   `renders/lod.out`.) The sampler's filter and address mode are the app's (Step 15).
4. **Wait.** `barrier()` after the loop and before the first read of the tile, where all 256 reach it (Steps 3 and 4).
5. **Then return.** An invocation whose pixel is past the picture's edge returns after the [[barrier]], never before it
   (Step 3).
6. **The blur, from the tile.** The invocation's own entry is (lx + 6, ly + 6); its 169 are 6 either side of it across
   and down; their sum over 169 is the average. No sampling after the [[barrier]]: shared memory only.
7. **The picture.** The night at the pixel's row, plus the own entry, the sharp sky, plus the glow times the average.
   The picture is `UNORM`: a channel above 1 is stored as 1, which is how a bright star's middle is white.

@figure tile2d

@plan
1. GLSL version 450; local size 16 by 16; at set 0, binding 0, `sky`, a `sampler2D`; at binding 1, `picture`, `rgba8`,
   `writeonly`, an `image2D`; the `push_constant` block of `sky.comp`.
2. Three constant `int`s: the group, 16; the radius, 6; the tile's side, the group plus twice the radius. The tile:
   a `shared` array of `vec4`, the side times the side.
3. A function `Night` of a row and the height: `mix()` of (4, 6, 20) and (24, 12, 44), over 255, by the row over the
   height less one.
4. `main`: the size is `imageSize()` of the picture; the tile's corner is the work group [[id]]'s x and y times 16, less
   6.
5. For i from `gl_LocalInvocationIndex` while below 784, adding 256: the pixel is the corner plus (i % 28, i / 28);
   entry i is `textureLod()` of the sky at (that pixel + 0.5) over the size, level 0.
6. `barrier()`.
7. The pixel is the global invocation [[id]]'s x and y; outside the size, return. Its place in the tile is its local
   invocation [[id]] plus 6.
8. Sum the `.rgb` of the entries from 6 before to 6 after its place, across and down; divide by 169.
9. `imageStore()` at the pixel: `Night` of its row, plus its own entry's `.rgb`, plus the glow times the average,
   alpha 1.

@rules
the file `Source/Shaders/glow.comp`, local size 16 by 16 | the spec's `shader` line names it for stage 3; the app counts its groups for 16 by 16 (Step 15).
binding 0: a `sampler2D`; binding 1: `rgba8`, `writeonly`, `image2D`; the `push_constant` block of `sky.comp` | Step 15's set has a combined image sampler at 0 and a storage image at 1; the pipeline's push range is `Settings`.
the tile: `shared`, 784 `vec4`s, 12544 bytes | 28 × 28 entries of the four channels a sample returns; the app checks the 12544 bytes against the device's limit (Step 15), and so must the shader's declaration match it.
the tile's first entry: the pixel 6 up and 6 left of the group's first | the blur reads entry (lx + 6, ly + 6) as its own pixel. Measured: the tile from the group's first pixel instead, every pixel shows the sky 6 pixels right of and below its own, and four of the five checks fail (run a04).
every entry filled, the loop stepping by the group's 256 | 784 entries, 256 invocations (Step 7). Measured: stepping by 784, each invocation fills one entry and entries 256 to 783 are never written; three checks fail, (55, 201) showing the night alone, and the corner's check passed on whatever its unwritten entries held (Step 5) (run a05).
the corners filled with the rest | a pixel near a group's corner averages the 6 by 6 entries diagonally beyond it (Step 7). Measured: the halo as four strips with no corners, only "The glow reaches round a group's corner" fails, (82, 338) 29, 26, 56 for 62, 69, 110 (run a03); with no halo at all, "The glow crosses into the next group" fails too (run a02).
each entry: `textureLod` of the sky at (pixel + 0.5) / size, level 0 | Lesson 28, Step 6's half texel, here on the picture's side: a pixel's colour belongs to its centre. Measured: at the pixel's corner, (55, 201) is 157 for 192, and four checks fail (run a08). `texture()` with no level compiles to the same instruction in a compute shader (`renders/lod.out`) and passes every check (run a10); `texelFetch()` reads one texel by number and filters nothing, `OpImageFetch`, and stage 3's "The tile is filled by sampling the sky" fails (run a17).
`barrier()` after the loop and before the first read, outside any `if` | Steps 3 and 4. Stage 3's "The tile is whole before anyone reads it" looks for `OpControlBarrier`. Measured: without it, `RunApps` stops there (run a01): the picture cannot be trusted to show it (Step 4).
the return past the picture's edge after the [[barrier]] | Step 3: every invocation of the group must reach it. Checked only by reading it: at 512 no invocation returns, and at 500 the return before it changed no pixel here (Step 3).
the blur: the 169 entries from 6 before to 6 after, across and down, divided by 169 | the average of 169 values is their sum over 169. Measured: over 13, every pixel near a star is white, and the four checks near the stars fail (run a06).
the picture: the night, plus the own entry, plus the glow times the blur | the README's rule; every check of the picture reads it.

@checks The shader passes stage 3 and the app runs, but nothing dispatches `glow.comp` until Step 16: the picture is still Step 13's, and no check of it passes.

@hint
`gl_WorkGroupID.xy` and `gl_LocalInvocationID.xy` are `uvec2`s: `ivec2(...)` them. `i % kTile` and `i / kTile` give
an entry's column and row when i is an `int`. The tile is one array, row after row: entry (x, y) is
`tile[y * kTile + x]`. The trap is the [[barrier]]'s place: after the whole loop, and before the `if` that returns.

@pseudo
#version 450
local size 16 x 16
binding 0: sampler2D sky; binding 1: rgba8 writeonly image2D picture
push_constant { uint seed; uint stars; float glow; } settings
kGroup = 16, kRadius = 6, kTile = kGroup + 2 * kRadius     (28)
shared vec4 tile[kTile * kTile]

Night(y, height): mix((4, 6, 20), (24, 12, 44), y / (height - 1)) / 255

main:
    size = imageSize(picture)
    corner = ivec2(work group id .xy) * kGroup - kRadius
    for i = local invocation index; i < 784; i += 256:
        q = corner + (i % kTile, i / kTile)
        tile[i] = textureLod(sky, (vec2(q) + 0.5) / vec2(size), 0.0)
    barrier()
    p = ivec2(global id .xy); if p is outside size: return
    here = ivec2(local id .xy) + kRadius
    sum = the .rgb of tile[(here.y + dy) * kTile + here.x + dx],
          dy and dx from -kRadius to kRadius
    imageStore(picture, p, vec4(Night(p.y, size.y)
        + tile[here.y * kTile + here.x].rgb + glow * sum / 169, 1))

@mine

@seen Four stages pass. The picture is Step 13's stand-in: the sky blitted at four times its size, each texel a square of
4 by 4 pixels on black, with no night and no glow; every check of the picture fails.

## Step 15 · The sampler, the picture, and the second pipeline {quick}

@job
Two more steps of `Setup`. `"picture"` makes the sampler, linear filtering and clamp to edge, and the picture, the
target's size, `R8G8B8A8_UNORM`, usable as a storage image and as a blit's source. `"glow pass"` makes the glow pass's
set layout (a combined image sampler at binding 0, a storage image at 1), allocates its set from Step 13's pool and
writes the sky with the sampler in `SHADER_READ_ONLY_OPTIMAL` and the picture in `GENERAL`; checks the tile's 12544
bytes against the device's limit and the groups against its limits, logs them, and builds the pipeline from
`glow.comp` with the push range. Past either limit: `NotSupported`, with a sentence.

@idea
1. **The sampler.** `SamplerBuilder` (Lesson 26, Step 24): linear filtering (Lesson 28), and the address mode clamp to
   edge, so that a [[halo]] past the picture's edge samples the sky's edge, not its far side (Step 7). The builder's
   default address mode is repeat.
2. **Image and sampler, one descriptor.** A `COMBINED_IMAGE_SAMPLER` holds the sky's view and the sampler together. Its
   layout is the one the sky will be in when the glow pass samples it: `SHADER_READ_ONLY_OPTIMAL`, where Step 16 [[moves]]
   it.
3. **The picture, an image of its own.** The target, with `--window`, is a swapchain image without storage usage
   ([Lesson 56](lesson:56#step-3), Step 3): the glow pass writes the picture, and Step 16 blits it.
4. **Two limits, asked first.** `SharedMemoryFits` (Lesson 55, Step 11) for the tile's bytes: the driver need not
   refuse a pipeline over the limit, and the validation layer says so only when it is on. `ValidateDispatch` for 32
   by 32 groups of 16 by 16: 256 invocations a group, more than Vulkan 1.3's least (Lesson 55, Step 5).

@plan
1. `Starfield.hpp`: members `picture_` (an `std::optional` of `Resources::Image`), `sampler_` (of
   `Resources::Sampler`), `glowLayout_`, `glowSet_`, `glowPipeline_`, `glowGroups_`, as Step 13's four for the sky; the
   functions `MakePicture` and `MakeGlowPass`.
2. `Setup`: two more steps, `"picture"` and `"glow pass"`.
3. `MakePicture`: `SamplerBuilder` with `SetFilter` of `Filter::Linear`, `SetAddressMode` of `AddressMode::ClampToEdge`,
   the name `"sky"`, built into `sampler_`, a failure returned; then `ImageBuilder`, extent `TargetWidth()` by
   `TargetHeight()`, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer source, `"picture"`, into `picture_`.
4. `MakeGlowPass`: a set layout of binding 0 `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER` and binding 1
   `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, both compute; `Allocate` its set from `sets_`; write binding 0 the sky's
   `View()` with the sampler's `Handle()`, `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`, and binding 1 the picture's
   `View()`, `VK_IMAGE_LAYOUT_GENERAL`, storage image.
5. The device's `QueryComputeLimits()`; if `SharedMemoryFits` of 28 × 28 × 16 bytes is false, return `Failed` with
   `ErrorCode::NotSupported` and a sentence with both numbers.
6. `glowGroups_` is `DispatchFor` of the target's width and height for 16 by 16; any sentence of `ValidateDispatch` is a
   `NotSupported` failure; log the groups and the tile at Info.
7. Return `ComputePipelineBuilder` with `"Shaders/glow.comp"`, the set layout and the push range, into
   `glowPipeline_`.

@rules
the sampler: `Filter::Linear` | Lesson 28: a pixel between two texel centres mixes them. Measured: `Filter::Nearest`, each texel is a square of 4 by 4 pixels, and three checks fail, (55, 201) 108 for 192 (run a07).
the address mode: `AddressMode::ClampToEdge`, set | a [[halo]] past the picture's edge samples past the sky's (Step 7), and the builder's default is repeat. Measured: left at the default, the star on the sky's right edge shines at its left edge too, (0, 305) 197 for 16, and "Past the sky's edge is its edge, not the far side" fails (run a09).
the picture: the target's size, `R8G8B8A8_UNORM`, storage and transfer source | one invocation a pixel; `rgba8` in the shader; the blit reads it (`VUID-vkCmdBlitImage-srcImage-00219`).
binding 0: the sky's view and the sampler, `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`, a combined image sampler | the layout the sky is in when the glow pass samples it (Step 16); "the imageView member of each element of pImageInfo must have been created with the VK_IMAGE_USAGE_SAMPLED_BIT usage flag set" (`VUID-VkWriteDescriptorSet-descriptorType-00337`): the sky has it since Step 13.
binding 1: the picture, `VK_IMAGE_LAYOUT_GENERAL`, a storage image | a storage image is written in `GENERAL` (Lesson 56, Step 3).
`SharedMemoryFits` of 12544 before the pipeline | over the limit is undefined, and "The sum of size in bytes for variables and padding in the Workgroup Storage Class in the GLCompute Execution Model must be less than or equal to" the limit (`VUID-RuntimeSpirv-Workgroup-06530`). 12544 is inside every device's 16384.
the groups: `DispatchFor` of the target's size for 16 by 16, 32 by 32 at 512, checked by `ValidateDispatch` | Lesson 55, Step 11; 256 invocations a group is more than Vulkan 1.3 promises.
the pipeline with the set layout and the range of `Settings` | as Step 13's, for the same push block.

@checks Nothing new: Step 16 records the pass that uses all this.

@hint
`SamplerBuilder` and its enums are in `Resources/Sampler.hpp`; `SharedMemoryFits`, `QueryComputeLimits`,
`ValidateDispatch` in `Pipelines/Compute.hpp`. `Core/Log.hpp` for `LogInfo`; `LogCategory()`, the app's name, comes
with `App`.

@pseudo
MakePicture:
    sampler_ = SamplerBuilder: SetFilter(Linear),
               SetAddressMode(ClampToEdge), "sky"; Build(Device())
    picture_ = ImageBuilder: TargetWidth() x TargetHeight(),
               R8G8B8A8_UNORM, STORAGE | TRANSFER_SRC, "picture"
MakeGlowPass:
    glowLayout_: 0 COMBINED_IMAGE_SAMPLER, 1 STORAGE_IMAGE, both COMPUTE
    glowSet_ = sets_.Allocate(glowLayout_)
    write 0: sky_.View(), sampler_.Handle(), SHADER_READ_ONLY_OPTIMAL
    write 1: picture_.View(), GENERAL, STORAGE_IMAGE
    limits = QueryComputeLimits(Device().PhysicalHandle())
    if not SharedMemoryFits(28 * 28 * 16, limits): Failed(NotSupported)
    glowGroups_ = DispatchFor({width, height, 1}, {16, 16, 1})
    ValidateDispatch(...): the first sentence, Failed(NotSupported)
    log "the glow: <x> x <y> groups of 16 x 16, a tile of 28 x 28, ..."
    return ComputePipelineBuilder: "Shaders/glow.comp", glowLayout_,
           AddPushConstantRange(COMPUTE, 0, sizeof(Settings))

@mine

@seen The same picture as Step 14. The app's log, `Output/RunApps/Starfield.log`, now has the line `the glow: 32 x 32
groups of 16 x 16, a tile of 28 x 28, 12544 bytes of shared memory a group` (`renders/window.out` shows it from a real
run).

## Step 16 · The frame: two passes, and the barrier between them {think}

@job
`ExecuteIteration`, all of it, and `MakeSky` once more. After the sky pass, the sky [[moves]] from `GENERAL` to
`SHADER_READ_ONLY_OPTIMAL`; the picture from `UNDEFINED` to `GENERAL`; the glow pipeline, its set and the settings are
bound and pushed, and the glow pass dispatched; the picture [[moves]] to `TRANSFER_SRC_OPTIMAL`, the target to
`TRANSFER_DST_OPTIMAL`, and the picture is blitted onto the target pixel for pixel; then the target to `FinalLayout()`.
Step 13's blit of the sky goes, and the sky's transfer source usage with it.

@idea
1. **Two passes are not ordered by being one after the other.** Two dispatches in one command buffer may run at the
   same time unless something says otherwise. The glow pass samples what the sky pass wrote, so a [[barrier]] between
   them must make the glow pass wait for the sky pass's writes, and make those writes visible to its reads.
2. **The layout change is that barrier.** `TransitionImage` from `GENERAL` to `SHADER_READ_ONLY_OPTIMAL` (Lesson 26,
   Step 14) records one barrier: its first half, by the old layout, waits for every earlier write (`GENERAL`: all
   commands, any memory write, Lesson 26, Step 13's table); its second half holds the shader stages' reads; and it
   [[moves]] the sky into the layout the glow set names (Step 15).
3. **The same for the picture, and for the target.** Each image in the layout its next user expects, each move a
   [[barrier]] after the last use: the picture written in `GENERAL`, read by the blit in `TRANSFER_SRC_OPTIMAL`; the
   target written by the blit in `TRANSFER_DST_OPTIMAL`, read by the framework from `FinalLayout()`.
4. **Push again after binding.** The glow pipeline has a [[layout]] of its own; its push constants are pushed for it.

@figure frame_a

@plan
1. `MakeSky`: the usage storage and sampled only.
2. `ExecuteIteration`: in place of Step 13's blit of the sky, after the sky pass: the sky from `VK_IMAGE_LAYOUT_GENERAL`
   to `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`.
3. The picture from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_GENERAL`; `Bind()` the glow pipeline; bind its set
   at the compute bind point; `vkCmdPushConstants` with the glow pipeline's `Layout()`; `vkCmdDispatch` with
   `glowGroups_`.
4. The picture to `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`; the target from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`.
5. One `VkImageBlit` of the whole picture onto the whole target, the same size; `vkCmdBlitImage`,
   `VK_FILTER_NEAREST`; the target to `FinalLayout()`; end; `Submit`.

@rules
the sky from `GENERAL` to `SHADER_READ_ONLY_OPTIMAL` after the sky pass, before the glow pass | it is the [[barrier]] between the passes, and the layout the glow set names (Step 15). Measured: without it, stage 4 stops on two errors at the glow pass's `vkCmdDispatch`: the sky "with specific layout VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL ... doesn't match the previous known layout VK_IMAGE_LAYOUT_GENERAL", and "READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkImageView ..., which was previously written by another vkCmdDispatch command" (run a11). With the set naming `GENERAL` as well, so that no layout is wrong, the hazard alone is left: the missing [[barrier]] (run a12).
that move after the sky pass, not before it | measured: recorded before the sky pass, the sky is in `SHADER_READ_ONLY_OPTIMAL` while the sky pass writes it, and stage 4 stops on its layout and on two hazards (run a13).
the sky from `UNDEFINED` to `GENERAL` at the start of every frame | the sky pass writes every texel, so what the sky held is not needed. Measured: without it, the submission "expects VkImage ... [sky] ... to be in layout VK_IMAGE_LAYOUT_GENERAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED" (run a15).
the picture to `TRANSFER_SRC_OPTIMAL` after the glow pass | the blit names that layout for its source, and the move waits for the glow pass's writes. Measured: with the picture never [[moved]] to `TRANSFER_SRC_OPTIMAL`, the blit still naming it, stage 4 stops on the blit's layout and on a `READ_AFTER_WRITE` hazard: nothing made the blit wait for the glow pass (run a14).
the picture from `UNDEFINED` to `GENERAL` before the glow pass | the glow pass writes every pixel each frame; a storage image is written in `GENERAL` (Lesson 56, Step 3).
the glow pass's constants pushed with the glow pipeline's `Layout()` | Step 13's rule, for this pipeline's [[layout]].
the blit: the whole picture onto the whole target, the same size, `VK_FILTER_NEAREST` | each pixel copied once; the checks read the target where the glow pass wrote.

@checks

@hint
The order is the figure's, top to bottom. App A writes no [[barrier]] by hand: each of its barriers is a layout change,
and `TransitionImage` works out its stages and accesses from the two layouts.

@pseudo
after the sky pass:
    TransitionImage(cb, sky, colour, GENERAL -> SHADER_READ_ONLY_OPTIMAL)
    TransitionImage(cb, picture, colour, UNDEFINED -> GENERAL)
    bind glowPipeline_, glowSet_ (COMPUTE)
    vkCmdPushConstants(cb, glowPipeline_.Layout(), COMPUTE, 0,
                       sizeof(Settings), &settings)
    vkCmdDispatch(cb, glowGroups_.x, glowGroups_.y, glowGroups_.z)
    TransitionImage(cb, picture, colour, GENERAL -> TRANSFER_SRC)
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    blit (0, 0, 0)-(w, h, 1) onto (0, 0, 0)-(w, h, 1), NEAREST
    TransitionImage(cb, target, colour, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen

## Step 17 · App B: the app, and the paper {quick}

@job
App B's three C++ files, in a first form that runs, as App A's did at Step 11: `main.cpp`, `Poster.hpp`, `Poster.cpp`,
the class `Apps::Poster`. `Setup` makes the device; each frame clears the whole target to the paper's colour,
`EDE3D0`, and leaves it in its final layout.

@idea
1. **The same shape as App A.** One line of `main`, a class derived from `App`, `Setup` as `RunSteps` with the device
   first, a frame that is one command buffer and one `Submit` (Step 11).
2. **The paper stays.** Unlike App A's night, this clear is the poster's background in the finished app: the picture,
   the panel and the tiles are put on it, and it shows between them.

@plan
1. `main.cpp` runs `Apps::Poster`, as App A's runs `Apps::Starfield`.
2. `Poster.hpp`: the class `Poster`, final, in the namespace `Apps`, derived from `FRG::Framework::App`: a constructor,
   `Setup`, `ExecuteIteration`.
3. `Poster.cpp`: the constructor passes `"Poster"` and a brief; `Setup` is `RunSteps` with the one step `"device"`, as
   App A's.
4. `ExecuteIteration`: begin; the target to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage` to
   `Colour::FromHex()` of `0xEDE3D0`; the target to `FinalLayout()`; end; `Submit`.

@rules
the class `Apps::Poster` in `Poster.hpp` and `Poster.cpp` | the names the README's "Files" gives; `RunApps` builds every `.cpp` of `Source/`.
the paper, `EDE3D0`, over the whole target | the README's poster; every check of the poster reads somewhere on it.
the target's layouts as App A's | Step 11's rules, for the same reasons.

@checks Stage 3 waits for `Source/Shaders/histogram.comp`, which Step 20 writes.

@hint
Step 11's files, with the names changed and the paper's colour.

@pseudo
main: return Run<Apps::Poster>(argc, argv)
Poster(): App("Poster", "A painted picture, its histogram counted ...")
Setup: RunSteps("Setup", { "device": as App A's })
ExecuteIteration(frame): begin; target UNDEFINED -> TRANSFER_DST
    clear it to FromHex(0xEDE3D0); target -> FinalLayout(); end; Submit

@mine

@seen Stopped at stage 3: the spec names `Shaders/histogram.comp`, which Step 20 writes.

## Step 18 · The painting's shader {think}

@job
`Source/Shaders/paint.comp`, new: the picture the poster is about, one invocation a pixel of 470 by 250. It paints the
README's sunset: the sky's gradient, the sun and its glow, three ranges of hills, and a grain from the hash, and stores
each colour, alpha 1, into the picture at set 0, binding 0. An invocation past the picture's edge returns. Nothing runs
it until Step 19.

@idea
1. **Neither side a multiple of the group.** 470 is 29 groups of 16 and 6 columns; 250 is 15 groups and 10 rows. Step 19
   covers it with 30 by 16 groups, rounded up, so 10 columns and 6 rows of invocations fall past the edge, and they
   return (Lesson 56, Step 4): `paint.comp` has no [[barrier]], so returning at once is right here.
2. **The sunset.** The sky's gradient, the sun and its glow, three ranges of hills from sines, and a grain of up to 3
   levels from the hash, so that no part is one flat colour (the README's numbers).
3. **The size from the image.** `imageSize()` gives the picture's size, so the shader holds no 470 or 250 of its own:
   the C++ makes the picture, and the shader paints whatever it was given.

@plan
1. `paint.comp`, new: GLSL version 450; local size 16 by 16; at set 0, binding 0, the picture, `rgba8`, `writeonly`, an
   `image2D`.
2. Two functions: `Hash`, the README's PCG hash, and `Ridge`, of k and x, the top of hill range k by the README's
   ridge formula, with its bases, heights and waves.
3. `main`: the pixel is the global invocation [[id]]'s x and y; past `imageSize()` on either, return. x and y as
   fractions of the size, at the pixel's centre; the sky, the sun's glow and the sun; the three hills, far to near, in
   the README's colours; the grain. `imageStore()` the colour, alpha 1.

@rules
the sunset as the README gives it | "The picture is painted and on the poster" reads the sun; the bars of Step 23 read the picture's histogram, which every colour of it changes.
local size 16 by 16, and a pixel past the picture returns | Step 19 dispatches 30 by 16 groups of 16 by 16, 480 by 256 invocations for 470 by 250 pixels: the 10 columns and 6 rows past the edge have no pixel to paint, and return, as every shader of Lesson 56 does.
binding 0: `rgba8`, `writeonly`, `image2D` | the picture is `R8G8B8A8_UNORM` (Step 19), which `rgba8` names; the shader only writes it.

@checks Still stage 3: `histogram.comp` is Step 20's.

@hint
In GLSL, `pow`, `exp`, `sin`, `length`, `clamp` and `mix` are built in; a ridge is a function of its range k and of x.
`uint` arithmetic wraps at 2^32 by itself, as the hash needs.

@pseudo
paint.comp: local size 16 x 16; binding 0 rgba8 writeonly image2D picture
    p = global id; size = imageSize(picture); outside size: return
    x = (p.x + 0.5) / size.x; y = (p.y + 0.5) / size.y
    colour = the sky at y, plus the sun's glow; the sun where d < 0.085
    for k in 0, 1, 2: below Ridge(k, x): colour = hill[k]
    colour += ((Hash(p.x + 4096 * p.y) & 255) / 255 - 0.5) * 6 / 255
    imageStore(picture, p, vec4(colour, 1))

@mine

@seen Still stopped at stage 3: `RunApps` checks `histogram.comp` before it runs the app, and nothing dispatches
`paint.comp` until Step 19.

## Step 19 · The painting {think}

@job
Two steps of `Setup`, and the picture on the paper. `"picture"` refuses a target smaller than 512 by 512,
`InvalidArgument`; checks the picture's groups with `ValidateDispatch`, before any pipeline is made or anything
recorded, and logs them; and makes the picture: 470 by 250, `R8G8B8A8_UNORM`, storage and transfer source. `"paint"`
makes a set layout of one storage image, a pool for two sets, the picture's set and the pipeline from Step 18's
`paint.comp`, and paints the picture once, in one `ImmediateSubmit`: the picture to `GENERAL`, the dispatch, and a
[[barrier]] that makes what it wrote visible to every later reader. Each frame: after the paper's clear, a [[barrier]],
and the picture blitted onto the paper at (21, 16), at its own size, from `GENERAL`. A failure to make or paint anything
comes back as it was.

@idea
1. **The groups, checked first.** The paint and the count both cover the picture with `DispatchFor` of 470 by 250 for
   16 by 16: 30 by 16 groups, rounded up (Step 18). `ValidateDispatch` (Lesson 55, Step 11) checks them against this
   GPU's limits in `"picture"`, the first step that needs them, so a GPU that could not run them stops the app before
   anything is recorded.
2. **Painted once.** The picture never changes, so it is painted in `Setup`, through `ImmediateSubmit` (Lesson 15,
   Step 16), which waits for the GPU. It then stays in `GENERAL`, the layout every later user of it accepts: the count's
   loads, the read-back (Step 24) and the blit.
3. **A barrier for readers that come later.** Waiting for a fence orders the CPU after the GPU; for the paint's writes to
   be visible to commands in later submissions, Vulkan asks for a dependency on the GPU. A memory [[barrier]] after the
   dispatch, from the compute shader's storage writes to every stage's memory reads, covers every command after it in
   submission order, the later submissions' among them (`Sync::RecordMemoryBarrier`, Lesson 26, Step 25).

@plan
1. `Poster.hpp`: members `picture_` (an `std::optional` of `Resources::Image`), `sets_`, `paintLayout_`, `paintSet_`,
   `paintPipeline_`, as App A's for its sky; the functions `MakePicture` and `Paint`.
2. `Setup`: steps `"picture"` and `"paint"`.
3. `MakePicture`: if `TargetWidth()` or `TargetHeight()` is below 512, return `Failed` with
   `ErrorCode::InvalidArgument` and a sentence. `ValidateDispatch` of `DispatchFor` of 470, 250 for 16, 16 against
   `QueryComputeLimits`; a sentence is a `NotSupported` failure; log the groups. Then `ImageBuilder`: 470 by 250, `VK_FORMAT_R8G8B8A8_UNORM`, storage
   and transfer source, `"picture"`, into `picture_`.
4. `Paint`: a set layout of binding 0, storage image, compute; an allocator of 2 sets a pool, 1 storage image and 1
   `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER` a set; the set, written with the picture's `View()` in `GENERAL`; the pipeline
   from `"Shaders/paint.comp"`. Each failure returned.
5. Return `ImmediateSubmit` recording: the picture from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_GENERAL`; bind,
   bind the set, `vkCmdDispatch` of `DispatchFor` of 470, 250 for 16, 16; then `RecordMemoryBarrier` from
   `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to
   `VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT` and `VK_ACCESS_2_MEMORY_READ_BIT`.
6. `ExecuteIteration`, after the clear: `RecordMemoryBarrier` from the clear's write to the blit's write (App A has none;
   Lesson 56, Step 12 has it); one `VkImageBlit` of 470 by 250 onto (21, 16) to (491, 266); `vkCmdBlitImage` from the
   picture in `VK_IMAGE_LAYOUT_GENERAL`, `VK_FILTER_NEAREST`.

@rules
the picture: 470 by 250, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer source | the README's sizes, not multiples of 16, on purpose; the shader writes it, the blit reads it.
a target below 512 by 512 refused, `InvalidArgument` | the poster's places are fixed pixels of a 512 by 512 target: the tiles would fall off a smaller one.
the groups checked in `"picture"`, a problem a `NotSupported` failure | Lesson 55's rule: a dispatch the GPU cannot run is refused before it is recorded; here before the paint, the first dispatch.
the log line `the picture: 30 x 16 groups of 16 x 16` | the run's record of the groups, in the log from Step 20 on, when the app first runs; `renders/window.out` shows it from a real run. No check reads it: checked only by reading it.
the pool: 2 sets, a storage image and a storage buffer a set | the paint's set now, the count's at Step 21.
the picture in `GENERAL` from the paint on | every later user accepts it: the count's `imageLoad`, `ReadBack` (given the layout), and `vkCmdBlitImage`, whose source may be `GENERAL`.
the barrier after the paint: compute storage writes to all commands' memory reads | the frames, and Step 24's read-back, are later submissions, and a fence orders the CPU after the GPU, not one submission's writes before another's reads. Measured: without it, every stage passes (run b20): the synchronisation checks reported nothing, and on this GPU the writes were there. Checked only by reading it.
the blit from (0, 0) to (470, 250) onto (21, 16) to (491, 266), after a barrier from the clear | the checks read the sun at (340, 141) of the poster; the clear and the blit both write the target (Lesson 56, Step 12).

@checks Still stage 3: `histogram.comp` is Step 20's.

@hint
`Commands::ImmediateSubmit` is in `Commands/Command.hpp` and takes a function of the command buffer: a lambda that
captures by reference. `Sync::RecordMemoryBarrier` is in `Sync/Sync.hpp`. `ValidateDispatch` returns a list of
sentences, empty when the dispatch is fine.

@pseudo
MakePicture: if TargetWidth() < 512 or TargetHeight() < 512:
                 return Failed(InvalidArgument, "the poster is ...")
             groups = DispatchFor({470, 250, 1}, {16, 16, 1})
             problems = ValidateDispatch(groups, {16, 16, 1}, limits)
             if problems: return Failed(NotSupported, problems[0])
             log "the picture: <x> x <y> groups of 16 x 16"
             picture_ = ImageBuilder: 470 x 250, R8G8B8A8_UNORM,
                        STORAGE | TRANSFER_SRC, "picture"
Paint: paintLayout_: binding 0 STORAGE_IMAGE, COMPUTE
       sets_: 2 sets a pool; 1 STORAGE_IMAGE, 1 STORAGE_BUFFER a set
       paintSet_ = Allocate; write 0: picture_.View(), GENERAL
       paintPipeline_ = ComputePipelineBuilder: "Shaders/paint.comp"
       return ImmediateSubmit(Device(), SetupPool(), record:
           picture UNDEFINED -> GENERAL; bind; dispatch
               DispatchFor({470, 250, 1}, {16, 16, 1})
           RecordMemoryBarrier(cb, COMPUTE_SHADER, SHADER_STORAGE_WRITE,
                               ALL_COMMANDS, MEMORY_READ))
ExecuteIteration, after the clear:
    RecordMemoryBarrier(cb, CLEAR, TRANSFER_WRITE, BLIT, TRANSFER_WRITE)
    blit (0, 0, 0)-(470, 250, 1) onto (21, 16, 0)-(491, 266, 1)
    vkCmdBlitImage(cb, picture, GENERAL, target, TRANSFER_DST, ..., NEAREST)

@mine

@seen Still stage 3, as at Step 18: `RunApps` runs the app only once stage 3 passes, at Step 20, so the painting is
first seen there.

## Step 20 · The shader: counting in shared memory {think}

@job
`Source/Shaders/histogram.comp`, new: the histogram of the picture's top-left `size.x` by `size.y` pixels, the area the
push constants give. Each group of 16 by 16 sets its 64 shared bins to 0, waits, counts its pixels inside the area into
them with `atomicAdd`, waits, and adds each bin that is not 0 into the buffer's 64 counts with `atomicAdd`. A pixel's
bin is the sum of its three stored bytes over 12. Inputs: the picture at set 0, binding 0; the counts buffer at
binding 1; the area, as push constants.

@idea
1. **Three parts, two hand-overs.** Zero, count, add: Step 8's figure. Each part uses what other invocations did in the
   one before, so a `barrier()` between each two.
2. **Every invocation reaches both [[barriers]].** One past the area's edge has no pixel: it skips the count, and nothing
   else. Invocations 0 to 63 zero and add bins whatever their pixel (Step 8).
3. **The bin from the bytes.** `imageLoad` of an `rgba8` image gives each byte over 255; times 255, rounded, is the byte
   again, exactly. Their sum, 0 to 765, over 12 in whole numbers, is 0 to 63: the same arithmetic the CPU does on the
   read-back bytes (Step 24), so the two counts can be compared exactly.
4. **Atomic in both places.** The 256 invocations add to 64 shared bins; the groups add to 64 counts in one buffer, at
   the same time. Both adds are `atomicAdd` (Step 8).

@figure histogram

@plan
1. GLSL version 450; local size 16 by 16; at set 0, binding 0, `picture`, `rgba8`, `readonly`, `image2D`; at binding 1,
   a std430 `buffer` holding `counts`, 64 of `uint`; a `push_constant` block holding `size`, a `uvec2`.
2. `bins`, a `shared` array of 64 `uint`.
3. `main`: i is `gl_LocalInvocationIndex`; if i is below 64, set bin i to 0. `barrier()`.
4. The pixel is the global invocation [[id]]'s x and y. If it is inside the area (x below `size.x` and y below
   `size.y`): `imageLoad()` it, its `.rgb` times 255, `round()`ed, as a `uvec3`; `atomicAdd()` 1 to the bin of their
   sum over 12. No `else`, no return.
5. `barrier()`.
6. If i is below 64 and bin i is not 0: `atomicAdd()` bin i into count i of `counts`.

@rules
the file `Source/Shaders/histogram.comp`, local size 16 by 16 | the spec's `shader` line; the app counts its groups for 16 by 16 (Step 21).
binding 0: `rgba8`, `readonly`, `image2D`; binding 1: std430, `uint counts[64]`; push constants: `uvec2 size` | Step 21's set has a storage image at 0 and a storage buffer at 1, and pushes the area's two `uint32_t`, 8 bytes.
the bins zeroed by invocations 0 to 63, then `barrier()` | Step 5: shared memory starts with whatever it held. Measured: never zeroed, each group adds to what earlier groups left here: case 470 by 250 counted 29278460, 29401820 and 29401820 of 117500 in three runs, and six of the eight cases fail, the same six each time (run b01). Zeroed, with no [[barrier]] after it, the zeroing came after some of the counting on this GPU, the same in all three runs: case 1 by 1 counts 0 of 1, and all eight cases fail (run b02). Stage 3 cannot see a missing [[barrier]] while the other is there; the sweep did.
the bin: (r + g + b) / 12 of the stored bytes, each `round(channel × 255)` | the CPU's reference counts the same bytes the same way (Step 24); 765 / 12 is 63, the last bin.
`atomicAdd` into the shared bin; `barrier()`; `atomicAdd` of each bin that is not 0 into `counts` | Step 8. Stage 3's "Each pixel is counted with an atomic add" looks for `OpAtomicIAdd`, and "The bins are zeroed before anyone counts, and counted before anyone reads them" for `OpControlBarrier`: with no [[atomic]] add, or neither [[barrier]], `RunApps` stops there (runs b07, b04). Measured: with `+=` into the shared bin, adds are lost, case 16 by 16 counts 74 of 256 in all three runs, and six cases and two bars fail (run b05); with no second [[barrier]], invocations 0 to 63 add their bins before the rest have counted, 16 of 256, and six cases and two bars fail (run b03). With `+=` into the buffer, every check passed in all three runs (run b06): the groups' adds never met here, and stage 3 sees the [[atomic]] add in shared memory. Checked only by reading it.
a pixel counted only inside the area, and every invocation through both [[barriers]] | Steps 3 and 8. Measured: returning past the area's edge, after the first [[barrier]], invocations 0 to 63 that return take their bins' counts with them: case 1 by 1 counts 0 of 1, and six cases fail (run b08). With no bounds check, every invocation counts: 1 by 1 counts 256 of 1, and seven cases fail (run b15); checked against the picture's size, not the area's, every case but 16 by 16 and the whole picture fails (run b16).

@checks The shader passes stage 3 and the app runs: the picture is on the paper, and its check passes. Nothing counts yet,
and nothing draws.

@hint
`gl_LocalInvocationIndex` is a `uint`, 0 to 255 in a group of 16 by 16. `uvec3(round(imageLoad(picture,
ivec2(p)).rgb * 255.0))` gives the three bytes. `atomicAdd(bins[b], 1u)` and `atomicAdd(counts[i], bins[i])`. The trap
is the habit of Lesson 56: here, nothing returns.

@pseudo
#version 450
local size 16 x 16
binding 0: rgba8 readonly image2D picture
binding 1: std430 buffer Counts { uint counts[64]; }
push_constant { uvec2 size; } area
shared uint bins[64]

main:
    i = local invocation index
    if i < 64: bins[i] = 0
    barrier()
    p = global id .xy
    if p.x < area.size.x and p.y < area.size.y:
        bytes = uvec3(round(imageLoad(picture, ivec2(p)).rgb * 255))
        atomicAdd(bins[(bytes.r + bytes.g + bytes.b) / 12], 1)
    barrier()
    if i < 64 and bins[i] != 0: atomicAdd(counts[i], bins[i])

@mine

@seen Four stages pass, and the first check of the poster: the sunset on the paper. The bars and the tiles are Steps 23
and 24's. The app's log, `Output/RunApps/Poster.log`, has Step 19's line `the picture: 30 x 16 groups of 16 x 16`
(`renders/window.out` shows it from a real run).

## Step 21 · The count, each frame {quick}

@job
A `Setup` step `"counting"` and the count in every frame. `"counting"` makes the counts buffer, 64 `uint32_t` of 0,
host-visible, usable as a storage buffer, a vertex buffer (Step 23) and a fill's destination; the set layout (a storage
image at 0, a storage buffer at 1), its set from Step 19's pool, written with the picture in `GENERAL` and the whole
buffer; and builds the pipeline from `histogram.comp` with a push range of 8 bytes (the picture's groups were checked
at Step 19). `RecordCount`, a function of the app's, records one count of a given area: the buffer
filled with 0, a [[barrier]], the pipeline and the set bound, the area pushed, `DispatchFor` of the area dispatched. Each
frame records it for the whole picture, first.

@idea
1. **One buffer, three uses.** The shader adds into it; the bars read it as vertex input (Step 23); the sweep reads it
   on the CPU (Step 24). `HostBuffer` (Lesson 15, Step 19) makes it host-visible, with the usages it is given.
2. **Every count starts at 0.** The shader adds to the counts; it never sets them. `vkCmdFillBuffer` writes 0 into
   them, and a [[barrier]] from that write to the shader's reads and writes orders the two (Lesson 26, Step 25).
3. **The area as push constants.** The same pipeline counts any area of the picture: two `uint32_t` pushed before the
   dispatch, the groups from `DispatchFor` of that area.

@plan
1. `Poster.hpp`: members `counts_` (an `std::optional` of `Resources::Buffer`), `countLayout_`, `countSet_`,
   `countPipeline_`; the functions `MakeCounting` and `RecordCount` (of a command buffer, a width and a height; `const`).
2. `Setup`: a step `"counting"`.
3. `MakeCounting`: `HostBuffer` of an `std::array` of 64 zeros, usage `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`,
   `VK_BUFFER_USAGE_VERTEX_BUFFER_BIT` and `VK_BUFFER_USAGE_TRANSFER_DST_BIT`, `"counts"`, into `counts_`.
4. A set layout of binding 0 storage image and binding 1 storage buffer, compute; `Allocate` from `sets_`; write 0 the
   picture's `View()` in `GENERAL`, 1 the buffer's `Handle()`, offset 0, 256 bytes.
5. Return the pipeline from `"Shaders/histogram.comp"` with the [[layout]] and `AddPushConstantRange` of the compute stage,
   offset 0, 8 bytes.
6. `RecordCount`: `vkCmdFillBuffer` of the whole buffer with 0; `RecordMemoryBarrier` from
   `VK_PIPELINE_STAGE_2_CLEAR_BIT` and `VK_ACCESS_2_TRANSFER_WRITE_BIT` to `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and
   storage read and write; bind; bind the set; push the width and the height; `vkCmdDispatch` of `DispatchFor` of
   them for 16, 16.
7. `ExecuteIteration`: after beginning, `RecordCount` of 470 by 250.

@rules
the buffer: 64 `uint32_t`, storage, vertex and transfer destination usage | the shader's `counts[64]`; the bars bind it as a vertex buffer ("All elements of pBuffers must have been created with the VK_BUFFER_USAGE_VERTEX_BUFFER_BIT flag", `VUID-vkCmdBindVertexBuffers-pBuffers-00627`); the fill writes it.
the fill with 0 before every count, then a barrier to the shader | the shader only adds. Measured: with no fill, each count adds to the one before: case 16 by 16 counts 482 of 256, seven cases fail, and the frame's count adds to the sweep's last, so the tallest bar reaches past its place (run b18). Without the [[barrier]] after the fill, stage 4 stops on a hazard at every count: the dispatch "reads VkBuffer ...[counts], which was previously written by vkCmdFillBuffer" (run b19).
the push range: 8 bytes, compute | the shader's `uvec2 size`; `VUID-vkCmdPushConstants-offset-01795`, as in App A.
the groups from `DispatchFor` of the area, rounded up | Lesson 55, Step 9. Measured: rounded down, the area's size over 16, case 15 by 15 has no group and counts 0 of 225, and every case but 16 by 16 fails (run b14).
the frame's count first, for the whole picture | the bars of Step 23 draw what this frame counted.

@checks Nothing new to see: the count happens, and nothing draws it yet (Step 23).

@hint
`vkCmdFillBuffer(cb, buffer, 0, VK_WHOLE_SIZE, 0)` fills it all. The fill is a clear command: its stage is
`VK_PIPELINE_STAGE_2_CLEAR_BIT`, its access a transfer write.

@pseudo
MakeCounting:
    counts_ = HostBuffer(64 zeros, STORAGE_BUFFER | VERTEX_BUFFER
                         | TRANSFER_DST, "counts")
    countLayout_: 0 STORAGE_IMAGE, 1 STORAGE_BUFFER, both COMPUTE
    countSet_ = Allocate; write 0: picture_.View(), GENERAL;
                          write 1: counts_.Handle(), 0, 64 * 4
    return ComputePipelineBuilder: "Shaders/histogram.comp", the layout,
           AddPushConstantRange(COMPUTE, 0, 8)
RecordCount(cb, width, height):
    vkCmdFillBuffer(cb, counts_.Handle(), 0, VK_WHOLE_SIZE, 0)
    RecordMemoryBarrier(cb, CLEAR, TRANSFER_WRITE, COMPUTE_SHADER,
                        SHADER_STORAGE_READ | SHADER_STORAGE_WRITE)
    bind; bind countSet_; push {width, height}
    vkCmdDispatch(DispatchFor({width, height, 1}, {16, 16, 1}))
ExecuteIteration, after begin: RecordCount(cb, 470, 250)

@mine

@seen As at Step 20: every frame now counts the picture, and nothing draws the counts yet.

## Step 22 · The bars' shaders {think}

@job
`Source/Shaders/bars.vert` and `bars.frag`, new: the chart's two shaders. The vertex shader draws one bar an
[[instance]]: [[instance]] k is bin k, its count its one vertex input, `uint count` at location 0; from
`gl_VertexIndex` it makes the six corners of two triangles, the bar's place across the chart from k, its height from
the count, and hands the bin to the fragment shader. The fragment shader colours the bar by its bin. Nothing draws with
them until Step 23.

@idea
1. **One [[instance]] a bin.** Bin k's bar is [[instance]] k: six vertices, two triangles, their corners from
   `gl_VertexIndex`, and `gl_InstanceIndex` the bin. The count reaches the shader as vertex input, one a bar
   (Step 23 sets that up).
2. **The viewport is the chart.** Clip space's -1 to 1 maps onto the viewport, and Step 23 sets the viewport to the
   chart's rectangle. So the bar's x is its place in 64 and its y its height in the chart, with no pixel arithmetic in
   the shader: y = 1 is the chart's bottom row (Vulkan's clip space has y down).
3. **A square root.** The bins hold from 0 to 12394 pixels (`renders/window.out`). A bar of `sqrt(count) / 128` of the
   chart's height, at most all of it, shows the sun's 866 as well as the hills' thousands.

@plan
1. `bars.vert`: GLSL version 450; input 0, `count`, a `uint`; output 0, `bin`, a `flat` `uint`. Six corners as a constant array:
   (0, 0), (1, 0), (1, 1), (0, 0), (1, 1), (0, 1), x across and y up. The corner is the one of `gl_VertexIndex`.
2. Across: (`gl_InstanceIndex` + the corner's x × 6 / 7) / 64. Up: the corner's y times the smaller of the count's
   `sqrt()` over 128 and 1. `gl_Position` is (across × 2 - 1, 1 - up × 2, 0, 1); `bin` is `gl_InstanceIndex`.
3. `bars.frag`: input 0, `bin`, a `flat` `uint`; output 0 a `vec4`: `mix()` of (0.42, 0.36, 0.85) and (1.0, 0.82, 0.35) by
   the bin over 63, alpha 1.

@rules
a bar's height: `min(sqrt(count) / 128, 1)` of 150 rows; its colour from the bin over 63 | "The tallest bar reaches its count" reads bin 15, 12394 pixels: about 130.5 rows, rows 305 to 434; "The sun has its bar" bin 58, 866: about 34.5 rows, rows 401 to 434 (the counts: `renders/window.out`).
a bar 6 / 7 of its 7 pixels wide | the README's bar k is the 6 pixels from 32 + 7k: 448 pixels over 64 bins is 7 a bin, and the seventh is the gap between bars.
`bin` a `flat` `uint` at location 0, in both shaders | the rule is the fragment shader's: GLSL refuses an integer input to a fragment shader that is not `flat`, as there is nothing between two whole numbers to interpolate; the vertex shader's output says `flat` too, so that the two declarations read the same. The two shaders meet at the location.

@checks Nothing new to see: nothing draws with the two shaders until Step 23.

@hint
In GLSL, `gl_VertexIndex` and `gl_InstanceIndex` are built in to the vertex shader; a constant array is
`const vec2 kCorner[6] = vec2[6](...)`; `sqrt`, `min` and `mix` are built in, and `float(count)` makes the count a
`float`.

@pseudo
bars.vert: in 0: uint count; out 0: flat uint bin
    corners = (0,0), (1,0), (1,1), (0,0), (1,1), (0,1)    (x across, y up)
    c = corners[gl_VertexIndex]
    across = (gl_InstanceIndex + c.x * 6 / 7) / 64
    up = c.y * min(sqrt(float(count)) / 128, 1)
    gl_Position = vec4(across * 2 - 1, 1 - up * 2, 0, 1); bin = instance
bars.frag: colour = mix((0.42, 0.36, 0.85), (1.0, 0.82, 0.35), bin / 63)

@mine

@seen As at Step 21: the two shaders compile, and nothing draws with them yet.

## Step 23 · The bars {think}

@job
A `Setup` step `"bars"`, and the chart in every frame. `"bars"` builds a graphics pipeline from Step 22's two
shaders, with the counts buffer as vertex binding 0, one `uint32_t` an [[instance]], cull mode none, and one colour
attachment of the target's format. Each frame: after the count, a [[barrier]] from the
shader's writes to the vertex input's reads; after the picture's blit, the target to `COLOR_ATTACHMENT_OPTIMAL`; a
rendering over the panel's rectangle that clears it to `1B1E2B`; the viewport and scissor of the chart; the buffer bound
as vertex input; one draw of 6 vertices and 64 [[instances]]; the rendering's end; the target from
`COLOR_ATTACHMENT_OPTIMAL` to `FinalLayout()`.

@idea
1. **The counts as the [[instance]]'s vertex input.** The counts buffer is vertex binding 0 with
   `VK_VERTEX_INPUT_RATE_INSTANCE`, so the input [[moves]] on one `uint32_t` an [[instance]], not a vertex (Lesson 21,
   Step 16): every vertex of bar k reads count k.
2. **The viewport is the chart.** Step 22's shaders draw in the viewport's -1 to 1; set to the chart, 448 by 150 at
   (32, 285), the bars land in it, and the scissor of the same keeps them there.
3. **A rendering clears its area, and only that.** "Values in imageView are loaded and stored according to the values
   of loadOp and storeOp, within the render area" (the specification, `VkRenderingAttachmentInfo`); with
   `VK_ATTACHMENT_LOAD_OP_CLEAR`, the panel's rectangle is cleared and the picture above it kept. The attachment is the
   structure Lesson 45, Step 15 fills.
4. **Two barriers.** The draw reads what the count wrote: from compute storage writes to vertex attribute reads. The
   target [[moves]] from the blit's layout to the attachment's, which `TransitionImage` orders.

@figure bars

@plan
1. `Poster.hpp`: a member `barsPipeline_`; the function `MakeBars`. `Setup`: a step `"bars"`.
2. `MakeBars`: `GraphicsPipelineBuilder` with `AddShader` of each file's `ShaderPath()`; `AddVertexBinding` 0, stride
   4, `VK_VERTEX_INPUT_RATE_INSTANCE`; `AddVertexAttribute` location 0, binding 0, `VK_FORMAT_R32_UINT`, offset 0;
   `SetCullMode` of `CullMode::None`; `AddColorAttachment` of `TargetFormat()`; built into `barsPipeline_`.
3. A helper, `BeginTargetRendering`, of a command buffer, a view, a rectangle and a colour: a
   `VkRenderingAttachmentInfo` of the view in `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`, load op clear, store op
   store, the colour's `AsClearValue()`; a `VkRenderingInfo` of that area, one layer, the one attachment;
   `vkCmdBeginRendering`.
4. `ExecuteIteration`: after `RecordCount`, `RecordMemoryBarrier` from `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to `VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT` and
   `VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT`.
5. After the blit, in place of Step 17's last move: the target to `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`;
   `BeginTargetRendering` with the target's `View()`, the panel (21, 280, 470 by 160) and `0x1B1E2B`; `Bind()`;
   `vkCmdSetViewport` of the chart (32, 285, 448 by 150, depth 0 to 1) and `vkCmdSetScissor` of the same;
   `BindAsVertexBuffer` of the counts at binding 0; `vkCmdDraw` of 6 vertices, 64 [[instances]]; `vkCmdEndRendering`.
6. The target from `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL` to `FinalLayout()`; end; `Submit`.

@rules
binding 0: stride 4, `VK_VERTEX_INPUT_RATE_INSTANCE`; attribute 0: `VK_FORMAT_R32_UINT` at offset 0 | one count an [[instance]], as the shader's `uint count`. Measured: at `VK_VERTEX_INPUT_RATE_VERTEX`, each bar's six vertices read counts 0 to 5, all 0 here (`renders/window.out`), and the bars vanish: two checks of the bars fail (run b09).
cull mode none | a bar is a flat rectangle facing the viewer: there is no back to cull. Measured: with the builder's default, back faces culled, the bars are drawn all the same (run b10): their corners, in the order the shader lists them, go counter-clockwise on the screen, which the default counts as the front (the defaults: Lesson 21, Step 12; what the front face means: Step 17).
one draw of 6 vertices and 64 [[instances]] | one [[instance]] a bin. Measured: one [[instance]], only bin 0's bar is drawn, and it is empty: two checks of the bars fail (run b11).
the viewport and the scissor: the chart, 448 by 150 at (32, 285), set inside the rendering | clip space maps onto the viewport. Measured: with the whole target's (`SetViewportAndScissor`), the bars are spread over 512 by 512 and three checks of the bars fail (run b12).
the barrier from the count's writes to the vertex input's reads | the draw reads what the count wrote. Measured: without it, every stage passed (run b13): the synchronisation checks did not report the missing [[barrier]] here, and on this GPU the bars were right all the same. Checked only by reading it.
the panel cleared by the rendering's load op, over its own area | the checks read the panel's colour, 27, 30, 43, above the tallest bar.
the target from the blit's `TRANSFER_DST_OPTIMAL` to `COLOR_ATTACHMENT_OPTIMAL`, then from there to `FinalLayout()` | a rendering's attachment is in the attachment layout it names; the framework reads the target from `FinalLayout()`.

@checks

@hint
`GraphicsPipelineBuilder` and `CullMode` are in `Pipelines/GraphicsPipelineBuilder.hpp`; `BindAsVertexBuffer` is
Lesson 21, Step 26's. `vkCmdBeginRendering` and `vkCmdEndRendering` are core Vulkan 1.3, and your framework's device has
dynamic rendering on (`Devices/Device.hpp`). The pipeline's viewport and scissor are dynamic (the builder's default):
set them after binding it.

@pseudo
MakeBars: GraphicsPipelineBuilder: AddShader(bars.vert),
    AddShader(bars.frag), AddVertexBinding(0, 4, INSTANCE),
    AddVertexAttribute(0, 0, R32_UINT, 0),
    SetCullMode(None), AddColorAttachment(TargetFormat()); Build
ExecuteIteration:
    RecordCount(cb, 470, 250)
    RecordMemoryBarrier(cb, COMPUTE_SHADER, SHADER_STORAGE_WRITE,
                        VERTEX_ATTRIBUTE_INPUT, VERTEX_ATTRIBUTE_READ)
    (Steps 17 and 19: the paper, the picture)
    TransitionImage(cb, target, colour, TRANSFER_DST -> COLOR_ATTACHMENT)
    BeginTargetRendering(cb, target view, panel, 0x1B1E2B)
    bind barsPipeline_; viewport and scissor: the chart
    counts_.BindAsVertexBuffer(cb, 0); vkCmdDraw(cb, 6, 64, 0, 0)
    vkCmdEndRendering(cb)
    TransitionImage(cb, target, colour, COLOR_ATTACHMENT -> FinalLayout())

@mine

@seen The chart is on the poster, and its three checks pass. The tiles' places are still paper: the sweep is Step 24's.

## Step 24 · The sweep {think}

@job
`Poster::Count`, the CPU's histogram of an area of the picture's bytes; a `Setup` step `"sweep"`; and the tiles in every
frame. `"sweep"` reads the picture back once, then for each of the README's eight cases records one count of that area
in its own `ImmediateSubmit`, with a [[barrier]] to the host's read after it, reads the 64 counts, compares them with
`Count` of the same area, keeps the verdict and logs the case; then logs how many matched. Each frame, after the bars:
eight renderings, each over one tile's rectangle, cleared to its case's verdict: `2E9E5B` for a match, `D62828` for a
mismatch, `4C566A` before the sweep. A read-back or a count that fails comes back as its error.

@idea
1. **Every case, one check.** The same comparison for each size, chosen at the edges of a group (Lesson 54, Steps 1
   and 2): one pixel, less than a group, exactly a group, one past it, one column, one row, neither side a multiple,
   the whole picture.
2. **A reference from the same bytes.** `ReadBack` (Lesson 26, Step 26) gives the picture's bytes, row after row. The
   CPU counts the area's pixels from them by the same rule as the shader: the shader is checked, not the painting.
3. **Waiting, then reading.** `ImmediateSubmit` waits for its fence; the host-read [[barrier]] after the dispatch
   (`RecordHostReadBarrier`, Lesson 26, Step 15) makes the shader's writes visible to the host, and `Invalidate`
   (Lesson 16, Step 13) makes them visible through the mapping when the memory is not coherent.
4. **Report the case.** A failed check says which case and how (Lesson 54, Step 6): the log line gives the count and the
   number of bins that differ, and the tile shows which case failed.
5. **A rendering a tile.** Eight renderings of nothing but their clear, each over its own rectangle (Step 23's helper).

@figure sweep

@plan
1. `Poster.hpp`: the public static function `Count` (the bytes, the stride, a width, a height); a scoped enum `Verdict`
   of `NotChecked`, `Match`, `Mismatch`; a vector of them, `verdicts_`; the function `Sweep`.
2. `Count`: 64 bins of 0; for each row below the height and each column below the width, the pixel's four bytes start
   at (row × stride + column) × 4; add 1 to the bin of the three's sum over 12.
3. `Setup`: a step `"sweep"`. `Sweep`: `ReadBack` of the picture in `GENERAL`, 470 by 250, 4 bytes a texel, into a
   vector of bytes, a failure returned.
4. For each case: `ImmediateSubmit` of `RecordCount` of its size, then `RecordHostReadBarrier` from the compute shader's
   storage writes; a failure returned. `Invalidate` the buffer, a failure returned; copy its 64 counts out with
   `std::memcpy`.
5. Compare with `Count` of the case: count the bins that differ and add up the GPU's; push `Match` when none differs,
   else `Mismatch`; log the case, the GPU's total, the pixels, the bins that differ. After the loop, log how many
   matched.
6. The cases, in a constant array of `VkExtent2D`: 1 by 1, 15 by 15, 16 by 16, 17 by 17, 1 by 250, 470 by 1, 33 by 47,
   470 by 250. Tile c's rectangle: (21 + 60c, 452), 50 by 36.
7. `ExecuteIteration`, after the bars' rendering: for each case, `BeginTargetRendering` over its tile, cleared to its
   verdict's colour (`NotChecked` when there is none), and `vkCmdEndRendering`.

@rules
the reference counted from the read-back bytes, by the shader's rule | the GPU's count is checked against an independent count of the same pixels (Lesson 53, Step 2). Measured: a reference that starts at row 1, not row 0, fails a right GPU: every case's tile is red, though the GPU counted 1 of 1, 225 of 225 and so on (run b17). A wrong reference fails a right result: it is written as carefully as the code it checks.
each count from 0: the fill inside `RecordCount` | Step 21's rule: measured, without the fill each case adds to the one before, and seven of the eight cases fail (run b18).
the host-read barrier after the dispatch, and `Invalidate` before the read | a fence orders the CPU after the GPU, not the GPU's writes before the CPU's reads (Lesson 26, Step 6), and memory that is not coherent needs the invalidate (Lesson 16, Step 13). Checked only by reading it: Lesson 26, Step 6 measured that this GPU gives the CPU the writes with the barrier or without it, and that the synchronisation checks do not report it missing.
every count compared exactly, all 64 bins | counts are whole numbers: equal or wrong (Lesson 53, Step 1).
the eight cases, in the README's order, and the tiles at (21 + 60c, 452) | each tile's check reads its middle, (46 + 60c, 470): the cases are the checks.
a tile a rendering, cleared to the verdict's colour | green `2E9E5B` reads 46, 158, 91.

@checks

@hint
`Resources::ReadBack` is in `Resources/Image.hpp`; `RecordHostReadBarrier` too. `counts_->MappedData()` is the
mapping, and `Invalidate()` returns a `Result<void>`. A range-for over the cases, and `Verdict` chosen with two `?:`.

@pseudo
Count(rgba, stride, width, height): bins = 64 zeros
    for y < height, x < width: at = (y * stride + x) * 4
        bins[(rgba[at] + rgba[at + 1] + rgba[at + 2]) / 12] += 1
Sweep:
    rgba = ReadBack(Device(), Allocator(), SetupPool(), picture,
                    GENERAL, {470, 250}, 4)
    for size in the eight cases:
        ImmediateSubmit(record: RecordCount(cb, size.width, size.height)
            RecordHostReadBarrier(cb, COMPUTE_SHADER, SHADER_STORAGE_WRITE))
        counts_.Invalidate(); gpu = the 64 counts (memcpy)
        cpu = Count(rgba, 470, size.width, size.height)
        verdicts_.push(gpu == cpu ? Match : Mismatch)
        log "case <w> x <h>: counted <total> of <w * h>,
             <d> of 64 bins differ"
    log "the sweep: <m> of 8 cases match"
ExecuteIteration, after the bars: for each case c:
    BeginTargetRendering(cb, target view, tile c, its verdict's colour)
    vkCmdEndRendering(cb)

@mine

@seen

# Run it

## Step 25 · Run it {quick}

```
REM Linux: ./RunApps.sh 57
RunApps.bat 57
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and the
course's reference framework in place of yours (What you see now, at each step). It has not been run on Windows or on a
hardware GPU, and no window was opened: this machine has no display, and Step 10's `--headless_surface` run is as close
to `--window` as it comes here.

Then play: App A takes another `--seed`, more `--stars`, or `--glow 0` to see the sharp sky alone. App B has no options
of its own: change one of its sweep's cases in `Poster.cpp`, 33 by 47 to 100 by 3 say, and its tile and its line of
the log say how the count did.

@box At work
Shared memory and [[barriers]] are where compute bugs that "only happen on some machines" come from: a missing
[[barrier]] that one GPU's scheduling hides, a [[halo]] whose missing value happens to read as the right one for the
test's input. A test of such code needs an input that tells the mistakes apart (App A's stars sit just across a group's
edge and corner for that) and a check of the method where the output cannot see it, as both `expected.spec` files check
for the [[barrier]].
@end

# Where this shows up next

- [Lesson 58](lesson:58) sums a workgroup's values through shared memory, a [[barrier]] between each step.
