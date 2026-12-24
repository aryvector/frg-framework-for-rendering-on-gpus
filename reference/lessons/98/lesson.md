lesson: 98
title: Multi-pass orchestration
emoji: 🎼
kind: Engine
shape: 4
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 97, about ten minutes. A colleague halves a G-buffer's normal into an RGBA8 UNORM target, and
every normal comes back wrong. Before you open a hint, say what a UNORM target holds of a value below 0.

@fixit 97a

# Before you start

@outcome
One plan for a whole frame: which passes run, each resource's life over them, and which resources share memory.
Measured first, on the course's GPU: a frame of five compute passes, planned, each image bound to its slot's memory and
run; then the same plan with an output's life ending at its last write. Then `FramePlan.cpp`: the passes that run, the
plan, and a check of the plan that works its lives out again.

**Time:** about two hours. Ten minutes of warm-up, thirty-five of reading with measurements, then three steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A whole frame {background}

**What it is for.** A frame is many passes, and the images they write take memory. Lesson 65 found which passes a frame
needs and how long each resource lives; Lesson 94 put targets in memory by their lives. This lesson joins the two into
one plan for the frame, and adds what only the whole frame knows.

**Where it sits.** A *pass* is one piece of a frame's work, and a *resource* an image or buffer it reads or writes,
named by a number ([Lesson 65](lesson:65#step-1), Step 1). In FRG a pass is a `PassDescription`, a name and a list of
`ResourceUse`. Each entry is a resource's number and an `Access`: `Read`, `Write`, or `ReadWrite` (reads what is there
and writes back, as blending does). This lesson's frame, five compute passes:

```
std::vector<PassDescription> frame = {
    {"gradient", {{0u, Access::Write}}},
    {"mask",     {{1u, Access::Write}}},
    {"debug",    {{0u, Access::Read}, {2u, Access::Write}}},
    {"combine",  {{0u, Access::Read}, {1u, Access::Read}, {3u, Access::Write}}},
    {"legend",   {{0u, Access::Read}, {1u, Access::Read}, {4u, Access::Write}}},
};
```

The resources: 0 a gradient, 1 a mask, 2 a debug [[view]] of the gradient, 3 the scene, 4 a legend. The scene and the
legend are the frame's *outputs*: the resources the frame keeps. What reads an output, a present or a readback, comes
after the frame, where the graph cannot see it.

@figure frame_intro

A {{side-effect pass|side-effect-pass|side-effect passes|A pass that must run for what it does outside the frame, such as a readback the CPU reads or a timestamp query, whatever it writes.}}
must run for what it does outside the frame, whatever it writes. A readback declared as a pass of the graph is one: it
copies an image into a buffer the CPU reads, and no pass reads that buffer.

A {{history resource|history-resource|history resources|A resource the next frame reads, such as last frame's picture for reprojection: it keeps its contents, and its memory, between frames.}}
is read by the next frame: last frame's picture, say, which the next frame compares with its own. Its contents must
survive from one frame to the next, so its memory is its own.

## Step 2 · Measured: the frame, planned and run {background}

The frame of Step 1 on 128 by 128 RGBA8 [[storage images]] ([Lesson 56](lesson:56#step-3), Step 3), the scene and the
legend kept. The measuring program plans it with its own copy of this lesson's planner, in plain C++, with no
side-effect pass and no history; the lines "the order" and "slots" are what that copy worked out. A *slot* is a block
of memory that resources whose lives do not meet use in turn ([Lesson 65](lesson:65#step-5), Step 5). The memory is
shared for real: one allocation a slot, each image bound at offset 0 of its slot's. Then the passes run, each a
*dispatch* of its compute shader ([Lesson 55](lesson:55#step-1), Step 1). A barrier follows each: a command that makes
the next dispatch wait for the writes before it ([Lesson 26](lesson:26#step-2), Step 2). Then the scene is read back.

Validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318), its synchronization validation on,
shader reads and writes included. It reports a hazard where nothing orders a read or write after an earlier write
([Lesson 26](lesson:26#step-2), Step 2). The program's own messenger takes the layer's errors only and lets each
reported call go on; "the layer: nothing" means no error (`renders/measure98.cpp`, built and run by
`renders/make.py`; its output is `renders/make.out`):

@terminal renders/make.out 1-10

The debug pass was left out, and its [[view]] given no memory. The gradient and the mask are read until the last pass;
the scene and the legend, both outputs, live to the end. No two of the four can share: four slots, 262144 bytes. The
scene came out right: in each of its 16384 pixels, no channel more than 1 away (of 0 to 255) from what the combine
pass should write.

262144 bytes over four slots is 65536 an image: 128 × 128 pixels × 4 bytes (arithmetic; the program prints only the
totals). This was not run on a real GPU, which may ask for more bytes an image.

## Step 3 · Measured: an output dead at its last write {background}

The same plan with the scene's life ending at its last write, the combine pass:

@terminal renders/make.out 11-18

The legend, first used in the last pass, took the scene's slot: three slots, 196608 bytes, a quarter saved. It wrote
over the finished scene: every one of the 16384 pixels of the scene read back was the legend's, no channel more than 1
away. At (64, 64): 129 0 128, where the scene is 129 129 64.

The layer reported no error, and the synchronization was right: a barrier after every pass. The plan gave the scene's
memory to the legend: the scene was read back after the legend wrote that memory, and from then on the specification
promises nothing about the scene's bytes. On lavapipe they were the legend's.

@details Deeper: what the specification says, and the "must" the program broke
The two images were made without `VK_IMAGE_CREATE_ALIAS_BIT`. For such images the specification (Vulkan-Docs 1.4.357,
"Memory Aliasing") says: "writes via one alias make the contents of memory partially or completely undefined to the
other alias". Then: "If any image subresources are made undefined due to writes to an alias, then each of those image
subresources must have its layout transitioned from VK_IMAGE_LAYOUT_UNDEFINED to a valid layout before it is used"
(the sentence goes on with other starting layouts). The legend's first use, from `VK_IMAGE_LAYOUT_UNDEFINED`, keeps that
rule. The program took the scene from `VK_IMAGE_LAYOUT_GENERAL` to `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL` and copied
it: a "must" broken, with no error from layer 1.4.357 for that either.
@end

The same program with the barrier after each pass left out (`renders/control.out`) got, in each case, two reports from
layer 1.4.357, both `SYNC-HAZARD-READ-AFTER-WRITE`, at a dispatch that reads an image an earlier dispatch wrote.
`renders/control.words.out` keeps the first one's words: "READ_AFTER_WRITE hazard detected". So the layer sees a
missing barrier, and only a check of the plan can say it is wrong.

## Step 4 · The walk back, one rule again, one new {background}

Lesson 65's walk ([Lesson 65](lesson:65#step-4), Step 4) finds the passes a frame needs. It goes from the last pass
back, with a set: the resources whose value is still needed, at first the outputs. A pass that writes (`Write` or
`ReadWrite`) a resource in the set is needed. It then takes out of the set what it writes with `Write`, and puts in
what it reads (`Read` or `ReadWrite`). A pass that is not needed changes nothing. Step 1's frame, walked:

| Pass, from the last back | Writes a resource in the set? | Needed | The set after it |
|---|---|---|---|
| (start: the outputs) | | | 3 4 |
| 4 legend: reads 0 1, writes 4 | 4 | yes | 0 1 3 |
| 3 combine: reads 0 1, writes 3 | 3 | yes | 0 1 |
| 2 debug: reads 0, writes 2 | no | no: culled | 0 1 |
| 1 mask: writes 1 | 1 | yes | 0 |
| 0 gradient: writes 0 | 0 | yes | none |

The debug pass reads the gradient, which is needed, and is still culled: only a write makes a pass needed.

The rule again: writes out first, then reads in. It decides one case, a pass that declares a read and a write of one
resource: an in-place [[filter]], such as a blur of the lit image into itself. Out first, then in, and the lit image is
needed from before the blur, so the pass that made it runs. The other way round, that pass is culled and the blur reads
an image nothing wrote:

@figure walk

The new rule: a side-effect pass is needed whatever it writes, and its reads go into the set like any needed pass's, so
they keep the passes that wrote them.

## Step 5 · What the framework decides {background}

- **The live passes**: Step 4's walk, side-effect passes live whatever they write; the live passes in declaration
  order, which Lesson 65 showed is a valid order.
- **The plan**: each used resource's life over that order; outputs to the end; history loading its contents; Lesson
  94's `PlanAliases`; unused resources no slot.
- **Its check**: every way the plan cannot run correctly on its frame, one line each.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/FrameGraph/FramePlan.cpp` (new) | the live passes; the plan; its check | 7 to 9 |

The file's functions go in the module's namespace, `FRG::FrameGraph`, like Lesson 65's and Lesson 94's, so it needs no
`using` line: it uses no other module. It starts with the module's `Pch.hpp`, then `FrameGraph/FramePlan.hpp`.
`FramePlan.hpp` is given, with `FramePlan` and the messages the check gives. Run `TestEngine.bat 98` before writing
anything. All 17 tests wait:

@terminal sim/step-0.txt 4-51

# Part 3 · Build it

## Step 7 · The live passes {think sim=7} `std::vector<uint32_t> LivePasses(const std::vector<PassDescription>& passes, const std::vector<uint32_t>& outputs, const std::vector<uint32_t>& sideEffectPasses);`

`LivePasses` says which passes of the frame run: Step 4's walk, with side-effect passes. It returns the numbers of the
live passes. Step 1's frame, run:

```
std::vector<uint32_t> live = LivePasses(frame, {3u, 4u}, {});       // live: 0 1 3 4. debug, pass 2, culled
std::vector<uint32_t> forced = LivePasses(frame, {3u, 4u}, {2u});   // forced: 0 1 2 3 4. debug a side-effect pass
std::vector<uint32_t> none = LivePasses(frame, {}, {});             // none: empty. nothing kept, nothing forced
```

**The contract.** From the last pass back, the set starting as `outputs`, a pass is live when it is in
`sideEffectPasses` or writes a resource in the set. A live pass takes out its `Write`s, then puts in its `Read`s and
`ReadWrite`s. The live passes' numbers come back in declaration order; with none, an empty list.

More cases, each a test's:

| Passes | Outputs; side-effect passes | Result | Why |
|---|---|---|---|
| `a` writes 0; `b` reads 0, writes 1; `c` reads 1, writes 2; `out` writes 3 | 3 | 3 | `c` is not live, so its read keeps nothing: culling reaches back along a chain |
| `produce` writes 0; `readback` reads 0; `out` writes 1 | output 1; side-effect pass 1 | 0 1 2 | the readback runs, and its read keeps `produce` |
| `first` writes 0; `second` writes 0; `read` reads 0, writes 1 | 1 | 1 2 | `second` overwrites 0 before anything reads it |
| `render` writes 0; `filter` reads 0 and writes 0 | 0 | 0 1 | out first, then in |
| `clear` writes 0; `blend` uses 0 with `ReadWrite` | 0 | 0 1 | a blend reads what is there |
| `produce` writes 0; `accumulate` uses 0 with `ReadWrite`, writes 1 | 1 | 0 1 | 0 is no output; `accumulate`'s read keeps `produce` |

@byhand
Q: A version that walks from the first pass forward. What is `live`?
A: 3 4. `gradient`, `mask` and `debug`, met first, write nothing in the set; `combine` and `legend` put 0 and 1 in too late. Fifteen tests fail ("7 live: first pass forward" in `renders/mutations.out`).
Q: A version that puts in a pass's reads before it takes out its writes. The `render` and `filter` row?
A: 1. `filter`'s read puts 0 in, its write takes it out again, and `render` is culled ("7 live: reads before writes").
Q: A version in which a pass that is not live still changes the set. The chain's row?
A: 0 1 3. `c`, not live, still puts 1 in, so `b` and then `a` look needed ("7 live: a pass not live changes the set").
Q: A version in which a pass that only reads a needed resource is live too. What is `live`?
A: 0 1 2 3 4. `debug` reads the gradient, which is in the set when the walk reaches it. Six tests fail ("7 live: read-only pass live").

**Write** `LivePasses`, the first function of `FramePlan.cpp`.

@details Need a reminder? std::set
`std::set<uint32_t> s{3u, 4u};` holds each value once. `s.insert(5u)` adds 5 if it is not there; `s.erase(3u)` takes 3
out if it is; `s.count(4u)` is 1 when 4 is there, else 0. A set can be made from a vector's `begin()` and `end()`.
@end

@details Need a reminder? Counting down with an unsigned index
`for (size_t i = n; i-- > 0;)` visits n − 1 down to 0, then stops, and visits nothing when n is 0.
`for (size_t i = n - 1; i >= 0; --i)` never stops: an unsigned `i` is always `>= 0`, and below 0 it wraps round to a
huge number.
@end

@nudge
A pass is live for what the passes after it need. Which passes must be judged before it, and which way does the loop
go?

@nudge
`filter` reads and writes 0. Which of its two changes to the set must come last, so that `render` still runs?

@nudge
The walk gives its verdicts last pass first. How do the live passes come back in declaration order?

@mine

@seen Six of the 17 pass: every test of `LivePasses`.

## Step 8 · The plan {think sim=8} `FramePlan PlanFrame(const std::vector<PassDescription>& passes, const std::vector<uint32_t>& outputs, const std::vector<uint32_t>& sideEffectPasses, const std::vector<uint32_t>& history, const std::vector<VkDeviceSize>& bytes);`

`PlanFrame` makes the frame's `FramePlan`: the passes that run, each resource's life over them, and the memory. `bytes`
gives one size per resource, and so says how many resources the frame has. Two functions do most of the work, both
from earlier lessons. `ResourceLifetimes` ([Lesson 65](lesson:65#step-11), Step 11) gives each resource its first and
last position in an order, or nothing when no pass of the order touches it. `PlanAliases`
([Lesson 94](lesson:94#step-9), Step 9) takes a list of `TargetLifetime`s, each `{firstPass, lastPass, bytes,
loadsPreviousContents}`, and gives each a slot (Step 2). Both on Step 1's frame:

```
std::vector<std::optional<Lifetime>> lives = ResourceLifetimes(frame, {0u, 1u, 3u, 4u});
// lives: gradient {0, 3}, mask {1, 3}, debug empty, scene {2, 2}, legend {3, 3}: positions in the order
AliasPlan a = PlanAliases({{0u, 3u, 65536u, false}, {1u, 3u, 65536u, false}, {2u, 2u, 65536u, false}, {3u, 3u, 65536u, false}});
// a.slotOf: 0 1 2 2. the scene is done at 2, so the legend takes its slot     a.totalBytes: 196608
```

That is Step 3's plan. `PlanFrame` adds the frame's two changes before it calls `PlanAliases`:

```
std::vector<VkDeviceSize> bytes(5, 65536u);                  // each image 128 x 128 pixels x 4 bytes (Step 2)
FramePlan plan = PlanFrame(frame, {3u, 4u}, {}, {}, bytes);
// plan.order: 0 1 3 4                plan.used: yes yes no yes yes
// plan.lifetimes: gradient {0, 3}, mask {1, 3}, scene {2, 3}, legend {3, 3}, each of 65536 bytes
// plan.slotOf: 0 1 none 2 3          none is UINT32_MAX: the debug view gets no memory
// plan.slotBytes: 65536 65536 65536 65536          plan.totalBytes: 262144
```

@figure frame

**The contract.** `order` is what `LivePasses` gives; `used`, `lifetimes` and `slotOf` have one entry per entry of
`bytes`. A resource a live pass touches is used, its lifetime the positions `ResourceLifetimes` gives over `order` and
its bytes: an output's `lastPass` is the order's last position, a history resource loads its previous contents. The
used resources, lowest number first, go to `PlanAliases`; each gets the slot it was given, and `slotBytes` and
`totalBytes` are the planner's. An unused resource: `used` false, an empty `TargetLifetime`, `slotOf` `UINT32_MAX`.

More cases:

| The frame | Result | Why |
|---|---|---|
| `reproject` reads 0, writes 1; `store` reads 1, writes 0; `other` writes 2. Outputs 0 and 2, history 0, 4096 bytes each | 0 is `{0, 2}`, loading; `slotOf` 0 1 1 | history: a slot of its own (a test) |
| one pass, `a`, writes 0; output 0; two sizes | `used` yes no; three lists of 2 entries | one entry per size (a test) |
| Step 1's frame, no outputs | `order` empty, nothing used, no slot, `totalBytes` 0 | nothing live; no test has it |

@byhand
Q: A version that leaves an output's life at its last write. What are `plan.slotOf` and `plan.totalBytes`?
A: 0 1 none 2 2, and 196608: Step 3's plan, which lost the scene. Three tests fail ("8 plan: output to its last write" in `renders/mutations.out`).
Q: A version that makes the lifetime from the passes' numbers, not their positions. The gradient's?
A: `{0, 4}`: the legend is pass 4, at position 3. Four tests fail ("8 plan: pass numbers for positions").
Q: A version that sizes the three lists by what `ResourceLifetimes` gives. The one-pass row?
A: One entry each, where the test wants two: `ResourceLifetimes` stops at the largest resource a pass uses ("8 plan: lengths from the lifetimes").
Q: A version that never marks history. What changes in the first row's slots?
A: Nothing: 0 1 1 either way, since 0 is an output and lives to the end anyway. Only the test's check of `loadsPreviousContents` fails ("8 plan: history ignored").

**Write** `PlanFrame`.

@details Need a reminder? std::optional
`std::optional<Lifetime>` holds a `Lifetime`, or nothing ([Lesson 06](lesson:6#step-10), Step 10). `if (o)` asks
whether it holds one, and `o->first` reaches into one that does.
@end

@nudge
How many entries must `used`, `lifetimes` and `slotOf` have, and which argument says so? Can `ResourceLifetimes`'s
list be shorter?

@nudge
`PlanAliases` gives slots in the order of the list you hand it, not by resource number. What must you keep beside that
list to hand each slot back?

@mine

@seen Ten of the 17 pass: `PlanFrame`'s four tests too. The frame's test, "fits in four targets' memory", also runs
Step 9's check, so it waits for Step 9.

## Step 9 · Its check {think sim=9} `std::vector<std::string> ValidateFrame(const std::vector<PassDescription>& passes, const FramePlan& plan, const std::vector<uint32_t>& outputs, const std::vector<uint32_t>& history);`

`ValidateFrame` checks a plan against the frame it is for, and returns every way the plan cannot run correctly, one
sentence each. It is given no sizes and no side-effect passes. Step 3's plan, made by hand from Step 8's:

```
FramePlan plan = PlanFrame(frame, {3u, 4u}, {}, {}, std::vector<VkDeviceSize>(5, 65536u));   // Step 8's plan
std::vector<std::string> ok = ValidateFrame(frame, plan, {3u, 4u}, {});   // ok: empty
plan.lifetimes[3].lastPass = 2u;   // Step 3's mistake, in the plan's own lives: the scene done at position 2
plan.slotOf[4] = plan.slotOf[3];   // and the memory that frees given to the legend: slot 2
std::vector<std::string> lines = ValidateFrame(frame, plan, {3u, 4u}, {});
// lines[0]: "resources 3 and 4 share slot 2 and are both live in pass 'legend'"
```

Worked out again, the scene, an output, lives from position 2 to 3, and the legend from 3 to 3. Both are live at
position 3, the pass `legend`. The plan's own lives, which end the scene at 2, agree with its mistake.

**The contract.** Every way the plan cannot run on this frame, one line each, in the order of the two tables below.
The lives it judges are worked out again from `passes` over `order`, with Step 8's two changes, never the plan's.

More cases, each a test's, in the order the lines come. On Step 8's plan:

| What is checked | The change | Lines |
|---|---|---|
| shape: the length of `slotOf` | the last entry of `slotOf` removed | "the plan has 4 resources' slots, used for 5" |
| shape: the length of `lifetimes` | the last entry of `lifetimes` removed | "the plan has 4 resources' lifetimes, used for 5" |
| shape: each pass of `order` in the frame | pass 9 added to `order` | "the plan runs pass 9, the frame has 5" |
| each used resource, by number: its slot one the plan has | the legend in slot 7 | "resource 4 is in slot 7, the plan has 4" |
| and as large as its lifetime's bytes | slot 2 shrunk to 32768 bytes | "slot 2 holds 32768 bytes, resource 3 needs 65536" |

Then, on other frames, each planned by `PlanFrame`:

| What is checked | The frame | Lines |
|---|---|---|
| each pass of `order` in turn: a read (`Read` or `ReadWrite`) of what no pass before it wrote, history counting as written | `use` reads 0, writes 1; output 1 | "pass 'use' reads resource 0, which no live pass before it writes"; with 0 as history, none |
| the same | `filter` reads 0 and writes 0; `out` reads 0, writes 1; output 1 | "pass '[[filter]]' reads resource 0, which no live pass before it writes" |
| the same | `blend` uses 0 with `ReadWrite`; `out` reads 0, writes 1; output 1 | "pass 'blend' reads resource 0, which no live pass before it writes" |
| each output no live pass writes | `a` writes 0; outputs 0 and 1 | "output 1 is written by no live pass" |
| each pair of one slot live in one pass, lower number first, named with the first such pass; then each history resource with each other resource of its slot | Step 8's history row, `other`'s 2 put in 0's slot 0 | "resources 0 and 2 share slot 0 and are both live in pass 'other'", then "history resource 0 shares slot 0 with resource 2: what it held last frame is lost" |
| the same | the same with 0 and 2 swapped: 2 the history, in slot 1, and 0 put there | the same two lines, with slot 1, and "history resource 2 shares slot 1 with resource 0" |

@byhand
Q: A version that takes the plan's own lives. What is `lines`?
A: Empty: the plan says the scene ends at 2, and the legend starts at 3. The test of lives worked out again fails ("9 check: the plan's lives").
Q: A version that calls two lives overlapping only when the later first position is strictly before the earlier last. What is `lines`?
A: Empty: both are 3, the one pass the two share. Three tests fail ("9 check: overlap off by one").
Q: A version that names the frame's pass with the position's number. What does `lines[0]` end with?
A: "in pass 'combine'": pass 3 of the frame, where position 3 of the order is pass 4, `legend` ("9 check: the pass named by its position").
Q: A version that counts a pass's writes before it checks its reads. The `filter` row?
A: No line: `filter`'s own write hides its read of nothing ("9 check: writes before reads").

**Also required.** Every word as the header's examples: the tests compare the whole list. After the shape, every
problem is reported, none stops the check. A wrong shape stops it there: going on reads past the end of the plan's
vectors. Without that stop, in an ordinary build {os|what lies past them decides; in the run here a test failed|GCC's `std::vector` stops the program at that read: the test crashes, and the run ends there} ("9 check:
on past a wrong shape"). `TestEngine.bat 98 sanitize` builds the tests with AddressSanitizer ({os|cl, MSVC 19.51|GCC 16.2}), which
checks each access as it happens: it stopped the run with {os|`container-overflow`|`heap-buffer-overflow`} ("9 check: on past a wrong shape,
sanitize").

**Write** `ValidateFrame`.

@details Deeper: what the check takes on trust
Two things come from the plan unchecked: which resources it marks used, and `totalBytes`. Measured with my code on
Step 1's frame (`renders/used98.cpp`, built and run by `renders/used98.py`, no GPU; `renders/used98.out`):

@terminal renders/used98.out 1-6

So an empty list says this much: for the resources the plan marks used, none of the problems above. `PlanFrame` marks
used every resource a live pass touches, so its plans are checked whole; a plan changed by hand is checked only as far
as its used marks are right.
@end

@details Need a reminder? std::max and std::min
`std::max(2u, 3u)` is 3 and `std::min(3u, 3u)` is 3: the larger and the smaller of two values of one type. Both are in
`<algorithm>`.
@end

@nudge
Which checks read the plan resource by resource or pass by pass? What must hold before any of them can run safely?

@nudge
A pass reads 0 and writes 0, and nothing before it wrote 0. When must 0 join the written set so that the read is still
reported?

@nudge
Two lives overlap at some positions. Which position is the first pass where both are live, and which pass of the frame
is at that position?

@mine

@seen All 17 pass. The GPU test with them plans four images of its own, checks the plan with your `ValidateFrame`, binds
each image to its slot's memory and copies through them; without a Vulkan device it is reported as skipped.

# Run the tests

## Step 10 · Run the tests {quick}

```
cd frg
REM this lesson
TestEngine.bat 98
REM this lesson and every one before it
TestEngine.bat 98 upto
```

@tests
A pass whose result nobody reads is culled | culled
Culling is transitive | transitive
A pass with side effects runs even if nothing reads it | side effects
A write that is overwritten before anyone reads it is dead | overwritten
An in-place pass keeps its producer alive | in place
A read-modify-write keeps its producer alive | ReadWrite
The plan runs the live passes and uses only what they touch | used
Lifetimes are positions in the live order | positions
An output lives to the end of the frame | outputs
A history resource never shares memory | history
The lesson's frame fits in four targets' memory | the frame
Reading something no pass wrote is reported | unwritten reads
Sharing the lesson's memory the wrong way is caught | sharing
A plan is checked against lifetimes derived again, not its own | lives again
An output no live pass writes, a history resource that shares, and a plan of the wrong length are reported | the rest
A slot the plan lacks, a slot too small, and a pass the frame lacks are reported | slots and passes
On the GPU: images placed by the frame's plan keep the outputs the passes wrote | on the GPU

**Done when** all 17 pass, and `TestEngine.bat 98 upto` passes too. One needs a GPU; elsewhere it is skipped, and says
so.

@details Deeper: what these tests catch
Of 37 small changes to the [[reference]] FRG's code for this lesson, one or more aimed at each rule of Steps 7 to 9,
these tests saw all 37 (`renders/mutations.py`, run with {os|cl|GCC}). Its output is `renders/mutations.out`; each run had 21
tests: the 17 here and the 4 of TestCraft.cpp, linked into every run. The two that go on past a plan of the wrong
shape are Step 9's: built normally, a test {os|failed|crashed}; built as `sanitize` mode builds, AddressSanitizer stopped the run.
Left unchecked, a pass of the order that the frame lacks is read past the end of the passes: its test is reported
as `CRASHED`, and the run {os|goes on|stops there}.
@end

@box At work
A renderer that plans its frame each time its passes change runs the check in its debug builds, every frame, because a
plan's mistake does not show in the layer (Step 3). The plan and the check are small beside a frame: a few dozen
passes and resources. How long they take was not measured here.
@end

# Where this shows up next

- [Lesson 99](lesson:99) is pipeline variants and permutations.
