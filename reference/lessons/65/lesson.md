lesson: 65
title: The render graph, part one
emoji: 🕸️
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then five steps, each checked.
shape: 4

# Warm-up

One fixit from Lesson 64, about ten minutes. A colleague's radix sort puts the 4s straight after the 0s: before you
open a hint, say which bit the first of the three splits must take, and why.

@fixit 64a

# Before you start

@outcome
A frame described as passes, each saying which resources it reads and which it writes. From that alone, the framework
can work out which pass must wait for which and an order that keeps every wait. It also finds which passes the
frame does not need, how long each resource lives, and which resources can share one block of memory. Measured first,
on the course's GPU: two images bound to one block of memory, used one after the other, at the same time, and in one
pass. Your FRG gains six functions, in `RenderGraph.cpp`; 16 tests, none of which needs a GPU.

**Time:** about two hours. Ten minutes of warm-up, forty of reading with measurements, then five steps, each checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A frame as passes {background}

**What it is for.** A frame's work comes in pieces: a shadow map drawn, the scene's [[surfaces]] written into images,
the lighting worked out from them. Told only what each piece reads and writes, the framework can work out the rest:
which piece waits for which, which pieces nothing needs, and which images can share memory.

A *pass* is one piece of a frame's work. A *resource* is an image or buffer a pass reads or writes, named here by a
number, its [[id]].

In FRG a pass is a `PassDescription`: a name, and a list of `ResourceUse`. Each `ResourceUse` is a resource's [[id]]
and an `Access`: `Read`, `Write`, or `ReadWrite`. `ReadWrite` is for a pass that reads what is there and writes back,
as blending does: the colour a draw writes mixed with the colour already there ([Lesson 21](lesson:21#step-12)). The
frame this lesson follows, six passes and seven resources, from `renders/graph65.cpp`:

```
const std::vector<PassDescription> passes = {
    {"shadow",   {{0u, Access::Write}}},
    {"gbuffer",  {{1u, Access::Write}, {2u, Access::Write}}},
    {"ao",       {{2u, Access::Read}, {3u, Access::Write}}},
    {"lighting", {{0u, Access::Read}, {1u, Access::Read}, {3u, Access::Read}, {4u, Access::Write}}},
    {"debug",    {{2u, Access::Read}, {5u, Access::Write}}},
    {"tonemap",  {{4u, Access::Read}, {6u, Access::Write}}},
};
```

`gbuffer` fills the G-buffer: images that hold, for each pixel, what is seen there, here its colour (`albedo`) and its
`depth`. `ao` is ambient occlusion: from the depth, how much of the light around each point reaches it. `tonemap`
turns the lit colours into the picture that is shown. Drawn, with the names `graph65.cpp` prints for the resources:

@figure frame

No pass names another; the arrows are worked out. Each is there because one pass writes a resource that a later pass
reads. Resource 6, `final`, is the picture the frame presents, the one the frame keeps.

## Step 2 · When one pass must wait for another {background}

**What it is for.** A pass that starts reading an image before the pass that writes it has finished can read bytes not
yet written. So the framework must know which pass waits for which.

**Where it sits.** This comes straight from Step 1's lists of reads and writes. Step 3 orders the passes by it, and
[Lesson 66](lesson:66) makes the GPU keep each wait.

Two passes that touch one resource must keep their order when at least one of them writes it. When both only read,
nothing changes between them: they may run in either order, or at the same time.

@figure hazards

Such a pair is an *edge*: the later pass depends on the earlier one. The framework looks for a pass's edges only among
the passes declared before it. So every edge points from an earlier pass to a later one: the edges cannot close a
loop, and the order the passes were declared in keeps every edge. The cost, in the header's note on
`TopologicalOrder` (the function Step 9 writes): of two passes that share a resource, one of them writing it, the one
declared first always runs first. A pass is usually declared earlier because it runs earlier, so the cost is rarely
felt.

The edges of Step 1's frame, worked out by the lesson's answer, the code of Steps 8 to 12 (`renders/make.out`; every
line shown from it in Steps 2 to 5 is the answer's output):

@terminal renders/make.out 20-26

`ao` and `debug` both read `depth`, and neither depends on the other: read after read is no edge. Both depend on
`gbuffer`, which wrote it.

## Step 3 · An order {background}

**What it is for.** The passes are recorded one after another, so the frame needs a sequence of them that keeps every
wait of Step 2.

**Where it sits.** It is built from Step 2's edges. Step 5 measures how long each resource lives along it.

A list of every pass in which each comes after all the passes it depends on is a *topological order*. Kahn's algorithm
makes one. Count, for each pass, the dependencies it is waiting for; a pass waiting for none is *ready*. Take a ready
pass, put it next in the order, and take one off the count of each pass that waits for it; a count that reaches 0
makes that pass ready too.

Followed on Step 1's frame, taking the last pass that became ready each time, as the lesson's answer does. At the start
`lighting` waits for 3, `ao`, `debug` and `tonemap` for 1 each, and `shadow` and `gbuffer` are ready:

| Round | Ready, in the order they became ready | Taken | Counts it takes one off |
|---|---|---|---|
| 1 | `shadow`, `gbuffer` | `gbuffer` | `ao` 1 to 0 (ready), `lighting` 3 to 2, `debug` 1 to 0 (ready) |
| 2 | `shadow`, `ao`, `debug` | `debug` | none: nothing waits for it |
| 3 | `shadow`, `ao` | `ao` | `lighting` 2 to 1 |
| 4 | `shadow` | `shadow` | `lighting` 1 to 0 (ready) |
| 5 | `lighting` | `lighting` | `tonemap` 1 to 0 (ready) |
| 6 | `tonemap` | `tonemap` | none |

There is usually more than one right order. The answer's and the order as declared are both valid; `lighting` before
`ao` is not:

@terminal renders/make.out 27-29

So the tests check an order with `OrderIsValid` (Step 9 writes it too), and never compare it with one list: a test
that demanded one order would fail a right answer.

@details Deeper: why Kahn's algorithm, when the order as declared works
The order as declared is always valid here (Step 2), so a `TopologicalOrder` that returned 0, 1, 2 ... would pass every
test too (`renders/mutations.out`, "9 order: the order as declared (passes)"). Kahn's algorithm is written to learn
the general way to order a graph, the one an engine needs once its passes are not declared in an order that already
works. Later, only fixit 65a (Lesson 66's warm-up) calls `TopologicalOrder`. The course's Part 3 catalogue
(`catalogues/part-3.html`, "What your engine can do after Part 3") shows it in an example. No later lesson's framework
code calls it.
@end

## Step 4 · Passes the frame does not need {background}

**What it is for.** A pass whose result nothing uses is a whole pass of work each frame for nothing on screen.

**Where it sits.** It reads the same lists as Step 2, walking back from what the frame keeps. Step 5 plans memory for
the passes that are left.

A pass is needed when it writes a resource whose value a needed pass later uses, or that the frame keeps. So the walk
goes from the last pass back, with a set: the resources whose value is still needed, at first only `final`.

@figure needed

Each row follows four rules:

- A pass that writes (`Write` or `ReadWrite`) a resource in the set is needed.
- A needed pass takes out of the set what it writes with `Write`: the value before it is overwritten, so no earlier
  pass is needed for that.
- Then it puts into the set what it reads (`Read` or `ReadWrite`): the value before it is used.
- A pass that is not needed changes nothing in the set: it will not run.

The answer's `PassesNeeded`, asked for `final`:

@terminal renders/make.out 30-30

`debug` writes `debug view`, which nothing reads: a debug [[view]] left in the frame, which the graph drops without
being told. A `ReadWrite` (Step 1) reads the earlier value, so the pass that wrote that value stays needed.

## Step 5 · Lifetimes, and memory shared in turn {background}

**What it is for.** Memory: a frame's images take room, and two images never in use at the same time could take
turns in the same bytes.

**Where it sits.** Lives are measured along an order (Step 3), over the needed passes (Step 4). The memory plan comes
from the lives.

Over an order, a resource *lives* from the first position at which a pass touches it to the last. These are positions
in the order (0 for the first pass the order names), not the passes' numbers. Over the needed passes of Step 4, in the
order declared, the answer's `ResourceLifetimes` and `AssignMemorySlots` give:

@terminal renders/make.out 31-38

@figure slots

Two resources whose lives do not overlap can use the same memory, one after the other. Putting two resources in the
same memory is called *aliasing*. A *slot* here is one image's memory, as if every resource were the same size;
[Lesson 94](lesson:94) plans slots for targets of different sizes. `CanAlias`, given in the header, lets two lives
share only when one ends strictly before the other starts. Lives that meet at one position overlap: that pass may read
one and write the other (Step 6, "in one pass"). `AssignMemorySlots` (Step 12) places the resources by their first
use.

Six resources in four slots: at positions 2 and 3 four are alive at once, so no plan can use fewer.

@details Deeper: why first use gives the fewest slots, and a resource the frame keeps
Taken by first use, a resource opens slot k only when each of the k slots before it holds a resource it overlaps.
That resource started no later, so it is still alive at the new one's first position: k + 1 resources alive at once.
So the slots are never more than the most resources alive at one position. This is an argument, checked only by
reading; the tests check the slots of three cases, in two tests.

A resource the frame keeps lives past the last pass, to whoever reads it after the frame. Here `final` is written by
the last pass, so its life ends there anyway. A kept resource written earlier would give its memory to a later one by
these rules: [Lesson 98](lesson:98#step-3) measures exactly that (its Step 3), and plans outputs to live to the end
(its Step 8).
@end

## Step 6 · Measured: two images in one block of memory {background}

What sharing one block of memory does, in plain Vulkan (`renders/measure65.cpp`). A and B are two images of 16 × 16
pixels, four bytes each, both bound at offset 0 of one block of memory. Binding says which bytes are an image's
([Lesson 11](lesson:11#step-1), Step 1, binds a buffer), so A's bytes are B's. The commands are clears
(`vkCmdClearColorImage`, every pixel set to one colour), copies, and barriers. A *barrier* is a command between two
others that makes the second wait for the first, and [[moves]] an image to its next layout
([Lesson 26](lesson:26#step-2), Step 2).

The program turns on *synchronization validation* (Lesson 26, Step 2). This part of the validation layer, off unless
asked for, tracks the reads and writes of the GPU's commands and reports two that nothing orders. It hears the
layer through its own messenger, which takes errors only and answers `VK_FALSE`, so a reported call still goes on. Run
on the course's GPU, lavapipe (llvmpipe, a GPU in software), with validation layer 1.4.357:

@terminal renders/make.out 1-19

@figure one_block

- **In turn** ("A's life, then B's"): right. A read red at the end of its life, B blue at the end of its own. A read
  again after B was written gives blue: A's bytes are B's now, and A, past its last use, has no value of its own.
  Between A's last use, a copy out of it, and B's first, a barrier [[moved]] B from the layout `UNDEFINED` (its old
  contents do not matter). The barrier's source stage was every transfer, so B's clear could start only after that
  copy. That follows from the barrier's stages, checked only by reading: no run here leaves this barrier out. Which
  barrier each edge needs is [Lesson 66](lesson:66)'s subject.
- **At once** ("alive at once"): A, cleared red, read blue, because B's clear, which ran after A's, wrote over the
  same bytes. The layer said nothing, its synchronization checks included. Two resources alive at once in one slot
  give a wrong picture and no error.
- **In one pass** ("one pass"): one copy reading A and writing B, B being A [[moved]] down one row. The three rows read
  were right, and the layer said nothing. The specification forbids it. Layer 1.4.357 quotes the specification for
  VUID-vkCmdCopyImage-pRegions-00124: "The union of all source regions, and the union of all destination regions,
  specified by the elements of pRegions, must not overlap in memory". This driver's copy coped; nothing promises that
  another's will. That is why `CanAlias` counts two lives that meet at one pass as an overlap.
- **The checks at work** ("the synchronization check"): A cleared, then copied out with no barrier between, on one
  image. The layer reports `SYNC-HAZARD-READ-AFTER-WRITE` (its whole message is in `renders/words.out`). So the
  checks were on in every case; they reported nothing when the two uses were of two images sharing their bytes.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/FrameGraph/RenderGraph.cpp` (new) | `DependenciesOf`, `TopologicalOrder`, `OrderIsValid`, `PassesNeeded`, `ResourceLifetimes`, `AssignMemorySlots` | 8 to 12 |

The file starts as `frg/src/README.md` shows: the module's `Pch.hpp`, then `FrameGraph/RenderGraph.hpp`. Its functions
go inside `namespace FRG::FrameGraph`; they use nothing of another module, so it needs no `using namespace` line.

`RenderGraph.hpp` is given, with `Access`, `ResourceUse`, `PassDescription`, `Lifetime` and `CanAlias`, and the
declarations of part two, which Lesson 66 writes. Run `TestEngine.bat 65` from the `frg` folder before writing
anything. Two tests pass already, the ones of `CanAlias`; fourteen wait, for six functions:

@terminal sim/step-0.txt 4-50

# Part 3 · Build it

## Step 8 · Edges {think sim=8} `std::vector<uint32_t> DependenciesOf(const std::vector<PassDescription>& passes, uint32_t pass);`

`DependenciesOf` finds Step 2's edges for one pass: the earlier passes it must wait for. Many of the tests use this
three-pass frame:

```
std::vector<PassDescription> passes = {
    {"shadow",   {{0u, Access::Write}}},
    {"gbuffer",  {{1u, Access::Write}}},
    {"lighting", {{0u, Access::Read}, {1u, Access::Read}, {2u, Access::Write}}}};
std::vector<uint32_t> a = DependenciesOf(passes, 2u);   // {0, 1}: lighting reads what shadow and gbuffer wrote
std::vector<uint32_t> b = DependenciesOf(passes, 1u);   // {}: gbuffer shares nothing with shadow
std::vector<uint32_t> c = DependenciesOf(passes, 0u);   // {}: no pass comes before shadow
```

**The contract.** The passes before `pass` that share a resource with it, at least one of the two writing it (`Write`
or `ReadWrite`), each once, ascending. Nothing can fail.

Further cases, from the tests, then this page's own:

| Passes | Asked for | Result |
|---|---|---|
| `a` reads 0; `b` reads 0 | `b` | `{}`: read after read |
| `reader` reads 0; `writer` writes 0 | `writer` | `{0}`: write after read |
| `a` writes 0 and reads 1; `b` writes 1 and reads 0 | `a`, then `b` | `{}`, then `{0}`: one edge, forward, though they share two resources |
| `x` reads 0; `y` uses 0 with `ReadWrite` | `y` | `{0}`: write after read (checked only by reading) |
| `x` writes 0; `y` writes 0 | `y` | `{0}`: write after write (checked only by reading) |

@byhand
Q: A version that counts a pair only when the earlier pass's use writes. What does it give for `writer`?
A: `{}`: the reader's use does not write. The test "Write after read is a dependency" fails.
Q: A version that looks at every other pass, later ones too. What does it give for `a` in the third further case?
A: `{1}`: `a` would wait for `b`, and `b` for `a`, a loop no order can run. "Edges always point forward" fails.
Q: A version that adds the earlier pass once for each pair that clashes. What does it give for `b` there?
A: `{0, 0}`: they clash on 0 and on 1. The same test expects exactly one dependency.
Q: A version in which only `Write` writes. What does it give for `y` in the fourth further case?
A: `{}`. No test gives `DependenciesOf` a `ReadWrite`: checked only by reading. Step 10's tests give `PassesNeeded` one.

**Write** `DependenciesOf`, in the new `RenderGraph.cpp`.

@details Need a reminder? A helper only this file sees
A function written inside `namespace { ... }` in a `.cpp` is seen by that file alone: no header declares it, and
another file may use the same name for something else.
@end

@nudge
For one earlier pass, which pairs of uses must you compare, and when does a pair make an edge?

@nudge
Two passes can share several resources. How do you make sure the earlier pass goes into the list once?

@nudge
`Write` and `ReadWrite` both change a resource, and Step 10 asks the same question. Where can you say "writes" once?

@mine

@seen Six pass now: the four of `DependenciesOf` alone, and the two of `CanAlias`. "Edges always point forward" waits for `TopologicalOrder` as well.

## Step 9 · An order, and checking one {think sim=9} `std::vector<uint32_t> TopologicalOrder(const std::vector<PassDescription>& passes);   bool OrderIsValid(const std::vector<PassDescription>& passes, const std::vector<uint32_t>& order);`

`TopologicalOrder` is Kahn's algorithm (Step 3) over the edges `DependenciesOf` gives. `OrderIsValid` says whether a
list is an order at all; the tests check the first with the second, so they share a step. `passes` is Step 8's
three-pass frame:

```
std::vector<uint32_t> order = TopologicalOrder(passes);   // {1, 0, 2} with my code: any valid order will do
bool ok    = OrderIsValid(passes, order);                 // true
bool early = OrderIsValid(passes, {2u, 0u, 1u});          // false: lighting before what it reads
bool swap  = OrderIsValid(passes, {1u, 0u, 2u});          // true: shadow and gbuffer share nothing
```

**The contract.** `TopologicalOrder`: every pass once, each after all its dependencies. `OrderIsValid`: true only when
the order names every pass exactly once and puts each pass's dependencies before it. Neither can fail.

Further cases, `OrderIsValid` for the three-pass frame, from the test "An order must name every pass exactly once":

| Order | Result |
|---|---|
| `{0, 1}` | false: too short, `lighting` never runs |
| `{0, 0, 1, 2}` | false: too long |
| `{0, 2}` | false: `gbuffer` never runs, though every edge it names is kept |
| `{0, 1, 1}`, `{1, 1, 2}` | false: `gbuffer` twice; the second is the right size, with `shadow` never named |
| `{0, 1, 7}` | false: 7 is no pass |

And `TopologicalOrder` of the third further case of Step 8 (`a`, then `b`): `{0, 1}`, and `OrderIsValid` holds for it.

@byhand
Q: A `TopologicalOrder` that takes the first pass that became ready, not the last. What does it give for Step 1's frame?
A: shadow, gbuffer, ao, debug, lighting, tonemap: another valid order. The tests call `TopologicalOrder` only on the
three-pass frame and on Step 8's third further case, where it gives `{0, 1, 2}` and `{0, 1}`, both valid. They ask
only for a valid order of the right size (`frg/tests/Test65Graph.cpp`), so they pass it.
Q: An `OrderIsValid` that never checks the length. What does it say for `{0, 2}`?
A: true. `gbuffer`, never placed, keeps the position it started with, 0, which is before `lighting`'s. The test fails.
Q: An `OrderIsValid` that never checks for a pass named twice. `{1, 1, 2}`?
A: true: `shadow` is never placed and keeps position 0, before `lighting` at 2. The test fails.
Q: An `OrderIsValid` that skips an entry that is no pass, rather than refusing the order. `{0, 1, 7}`?
A: false anyway: `lighting`, never placed, stays at position 0, not after its dependencies. So no test can see this
mistake.

**Also required.** An entry is checked to be below the number of passes before it is used as an index. Without that,
`{0, 1, 7}` reaches past the end of a vector, undefined behaviour no test can be trusted to catch. Checked only by
reading.

**Write** `TopologicalOrder` and `OrderIsValid`.

@details Need a reminder? The end of a vector
`v.back()` is the last element, and `v.pop_back()` removes it; neither [[moves]] the other elements, so a vector used
from its end costs nothing to take from. `v.push_back(x)` adds `x` at the end.
@end

@nudge
Kahn's algorithm needs two things for each pass before it starts: how many passes it waits for, and which passes wait
for it. Which function gives you both, asked once for each pass?

@nudge
In `OrderIsValid`, what must be true of the list before comparing two passes' positions means anything?

@nudge
A pass's position is where it stands in the order. With every position noted, which comparison breaks the order?

@mine

@seen Four tests more: both order tests, the forward edges, and every pass once.

## Step 10 · Passes needed {think sim=10} `std::vector<bool> PassesNeeded(const std::vector<PassDescription>& passes, const std::vector<uint32_t>& outputs);`

Step 4's walk, for any frame: `outputs` are the resources the frame keeps. `passes` is Step 8's three-pass frame,
with one pass added:

```
passes.push_back({"debug", {{1u, Access::Read}, {3u, Access::Write}}});
std::vector<bool> forTwo   = PassesNeeded(passes, {2u});   // {true, true, true, false}: nothing reads debug's 3
std::vector<bool> forThree = PassesNeeded(passes, {3u});   // {false, true, false, true}: debug, and gbuffer for 1
```

**The contract.** One `bool` per pass, by Step 4's four rules: from the last pass back, the set starting as `outputs`.
A needed pass takes out what it uses with `Write`, then puts in what it uses with `Read` or `ReadWrite`.

Further cases, from the tests:

| Passes | Kept | Result |
|---|---|---|
| `clear` writes 0; `draw` writes 0 | 0 | `{false, true}`: `draw` overwrites what `clear` wrote |
| `opaque` writes 0; `transparent` uses 0 with `ReadWrite` | 0 | `{true, true}`: a blend reads what is there |
| the same two | nothing | `{false, false}` |
| `clear` writes 0; `accumulate` uses 0 with `ReadWrite` and writes 1 | 1 | `{true, true}`: `accumulate` reads 0 |
| `opaque` writes 0; `blend` reads 0 and, in a second use, writes 0 | 0 | `{true, true}`: out first, then in |

@byhand
Q: A version that puts in what a pass reads before it takes out what it writes. The `blend` case?
A: `{false, true}`: `blend`'s `Write` takes 0 out after its `Read` put it in, and `opaque` is dropped. The test fails.
Q: A version in which a pass that is not needed still changes the set. `forThree`?
A: `{true, true, false, true}`: `lighting`, not needed, still puts 0 in, so `shadow` looks needed. The test fails.
Q: A version that walks from the first pass forward. The `clear` and `draw` case?
A: `{true, false}`: `clear`, met first, takes 0 out, and `draw` finds nothing it writes in the set. The test fails.
Q: A version in which only `Write` makes a pass needed. The `opaque` and `transparent` case, keeping 0?
A: `{true, false}`: the blend, the pass that makes the kept value, is dropped. The test fails.

**Write** `PassesNeeded`.

@details Need a reminder? Taking a value out of a vector
`v.erase(std::remove(v.begin(), v.end(), x), v.end())` removes every `x`. `std::remove` shifts the others forward and
returns where they now end; `erase` cuts off what is left after them. `std::find(v.begin(), v.end(), x) != v.end()`
asks whether `x` is there.
@end

@details Need a reminder? Counting down with an unsigned index
`for (size_t i = n; i-- > 0;)` visits n − 1 down to 0, then stops. `for (size_t i = n - 1; i >= 0; --i)` never
stops: an unsigned `i` is always `>= 0`, and below 0 it wraps round to a huge number.
@end

@nudge
A pass is needed for what the passes after it use. Which passes must be decided first, and which way does the loop go?

@nudge
What does the set start as, and what does a pass that is not needed do to it?

@nudge
`blend` uses 0 twice, a `Read` and a `Write`. Which change to the set must come last, so that `opaque` stays needed?

@mine

@seen Three tests more: the debug pass, a write covered by a later write, and a pass that reads and writes.

## Step 11 · Lifetimes {quick sim=11} `std::vector<std::optional<Lifetime>> ResourceLifetimes(const std::vector<PassDescription>& passes, const std::vector<uint32_t>& order);`

Step 5's lives, for any order: for each resource, the first and the last position in `order` at which a pass touches
it. `passes` is Step 8's three-pass frame:

```
std::vector<std::optional<Lifetime>> lives = ResourceLifetimes(passes, {1u, 0u, 2u});
    // 3 entries: 0 is {1, 2} (shadow is at position 1), 1 is {0, 2}, 2 is {2, 2}
std::vector<std::optional<Lifetime>> alone = ResourceLifetimes(passes, {1u});
    // still 3 entries: 1 is {0, 0}; 0 and 2 are empty: gbuffer touches neither
```

**The contract.** One entry for each [[id]] from 0 to the largest any pass in `passes` uses: its first and last
position in `order`, or empty when no pass of `order` touches it. No pass uses a resource: one entry, empty.

Further case: over the order `{0, 1, 2}`, resource 0 is `{0, 2}` and resource 2 `{2, 2}` (a test). The contract's last
sentence has no test: checked only by reading.

@byhand
Q: A version that records the pass's number, not its position. Resource 0 over `{1, 0, 2}`?
A: `{0, 2}`; the test expects its first to be 1.
Q: A version that finds the largest [[id]] among the passes of `order` only. How many entries for `alone`?
A: 2: `gbuffer` uses only 1. The test requires exactly 3.

**Write** `ResourceLifetimes`.

@details Need a reminder? std::optional
`std::optional<Lifetime>` holds a `Lifetime`, or nothing ([Lesson 06](lesson:6#step-10), Step 10). A vector of n of
them starts with all n empty. `if (o)` asks whether one holds a value, `o = Lifetime{a, b}` fills it, and
`o->last` reaches into one that holds a value.
@end

@nudge
How many entries does the answer have, and which passes decide that: those of `passes`, or those of `order`?

@nudge
The first time a resource is seen, both ends are this position. What changes at each later sight?

@mine

@seen One test more: the lifetimes.

## Step 12 · Memory slots {think sim=12} `std::vector<std::optional<uint32_t>> AssignMemorySlots(const std::vector<std::optional<Lifetime>>& lifetimes);`

Step 5's slots, for any lives: Step 11's result in, a slot number for each resource out. The first slot test:

```
std::vector<std::optional<Lifetime>> lifetimes = {
    Lifetime{0u, 1u}, Lifetime{2u, 3u}, Lifetime{4u, 5u}, Lifetime{1u, 4u}, std::nullopt};
std::vector<std::optional<uint32_t>> slots = AssignMemorySlots(lifetimes);
    // {0, 0, 0, 1, empty}: 0, 1 and 2 live in turn in slot 0; 3 meets 0 at position 1, so slot 1
```

**The contract.** One entry per lifetime, empty where it is empty. The others, by first use and lower [[id]] first for
a tie, each go to the lowest slot whose every resource `CanAlias` with it, or to a new slot, numbered next.

Further cases, from the tests:

| Lifetimes | Slots | Why |
|---|---|---|
| `{0, 2}`, `{2, 4}`, `{5, 6}`, `{3, 6}` | `{0, 1, 1, 0}` | 1 meets 0 at position 2; 3, first used at 3, is placed before 2 |
| `{0, 1}`, `{0, 1}`, `{2, 3}` | `{0, 1, 0}` | 0 and 1 tie at position 0: 0 first |

@byhand
Q: A version that places the resources by [[id]], not by first use. The first further case?
A: `{0, 1, 0, 2}`: 2 takes slot 0, and 3, which meets 2 there and 1 in slot 1, opens a third. The test expects 3 in
slot 0.
Q: A version that lets lives which touch share a slot (`<=` in place of `CanAlias`). The first further case?
A: `{0, 0, 0, 1}`: 1 joins 0 in slot 0, though at position 2 one pass would use both. The test expects slot 1.
Q: A version that checks only a slot's first resource. The first further case?
A: `{0, 1, 0, 0}`: 2 joins 0 and 3 in slot 0, though it is alive beside 3 at positions 5 and 6. The test fails.
Q: A version that breaks a tie by the higher [[id]]. The second further case?
A: `{1, 0, 0}`; the test expects `{0, 1, 0}`.

**Also required.** A tie keeps the lower [[id]] first. `std::sort` promises nothing for a tie, though MSVC 19.51's
`std::sort` gives the same slots here (`renders/mutations.out`, "12 slots: std::sort for std::stable_sort (passes)"):
checked only by reading.

**Write** `AssignMemorySlots`.

@details Need a reminder? Sorting by a key, and keeping ties
`std::stable_sort(v.begin(), v.end(), less)` sorts `v`, where `less(a, b)` is true when `a` must come before `b`;
elements neither of which comes before the other keep the order they had. A lambda,
`[&](uint32_t a, uint32_t b) { return ...; }`, can be `less`, and can read the variables around it.
@end

@nudge
Which resources take part, and in which order are they placed?

@nudge
When does a slot fit a resource: when the resource can share with the slot's first resource, or with every one?

@nudge
When no slot fits, which number does the new slot get, and what must be written down for the resources after it?

@mine

@seen All 16.

# Run the tests

## Step 13 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 65
TestEngine.bat 65 upto
```

@tests
A pass that reads what another wrote depends on it | read after write
A pass with no shared resources depends on nothing | no false edge
Read after read is not a dependency | two reads
Write after read is a dependency | the edge nothing is produced for
The order satisfies every dependency | checked with `OrderIsValid`
An invalid order is rejected | the check checks
Edges always point forward, so the graph cannot cycle | no loop by design
Lifetimes span first to last use in execution order | positions, not passes; an [[id]] not touched has none
Resources with disjoint lifetimes may share memory | given
Lifetimes touching at one pass may not share memory | given
An order must name every pass exactly once | every pass, once
A pass whose result nothing uses is not needed | the debug pass
A write that a later write covers is not needed | `Write` ends the need
A pass that reads and writes keeps what came before it | `ReadWrite` keeps it, and so do a `Read` and a `Write`
Resources that never live at once share a memory slot | four in two; a tie by [[id]]
A resource that touches another at one pass gets another slot | by first use, strictly

**Done when** all 16 pass, and `TestEngine.bat 65 upto` passes too. None needs a GPU.

@details Deeper: how the tests themselves were tested
40 wrong versions of the [[reference]] engine's code for this lesson, each one mistake against a rule of Steps 8 to 12,
were run through `TestEngine.bat 65` (`renders/mutations.py`, `renders/mutations.out`). The [[reference]] engine's own
`TopologicalOrder` is written another way, so the script first puts this page's in its place. 32 fail at least one of
the 16 tests. The 8 marked "(passes)" pass all 16. Four of them break a rule no test reaches, which the steps call
"checked only by reading":

- `ReadWrite` not counted as a write, and write after write not counted as an edge (both Step 8);
- no entry at all when no pass uses a resource (Step 11);
- `std::sort` for `std::stable_sort` (Step 12).

The other four are no mistake the tests could see:

- `>` for `>=` in `OrderIsValid`, since a pass is never its own dependency;
- an entry out of range skipped (Step 9);
- a slot checked against its last resource only, since resources taken by first use end in turn in their slot;
- `TopologicalOrder` returning the order as declared (Step 3).
@end

@box At work
An engine that builds each frame from passes this way calls the result a frame graph or a render graph. Each pass
declares what it reads and writes, and from that the engine orders the passes, drops what nothing uses, and lets
short-lived targets share memory. Step 6 showed that two images sharing memory, alive at once, gave no validation
message, so the memory plan itself has to be right, and checked by tests like these.
@end

# Where this shows up next

- [Lesson 66](lesson:66) turns each edge into the barrier it needs: stages, access masks and layouts, derived from
  what each pass does with a resource.
