lesson: 64
title: Wave-level algorithms
emoji: 🔢
kind: Shader
shape: 4
time: about three hours: ten minutes of warm-up, thirty of reading with measurements, then twelve steps over two apps, each run.

# Warm-up

One fixit from Lesson 63, about ten minutes. A colleague's compaction puts every value one column late: before you open
a hint, say which of the ballot's counts includes an invocation's own bit.

@fixit 63a

# Before you start

@outcome
Two algorithms made of the last two lessons' subgroup operations. A sort: a stable split by one bit, counted with a
ballot, done eight times, the lowest bit first. And a compaction across a whole dispatch: a ballot in each subgroup,
then one atomic add a subgroup, so that thousands of values find their places with a few hundred adds. App A is a
fountain of falling sparks, packed into a list with no gaps every frame and drawn as round glowing points. App B sorts
256 coloured bars by height, draws every pass as a band, and checks the result against the CPU's own sort.

**Time:** about three hours. Ten minutes of warm-up, thirty of reading with measurements, then twelve steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A split by one bit {background}

A sort of numbers on the GPU is made of a simpler job, done several times: a split. A split by one bit puts the keys
whose chosen bit is 0 first and the keys whose bit is 1 after them. It is **stable** when each of the two sets keeps
the order it had. Here are the first eight keys of a group, split by bit 0, the even keys first:

@figure split

Where each key goes is a count. A key whose bit is 0 goes to the number of keys before it whose bit is also 0. A key
whose bit is 1 goes after all the zeros, plus the keys before it whose bit is 1. In the figure, the 5 (place 3) has one
odd key before it, the 1, and there are five zeros: it goes to place 5 + 1 = 6.

The count of zeros before a key is Lesson 63's tool. A ballot, `subgroupBallot(condition)`, gives every invocation of a
subgroup the same mask, one bit for each invocation whose condition held ([Lesson 63](lesson:63#step-1), Step 1). Its
exclusive bit count, `subgroupBallotExclusiveBitCount(mask)`, is how many set bits belong to invocations numbered below
this one ([Lesson 63](lesson:63#step-2), Step 2). So one ballot of "my bit is 0" gives each key the zeros before it in
its subgroup; the subgroups before it add theirs through shared memory, as Lesson 63's compaction did. The ones need no
second ballot: the ones before a key are the keys before it less the zeros before it.

## Step 2 · Three splits make a sort {background}

A key from 0 to 7 has three bits. Split by bit 0, then by bit 1, then by bit 2, and the keys are sorted:

@figure passes

Each pass orders the keys by its own bit. Among keys equal in that bit it keeps the order the passes before made,
because it is stable. So the last pass, by the highest bit, decides the order, and the lower bits' order survives inside
it. This is a **radix sort**: it sorts one digit at a time, here a digit of one bit. The lowest bit must come first:
taken the other way, the last pass would be by bit 0, and the keys would end up ordered by their bits read backwards.

The keys move between passes, so a pass reads them from shared memory, `keyAt[64]`, and writes them to their new places
there. Beside each key goes the place it first came from, `fromAt[64]`: that is how a stable sort can be seen to be
stable.

## Step 3 · Measured: the sort, and its mistakes {background}

Four groups of 64 keys, each key `(place * 11 + group * 5) % 7`, places as [Lesson 62](lesson:62#step-2), Step 2
defines them. Each group sorted on the GPU, then compared with `std::stable_sort` of the same keys on the CPU: how many
of the 256 sorted keys differ, and how many of the places they came from. A plain Vulkan program of the maintainer's,
built with MSVC 19.51, printed the counts (`renders/make.out`). It is not in your copy, since its shader is close to
Step 18's answer. The last line counts what validation layer 1.4.357 reported to the program's own messenger, on
lavapipe:

@terminal renders/make.out 1-8

Right, nothing differs. Every mistake breaks both rows:

- **the highest bit first**: each pass undoes the order the one before made, so the last pass, by bit 0, has the last
  word;
- **the ones in reverse order**: the split is no longer stable. Equal keys lose their order, which only the places
  show; the keys come out wrong too, because the next pass builds on an order this one scrambled;
- **one pass only**: the keys are split by bit 0 and nothing more;
- **no workgroup barrier at the end of a pass**: the next pass reads keys before they have all [[moved]], a race
  (Step 4). 190 keys were wrong in this run; another run, or another GPU, may differ;
- **the ones from 0**: the ones land on the zeros' places.

## Step 4 · Two barriers a pass {background}

One pass of the split, as each invocation does it:

@figure one_pass

A pass reads every key at its place, then writes it to a new place, another invocation's. So every read must
be done before any write, and every write before the next pass reads. A workgroup barrier, `barrier()`, does that: no
invocation of the group passes it until all have reached it ([Lesson 57](lesson:57#step-3), Step 3).

A pass needs two of them:

1. after each subgroup has written its count of zeros, and each invocation has read its key: then the counts can be
   added up, and no key is overwritten before it is read;
2. at the end of the pass: every key has [[moved]] before the next pass reads, and every count has been read before the
   next pass writes the counts again.

None is needed after the keys are first written. An invocation's first read in a pass is of its own place, which it has
just written itself, and no invocation writes another's place before the pass's first workgroup barrier. Measured
without one there: Step 3's `right` line.

## Step 5 · A compaction across a whole dispatch {background}

Lesson 63's compaction, and Step 1's split, stay inside one group: the subgroups' counts meet in the group's shared
memory. App A's list is bigger than a group: up to 4096 sparks, and 32 new ones a frame, work for 4128 invocations, in
65 groups of 64. Groups share no memory and cannot wait for each other, so no group can count the kept sparks of the
groups before it.

What every group can reach is a buffer, and in it one number: the list's count. An [[atomic]] add changes it
([Lesson 57](lesson:57#step-8), Step 8): `atomicAdd(count, n)` adds n and returns what the count was, in one step that
no other add comes between. The n places from what it returned are the caller's alone.

One add for each kept spark would work, but that is thousands of adds a frame on one number, which the GPU must make one
after another. So a subgroup gathers its own first, and makes one add. One subgroup of 8, in which invocations 0, 2, 3
and 6 keep their sparks, and a list that already holds 10:

| Invocation | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|---|
| Kept | yes | no | yes | yes | no | no | yes | no |
| Kept before it in the subgroup | 0 | 1 | 1 | 2 | 3 | 3 | 3 | 4 |
| Its slot: the list's count, 10, plus that count | 10 | | 11 | 12 | | | 13 | |

The ballot of "kept" is the mask `0b01001101`, bit i for invocation i, read from the right. The row "kept before it"
is its exclusive bit count. The subgroup's total, 4, is `subgroupBallotBitCount` of the mask: all its set bits
([Lesson 63](lesson:63#step-1), Step 1).

One invocation adds the total, once: the add returns 10, the subgroup's base, and leaves 14, so slots 10 to 13 are the
subgroup's. That is at most one add a subgroup, 520 a frame in subgroups of 8 (App A logs it). Step 11's trace works the
same subgroup.

Two more subgroup operations hand the add to one invocation and its result to all. The first is `subgroupElect()`. The
GLSL extension `GL_KHR_shader_subgroup`, revision 8 (`renders/glsl-subgroup-r8.txt`), says it "returns true for
exactly one invocation out of the set of active invocations", and "The invocation chosen is the active invocation with
the lowest `gl_SubgroupInvocationID`". In the table, with all eight active, that is invocation 0.

The second: `subgroupBroadcastFirst(value)` "returns the `value` from the active invocation with the lowest
`gl_SubgroupInvocationID`" (the extension writes the two names in angle brackets). The same invocation: the one that
made the add. So all eight learn the base, 10, and every kept spark writes itself at the base plus its place:

@figure dispatch

The list keeps no order. The subgroups' runs lie in the order their adds happened, and Vulkan promises no order between
subgroups. Every kept spark is there once, with no gaps, but which spark is in which slot is the GPU's to decide. So
nothing App A draws depends on a slot: the sparks are added onto the target (the builder's `Additive` blending,
[Lesson 21](lesson:21#step-15), Step 15), and a sum is the same in any order.

## Step 6 · What the two apps draw {background}

**App A, falling sparks.** A fountain at pixel (256, 448) throws 32 sparks a frame. Each has its own speed and its own
life, 64 to 111 frames: it rises, slows, falls, and dies when its life ends or it reaches
the floor, 32 pixels below the fountain. Everything is whole numbers, positions in sixteenths of a pixel, so every GPU
[[moves]] the sparks the same way; spark n's numbers come from a hash of n, so every run throws the same sparks.

Each frame reads the list the frame before wrote and writes the other of two lists, which a ring picks
([Lesson 37](lesson:37#step-8), Step 8). Each spark is drawn as a round point 5 pixels across
([Lesson 23](lesson:23#step-1), Steps 1 and 2), its colour cooling with its age, added onto a night sky. Along the
bottom is the list itself: one pixel for each of its 4096 slots, white where a spark is. `RunApps` captures frame 119,
when 2577 sparks live. `renders/model64a.py` works the whole picture out on the CPU; it equals the capture at all 262144
pixels, at subgroups of 8 and of 4 (Step 7), whatever order the sparks lay in:

@terminal renders/models.out 1-2

**App B, a wave sort of bars.** Step 2's sort, scaled up: 256 bars whose keys run from 0 to 255, eight bits, drawn 4 to
48 pixels tall, and sorted by one group of 256 invocations in eight passes. After each pass every invocation paints its
place's bar, so the picture is nine bands, from the bars as given down to a smooth ramp from blue to red. Under each
bar, two rows show where that bar came from, as a grey: in a run of equal keys the greys must rise. The sorted bars are
read back and compared, exactly, with the CPU's stable sort ([Lesson 53](lesson:53#step-1), Step 1: integers are equal
or wrong), and the frame round the picture shows the verdict. `renders/model64b.py` gives the capture at every pixel:

@terminal renders/models.out 3-4

## Step 7 · Measured: what each mistake looks like {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the [[reference]] framework: 38
mistakes, each a `renders/variants/` patch, and what `RunApps` said to each in `renders/appvariants.out`. The runs used
validation layer 1.4.357 on lavapipe. The framework's messenger logs each report and lets the call go on; the run then
fails at its end with exit code 1, and `RunApps` stops at stage 4. The steps that write the code name most of the
mistakes that belong to them.

Every check of both apps fails for at least one mistake aimed at it. Nine runs pass every check of the picture, and each
is a mistake all the same: three are caught by something else (stage 3, or a second subgroup size), six only by reading.
{os|Four mistakes crashed the program at stage 4, in each of three runs: b06, b08, b09 and b19 with its check left out. Each
run ended with a Windows exit code that names a crash, not a failed check (the box below lists them).|Four mistakes
crashed the program on Windows, at stage 4, in each of three runs: b06, b08, b09 and b19 with its check left out. On
Linux none crashed in any of its three runs: the picture was wrong, and stage 5 failed five or all six of the checks.} Read in the
shader, the places a pass works out there can run past the end of a shared array (Step 18 says how). And lavapipe runs
the shader on the CPU, in the program's own memory. That is the page's guess at the cause{os|| of the crashes}; no run here shows it.

Both apps also passed every check at a second subgroup size. llvmpipe with 128-bit vectors
(`LP_NATIVE_VECTOR_WIDTH=128`) has subgroups of 4. Each app logs the size, App A twice as many subgroups and so at most
twice as many [[atomic]] adds a frame:

@terminal renders/appvariants.out 21-42

@details Deeper: all 38 mistakes
App A has 6 checks of the picture, App B 6. Their short names in App A: "slot 0", "no gaps", "nothing past the count",
"this frame's sparks", "5 pixels across" and "round". In App B: "the first pass", "never steps down", "place 128", the
two 171s and "the verdict". The Lesson column is the lesson whose idea each mistake gets wrong.

| Run | Lesson | The change | Where `RunApps` stops | The checks that fail |
|---|---|---|---|---|
| a01 | 64 | a spark's place from `subgroupBallotInclusiveBitCount`: its own bit counted too | stage 5, 4 of 6 | slot 0, no gaps |
| a02 | 64 | the base not broadcast: the subgroup's other invocations use 0 | stage 5, 3 of 6 | no gaps, this frame's sparks, 5 pixels across |
| a03 | 64 | the [[atomic]] add made by every invocation, not the elected one | stage 5, 3 of 6 | no gaps, this frame's sparks, 5 pixels across |
| a04 | 64 | the written list not emptied before the compaction | stage 5, 3 of 6 | nothing past the count, this frame's sparks, 5 pixels across |
| a05 | 64 | no ballot: an [[atomic]] add of 1 for each kept spark | stage 3 | both ballot checks |
| a06 | 64 | the place and the total from `bitCount` of the mask's `.x` | stage 3 | "Each survivor's place in its subgroup is a count of the ballot's bits" |
| a06, picture | 64 | the same, with that check left out of the spec | passes, 6 of 6 | none |
| a07 | 64 | no [[atomic]]: each subgroup writes from its first invocation's index | stage 3 | "Each subgroup takes its places with one atomic add" |
| a08 | 64 | every old spark kept: the dead never left out | stage 5, 4 of 6 | nothing past the count, 5 pixels across |
| a09 | 37 | the list written taken as `SlotFor(frame)`, the one the frame reads | stage 5, 3 of 6 | no gaps, this frame's sparks, 5 pixels across |
| a10 | 37 | a ring of 1: both sets read and write list 0 | stage 5, 3 of 6 | no gaps, this frame's sparks, 5 pixels across |
| a11 | 37 | the draw binds the next frame's set: it draws the list the frame read | stage 5, 3 of 6 | nothing past the count, this frame's sparks, 5 pixels across |
| a12 | 37 | no barrier from the frame before's use of the lists | passes, 6 of 6 | none |
| a13 | 23 | the sparks drawn at size 1 | stage 5, 5 of 6 | 5 pixels across |
| a14 | 23 | `gl_PointSize` never written | stage 4 | a validation error at `vkCreateGraphicsPipelines` |
| a15 | 23 | no `discard`: every spark a whole square | stage 5, 5 of 6 | round |
| a16 | 23 | the device made without `largePoints` | passes, 6 of 6 | none |
| a17 | 23 | the builder's default topology, a triangle list | stage 5, 2 of 6 | slot 0, no gaps, this frame's sparks, 5 pixels across |
| a18 | 26 | no barrier between the fill and the compaction | stage 4 | a `WRITE_AFTER_WRITE` hazard at the dispatch, reported 10 times |
| a19 | 26 | no barrier between the compaction and the draw | stage 4 | a `READ_AFTER_WRITE` hazard at the draw, reported 10 times |
| b01 | 64 | the passes from bit 7 down to bit 0 | stage 5, 0 of 6 | all six |
| b02 | 64 | the ones written in reverse order | stage 5, 0 of 6 | all six |
| b03 | 64 | one pass only | stage 5, 1 of 6 | all but the first pass |
| b04 | 64 | the ones placed from 0, not after the zeros | stage 5, 0 of 6 | all six |
| b05 | 64 | no workgroup barrier at the end of a pass | stage 5, 1 of 6 | all but the first pass |
| b06 | 64 | no workgroup barrier after the counts | {os|stage 4|stage 5, 0 of 6} | {os|the program crashed: exit code -1073740791|all six} |
| b19 | 64 | no workgroup barrier in a pass at all | stage 3 | "The passes wait at barriers" |
| b19, picture | 64 | the same, with that check left out of the spec | {os|stage 4|stage 5, 0 of 6} | {os|the program crashed: exit code -1073741819|all six} |
| b07 | 63 | the zeros before a key from `subgroupBallotInclusiveBitCount` | stage 5, 3 of 6 | the first pass, never steps down, the verdict |
| b08 | 63 | the zeros before a key from its own subgroup only | {os|stage 4|stage 5, 1 of 6} | {os|the program crashed: exit code -1073741819|all but the first pass} |
| b09 | 63 | each subgroup's count written at `gl_SubgroupInvocationID` | {os|stage 4|stage 5, 0 of 6} | {os|the program crashed: exit code -1073741819|all six} |
| b10 | 63 | no ballot: the zeros counted with `subgroupExclusiveAdd` and `subgroupAdd` | stage 3 | "Each pass counts with a ballot" |
| b10, picture | 63 | the same, with that check left out of the spec | passes, 6 of 6 | none |
| b11 | 63 | the counts of 32 subgroups added, written in | passes, 6 of 6 | none |
| b12 | 62 | the place from `gl_LocalInvocationIndex` | passes, 6 of 6 | none |
| b13 | 53 | the [[reference]] sorted with `std::sort` | stage 5, 5 of 6 | the verdict |
| b14 | 53 | the check made in frame 0, before any sort | stage 5, 5 of 6 | the verdict |
| b15 | 53 | only the keys compared, not the places | passes, 6 of 6 | none |
| b16 | 53 | the sorted buffer read without `Invalidate` | passes, 6 of 6 | none |
| b17 | 53 | no barrier to the host's read | passes, 6 of 6 | none |
| b18 | 53 | b15 and b02 at once | stage 5, 0 of 6 | all six, the verdict too |

Two lessons more than the apps' own: [Lesson 26](lesson:26#step-25)'s barriers inside a frame (a18, a19) and
[Lesson 62](lesson:62#step-2)'s place (b12). Run a05 was also run with its first ballot check left out of the spec: it
stopped at stage 3 on the second (the run named a05-atomic-per-spark-picture). In a18 and a19 the layer reported the
hazard 10 times and then stopped: it reports one message at most 10 times, so whether every frame had it, the run
cannot say. Runs a03, b05, b06, b08, b09 and b19, picture race, or read shared memory that no invocation wrote: what
they show depends on how this GPU's invocations fell and what that memory held. Each was run three times
(`renders/appvariants.out`, the table's run, and `renders/races.out`, two more). Run a03 failed "no gaps" in all three,
and the two checks of the spark in the first. Run b05 failed the same five checks in all three. The other four crashed
in all three.{os|| Those are the Windows runs. On Linux a03 failed "no gaps" in all three
and the two checks of the spark in two, b05 failed the same five checks in all three, and the other four crashed in none.} Another GPU may differ.

The crashes' exit codes, as Windows names them. Nine of the twelve runs ended with -1073741819, which is 0xC0000005, an
access violation: the program touched memory it does not own (the code does not say whether it read or wrote). Two
ended with -1073740791, 0xC0000409, which Windows names STATUS_STACK_BUFFER_OVERRUN. One ended with -1073740940,
0xC0000374, heap corruption.

Caught by something other than the picture:

- **a06, picture** and **b10, picture** pass only with their stage-3 check left out; as `RunApps` runs them, stage 3
  stops both (a06, b10).
- **b11**: 32 written in for the number of subgroups is right only where a group of 256 has 32. At subgroups of 4 it
  has 64, and every check fails: 249 of 256 keys differ (the run named b11-32-subgroups-written-in-at-subgroups-of-4).

Checked only by reading:

- **a12**: the framework waits for each frame's fence before the next frame starts, and the layer counts a fence wait
  as ordering the two ([Lesson 37](lesson:37#step-3), Step 3). With two frames in flight, the barrier is what orders
  them.
- **a16**: this GPU draws points 5 pixels across without `largePoints`, and the layer says nothing, as
  [Lesson 23](lesson:23#step-7), Step 7 found for a point of size 4; another GPU need not.
- **b12**: the local index and the place agree on this GPU, at subgroups of 8 and of 4 (the run named
  b12-place-from-local-index-at-subgroups-of-4), which Vulkan does not promise (Lesson 62, Step 2).
- **b15**: with a right sort, comparing the keys alone finds nothing wrong. It would miss a sort that put the right keys
  in place with the wrong bars, which no run here made (b18's reversal broke the keys as well).
- **b16**: the memory of the course's GPU is coherent ([Lesson 53](lesson:53#step-2), Step 2), so the CPU sees the GPU's
  writes without `Invalidate`. On a GPU whose memory is not coherent, it may not ([Lesson 16](lesson:16#step-13), Step
  13).
- **b17**: the layer does not see a host's read, and here the fence wait came between the writes and the read, so
  nothing showed.
@end

# Part 2 · Where the code goes

## Step 8 · Two apps, six and four files {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/64a/Source/` (new) | `main.cpp`, `Sparks.hpp`, `Sparks.cpp`, `Shaders/sparks.comp`, `Shaders/sparks.vert`, `Shaders/sparks.frag` | 9 to 14 |
| `Apps/64b/Source/` (new) | `main.cpp`, `Bars.hpp`, `Bars.cpp`, `Shaders/bars.comp` | 15 to 20 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its options, its checks), and
`expected.spec` (the checks). Each app is a class of yours in `namespace Apps`, derived from your framework's
`FRG::Framework::App` ([Lesson 37](lesson:37), Steps 11 to 21), as Lesson 63's two are. `Setup` makes what every frame
uses, `ExecuteIteration` records and submits one frame, and `main.cpp` runs the class. App A also uses
[Lesson 23](lesson:23)'s points and [Lesson 37](lesson:37)'s ring; App B uses [Lesson 63](lesson:63)'s ballot and
[Lesson 53](lesson:53)'s exact check of results.

`RunApps.bat 64` runs both apps, each through the five stages of [Lesson 56](lesson:56#step-6), Step 6;
`RunApps.bat 64a` runs only App A. Stage 3 checks the shader the spec's `shader` line names: App A's `sparks.comp`,
App B's `bars.comp`. Run `RunApps.bat 64a` before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 9 · App A: the app, a device for points, and a ballot {think sim=9}

App A's first form: `main.cpp`, `Sparks.hpp` and `Sparks.cpp`, the class `Apps::Sparks`, whose frame clears the target
to the night sky and draws nothing yet. Its device needs two things a plain one lacks. A spark is a point 5 pixels
across, and "a point bigger than 1 needs the device's `largePoints` feature" ([Lesson 23](lesson:23#step-1), Step 1).
And the compaction needs ballots, which a GPU may lack. Here `physical` is lavapipe, as `Device().PhysicalHandle()`
gives it:

```
DeviceFeatureSet needs;
needs.ComputeOperations().Require(&VkPhysicalDeviceFeatures::largePoints);      // one feature asked for, required
DeviceDescription gpu = DescribePhysicalDevice(physical, VK_NULL_HANDLE);       // gpu.subgroupSize: 8
bool ballot = gpu.subgroupOps.Contains(SubgroupOp::Basic | SubgroupOp::Ballot);   // true: lavapipe has both
Colour sky = Colour::FromHex(0x0B0E1A);                                          // sky: 11, 14, 26 over 255
```

`DeviceFeatureSet` ([Lesson 06](lesson:6#step-16), Step 16) says what an app needs; `ComputeOperations()` asks for a
queue family that can dispatch compute work, as the compaction will (Step 11), and drawing is on by default.
`DescribePhysicalDevice` ([Lesson 10](lesson:10#step-27), Step 27) returns the GPU's subgroup size and its
`subgroupOps`, a set that `Contains` asks about ([Lesson 06](lesson:6#step-8), Step 8). Lesson 63's apps ask the same.

**The contract.** `Setup` makes a device with compute operations and `largePoints` required, refuses a GPU whose
subgroups lack basic or ballot operations with `NotSupported`, and logs the subgroup size. Each frame is one rendering
that clears the target to `0B0E1A`, leaves it in `FinalLayout()`, and submits once.

The frame is a rendering, so that Steps 13 and 14 can draw into it. It is Lesson 63's App B frame (its Step 15):

- the target from `UNDEFINED` to `COLOR_ATTACHMENT_OPTIMAL` ([Lesson 26](lesson:26#step-14), Step 14);
- `vkCmdBeginRendering` over the target's `Area()`, with its `View()` cleared at the start and stored at the end;
- then `vkCmdEndRendering` and the move to `FinalLayout()`.

@byhand
Q: A GPU's subgroups take basic and vote operations, not ballots. What does `Setup` do?
A: `Contains(Basic | Ballot)` is false: it returns `Failed` with `NotSupported` and a sentence, and the framework ends the run with code 1. The course's GPU has every subgroup operation, so this is checked only by reading.
Q: The device made without `largePoints`. What does a run here show?
A: Nothing: every check passes and the layer reports nothing (run a16). The sparks are still drawn 5 pixels across; this GPU's limit for a point is 256 pixels (`pointSizeRange` in `renders/limits.out`). Another GPU need not draw them: checked only by reading.
Q: `ExecuteIteration` returns without calling `Submit`. Which rule does that break?
A: `Framework/App.hpp` says it: the run fails with "ExecuteIteration must Submit exactly once; frame N submitted 0 times" (`InvalidArgument`). Checked only by reading: no run here left it out.

**Also required.** The class in `Source/Sparks.hpp` and `Source/Sparks.cpp`, `main.cpp` only running it (`RunApps`
builds every `.cpp` of `Source/`); `Setup` as `RunSteps` of named steps, `"device"` then `"subgroups"`
([Lesson 37](lesson:37#step-11), Step 11); the clear colour from `Colour::FromHex(...).AsClearColor()`.

**Write** `main.cpp`, `Sparks.hpp` and `Sparks.cpp`.

@details Need a reminder? A pointer to a member
`&VkPhysicalDeviceFeatures::largePoints` names a member of a structure, not of any one object: which field, by its
place in the type. `Require` reads the type from it (which feature structure) and the place (which `VkBool32`).
@end

@nudge
`DeviceFeatureSet` cannot be copied. In which order do you call its setters and hand it to `CreateDevice`?

@nudge
The framework starts every frame with the target in `UNDEFINED`. Which layout must the rendering see, and which does the
framework read after the frame?

@mine

@seen Stopped at stage 3: the spec names `Shaders/sparks.comp`, which Step 11 writes.

## Step 10 · Two lists, and a ring that picks them {think sim=10}

A compaction cannot work in place: a subgroup writes its run wherever its add put it, into slots that a group not yet
run may still have to read. So there are two lists, each a storage buffer: a frame reads one and writes the other, and
the next frame reads what this one wrote. A list is the count, a `uint`, three unused words, then 4096 sparks; a spark
is two `ivec2`s and four `uint`s in the shaders, and in C++ the struct `Spark`:

```
size_t spark = sizeof(Sparks::Spark);                   // 32: four int32_t, then age, life and two unused uint32_t
VkDeviceSize list = 16u + 4096u * spark;                // 131088: the count and three unused words, then the sparks
FrameRing ring{2u};
uint32_t written0 = ring.SlotFor(0u + 1u);              // 1: set 0 reads list 0 and writes list 1
uint32_t written1 = ring.SlotFor(1u + 1u);              // 0: set 1 reads list 1 and writes list 0
```

The README fixes the header at 16 bytes, the count and three unused words, and the shaders declare the same three. The
first spark then starts at byte 16, a multiple of 8, as a `Spark`'s `ivec2`s need in the std430 [[layout]].
`FrameRing::SlotFor` ([Lesson 37](lesson:37#step-8), Step 8) gives frame f its slot, f modulo the
slot count. Frame f reads list `SlotFor(f)` and writes list `SlotFor(f + 1)`. Each list read gets a descriptor set
holding both lists, made once.

**The contract.** `"lists"` makes two storage buffers of 131088 bytes, device-local, and empties both with
`vkCmdFillBuffer` in one `ImmediateSubmit`. `"sets"` makes a layout of two storage buffers and two sets: set s holds
list s at binding 0 and list `SlotFor(s + 1)` at binding 1.

Both lists must start empty: frame 0 reads list 0, and memory from the allocator holds whatever was there.
`vkCmdFillBuffer` writes one value over a whole buffer; `ImmediateSubmit` ([Lesson 15](lesson:15#step-16), Step 16)
records it and waits.

@figure ring

@byhand
Q: Frames 0, 1 and 2: which list does each read, and which does it write?
A: Read 0, 1, 0; write 1, 0, 1.
Q: A ring of 1. What do the two sets hold, and what do the checks see?
A: Both read and write list 0: each frame empties the list it then reads, so only its 32 new sparks are kept. The strip ends long before slot 2576, and the spark at (320, 288) is not there (run a10).
Q: The `Spark` struct without its two unused words. What goes wrong?
A: It is 24 bytes while the shaders step 32 a spark: from the second spark on, the C++ and the shaders disagree. The `static_assert` stops the build first. On a file with the same `static_assert`, cl (MSVC 19.51) says `error C2338: static assertion failed: 'the shaders' Spark is 32 bytes'`; in the app that is the build, `RunApps`'s stage 2, which would stop there (not run with the app).

**Also required.**

- Usage storage buffer and transfer destination: `vkCmdFillBuffer` needs the second
  (`VUID-vkCmdFillBuffer-dstBuffer-00029`).
- Binding 1 for the compute and the vertex stage: Step 13's vertex shader reads it, and a resource a shader declares
  must be in the layout for that stage (`VUID-VkGraphicsPipelineCreateInfo-layout-07988`).
- A `static_assert` that a `Spark` is 32 bytes; the steps `"lists"` and `"sets"` after `"subgroups"`.

**Write** `Spark`, the two lists, and the two sets in `Sparks.hpp` and `Sparks.cpp`.

@nudge
Set s reads list s. Which list does it write: s, or another?

@nudge
Lesson 56's `Life` made two sets of one layout. What did it write into each with `DescriptorWriter`?

@mine

@seen Still stopped at stage 3: `Shaders/sparks.comp` comes next.

## Step 11 · The shader: step, keep, compact {think sim=11}

`Source/Shaders/sparks.comp`: one invocation for each slot of the list read, then one for each of the frame's 32 new
sparks. Each [[moves]] its spark, or makes a new one, and decides whether it is kept; then its subgroup compacts. New
spark 0 of frame 0, at seed 64, and Step 5's subgroup of 8, worked on the CPU. `Hash` is the README's lowbias32 in C++.
`std::popcount` counts a mask's set bits, as a ballot's bit count does. `fetch_add` is the CPU's `atomicAdd`.

```
uint32_t h = Hash(0u ^ (64u * 0x9e3779b9u));            // 3921818817: new spark 0 of frame 0, at seed 64
int32_t vx = int32_t(h % 81u) - 40;                      // -19: h % 81 is 21
int32_t vy = -144 - int32_t((h >> 8u) % 56u);            // -164: up, 10.25 pixels a frame
uint32_t life = 64u + (h >> 16u) % 48u;                  // 98 frames
vy += 4;                                                 // -160: its first frame, gravity
int32_t y = 448 * 16 + vy;                               // 7008: pixel row 438, 10 rows above the fountain
uint32_t mask = 0b01001101u;                             // kept: invocations 0, 2, 3 and 6 of a subgroup of 8
uint32_t place = std::popcount(mask & ((1u << 3u) - 1u));   // 2: invocation 3 has two kept before it
uint32_t total = std::popcount(mask);                    // 4
std::atomic<uint32_t> count{10u};                        // 10 sparks already in the written list
uint32_t base = count.fetch_add(total);                  // base 10, count 14: places 10 to 13 are this subgroup's
uint32_t slot = base + place;                            // 12: invocation 3's spark
DispatchSize groups = DispatchFor({4096u + 32u, 1u, 1u}, {64u, 1u, 1u});   // 65 x 1 x 1: 4160 invocations
size_t pushed = sizeof(Sparks::Step);                   // 8: frame and seed
```

The count of the list read is on the GPU; the CPU could know it only by waiting for the frame before. So the dispatch
covers all 4096 slots, then the 32 new sparks (`DispatchFor`, [Lesson 55](lesson:55#step-9), Step 9). New spark k of
frame f is number 32 f + k: the same sparks every run.

**The contract.** Invocation i below the smaller of the read count and 4096 [[moves]] spark i (age + 1, velocity's y +
4, position + velocity), kept while age < life and y < 480 × 16. Invocation 4096 + k spawns new spark 32 frame + k,
kept. Every kept spark is written at its subgroup's base, one `atomicAdd` of the subgroup's total, plus its exclusive
bit count.

@details Need a reminder? std::popcount and std::atomic
`std::popcount(x)`, from `<bit>`, counts the 1 bits of an unsigned number. `mask & ((1u << i) - 1u)` keeps only bits
0 to i - 1. `std::atomic<uint32_t>`, from `<atomic>`, is a number whose `fetch_add(n)` adds n and returns the value
before, with no other thread's change in between.
@end

@byhand
Q: Invocation 3's place from `subgroupBallotInclusiveBitCount`, which counts its own bit too. Where does its spark go, and what do the checks see?
A: Slot 13, one late, and every kept spark likewise. Slot 0 stays empty, and the list ends short of slot 2576: each frame the spark written past the count is not read again. "Slot 0" and "no gaps" fail (run a01).
Q: The `atomicAdd` made by every invocation, not only the elected one. What happens to the list?
A: Each of the 8 adds the whole total and gets a run of its own: 32 places taken for 4 sparks, the list full of gaps. Slot 2576 was empty in each of three runs; in one, the spark at (320, 288) was lost too (run a03, Step 7).
Q: The base not broadcast. Where do the other kept sparks of the subgroup write?
A: From slot 0, since their own `base` stays 0: over the list's start, while the runs the adds handed out stay empty. Slot 2576 is empty and the spark at (320, 288) is lost (run a02).
Q: The place and the total from `bitCount(mask.x)`. Does a run here see it?
A: The picture does not: a subgroup of 8 or of 4 has all its bits in `.x` (run a06, picture). A 64-wide subgroup's upper 32 bits are in `.y`, and half of them would go uncounted. Stage 3 stops it here (run a06): its check looks for `OpGroupNonUniformBallotBitCount`.
Q: Invocation 4140 of the last group. What does it do?
A: Nothing but take the ballot: it is past 4096 + 32 = 4128, so it neither [[moves]] a spark nor makes one, and is not kept.

**Also required.**

- `#extension GL_KHR_shader_subgroup_ballot : require`: the ballot, its counts and `subgroupBroadcastFirst` are its
  (`subgroupElect` is the basic extension's, and compiles with only this one named, as in Lesson 63's mosaic shader).
- The ballot taken by every invocation, kept or not, before any `if`: a subgroup operation counts only the invocations
  that reach it ([Lesson 62](lesson:62#step-3), Step 3).
- Local size 64; set 0, binding 0 the list read, `readonly`; binding 1 the list written; `Spark` as in C++.
- The step `"compute pipeline"`: the groups counted and logged, with the subgroups; the pipeline made with the set
  layout and a push range of 8 bytes for the compute stage (`AddPushConstantRange`, [Lesson 21](lesson:21#step-20),
  Step 20).
- The push block: `frame`, then `seed`, two `uint`s, the C++ `Step`.
- A spark written only at a slot below 4096. No frame has more than 32 × 111 = 3552: checked only by reading.
- Stage 3 looks for `OpGroupNonUniformBallot`, `OpGroupNonUniformBallotBitCount` and `OpAtomicIAdd`. With an add of 1
  for each kept spark it stops on both ballot checks (run a05). With no atomic, each subgroup writing from its first
  invocation's index, on the third (run a07).

**Write** `sparks.comp`, the struct `Step`, the subgroup size kept from Step 9, and the step `"compute pipeline"`.

@nudge
The add's result reaches only the elected invocation. Where must `base` be declared, and where broadcast, so that every
invocation reaches `subgroupBroadcastFirst`?

@nudge
A kept spark written at its place alone, without the base: whose slots does it land on?

@mine

@seen All five stages run now, and two of the six checks of the picture pass: the two that expect the sky, past the strip's end and at the spark's corner. The picture is the night sky alone: no frame dispatches the shader yet (Step 12), and nothing is drawn (Step 13).

## Step 12 · A frame: empty one list, compact into it {think sim=12}

Each frame, before the rendering of Step 9: the ring's two lists, the written one emptied, then the dispatch. Frame 119,
the one `RunApps` captures:

```
FrameRing ring{2u};
uint64_t index = 119u;                                  // the frame RunApps captures
uint32_t read = ring.SlotFor(index);                     // 1: frame 119 reads list 1, which frame 118 wrote
uint32_t written = ring.SlotFor(index + 1u);             // 0
Sparks::Step step{static_cast<uint32_t>(index), 64u};   // step: frame 119, seed 64, 8 bytes
uint32_t first = step.frame * 32u;                       // 3808: this frame's new sparks are numbers 3808 to 3839
```

The written list holds what it held two frames ago: a count the adds would go on from. `vkCmdFillBuffer` with 0 empties
it: count 0, and every slot's `life` 0, which Step 13's strip reads as "nothing written here". The fill writes with a
transfer, and the compute shader then reads and adds; only a barrier orders a later command after an earlier one's
writes (`RecordMemoryBarrier`, [Lesson 26](lesson:26#step-25), Step 25).

**The contract.** Each frame, before its rendering, empties the list it writes and dispatches Step 11's groups over the
list it reads, with its `Step` pushed. Barriers order the frame before's use of the lists before the fill, and the fill
before the compaction.

The first barrier is needed because the fill writes the list the frame before read. `vkCmdPushConstants` copies the 8
bytes into the command buffer as it is recorded ([Lesson 63](lesson:63#step-13), Step 13).

@byhand
Q: The list written taken as `SlotFor(frame)`, the one the frame reads. What is kept?
A: The frame empties the list it then reads, so only its 32 new sparks: the strip ends before slot 2576 and the spark at (320, 288) is not there (run a09).
Q: The fill left out. Where do the frame's sparks go?
A: After what the list held two frames ago: the count goes on from there. Slot 2577 holds a spark, and the spark at (320, 288) is not drawn (run a04).
Q: No barrier between the fill and the dispatch. Which stage stops?
A: Stage 4: validation layer 1.4.357 reports a `WRITE_AFTER_WRITE` hazard at `vkCmdDispatch`, 10 times, then stops reporting it (run a18).
Q: No barrier from the frame before. What does a run here show?
A: Nothing: every check passes (run a12). The framework waits for each frame's fence before the next starts, which hides it from the layer. Checked only by reading.
Q: How many sparks live after frame 0, frame 1, frame 119?
A: 32, 64 and 2577: at first nothing dies, and by frame 119 the deaths balance the births. The most, 2591, live after frame 114.

**Also required.** The option `--seed`, default 64 (the README's; the checks run with it). The set bound at the compute
bind point. `frame.Index()` cast to `uint32_t` for the push block. The first barrier from the frame before's compute
and vertex shaders, which both used the lists, to this frame's fill and compute shader.

**Write** the option and the frame's compaction.

@nudge
The fill writes with a transfer; the frame before's shaders read and wrote the lists. Which stages and accesses does
each barrier name on its two sides?

@nudge
`frame.Index()` is a `uint64_t`. What must it become before it goes in a `Step`?

@mine

@seen The same two of six: the compaction runs every frame now, and fills the lists, but nothing draws them yet: the picture is still the sky (Step 13).

## Step 13 · The strip: the list, a pixel a slot {think sim=13}

Two shaders and a graphics pipeline, and the draw: first the strip along the bottom, one pixel for each slot of the
list the frame wrote. A point list draws each vertex as a square of side `gl_PointSize` around it
([Lesson 23](lesson:23#step-1), Step 1). There is no vertex buffer: the vertex's index, `gl_VertexIndex`, says what it
is. Vertex 4096 + t is slot t. Slot 2576 on a target `W` = 512 by `H` = 512, `t` = 2576:

```
uint32_t rows = (4096u + W - 1u) / W;                    // 8: rows 504 to 511
uint32_t x = t % W;                                      // 16
uint32_t y = H - rows + t / W;                           // 509: slot 2576 is pixel (16, 509)
float cx = (x + 0.5f) / W * 2.0f - 1.0f;                 // -0.9355: in clip coordinates
float cy = (y + 0.5f) / H * 2.0f - 1.0f;                 // 0.9902
float back = (cx + 1.0f) / 2.0f * W;                     // 16.5: the viewport puts it at pixel 16's middle
```

A point of size 1 at a pixel's middle covers that pixel alone. A vertex with nothing to show is put at (-2, -2),
outside the clip volume: it draws nothing.

**The contract.** Vertex 4096 + t is a point of size 1 at slot t's pixel. White if slot t's `life` is not 0 and t is
below the count, red if its `life` is not 0 at or past the count, nothing if `life` is 0. Vertices below 4096 draw
nothing yet.

The fragment shader writes the colour it is given. The pipeline: a point list, the target's format, `Additive`
blending ([Lesson 21](lesson:21#step-15), Step 15), the set layout, and the target's size pushed to the vertex stage as
a `glm::vec2`. Each frame: a barrier from the compute shader's storage writes to the vertex shader's storage reads after
the dispatch; inside the rendering the pipeline, `SetViewportAndScissor`, the set, the size, and one draw of 8192
vertices.

@byhand
Q: Slots 0 and 2577: which pixels, and what do the checks expect there?
A: (0, 504), white; (17, 509), the sky: 2577 sparks fill slots 0 to 2576.
Q: The vertex shader never writes `gl_PointSize`. Which stage stops?
A: Stage 4: at `vkCreateGraphicsPipelines` validation layer 1.4.357 reports "PointSize is not written to, but Pipeline topology is set to VK_PRIMITIVE_TOPOLOGY_POINT_LIST." (run a14). The rule is Lesson 23's, `VUID-VkGraphicsPipelineCreateInfo-topology-08773`.
Q: The topology left at the builder's triangle list. What is drawn?
A: Every three vertices make a triangle: four checks fail (run a17).
Q: No barrier between the dispatch and the draw. Which stage stops?
A: Stage 4: a `READ_AFTER_WRITE` hazard at `vkCmdDraw`, reported 10 times (run a19).
Q: The draw binds the next frame's set. What is drawn?
A: Its binding 1 is the list the frame read: the picture is a frame late, and three checks fail (run a11).

**Also required.** `sparks.vert` reads binding 1 `readonly`. White added to the sky is white, each channel stopping at
255. The set bound again at the graphics bind point, since the compute bind point's set does not carry over.

**Write** `sparks.vert`, `sparks.frag`, the step `"draw pipeline"`, and the frame's barrier and draw.

@nudge
`gl_VertexIndex` is an `int`, and the strip's row a whole number. In what order do you make it a `float` and add 0.5?

@nudge
How many rows of 512 do 4096 slots need, and which row of a 512-high target is the first of them?

@mine

@seen Four of six: the strip is drawn, white from slot 0 to slot 2576 along the bottom, 2577 sparks with no gap and nothing past the count. The two checks of the spark at (320, 288) wait for Step 14, which draws the sparks.

## Step 14 · The sparks, as round points {think sim=14}

Vertex i below 4096 is spark i of the list the frame wrote: a disc 5 pixels across, coloured by its age. The spark the
checks read, in frame 119, is `s`, at (5132, 4620) sixteenths, 28 frames old of a life of 111 (the CPU's sparks of
Step 6 give it):

```
int32_t px = s.position[0] >> 4, py = s.position[1] >> 4;   // (320, 288): 5132 / 16 is 320.75, rounded down
uint32_t entry = std::min(s.age * 8u / s.life, 7u);      // 2: 224 / 111, the third eighth of its life
int red = std::min(250 + 11, 255), green = 160 + 14, blue = 60 + 26;   // 255, 174, 86: entry 2 added onto the sky
float u = (322.5f - (320.5f - 2.5f)) / 5.0f;             // 0.9: gl_PointCoord of pixel (322, 290), each way
float d = std::sqrt((u - 0.5f) * (u - 0.5f) * 2.0f);     // 0.566: more than 0.5, so it is discarded
```

A point covers the pixels whose middles are inside its square. An odd size at a pixel's middle puts the square's edges
halfway between pixels: 5 by 5 pixels, with no middle on an edge. `gl_PointCoord` says where in its square a fragment
is, 0 to 1 each way ([Lesson 23](lesson:23#step-2), Step 2). Discarding where it is more than 0.5 from (0.5, 0.5)
leaves a disc, the 25 pixels less the four corners:

@figure disc

**The contract.** Vertex i below the smaller of the count and 4096 is a point of size 5 at its position shifted right
by 4, coloured entry `min(age × 8 / life, 7)` of the README's eight over 255. The fragment shader discards a spark's
fragment more than 0.5 from the middle. Other vertices below 4096 draw nothing; the strip's points stay whole.

The vertex shader tells the fragment shader which points are discs with a `flat` output, so the rule is the sparks'
alone. Each entry is written as 8-bit values over 255, so the sums where sparks overlap are whole numbers on the
course's GPU, and the picture equals the CPU's at every pixel (Step 6).

@byhand
Q: The sparks drawn at size 1. Which check fails?
A: "5 pixels across": (322, 288) is the sky (run a13).
Q: No `discard`. Which check fails?
A: "Round": the corner (322, 290) is lit (run a15).
Q: Pixel (322, 288): is it kept?
A: Yes: `gl_PointCoord` is (0.9, 0.5), 0.4 from the middle.
Q: Which entry does a spark of life 111 reach at its last frame, age 110?
A: 880 / 111 is 7, the coldest: an integer division rounds down, and age stays below life, so the `min` with 7 is a guard, never 8.

**Also required.** `flat` on the `uint` output and input; the README's eight colours kept in the shader as 8-bit
values; the strip's points told by that output that they are not discs.

@details Deeper: why the spark's check allows 1
The specification 1.4.357 converts a colour to an 8-bit value by returning "one of the two unsigned binary integer
values with exactly b bits which are closest to the floating-point value r. Implementations should round to nearest."
(the fundamentals chapter, `renders/spec-1.4.357.txt`). "Should" is not "must": another GPU may land one off, so the
spark's checks allow 1. On the course's GPU every byte was exact (Step 6).
@end

**Write** the sparks in `sparks.vert`, and the disc in `sparks.frag`.

@nudge
`s.position >> 4` is an `ivec2`. What must it become before Step 13's sum turns a pixel into clip coordinates?

@nudge
How does the fragment shader know whether its point is a spark or a pixel of the strip?

@mine

@seen Every check passes: the fountain of frame 119, hot white sparks rising from the middle, cooling to orange and dark red as they fall, glowing where they overlap, and the list of 2577 along the bottom.

## Step 15 · App B: the app, and the keys {quick sim=15}

App B's first form is App A's Step 9 with other names: `main.cpp`, `Bars.hpp`, `Bars.cpp`, the class `Apps::Bars`,
with no `largePoints` (it draws nothing with a graphics pipeline). Its keys, the bars' heights, come from
`Common::CpuRandom`, which gives the same numbers for a seed on every machine and compiler:

```
CpuRandom random(64u);
std::vector<uint32_t> keys(256u);
for (uint32_t& k : keys)
    k = random.Below(256u);                              // keys: 123, 108, 209, 148, ...
uint32_t smallest = *std::min_element(keys.begin(), keys.end());   // 1
uint32_t largest = *std::max_element(keys.begin(), keys.end());    // 253
Colour grey = Colour::FromHex(0x4C566A);                // grey: 76, 86, 106 over 255, "not checked"
```

**The contract.** `Setup` makes a device with `ComputeOperations()`, refuses subgroups without basic and ballot
operations with `NotSupported`, logs the size and `256 /` the size, and makes the 256 keys from `--seed` (64), place 0
first. Each frame clears the target to `4C566A`, leaves it in `FinalLayout()`, and submits once.

The frame is a clear command, as Lesson 56's `Life` begins: `UNDEFINED` to `TRANSFER_DST_OPTIMAL`,
`vkCmdClearColorImage`, then `FinalLayout()`. The grey is the verdict's colour before any check (Step 20). Seed 64's
keys run from 1 to 253, 126 of them even, 161 different: many keys are equal, which is what stability is about.

**Write** App B's three files.

@mine

@seen Stopped at stage 3: the spec names `Shaders/bars.comp`, which Step 17 writes.

## Step 16 · The buffers, the picture, and the pipeline {think sim=16}

Two more steps of `Setup`. A sort of 256 keys in shared memory needs all 256 invocations in one group, so first the
question whether this GPU allows a group that big. Core Vulkan promises 128 invocations a group, and the framework
accepts a Vulkan 1.3 device ([Lesson 55](lesson:55#step-5), Step 5). `physical` is lavapipe again:

```
ComputeLimits limits = QueryComputeLimits(physical);     // limits.maxWorkGroupInvocations: 1024
std::vector<std::string> problems = ValidateDispatch({1u, 1u, 1u}, {256u, 1u, 1u}, limits);   // empty
uint32_t width = 2u * 256u, height = 9u * 52u;           // 512 x 468: two columns a bar, nine bands of 52 rows
VkDeviceSize sorted = 256u * 2u * sizeof(uint32_t);      // 2048 bytes: a key and a place for each of 256
```

`QueryComputeLimits` and `ValidateDispatch` are [Lesson 55](lesson:55#step-11)'s (Steps 10 and 11). The picture is an
image of the app's own. The shader stores to it and a blit puts it on the target, as Lesson 63's mosaic (its Step 14),
because the target with `--window` has no storage usage ([Lesson 56](lesson:56#step-3), Step 3).

**The contract.** `"resources"` refuses a target smaller than 512 × 468 with `InvalidArgument`, then makes the keys'
`HostBuffer`, the sorted buffer of 2048 bytes (`HostCached`), and the picture, 512 × 468 `R8G8B8A8_UNORM`, storage and
transfer source. `"pipeline"` refuses a problem from `ValidateDispatch` with `NotSupported`, then makes the set and the
compute pipeline of `bars.comp`.

The set: binding 0 the keys, binding 1 the sorted buffer, binding 2 the picture's view in `GENERAL`, the layout a
storage image is written in, all for the compute stage. One set from an allocator of two buffers and one image. The
keys go up once ([Lesson 15](lesson:15#step-19), Step 19); the sorted buffer is for the CPU to read, as
[Lesson 53](lesson:53#step-2), Step 2 reads back.

@byhand
Q: A GPU whose `maxComputeWorkGroupInvocations` is 128, the minimum. What does `"pipeline"` return?
A: `Failed` with `NotSupported` and `ValidateDispatch`'s sentence: "local size 256 x 1 x 1 is 256 invocations, more than maxComputeWorkGroupInvocations, 128 (VUID-RuntimeSpirv-x-06432)". The course's GPU takes 1024, so this is checked only by reading.
Q: `--width 512 --height 400`. What happens?
A: `"resources"` refuses with `InvalidArgument`: 400 is less than 468. Every run here is 512 by 512: checked only by reading.
Q: Where does the picture land on a 512 × 512 target?
A: At (0, 22): (512 − 512) / 2 across, (512 − 468) / 2 down.

**Also required.** Bindings as the shader declares them (`VUID-VkComputePipelineCreateInfo-layout-07988`); the steps
`"resources"` and `"pipeline"` after `"keys"`.

**Write** the steps `"resources"` and `"pipeline"`.

@nudge
`ValidateDispatch` returns a list of sentences. What does `Setup` return when the list is not empty?

@nudge
App A's `MakeSets` (Step 10) made a layout, an allocator and a written set. What is one more here?

@mine

@seen Still stopped at stage 3: `Shaders/bars.comp` comes next.

## Step 17 · The bars as given, on the target {think sim=17}

`Source/Shaders/bars.comp`, in a first form: one invocation a place. Each puts its key and its place in shared memory,
paints its bar as given into band 0 of the picture, and writes it, unsorted, to the sorted buffer. The bar at place
`place` = 0, key `key` = 123, the first of the bars as given:

```
int height = 4 + int(key) * 44 / 255;                     // 25: rows 23 to 47 of its band
int red = int(key), green = 255 - std::abs(2 * int(key) - 255), blue = 255 - int(key);   // 123, 246, 132
uint32_t left = 2u * place;                              // 0: columns 0 and 1
int top = (512 - 468) / 2;                               // 22: the picture's first row on the target
```

Blue for key 0, green in the middle, red for 255, all whole numbers over 255, so the checks know each byte. The place is
Lesson 62's, `gl_SubgroupID × gl_SubgroupSize + gl_SubgroupInvocationID`: Vulkan promises it when the subgroups are full
([Lesson 62](lesson:62#step-2), Step 2), and 256 is a multiple of every subgroup size up to 128.

The picture's bands, and the rows of one band:

@figure bands

**The contract.** Each invocation sets `keyAt` and `fromAt` at its place to its key and its place, paints its bar's two
columns of band 0 as the figure shows, and writes its pair to the sorted buffer. The frame dispatches one group and
blits the picture onto the target, cleared as at Step 15, at (0, 22).

@byhand
Q: Keys 0 and 255: how tall, and what colour?
A: 4 pixels, blue (0, 0, 255); 48 pixels, red (255, 0, 0).
Q: Which rows of the target hold band 1, and on which does its bars' bottom row lie?
A: Rows 74 to 125; the bottom row is 121 (74 + 47), the row "the first pass" reads.
Q: The place taken from `gl_LocalInvocationIndex`. What does a run here show?
A: Every check passes, at subgroups of 8 and of 4 (runs b12): the two agree on this GPU, which Vulkan does not promise. Checked only by reading.

**Also required.**

- Local size 256; binding 0 `readonly`, binding 1 `writeonly`, binding 2 `rgba8` `writeonly`; shared `keyAt` and
  `fromAt`, 256 `uint`s each; every pixel of the band painted, so nothing needs clearing.
- The picture in `GENERAL` while the shader stores to it, then in `TRANSFER_SRC_OPTIMAL` for the blit, a move that waits
  for the shader's stores.
- A barrier from the clear to the blit, since both write the target; the blit `VK_FILTER_NEAREST`.

**Write** `bars.comp`'s first form, and the frame's dispatch and blit.

@nudge
`abs()` of an `int` is GLSL's. Why is the green worked out in `int`, not `uint`?

@nudge
Which invocation writes the sorted entry for place 126?

@mine

@seen Stopped at stage 3: the shader has no ballot and no workgroup barrier yet, which Step 18 brings. The picture is checked once stage 3 passes.

## Step 18 · One pass {think sim=18}

`bars.comp`: a loop of passes, for now one, by bit 0, Step 1's stable split. Sixteen keys in two subgroups of 8,
3 0 6 5 2 1 4 4 and 1 6 0 3 5 2 2 0, show the counts; place 11 holds the key 3, odd:

```
uint32_t mask0 = 0b11010110u, mask1 = 0b11100110u;      // the two subgroups' ballots of "bit 0 is 0"
uint32_t zeros[2] = {5u, 5u};                            // each subgroup's count, written by its elected invocation
uint32_t all = zeros[0] + zeros[1];                      // 10: the ones start at place 10
uint32_t place = 11u;                                    // key 3, odd: subgroup 1, invocation 3
uint32_t before = std::popcount(mask1 & ((1u << 3u) - 1u)) + zeros[0];   // 7: 2 in its subgroup, 5 in subgroup 0
uint32_t to = all + (place - before);                    // 14: after the 10 zeros and the 4 ones before it
```

Each subgroup's count of zeros goes into shared memory, `zeros[256]`, at its `gl_SubgroupID`: a group of 256 has at
most 256 subgroups, and only the first `gl_NumSubgroups` are read. A pass needs Step 4's two workgroup barriers (its
figure draws one pass).

**The contract.** Each pass b moves every key, with the place it came from, to its place in a stable split by bit b,
counted with one ballot a subgroup, and paints band b + 1. Step 4's two workgroup barriers keep the reads, the counts
and the writes apart.

The loop runs b from 0 while below a constant, 1 here, so that Step 19 changes one number. After the loop the sorted
entry is written as before.

@byhand
Q: Place 13 holds the key 2. Where does it go?
A: Place 7: 2 zeros before it in subgroup 1, plus subgroup 0's 5.
Q: The zeros before a key from `subgroupBallotInclusiveBitCount`. What changes?
A: Every zero goes one place late. In run b07 the first pass's band, "never steps down" and the verdict fail: 114 of 256 keys differ.
Q: The subgroups before left out: only the zeros in the key's own subgroup. Where does place 11's key go?
A: 10 + (11 − 2) = 19, past the end of 16. In the group of 256 the ones run past the shared arrays: a write out of bounds. {os|Here the program crashed at stage 4 in each of three runs|On Windows the program crashed at stage 4 in each of three runs. On Linux it never crashed, and five of the six checks failed in each of the three} (run b08, Step 7).
Q: The elected invocation writes its count at `gl_SubgroupInvocationID`, which is 0 for every elected one. What then?
A: Every subgroup writes entry 0, and entries 1 to 31 are never written: what they hold is whatever shared memory held. {os|Here the program crashed at stage 4 in each of three runs|On Windows the program crashed at stage 4 in each of three runs. On Linux it never crashed, and all six checks failed in each of the three} (run b09).
Q: 32 written in for `gl_NumSubgroups`. Does a run here see it?
A: Not at subgroups of 8, where a group of 256 has 32: every check passes (run b11). At subgroups of 4 it has 64, and every check fails (the run at subgroups of 4).
Q: Either `barrier()` left out. What do the runs show?
A: Without the second, five checks fail (run b05). Without the first, the counts are read before they are written, and {os|the program crashed|all six checks fail} (run b06). Both are races. In three runs {os|here|on Windows} b05 failed the same five checks each time, and b06 crashed {os|each time, though not always with the same exit code (Step 7)|the program each time}; another GPU may differ. With both left out, stage 3 stops: its check looks for `OpControlBarrier` (run b19).

**Also required.** `subgroupBallot(zero)` taken by every invocation, before any `if`. Stage 3's "Each pass counts with a
ballot" looks for `OpGroupNonUniformBallot`, and stops a count made with `subgroupExclusiveAdd` and `subgroupAdd`
(run b10), which is right but not this lesson's tool. Both `barrier()`s outside any `if`.

**Write** the pass in `bars.comp`.

@nudge
The place a key goes to is another invocation's. When must the key be read into a local: before or after the first
`barrier()`?

@nudge
A one goes after all the zeros. How many ones are before it, from its place and the zeros before it?

@mine

@seen All five stages run, and one check of six passes: band 1, the bars after the pass by bit 0, the even keys first, in their order. Bands 2 to 8 are black: no pass writes them yet, and the picture's memory held nothing here (an image's contents start undefined: on another GPU they may be anything). The frame is grey: nothing is checked yet.

## Step 19 · Eight passes {quick sim=19}

A key from 0 to 255 has eight bits, and a stable split by each, the lowest first, sorts them (Step 2). Step 2's four
keys, split on the CPU with `std::stable_partition`, which puts the elements its test holds for first, each set in its
order:

```
std::vector<uint32_t> keys = {5, 2, 6, 3};
std::stable_partition(keys.begin(), keys.end(), [](uint32_t k) { return (k & 1u) == 0u; });        // 2, 6, 5, 3
std::stable_partition(keys.begin(), keys.end(), [](uint32_t k) { return ((k >> 1) & 1u) == 0u; }); // 5, 2, 6, 3
std::stable_partition(keys.begin(), keys.end(), [](uint32_t k) { return ((k >> 2) & 1u) == 0u; }); // 2, 3, 5, 6: sorted
```

**The contract.** The pass runs eight times, bit 0 first. Band 8 and the sorted buffer then hold the bars sorted, equal
keys in the order they had.

Measured: one pass only, every check but the first pass's fails (run b03); the highest bit first, all six fail
(run b01). Nothing else changes: the workgroup barrier at the end of a pass is what lets the next one read.

**Write** the number of passes.

@mine

@seen Five of six: every band is drawn, band 8 a smooth ramp from blue to red, and under each run of equal heights the greys of where they came from rise. The frame is still grey: the check comes at Step 20.

## Step 20 · The check {think sim=20}

The [[reference]]: the CPU's own stable sort, written from what a stable sort means, not from the shader's passes, so
that a shader mistake is not repeated in the check ([Lesson 53](lesson:53#step-2), Step 2). Four keys:

```
std::vector<uint32_t> keys = {3, 1, 3, 0};
std::vector<uint32_t> places(4u);
std::iota(places.begin(), places.end(), 0u);            // places: 0, 1, 2, 3
std::stable_sort(places.begin(), places.end(), [&](uint32_t a, uint32_t b) { return keys[a] < keys[b]; }); // 3, 1, 0, 2
std::vector<uint32_t> expected;
for (uint32_t from : places)
{
    expected.push_back(keys[from]);
    expected.push_back(from);
}                                                        // expected: 0, 3, 1, 1, 3, 0, 3, 2
Colour match = Colour::FromHex(0x2E9E5B);               // match: 46, 158, 91 over 255, green
```

The two 3s keep their order: place 0's before place 2's. Places are compared as well as keys, because a sort can put
every key right and carry the wrong bar with it, which only the places show.

**The contract.** `MakeKeys` also keeps `expected_`, each place's key and where it came from, by `std::stable_sort`.
Frame 1 first reads the 256 pairs frame 0 sorted, after `Invalidate`, counts the keys and places that differ, logs
both, and clears the frame to green `2E9E5B` for none, red `D62828` for any. Each frame records a host-read barrier
after the dispatch.

When the check reads:

@figure check

The barrier is `RecordHostReadBarrier` ([Lesson 26](lesson:26#step-15), Step 15), from the compute shader's storage
writes to the host's reads. `Invalidate` ([Lesson 16](lesson:16#step-13), Step 13) then makes the GPU's writes visible
where the memory is not coherent.

@details Need a reminder? std::iota and std::stable_sort
`std::iota(first, last, 0u)`, from `<numeric>`, fills a range with 0, 1, 2 and so on. `std::stable_sort(first, last,
less)`, from `<algorithm>`, sorts by `less` and keeps equal elements in the order they had; `std::sort` need not.
@end

@byhand
Q: The two 3s swapped in the GPU's result. What do the two counts say?
A: 0 keys differ, 2 places differ: the verdict is red.
Q: The [[reference]] made with `std::sort`. What does a run here show?
A: The GPU is right, but the verdict is red: 0 of 256 keys and 95 of 256 places differ, for MSVC's `std::sort` put equal keys in another order (run b13).
Q: The check made in frame 0, before any sort. What does it read?
A: Nothing of the sort: 256 of 256 keys differ, and the verdict is red (run b14).
Q: `Invalidate` left out, or the host-read barrier. What does a run here show?
A: Every check passes (runs b16, b17): the memory of the course's GPU is coherent, and the layer does not see host reads. Checked only by reading.

**Also required.** An `enum class` of your own for the verdict (not checked, match, mismatch), the frame's colour
chosen from it. Keys at the even entries and places at the odd ones, all 256, compared exactly. `std::memcpy` of 512
`uint32_t`s from `MappedData()`.

**Write** the [[reference]], `Check`, and the verdict's colour.

@nudge
Which frame's capture can show the verdict, if the check reads what frame 0 sorted?

@nudge
The sorted buffer holds pairs. Which entries are keys, and which places?

@mine

@seen Every check passes: the sort in nine bands, and the frame green, the GPU's sort equal to the CPU's at every key and every place.

# Run it

## Step 21 · Run it {quick}

```
RunApps.bat 64
```

**Done when** both apps pass all five stages. `RunApps` was run on this machine with lavapipe, whose subgroups are 8
wide, and the course's [[reference]] framework in place of yours (What you see now, at each step). Both apps also passed
at subgroups of 4 (Step 7). No run here used a hardware GPU, whose subgroups may be 16 to 128 wide.

Then play: App A takes `--frames 300` (the fountain long after it filled), or another `--seed`; App B another `--seed`,
for which the picture's checks were not worked out, but the verdict is.

@box At work
A ballot's compaction across a dispatch is how a GPU makes a list it cannot size in advance: the objects that survive
culling, the particles still alive, the triangles that face the camera. It writes them with no gaps for a later pass
to read, with one [[atomic]] add a subgroup. A GPU radix sort in real code has this lesson's shape, scaled up: more
bits a pass, so a pass counts 16 or 256 digits rather than two. Its many groups then need a count over the whole
dispatch between passes. Its tests check stability on its own, with a payload such as App B's places.
@end

# Where this shows up next

- [Lesson 65](lesson:65) turns to the engine again: the render graph, part one.
- [Lesson 111](lesson:111) comes back to sorting on the GPU, and to batching after culling.
