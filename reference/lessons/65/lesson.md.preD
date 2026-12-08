lesson: 65
title: The render graph, part one
emoji: 🕸️
kind: Engine
time: about two and a half hours: ten minutes of warm-up, fifty of reading with measurements, then five steps, each checked.

# Warm-up

One fixit from Lesson 64, about ten minutes. A colleague's radix sort puts the 4s straight after the 0s: before you
open a hint, say which bit the first of the three splits must take, and why.

@fixit 64a

# Before you start

@outcome
A frame described as passes, each saying which resources it reads and which it writes, and what the framework can work
out from that alone: which pass must wait for which, an order that keeps every wait, which passes the frame does not need,
how long each resource lives, and which resources can share one block of memory. Measured first, on the course's GPU:
two images bound to one block of memory, used one after the other, at the same time, and in one pass. The framework
gains six functions, in `RenderGraph.cpp`. 16 tests, none of which needs a GPU.

**Time:** about two and a half hours: ten minutes of warm-up, fifty of reading with measurements, then five steps, each
checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A frame as passes {background}

A pass is one piece of a frame's work: a shadow map drawn, a G-buffer filled (the images that hold, for each pixel, what is seen there: here its colour, `albedo`, and its `depth`), the lighting worked out from them. Each
pass says what it touches. A `PassDescription` is a name and a list of `ResourceUse`: a resource's [[id]] and an `Access`,
`Read`, `Write` or `ReadWrite`. A resource is any image or buffer a pass reads or writes, named here by a number. The
frame this lesson follows, six passes and seven resources, as `renders/graph65.cpp` writes it:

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

Drawn, with the names `graph65.cpp` prints for the resources. The pass `ao` is ambient occlusion: from the depth, how
much of the light around it reaches each point.

@figure frame

Nobody wrote the arrows. Each one is there because one pass writes a resource that a later pass reads. That is the
idea a render graph rests on, and every function of this lesson follows from it. Resource 6, `final`, is the picture
the frame presents: the one the frame keeps.

## Step 2 · When one pass must wait for another {background}

Two passes that touch one resource must keep their order when at least one of them writes it. When both only read,
nothing changes between them, so they may run in either order, or at the same time:

@figure hazards

`DependenciesOf(passes, p)` lists the passes that `p` must wait for, and looks only at passes declared before `p`. So
an edge always points from an earlier pass to a later one: the edges cannot form a loop, and the order the passes were
declared in keeps every edge. The header's note on `TopologicalOrder` says what that costs: of two passes that share a
resource, one of them writing it, the one declared first always runs first. Passes that share nothing can still be
reordered, as Step 3's order shows: `gbuffer` before `shadow`, `debug` before `ao`. The cost is rarely felt, since a
pass is declared earlier because it runs earlier.

For the frame of Step 1 (printed by `renders/graph65.cpp` through the answer's `RenderGraph.cpp`, the code of Steps 8
to 12; `renders/make.sh` ran it and printed `renders/make.out`, this from line 20; every line shown from that file in
Steps 2 to 5 is the answer's output):

@terminal renders/make.out 20-26

`ao` and `debug` both read `depth`, and neither depends on the other: read after read is no edge. Both depend on
`gbuffer`, which wrote it.

## Step 3 · An order {background}

Any list of the passes in which each pass comes after every pass it depends on will do: a topological order. Kahn's
algorithm makes one. Count, for each pass, the dependencies it is waiting for; the passes waiting for none are ready.
Take a ready pass, put it next in the order, and take one off the count of each pass that waits for it; a pass whose
count reaches 0 is ready too.

@figure kahn

There is usually more than one right order. The one the answer's `TopologicalOrder` makes, and the order as declared,
are both valid; `lighting` before `ao` is not:

@terminal renders/make.out 27-29

The answer takes the last ready pass first: `gbuffer` before `shadow`, then `debug` and `ao`, which `gbuffer` made
ready. That is why the tests check an order with `OrderIsValid`, and do not compare it with one list: a test that
demanded one order would fail a right answer.

The order as declared is always one of the valid ones here (Step 2), so a `TopologicalOrder` that returned 0, 1, 2 ...
would pass every test too (measured: renders/mutations.out, "9 order: the order as declared (passes)"). So here Kahn's algorithm gives
nothing that the tests or later framework code use. It is written to learn the general way to order a graph, the one
an engine needs once its passes are not declared in an order that already works.
Later, only fixit 65a (Lesson 66's warm-up) calls `TopologicalOrder`, and the catalogue after this part shows it in an
example; no later lesson's framework code does.

## Step 4 · Passes the frame does not need {background}

A pass is needed when it writes a resource whose value something needed later uses, or that the frame keeps. So the
walk goes from the last pass back, with a set: the resources whose value is still needed, at first only `final`.

- A pass that writes (`Write` or `ReadWrite`) a resource in the set is needed.
- A needed pass takes out of the set what it writes with `Write`: the value before it is overwritten, so no pass before
  it is needed for that.
- A needed pass puts into the set what it reads (`Read` or `ReadWrite`): the value before it is used.
- A pass that is not needed changes nothing in the set.

@figure needed

The answer's `PassesNeeded`, asked for `final` (`renders/make.out`, line 30):

@terminal renders/make.out 30-30

`debug` is not needed: it writes `debug view`, which nothing reads. A debug [[view]] left in a frame is a whole pass of
work each frame for nothing on screen, and the graph can drop it without being told. `ReadWrite` is the case of a
blend onto what is there: it reads the earlier value, so the pass that wrote that value stays needed.

## Step 5 · Lifetimes, and memory shared in turn {background}

Over an order, a resource lives from the first position in the order that touches it to the last: positions in the
order, not the passes' numbers. Two resources whose lives do not overlap can use the same memory, one after the
other. `CanAlias`, given in the header, says they cannot when they meet at one position, too: that pass reads one and
writes the other. `AssignMemorySlots` gives each resource a slot: it takes the resources by their first use, and puts
each in the lowest-numbered slot whose resources it can alias with, all of them, or in a new slot. Over the needed
passes of Step 4, in the order declared, the answer's `ResourceLifetimes` and `AssignMemorySlots` give:

@terminal renders/make.out 31-38

@figure slots

Six resources in four slots. Taken by first use, the slots are never more than the most resources alive at one
position, here four at position 3, and no plan can use fewer than that. A slot here is one image's memory, as if
every resource were the same size; Lesson 94 plans slots for targets of different sizes.

A resource the frame keeps lives past the last pass, to whoever reads it after the frame. Here `final` is written by
the last pass, so its life ends there anyway, and nothing shows. A kept resource written earlier would give its memory
to a later one by these rules: Lesson 98 measures exactly that (its Step 3), and plans outputs to live to the end (its Step 8).

## Step 6 · Measured: two images in one block of memory {background}

What sharing one block of memory does, in plain Vulkan: two 16 × 16 RGBA8 images, A and B, both bound at offset 0 of
one block, with the validation layer's synchronization validation turned on: the part of the layer that reports a
missing barrier, off unless asked for; this program asks, with `VkValidationFeaturesEXT` (`renders/measure65.cpp`, run
by `renders/make.sh`, the maintainer's measurement: validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU;
Vulkan 1.4.318), heard through the program's own messenger, which takes errors only and lets the reported call go on):

@terminal renders/make.out 1-19

@figure one_block

- **In turn** ("A's life, then B's"): right. A read red at the end of its life, B blue at the end of its own. A read again, after
  B was written, gives blue: A's bytes are B's now, and A, past its last use, has no value of its own. Between A's
  last use, a copy out of it, and B's first, B's change of layout from `UNDEFINED` was a barrier whose source stage,
  every transfer, takes in that copy: B's clear waited for it. Which barrier each edge needs is Lesson 66's subject.
- **At once** ("alive at once"): A was cleared red and read blue, because B's clear, which ran after A's here, wrote over the same bytes. The
  validation layer (1.4.357) said nothing, its synchronization checks included. Two resources alive at the same time in one
  slot give a wrong picture and no error.
- **In one pass** ("one pass"): one copy reading A and writing B, B being A [[moved]] down one row. The three rows read
  were right here, and the layer (1.4.357) said nothing. The specification forbids it, in the words the 1.4.357 validation layer carries for
  VUID-vkCmdCopyImage-pRegions-00124: "The union of all source regions, and the union of all destination regions,
  specified by the elements of pRegions, must not overlap in memory". This driver's copy coped; nothing promises that
  another's will. That is why `CanAlias` counts two lives that meet at one pass as an overlap.
- **The checks at work** ("the synchronization check"): A cleared, then copied out with no barrier between, a missing barrier on
  one image, reported by layer 1.4.357 as `SYNC-HAZARD-READ-AFTER-WRITE`. The silence above was not the checks being off: what they did
  not see was two images sharing their bytes.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/FrameGraph/RenderGraph.cpp` (new) | `DependenciesOf`, `TopologicalOrder`, `OrderIsValid`, `PassesNeeded`, `ResourceLifetimes`, `AssignMemorySlots` | 8 to 12 |

The file belongs to the FrameGraph module, so every function of this lesson goes inside its namespace,
`FRG::FrameGraph` (frg/src/README.md: every `.cpp` puts its definitions in its module's namespace, and names the other
modules it uses with `using namespace` lines above it). `RenderGraph.cpp` starts as that README shows: the module's
`Pch.hpp`, then its own header, `FrameGraph/RenderGraph.hpp`. Its six functions use nothing of another module, so it
needs no `using` line.

`RenderGraph.hpp` is given, with `Access`, `ResourceUse`, `PassDescription`, `Lifetime` and `CanAlias`, and the
declarations of part two, which Lesson 66 writes. Run `TestEngine.bat 65` (Linux: `./TestEngine.sh 65`) before writing
anything. Two tests pass already, the ones of `CanAlias`; fourteen wait, for six functions:

@terminal sim/step-0.txt 3-47

None of the 16 tests needs a GPU.

# Part 3 · Build it

## Step 8 · Edges {think} `std::vector<uint32_t> DependenciesOf(const std::vector<PassDescription>& passes, uint32_t pass);`

@job
Given the frame's passes and one of them, `pass`, list the passes it must wait for: the earlier passes it shares a
resource with, where at least one of the two writes that resource. The result is their indices, ascending. It goes in
the new file `RenderGraph.cpp`. Nothing can fail: it compares the passes' lists of uses.

@idea
1. **Only the passes declared before this one.** Nobody declares an edge: it is found, from what the passes touch
   (Step 1). Looking only at earlier passes is the decision that keeps the rest of the lesson simple: every edge then
   points from an earlier pass to a later one, so the edges can never close a loop, and the order the passes were
   declared in keeps every edge (Step 2). Looking at later passes too would make two passes that each touch what the
   other writes wait for each other: a loop no order can run.
2. **One question for each earlier pass: do the two clash?** They clash when some use of `pass` and some use of the
   earlier pass name the same resource, and at least one of those two uses writes it: Step 2's rule, and Step 2's figure is its picture. Read and read is
   no clash: nothing changes between two reads, so both may run at once, and an edge there would make them wait for
   nothing.
3. **"Writes", said once.** `Write` and `ReadWrite` both change the resource. A small helper that answers "does this
   access write?" keeps every comparison from forgetting `ReadWrite`, and Step 10 asks the same question.
4. **Each earlier pass once.** Two passes can share several resources, but the edge is between the passes. So the
   answer for one earlier pass is kept in a flag while every pair of uses is looked at, and the pass goes into the list
   after that, once.
5. **Ascending, for nothing.** The earlier passes are visited from 0 upwards, so the list comes out in ascending order,
   as the header promises.

@plan
1. In the new `RenderGraph.cpp`, inside `FRG::FrameGraph`, in an unnamed namespace: a helper, `Writes`, that takes an
   `Access` and returns true for anything but `Access::Read`.
2. In `DependenciesOf`, start an empty list of pass indices.
3. For each earlier pass, from `0u` up to but not including `pass`: set a flag to false. For every use of `pass` and
   every use of the earlier pass: if the two name the same resource, and `Writes` is true for either of the two
   accesses, set the flag.
4. After looking at every pair, if the flag is set, add the earlier pass's index to the list.
5. Return the list.

@rules
only passes before `pass` are looked at, indices 0 to `pass` − 1 | the header (the note on `TopologicalOrder`): "Dependencies are derived only from *earlier* passes, so every edge points forward". The test "Edges always point forward, so the graph cannot cycle" gives two passes that each read what the other writes: the first must depend on nothing, the second on the first (it passes at Step 9, once `TopologicalOrder` exists). Looking at later passes too fails it and three other tests (renders/mutations.out, "8 deps: later passes too").
an edge when a use of each names one resource and at least one of the two writes it | the header's "What must hold". Seven of the 16 tests use a frame of three passes, the three-pass frame: `shadow` writes 0, `gbuffer` writes 1, `lighting` reads 0 and 1 and writes 2. Read after write: "A pass that reads what another wrote depends on it" (`lighting` depends on `shadow` and `gbuffer`). Write after read: "Write after read is a dependency" (a `writer` after a `reader`), the hazard people forget because nothing is "produced". Counting only `pass`'s write, or only the earlier pass's, is caught by one of the two (renders/mutations.out). Write after write is an edge by the same words, and no test gives two writers of one resource to `DependenciesOf` or `OrderIsValid`, so it is checked only by reading it: an edge only when exactly one of the two writes passes every test (renders/mutations.out, "8 deps: write after write no edge (passes)").
read and read is no edge | the header: "Read-after-read is not a dependency, and counting one serialises a graph that had no reason to be serial". The test gives two passes that read resource 0 and expects no dependency; making it an edge is caught (renders/mutations.out).
`Write` and `ReadWrite` both write | `ReadWrite` changes the resource too; the header names both as writes ("writes (Write or ReadWrite)", on `PassesNeeded`). No test of this step gives a `ReadWrite`, so here it is checked only by reading it: counting only `Write` as a write passes every test (renders/mutations.out, "8 deps: ReadWrite not a write (passes)"). Step 10's tests give one.
each earlier pass at most once, however many resources the two share | an edge is between passes. In the forward-edge test the second pass shares two resources with the first, and exactly one dependency is expected; adding the pass once for each shared resource is caught (renders/mutations.out).
ascending | the header: "Indices into passes, ascending". The test reads `lighting`'s as 0, then 1; descending is caught (renders/mutations.out).

@checks

@hint
A small function in an unnamed namespace, `Writes(access)`, true for anything but `Access::Read`, says "writes" once.
For each earlier pass, two loops over the two lists of uses, and a `bool` that records whether any pair of uses makes
an edge; push the earlier pass after the loops, so it is pushed once.

@pseudo
Writes(access) = access is not Read          (Write and ReadWrite)

DependenciesOf(passes, pass):
    dependencies = empty
    for each earlier from 0 while earlier < pass:
        edge = false
        for each use a of passes[pass], each use b of passes[earlier]:
            if a.resource == b.resource and
               (Writes(a.access) or Writes(b.access)):
                edge = true
        if edge: append earlier
    return dependencies                      (ascending)

@mine

@seen Six pass now: the four of `DependenciesOf` alone, and the two of `CanAlias`. "Edges always point forward" waits for `TopologicalOrder` as well.

## Step 9 · An order, and checking one {think} `std::vector<uint32_t> TopologicalOrder(const std::vector<PassDescription>& passes);   bool OrderIsValid(const std::vector<PassDescription>& passes, const std::vector<uint32_t>& order);`

@job
`TopologicalOrder` returns an order to run the passes in: every pass once, each after every pass it depends on.
`OrderIsValid` says whether a given order is one: that it names every pass exactly once, and that each pass comes after
all its dependencies. Both use Step 8's `DependenciesOf`; neither can fail. They share a step because the tests of the order check it by
calling `OrderIsValid`: neither can be seen to work without the other.

@idea
1. **Who waits for whom.** `DependenciesOf` (Step 8) gives, for one pass, the earlier passes it must wait for,
   ascending. Asked of every pass, it gives the two things Kahn's algorithm (Step 3) needs: for each pass, how many
   passes it is still waiting for, and the reverse, for each pass the passes that wait for it. The reverse lists are
   what let a pass, once placed, tell the passes after it.
2. **The ready list.** A pass waiting for nothing can run now. The list starts with every such pass.
3. **Take one, release others.** Take a ready pass, put it next in the order, and take one off the count of every pass
   that waits for it; a count that reaches 0 makes that pass ready. This is Step 3 and its figure. Which ready pass is
   taken first does not matter: every choice gives a valid order. The answer takes the last one added, which costs
   nothing to take from a vector.
4. **No check for a loop.** In a general graph, passes caught in a loop never become ready, and the order comes out
   short. Step 8's edges all point forward, so there is no loop: every pass becomes ready, and the order has them all
   (the header's note on `TopologicalOrder`).
5. **Why not simply the order as declared.** It is always valid here (Step 2), and returning it passes every test
   (measured: renders/mutations.out, "9 order: the order as declared (passes)"). So Kahn's algorithm gives nothing here
   that the tests or later framework code use: it is written to learn the general way to order a graph, the one an
   engine needs once its passes are not declared in an order that already works (Step 3).
6. **`OrderIsValid`, first: is it a list of the passes at all?** As many entries as passes, each the index of a pass
   (below the number of passes), none twice. Only then does every pass have exactly one position, and comparing
   positions means something. The index is checked before it is used as an index, so a bad entry never reaches past
   the end of a vector.
7. **Then: every dependency strictly before its pass.** With each pass's position noted, ask `DependenciesOf` (Step 8)
   for each pass's dependencies and compare positions. A dependency at the pass's own position or after it breaks the
   order.

@plan
1. In `TopologicalOrder`, make two vectors with one entry for each pass: the passes that wait for it (a list, empty),
   and how many passes it waits for (`0u`).
2. For each pass, call `DependenciesOf` with the passes and that pass. For each dependency it returns: add the pass to
   that dependency's list, and add one to the pass's count.
3. Make a ready list holding every pass whose count is `0u`, and an empty order.
4. While the ready list is not empty: take its last pass off it and add that pass to the order. For each pass in the
   taken pass's list, take one off its count; if the count is now `0u`, add it to the ready list.
5. Return the order.
6. In `OrderIsValid`: if the order's length is not the number of passes, return `false`.
7. Make, for each pass, a flag "seen" (false) and a position (`0u`). Walk the order by index: if an entry is not below
   the number of passes, or names a pass already seen, return `false`; otherwise mark that pass seen, and record the
   index as its position.
8. For each pass, and each dependency `DependenciesOf` gives for it: if the dependency's position is at or after the
   pass's, return `false`.
9. Return `true`.

@rules
`TopologicalOrder` returns every pass, once, each after all its dependencies | the header's "What must hold". The tests "The order satisfies every dependency" (the three-pass frame of Step 8) and "Edges always point forward" ask for an order of the right size and require `OrderIsValid` true for it: any valid order passes, since there is usually more than one (Step 3), and a test that demanded one sequence would fail a right answer. So they rely on your `OrderIsValid` being right: the next rules. Making every pass ready at once, or turning the edges round, is caught (renders/mutations.out).
`OrderIsValid`: false when the order's length is not the number of passes | the header: "as many entries as passes". An order that leaves a pass out keeps every edge it names, and never runs that pass. The test "An order must name every pass exactly once" gives `{0, 1}`, `{0, 2}` and `{0, 0, 1, 2}` for the three-pass frame; not checking the length is caught (renders/mutations.out).
false when an entry is not below the number of passes, or names a pass already named | the header: "each an index below that, none twice". One that names a pass twice runs it twice. The same test gives `{0, 1, 7}`, `{0, 1, 1}` and `{1, 1, 2}`, the last the right size, with `shadow` never named; allowing repeats is caught (renders/mutations.out). The index check is checked only by reading it. Without it, `{0, 1, 7}` uses 7 as an index past the end of `seen` and `position`: undefined behaviour, which no test can be trusted to catch. And a check that skipped the 7 where it should refuse the order passes every test (renders/mutations.out, "9 valid: an entry out of range skipped (passes)"): `lighting`, never placed, stays at position 0, not after its dependencies, so `{0, 1, 7}` is refused anyway.
then false when a dependency's position is at or after its pass's (`>=`) | the header: "each of its dependencies comes before it". The test "An invalid order is rejected" gives `{2, 0, 1}`, `lighting` first; not checking the dependencies is caught (renders/mutations.out). A pass is never its own dependency, so `>` would pass the tests too ("9 valid: > for >= (passes)"): `>=` says the rule.
otherwise true | the header says "True only when" both hold, which is the refusing half; the tests give the other half. `{1, 0, 2}` is valid for the three-pass frame: `gbuffer` and `shadow` share nothing, and may swap. Refusing an order that passed every check is caught (renders/mutations.out).

@checks

@hint
Two vectors, one entry for each pass: the passes that depend on it (a `std::vector<std::vector<uint32_t>>`), and how
many dependencies it still waits for. A `std::vector<uint32_t>` used from its back (`back`, `pop_back`) is a ready list
that costs nothing to take from. In `OrderIsValid`, check that an entry is below `passes.size()` before you use it as
an index into `seen` or `position`.

@pseudo
TopologicalOrder(passes):
    after[p]      = empty list, for each pass p
    waitingFor[p] = 0, for each pass p
    for each pass p, each d of DependenciesOf(passes, p):
        append p to after[d]; waitingFor[p] += 1
    ready = every p with waitingFor[p] == 0
    order = empty
    while ready is not empty:
        p = take the last of ready
        append p to order
        for each next of after[p]:
            waitingFor[next] -= 1
            if it is now 0: append next to ready
    return order

OrderIsValid(passes, order):
    if order.size() != passes.size(): false
    seen[p] = false, position[p] = 0, for each pass p
    for each index i of order:
        if order[i] >= passes.size() or seen[order[i]]: false
        seen[order[i]] = true; position[order[i]] = i
    for each pass p, each d of DependenciesOf(passes, p):
        if position[d] >= position[p]: false
    true

@mine

@seen

## Step 10 · Passes needed {think} `std::vector<bool> PassesNeeded(const std::vector<PassDescription>& passes, const std::vector<uint32_t>& outputs);`

@job
Given the passes and `outputs`, the resources the frame keeps (the picture it presents, say), say for each pass whether
it is needed: whether anything it writes reaches what the frame keeps, directly or through later passes. The result has
one `bool` for each pass, in the passes' order.

@idea
1. **One answer for each pass, "no" at first.** A pass is not needed until the walk finds a reason.
2. **From the last pass back.** A pass is needed for what the passes after it use, so those are decided first. The walk
   keeps a set: the resources whose value is still needed. It starts as `outputs`, what the frame keeps (Step 4); with
   nothing kept, nothing is needed.
3. **Needed: it writes something in the set.** With `Write` or `ReadWrite` alike: a `ReadWrite` changes the resource,
   so a needed value can come from it. The `Writes` helper of Step 8 answers it.
4. **A pass not needed changes nothing.** It will not run, so what it reads is not read, and what it writes is not
   written: the set stays as it is, and the walk [[moves]] on.
5. **A needed pass, first: out goes what it overwrites.** A resource it uses with `Write` loses its earlier value at
   this pass, so no pass before it is needed for that value.
6. **Then: in goes what it reads.** A resource it uses with `Read` or `ReadWrite` needs the value it had before this
   pass. Out first, then in: a pass that reads a resource with one use and writes it with another still needs what was
   there before it, and doing the "in" last is what keeps it. Step 4's figure is this walk over Step 1's frame.

@plan
1. In `PassesNeeded`, make the answer, `false` for each pass, and the set, a copy of the outputs.
2. Walk the passes from the last back to the first.
3. For the pass at hand: if none of its uses both writes (`Writes`, from Step 8) and names a resource in the set, go on
   to the pass before it.
4. Otherwise mark it needed. Then, for each of its uses with `Access::Write`, take that resource out of the set.
5. Then, for each of its uses with `Access::Read` or `Access::ReadWrite`, put that resource into the set, if it is not
   there already.
6. Return the answer.

@rules
one entry for each pass, false until a pass is found needed | the header: "One entry per pass". The tests compare the whole vector, `{false, true}` and so on; marking every pass needed is caught (renders/mutations.out).
from the last pass back, the set starting as `outputs` | the header: "judged from the last back, with the set of resources whose value is still needed, outputs at first". With `outputs` empty nothing is needed: the test expects `{false, false}`. Walking from the first pass forward is caught (renders/mutations.out).
a pass is needed when one of its uses writes (`Write` or `ReadWrite`) a resource in the set | the header. The test with `opaque` (writes 0) then `transparent` (`ReadWrite` 0), keeping 0, expects both needed; counting only `Write` is caught (renders/mutations.out).
a needed pass first takes out of the set each resource it uses with `Write` | the header: "what they held before it is overwritten". The test with `clear` then `draw`, both writing 0, keeping 0, expects `{false, true}`; leaving the resource in is caught (renders/mutations.out).
then puts in each resource it uses with `Read` or `ReadWrite` | the header: "what they hold before it is used"; after a `ReadWrite`, it was used, so it stays. In the test "A pass that reads and writes keeps what came before it", the case `counted` (`accumulate` uses 0 `ReadWrite` and writes 1, keeping 1) expects `clear` needed too. Putting in nothing, or only what is used with `Read`, is caught (renders/mutations.out).
out first, then in | the header's order, "takes ... out of the set" and then "puts in": a pass that reads a resource and writes it with a second use still needs what was there before it. In the same test, the case `blended` gives `blend` a `Read` of 0 and a `Write` of 0: in first, then out, would lose 0 and drop `opaque`; caught (renders/mutations.out, "10 needed: in first, then out").
a pass not needed changes nothing | the header: "A pass that is not needed changes nothing". In the test "A pass whose result nothing uses is not needed", an added `debug` pass reads 1 and writes 3. Keeping 3, `debug` and `gbuffer` are needed and `lighting` is not: if `lighting` still put 0 into the set, `shadow` would be needed too, and the test expects `{false, true, false, true}`. A pass not needed that still changes the set is caught (renders/mutations.out).

@checks

@hint
The set can be a `std::vector<uint32_t>` copied from `outputs`; a small lambda with `std::find` asks whether a resource
is in it. Taking one out takes two calls, `live.erase(std::remove(...), live.end())`: `std::remove` shifts the others forward and
returns where they end, and `erase` cuts off what is left after them. Counting down with an
unsigned index has a trap: `i >= 0` is always true. `for (size_t i = passes.size(); i-- > 0;)` stops after 0.

@pseudo
needed = false for each pass
live   = a copy of outputs
for each pass i, from the last back to 0:
    if no use of i writes (Write or ReadWrite) a resource in live:
        next pass                           (it changes nothing)
    needed[i] = true
    for each use of i with Write: take its resource out of live
    for each use of i with Read or ReadWrite:
        put its resource into live, if not there already
return needed

@mine

@seen

## Step 11 · Lifetimes {quick} `std::vector<std::optional<Lifetime>> ResourceLifetimes(const std::vector<PassDescription>& passes, const std::vector<uint32_t>& order);`

@job
Over an order, say how long each resource lives: the first and the last position in the order at which a pass touches
it, as a `Lifetime`. The result has one entry for each resource [[id]], up to the largest any pass uses; an [[id]] that
no pass in the order touches has none (`std::nullopt`).

@idea
1. **How many entries: from the passes, not the order.** The header asks for one entry for each [[id]] up to the
   largest any pass in `passes` uses, whether the order runs that pass or not. So a first walk over every use of every
   pass finds the largest [[id]]; every entry starts empty. When no pass uses any resource, the largest is taken as 0,
   which gives the header's single empty entry.
2. **Walk the order, position by position.** A life is measured along the order the frame runs in (Step 5): position 0
   is the first pass the order names, whatever its number. So the walk goes over the order, and looks up the pass each
   position names.
3. **First sight: both ends.** The first time a resource is seen, its life begins and ends at this position.
4. **Each later sight: only the end [[moves]].** Positions only grow, so the start is already right.
5. **Untouched stays empty.** An [[id]] no pass of the order touches keeps its empty entry, so Step 12 gives it no slot.

@plan
1. In `ResourceLifetimes`, find the largest resource [[id]] over every use of every pass in the passes, starting from
   `0u`.
2. Make the answer: one more entry than that [[id]], each an empty `std::optional<Lifetime>`.
3. For each position of the order, from `0u`, and each use of the pass the order names there: if that resource's entry
   is empty, set it to a `Lifetime` whose first and last are both this position; otherwise set only its last to this
   position.
4. Return the answer.

@rules
one entry for each [[id]] from 0 to the largest any pass in `passes` uses | the header: "One entry per resource [[id]], up to the largest [[id]] any pass in passes uses". The test with the order `{1}` requires exactly 3 entries for the three-pass frame (Step 8), whose passes use 0, 1 and 2: the largest is found over all the passes, not only those in the order. Finding it over the order's passes only is caught (renders/mutations.out).
when no pass uses any resource, a single entry, empty | the header says so. No test gives such passes: checked only by reading it (renders/mutations.out, "11 lifetimes: no entry when no pass uses one (passes)").
an [[id]] no pass of the order touches stays empty | the header: "nullopt for an [[id]] no pass in order touches". The order `{1}` runs `gbuffer` alone: entries 0 and 2 must be empty; giving every [[id]] a life is caught (renders/mutations.out, "11 lifetimes: every [[id]] gets one").
positions, not pass numbers | the header: "positions in the order, not pass indices". With the order `{1, 0, 2}`, resource 0 (`shadow`'s, pass 0) must start at position 1, and resource 1 at 0; pass numbers are caught (renders/mutations.out).
the first touch sets both ends; a later touch sets only `last` | the header: the first and the last position. In the order `{0, 1, 2}` resource 0 must be `{0, 2}` and resource 2 `{2, 2}`. An end that never [[moves]], and a start that [[moves]] too, are each caught (renders/mutations.out).

@checks

@hint
`std::max` over every use's resource gives the largest [[id]]; a vector of `largest + 1` `std::optional<Lifetime>` starts
all empty. `lifetime->last` reaches into an optional that has a value.

@pseudo
largest = the largest resource id any use of any pass names (0 if none)
lifetimes = largest + 1 entries, all empty
for each position in order:
    for each use of passes[order[position]]:
        if lifetimes[use.resource] is empty:
            lifetimes[use.resource] = Lifetime{position, position}
        else:
            lifetimes[use.resource].last = position
return lifetimes

@mine

@seen

## Step 12 · Memory slots {think} `std::vector<std::optional<uint32_t>> AssignMemorySlots(const std::vector<std::optional<Lifetime>>& lifetimes);`

@job
Given each resource's lifetime (Step 11's result), give each resource a memory slot, so that resources in one slot
never live at the same time. The result has one entry for each entry of `lifetimes`: its slot number, or empty for a
resource with no lifetime.

@idea
1. **Only resources that live.** An empty lifetime (Step 11: no pass of the order touches it) needs no memory: its
   entry stays empty, and it takes no part in the placing.
2. **Taken by first use.** The resources are placed in the order their lives start (the `first` of Step 11's
   `Lifetime`), and a tie keeps the [[ids]]' order, lower first. Taken that way, the slots are never more than the most
   resources alive at one position (Step 5), and no plan can use fewer. A sort that keeps ties in their order, a stable
   sort, gives the tie rule for nothing.
3. **The lowest slot that fits.** A slot fits a resource when the resource can share memory with every resource already
   in it: one alive beside any of them would share its bytes while both are in use (Step 6, "at once"). `CanAlias`,
   given in the header, says whether two lifetimes may share: true only when one ends strictly before the other
   starts. Lives that meet at one position overlap, because at that position one pass reads one and writes the other
   (Step 6, "in one pass").
4. **None fits: a new slot.** It is numbered next, after the slots already open, so slots are numbered 0, 1, 2 ... in
   the order they open.
5. **Write it down twice.** The resource's entry gets the slot's number, and the slot's list gets the resource, for the
   resources after it to be checked against. Step 5's figure is this placing for Step 1's frame.

@plan
1. In `AssignMemorySlots`, collect the [[ids]] whose lifetime is not empty, in [[id]] order.
2. Sort them by their lifetime's first position with `std::stable_sort`, so that a tie keeps the [[ids]]' order.
3. Make the answer, one empty entry for each entry of the lifetimes, and an empty list of slots, each slot a list of
   resource [[ids]].
4. For each [[id]] in the sorted order: look through the slots from slot `0u` for the first in which `CanAlias` holds
   between this resource's lifetime and the lifetime of every resource already in it.
5. If none fits, open a new, empty slot at the end of the list, and take that one.
6. Add the [[id]] to that slot's list, and set the [[id]]'s entry in the answer to the slot's number.
7. Return the answer.

@rules
one entry for each entry of `lifetimes`; empty where the lifetime is empty | the header: "One entry per resource: its slot, or nullopt for a resource nothing touches". The first slot test gives five entries, the last empty, and expects five entries back, the last empty; giving a resource with no life slot 0 is caught (renders/mutations.out).
the resources are taken by their first use | the header: "placed in order of first use"; Step 5: the fewest slots possible. Taken by [[id]], the second slot test's resource 2, first used at position 5, would take slot 0, and resource 3, alive from position 3, would need a third slot. The test expects resource 3 in slot 0 and resource 2 in slot 1; taking them by [[id]] is caught (renders/mutations.out).
a tie in first use is taken by [[id]], lower first | the header: "and of [[id]] for a tie": a result the tests can predict. The test gives two resources both first used at position 0 and expects slots `{0, 1, 0}`; higher [[id]] first is caught (renders/mutations.out). `std::stable_sort` keeps that order; `std::sort` kept it too, with libstdc++, which sorts so few by insertion (renders/mutations.out, "12 slots: std::sort for std::stable_sort (passes)"), and nothing promises it will. MSVC's `std::sort` was not tried here.
each goes in the lowest-numbered slot whose resources it can all alias with | the header; Step 6, at once: a resource alive with any one of them would share its bytes while both are in use. The first slot test, by first use: A takes slot 0; D meets A at position 1, so it opens slot 1; B and C then fit slot 0. Checking a slot's first resource only, or opening a new slot for every resource, is caught (renders/mutations.out). Checking its last resource only passes every test ("(passes)"), and is no mistake while the resources come by first use: a slot's resources then end in turn, so the last one ends latest.
"can alias" is `CanAlias`, strictly | the header: "Touching at a single pass is an overlap"; Step 6, in one pass. The second test's resource 1 starts at position 2, where resource 0 ends, and must not join it in slot 0; letting touching lives share is caught (renders/mutations.out).
no slot fits: a new one, numbered next | the header: "into a new slot, numbered next". The tests read the numbers: D of the first test must be in slot 1. Putting a resource that fits nowhere in slot 0 is caught (renders/mutations.out).

@checks

@hint
Collect the [[ids]] that have a lifetime into a vector, then `std::stable_sort` it with a comparison of their `first`.
Keep, for each slot, the list of resources in it (a `std::vector<std::vector<uint32_t>>`): a slot fits when
`CanAlias` holds against every one of them. `emplace_back()` opens a new, empty slot.

@pseudo
resources = every id r whose lifetime is not empty
stable-sort resources by lifetimes[r].first
slotOf = one empty entry for each entry of lifetimes
slots  = empty list of slots, each a list of resources
for each r of resources:
    slot = the lowest slot whose every resource other
           has CanAlias(lifetime of r, lifetime of other)
    if there is none: open a new slot at the end; slot = it
    append r to slots[slot]; slotOf[r] = slot
return slotOf

@mine

@seen

# Run the tests

## Step 13 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 65)
TestEngine.bat 65
REM this lesson and every one before it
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

The maintainer made 40 small changes to the reference implementation's code for this lesson, one at a time, and ran
these tests on each. That code has the same logic as "my code" in Steps 8 to 12, in shorter names, except its
`TopologicalOrder`, which is written another way: `renders/mutations.py` first puts the answer's `TopologicalOrder`
in its place, so every change was made to the functions this page writes (`renders/mutations.py`; its output, `renders/mutations.out`, 20 tests in each run: the 16 here and
the 4 of TestCraft.cpp, linked into every run). Each of the 32 changes that breaks a rule the tests can see was caught
by at least one test. The 8 marked "(passes)" were not, and are not meant to be: each gives results these tests accept.
Four break a rule no test here reaches, so the page calls it "checked only by reading it": `ReadWrite` not counted as
a write in `DependenciesOf`, and write after write not counted as an edge (both Step 8), no entry at all when no pass uses a resource (Step 11), and `std::sort` for
`std::stable_sort` (Step 12; libstdc++ sorts so few by insertion, which keeps ties in order; MSVC's `std::sort` was not
tried here). Four give the same answers here: `>` for `>=` in `OrderIsValid`, since a pass is never its own
dependency; an entry out of range skipped by `OrderIsValid`, since the one such order the tests give is refused for its
missing pass (Step 9); a slot checked against its last resource only, since resources taken by first use end in turn in their
slot; and `TopologicalOrder` returning the order as declared, which is always valid here (Step 3).

@box At work
Engines that build each frame from passes this way often call the graph a frame graph or a render graph. Each pass
declares what it reads and writes, and from that the engine orders the passes, drops what nothing uses, and lets
short-lived targets share memory. The habit worth taking from this lesson is Step 6's: memory shared between two
targets is a fact no validation message reported here, so the plan itself has to be right, and checked by tests like
these.
@end

# Where this shows up next

- [Lesson 66](lesson:66) turns each edge into the barrier it needs: stages, access masks and layouts, derived from
  what each pass does with a resource.
