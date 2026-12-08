lesson: 66
title: The render graph, part two
emoji: 🔗
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each checked.

# Warm-up

One fixit from Lesson 65, about ten minutes. A colleague's frame never draws its opaque objects: before you open a
hint, say which `Access` a pass that blends onto a target declares for it, and why.

@fixit 65a

# Before you start

@outcome
Lesson 65 worked out which pass waits for which. This lesson works out what the wait is: the barrier between two uses
of one image, from what each pass says it does with it, a colour attachment, a sampled texture, a copy. A table from
each usage to its stages, accesses and layout; whether two usages need a barrier at all; the barrier itself; and
whether a barrier someone wrote by hand is wider than it needs to be. Measured first, on the course's GPU, with the
validation layer's synchronization checks on: the rows a first draft gets wrong, each beside this lesson's row.
Your `RenderGraph.cpp` gains four functions. 14 tests, none of which needs a GPU.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · From an edge to a barrier {background}

An edge of Lesson 65 says that one pass must wait for another. The GPU needs more than that: which of the earlier
pass's work must finish (its [[pipeline]] stages), which of its writes must be made available, which of the later
pass's work waits, and which layout the image [[moves]] from and to. Lesson 26's `ComputeBarrierMasks` chose these from
two layouts. A graph knows more: what each pass does with the image. `Usage`, given in `RenderGraph.hpp`, names it,
and a table gives each usage's stages, accesses and layout:

@figure table

A barrier then takes its source half from the earlier pass's row, and its destination half from the later pass's:

@figure halves

The pass author writes "samples the shadow map"; the table knows that sampling is `FRAGMENT_SHADER`,
`SHADER_SAMPLED_READ` and `SHADER_READ_ONLY_OPTIMAL`. Written once, a row can be tested; worked out by hand at every
barrier, it can be wrong at any one of them.

## Step 2 · Measured: two rows that are easy to get wrong {background}

A first draft of the table could give a colour attachment the write alone, since a draw writes it, and depth
`EARLY_FRAGMENT_TESTS` alone, since that is where the depth test runs. Lesson 26, Step 4 measured why both are wrong,
for its own table. Here the same rows again, each beside this lesson's (`renders/measure66.cpp`, run by
`renders/make.sh`: measured with validation layer 1.4.357, the course's, on lavapipe (llvmpipe, a software GPU; Vulkan
1.4.318); everything it printed but the loader's own messages is in `renders/make.out`, the layer's words in
`renders/words.out`; `renders/layer.out` records a second run that shows the layer library loaded). The program's own message handler returns `VK_FALSE`, which lets every call go on, so each case
runs to its end and the layer judges all of it. First an
image copied in, then [[moved]] to an attachment layout and loaded by a rendering, the barrier's destination half with the
write alone, then with the read too (cases 1 and 2). Then a depth attachment cleared and stored by a rendering, and
copied out, the barrier's source half with the early stage alone, then with both (cases 3 and 4). Then the first pair
again for depth: a depth attachment copied in and loaded, the destination half with the write alone, then with the
read too (cases 5 and 6):

@terminal renders/make.out 1-12

Cases 1 and 5 are the destination half. A load reads the attachment: in the specification's words,
`VK_ATTACHMENT_LOAD_OP_LOAD` "For attachments with a depth/stencil format, this uses the access type
VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT. For attachments with a color format, this uses the access type
VK_ACCESS_COLOR_ATTACHMENT_READ_BIT". The layer names the load's read, and the barrier's own change of layout as the
write before it, made visible to the attachment's writes only: the image "was previously written during an image
layout transition initiated by vkCmdPipelineBarrier2. The current synchronization allows
VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT accesses at VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, but to prevent
this hazard, it must allow VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT accesses" (layer 1.4.357, `renders/words.out`). With
the read in the destination (cases 2 and 6), nothing. Blending reads the colour attachment too, and the depth test
reads depth.

Case 3 is the source half. The layer names the write it found unordered: the image "was previously written at the end
of the render pass instance (vkCmdEndRendering) by the attachment storeOp", a write of
`VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT` "at VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT": the store (layer
1.4.357 again). Lesson 26, Step 4 quoted where Vulkan's specification puts a depth attachment's load,
in EARLY_FRAGMENT_TESTS, and its store, in LATE_FRAGMENT_TESTS, and measured this same hazard. So even a rendering
that never writes `gl_FragDepth` leaves a write at the late stage, and the row needs both stages (case 4).

## Step 3 · Measured: when a barrier is needed {background}

A first draft of `NeedsBarrier` could say "none" for the same usage twice: nothing changes, it seems. Two copies into
one image, then two copies out of it, nothing between them; then a copy out followed by a change of layout for
sampling, its source naming no stage, and the same with the copy's stage:

@terminal renders/make.out 13-20

Two writes with nothing between them are a hazard, the same usage or not (case 7). Two reads in one layout are none
(case 8). Two reads in different layouts need a barrier anyway: the change of layout writes the image, so it must
wait for the read before it, and case 9 is the hazard when it does not. Case 10's barrier names the copy's stage and
no access: a read has nothing to make available (Lesson 26, Step 4), so the source half keeps only what the earlier
usage writes.

@figure needs

## Step 4 · Measured: the present, and a barrier of nothing {background}

The barrier into `PRESENT_SRC_KHR` hands the image to presentation. Presenting is not a pipeline stage: it waits on
the semaphore the frame's submission signals (Lesson 36). That settles the row's access and its stage.

**No access.** Presenting makes the image visible itself. In the specification's words: "Any writes to memory backing
the images referenced by the pImageIndices and pSwapchains members of pPresentInfo, that are available before
vkQueuePresentKHR is executed, are automatically made visible to the read access performed by the presentation
engine." The barrier only has to make the writes available, which its source half does.

**A real stage.** The change of layout must be done before that semaphore is signalled. Lesson 36, Step 7 showed why
that needs a real stage in the barrier's destination half. The signal, at `ALL_COMMANDS`, waits for the work before
it, in the stages it names. The change of layout belongs to the barrier: it happens after the barrier's source half
and before its destination half. With `NONE` as the destination, nothing after the barrier is ordered after the
change, the signal included. Lesson 36, Step 7 ran that mistake under both validation layers on this machine: layer
1.3.275 reported a hazard at every present, and layer 1.4.357, the course's, reported nothing. This step runs it again
below, beside the stage that looks like the fix.

`BOTTOM_OF_PIPE` looks like the obvious choice, and the specification's own note on presenting recommends it: "the
dstAccessMask member of the VkImageMemoryBarrier should be 0, and the dstStageMask parameter should be
VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT". But a barrier's destination half is its second scope, and there that bit names
no stage. The synchronization chapter says so for the older barrier structure, the one the note names:
`VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT` "specifies no stage of execution when specified in the second scope". It says
the same for the newer structure this course uses: `VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT` is "equivalent to
VK_PIPELINE_STAGE_2_NONE in the second scope". So the note and the chapter agree: read together, the specification
recommends a destination with no stage, and the note gives its reason, "there is no need to delay subsequent
processing". That is the opposite of Lesson 36's reasoning above. (This step's quotations, and Step 2's, are from the
specification's sources, Vulkan-Docs version 1.4.357: `renders/spec357.txt`.) Lesson 36's renderer, eight frames, with Lesson 26's
row into `PRESENT_SRC_KHR` given the destination stage `BOTTOM_OF_PIPE`, under each layer (`renders/make.sh` runs the
same program twice and shows which layer library the loader opened each time):

@terminal renders/make.out 27-36

Nothing reported by either. Then the same with `NONE`, Lesson 36's mistake, as the control: it shows whether each
layer can see this kind of mistake at all.

@terminal renders/make.out 37-53

(The handle values in the message are this run's; another run may give others. `EndFrame` succeeds all the same, for two reasons. Both of
the program's message handlers, its own and FRG's, return `VK_FALSE`, so the layer reports and the present goes on,
and the driver returns `VK_SUCCESS`. And the report comes at `vkQueuePresentKHR`, whose result `EndFrame` reads itself,
without `FRG_CHECK`, so the report does not become a failure, as Lesson 36, Step 7 explains.) Layer 1.3.275 reports `NONE` as a hazard at all eight
presents, and `BOTTOM_OF_PIPE` not at all: it does not treat `BOTTOM_OF_PIPE` as `NONE` in a barrier's destination.
Layer 1.4.357 reports neither, so here it cannot tell the two apart, and its silence about `BOTTOM_OF_PIPE` says
nothing. Neither layer is a promise of Vulkan's. So three things stand side by side. The specification, read
together, recommends no destination stage. Lesson 36's reasoning says that a destination with no stage leaves the
change of layout unordered against the signal, and layer 1.3.275 reports that for `NONE`, though not for
`BOTTOM_OF_PIPE`. Layer 1.4.357 reports nothing either way. `COLOR_ATTACHMENT_OUTPUT` is legal, and safe under either
reading: a real stage, inside the signal's `ALL_COMMANDS`, the stage the frame wrote the image at, and Lesson 26's row, with which Lesson 36 measured nothing reported under either layer. So this lesson's
row is `COLOR_ATTACHMENT_OUTPUT`, no access, `PRESENT_SRC_KHR`.

The barrier itself, with access 0 and with `MEMORY_READ`, and then a barrier whose stages, accesses and layouts are
all 0:

@terminal renders/make.out 21-26

Layer 1.4.357 accepts access 0 and `MEMORY_READ` alike: nothing is presented here, so it has nothing to judge them by.
The image of cases 11 and 12 is an ordinary 16 by 16 image, not a swapchain's, and the specification keeps this layout
for a swapchain's: "VK_IMAGE_LAYOUT_PRESENT_SRC_KHR must only be used for presenting a presentable image for display".
The layer said nothing about that either. So these two cases show only that the barrier itself is accepted.
`MEMORY_READ` adds nothing presentation waits for, and the row names no access.

A barrier of zeros drew nothing from layer 1.4.357 (case 13): a graph that recorded one wherever no barrier is needed
would never be told. So `BarrierFor` says "none" in its type, with `std::optional`, and the caller records nothing.

## Step 5 · Too wide {background}

A barrier can miss in three ways, and only two of them are wrong:

@figure failures

`ALL_COMMANDS` in both halves is always correct, and it makes everything after the barrier wait for everything before
it, which is what a graph exists to avoid. `BarrierIsOverbroad` compares a barrier with the one the table requires: it
is overbroad when it covers all of it and is not the same. "Covers" has a catch. `ALL_COMMANDS` is a bit of its own:
`ALL_COMMANDS & COLOR_ATTACHMENT_OUTPUT` is 0, so a plain mask test says it lacks the stage it stands for. The same is
true of `MEMORY_READ` among the accesses, for every read, and `MEMORY_WRITE`, for every write. Four more bits stand
for others: `ALL_GRAPHICS` for every graphics stage (of the table's, `COLOR_ATTACHMENT_OUTPUT`, both fragment tests and
`FRAGMENT_SHADER`), `ALL_TRANSFER` for `COPY` and the other transfer stages, `SHADER_READ` for the sampled and the
storage read (of the table's; it also stands for the ray tracing binding table read and one vendor's tile attachment
read), and `SHADER_WRITE` for the storage write (and, in registry 1.4.357, one vendor's tile attachment write). The
registry's lists are in `renders/spec357.txt`.
`kReadAccesses` and `kWriteAccesses`, given in the header, are the reads and writes the table uses.

# Part 2 · Where the code goes

## Step 6 · One file of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/FrameGraph/RenderGraph.cpp` (yours, from Lesson 65) | `StageAccessFor`, `NeedsBarrier`, `BarrierFor`, `BarrierIsOverbroad`, after Lesson 65's functions | 7 to 10 |

The four functions go at the end of the file, still inside the FrameGraph module's namespace, `FRG::FrameGraph`
(frg/src/README.md: every `.cpp` puts its definitions in its module's namespace). The top of the file already has all
they use: the module's `Pch.hpp`, and `FrameGraph/RenderGraph.hpp`, which declares them and brings in Vulkan's types.
They use nothing of another module, so no `using` line is added.

`RenderGraph.hpp` gives `Usage`, `StageAccess`, `Barrier`, `kWriteAccesses` and `kReadAccesses`. Run
`TestEngine.bat 66` (Linux: `./TestEngine.sh 66`) before writing anything. All 14 tests wait, for four functions:

@terminal sim/step-0.txt 3-43

# Part 3 · Build it

## Step 7 · The table {quick} `StageAccess StageAccessFor(Usage usage) noexcept;`

@job
Given a `Usage`, what a pass does with an image, return its row of the table: the [[pipeline]] stages that use the
image, the memory accesses they make, and the layout the image must be in, as a `StageAccess`. It goes at the end of
your `RenderGraph.cpp`, after Lesson 65's functions, still in `namespace FRG::FrameGraph`. Nothing can fail: it is a
table.

@idea
1. **One row for each usage, written once.** This is Step 1's table. Every barrier of this lesson is then built from
   these rows, and each row can be tested on its own: a fact about Vulkan worked out by hand at every barrier can be
   wrong at any one of them; written once, it is right or wrong everywhere, and a test finds which.
2. **Most rows are one stage, one access, one layout: the exact bits.** Sampling is `FRAGMENT_SHADER`,
   `SHADER_SAMPLED_READ`, `SHADER_READ_ONLY_OPTIMAL`; a copy runs at `COPY`. Not the wide bits that stand for them
   (`SHADER_READ`, `ALL_TRANSFER`, Step 5): a barrier built from a wider row waits for more than it must. Storage, read
   or written, is `COMPUTE_SHADER` in `GENERAL`, the layout a storage image is used in (Vulkan 1.4 adds
   `RENDERING_LOCAL_READ`, which also allows storage use; not used here).
3. **An attachment is read as well as written.** A load reads the attachment, a blend reads the colour, the depth test
   reads depth (Step 2). Without the read in its row, a barrier into a load leaves the load's read unordered after the
   barrier's change of layout: the hazard of case 1.
4. **Depth at two stages.** Its load is at `EARLY_FRAGMENT_TESTS` and its store at `LATE_FRAGMENT_TESTS` (Step 2): a
   source half without the late stage does not wait for the store, the hazard of case 3.
5. **Present: a stage, and no access.** Presenting makes the image's writes visible itself, so no access; and a real
   stage, `COLOR_ATTACHMENT_OUTPUT`, keeps the change of layout inside the frame semaphore's signal (Step 4).
6. **No `default`, then an empty row.** With no `default`, GCC with `-Wall`, and Clang, warn when a usage is added to
   the enum and missed here ("enumeration value ... not handled in switch"); a `default` would hide it (MSVC was not
   tried here). On Linux, TestEngine builds without `-Wall` and shows the compiler's output only when the build fails,
   so to see the warning, compile the file yourself with `g++ -Wall`. The compiler cannot see that every case
   returns, so an empty row after the `switch` ends the function for a value outside the enum. The header declares the
   function `noexcept`, and the definition says so too: a definition whose exception specification differs from the
   declaration's does not compile.

@plan
1. At the end of your `RenderGraph.cpp`, still inside `FRG::FrameGraph`: define `StageAccessFor`, `noexcept`.
2. A `switch` on the usage, with one `case` for each of the eight usages and no `default`.
3. Each case returns its row as a `StageAccess`: a stage mask, an access mask and a layout, in that order. The rows are
   Step 1's table; the rules below give each one, with the test that compares it. The table and the rules write the
   flags short: in code they are the synchronization2 ones, `VK_PIPELINE_STAGE_2_COPY_BIT` for `COPY`,
   `VK_ACCESS_2_SHADER_SAMPLED_READ_BIT` for `SHADER_SAMPLED_READ`, and so on.
4. After the `switch`, return an empty `StageAccess`.

@rules
`ColourAttachment`: `COLOR_ATTACHMENT_OUTPUT`; `COLOR_ATTACHMENT_READ` and `COLOR_ATTACHMENT_WRITE`; `COLOR_ATTACHMENT_OPTIMAL` | the header's "What must hold": "A colour attachment is read as well as written (a load, a blend)". Step 2: without the read, a barrier into a load has the write alone in its destination, the hazard of case 1. The test "A colour attachment is read as well as written" compares each field with `==`; leaving out the read is caught (renders/mutations.out).
`DepthAttachment`: `EARLY_FRAGMENT_TESTS` and `LATE_FRAGMENT_TESTS`; `DEPTH_STENCIL_ATTACHMENT_READ` and `DEPTH_STENCIL_ATTACHMENT_WRITE`; `DEPTH_STENCIL_ATTACHMENT_OPTIMAL` | the header: "both stages, reads and writes". Step 2: the store is at the late stage, and a source half without it is a write-after-write hazard (case 3); a load reads depth (case 5), and so does the depth test. The test "Depth is used at both fragment test stages" compares each field; the early stage alone, and no read, are each caught (renders/mutations.out).
`SampledTexture`: `FRAGMENT_SHADER`; `SHADER_SAMPLED_READ`; `SHADER_READ_ONLY_OPTIMAL` | the header: "Sampling: FRAGMENT_SHADER, SHADER_SAMPLED_READ, SHADER_READ_ONLY_OPTIMAL". `SHADER_READ` would be wider than the read made (Step 5). The test "A usage maps to one stage, access and layout" wants each exactly; `SHADER_READ` is caught (renders/mutations.out).
`StorageRead` and `StorageWrite`: `COMPUTE_SHADER`; `SHADER_STORAGE_READ` or `SHADER_STORAGE_WRITE`; `GENERAL` | the header: "Storage, read or written: COMPUTE_SHADER and GENERAL". The test "Storage use is GENERAL, not an optimal layout" compares the stage, the access and the layout of both; an optimal layout, a read in the write's row, and the fragment stage are each caught (renders/mutations.out).
`TransferSource` and `TransferDest`: `COPY`; `TRANSFER_READ` or `TRANSFER_WRITE`; `TRANSFER_SRC_OPTIMAL` or `TRANSFER_DST_OPTIMAL` | the header: "Copies: COPY, TRANSFER_READ or TRANSFER_WRITE, TRANSFER_SRC_OPTIMAL or TRANSFER_DST_OPTIMAL". `ALL_TRANSFER`, and `TRANSFER`, its other name, stand for every transfer stage (Step 5), wider than the copy. The test "A usage maps to one stage, access and layout" wants each exactly; the `TRANSFER` stage, and the source layout in the destination's row, are each caught (renders/mutations.out).
`Present`: `COLOR_ATTACHMENT_OUTPUT`; no access, `0u`; `PRESENT_SRC_KHR` | the header: "Present: COLOR_ATTACHMENT_OUTPUT, no access, PRESENT_SRC_KHR". Step 4: presenting makes the image visible itself, so no access; a real stage keeps the change of layout inside the frame's signal, and `BOTTOM_OF_PIPE` in a destination half is no stage (`NONE`), by the specification's definition; its note on presenting recommends exactly that, and the course keeps a real stage for the reason in Step 4. The test "Present is the end of the line" wants each exactly: an access, the stage `NONE`, and the stage `BOTTOM_OF_PIPE` are each caught (renders/mutations.out).

@checks

@hint
The `StageAccess` of each row can be returned as a braced list, `{stage, access, layout}`, in the order the structure
declares them. The flags are the synchronization2 ones: `VK_PIPELINE_STAGE_2_..._BIT` and `VK_ACCESS_2_..._BIT`. Two
bits in one field are joined with `|`.

@pseudo
switch usage:
    ColourAttachment: COLOR_ATTACHMENT_OUTPUT,
                      COLOR_ATTACHMENT_READ | COLOR_ATTACHMENT_WRITE,
                      COLOR_ATTACHMENT_OPTIMAL
    DepthAttachment:  EARLY_FRAGMENT_TESTS | LATE_FRAGMENT_TESTS,
                      DEPTH_STENCIL_ATTACHMENT_READ | ..._WRITE,
                      DEPTH_STENCIL_ATTACHMENT_OPTIMAL
    SampledTexture:   FRAGMENT_SHADER, SHADER_SAMPLED_READ,
                      SHADER_READ_ONLY_OPTIMAL
    StorageRead:      COMPUTE_SHADER, SHADER_STORAGE_READ, GENERAL
    StorageWrite:     COMPUTE_SHADER, SHADER_STORAGE_WRITE, GENERAL
    TransferSource:   COPY, TRANSFER_READ, TRANSFER_SRC_OPTIMAL
    TransferDest:     COPY, TRANSFER_WRITE, TRANSFER_DST_OPTIMAL
    Present:          COLOR_ATTACHMENT_OUTPUT, 0, PRESENT_SRC_KHR
after the switch: return an empty row

@mine

@seen The five tests of the table pass. The other nine wait: three for `NeedsBarrier`, six for `BarrierFor`: two of its
own, and the four overbroad tests, which use it to make the barrier they compare with.

## Step 8 · Any barrier at all {think} `bool NeedsBarrier(Usage before, Usage after) noexcept;`

@job
Given two uses of one image, the earlier `before` and the later `after`, say whether a barrier is needed between them
at all. The answer comes from the two rows of Step 7's table, not from a list of usages.

@idea
1. **The two rows.** `StageAccessFor` (Step 7) gives each usage's row: its stages, its accesses and its layout. The
   answer is read from the rows, not from a list of usage pairs: the table is the one place the facts are kept. A rule
   about usages, such as "the same usage twice needs none", is wrong for a write (Step 3, case 7).
2. **A write on either side: a barrier.** Two writes must keep their order (case 7); a write after a read must wait for
   the read; a read after a write must see it. `kWriteAccesses`, given in the header, holds every write access the
   table gives (and `MEMORY_WRITE`), so one mask test over both rows' accesses, joined, answers "a write on either
   side".
3. **Two reads in different layouts: a barrier too.** A change of layout is itself a write to the image, so it must
   wait for the read before it (case 9).
4. **Otherwise none.** Two reads in one layout: nothing changes between them (case 8), and a barrier would only make
   the second wait for nothing. Step 3's figure is this order of questions. It compares numbers, so it is `noexcept`,
   as the header declares it.

@plan
1. In `NeedsBarrier`, get the row of `before` and the row of `after` from `StageAccessFor`.
2. Join the two rows' access masks, and ask whether the result has any bit of `kWriteAccesses`.
3. Return true when it has, or when the two rows' layouts differ; otherwise return false.

@rules
a write on either side needs one: an access of either row with a bit of `kWriteAccesses` | the header: "Every write needs one, even before the same usage again". Step 3: two writes with nothing between them are a hazard, the same usage or not (case 7); a write after a read must wait for the read. The test "A write needs one, even before the same usage again" asks for two copies in, two storage writes, a colour attachment and a depth attachment each twice, a colour attachment then a sampled read, a storage write then a storage read, and a storage read then a storage write: all need one. Looking only at the earlier use's write, comparing the two accesses for equality, and "the same usage needs none" are each caught (renders/mutations.out).
then a change of layout needs one | the header's warning: "A change of layout always needs one, even between two reads". Step 3: a change of layout is a write, after the read before it (case 9). The test "Two reads in different layouts still need one" asks for a storage read then a sampled read (`GENERAL` to `SHADER_READ_ONLY_OPTIMAL`), and a copy out then a sampled read; ignoring the layouts is caught (renders/mutations.out).
otherwise none | the header: "None only when both usages read and nothing else". Two reads in one layout: Step 3 measured no hazard (case 8), and a barrier would make them wait for nothing. The test "The same read twice needs no barrier" asks for a sampled read, a storage read, a copy out and a present, each twice: none of them needs one. Counting reads as writes is caught (renders/mutations.out).

@checks

@hint
`kWriteAccesses`, given in `RenderGraph.hpp`, holds every write access the table gives. One mask test over both
rows' accesses ORed together answers "a write on either side"; then compare the two layouts.

@pseudo
a = StageAccessFor(before)
b = StageAccessFor(after)
writes = (a.access | b.access) has any bit of kWriteAccesses
return writes or a.layout != b.layout

@mine

@seen The three tests of `NeedsBarrier` pass too: 8 of 14. The other six wait for `BarrierFor`.

## Step 9 · The barrier {quick} `std::optional<Barrier> BarrierFor(Usage before, Usage after) noexcept;`

@job
Given the same two uses, return the barrier between them, as a `Barrier`: the source stages and accesses (what must
finish, and which writes must be made available), the destination stages and accesses (what waits), and the old and
new layouts. When no barrier is needed, say so with an empty `std::optional`, not with a barrier of zeros.

@idea
1. **"None" first, in the type.** `NeedsBarrier` (Step 8) says whether any barrier is needed. When it says no, the
   answer is an empty `std::optional`: Step 4 measured a barrier of zeros recorded with nothing reported (case 13), so
   "none" must be where the caller cannot miss it, and records nothing.
2. **The two rows.** `StageAccessFor` (Step 7) gives them. Then Step 1's second figure: the source half from the
   earlier row, the destination half from the later one.
3. **Source: what must finish, and which writes to make available.** The earlier row's stage, and of its access only
   the writes (the bits of `kWriteAccesses`): a read has nothing to make available ([Lesson 26](lesson:26), Step 4).
   Its stage alone makes the later work, and the change of layout, wait for the read (Step 3, case 10).
4. **Destination: what waits, and all it does.** The later row's stage, and its whole access: a later read must be
   made to see the write, so a load needs the colour read in it (Step 2).
5. **Layouts: from the earlier use's to the later's.** It builds a structure from two rows, so it is `noexcept`, as the
   header declares it.

@plan
1. In `BarrierFor`, if `NeedsBarrier` says no for `before` and `after`, return `std::nullopt`.
2. Get the row of `before` and the row of `after` from `StageAccessFor`.
3. Return a `Barrier`, its fields in order: the earlier row's stage; the earlier row's access, keeping only the bits of
   `kWriteAccesses`; the later row's stage; the later row's access, whole; the earlier row's layout; the later row's
   layout.

@rules
`std::nullopt` when Step 8's `NeedsBarrier` says none | the header: "nullopt when none is needed ... rather than a barrier of zeros". Step 4: a barrier of zeros is accepted in silence (case 13). The test "No barrier means nullopt, not an empty one" wants a sampled read then a sampled read empty, and two copies in not; always returning a barrier is caught (renders/mutations.out).
source stage from `before`, destination stage from `after` | the header: "The source stage is before's ... The destination stage and access are after's"; Step 1: what must finish, then what waits. Swapped, it is legal and orders the wrong work. The test "A barrier carries both sides of the transition" checks all six fields of a colour attachment then a sampled read; the sides swapped are caught (renders/mutations.out).
source access: `before`'s access, only its writes (the bits of `kWriteAccesses`) | the header: "its access only what before writes (kWriteAccesses): a read has nothing to make available". After a colour attachment the source access must be `COLOR_ATTACHMENT_WRITE` alone; after a copy out it must be 0, with the stage `COPY`. The reads left in the source are caught (renders/mutations.out).
destination access: all of `after`'s | the header: "The destination stage and access are after's". A later read must see the write: a load needs `COLOR_ATTACHMENT_READ` in it (Step 2). The same test wants `COLOR_ATTACHMENT_READ` and `COLOR_ATTACHMENT_WRITE` there for a sampled read then a colour attachment; the writes alone are caught (renders/mutations.out).
old layout from `before`, new layout from `after` | the header: "The old layout is before's, the new after's": the barrier changes the image from the earlier use's layout to the later's. The same test checks both; swapped, they are caught (renders/mutations.out).

@checks

@hint
`Barrier`'s fields, in order, are `srcStage`, `srcAccess`, `dstStage`, `dstAccess`, `oldLayout`, `newLayout`, so one
braced list can make it. Returning a `Barrier` from a function that returns `std::optional<Barrier>` wraps it.

@pseudo
if not NeedsBarrier(before, after): return nullopt
a = StageAccessFor(before)
b = StageAccessFor(after)
return Barrier{ a.stage, a.access & kWriteAccesses,
                b.stage, b.access,
                a.layout, b.layout }

@mine

@seen `BarrierFor`'s two tests pass: 10 of 14. The four overbroad tests wait for `BarrierIsOverbroad`.

## Step 10 · Too wide {think} `bool BarrierIsOverbroad(const Barrier& proposed, const Barrier& required) noexcept;`

@job
Given a barrier someone proposed (written by hand, say) and the one the table requires (`BarrierFor`'s), say whether the
proposed one is wider than it needs to be: correct, because it covers everything required, and more than that. A
barrier that misses anything required is not overbroad: it is wrong, and this function must not call it fine.

@idea
1. **Two questions, over four masks.** The masks are the source and destination stages, and the source and destination
   accesses. Does each proposed mask cover the required one? Is any of them different? Overbroad is yes to both. Equal
   is right, not overbroad; a barrier missing anything required is wrong, not overbroad, however wide its other masks
   are.
2. **"Covers" has a catch: the wide bits.** Step 5: `ALL_COMMANDS`, `ALL_GRAPHICS` and `ALL_TRANSFER` among the stages,
   `MEMORY_READ`, `MEMORY_WRITE`, `SHADER_READ` and `SHADER_WRITE` among the accesses, each stand for other bits
   without containing them. `ALL_COMMANDS & FRAGMENT_SHADER` is 0, so a plain mask test says `ALL_COMMANDS` lacks the
   stage it stands for.
3. **So the wide bits go first.** For each wide bit the proposed mask has, take out of the required mask the bits it
   stands for; then the plain test: the proposed mask has every required bit that is left. `ALL_COMMANDS` stands for
   every stage, so it covers at once. One small function for a stage mask and one for an access mask, each used twice,
   keep the four comparisons alike. `kReadAccesses` and `kWriteAccesses`, given in the header, are the reads and the
   writes the table gives, `MEMORY_READ`'s and `MEMORY_WRITE`'s lists.
4. **Only the table's own bits.** A wide bit stands, here, only for bits the table gives (the header): `ALL_GRAPHICS`
   for the table's four graphics stages. A required bit the table never gives, a vertex shader stage or a uniform read,
   is covered only by itself, or, for a stage, by `ALL_COMMANDS`.
5. **"Differs": bit for bit.** One of the four masks not equal to its required one. `SHADER_WRITE` alone in place of
   `SHADER_STORAGE_WRITE` is the same access under another name for this table (the specification's chapter calls the
   two equivalent; registry 1.4.357 also counts one vendor's tile attachment write), and counts as differing: such a barrier is flagged for
   a look, nothing worse.
6. **No layouts.** A barrier with other layouts is another barrier, not a wider one: only the masks can be too wide.
   It compares numbers, so it is `noexcept`, as the header declares it.

@figure overbroad

@plan
1. In an unnamed namespace above `BarrierIsOverbroad`: a function that takes a proposed stage mask and a required one.
   If the proposed mask has `VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT`, it returns true.
2. If the proposed mask has `VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT`, take out of the required mask the four graphics
   stages of the table (colour attachment output, early and late fragment tests, fragment shader). If it has
   `VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT`, take out `VK_PIPELINE_STAGE_2_COPY_BIT`. Then return whether the proposed
   mask has every bit left in the required one.
3. A second function, the same way, for access masks: `VK_ACCESS_2_MEMORY_READ_BIT` takes out `kReadAccesses`,
   `VK_ACCESS_2_MEMORY_WRITE_BIT` takes out `kWriteAccesses`, `VK_ACCESS_2_SHADER_READ_BIT` takes out the sampled and
   the storage read, `VK_ACCESS_2_SHADER_WRITE_BIT` takes out the storage write; then the same last test.
4. In `BarrierIsOverbroad`: "covers" holds when the stage function holds for the source stages and for the destination
   stages, and the access function for the source accesses and for the destination accesses, each given the proposed
   mask first and the required one second.
5. "Differs" holds when any of the four proposed masks is not equal to the required one. The layouts are in neither.
6. Return true only when both hold.

@rules
overbroad is "covers" and "differs" | the header: "True when two things hold. It covers what is required ... And it is not the same". Equal is right, not overbroad; a subset is wrong, not overbroad. The test "An ALL_COMMANDS barrier is recognised as overbroad" checks that the required barrier is not overbroad against itself; "covers" alone, and "differs" alone, are each caught (renders/mutations.out).
"covers": each of the four masks, both stages and both accesses, covers its required mask | the header: "each of its four masks covers the required one"; a barrier wider in its source and missing a destination access is wrong, not wide. The test "A barrier narrower than required is not merely overbroad" gives three: the destination access 0; the source stage `ALL_COMMANDS` with the destination access 0; the source stage `ALL_COMMANDS` with the destination stage `NONE`. None is overbroad. Leaving out the destination stage, or the destination access, is each caught (renders/mutations.out).
a stage mask with `ALL_COMMANDS` covers any stages | the header's warning: "ALL_COMMANDS is a distinct bit, not a bitwise superset of the stages it stands for"; Step 5. The first overbroad test sets both stages to `ALL_COMMANDS` and expects overbroad; without the special case it is caught (renders/mutations.out).
`ALL_GRAPHICS` covers the table's graphics stages: `COLOR_ATTACHMENT_OUTPUT`, `EARLY_FRAGMENT_TESTS`, `LATE_FRAGMENT_TESTS`, `FRAGMENT_SHADER`; `ALL_TRANSFER` covers `COPY` | the header: "counting ALL_GRAPHICS as the table's graphics stages ... and ALL_TRANSFER as COPY". The test "ALL_GRAPHICS, ALL_TRANSFER, SHADER_READ and SHADER_WRITE cover what they stand for" expects `ALL_GRAPHICS` to cover `FRAGMENT_SHADER` and both fragment test stages, `ALL_TRANSFER` to cover `COPY`, and `ALL_GRAPHICS` not to cover `COMPUTE_SHADER`, which is not a graphics stage. `ALL_GRAPHICS` or `ALL_TRANSFER` not special, `ALL_GRAPHICS` covering everything, and `ALL_GRAPHICS` without the two test stages are each caught (renders/mutations.out).
`MEMORY_READ` covers every read of `kReadAccesses`, `MEMORY_WRITE` every write of `kWriteAccesses` | the header: "counting MEMORY_READ as every read (kReadAccesses), MEMORY_WRITE as every write (kWriteAccesses)"; Step 5. The test "MEMORY_READ and MEMORY_WRITE cover every read and every write" expects `MEMORY_READ` in place of the sampled read to be overbroad, `MEMORY_WRITE` in place of the colour write too, and `MEMORY_WRITE` in place of the sampled read not: a write is no read. Either not special, and `MEMORY_WRITE` covering everything, are each caught (renders/mutations.out).
`SHADER_READ` covers `SHADER_SAMPLED_READ` and `SHADER_STORAGE_READ`; `SHADER_WRITE` covers `SHADER_STORAGE_WRITE` | the header: "SHADER_READ as SHADER_SAMPLED_READ and SHADER_STORAGE_READ, and SHADER_WRITE as SHADER_STORAGE_WRITE"; Step 5. The same test expects `SHADER_READ` to cover the sampled and the storage read, `SHADER_WRITE` (with a storage read added) to cover the storage write, and `SHADER_READ` in place of the storage write not to. Either not special, and `SHADER_READ` counted as every read and every write (the mutation named "SHADER_READ as every read"), are each caught (renders/mutations.out).
otherwise a mask covers when it has every required bit, a wide bit counting only for the table's bits | the header: "covers when it has ... every required bit"; "The meta flags stand only for bits the usage table gives". Covering with any one required bit is caught (renders/mutations.out). In Vulkan, `ALL_GRAPHICS` does include the vertex shader stage, and this function does not count it so; no test gives a stage the table does not, so that part is checked only by reading it ("10 overbroad: ALL_GRAPHICS also the vertex stage (passes)").
"differs": one of the four masks not equal, bit for bit | the header: "one of the four differs". The `MEMORY_READ` test's barrier differs from the required one only in its destination access; leaving that mask out of "differs" is caught (renders/mutations.out). No test gives `SHADER_WRITE` alone: that case is checked only by reading it.
no layouts, in either question | the header: "The layouts are not compared: a barrier with other layouts is not wider, it is another barrier". The `ALL_COMMANDS` test gives the required masks with another old layout and expects not overbroad; comparing the old layout is caught (renders/mutations.out).

@checks Each of the four tests makes its required barrier with Step 9's `BarrierFor`, so they rely on it being right.

@hint
Two small functions in an unnamed namespace, one for a stage mask and one for an access mask, each taking the wide mask
and the needed one: for each wide bit present, clear from the needed mask (`need &= ~...`) the bits it stands for,
then answer `(wide & need) == need`. `ALL_COMMANDS` can answer true at once. `kReadAccesses` and `kWriteAccesses` are
given.

@pseudo
StageCovers(wide, need):
    if wide has ALL_COMMANDS: true
    if wide has ALL_GRAPHICS:
        clear from need: COLOR_ATTACHMENT_OUTPUT, EARLY_FRAGMENT_TESTS,
                         LATE_FRAGMENT_TESTS, FRAGMENT_SHADER
    if wide has ALL_TRANSFER: clear COPY from need
    return (wide & need) == need

AccessCovers(wide, need):
    if wide has MEMORY_READ:  clear kReadAccesses from need
    if wide has MEMORY_WRITE: clear kWriteAccesses from need
    if wide has SHADER_READ:
        clear SHADER_SAMPLED_READ, SHADER_STORAGE_READ from need
    if wide has SHADER_WRITE: clear SHADER_STORAGE_WRITE from need
    return (wide & need) == need

BarrierIsOverbroad(proposed, required):
    covers  = StageCovers for srcStage and for dstStage, and
              AccessCovers for srcAccess and for dstAccess
    differs = any of the four masks != its required one
    return covers and differs          (the layouts: in neither)

@mine

@seen All 14 pass.

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 66)
TestEngine.bat 66
REM this lesson and every one before it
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

The maintainer made 41 small changes to the reference implementation's code for this lesson, one at a time, and ran
these tests on each (`renders/mutations.py`; its output, `renders/mutations.out`, 18 tests in each run: the 14 here and
the 4 of TestCraft.cpp, linked into every run). Each of the 40 changes that breaks a rule the tests can see was caught
by at least one test. The one marked "(passes)" was not, and is not meant to be: `ALL_GRAPHICS` counted as covering the
vertex shader stage too, a stage the table never gives and no test asks about (Step 10).

@box At work
In an engine with a render graph, this table is where much of its barrier knowledge lives: a pass names its usages, and
every barrier of every frame comes from the rows. A wrong row is wrong in every frame that uses it, which is also why
it is cheap to find: a test of the row, as here, or the validation layer's synchronization checks, which watch the
accesses and report the barrier that is missing, though not every time: in Step 4, layer 1.4.357 reported nothing
for the present with `NONE`. Steps 2 and 3 are those checks finding a first draft's wrong rows.
@end

# Where this shows up next

- [Lesson 67](lesson:67) is render passes and subpasses: the older way of describing a frame's rendering, with its
  dependencies declared inside the render pass.
