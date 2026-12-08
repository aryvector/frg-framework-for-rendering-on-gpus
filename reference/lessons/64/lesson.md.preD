lesson: 64
title: Wave-level algorithms
emoji: 🔢
kind: Shader
time: about three hours: ten minutes of warm-up, forty of reading with measurements, then twelve steps over two apps, each run.

# Warm-up

One fixit from Lesson 63, about ten minutes. A colleague's compaction puts every value one column late: before you open
a hint, say which of the ballot's counts includes an invocation's own bit.

@fixit 63a

# Before you start

@outcome
Algorithms made of the last two lessons' operations. A sort: each pass a stable split by one bit, where a key goes
counted with a ballot, as Lesson 63's compaction counts, and eight such passes, the lowest bit first, a radix sort. And
a compaction across a whole dispatch: a ballot in each subgroup, then one atomic add a subgroup, so that thousands of
values find their places with a few hundred adds. Measured first, on the course's GPU: the sort against the same sort
on the CPU, and with each likely mistake. Then two apps of yours, which `RunApps` checks. App A is a fountain of falling
sparks: every frame a compaction packs the sparks that live on, and the new ones, into a list with no gaps, and the
sparks are drawn from it as round points that glow where they overlap. App B sorts 256 coloured bars by height with the
radix sort, draws every pass as a band, from the bars as given down to a smooth gradient, and checks the result against
the CPU's own sort.

**Time:** about three hours: ten minutes of warm-up, forty of reading with measurements, then twelve steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A split by one bit {background}

A split puts the keys whose chosen bit is 0 before the keys whose bit is 1, and keeps each set in the order it had: a
stable split. Where each key goes is a count. A key whose bit is 0 goes to the place numbered by how many keys before
it also have a 0 there; a key whose bit is 1 goes after all of those, to their number plus the keys before it whose
bit is 1. Both counts come from one ballot of "my bit is 0": its exclusive bit count in the subgroup, plus the counts
of the subgroups before, through shared memory, as Lesson 63's compaction did; the keys before a place whose bit is 1
are the places before it less those whose bit is 0, so no second ballot is needed.

@figure split

## Step 2 · Three splits make a sort {background}

A key from 0 to 6 has three bits. Split by bit 0, then by bit 1, then by bit 2, and the keys are sorted: each pass
orders them by its bit, and, because it is stable, keeps the order the passes before it made among keys that are equal
in its bit. That is a least-significant-digit radix sort:

@figure passes

The lowest bit must come first: each pass decides the order by its own bit, and only stability carries the lower bits'
order through it. The keys move between passes, so a pass reads them from shared memory, `keyAt[64]`, and writes them
to their new places there, with the place each came from, `fromAt[64]`, beside them.

## Step 3 · Measured: the sort, and its mistakes {background}

The keys are `(place * 11 + group * 5) % 7`, places as Lesson 62 defines them. The four groups' sorts, compared with
`std::stable_sort` of the same keys on the CPU: how many of the 256 sorted keys differ, and how many of the places they
came from (the maintainer's measurement, `renders/measure64.cpp`, run by `renders/make.sh`, which printed
`renders/make.out`; its last line counts what validation layer 1.4.357 reported to the program's own messenger, on
lavapipe):

@terminal renders/make.out 1-8

Right, nothing differed. Every mistake broke both rows. The ones in reverse order show what the places are for: the
split is no longer stable, so equal keys lose their order, which only the places they came from can show; here the
keys came out wrong too, 144 of them, because the next pass built on an order this one had scrambled. The highest bit
first shows why the order of the passes matters: each pass undid the last one's order. And with
no [[barrier]] at the end of a pass, the next pass read keys before they had all [[moved]]: 190 wrong, this time.

## Step 4 · Two barriers a pass {background}

A pass reads every key at its place, then writes it to a new one, which is another invocation's place: the reads must
all be done before any write, and the writes all done before the next pass reads. With the counts' [[barrier]] in
between, one [[barrier]] does the first job: every key is read, and every count written, before it. The second ends the
pass: every key [[moved]] before the next pass reads, and every `zeros[k]` read before the next pass writes the counts
again: two in the code, both in the loop, reached once a pass. None is needed after the keys are first written: an
invocation's first read in a pass is of its own place, which it has just written itself, and no invocation writes
another's place until after the pass's first [[barrier]]. Measured without one there: Step 3's `right` line, 0 wrong
of 256. Step 18's figure draws one pass, with its two [[barriers]].


## Step 5 · A compaction across a whole dispatch {background}

Lesson 63's compaction, and Step 1's split, stay inside one group: its subgroups' counts meet in the group's shared
memory, after a [[barrier]]. App A's list is bigger than a group. Every frame, each spark of a fountain is [[moved]], and
kept while it still burns: up to 4096 sparks and 32 new ones a frame, work for 4128 invocations, in 65 groups of 64. Groups share
no memory and cannot wait for each other at a [[barrier]], so no group can count the kept sparks of the groups before
it. What every group can reach is a buffer, and in it one number, the list's count, changed by an
[[atomic]] add ([Lesson 57](lesson:57#step-8), Step 8): `atomicAdd(count, n)` adds n and returns what the count was,
in one step that no other add comes between. The n places from what it returned are the caller's alone.

One [[atomic]] add for each kept spark would do: each would get a place of its own. That is one add for every spark
that lives, thousands a frame, all on the same number, which the GPU must make one after another. A subgroup first
gathers its own: a ballot of "kept" gives each kept spark its place among its subgroup's kept sparks, the exclusive bit
count ([Lesson 63](lesson:63#step-2), Step 2), and the subgroup its total, the bit count. Then one invocation adds the
subgroup's total, once: at most one add a subgroup, 520 a frame for 4160 invocations in subgroups of 8 (App A logs it:
`renders/appvariants.out`, line 10), as
[Lesson 57](lesson:57#step-8), Step 8 had a group count into its own bins before it added to the buffer. Two subgroup
operations hand the add to one invocation and its result to all, in the words of Khronos's own
[subgroup tutorial](https://www.khronos.org/blog/vulkan-subgroup-tutorial): with `subgroupElect()`, "exactly one
invocation within the subgroup will return true", and "the invocation that returns true is always the one that is
active with the lowest `gl_SubgroupInvocationID`"; `subgroupBroadcastFirst(value)` "broadcasts the `value` whose
`gl_SubgroupInvocationID` is the lowest active to all other invocations". The same invocation: the one that made the
add. Every kept spark then writes itself at the subgroup's base plus its place:

@figure dispatch

What the list does not keep is an order. The runs of the subgroups lie in the list in the order their adds happened,
and Vulkan promises no order between subgroups: the list has every kept spark once and no gaps, but which spark is in
which slot is the GPU's to decide. So nothing App A draws depends on a spark's slot. The sparks are added onto the
target (the builder's `Additive` blending, "one plus one", [Lesson 21](lesson:21#step-12), Step 12), and a sum is the
same in any order; the strip along the bottom shows only which slots hold a spark.

## Step 6 · What the two apps draw {background}

**App A, falling sparks.** A fountain at pixel (256, 448) throws 32 sparks a frame, each with its own speed, some rising
about 300 pixels, and its own life, 64 to 111 frames: every one rises, slows, falls, and dies when its life ends or it
reaches the floor, 32 pixels below the fountain. All of it is in whole numbers, positions in sixteenths of a pixel, so
that every GPU [[moves]] the sparks the same way, and spark n's numbers come from a hash of n: the same sparks every run.
Each frame reads the list the frame before wrote and writes the other of two lists, which a ring picks
([Lesson 37](lesson:37#step-8), Step 8); every spark is drawn as a round point 5 pixels across
([Lesson 23](lesson:23#step-1), Steps 1 and 2), its colour cooling with its age, added onto a night sky. Along the bottom,
the list itself: one pixel for each of its 4096 slots, white where a spark is. `RunApps` captures frame 119, when 2577
sparks live. The whole picture, worked out on the CPU (`renders/model64a.py`, which the maintainer wrote to work out
every number a check expects), equals the capture at every one of its 262144 pixels, at subgroups of 8 and of 4
(Step 7), whatever order the sparks lay in the list:

@terminal renders/models.out 1-2

The most sparks alive at once in those 120 frames was 2591, after frame 114. No frame can have more than 32 × 111 =
3552 alive, each frame's 32 living at most 111 frames, so the 4096 slots are never all taken, and no spark is ever
left out for want of room.

**App B, a wave sort of bars.** Step 2's sort, scaled up: 256 bars of random heights, 0 to 255, eight bits, sorted by
one group of 256 invocations in eight passes. After each pass every invocation paints its place's bar, so the picture
is nine bands: the bars as given, then after each pass, down to the sorted bars, a smooth ramp of colour from blue to
red. Under each bar, two rows show where that bar came from, as a grey: in a run of equal heights, the greys must rise,
which is what the sort's stability means. The sorted bars are then read back and compared with the CPU's own stable
sort of the same heights, exactly, as [Lesson 53](lesson:53#step-1), Step 1 says integers must be; the frame round the
picture shows the verdict. On the CPU (`renders/model64b.py`), the picture is the capture at every pixel:

@terminal renders/models.out 3-4

## Step 7 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; every
line of what was said, less the Why and Hint paragraphs under a failed check, is in `renders/appvariants.out`). The
runs used validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318). The framework's own
messenger receives the layer's reports: it logs each one and lets the call go on, and the run fails at its end, exit
code 1, when any error was reported; that is what stops `RunApps` at stage 4. "The layer" below is that layer, in those
runs. App A has 6 checks of the picture, App B 6:

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 64 | a spark's place from `subgroupBallotInclusiveBitCount`: its own bit counted too | stage 5, 4 of 6 | slot 0, no gaps |
| a02 | 64 | the base not broadcast: the subgroup's other invocations use 0 | stage 5, 3 of 6 | no gaps, this frame's sparks, 5 pixels across |
| a03 | 64 | the [[atomic]] add made by every invocation, not the elected one | stage 5, 5 of 6 | no gaps |
| a04 | 64 | the written list not emptied before the compaction | stage 5, 3 of 6 | nothing past the count, this frame's sparks, 5 pixels across |
| a05 | 64 | no ballot: an [[atomic]] add of 1 for each kept spark | stage 3 | both ballot checks |
| a06 | 64 | the place and the total from `bitCount` of the mask's `.x` | stage 3 | "Each survivor's place in its subgroup is a count of the ballot's bits" |
| a06, picture | 64 | the same, with that check left out of the spec | passes, 6 of 6 | none: below |
| a07 | 64 | no [[atomic]]: each subgroup writes from its first invocation's index | stage 3 | "Each subgroup takes its places with one atomic add" |
| a08 | 64 | every old spark kept: the dead never left out | stage 5, 4 of 6 | nothing past the count, 5 pixels across |
| a09 | 37 | the list written taken as `SlotFor(frame)`, the one the frame reads | stage 5, 3 of 6 | no gaps, this frame's sparks, 5 pixels across |
| a10 | 37 | a ring of 1: both sets read and write list 0 | stage 5, 3 of 6 | no gaps, this frame's sparks, 5 pixels across |
| a11 | 37 | the draw binds the next frame's set: it draws the list the frame read | stage 5, 3 of 6 | nothing past the count, this frame's sparks, 5 pixels across |
| a12 | 37 | no barrier from the frame before's use of the lists | passes, 6 of 6 | none: below |
| a13 | 23 | the sparks drawn at size 1 | stage 5, 5 of 6 | 5 pixels across |
| a14 | 23 | `gl_PointSize` never written | stage 4 | a validation error at `vkCreateGraphicsPipelines` |
| a15 | 23 | no `discard`: every spark a whole square | stage 5, 5 of 6 | round |
| a16 | 23 | the device made without `largePoints` | passes, 6 of 6 | none: below |
| a17 | 23 | the builder's default topology, a triangle list | stage 5, 2 of 6 | slot 0, no gaps, this frame's sparks, 5 pixels across |
| a18 | 26 | no barrier between the fill and the compaction | stage 4 | a `WRITE_AFTER_WRITE` hazard at the dispatch, reported 10 times |
| a19 | 26 | no barrier between the compaction and the draw | stage 4 | a `READ_AFTER_WRITE` hazard at the draw, reported 10 times |
| b01 | 64 | the passes from bit 7 down to bit 0 | stage 5, 0 of 6 | all six |
| b02 | 64 | the ones written in reverse order | stage 5, 0 of 6 | all six |
| b03 | 64 | one pass only | stage 5, 1 of 6 | all but the first pass |
| b04 | 64 | the ones placed from 0, not after the zeros | stage 5, 0 of 6 | all six |
| b05 | 64 | no [[barrier]] at the end of a pass | stage 5, 1 of 6 | all but the first pass |
| b06 | 64 | no [[barrier]] after the counts | stage 5, 0 of 6 | all six |
| b19 | 64 | no [[barrier]] in a pass at all | stage 3 | "The passes wait at [[barriers]]" |
| b19, picture | 64 | the same, with that check left out of the spec | stage 5, 0 of 6 | all six: 255 of 256 keys differ |
| b07 | 63 | the zeros before a key from `subgroupBallotInclusiveBitCount` | stage 5, 3 of 6 | the first pass, never steps down, the verdict |
| b08 | 63 | the zeros before a key from its own subgroup only | stage 4 | the program crashed: exit code 139 |
| b09 | 63 | each subgroup's count written at `gl_SubgroupInvocationID` | stage 5, 0 of 6 | all six |
| b10 | 63 | no ballot: the zeros counted with `subgroupExclusiveAdd` and `subgroupAdd` | stage 3 | "Each pass counts with a ballot" |
| b10, picture | 63 | the same, with that check left out of the spec | passes, 6 of 6 | none: below |
| b11 | 63 | the counts of 32 subgroups added, written in | passes, 6 of 6 | none: below |
| b12 | 62 | the place from `gl_LocalInvocationIndex` | passes, 6 of 6 | none: below |
| b13 | 53 | the reference sorted with `std::sort` | stage 5, 5 of 6 | the verdict |
| b14 | 53 | the check made in frame 0, before any sort | stage 5, 5 of 6 | the verdict |
| b15 | 53 | only the keys compared, not the places | passes, 6 of 6 | none: below |
| b16 | 53 | the sorted buffer read without `Invalidate` | passes, 6 of 6 | none: below |
| b17 | 53 | no barrier to the host's read | passes, 6 of 6 | none: below |
| b18 | 53 | b15 and b02 at once | stage 5, 0 of 6 | all six, the verdict too |

The lessons are those each mistake belongs to: this lesson's (64), the older ones the apps use (23 and 37 in App A, 63
and 53 in App B), and two that each app needs on the way: [Lesson 26](lesson:26#step-25)'s barriers inside a frame
(a18, a19) and [Lesson 62](lesson:62#step-2)'s place (b12). The short names are the checks': in App A, "slot 0", "no
gaps", "nothing past the count", "this frame's sparks", "5 pixels across" and "round"; in App B, "the first pass",
"never steps down", "place 128", the two 171s and "the verdict". Run a05 was also run with its first ballot check left
out of the spec: it stopped at stage 3 on the second (in `renders/appvariants.out`, the run named
a05-atomic-per-spark-picture). In a18 and a19 the layer reported the hazard 10 times and then stopped: it reports one
message at most 10 times, so whether every frame's dispatch or draw had it, the run cannot say. Runs b05, b06 and b19,
picture leave out barriers inside the shader: races, each run once, so another run may differ in which checks fail
(Step 3's race was 190 wrong "this time").

Every check of both apps fails for at least one mistake aimed at it. Most mistakes of the older lessons are caught too:
by a check of the picture, at stage 3, or at stage 4, where a point list without `gl_PointSize` (a14) stops, and each
of the frame's two barriers left out (a18, a19); the ones that are not are below. Run b08 crashed the program: its ones
were written past the end of the shared arrays (Step 18 says why). Nine runs pass with all six checks of the picture,
and each is a mistake all the same. Three of them are still caught, by something other than this run's picture:

- **a06, picture** and **b10, picture**: each passes only with its stage-3 check left out of the spec; as `RunApps`
  runs them, stage 3 stops both (runs a06, b10). a06's `bitCount` of the mask's first 32 bits holds every bit of a
  subgroup of 8 or 4, but on a GPU of 64-wide subgroups half the bits would go uncounted; `subgroupBallotBitCount` and
  its exclusive form count every bit, on any GPU. b10's count is right, by other subgroup operations; stage 3 refuses
  it because a ballot is this lesson's tool.
- **b11**: 32 written in for the number of subgroups is right only where a group of 256 has 32. At subgroups of 4 it
  has 64, and the same app fails every check: 249 of 256 keys differ (in `renders/appvariants.out`, the run named
  b11-32-subgroups-written-in-at-subgroups-of-4). Caught here only by that second size.

Six are checked only by reading them:

- **a12**: the framework waits for each frame's fence before the next frame starts, and the layer counts a fence wait
  as ordering the two ([Lesson 37](lesson:37#step-3), Step 3). With two frames in flight, the barrier would be what
  orders them.
- **a16**: this GPU draws points 5 pixels across without `largePoints`, and the layer says nothing, as Lesson 23, Step 7
  found for a point of size 4; another GPU need not.
- **b12**: the local index and the place agree on this GPU, at subgroups of 8 and of 4 (the run named
  b12-place-from-local-index-at-subgroups-of-4), which Vulkan does not promise (Lesson 62, Step 2).
- **b15**: with a right sort, comparing the keys alone finds nothing wrong; it would miss a sort that put the right keys
  in place with the wrong bars, which no run here made (b18's reversal broke the keys as well).
- **b16**: the course's GPU's memory is coherent ([Lesson 53](lesson:53#step-2), Step 2), so the CPU sees the GPU's
  writes without `Invalidate`; on a GPU whose memory is not coherent, it may not (Lesson 16, Step 13).
- **b17**: the barrier to the host orders the shader's writes before the host's read and makes them available to it,
  on every GPU; the layer does not see a host's read, and here the fence wait came between them in time, so nothing
  showed. That it was right here says nothing of another GPU.

Both apps were also run at a second subgroup size: llvmpipe with 128-bit
vectors (`LP_NATIVE_VECTOR_WIDTH=128`, and Mesa's shader cache off, so that no shader compiled for 8-wide subgroups is
reused) has subgroups of 4. Each app logged the size, App A twice as many subgroups and so at most twice as many
[[atomic]] adds a frame, and both passed every check, with the same pictures as at 8 (Step 6):

@terminal renders/appvariants.out 21-42

Subgroups of 16 to 128, which other GPUs have, could not be tried here.

# Part 2 · Where the code goes

## Step 8 · Two apps, six and four files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/64a/Source/` (new) | `main.cpp`, `Sparks.hpp`, `Sparks.cpp`, `Shaders/sparks.comp`, `Shaders/sparks.vert`, `Shaders/sparks.frag` | 9 to 14 |
| `Apps/64b/Source/` (new) | `main.cpp`, `Bars.hpp`, `Bars.cpp`, `Shaders/bars.comp` | 15 to 20 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its options, its checks) and
`expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21), as Lesson 63's two are: `Setup` makes what every frame
uses, `ExecuteIteration` records and submits one frame, and `main.cpp` runs the class. Each app also uses two older
lessons, where it needs them:

- App A uses [Lesson 23](lesson:23) (points: a point list, `gl_PointSize` and the `largePoints` feature, and
  `gl_PointCoord` to make each point a disc) and [Lesson 37](lesson:37) (a ring: `FrameRing` picks which of two lists a
  frame reads and which it writes).
- App B uses [Lesson 63](lesson:63) (a ballot and its bit counts: where each key goes in a pass) and
  [Lesson 53](lesson:53) (checking results: the sorted bars read back and compared, exactly, with the CPU's own sort).

`RunApps 64` runs both apps, App A and then App B, each through the five stages of [Lesson 56](lesson:56#step-6),
Step 6; `RunApps 64a` runs only App A. Stage 3 checks the shader the spec's `shader` line names: App A's `sparks.comp`,
App B's `bars.comp`. Run `RunApps.bat 64a` (Linux: `./RunApps.sh 64a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, a device for points, and a ballot {think}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Sparks.hpp` and `Sparks.cpp`, the class
`Apps::Sparks`. `Setup` makes the device, with a queue family that can also dispatch compute work and the `largePoints`
feature, required; then asks the GPU whether its subgroups can take a ballot: if not, it refuses with `NotSupported` and
a sentence; if so, it logs the subgroup size. Each frame, for now, is one rendering that clears the target to the night
sky, `0B0E1A`, and draws nothing; the target is left in the layout the framework expects. A device that cannot be made,
or a submission that fails, comes back as an error, which the framework logs before it ends the run with code 1.

@idea
1. **The class, and one line of `main`.** The framework owns the command line, the log, the device, the target and the
   frame loop ([Lesson 37](lesson:37), Steps 11 to 21); an app says what it makes and what a frame does. `main.cpp`
   hands the class to `FRG::Framework::Run`, as Lesson 63's apps do.
2. **Setup as named steps.** `RunSteps` (Lesson 37, Step 11) runs a list of named steps in order, stops at the first
   failure and logs which one failed and why. The first is `CreateDevice`, given a `DeviceFeatureSet`
   ([Lesson 06](lesson:6#step-16), Step 16): `ComputeOperations()` for the compute shader of Step 11; drawing is on by
   default.
3. **Points bigger than 1 need a feature.** A spark is a point 5 pixels across (Step 14), and "a point bigger than 1
   needs the device's `largePoints` feature: without it, only size 1 is promised" ([Lesson 23](lesson:23#step-1), Step
   1). Lesson 23 gave `DeviceBuilder` a setter for it; with the framework, a Vulkan 1.0 feature is asked for by its
   member, `Require` of `VkPhysicalDeviceFeatures::largePoints` (the example at the top of
   `Devices/DeviceFeatureSet.hpp`): the framework then chooses only a GPU that has it, and turns it on. The course's GPU has it, with points from 0
   to 256 pixels (`renders/limits.out`, written by `renders/limits.sh`).
4. **Ask before relying on a ballot.** As Lesson 63's apps do: `DescribePhysicalDevice`
   ([Lesson 10](lesson:10#step-27), Step 27) returns the GPU's `subgroupSize` and its `subgroupOps`, a `SubgroupOps`
   set; `Contains` ([Lesson 06](lesson:6#step-8), Step 8) says whether basic and ballot operations are both in it. The
   log line says the size: here "subgroups of 8".
5. **A frame that draws.** The points of Steps 13 and 14 are drawn by a graphics pipeline into the target, which every
   target allows: the offscreen image is made "usable as a colour attachment" (`Framework/App.hpp`, `CreateDevice`).
   So a frame is one rendering: the target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL` (`TransitionImage`,
   [Lesson 26](lesson:26#step-14), Step 14), `vkCmdBeginRendering` with the target's `View()`, cleared when the
   rendering begins (`VK_ATTACHMENT_LOAD_OP_CLEAR`) and kept when it ends (`VK_ATTACHMENT_STORE_OP_STORE`), over its
   `Area()`; then `vkCmdEndRendering`, the target to `FinalLayout()`, one `Submit`. Lesson 63's App B draws the same way (its Step 15).

@plan
1. `main.cpp`: include `Framework/Run.hpp` and `Sparks.hpp`; `main` returns what `FRG::Framework::Run` gives for
   `Apps::Sparks`.
2. `Sparks.hpp`: the class `Sparks`, final, in the namespace `Apps`, derived from `FRG::Framework::App`, with a
   constructor, the two overrides `Setup` and `ExecuteIteration`, and a private `CheckSubgroups`.
3. `Sparks.cpp`: in an unnamed namespace the sky's colour, `kSky`,
   `0x0B0E1A`. The constructor passes `"Sparks"` and a one-line brief to `App`.
4. `Setup`: return `RunSteps` of two steps. `"device"`: a `DeviceFeatureSet`, its `ComputeOperations()`, its
   `Require()` of the member `VkPhysicalDeviceFeatures::largePoints`, then `CreateDevice` given the set, moved in.
   `"subgroups"`: `CheckSubgroups()`.
5. `CheckSubgroups`: `DescribePhysicalDevice` of the device's `PhysicalHandle()`, with no surface. If its
   `subgroupOps` does not `Contains` both `SubgroupOp::Basic` and `SubgroupOp::Ballot`, return `Failed` with
   `ErrorCode::NotSupported` and a sentence. Otherwise log the subgroup size at Info, and return `Ok()`.
6. `ExecuteIteration`: begin the frame's command buffer for one submission; move the target from
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`.
7. A `VkRenderingAttachmentInfo`: the target's `View()`, `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`,
   `VK_ATTACHMENT_LOAD_OP_CLEAR`, `VK_ATTACHMENT_STORE_OP_STORE`, the clear colour `Colour::FromHex()` of `kSky`. A
   `VkRenderingInfo`: the target's `Area()`, one layer, that one colour attachment.
8. `vkCmdBeginRendering()`, then `vkCmdEndRendering()`; move the target from `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`
   to its `FinalLayout()`; end; return what `Submit` returns.

@rules
the class `Apps::Sparks` in `Source/Sparks.hpp` and `Source/Sparks.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README names them.
a device with `ComputeOperations()` | the compaction is a compute shader (Step 11): the set asks for a queue family that can also dispatch compute work.
`largePoints`, required | Lesson 23, Step 1: without it, only points of size 1 are promised. Measured: made without it, the layer reports nothing and every check passes, the spark 2 pixels from its middle included (Step 7, run a16): this GPU draws the points 5 pixels across anyway, as Lesson 23, Step 7 found for a point of size 4. Checked only by reading it.
the GPU refused with `NotSupported` when its subgroups lack basic or ballot operations | the compaction's ballot needs the capability `VK_SUBGROUP_FEATURE_BALLOT_BIT` stands for (Lesson 63, Step 9). The course's GPU has every subgroup operation, so this is checked only by reading it.
the target to `COLOR_ATTACHMENT_OPTIMAL` before the rendering, cleared to `0B0E1A` and stored, then to `FinalLayout()`; one `Submit` | the framework starts every frame with the target in `UNDEFINED` and reads it in `FinalLayout()`; "ExecuteIteration must Submit exactly once" (`Framework/App.hpp`). The checks of the sky expect `(11, 14, 26)`, the sky's colour.

@checks Stage 3 first looks for `Source/Shaders/sparks.comp`, which Step 11 writes: no check is read until then.

@hint
Lesson 63's `Ripple` files are the shape of this frame: a rendering that clears the target. `Colour::FromHex()` gives
a `Colour`; its `AsClearColor()` gives the `VkClearColorValue` the attachment's clear value holds. `Require` takes a pointer to
a member, written with `&` before the structure's name and `::largePoints` after it. The trap: `DeviceFeatureSet`
cannot be copied, so call its setters first, then `std::move` it into `CreateDevice`. Where the tools are: `RunSteps` in
`Framework/Steps.hpp`, `DescribePhysicalDevice` in `Devices/PhysicalDevice.hpp`, `TransitionImage` in
`Resources/Image.hpp`, `Colour` in `Common/Colour.hpp`, the log in `Core/Log.hpp`.

@pseudo
main(argc, argv): return Run<Apps::Sparks>(argc, argv)

Setup: return RunSteps("Setup", {
    "device":    features = DeviceFeatureSet
                 features.ComputeOperations()
                         .Require(&VkPhysicalDeviceFeatures::largePoints)
                 return CreateDevice(move(features))
    "subgroups": return CheckSubgroups() })

CheckSubgroups:
    gpu = DescribePhysicalDevice(Device().PhysicalHandle(), no surface)
    if not gpu.subgroupOps.Contains(Basic | Ballot):
        return Failed(NotSupported, "this GPU's subgroups cannot take ...")
    log "subgroups of " gpu.subgroupSize; return Ok()

ExecuteIteration(frame): begin cb; target UNDEFINED -> COLOR_ATTACHMENT
    colour = { target view, COLOR_ATTACHMENT, CLEAR, STORE, kSky }
    vkCmdBeginRendering(cb, { target area, 1 layer, colour })
    vkCmdEndRendering(cb)
    target -> FinalLayout(); end; return Submit(cb)

@mine

@seen Stopped at stage 3: the spec names `Shaders/sparks.comp`, which Step 11 writes.

## Step 10 · Two lists, and a ring that picks them {think}

@job
`Sparks.hpp` and `Sparks.cpp`: the two lists, and a set for each. The struct `Spark` is the shaders' spark in C++, 32
bytes. `"lists"` makes two storage buffers, each a list: the count, three unused words, then 4096 sparks, 131088
bytes; it empties both, in one submission. `"sets"` makes a set layout of two storage buffers, and two sets from it:
set s is for the frame that reads list s, with list s at binding 0 and the list that frame writes at binding 1. Which
list a frame writes is the ring's to say: a `FrameRing` of 2 slots. Failures come back as they were.

@idea
1. **A list in a buffer.** The count, a `uint`, then the sparks: an array of 4096 `Spark`s in the shaders' storage
   blocks, laid out by std430. A `Spark` is two `ivec2`s and four `uint`s, 32 bytes, aligned to 8; three unused words
   after the count put the array at byte 16 in both shaders and in the C++ size. The C++ struct says the same in
   `int32_t`s and `uint32_t`s, and a `static_assert` keeps it 32 bytes.
2. **Two lists, because a compaction cannot work in place.** A subgroup writes its run wherever its [[atomic]] add put
   it: into slots that another subgroup, in a group that has not run yet, may still have to read. So a frame reads one
   list and writes the other, and the next frame reads what this one wrote.
3. **A ring picks them.** Which list is which, frame after frame, is the question [Lesson 37](lesson:37#step-8), Step 8
   answered once: `FrameRing::SlotFor` gives frame f its slot, f modulo the slot count, and every per-frame thing takes
   its index from it. Frame f reads list `SlotFor(f)` and writes list `SlotFor(f + 1)`: with 2 slots, frames 0, 1, 2 read
   lists 0, 1, 0 and write 1, 0, 1.
4. **A set for each list read.** Two sets, made once: set s has list s at binding 0 and list `SlotFor(s + 1)` at
   binding 1. A frame binds set `SlotFor(f)`, and has both of its lists. Binding 1 is for the vertex shader too: Step 13
   draws the list the frame wrote, with the same set.
5. **Both start empty.** Frame 0 reads list 0, and its count must be 0; memory from the allocator holds whatever was
   there. `vkCmdFillBuffer` writes a value over a whole buffer: 0, once, for each list, recorded in one
   `ImmediateSubmit` ([Lesson 15](lesson:15#step-16), Step 16), which waits for it.

@figure ring

@plan
1. `Sparks.hpp`: a public struct `Spark`: `position` and `velocity`, two `int32_t` each; `age` and `life`, `uint32_t`s;
   `unused`, two `uint32_t`s. Private `MakeLists` and `MakeSets`; members `ring_`, a `Presentation::FrameRing` of 2;
   `lists_`, an `std::array` of two `std::optional` of `Resources::Buffer`; `setLayout_` and `sets_`, `std::optional`s of
   `Descriptors::DescriptorSetLayout` and `Descriptors::DescriptorAllocator`; `set_`, an `std::array` of two
   `VkDescriptorSet`s.
2. `Sparks.cpp`: beside `kSky`, `kCapacity`, 4096, and `kListBytes`, 16 plus `kCapacity` times the size of a `Spark`;
   a `static_assert` that a `Spark` is 32 bytes. `Setup`: after `"subgroups"`, the steps `"lists"` and `"sets"`.
3. `MakeLists`: for each of the two lists, a `BufferBuilder` with `SetSize()` of `kListBytes`, usage
   `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT` and `VK_BUFFER_USAGE_TRANSFER_DST_BIT`, `MemoryUsage::DeviceLocal`, a debug
   name; built, moved into its entry of `lists_`; on failure, return it. Then return `ImmediateSubmit` with
   `SetupPool()`, recording `vkCmdFillBuffer()` of each list's `Handle()`, from 0, `VK_WHOLE_SIZE`, the value 0.
4. `MakeSets`: a `DescriptorSetLayoutBuilder` with binding 0, `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`,
   `VK_SHADER_STAGE_COMPUTE_BIT`, and binding 1, the same type, `VK_SHADER_STAGE_COMPUTE_BIT` and
   `VK_SHADER_STAGE_VERTEX_BIT`; built into `setLayout_`. A `DescriptorAllocatorBuilder` with `SetSetsPerPool()` of 2
   and `SetDescriptorsPerSet()` of the storage buffer type, 2; built into `sets_`. On failure, return it.
5. For s from 0 to 1: `Allocate()` set s; the list it writes is `SlotFor()` of s plus 1; a `DescriptorWriter` with
   `WriteBuffer()` at 0 of list s and at 1 of the list it writes, each from 0 for `kListBytes`, a storage buffer;
   `Update()`. Return `Ok()`.

@rules
`Spark`: two pairs of `int32_t`, `age`, `life`, two unused `uint32_t`s: 32 bytes | the shaders' std430 struct (Step 11), whose array steps 32 bytes a spark; the `static_assert` fails the build otherwise.
a list: 16 bytes, then 4096 sparks: 131088 bytes | the shaders' block: the count and three unused words, then the array at 16.
usage storage buffer and transfer destination | the shaders read and write it as a storage buffer; `vkCmdFillBuffer` needs the transfer destination usage (`VUID-vkCmdFillBuffer-dstBuffer-00029`).
both lists emptied in `Setup` | frame 0 reads list 0's count. With nothing written there, the count is whatever the memory held.
a ring of 2; set s: list s at binding 0, list `SlotFor(s + 1)` at binding 1 | each frame reads what the frame before wrote, and writes the other list. With a ring of 1, both sets read and write list 0: each frame empties the list it then reads, so only the frame's 32 new sparks are kept. Measured: the strip ends before slot 2576, and the spark at (320, 288) is not there (Step 7, run a10).
binding 1 for the compute and the vertex stage | the vertex shader reads it (Step 13): a resource a shader declares must be in the set layout for that stage (`VUID-VkGraphicsPipelineCreateInfo-layout-07988`).

@checks Nothing new: stage 3 still waits for `Shaders/sparks.comp` (Step 11).

@hint
`FrameRing` is in `Presentation/FrameRing.hpp`, `BufferBuilder` in `Resources/Buffer.hpp`, the descriptor builders in
`Descriptors/DescriptorSetLayout.hpp`, `ImmediateSubmit` in `Commands/Command.hpp`. Lesson 56's `Life` made two sets of
one [[layout]] the same way. The trap: set s writes list `SlotFor(s + 1)`, not list s.

@pseudo
struct Spark { int32 position[2], velocity[2];
               uint32 age, life, unused[2]; }
kCapacity = 4096; kListBytes = 16 + kCapacity * sizeof(Spark)

MakeLists:
    for s in 0, 1: lists_[s] = BufferBuilder: size kListBytes,
        STORAGE_BUFFER | TRANSFER_DST, DeviceLocal; Build (failed: return)
    return ImmediateSubmit(Device(), SetupPool(), cb ->
        for each list: vkCmdFillBuffer(cb, list, 0, WHOLE_SIZE, 0))

MakeSets:
    setLayout_ = binding 0: STORAGE_BUFFER, COMPUTE
                 binding 1: STORAGE_BUFFER, COMPUTE | VERTEX
    sets_ = DescriptorAllocatorBuilder: 2 sets, 2 storage buffers a set
    for s in 0, 1: set_[s] = sets_.Allocate(setLayout_)
        written = ring_.SlotFor(s + 1)
        write binding 0: lists_[s], binding 1: lists_[written]; Update

@mine

@seen Still stopped at stage 3: `Shaders/sparks.comp` comes next.

## Step 11 · The shader: step, keep, compact {think}

@job
`Source/Shaders/sparks.comp`, new: the whole compute shader. One invocation for each slot of the list read, then one
for each of the frame's 32 new sparks. Each [[moves]] its spark, or makes a new one, and decides whether it is kept; then
the subgroup compacts: a ballot, each kept spark's place in its subgroup, one [[atomic]] add a subgroup on the written
list's count, its result shared, and every kept spark written at its subgroup's base plus its place. In C++: the struct
`Step` (the frame's index and the seed, pushed), the subgroup size kept from Step 9, and the step `"compute pipeline"`,
which counts the groups, logs them, and builds the pipeline with the set layout and a push range of 8 bytes.

@idea
1. **Every slot, every frame.** The count of the list read is on the GPU; the CPU could know it only by waiting for the
   frame before to finish and reading it back. So the dispatch covers all 4096 slots, then the 32 new sparks: 4128
   invocations, 65 groups of 64 (`DispatchFor`, [Lesson 55](lesson:55#step-9), Step 9). Invocation i below the count
   [[moves]] spark i; invocation 4096 + k makes new spark k; the rest keep nothing, and still take the ballot.
2. **A spark's frame, in whole numbers.** One frame older; gravity adds 4 to its velocity's y; its position adds its
   velocity. It is kept while its age is below its life and its y above the floor, 480 × 16. Every number is an
   integer, so every GPU, and the CPU's model of Step 6, [[moves]] it the same.
3. **A new spark from its number.** New spark k of frame f is number 32 f + k: the same sparks every run, whatever
   order anything ran in. A hash of the number, lowbias32, gives its velocity and its life, as the README says.
4. **The compaction: Step 5, in order.** `subgroupBallot(keep)`, taken by every invocation, before any `if`
   ([Lesson 62](lesson:62#step-3), Step 3: a subgroup operation counts only the invocations that reach it);
   `subgroupBallotExclusiveBitCount` of the mask is the spark's place in its subgroup, `subgroupBallotBitCount` the
   subgroup's total; inside `if (subgroupElect())`, one `atomicAdd` of the total on the written list's count, whose
   result is the base; `subgroupBroadcastFirst` of the base, outside the `if`, gives the elected invocation's base to
   all. A kept spark at base + place below 4096 is written there.
5. **The pipeline.** `ComputePipelineBuilder` with the shader, the set layout of Step 10 and a push range for the
   compute stage of the size of `Step`, 8 bytes: two `uint`s, the frame and the seed ([Lesson 21](lesson:21#step-20),
   Step 20, `AddPushConstantRange`). The log line says how many [[atomic]] adds a frame makes at most: one a subgroup.

@figure dispatch

@plan
1. `sparks.comp`: GLSL version 450, the extension `GL_KHR_shader_subgroup_ballot`, required; local size 64. A struct
   `Spark` as in C++, with `ivec2`s and `uint`s. Set 0, binding 0: a `readonly` std430 buffer `ReadList` of a `count`,
   three unused `uint`s and an unsized array of `Spark`, named `read`; binding 1: the same, not `readonly`, named
   `written`. A push-constant block `Step` of two `uint`s, `frame` and `seed`, named `step`.
2. Constants: `kCapacity` 4096, `kSpawn` 32, `kGravity` 4, `kFountain` the pixel (256, 448) times 16, `kFloor` 480
   times 16. A function `Hash`, lowbias32, and `Spawn`, given a number: a spark at the fountain with the README's
   velocity and life, age 0.
3. `main`: i is the global invocation [[id]]'s x. If i is below the smaller of `read.count` and `kCapacity`: the spark
   at i, its age plus 1, its velocity's y plus `kGravity`, its position plus its velocity; kept while its age is below
   its life and its y below `kFloor`. Else if i is at least `kCapacity` and below `kCapacity` plus `kSpawn`: `Spawn()`
   of `step.frame` times `kSpawn` plus i less `kCapacity`, kept.
4. The compaction: `subgroupBallot()` of kept; the place, `subgroupBallotExclusiveBitCount()` of it; the total,
   `subgroupBallotBitCount()`; the base 0, and if `subgroupElect()`, the base is `atomicAdd()` of the total on
   `written.count`; then the base is `subgroupBroadcastFirst()` of the base. If kept and the base plus the place is below
   `kCapacity`, write the spark there.
5. `Sparks.hpp`: a public struct `Step`, two `uint32_t`s, `frame` and `seed`; private `MakeComputePipeline`; members
   `subgroupSize_`, `compute_` (an `std::optional` of `Pipelines::Pipeline`) and `groups_`, a `Pipelines::DispatchSize`.
6. `Sparks.cpp`: `kSpawn`, 32, and `kGroup`, 64. `CheckSubgroups` keeps the size in `subgroupSize_`. `Setup`: after
   `"sets"`, `"compute pipeline"`.
7. `MakeComputePipeline`: `groups_` is `DispatchFor()` of `kCapacity` plus `kSpawn`, 1, 1, for `kGroup`, 1, 1; log
   the groups, and the subgroups, the groups times `kGroup` over `subgroupSize_`. Return `ComputePipelineBuilder` with
   `SetShader()` of `ShaderPath()` of `"Shaders/sparks.comp"`, `AddDescriptorSetLayout()`, `AddPushConstantRange()` of
   `VK_SHADER_STAGE_COMPUTE_BIT`, 0, the size of `Step`; built, moved into `compute_`.

@rules
== The shader's frame
the file `Source/Shaders/sparks.comp`, the extension `GL_KHR_shader_subgroup_ballot`, `: require` | the spec's `shader` line names it for stage 3; the ballot, its counts and `subgroupBroadcastFirst` are this extension's (with only `GL_KHR_shader_subgroup_basic` named, the compiler refuses `subgroupBroadcastFirst`: "required extension not requested: GL_KHR_shader_subgroup_ballot"); `subgroupElect` belongs to the basic extension (Lesson 62, Step 3), and compiles with only the ballot's extension named, as in Lesson 63's mosaic shader.
local size 64; set 0, binding 0 the list read, `readonly`, binding 1 the list written; `Spark` as in C++ | the groups of Step 11's C++ are counted for 64; the bindings are Step 10's sets.
the push block: `frame`, then `seed`, two `uint`s | the C++ `Step`, 8 bytes, pushed by Step 12.
== The sparks
an old spark only for i below the smaller of the count read and 4096 | past the count, nothing was written: those slots hold the fill's zeros (Step 12); the smaller of the two keeps i inside the array, whatever the count says.
age + 1, velocity's y + 4, position + velocity, kept while age < life and y < 480 × 16 | the README's numbers: the checks expect 2577 sparks after frame 119, worked out by the CPU from them (Step 6). Measured: with the dead kept, slot 2577 holds a spark too, and sparks that should be gone add their light round (320, 288) (Step 7, run a08).
new spark k of frame f: number 32 f + k, from `lowbias32(n ^ (seed × 0x9e3779b9))` | the README's: the same sparks in every run, at any subgroup size.
== The compaction
`subgroupBallot(keep)` taken by every invocation, kept or not, before any `if` | Lesson 62, Step 3. Stage 3's "The survivors are counted with a ballot" looks for `OpGroupNonUniformBallot`: with an [[atomic]] add of 1 for each kept spark instead, a right compaction but one add a spark, stage 3 stops on both ballot checks (run a05; with this one left out of the spec, it still stops on the next, run a05, picture).
the place: `subgroupBallotExclusiveBitCount`; the total: `subgroupBallotBitCount` | Step 5. Measured: with the inclusive count, every kept spark sits one place late: slot 0 stays empty, and the list ends short of slot 2576 (run a01): each frame, the spark written past the count is not read again. Stage 3's "Each survivor's place in its subgroup is a count of the ballot's bits" looks for `OpGroupNonUniformBallotBitCount`: with `bitCount` of the mask's first 32 bits instead, stage 3 stops (run a06); the picture passes here, where a subgroup is 8 wide, and would not where one is wider than 32 (run a06, picture).
one `atomicAdd` of the total, inside `if (subgroupElect())` | one run of places a subgroup. Made by every invocation, each adds the whole total, and each gets a run of its own, mostly unused: the list is full of gaps. Measured: slot 2576 is empty (run a03). Stage 3's "Each subgroup takes its places with one atomic add" looks for `OpAtomicIAdd`: with each subgroup writing from its own first invocation's index instead, stage 3 stops (run a07).
`subgroupBroadcastFirst(base)`, outside the `if` | the add's result is the elected invocation's alone. Without the broadcast, every other kept spark of a subgroup writes from slot 0, over the list's start, and the runs the adds handed out stay empty. Measured: slot 2576 is empty, and the spark at (320, 288) is lost (run a02).
written only below 4096 | the array has 4096 sparks. No frame has more than 3552 (Step 6): checked only by reading it.
== The pipeline
the groups: `DispatchFor` of 4096 + 32 for 64: 65 | every slot and every new spark has an invocation; the last group's 32 left over keep nothing.
a push range of the size of `Step`, 8 bytes, for the compute stage | the shader reads both words.

@checks

@hint
`ComputePipelineBuilder` is in `Pipelines/GraphicsPipelineBuilder.hpp`, `Pipeline` in `Pipelines/Pipeline.hpp`,
`DispatchFor` and `DispatchSize` in `Pipelines/Compute.hpp`. `subgroupBallot` returns a `uvec4`, which the two counts take. `atomicAdd(written.count, total)` returns the count
before the add. Declare the base before the `if`, give it its value inside, and broadcast it after: every invocation
must reach `subgroupBroadcastFirst`. The trap: a spark written at its place alone, without the base, lands on another
subgroup's.

@pseudo
#version 450, GL_KHR_shader_subgroup_ballot : require; local size x 64
struct Spark { ivec2 position, velocity; uint age, life, unused0, unused1; }
binding 0: readonly buffer ReadList { uint count; uint unused[3];
                                      Spark spark[]; } read
binding 1: buffer WrittenList { the same } written
push constants: Step { uint frame; uint seed; } step

main:
    i = global id .x; keep = false
    if i < min(read.count, kCapacity):
        s = read.spark[i]; s.age += 1; s.velocity.y += kGravity
        s.position += s.velocity
        keep = s.age < s.life and s.position.y < kFloor
    else if kCapacity <= i < kCapacity + kSpawn:
        s = Spawn(step.frame * kSpawn + (i - kCapacity)); keep = true
    mask = subgroupBallot(keep)
    slot = subgroupBallotExclusiveBitCount(mask)
    total = subgroupBallotBitCount(mask)
    base = 0; if subgroupElect(): base = atomicAdd(written.count, total)
    base = subgroupBroadcastFirst(base)
    if keep and base + slot < kCapacity: written.spark[base + slot] = s

MakeComputePipeline:
    groups_ = DispatchFor((kCapacity + kSpawn, 1, 1), (kGroup, 1, 1)); log
    return ComputePipelineBuilder:
        SetShader(ShaderPath("Shaders/sparks.comp")),
        AddDescriptorSetLayout(setLayout_),
        AddPushConstantRange(COMPUTE, 0, sizeof(Step))
        .Build(Device()).MoveInto(compute_)

@mine

@seen All five stages run now, and two of the six checks of the picture pass: the two that expect the sky, past the strip's end and at the spark's corner. The picture is the night sky alone: no frame dispatches the shader yet (Step 12), and nothing is drawn (Step 13).

## Step 12 · A frame: empty one list, compact into it {think}

@job
`Sparks.hpp` and `Sparks.cpp`: the option `--seed` (64), and the compaction in each frame, before the rendering of
Step 9. The frame's two lists from the ring: it reads `SlotFor(frame)` and writes `SlotFor(frame + 1)`. A barrier
orders the frame before's use of the lists before this frame's; the written list is emptied; a barrier orders that
before the compute shader; then the pipeline is bound, with the set of the list read, the frame's `Step` is pushed, and
the groups are dispatched.

@idea
1. **The ring, each frame.** `SlotFor` of the frame's `Index()` is the list read, `SlotFor` of the index plus 1 the
   list written (Step 10). The set bound is the one of the list read: it has both.
2. **An empty list to compact into.** The written list holds what it held two frames ago: its count, which the [[atomic]]
   adds would go on from, and sparks in the slots below that count, the fill's zeros past it. `vkCmdFillBuffer` with 0 empties it: count 0, and every slot's
   `life` 0, which Step 13's strip reads as "nothing written here".
3. **Barriers, inside the frame.** The fill writes the buffer with a transfer; the compute shader then reads and adds to
   it. Nothing orders a later command after an earlier one's writes but a barrier: `RecordMemoryBarrier`
   ([Lesson 26](lesson:26#step-25), Step 25) from the clear stage's transfer write to the compute shader's storage reads
   and writes.
4. **And between frames.** This frame's fill writes the list the frame before read, and this frame's compute shader
   reads the list the frame before wrote: a barrier at the frame's start, from the compute and vertex shaders to the
   fill and the compute shader, says so. The framework waits for each frame's fence before the next frame starts, so
   nothing here can see it missing (Step 7, run a12): checked only by reading it, as in Lesson 56.
5. **What the shader is pushed.** `Step`: the frame's index, so that new sparks are numbered from it, and the seed.
   `vkCmdPushConstants` copies the 8 bytes into the command buffer as it is recorded (Lesson 63, Step 13).

@figure frame_a

@plan
1. `Sparks.hpp`: a private member `seed_`, a `uint32_t`, 64.
2. The constructor: `AddOption()` of `"seed"`, a line of help, and `seed_`.
3. `ExecuteIteration`, after the begin: `read` is `ring_.SlotFor()` of the frame's `Index()`, `written` of the index
   plus 1.
4. `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and `VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT`,
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`, to `VK_PIPELINE_STAGE_2_CLEAR_BIT` and
   `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT`, `VK_ACCESS_2_TRANSFER_WRITE_BIT` and `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`.
5. `vkCmdFillBuffer()` of the written list's `Handle()`, 0, `VK_WHOLE_SIZE`, 0. Then `RecordMemoryBarrier()` from
   `VK_PIPELINE_STAGE_2_CLEAR_BIT`, `VK_ACCESS_2_TRANSFER_WRITE_BIT`, to `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT`,
   `VK_ACCESS_2_SHADER_STORAGE_READ_BIT` and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`.
6. `Bind()` the compute pipeline; `vkCmdBindDescriptorSets()` at `VK_PIPELINE_BIND_POINT_COMPUTE` with its `Layout()`,
   set 0, the set of `read`; a `Step` of the frame's index and `seed_`, `vkCmdPushConstants()` for the compute stage,
   0, its size; `vkCmdDispatch()` with `groups_`.
7. The rendering of Step 9 follows, unchanged.

@rules
the list read: `SlotFor(frame)`; the list written: `SlotFor(frame + 1)` | Step 10's ring. With the list written taken as `SlotFor(frame)`, the frame empties the list it reads, and only its 32 new sparks are kept. Measured: the strip ends before slot 2576, and the spark at (320, 288) is not there (Step 7, run a09).
the written list emptied before the dispatch | the count starts at 0, and the strip's empty slots are life 0. Not emptied, the count goes on from what the list held two frames ago, and the frame's sparks are written after the old ones. Measured: slot 2577 holds a spark, and the spark at (320, 288) is not drawn (run a04).
a barrier from the fill to the compute shader | Measured: without it, stage 4 stops on a synchronisation hazard at the dispatch (run a18).
a barrier from the frame before's shaders to this frame's fill and compute shader | Measured: without it, every check passes (run a12): the framework's fence wait between frames hides it from the layer. Checked only by reading it.
the set of the list read, bound at the compute bind point; `Step` of the frame's index and the seed | the shader reads binding 0 and writes binding 1 of it; new sparks are numbered from the frame.
`--seed`, default 64 | the README's; the checks run with it.

@checks

@hint
`Sync::RecordMemoryBarrier` is in `Sync/Sync.hpp`. `frame.Index()` is a `uint64_t`: the push block's `frame` is a
`uint32_t`, so cast it. The order is the figure's, top to bottom.

@pseudo
after begin:
    read = ring_.SlotFor(frame.Index())
    written = ring_.SlotFor(frame.Index() + 1)
    RecordMemoryBarrier(cb, COMPUTE | VERTEX, STORAGE_WRITE,
                        CLEAR | COMPUTE, TRANSFER_WRITE | STORAGE_READ)
    vkCmdFillBuffer(cb, lists_[written], 0, WHOLE_SIZE, 0)
    RecordMemoryBarrier(cb, CLEAR, TRANSFER_WRITE,
                        COMPUTE, STORAGE_READ | STORAGE_WRITE)
    compute_.Bind(cb); bind set_[read] at COMPUTE
    step = { frame.Index(), seed_ }; vkCmdPushConstants(cb, ..., 8, &step)
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z)
then the rendering, as at Step 9

@mine

@seen The same two of six: the compaction runs every frame now, and fills the lists, but nothing draws them yet: the picture is still the sky (Step 13).

## Step 13 · The strip: the list, a pixel a slot {think}

@job
Two shaders and a graphics pipeline, and the draw. `Source/Shaders/sparks.vert`, in a first form: a point list, with
no vertex input, 8192 vertices; vertex 4096 + t is slot t of the list the frame wrote, a point of size 1 at its pixel
of the strip along the bottom, white if a spark is there and t is below the count, red if a spark is there at or past
the count, not drawn if no spark was written there. Vertices below 4096 draw nothing yet. `Source/Shaders/sparks.frag`:
each point's colour. `"draw pipeline"` builds them: a point list, the target's format, added (`Additive`), the set
layout, and the target's size pushed to the vertex stage. Each frame, a barrier from the compute shader's writes to the
vertex shader's reads; inside the rendering, the pipeline, the viewport and scissor, the set, the size, and one draw.

@idea
1. **A point for each vertex.** With the point list topology every vertex is a primitive of its own, drawn as a square
   of side `gl_PointSize` around it, and a point list's vertex shader must write `gl_PointSize`
   ([Lesson 23](lesson:23#step-1), Step 1, `VUID-VkGraphicsPipelineCreateInfo-topology-08773`). No vertex buffer: the
   vertex's index, `gl_VertexIndex`, says what it is.
2. **A point at a pixel's middle.** The middle of pixel (x, y) is (x + 0.5, y + 0.5); over the target's size, times 2,
   less 1, it is in clip coordinates, and the viewport (the whole target, `SetViewportAndScissor`) takes it back to the
   middle of that pixel. Of size 1, a point there covers that pixel alone.
3. **A point that draws nothing.** A vertex with nothing to show is put at (-2, -2), outside the clip volume. Measured,
   such a point draws nothing here: the CPU's picture, which draws none, equals the capture (Step 6).
4. **The strip.** Slot t of 4096 is pixel (t % W, H - rows + t / W), W pixels a row, as many rows as 4096 slots need:
   8 at 512. A slot holds a spark when its `life` is not 0 (Step 12 emptied the list). White below the count, red past
   it: a list with a gap shows a hole in the white, a spark written past the count a red pixel.
5. **Added, in any order.** The points are added onto the target (`AddColorAttachment` with `BlendMode::Additive`,
   [Lesson 21](lesson:21#step-15), Step 15): the list's order is the GPU's (Step 5), and a sum does not depend on it.
   White added to the sky is white, as each channel stops at 255.
6. **The draw reads what the compute shader wrote.** A barrier from the compute shader's storage writes to the vertex
   shader's storage reads, between the dispatch and the rendering. The set bound at the graphics bind point is the
   frame's: its binding 1 is the list written.

@plan
1. `sparks.vert`: GLSL version 450. The struct `Spark` as in the compute shader; set 0, binding 1: a `readonly` std430
   buffer of the `count`, three unused `uint`s and the sparks, named `list`. A push-constant block `Target` of one
   `vec2`, `size`, named `target`. Output 0: a `vec3` `colour`. `kCapacity`, 4096.
2. A function `Place`, given a pixel and a size: `gl_Position` is the pixel plus 0.5, over `target.size`, times 2, less
   1, with z 0 and w 1; `gl_PointSize` is the size. A function `Nothing`: `gl_Position` (-2, -2, 0, 1), size 1, colour
   black.
3. `main`: i is `gl_VertexIndex` as a `uint`. Below `kCapacity`: `Nothing()`, return. Otherwise t is i less
   `kCapacity`; if slot t's `life` is 0, `Nothing()` and return. W is the target's width as a `uint`; `Place()` at
   column t modulo W, row the height less the rows (`kCapacity` plus W less 1, over W) plus t over W; size 1. The colour
   white if t is below `list.count`, else red.
4. `sparks.frag`: input 0 the colour; output 0, `result`: the colour, alpha 1.
5. `Sparks.hpp`: private `MakeDrawPipeline`; member `draw_`, an `std::optional` of `Pipelines::Pipeline`.
6. `Setup`: after `"compute pipeline"`, `"draw pipeline"`: `GraphicsPipelineBuilder` with `AddShader()` of each file's
   `ShaderPath()`, `SetTopology()` of `VK_PRIMITIVE_TOPOLOGY_POINT_LIST`, `AddColorAttachment()` of `TargetFormat()` and
   `Pipelines::BlendMode::Additive`, `AddDescriptorSetLayout()`, `AddPushConstantRange()` of
   `VK_SHADER_STAGE_VERTEX_BIT`, 0, the size of a `glm::vec2`; built, moved into `draw_`.
7. The frame: after the dispatch, `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT`,
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`, to `VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT`,
   `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`.
8. Inside the rendering: `Bind()` the draw pipeline; `SetViewportAndScissor()`; `vkCmdBindDescriptorSets()` at
   `VK_PIPELINE_BIND_POINT_GRAPHICS` with its `Layout()`, set 0, the set of `read`; the target's width and height as a
   `glm::vec2`, `vkCmdPushConstants()` for the vertex stage; `vkCmdDraw()` of 2 times `kCapacity` vertices, 1 instance.

@rules
a point list; `gl_PointSize` written by every vertex | Lesson 23, Step 1. Measured: with no `gl_PointSize`, stage 4 stops: at `vkCreateGraphicsPipelines` validation layer 1.4.357 reports "PointSize is not written to, but Pipeline topology is set to VK_PRIMITIVE_TOPOLOGY_POINT_LIST" (Step 7, run a14: the framework's messenger lets the call go on, so the pipeline is still made, and the run fails at its end, "The validation layer reported 1 error(s)"), the rule of Lesson 23, Step 1 (`VUID-VkGraphicsPipelineCreateInfo-topology-08773`). Left at the builder's triangle list, every three vertices are a triangle, and four checks fail (run a17).
the point at the middle of its pixel: (pixel + 0.5) / size × 2 − 1 | every check's pixel was worked out on the CPU from that (Step 6).
slot t at (t % W, H − rows + t / W), drawn when its `life` is not 0: white below the count, red at or past it | the README's strip; three checks read it: slot 0 at (0, 504), slot 2576 at (16, 509), slot 2577 at (17, 509).
blending `Additive`, onto the target's format | the list's order is not promised (Step 5): with the points added, the picture is the same in any order, and equals the CPU's at every pixel (Step 6).
a barrier from the compute shader's storage writes to the vertex shader's storage reads | Measured: without it, stage 4 stops on a synchronisation hazard at the draw (run a19).
the set of the list read, bound at the graphics bind point; the draw of 8192 vertices | binding 1 of that set is the list the frame wrote; the compute shader's binding does not carry over to the graphics bind point.

@checks

@hint
`GraphicsPipelineBuilder` and `BlendMode` are in `Pipelines/GraphicsPipelineBuilder.hpp`, `glm::vec2` in
`glm/glm.hpp`. `gl_VertexIndex` is an `int`. The strip's row is a float in `Place`'s pixel: the whole numbers, made
floats, then the 0.5.

@pseudo
sparks.vert:
    binding 1: readonly buffer WrittenList { uint count; uint unused[3];
                                             Spark spark[]; } list
    push constants: Target { vec2 size; } target; out vec3 colour
    Place(pixel, size): gl_Position = ((pixel + 0.5) / size * 2 - 1, 0, 1)
                        gl_PointSize = size
    Nothing(): gl_Position = (-2, -2, 0, 1); gl_PointSize = 1; colour = 0
    main: i = gl_VertexIndex
        if i < kCapacity: Nothing(); return            (Step 14: the sparks)
        t = i - kCapacity; if list.spark[t].life == 0: Nothing(); return
        W = width; rows = (kCapacity + W - 1) / W
        Place((t % W, height - rows + t / W), 1)
        colour = t < list.count ? white : red
sparks.frag: result = (colour, 1)
the frame, after the dispatch: RecordMemoryBarrier(cb, COMPUTE,
        STORAGE_WRITE, VERTEX_SHADER, STORAGE_READ)
    in the rendering: draw_.Bind(cb); SetViewportAndScissor(cb)
        bind set_[read] at GRAPHICS; push (width, height) for VERTEX
        vkCmdDraw(cb, 2 * kCapacity, 1, 0, 0)

@mine

@seen Four of six: the strip is drawn, white from slot 0 to slot 2576 along the bottom, 2577 sparks with no gap and nothing past the count. The two checks of the spark at (320, 288) wait for Step 14, which draws the sparks.

## Step 14 · The sparks, as round points {think}

@job
`sparks.vert` and `sparks.frag`, all of them: vertex i below 4096 is spark i of the list the frame wrote, drawn if i is
below the count: a point 5 pixels across at its pixel, coloured by its age, one of eight colours from hot to cold. The
fragment shader leaves out the corners of a spark's square, so that each spark is round; the strip's pixels stay whole.

@idea
1. **The spark's pixel.** Its position over 16, rounded down: a shift right by 4, which for an `ivec2` keeps the sign
   and rounds down, as the CPU's model does.
2. **Size 5, at a pixel's middle.** A point covers the pixels whose middles are inside its square (Lesson 23, Step 1);
   whether a middle exactly on the edge is covered, the specification leaves to the GPU. An odd size at a pixel's middle
   puts the edges halfway between pixels: 5 by 5 pixels, the same on every GPU.
3. **Round.** `gl_PointCoord` says where in its square a fragment is, 0 to 1 each way ([Lesson 23](lesson:23#step-2),
   Step 2), and a fragment shader that discards where `length(gl_PointCoord - 0.5) > 0.5` draws a disc: of the 25
   pixels, the four corners go (the figure).
4. **Only the sparks.** The strip's points are size 1, their one pixel at `gl_PointCoord` (0.5, 0.5), which is never
   discarded; still, the vertex shader says which points are discs, with a `flat` output, so that the rule is the
   sparks' alone.
5. **Hot to cold.** The colour is entry `min(age × 8 / life, 7)` of eight, in whole numbers: the eighth of its life the
   spark is in. Each entry is written as 8-bit values over 255, so the target gets those values, and the sums where
   sparks overlap are whole numbers that stop at 255: exactly, on the course's GPU (Step 6). Vulkan asks a GPU to round
   a colour to the nearest 8-bit value, but only as a "should" (Vulkan-Docs 1.4.357, the fundamentals chapter), so
   another GPU may be one off; the spark's checks allow 1.

@figure disc

@plan
1. `sparks.vert`: output 1, a `flat` `uint` `disc`. Constants `kSpark`, 5.0, and `kAge`, eight `vec3`s, the README's
   colours as 8-bit values. `Nothing` also sets `disc` to 0.
2. In place of Step 13's `Nothing()` for i below `kCapacity`: if i is at least the smaller of `list.count` and
   `kCapacity`, `Nothing()` and return; otherwise the spark at i, `Place()` at its position shifted right by 4, as a
   `vec2`, size `kSpark`; the colour, entry `min()` of age times 8 over life, and 7, of `kAge`, over 255.0; `disc` 1;
   return.
3. The strip's points: `disc` 0.
4. `sparks.frag`: input 1, the `flat` `uint` `disc`. Before the colour: if `disc` is not 0 and `length()` of
   `gl_PointCoord` less 0.5 is more than 0.5, `discard`.

@rules
a spark drawn only for i below the count | slots past it hold nothing this frame (Step 12 emptied them).
the pixel: the position shifted right by 4; the point there, size 5 | the checks read the spark at (320, 288) and the pixel 2 to its right, (322, 288). Measured: at size 1, the second check fails (Step 7, run a13). Size 5 needs `largePoints`, which Step 9 asked for.
`discard` where `length(gl_PointCoord - 0.5) > 0.5`, for a spark only | (322, 290) is a corner of the spark's square: (0.9, 0.9), 0.57 from the middle. Measured: without the `discard`, it is lit and that check fails (run a15).
the colour: entry `min(age × 8 / life, 7)` of the README's eight, as 8-bit values over 255 | the spark at (320, 288) is 28 frames old of 111: entry 2, (250, 160, 60), on the sky (11, 14, 26) is (255, 174, 86), red stopping at 255.

@checks

@hint
`s.position >> 4` works on an `ivec2`; `vec2()` of it is the pixel. Integer division: `s.age * 8u / s.life`. A `flat`
output is declared `layout(location = 1) flat out uint disc;`, and the same with `in` in the fragment shader.

@pseudo
sparks.vert, added: layout(location = 1) flat out uint disc
    kSpark = 5.0; kAge[8] = the README's eight colours, as 8-bit values
    Nothing(): ... disc = 0
    main, in place of Step 13's first line:
        if i < kCapacity:
            if i >= min(list.count, kCapacity): Nothing(); return
            s = list.spark[i]; Place(vec2(s.position >> 4), kSpark)
            colour = kAge[min(s.age * 8 / s.life, 7)] / 255.0; disc = 1
            return
        the strip as before, with disc = 0
sparks.frag: flat in uint disc
    if disc != 0 and length(gl_PointCoord - 0.5) > 0.5: discard
    result = (colour, 1)

@mine

@seen Every check passes: the fountain of frame 119, hot white sparks rising from the middle, cooling to orange and dark red as they fall, glowing where they overlap, and the list of 2577 along the bottom.

## Step 15 · App B: the app, and the keys {think}

@job
App B's three C++ files, in a first form that runs: `main.cpp`, `Bars.hpp`, `Bars.cpp`, the class `Apps::Bars`.
`Setup` makes the device and asks the GPU whether its subgroups can take a ballot, as App A does, logging the size and
how many subgroups the group of 256 holds; then makes the 256 keys, the bars' heights, from the seed. The option
`--seed` (64). Each frame, for now, clears the target to the grey of "not checked", `4C566A`, and leaves it in the
layout the framework expects.

@idea
1. **The same shape as App A.** One line of `main`, a class derived from `App`, `Setup` as `RunSteps` with the device
   first, a frame that is one command buffer and one `Submit` (Step 9). The device needs `ComputeOperations()`; App B
   draws nothing with a graphics pipeline, so no other feature.
2. **Keys that are the same every run.** `Common::CpuRandom` of the seed: `Below(256)` 256 times, a height from 0 to
   255 for each place. The same seed gives the same numbers on every machine and compiler (the header says why), so the
   checks of seed 64 can name the keys they expect: 1 to 253 here, 126 of them even (Step 6).
3. **A frame that runs.** Until the picture is drawn (Step 17), the target is cleared: `UNDEFINED` to
   `TRANSFER_DST_OPTIMAL`, `vkCmdClearColorImage` to `4C566A`, then `FinalLayout()`, as Lesson 56's `Life` begins. The
   grey is the verdict's colour before any check (Step 20).

@plan
1. `main.cpp`, `Bars.hpp` and `Bars.cpp` as App A's at Step 9, named `Bars`: the constructor passes `"Bars"` and a
   brief, and declares `AddOption()` of `"seed"` for `seed_`, a `uint32_t`, 64. `Setup` has the steps `"device"` (with
   `ComputeOperations()` only), `"subgroups"` (`CheckSubgroups()`) and `"keys"` (`MakeKeys()`).
2. In the unnamed namespace: `kBars`, 256, and `kNotChecked`, `0x4C566A`.
3. `CheckSubgroups`: as App A's, refusing unless `SubgroupOp::Basic` and `SubgroupOp::Ballot`; the log line names the
   size and `kBars` over it.
4. `Bars.hpp`: private `CheckSubgroups` and `MakeKeys`; members `seed_` and `keys_`, an `std::vector` of `uint32_t`.
5. `MakeKeys`: a `Common::CpuRandom` of `seed_`; `keys_` resized to `kBars`; each key `Below()` 256, in turn; `Ok()`.
6. `ExecuteIteration`: begin; move the target from `VK_IMAGE_LAYOUT_UNDEFINED` to
   `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; `vkCmdClearColorImage()` to `Colour::FromHex()` of `kNotChecked`, over its one
   level and layer; move it to `FinalLayout()`; end; return what `Submit` returns.

@rules
the class `Apps::Bars` in `Source/Bars.hpp` and `Source/Bars.cpp` | the README's names; `RunApps` builds every `.cpp` of `Source/`.
refused unless the subgroups have basic and ballot operations | each pass counts with a ballot (Step 18). The course's GPU has every operation: checked only by reading it.
the keys: `CpuRandom(seed).Below(256)`, place 0 first, seed 64 | every check of the picture was worked out from these keys (Step 6).
the target cleared, then `FinalLayout()`, one `Submit` | Lesson 56's frame, for the same reasons; the grey is "not checked".

@checks Stage 3 first looks for `Source/Shaders/bars.comp`, which Step 17 writes.

@hint
App A's Step 9 files are the shape, without `largePoints`. `CpuRandom` is in `Common/CpuRandom.hpp`, `Colour` in
`Common/Colour.hpp`; `AsClearColor()` makes a colour a `VkClearColorValue`.

@pseudo
Setup: RunSteps("Setup", { "device": ComputeOperations(), CreateDevice,
                           "subgroups": CheckSubgroups(),
                           "keys": MakeKeys() })
MakeKeys: random = CpuRandom(seed_); keys_.resize(256)
          for each key: key = random.Below(256)
ExecuteIteration(frame): begin; target UNDEFINED -> TRANSFER_DST
    vkCmdClearColorImage(cb, target, ..., FromHex(kNotChecked), all of it)
    target -> FinalLayout(); end; return Submit(cb)

@mine

@seen Stopped at stage 3: the spec names `Shaders/bars.comp`, which Step 17 writes.

## Step 16 · The buffers, the picture, and the pipeline {think}

@job
`Bars.hpp` and `Bars.cpp`: two more steps of `Setup`. `"resources"`: the keys in a host-visible storage buffer; the
sorted buffer, 256 pairs of `uint`s, host-cached, for the CPU to read at Step 20; the picture, 512 by 468,
`R8G8B8A8_UNORM`, storage and transfer source; a target smaller than the picture is refused with `InvalidArgument`.
`"pipeline"`: asks whether one group of 256 may be dispatched, refusing with `NotSupported` if not; then a set layout of
two storage buffers and a storage image, a set written with the three, and the compute pipeline of
`Shaders/bars.comp`. Failures come back as they were.

@idea
1. **One group of 256.** A group's invocations share memory and wait for each other at a [[barrier]]; a sort of 256
   keys in shared memory needs them all in one group. Core Vulkan promises 128 invocations a group, Vulkan 1.4 256, and
   the framework accepts a Vulkan 1.3 device ([Lesson 55](lesson:55#step-5), Step 5). Whether this one allows 256,
   `ValidateDispatch` says ([Lesson 55](lesson:55#step-11), Step 11), from the limits `QueryComputeLimits` reads (Step
   10 there). The course's GPU allows 1024 (`renders/limits.out`, written by `renders/limits.sh`).
2. **The buffers.** The keys go up once, `HostBuffer` ([Lesson 15](lesson:15#step-19), Step 19). The sorted buffer is
   for the CPU to read: `MemoryUsage::HostCached`, as [Lesson 53](lesson:53#step-2), Step 2 reads back.
3. **The picture: an image of the app's own.** The shader stores to it and a blit puts it on the target, as Lesson 63's
   mosaic (its Step 14): the target with `--window` has no storage usage ([Lesson 56](lesson:56#step-3), Step 3). Nine bands of 52
   rows (Step 6): 512 by 468.
4. **One set, made once.** Binding 0 the keys, binding 1 the sorted buffer, binding 2 the picture's view in `GENERAL`,
   the layout a storage image is written in: Lesson 56's `Life` made its sets the same way.

@plan
1. `Bars.hpp`: private `MakeResources` and `MakePipeline`; members `keyBuffer_` and `sorted_` (`std::optional` of
   `Resources::Buffer`), `picture_` (of `Resources::Image`), `setLayout_`, `sets_`, `set_` and `pipeline_`, as App A's.
2. `Bars.cpp`: `kBands`, 9; `kBand`, 52; `kPictureW`, 2 times `kBars`; `kPictureH`, `kBands` times `kBand`. `Setup`:
   after `"keys"`, `"resources"` and `"pipeline"`.
3. `MakeResources`: if the target is narrower than `kPictureW` or shorter than `kPictureH`, return `Failed` with
   `ErrorCode::InvalidArgument` and a sentence. `HostBuffer()` of `keys_`, `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`, into
   `keyBuffer_`. A `BufferBuilder` of 256 times 2 `uint32_t`s, `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT`,
   `MemoryUsage::HostCached`, into `sorted_`. An `ImageBuilder` of `kPictureW` by `kPictureH`,
   `VK_FORMAT_R8G8B8A8_UNORM`, `VK_IMAGE_USAGE_STORAGE_BIT` and `VK_IMAGE_USAGE_TRANSFER_SRC_BIT`, into `picture_`.
4. `MakePipeline`: `ValidateDispatch()` of one group for a local size of `kBars`, 1, 1, with `QueryComputeLimits()` of
   the device's `PhysicalHandle()`; a problem is returned as `ErrorCode::NotSupported`. A set layout: bindings 0 and 1
   storage buffers, 2 a storage image, all compute; an allocator of one set, two buffers and one image; the set, written:
   the keys, the sorted buffer, the picture's `View()` in `VK_IMAGE_LAYOUT_GENERAL`.
5. Return the `ComputePipelineBuilder` of `ShaderPath()` of `"Shaders/bars.comp"` and the set layout, moved into
   `pipeline_`.

@rules
one group of 256, refused where `ValidateDispatch` finds a problem | a Vulkan 1.3 device need take only 128 in a group (Lesson 55, Step 5); the course's takes 1024. Checked only by reading it.
the picture 512 × 468, `R8G8B8A8_UNORM`, storage and transfer source; a smaller target refused | the shader stores to it, `rgba8` (Step 17); the blit reads it; the checks read it at (0, 22) on the target. The refusal of a smaller target is checked only by reading it: every run here is 512 by 512.
the sorted buffer `HostCached`, the keys a `HostBuffer` | the CPU reads one (Step 20), writes the other once.
bindings 0, 1 and 2 as the shader declares them, for the compute stage | a resource a shader declares must be in the set layout for its stage (`VUID-VkComputePipelineCreateInfo-layout-07988`).

@checks Nothing new: stage 3 still waits for `Shaders/bars.comp` (Step 17).

@hint
`ImageBuilder` is in `Resources/Image.hpp`, `HostBuffer` and `BufferBuilder` in `Resources/Buffer.hpp`;
`ValidateDispatch`, `QueryComputeLimits` and `DispatchSize` in `Pipelines/Compute.hpp`; `ComputePipelineBuilder` in
`Pipelines/GraphicsPipelineBuilder.hpp`. App A's `MakeSets` (Step 10) is the shape of the set, with one image more.

@pseudo
MakeResources:
    if TargetWidth() < 512 or TargetHeight() < 468:
        return Failed(InvalidArgument, "the target must be at least ...")
    keyBuffer_ = HostBuffer(keys_, STORAGE_BUFFER)
    sorted_ = BufferBuilder: 256 * 2 * 4 bytes, STORAGE_BUFFER, HostCached
    picture_ = ImageBuilder: 512 x 468, R8G8B8A8_UNORM,
               STORAGE | TRANSFER_SRC
MakePipeline:
    problems = ValidateDispatch((1, 1, 1), (256, 1, 1),
                                QueryComputeLimits(gpu))
    if problems: return Failed(NotSupported, the first problem)
    setLayout_ = 0: STORAGE_BUFFER, 1: STORAGE_BUFFER, 2: STORAGE_IMAGE
    sets_ = 1 set, 2 buffers, 1 image; set_ = sets_.Allocate(setLayout_)
    write 0: keys, 1: sorted, 2: picture view in GENERAL; Update
    return ComputePipelineBuilder:
        SetShader(ShaderPath("Shaders/bars.comp")),
        AddDescriptorSetLayout(setLayout_)
        .Build(Device()).MoveInto(pipeline_)

@mine

@seen Still stopped at stage 3: `Shaders/bars.comp` comes next.

## Step 17 · The bars as given, on the target {think}

@job
`Source/Shaders/bars.comp`, in a first form: one invocation a place; it puts its key and its place in shared memory,
paints its bar as given into band 0 of the picture, and writes it, unsorted, to the sorted buffer. And the frame: the
picture to `GENERAL`, the dispatch of one group, the picture to `TRANSFER_SRC_OPTIMAL`; then the target cleared to the
grey, as at Step 15, a barrier, and the picture blitted onto its middle.

@idea
1. **The place, Lesson 62's.** `gl_SubgroupID × gl_SubgroupSize + gl_SubgroupInvocationID`, the place Vulkan promises
   when the subgroups are full ([Lesson 62](lesson:62#step-2), Step 2): 256 is a multiple of every subgroup size up to
   128, so they are, on any GPU.
2. **The picture, band by band.** The shader paints every pixel of every band it draws, so nothing needs clearing.
3. **A bar's colour and height.** Red is the key itself, green `255 - |2 key - 255|`, blue `255 - key`: blue for 0,
   green in the middle, red for 255, all whole numbers over 255, so the checks know each byte (on the course's GPU,
   exactly, Step 6; Vulkan's rounding to the nearest 8-bit value is a "should", Step 14). Its height,
   `4 + key × 44 / 255` pixels, in whole numbers, standing on row 47 of its band. Under it, two rows of the place it
   came from, as a grey.
4. **Two writes to the target.** The clear and the blit both write it; a barrier from the clear's transfer write to the
   blit's makes the second come after the first, as in Lesson 56's `Life`.

@figure bands

@plan
1. `bars.comp`: GLSL version 450, `GL_KHR_shader_subgroup_ballot` required, local size 256. Binding 0: `readonly`
   std430 `Keys` of 256 `uint`s, `keys`; binding 1: `writeonly` `Sorted` of 256 `uvec2`s, `sorted`; binding 2: the
   picture, `rgba8`, `writeonly`, `image2D`. Shared: `keyAt` and `fromAt`, 256 `uint`s each.
2. `kBand`, 52, and `kBackground`, (18, 20, 28) over 255. `Colour()` of a key, as the idea says. `Paint()`, given a
   band, a place, a key and a place it came from: for both columns and every row of the band, the bar's colour on rows
   0 to 47 from 48 less the height, the grey on rows 48 and 49, else the background; `imageStore()` each.
3. `main`: the place; `keyAt` and `fromAt` at the place: its key and the place; `Paint()` of band 0; the sorted entry at
   the place: the key and the place from shared memory.
4. The frame, after the begin: the picture `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_GENERAL`; `Bind()`; the set
   at `VK_PIPELINE_BIND_POINT_COMPUTE`; `vkCmdDispatch()` of 1, 1, 1; the picture to
   `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`.
5. After the clear: `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_CLEAR_BIT`, `VK_ACCESS_2_TRANSFER_WRITE_BIT`, to
   `VK_PIPELINE_STAGE_2_BLIT_BIT`, `VK_ACCESS_2_TRANSFER_WRITE_BIT`; one `VkImageBlit` of the whole picture onto the
   target's middle; `vkCmdBlitImage()` with `VK_FILTER_NEAREST`.

@rules
the place: `gl_SubgroupID × gl_SubgroupSize + gl_SubgroupInvocationID` | Lesson 62, Step 2: the place Vulkan promises with full subgroups. Measured: from `gl_LocalInvocationIndex`, every check passes at subgroups of 8 and of 4 (Step 7, run b12): the two agree on this GPU, which Vulkan does not promise.
local size 256; the bindings as Step 16's set | one invocation a place, one group; the set layout of Step 16.
a bar: columns 2i and 2i + 1; `4 + key × 44 / 255` pixels on row 47; colour `(key, 255 − |2 key − 255|, 255 − key)`; the grey of where it came from on rows 48 and 49 | the README's picture; every check's byte was worked out from it (Step 6).
the picture `UNDEFINED` to `GENERAL` before the dispatch, `GENERAL` to `TRANSFER_SRC_OPTIMAL` after | the layout each user expects, and the second move waits for the shader's stores (Lesson 56's frames).
a barrier from the clear to the blit | both write the target: the second must come after the first (Lesson 56's `Life`).

@checks Stage 3 runs now, and stops: the ballot and the [[barriers]] come at Step 18.

@hint
The blit is Lesson 63's App A's (its Step 14), with a destination offset: `(width − 512) / 2` and `(height − 468) / 2`, 0 and 22 at
512 by 512. `abs()` of an `int` is GLSL's. The trap: the sorted entry must be written by every invocation, at its own
place.

@pseudo
bars.comp:
    shared uint keyAt[256], fromAt[256]
    Colour(key) = (key, 255 - abs(2 * key - 255), 255 - key) / 255
    Paint(band, place, key, from):
        height = 4 + key * 44 / 255
        for x in 0, 1; for y in 0 .. 51:
            c = background
            if 48 - height <= y < 48: c = Colour(key)
            else if y == 48 or y == 49: c = grey of from / 255
            imageStore(picture, (2 * place + x, band * 52 + y), (c, 1))
    main: place = gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID
        keyAt[place] = keys.key[place]; fromAt[place] = place
        Paint(0, place, keys.key[place], place)
        sorted.bar[place] = (keyAt[place], fromAt[place])
frame: picture UNDEFINED -> GENERAL; bind; dispatch(1, 1, 1)
    picture -> TRANSFER_SRC; target cleared as before; barrier CLEAR -> BLIT
    blit the picture onto the target at ((w - 512) / 2, (h - 468) / 2)

@mine

@seen Stopped at stage 3: the shader has no ballot and no [[barrier]] yet, which Step 18 brings. The picture is checked once stage 3 passes.

## Step 18 · One pass {think}

@job
`bars.comp`: a loop of passes, for now one, by bit 0: Step 1's stable split. Each invocation reads the key at its place
and where it came from; a ballot of "my bit is 0" gives the zeros before it in its subgroup; the elected invocation
writes its subgroup's count of zeros into shared memory at its subgroup's index; a [[barrier]]; each invocation adds up
the counts of the subgroups before its own, and of all; a zero goes to the zeros before it, a one after all the zeros;
it writes its key and where it came from there; a [[barrier]]; and it paints its place's bar into the pass's band.

@idea
1. **Step 1's split, in a group of 256.** Where a key goes is a count of the zeros before it: in its subgroup, a
   ballot's exclusive bit count ([Lesson 63](lesson:63#step-2), Step 2); in the subgroups before, their counts, through
   shared memory, as Lesson 63's compaction added them. A one goes after all the zeros, plus the ones before it: its
   place less the zeros before it. One ballot does for both.
2. **One count a subgroup.** An array of 256 `uint`s, one entry for each subgroup, written by the elected invocation:
   a group of 256 has at most 256 subgroups. Only the first `gl_NumSubgroups` are read: the others were never written.
3. **Two [[barriers]] a pass** (Step 4): after the counts are written and every key read, so that no key [[moves]] onto
   a place before its own key is read; and after the keys have [[moved]], before the next pass reads them, or the band
   is painted.
4. **A loop from the start.** The pass is the body of a loop over the bits, here from 0 while below 1: Step 19 changes
   one number.

@figure one_pass

@plan
1. Shared: `zeros`, 256 `uint`s. A constant `kBits`, 1 for now.
2. In `main`, after band 0: for b from 0 while below `kBits`: the key and where it came from, at the place; zero when
   bit b of the key is 0; the mask, `subgroupBallot()` of zero; the zeros before it in its subgroup,
   `subgroupBallotExclusiveBitCount()` of the mask; if `subgroupElect()`, `zeros` at `gl_SubgroupID` is
   `subgroupBallotBitCount()` of the mask; `barrier()`.
3. The zeros before it start at its subgroup's; all the zeros at 0; for k from 0 while below `gl_NumSubgroups`: if k is
   below `gl_SubgroupID`, add entry k to the zeros before; add it to all the zeros.
4. Where it goes: for a zero, the zeros before; for a one, all the zeros plus its place less the zeros before. Write the
   key and where it came from there; `barrier()`.
5. `Paint()` of band b plus 1, at the place, with the key and the place it came from now there.
6. After the loop, the sorted entry as before.

@rules
`subgroupBallot(zero)` by every invocation, before any `if` | Lesson 62, Step 3. Stage 3's "Each pass counts with a ballot" looks for `OpGroupNonUniformBallot`: counted with `subgroupExclusiveAdd` and `subgroupAdd` instead, stage 3 stops (Step 7, run b10); with that check left out, every check of the picture passes (run b10, picture): a right count, which the check refuses because a ballot is this lesson's way.
the zeros before it: `subgroupBallotExclusiveBitCount`, plus the counts of the subgroups numbered below its own | Lesson 63, Step 2. Measured: with the inclusive count, every zero goes one place late, and the first pass's band, the sorted band and the verdict are wrong (run b07). Without the subgroups before, a one's place, all the zeros plus its place less the zeros before, runs past the 256 entries of the shared arrays: a write out of bounds, undefined behaviour, and here the program crashed (a segmentation fault: stage 4 stops, run b08).
the count written by the elected invocation at `gl_SubgroupID` | one entry a subgroup. Measured: at `gl_SubgroupInvocationID`, every subgroup writes entry 0, and all six checks of the picture fail (run b09).
all the zeros: the counts of all `gl_NumSubgroups` | read, not written in. Measured: with 32 written in, every check passes at subgroups of 8, where a group of 256 has 32, and fails at subgroups of 4, where it has 64 (runs b11).
a one at all the zeros plus its place less the zeros before | Step 1. Measured: the ones from 0 instead (run b04), or in reverse order (run b02), and all six checks fail, the first pass's band among them.
`barrier()` after the counts, and `barrier()` after the [[moves]], reached by every invocation | Step 4. Stage 3's "The passes wait at [[barriers]]" looks for `OpControlBarrier`: with both left out, stage 3 stops (run b19); with either alone left out it still finds the other, and the picture is what finds the loss: without the second, five checks fail, without the first, all six (runs b05, b06: races, run once each, so another run may differ).
band b + 1 painted after the second [[barrier]] | the keys at the places are then this pass's.

@checks

@hint
`subgroupBallot`, `subgroupBallotExclusiveBitCount`, `subgroupBallotBitCount` and `subgroupElect`, as in Lesson 63.
Bit b of a key is `(key >> b) & 1u`. The trap: the place a key goes to is another invocation's, so read the key into a
local before the first [[barrier]], and write only after it.

@pseudo
shared uint zeros[256]; kBits = 1                  (Step 19 makes it 8)
for b from 0 while b < kBits:
    key = keyAt[place]; from = fromAt[place]
    zero = ((key >> b) & 1) == 0
    mask = subgroupBallot(zero)
    before = subgroupBallotExclusiveBitCount(mask)
    if subgroupElect(): zeros[gl_SubgroupID] = subgroupBallotBitCount(mask)
    barrier()
    allZeros = 0
    for k from 0 while k < gl_NumSubgroups:
        if k < gl_SubgroupID: before += zeros[k]
        allZeros += zeros[k]
    to = zero ? before : allZeros + (place - before)
    keyAt[to] = key; fromAt[to] = from
    barrier()
    Paint(b + 1, place, keyAt[place], fromAt[place])

@mine

@seen All five stages run, and one check of six passes: band 1, the bars after the pass by bit 0, the even keys first, in their order. Bands 2 to 8 are black: no pass writes them yet, and the picture's memory held nothing here (an image's contents start undefined: on another GPU they may be anything). The frame is grey: nothing is checked yet.

## Step 19 · Eight passes {quick}

@job
`bars.comp` again: the pass runs eight times, once for each bit of a key, the lowest first. Its result is the bars
sorted in band 8, and in the sorted buffer, with equal keys in the order they had.

@idea
1. **Eight bits, eight passes.** A key from 0 to 255 has eight bits, and a stable split by each bit, the lowest first,
   sorts them (Step 2).
2. **Why the lowest first.** Each pass keeps, among keys equal in its bit, the order the passes before it made: the
   last pass, by the highest bit, decides the order, and the lower bits' order survives inside it.
3. **Nothing else changes.** Each pass reads the order the last one left in shared memory, and the [[barrier]] at the
   end of a pass is what lets the next one read it. Bands 2 to 8 show each pass's order.

@plan
1. `kBits`: 8.

@rules
eight passes, bit 0 first | Step 2. Measured: one pass only, every check but the first pass's fails (Step 7, run b03); the highest bit first, the first pass's band is split by bit 7 and the last by bit 0, not sorted, and all six fail (run b01).

@checks

@hint
One number changes.

@pseudo
kBits = 8                                       (the lowest bit first)
everything else as in Step 18

@mine

@seen Five of six: every band is drawn, band 8 a smooth ramp from blue to red, and under each run of equal heights the greys of where they came from rise. The frame is still grey: the check comes at Step 20.

## Step 20 · The check {think}

@job
`Bars.hpp` and `Bars.cpp`: the reference, the check, and the verdict. In `MakeKeys`, after the keys: the CPU's own sort,
the places in order of their keys with equal keys in the order they had (`std::stable_sort`), kept as each place's key
and the place it came from. In each frame, a barrier from the compute shader's writes to the host's reads after the
dispatch. Frame 1, before it records anything, reads what frame 0 sorted: `Invalidate`, then the 256 pairs from the
mapped memory, compared with the reference, exactly; it logs how many keys and how many places differ, and sets the
verdict: the target is cleared to green, `2E9E5B`, for a match, red, `D62828`, for any difference.

@idea
1. **A reference that is not the code under test** ([Lesson 53](lesson:53#step-2), Step 2): `std::stable_sort` on the
   CPU, written from what a stable sort means, not from the shader's passes. A shader mistake is then not repeated in
   the check.
2. **Exact.** Keys and places are integers: equal, or wrong ([Lesson 53](lesson:53#step-1), Step 1). And the places
   too, not only the keys: a sort can put every key right and carry the wrong bar with it, which only the places show.
3. **Read after the work is done.** Frame 0's command buffer has, after the dispatch, a barrier from the compute
   shader's storage writes to the host's reads (`RecordHostReadBarrier`, [Lesson 26](lesson:26#step-15), Step 15); the
   framework waits for frame 0's fence before frame 1 begins; then `Invalidate` ([Lesson 16](lesson:16#step-13),
   Step 13) makes the GPU's writes visible to the CPU where the memory is not coherent. Frame 1 checks at its start,
   and its capture shows the verdict: the spec runs `--frames 2`.
4. **The verdict, drawn.** A comparison on the CPU is nothing a picture shows; the frame round the picture is cleared to
   its colour, which a check reads at (5, 5). As Lesson 56's `Life` and Lesson 58's `Starfinder` show theirs.

@figure check

@plan
1. `Bars.hpp`: a private scoped enumeration `Verdict`: `NotChecked`, `Match`, `Mismatch`; private `Check`; members `expected_`,
   an `std::vector` of `uint32_t`, and `verdict_`, `Verdict::NotChecked`.
2. `Bars.cpp`: `kMatch`, `0x2E9E5B`, and `kMismatch`, `0xD62828`.
3. `MakeKeys`, after the keys: `order`, the places 0 to 255 (`std::iota()`); `std::stable_sort()` of them by their keys;
   `expected_`, for each place of `order` in turn, its key, then the place.
4. `Check`: `Invalidate()` the sorted buffer, returning a failure; copy 512 `uint32_t`s from its `MappedData()`; count
   the keys and the places that differ from `expected_`; the verdict is `Match` when both counts are 0, else
   `Mismatch`; log both counts at Info; `Ok()`.
5. `ExecuteIteration`: at the start, if the frame's `Index()` is 1, `Check()`, returning a failure. After the dispatch,
   `RecordHostReadBarrier()` of `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` and `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`.
   The clear's colour: `kMatch` for `Match`, `kMismatch` for `Mismatch`, else `kNotChecked`.

@rules
the reference: `std::stable_sort` of the places by key, then each place's key and where it came from | a stable sort is the specification (Step 2). Measured: with `std::sort`, which need not keep equal keys in order, the verdict is red though the GPU is right (Step 7, run b13).
the check in frame 1, reading what frame 0 wrote | the fence of frame 0 has been waited. Measured: checked in frame 0, before any sort, the buffer holds nothing of the sort and the verdict is red (run b14).
keys and places compared, all 256, exactly | Lesson 53, Step 1. Measured: the keys alone, with a right sort, pass (run b15). Tried with the ones in reverse order as well (run b18, two mistakes at once), the verdict is red all the same: that reversal puts keys out of order too (Step 3 measured it). A sort wrong only in where its bars came from was not made here, so what comparing the places adds is checked only by reading it.
`Invalidate` before reading; the host-read barrier after the dispatch | the memory may not be coherent on another GPU, and the host's read must be ordered after the writes (Lesson 16, Step 13; Lesson 26, Step 15). Measured: the course's GPU's memory is coherent and the layer does not see host reads; without either, every check passes (runs b16, b17): checked only by reading it.
the frame cleared to the verdict's colour: grey, green or red | the check at (5, 5) expects green, `(46, 158, 91)`.

@checks

@hint
`std::iota` numbers the entries, `std::stable_sort` orders them and `std::memcpy` copies the bytes;
`RecordHostReadBarrier` in `Resources/Image.hpp`, beside `ImageBuilder`. Lesson 58's
`Starfinder` checks its result the same way, a frame later.

@pseudo
MakeKeys, after the keys:
    order = 0, 1, ..., 255; stable_sort(order, by keys_[a] < keys_[b])
    expected_ = for each from in order: keys_[from], from
Check:
    sorted_.Invalidate() (failed: return it)
    gpu = 512 uint32 copied from sorted_.MappedData()
    count keys (even entries) and places (odd entries) unlike expected_
    verdict_ = both 0 ? Match : Mismatch; log both; return Ok()
ExecuteIteration: if frame.Index() == 1: Check() (failed: return it)
    after the dispatch: RecordHostReadBarrier(cb, COMPUTE, STORAGE_WRITE)
    the clear: Match: kMatch, Mismatch: kMismatch, else kNotChecked

@mine

@seen Every check passes: the sort in nine bands, and the frame green, the GPU's sort equal to the CPU's at every key and every place.

# Run it

## Step 21 · Run it {quick}

```
REM Linux: ./RunApps.sh 64
RunApps.bat 64
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe, whose
subgroups are 8 wide) and the course's reference framework in place of yours (What you see now, at each step); both
apps also passed at subgroups of 4 (Step 7). It has not been run on Windows or on a hardware GPU, whose subgroups may be
16 to 128 wide, and no window was opened: this machine has no display.

Then play: App A takes `--frames 300` (the fountain long after it filled), or another `--seed`; App B another `--seed`,
for which the picture's checks were not worked out, but the verdict is.

@box At work
A ballot's compaction across a dispatch is how a GPU makes a list it cannot size in advance: the objects that survive
culling, the particles still alive, the triangles that face the camera, written with no gaps for a later pass to read,
with one [[atomic]] add a subgroup. Khronos's subgroup tutorial culls triangles with the same shape: a count in the
subgroup, one add for the subgroup's run. A GPU radix sort in real code has this lesson's shape, scaled up: more bits a
pass, so a pass is a count of 16 or 256 digits rather than two, and many groups, which then need a count over the whole
dispatch between passes. The parts are the ones here: a ballot or a histogram for the counts, the counts of everything
before, and a stable scatter. Its tests check stability on its own, with a payload such as App B's places, because a
sort can be right on its keys and wrong on what travels with them.
@end

# Where this shows up next

- [Lesson 65](lesson:65) turns to the engine again: the render graph, part one.
- [Lesson 111](lesson:111) comes back to sorting on the GPU, and to batching after culling.
