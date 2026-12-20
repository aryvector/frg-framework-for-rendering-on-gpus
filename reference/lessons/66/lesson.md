lesson: 66
title: The render graph, part two
emoji: 🔗
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each checked.
shape: 4

# Warm-up

One fixit from Lesson 65, about ten minutes. A colleague's frame never draws its opaque objects: before you open a
hint, say which `Access` a pass that blends onto a target declares for it, and why.

@fixit 65a

# Before you start

@outcome
Lesson 65 worked out which pass waits for which. This lesson works out what the wait is: the barrier between two uses
of one image, from what each pass does with it. A table from each use to its stages, accesses and layout. Whether two
uses need a barrier, the barrier itself, and whether a barrier written by hand is wider than it needs to be. Measured
first, on the course's GPU (Mesa's lavapipe, a GPU in software): the rows a first draft gets wrong. Your
`RenderGraph.cpp` gains four functions; 14 tests, none of which needs a GPU.

**Time:** about two hours. Ten minutes of warm-up, forty of reading with measurements, then four steps, each checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · From an edge to a barrier {background}

**What it is for.** An edge of Lesson 65 says that `lighting` waits for `shadow`. The GPU cannot run "waits for": it
needs a barrier, with every field filled in.

**Where it sits.** A *barrier* ([Lesson 26](lesson:26#step-2), Step 2) is a command between two others that makes the
second wait for the first. It has two halves ([Lesson 26](lesson:26#step-3), Step 3):

- the *source half*: the *stages* that must finish, and the writes among them to make *available*, out of the GPU's
  caches. A stage is one part of the GPU's work (`COPY` for copies, `FRAGMENT_SHADER`). Each write is named by an
  *access*, one kind of read or write (`TRANSFER_WRITE`, `SHADER_SAMPLED_READ`);
- the *destination half*: the stages that must wait, and the accesses that must see those writes.

For an image it also [[moves]] it from one *layout* (how its memory is arranged for one kind of use) to the next.
Lesson 26's `ComputeBarrierMasks` chose both halves from the two layouts alone. A graph knows more: what each pass does
with the image. `Usage`, given in `RenderGraph.hpp`, names it, and each usage has one row of stages, accesses and a
layout:

@figure table

**One barrier, by numbers.** A pass draws into an image (`ColourAttachment`), and the next samples it
(`SampledTexture`). The source half comes from the earlier pass's row, the destination half from the later pass's:

@figure halves

The pass author writes "samples the shadow map"; the table knows that sampling is `FRAGMENT_SHADER`,
`SHADER_SAMPLED_READ` and `SHADER_READ_ONLY_OPTIMAL`. A row written once can be tested; worked out by hand at each
barrier, it can be wrong at any one of them.

## Step 2 · Measured: two rows that are easy to get wrong {background}

**What it is for.** A row that is short of one stage or one access is a hazard in every barrier built from it.

**Where it sits.** These are the colour and depth rows of Step 1's table. Lesson 26, Step 4 measured the same mistakes
for its own table; here they are again, beside this lesson's rows.

A first draft could give a colour attachment the write alone, since a draw writes it, and depth `EARLY_FRAGMENT_TESTS`
alone, since that is where the depth test runs. Words from Lesson 26, Step 4: *rendering* is the stretch of a
command buffer whose draws write into *attachments*, the images a draw writes into. A *load*
(`VK_ATTACHMENT_LOAD_OP_LOAD`) at its start reads what the attachment holds, and a *store* at its end writes it back.
The *fragment tests* compare each pixel's depth with the depth attachment, at `EARLY_FRAGMENT_TESTS` or
`LATE_FRAGMENT_TESTS`.

`renders/measure66.cpp` records each case in plain Vulkan, with *synchronization validation* on: the part of the
validation layer that reports two accesses nothing orders, a *hazard* ([Lesson 26](lesson:26#step-2), Step 2). Its
message handler returns `VK_FALSE`, so every call goes on and the layer judges each case to its end. Its first line
names the layer and the GPU:

@terminal renders/make.out 1-13

- Cases 1 and 5 are the destination half. The load reads the attachment, and a destination with the write alone does
  not order that read after the barrier's change of layout: a read after write. The layer's own words for case 1, in
  `renders/words.out`, end: "The current synchronization allows VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT accesses at
  VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, but to prevent this hazard, it must allow
  VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT accesses at VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT." With the read
  added (cases 2 and 6), nothing.
- Case 3 is the source half. The rendering drew nothing: it cleared the attachment and stored it. The store is a
  write at `LATE_FRAGMENT_TESTS` (the layer names it in `renders/words.out`), and a source with the early stage alone
  does not wait for it: a write after write. With both stages (case 4), nothing.

So the colour row reads and writes, and the depth row reads and writes at both stages. Blending reads the colour
attachment too, and the depth test reads depth.

@details Deeper: where the specification says it
In the specification (Vulkan-Docs 1.4.357, `renders/spec357.txt`), `VK_ATTACHMENT_LOAD_OP_LOAD` "specifies that the
previous contents of the image within the render area will be preserved as the initial values. For attachments with a
depth/stencil format, this uses the access type VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT. For attachments with a
color format, this uses the access type VK_ACCESS_COLOR_ATTACHMENT_READ_BIT." Lesson 26, Step 4 quotes where it puts a
depth attachment's load and store: at the early and the late fragment tests.
@end

## Step 3 · Measured: when a barrier is needed {background}

**What it is for.** A barrier where none is needed makes work wait for nothing; none where one is needed is a hazard.

**Where it sits.** Between two rows of the table: Step 8 answers it from them, before Step 9 builds the barrier.

A first draft could say "none" for the same usage twice: nothing changes, it seems. Two copies into one image with
nothing between them, then two copies out of it. Then a copy out followed by a change of layout for sampling, its
source half naming no stage, and the same with the copy's stage:

@terminal renders/make.out 14-21

- Case 7: two writes with nothing between them are a hazard, even of the same usage.
- Case 8: two reads in one layout are none.
- Case 9: two reads in different layouts are a hazard all the same. The change of layout writes the image, so it must
  wait for the read before it.
- Case 10: naming the copy's stage is enough, with no access. A read leaves nothing to make available
  ([Lesson 26](lesson:26#step-4), Step 4), so the source half keeps only what the earlier use writes.

@figure needs

## Step 4 · Measured: the present, and a barrier of nothing {background}

**What it is for.** The last barrier of a frame [[moves]] the image to `PRESENT_SRC_KHR`, the layout the window
system reads it in; the *present* then hands the image to the screen.

**Where it sits.** The present waits on a *semaphore*, the signal the frame's submission gives when its work is done
([Lesson 36](lesson:36#step-7), Step 7). FRG's submission signals it at `ALL_COMMANDS`: the signal waits for every
command before it, the barrier's change of layout included.

**No access.** Presenting makes the image's writes visible itself; the barrier only makes them available, which its
source half does.

**The stage.** With the signal at `ALL_COMMANDS`, as FRG's is, `NONE` would do (Lesson 36, Step 7). The
specification's note on presenting recommends `BOTTOM_OF_PIPE` as the destination stage, and in a destination half
synchronization2 counts that bit as `NONE`: Lesson 36, Step 7 reads it the same way. A graph's present pass does not
know which stage the frame's semaphore is signalled at, so the row names `COLOR_ATTACHMENT_OUTPUT`, the stage the frame
wrote the image at, which is right at either. The test "Present is the end of the line" wants that stage exactly: a
row with `BOTTOM_OF_PIPE` or `NONE` fails it (`renders/mutations.out`).

Lesson 36's frames, built against the reference engine with the destination stage of Lesson 26's row for
`PRESENT_SRC_KHR` changed: first `BOTTOM_OF_PIPE`, then `NONE`, the note's stage in synchronization2's words. Eight
frames each, in a window; both of the program's message handlers, its own and FRG's, return `VK_FALSE`. Lesson 36's
`measure36.cpp` turns synchronization validation on in every run. These two runs leave out its line naming the layer:
it is the layer of line 1 above, which the script that made `make.out` ran just before them, on the same machine.

@terminal renders/make.out 28-35

Nothing reported for either, and `EndFrame` succeeded every time: with the signal at `ALL_COMMANDS` both are allowed.
The layer's silence alone proves nothing; Lesson 36, Step 7 argues the stage from the specification's text.

Then the barrier itself, in plain Vulkan again: the present's row with access 0, with `MEMORY_READ`, and then a
barrier whose stages, accesses and layouts are all 0:

@terminal renders/make.out 22-27

Cases 11 and 12 show only that the barrier is accepted: nothing is presented, so the layer has nothing to judge the
access by. The row names none. Case 13 is the reason `BarrierFor` (Step 9) says "none" in its type: a barrier of zeros
recorded wherever none is needed would never be reported.

@details Deeper: the specification's words, and the two cases' image
From Vulkan-Docs 1.4.357 (`renders/spec357.txt`). On presenting: "Any writes to memory backing the images referenced by
the pImageIndices and pSwapchains members of pPresentInfo, that are available before vkQueuePresentKHR is executed, are
automatically made visible to the read access performed by the presentation engine." The note on this barrier: "the
dstAccessMask member of the VkImageMemoryBarrier should be 0, and the dstStageMask parameter should be
VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT". The synchronization chapter: `VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT` is
"equivalent to VK_PIPELINE_STAGE_2_NONE in the second scope", the second scope being the destination half.

The image of cases 11 and 12 is an ordinary 16 by 16 image, not a swapchain's, though the specification says
"VK_IMAGE_LAYOUT_PRESENT_SRC_KHR must only be used for presenting a presentable image for display". Layer 1.4.357 said
nothing about that either.
@end

## Step 5 · Too wide {background}

**What it is for.** A barrier can be wrong in two ways and slow in a third:

@figure failures

**Where it sits.** Step 10's `BarrierIsOverbroad` compares a barrier with the one the table requires (Step 9's): it is
overbroad when it covers all of it and is not the same.

**"Covers", by numbers.** `ALL_COMMANDS` in both halves is always correct: everything after the barrier waits for
everything before it, the waiting a graph's narrow barriers are there to avoid. But `ALL_COMMANDS` is a bit of its
own, not the other stages joined:

| Mask test | Result |
|---|---|
| `ALL_COMMANDS & COLOR_ATTACHMENT_OUTPUT` | 0: a plain test says the stage is missing |
| `ALL_COMMANDS` as Vulkan reads it | every stage |

Six more bits stand for others the same way. This lesson calls the seven, `ALL_COMMANDS` and these six, the *wide
bits*. Of the stages, `ALL_GRAPHICS` stands for the graphics stages (of the table's, `COLOR_ATTACHMENT_OUTPUT`, both
fragment tests and `FRAGMENT_SHADER`), and `ALL_TRANSFER` for `COPY` and the other transfer stages. Of the accesses,
`MEMORY_READ` stands for every read, `MEMORY_WRITE` for every write, `SHADER_READ` for the sampled and the storage
read, and `SHADER_WRITE` for the storage write.

`kReadAccesses` and `kWriteAccesses`, given in the header, are the reads and the writes the table uses, with
`MEMORY_READ` in the first and `MEMORY_WRITE` in the second.

@details Deeper: the registry's own lists
The registry of 1.4.357 (`vk.xml`, quoted in `renders/spec357.txt`) gives each wide bit's list. `ALL_GRAPHICS` also
stands for the vertex, tessellation, geometry, task and mesh shader stages and more. `SHADER_READ` also stands for the
ray tracing binding table read and one vendor's tile attachment read, and `SHADER_WRITE` for that vendor's tile
attachment write. For `SHADER_WRITE` the synchronization chapter's own text is shorter: it "is equivalent to
VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT" (`renders/spec357.txt`); this page follows the registry's list. The table uses
none of the extra bits, so Step 10 counts each wide bit as the table's bits only, which gives the same answers under
either reading.
@end

# Part 2 · Where the code goes

## Step 6 · One file of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/FrameGraph/RenderGraph.cpp` (yours, from Lesson 65) | `StageAccessFor`, `NeedsBarrier`, `BarrierFor`, `BarrierIsOverbroad`, after Lesson 65's functions | 7 to 10 |

The four functions go at the end of the file, still inside `namespace FRG::FrameGraph`. The top of the file already
has all they use: the module's `Pch.hpp`, and `FrameGraph/RenderGraph.hpp`, which declares them. `RenderGraph.hpp`
gives `Usage`, `StageAccess`, `Barrier`, `kWriteAccesses` and `kReadAccesses`. Run `TestEngine.bat 66` from the `frg`
folder before writing anything. All 14 tests wait, for four functions:

@terminal sim/step-0.txt 4-46

# Part 3 · Build it

## Step 7 · The table {quick sim=7} `StageAccess StageAccessFor(Usage usage) noexcept;`

`StageAccessFor` is Step 1's table as code. `StageAccess`, given in the header, is one row: `stage`, `access` and
`layout`, in that order.

```
StageAccess sampled = StageAccessFor(Usage::SampledTexture);
    // FRAGMENT_SHADER, SHADER_SAMPLED_READ, SHADER_READ_ONLY_OPTIMAL
StageAccess colour = StageAccessFor(Usage::ColourAttachment);
    // COLOR_ATTACHMENT_OUTPUT, COLOR_ATTACHMENT_READ | COLOR_ATTACHMENT_WRITE, COLOR_ATTACHMENT_OPTIMAL
StageAccess present = StageAccessFor(Usage::Present);
    // COLOR_ATTACHMENT_OUTPUT, 0 (no access), PRESENT_SRC_KHR
```

The comments write the flags short: in code they are synchronization2's, `VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT`,
`VK_ACCESS_2_SHADER_SAMPLED_READ_BIT`, and `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL` for the layout.

**The contract.** For each of the eight usages, its row of Step 1's table, with the exact bits: `COPY`, not
`ALL_TRANSFER`; `SHADER_SAMPLED_READ`, not `SHADER_READ`. An empty `StageAccess` for a value outside the enum. Nothing
can fail.

Further cases: the five tests of this step compare every field of all eight rows with `==`, so a wider bit in a row
fails as surely as a missing one.

**Also required.**

- No `default` in the `switch`: a usage added to the enum later would fall into it in silence. MSVC 19.51 warns about
  a missed usage only with warning C4062 turned on, which `TestEngine.bat` does not do; even `/W4` leaves it off
  (`renders/switch.out`). So it is checked only by reading.
- After the `switch`, return an empty row: without it, `TestEngine.bat 66` lists cl's warning C4715,
  "'FRG::FrameGraph::StageAccessFor': not all control paths return a value" (`renders/noreturn.out`).
- The definition says `noexcept` as the declaration does: without it, cl refuses the definition with error C2382, the
  function's name and then "redefinition; different exception specifications".

**Write** `StageAccessFor`, at the end of your `RenderGraph.cpp`.

@details Need a reminder? Returning a structure, and joining bits
`return {a, b, c};` makes the function's return type from the three values, in the order its members are declared. Two
flags in one mask are joined with `|`: `VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT`
holds both bits.
@end

@nudge
Which C++ statement picks one of eight values, and where does each row come from?

@nudge
What does the function return for a number that is none of the eight, once the `switch` is done?

@mine

@seen The five tests of the table pass. The other nine wait: three for `NeedsBarrier`, six for `BarrierFor`, two of them its own and four that use it to make the barrier they compare with.

## Step 8 · Any barrier at all {think sim=8} `bool NeedsBarrier(Usage before, Usage after) noexcept;`

`NeedsBarrier` answers Step 3's question for two uses of one image, the earlier `before` and the later `after`, from
their two rows:

```
bool twoCopiesIn = NeedsBarrier(Usage::TransferDest, Usage::TransferDest);         // true: write after write
bool twoSamples = NeedsBarrier(Usage::SampledTexture, Usage::SampledTexture);      // false: two reads, one layout
bool copyThenSample = NeedsBarrier(Usage::TransferSource, Usage::SampledTexture);  // true: the layout changes
```

**The contract.** True when either row's access has a bit of `kWriteAccesses`, or the two rows' layouts differ;
otherwise false. Nothing can fail.

Further cases, from the tests:

| `before` | `after` | Result |
|---|---|---|
| `StorageRead` | `StorageWrite` | true: a write after a read, in one layout |
| `StorageWrite` | `StorageRead` | true: a read after a write, in one layout |
| `ColourAttachment` | `SampledTexture` | true: a read after a write |
| `ColourAttachment`, `DepthAttachment` or `StorageWrite` | the same | true: write after write |
| `StorageRead` | `SampledTexture` | true: `GENERAL` to `SHADER_READ_ONLY_OPTIMAL` |
| `StorageRead`, `TransferSource` or `Present` | the same | false |

@byhand
Q: A version that says "none" first whenever `before == after`. What does it give for `twoCopiesIn`?
A: false: the hazard of Step 3, case 7. The test "A write needs one, even before the same usage again" fails.
Q: A version that looks only at the earlier row's write. `NeedsBarrier(Usage::StorageRead, Usage::StorageWrite)`?
A: false: the read writes nothing, and the write after it is left unordered. The same test fails.
Q: A version that ignores the layouts. `copyThenSample`?
A: false: Step 3, case 9. "Two reads in different layouts still need one" fails.
Q: A version that counts every access, reads too. `twoSamples`?
A: true: two reads made to wait for each other. "The same read twice needs no barrier" fails.

**Write** `NeedsBarrier`.

@details Need a reminder? Asking a mask for bits
`x & y` keeps the bits that `x` and `y` both have, and `x | y` every bit that either has: `0b0110 & 0b0011` is
`0b0010`, and `0b0100 | 0b0001` is `0b0101`. So `(x & y) != 0u` is true when `x` has at least one bit of `y`.
@end

@nudge
Which function gives you each usage's stages, accesses and layout?

@nudge
"A write on either side": can one mask test over both rows' accesses answer that?

@nudge
Two reads can still need a barrier. What else differs between the two rows?

@mine

@seen The three tests of `NeedsBarrier` pass too: 8 of 14. The other six wait for `BarrierFor`.

## Step 9 · The barrier {quick sim=9} `std::optional<Barrier> BarrierFor(Usage before, Usage after) noexcept;`

`BarrierFor` builds Step 1's barrier from the two rows, or says that none is needed. `Barrier`, given in the header,
has six fields, in this order: `srcStage`, `srcAccess` (the source half), `dstStage`, `dstAccess` (the destination
half), `oldLayout` and `newLayout`.

```
std::optional<Barrier> b = BarrierFor(Usage::ColourAttachment, Usage::SampledTexture);
    // source: COLOR_ATTACHMENT_OUTPUT, COLOR_ATTACHMENT_WRITE (the colour read left out)
    // destination: FRAGMENT_SHADER, SHADER_SAMPLED_READ
    // layouts: COLOR_ATTACHMENT_OPTIMAL to SHADER_READ_ONLY_OPTIMAL
std::optional<Barrier> none = BarrierFor(Usage::SampledTexture, Usage::SampledTexture);
    // empty: no barrier is needed
```

**The contract.** Empty when `NeedsBarrier` says none. Otherwise: the source stage is `before`'s, and its access only
`before`'s writes (the bits of `kWriteAccesses`); the destination stage and access are `after`'s, whole; the old layout
is `before`'s, the new `after`'s. Nothing can fail.

Further cases, from the tests:

| `before` | `after` | Result |
|---|---|---|
| `TransferSource` | `SampledTexture` | source `COPY`, access 0: a read leaves nothing to make available (Step 3, case 10) |
| `SampledTexture` | `ColourAttachment` | destination access `COLOR_ATTACHMENT_READ` and `COLOR_ATTACHMENT_WRITE`: a load reads (Step 2) |
| `TransferDest` | `TransferDest` | a barrier: write after write |

**Also required.** "None" is an empty `std::optional`, never a barrier of zeros: Step 4, case 13.

**Write** `BarrierFor`.

@details Need a reminder? std::optional
`std::optional<Barrier>` holds a `Barrier`, or nothing (Lesson 06's `SelectBestDevice` returns one:
[Lesson 06](lesson:6#step-11), Step 11). `return std::nullopt;` returns nothing; returning a `Barrier` fills it.
`b.has_value()` asks which, and `*b` is the `Barrier` it holds.
@end

@nudge
Which of your functions already knows whether a barrier is needed, and what do you return when it says no?

@nudge
Of the earlier row's access, which bits does the source half keep?

@mine

@seen `BarrierFor`'s two tests pass: 10 of 14. The four overbroad tests wait for `BarrierIsOverbroad`.

## Step 10 · Too wide {think sim=10} `bool BarrierIsOverbroad(const Barrier& proposed, const Barrier& required) noexcept;`

`BarrierIsOverbroad` asks Step 5's question of a barrier someone proposed, against the one `BarrierFor` requires.
`required` here is Step 9's barrier `b`, the `Barrier` it holds:

```
Barrier required = *BarrierFor(Usage::ColourAttachment, Usage::SampledTexture);
Barrier wide = required;
wide.srcStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
wide.dstStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
bool wideOver = BarrierIsOverbroad(wide, required);       // true: it covers every stage, and differs
bool sameOver = BarrierIsOverbroad(required, required);   // false: nothing differs
Barrier narrow = required;
narrow.dstAccess = 0u;
bool narrowOver = BarrierIsOverbroad(narrow, required);   // false: the sampled read is missing, so it is wrong, not wide
```

**The contract.** True when both hold. It *covers*: each of its four masks (both stages, both accesses) covers the
required one, counting each wide bit of Step 5 as the table's bits it stands for, and `ALL_COMMANDS` as every stage. And
it *differs*: one of the four masks is not equal to the required one, bit for bit. The layouts are in neither. Nothing
can fail.

Further cases, from the tests: the proposed barrier is the required one with one or two fields changed.

| Required | Changed | Result |
|---|---|---|
| `required` | `dstAccess` `MEMORY_READ` | true |
| `required` | `srcAccess` `MEMORY_WRITE` | true |
| `required` | `dstAccess` `MEMORY_WRITE` | false: a write is no read |
| `required` | `dstStage` `ALL_GRAPHICS` | true |
| `required` | `dstAccess` `SHADER_READ` | true |
| `required` | `oldLayout` `UNDEFINED` | false: another barrier, not a wider one |
| `required` | `srcStage` `ALL_COMMANDS`, `dstAccess` 0 | false: wider in one mask, missing in another |
| `required` | `srcStage` `ALL_COMMANDS`, `dstStage` `NONE` | false: nothing waits |
| `DepthAttachment` to `SampledTexture` | `srcStage` `ALL_GRAPHICS` | true: both fragment test stages |
| `TransferDest` to `StorageRead` | `srcStage` `ALL_TRANSFER` | true |
| `TransferDest` to `StorageRead` | `dstStage` `ALL_GRAPHICS` | false: `COMPUTE_SHADER` is not a graphics stage |
| `TransferDest` to `StorageRead` | `dstAccess` `SHADER_READ` | true |
| `StorageWrite` to `SampledTexture` | `srcAccess` `SHADER_WRITE` and `SHADER_STORAGE_READ` | true |
| `StorageWrite` to `SampledTexture` | `srcAccess` `SHADER_READ` | false: no write |

@figure overbroad

@byhand
Q: A version with no special case for `ALL_COMMANDS`. What does it give for `wideOver`?
A: false: `ALL_COMMANDS & COLOR_ATTACHMENT_OUTPUT` is 0, so the source stage looks missing. The test "An ALL_COMMANDS
barrier is recognised as overbroad" fails.
Q: A version that returns "differs" alone. `narrowOver`?
A: true: a barrier missing the read called merely wide. "A barrier narrower than required is not merely overbroad"
fails.
Q: A version that counts the old layout in "differs". The `UNDEFINED` case?
A: true. The `ALL_COMMANDS` test fails: it expects false there.
Q: A version in which `SHADER_READ` stands for every read and every write. The last case of the table?
A: true: the storage write counts as covered. The test of the four other wide bits fails.
Q: A version whose `ALL_GRAPHICS` also stands for `VERTEX_SHADER`, as Vulkan's does. Which test changes?
A: None: no row of the table has the vertex stage, so no required barrier holds it. Checked only by reading.

**Also required.** `SHADER_WRITE` alone in place of `SHADER_STORAGE_WRITE` covers it and differs from it bit for bit,
so it counts as overbroad: a barrier flagged for a look, nothing worse. By the chapter's text quoted in Step 5's Deeper
box the two mean the same access; the function compares bits all the same. No test gives that case: checked only by
reading.

**Write** `BarrierIsOverbroad`.

@details Need a reminder? Clearing bits, and "has every bit"
`~y` turns every bit of `y` over, so `x &= ~y;` clears from `x` every bit of `y` and keeps the rest: `0b0111` becomes
`0b0010` with `y = 0b0101`. `(x & y) == y` is true when `x` has every bit of `y`: with `x = 0b0110`, true for
`y = 0b0100`, false for `y = 0b0101`, and true for `y = 0`.
@end

@details Need a reminder? A helper only this file sees
In `a.cpp`, `namespace { int Twice(int x) { return 2 * x; } }` makes a `Twice` that only `a.cpp` sees: no header
declares it, and `b.cpp` may have a `Twice` of its own.
@end

@nudge
Four masks, one "covers" question each, two kinds of mask. How many small [[helpers]] does that take?

@nudge
For a wide bit the proposed mask has, which required bits can you stop looking for?

@nudge
Equal is not overbroad, and missing is not overbroad. Which two answers must both be yes?

@mine

@seen All 14 pass.

# Run the tests

## Step 11 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 66
TestEngine.bat 66 upto
```

@tests
A usage maps to one stage, access and layout | the plain rows
A colour attachment is read as well as written | the load's read
Depth is used at both fragment test stages | the late store
Storage use is GENERAL, not an optimal layout | `GENERAL`
Present is the end of the line | no access
The same read twice needs no barrier | no false barrier
A write needs one, even before the same usage again | write after write
Two reads in different layouts still need one | the layout change
A barrier carries both sides of the transition | source, then destination
No barrier means nullopt, not an empty one | `std::nullopt`
An ALL_COMMANDS barrier is recognised as overbroad | `ALL_COMMANDS`, and no layouts
MEMORY_READ and MEMORY_WRITE cover every read and every write | the access flags' own
ALL_GRAPHICS, ALL_TRANSFER, SHADER_READ and SHADER_WRITE cover what they stand for | the other four
A barrier narrower than required is not merely overbroad | wrong is not wide

**Done when** all 14 pass, and `TestEngine.bat 66 upto` passes too. None needs a GPU.

@details Deeper: how the tests themselves were tested
41 wrong versions of the [[reference]] engine's code for this lesson, each one mistake against a rule of Steps 7 to 10,
were run through `TestEngine.bat 66` (`renders/mutations.py`, `renders/mutations.out`). 40 fail at least one of the 14
tests. The one marked "(passes)" is Step 10's last By-hand question: `ALL_GRAPHICS` counted as the vertex shader stage
too, a stage no row of the table has.
@end

@box At work
In an engine with a render graph, a table like this is where much of its barrier knowledge lives: a pass names its
usages, and every barrier of every frame comes from the rows. A wrong row is wrong in every frame that uses it. That is
also why it is cheap to find: a test of the row, as here, or synchronization validation. Validation found the missing
accesses and stages of Steps 2 and 3. It says nothing of a barrier that orders nothing: Step 4's barrier of zeros drew
no message.
@end

# Where this shows up next

- [Lesson 67](lesson:67) is render passes and subpasses: the older way of describing a frame's rendering, with its
  dependencies declared inside the render pass.
