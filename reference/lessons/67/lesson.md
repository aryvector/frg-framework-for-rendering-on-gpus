lesson: 67
title: Render passes and subpasses
emoji: 🎞️
kind: Engine
time: about three and a half hours: ten minutes of warm-up, fifty of reading with measurements, then nine steps, each checked.

# Warm-up

One fixit from Lesson 66, about ten minutes. A colleague's shadow map is copied out with the right value and five
errors from the layer: before you open a hint, say which row of Lesson 66's table a shadow map's rendering belongs to.

@fixit 66a

# Before you start

@outcome
The other way Vulkan describes a rendering: a render pass object, declared before any command is recorded, with its
attachments, its subpasses, and the dependencies between them. A second subpass can read what the first wrote at the
same pixel, as an input attachment, and Vulkan has to be told when it may. Measured first, on the course's GPU, with
the validation layer's synchronization checks on: a render pass of two subpasses, the second reading the first's
colour, right and with each likely mistake. Then the dependencies worked out from the description, as Lesson 65 worked
out a graph's edges, a check of the description, and the render pass and framebuffer objects. Then the four tools that
put a render pass to use: beginning, moving on and ending it; a pipeline made for one of its subpasses; a secondary
that runs inside it; and a framebuffer for each of an app's targets. Your FRG gains a new file, `RenderPass.cpp`, and
an addition to three files you already have. 22 tests, 6 of which need a GPU.

**Time:** about three and a half hours: ten minutes of warm-up, fifty of reading with measurements, then nine steps,
each checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A rendering described in advance {background}

The course has rendered with dynamic rendering: `vkCmdBeginRendering` names the attachments when the rendering
begins, and Lesson 21's pipelines say only which formats they draw into. A render pass object says everything about a
rendering before anything is recorded:

- its **attachments**: each image's format, what happens to it at the start (load: `CLEAR`, `LOAD`, `DONT_CARE`) and at
  the end (store: `STORE`, kept; `DONT_CARE`, not kept; `NONE`, not touched as long as the render pass wrote nothing to
  it), and the layouts it arrives in and leaves in;
- its **subpasses**: for each, the attachments it writes as colour, the one it uses as depth, and the ones it reads as
  **input attachments**;
- its **dependencies**: which subpass's work must finish before which other's may start, with stages and accesses, as
  in a barrier.

A **framebuffer** then gives the image views, one for each attachment, and a pipeline is made for one subpass of one
render pass. The case render passes were designed for is the input attachment. A fragment shader reads it with
`subpassLoad`, which takes no coordinates: it reads the attachment at the fragment's own pixel, the value an earlier
subpass wrote there. A GPU that renders in tiles can keep that pixel in its tile's memory from one subpass to the next.
The course's GPU renders on the CPU, so nothing here measures that.

The render pass this lesson measures, two subpasses: subpass 0 draws attachment A; subpass 1 reads A as an input
attachment and writes B, A's colour with red and blue swapped.

@figure structure

## Step 2 · Measured: the dependency between two subpasses {background}

A full-screen triangle in each subpass, A drawn as (51, 102, 153). With a dependency from subpass 0 to subpass 1, and
one from subpass 1 to the copy after the render pass; then without the first; then with it, but without `BY_REGION`
(`renders/measure67.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`, the layer's words
in `renders/words.out`). Measured with validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318),
with the layer's synchronization checks on and the setting the framework adds for what a shader reads ([Lesson 37](lesson:37#step-14)). The program's messenger only collects what the layer says: unlike
the tests', it lets every call through.

@terminal renders/make.out 1-14

With the dependency: B is A swapped, (153, 102, 51), and the layer says nothing. Without it, three errors of two kinds
(`renders/words.out` has each one). Twice subpass 1 racing subpass 0's write of A: its change of A's layout, at
`vkCmdNextSubpass2`, and A's store at the end, at `vkCmdEndRenderPass2`. Once its read of A, in the fragment shader.
The picture was right all the same: here, subpass 0 had finished in time. On another GPU, subpass 1 may read A before
it is drawn.

What layer 1.4.357 does not say is that a dependency is missing. The same program on this machine's older layer,
1.3.275, said that too, twice, at `vkCmdBeginRenderPass2` (`renders/words-1.3.275.out`): "A dependency between
subpasses 0 and 1 must exist but one is not specified", once for A as subpass 0's colour and once for A as subpass 1's
input, which that layer words "between subpasses 1 and 0". Layer 1.4.357's library no longer holds that sentence at
all. Step 9's check says it, in 1.3.275's words, before anything is recorded.

`BY_REGION` asks less of the GPU: each pixel of subpass 1 waits only for the same pixel of subpass 0, not for the
whole of it. An input attachment is read at the fragment's own pixel, so that is all it needs. Without the flag, every
pixel waits for all of subpass 0: right, as case 3 shows, and more waiting than needed.

## Step 3 · Measured: where the read happens, and the store {background}

The same dependency, waiting at `COLOR_ATTACHMENT_OUTPUT` instead of `FRAGMENT_SHADER`:

@terminal renders/make.out 15-19

VUID 03089: "Any access flag included in dstAccessMask must be supported by one of the [[pipeline]] stages in
dstStageMask". `INPUT_ATTACHMENT_READ` happens in the fragment shader; at the colour output stage, nothing reads an
input attachment, so the read was not waited for at all: the hazard. What the read raced is the change of A's layout
at `vkCmdNextSubpass2`, the write the layer names (`renders/words.out`). The layer reports the dependency's own VUID.
Every dependency here carries its masks in a chained `VkMemoryBarrier2` (Step 10), and the specification's rule for
those masks is VUID-VkMemoryBarrier2-dstAccessMask-03903: with `INPUT_ATTACHMENT_READ` in the access, the stages must
include `FRAGMENT_SHADER` (or `ALL_GRAPHICS`, `ALL_COMMANDS`).

An attachment is written one last time, by its store, at the end of the last subpass that uses it. A's last use is
subpass 1's read. With no draws, so that only the clears, the layout changes and the stores run, the dependency from
subpass 0 to 1 as in Step 2, then with A's store added to what waits, `COLOR_ATTACHMENT_OUTPUT` and
`COLOR_ATTACHMENT_WRITE`; then both again with A's store `DONT_CARE`, its contents not kept:

@terminal renders/make.out 35-50

Layer 1.4.357's hazard is the store against the change of A's layout at the start of subpass 1 (`renders/words.out`): the
dependency ordered that change before the read, and the store is no read. `DONT_CARE` is a write too, in the
specification's words (Vulkan-Docs 1.4.357) "For attachments with a color format, this uses the access type
VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT". With subpass 1's draw reading A, in Step 2, the layer reported nothing for the
same dependency; without the draw, it does. A dependency that also waits for the store is right in both cases: with
both draws too, the layer says nothing and B is (153, 102, 51) (`renders/m67derived.out`, case G). So that is the one
this lesson derives.

`STORE_OP_NONE` is the store that may write nothing, and only for an attachment the render pass did not write. The
specification: it "specifies the contents within the render area are not accessed by the store operation as long as no
values are written to the attachment during the render pass. If values are written during the render pass, this
behaves identically to VK_ATTACHMENT_STORE_OP_DONT_CARE and with matching access semantics." Subpass 0 draws A, so a
`NONE` store of A is a write, as `DONT_CARE`'s is. Layer 1.4.357 does not report that one. With subpass 0's draw alone
and the dependency waiting for the read alone, it reports the write-after-write when A's store is `STORE`, and nothing
when it is `NONE` (`renders/m67none.out`, cases A and B; the same program and messenger as above). So for `NONE` this
lesson follows the specification, and no run here shows the difference.

## Step 4 · Measured: after the render pass, and its subpasses {background}

No dependency from subpass 1 to the copy after the render pass; subpass 0's pipeline bound in subpass 1; and the
render pass ended after subpass 0:

@terminal renders/make.out 20-34

The copy after the render pass reads A and B while nothing has ordered it after the render pass's last writes to them:
the stores, and the change of each to its final layout. Layer 1.4.357 names the change
of layout: each image read by the copy "was previously written during an image layout transition initiated by
vkCmdEndRenderPass2" (`renders/words.out`), a read-after-write hazard for each. A dependency to `VK_SUBPASS_EXTERNAL`, whose destination is the copy's stage and access, is what orders
them: Lesson 66's `StageAccessFor(Usage::TransferSource)`.

A pipeline belongs to one subpass: VUID 02685, "The subpass index of the current render pass must be equal to the
subpass member of the VkGraphicsPipelineCreateInfo structure specified when creating the VkPipeline". It drew anyway
(the program's messenger lets every call through), and B is A's colour, (51, 102, 153): the first subpass's shader. Its write-after-write is Step 3's: A's store against
A's change of layout at the start of subpass 1. The pipeline bound reads no input, so, as with no draws in Step 3,
nothing orders the store after that change. And a render pass must run every subpass (VUID 03103): B, whose subpass
never ran, holds no drawing at all.

## Step 5 · Dependencies, worked out {background}

A render pass's dependencies follow from what its subpasses do with each attachment, as a graph's edges followed from
its passes (Lesson 65): nobody needs to write them.

- For each attachment, its uses in subpass order. Between each use and every earlier one, when either writes (colour
  and depth write; an input only reads), a dependency from the earlier subpass to the later, by region. Every earlier
  one, as Lesson 65's `DependenciesOf`: a dependency orders only the two subpasses it names; two of them make a chain
  only when their stages line up, and one from each writer needs no such reasoning.
- Its source: the earlier use's stage, and of its access only the writes, as in Lesson 66. Its destination: the later
  use's stage and access.
- An attachment's last use includes its store: `COLOR_ATTACHMENT_OUTPUT` and `COLOR_ATTACHMENT_WRITE` for a colour
  format, `LATE_FRAGMENT_TESTS` and `DEPTH_STENCIL_ATTACHMENT_WRITE` for depth (Step 3; Lesson 66, Step 2). `STORE` and
  `DONT_CARE` always write. `NONE` writes when the render pass wrote the attachment, and only then writes nothing
  (Step 3).
- A load is not looked at, with one exception (Step 8, for `NONE`). `CLEAR` writes at the attachment's first use; when
  that use is colour or depth, its masks already hold the clear's. An attachment first used as input with a `CLEAR`
  load is the limit: a later subpass that reads it gets no dependency whose source names that clear. No render pass
  in this lesson has one; such a dependency is yours to add.
- A stored attachment also gets a dependency from its last subpass to `VK_SUBPASS_EXTERNAL`, its destination what comes
  after the render pass: Lesson 66's row for that usage (Step 4). Not by region: what comes after is not a subpass.
- Two dependencies between the same two subpasses become one, their masks together.
- None into the render pass, from `VK_SUBPASS_EXTERNAL`: here every attachment starts in `UNDEFINED` and nothing before
  the render pass touches it. An attachment loaded with `LOAD` after other work would need one, and the framework does
  not derive it.

@figure derive

The check of a description comes from the measurements too: an input read with no dependency from its writer (Step
2), an access its stages cannot do (Step 3), and the plain mistakes, an attachment that is not there, a depth format
used as colour, a dependency backwards. A depth format used as input is no mistake: a later subpass may read depth as
an input attachment, the usual case in deferred lighting, and Vulkan asks only that an input's format can be a colour
or a depth/stencil attachment (VUID-VkSubpassDescription2-pInputAttachments-02897).

# Part 2 · Where the code goes

## Step 6 · One new file, and three of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/FrameGraph/RenderPass.cpp` (new) | `UseIn`, `DeriveDependencies`, `ValidateRenderPass`, `MakeRenderPassCreateInfo`, `RenderPass`, `Framebuffer`; then `BeginRenderPass`, `NextSubpass`, `EndRenderPass` | 7 to 12 |
| `frg/src/Pipelines/GraphicsPipelineBuilder.cpp` (yours, from Lesson 21) | `SetRenderPass`, and three lines in `AssembleGraphicsPipeline` | 13 |
| `frg/src/Commands/Secondary.cpp` (yours, from Lesson 61) | `MakeInheritanceInfo` and `BeginSecondary` for a render pass, and `ValidateSecondaryInRenderPass`, beside Lesson 61's | 14 |
| `frg/src/Framework/App.cpp` (yours, from Lesson 37) | `App::MakeTargetFramebuffers` | 15 |

`RenderPass.hpp` is given, with `AttachmentDesc`, `SubpassDesc`, `DependencyDesc`, `RenderPassDesc`, `AttachmentUse`
and `RenderPassStorage`; `Secondary.hpp` gives `InheritedRenderPass`, `GraphicsPipelineBuilder.hpp` the description's
`renderPass` and `subpass`, and `App.hpp` declares `MakeTargetFramebuffers`. `RenderPass.cpp` starts as every file in
`frg/src` does (`frg/src/README.md`): its module's `Pch.hpp`, the headers it uses, a `using namespace` line for each
other module whose names it uses (`FRG::Core` for `Result` and the log, `FRG::Devices` for `Device`, `FRG::Resources`
for `AspectFromFormat`), then its definitions inside `namespace FRG::FrameGraph`. Run `TestEngine.bat 67` (Linux:
`./TestEngine.sh 67`) before writing anything. All 22 tests wait, each for the first function it needs:

@terminal sim/step-0.txt 3-50

# Part 3 · Build it

## Step 7 · What a subpass does with an attachment {quick} `AttachmentUse UseIn(const SubpassDesc& subpass, uint32_t attachment) noexcept;`

@job
`UseIn` answers one question about one subpass and one attachment index: what does the subpass do with it? `Colour`
when the subpass writes it as colour, `Input` when it reads it with `subpassLoad`, `Depth` when it is the subpass's depth
attachment, `None` when the subpass does not name it. It is the first function of the new file
`frg/src/FrameGraph/RenderPass.cpp`, which also gets its log category, `FRG_LOG_CATEGORY_FILE` with the name
`RenderPass`, for the errors of Step 11.

@idea
1. **One answer for each pair.** Every rule of Step 5 is said per use: a colour use writes, an input use only reads, a
   depth use writes. So before a single dependency can be worked out, each pair of a subpass and an attachment needs
   exactly one answer. This is the function that gives it, and Steps 8 and 9 ask it again and again.
2. **An enum, not three bools.** `AttachmentUse` (given in `RenderPass.hpp`) can hold one answer only, never two, which
   is what the rules of Step 5 need.
3. **Three lists, in a fixed order.** The subpass names its attachments in three places: the `colour` list, the
   `input` list and `depth`. Look in that order, and the first place that names the attachment is the answer.
4. **Why colour first.** An attachment named in two lists of one subpass is a mistake that Step 9 reports. Until it is
   reported, it still needs one answer, and the useful one is the writer's: a writer is what a dependency must wait for.
5. **Depth may be empty.** `depth` is a `std::optional`: most subpasses have no depth attachment. Ask whether it holds
   a value before comparing that value, because reading the value of an empty one is undefined behaviour.

@plan
1. Start `RenderPass.cpp` as Step 6 says, and at the top of the namespace `FRG::FrameGraph` name the file's log category
   with `FRG_LOG_CATEGORY_FILE` and the name `RenderPass` ([Lesson 05](lesson:5)): Step 11's errors are logged under it.
2. In `UseIn`, go through the subpass's colour list. If an entry is the attachment, return `AttachmentUse::Colour`.
3. Then go through its input list the same way, returning `AttachmentUse::Input`.
4. Then, if the subpass's depth holds a value and that value is the attachment, return `AttachmentUse::Depth`.
5. Otherwise, return `AttachmentUse::None`.

@rules
`Colour` when the attachment is in the subpass's `colour` | the header's "What must hold". The test names attachment 2 as colour and asks for it.
else `Input` when it is in `input` | the header. The test names attachment 0 as input.
else `Depth` when `depth` holds a value, and that value is the attachment | the header. `depth` is a `std::optional`: an empty one names no attachment, and reading the value of an empty one is undefined behaviour. The test names attachment 3 as depth.
else `None` | the header. The test asks for attachment 1, which the subpass names nowhere.
colour looked for first, then input, then depth | the header: "An attachment in two of them is what ValidateRenderPass reports; here the first that holds, in that order". No test puts one attachment in two lists of a subpass and asks `UseIn`, so this order is checked only by reading it (`renders/mutations.out`, "07 input looked for before colour (passes)").

@checks

@hint
Three places to look, in a fixed order, each with an early `return`: a range-`for` over `colour`, one over `input`,
then the optional `depth`. `FRG_LOG_CATEGORY_FILE` is [Lesson 05](lesson:5)'s: it declares the `LogCategory()` that
the logging lines of Step 11 name, and it goes once at the top of the file, inside the namespace. Mine has it as the
first line of this step's code.

@pseudo
FRG_LOG_CATEGORY_FILE(RenderPass)
    (once, at the top of the file, inside namespace FRG::FrameGraph)

UseIn(subpass, attachment):
    if attachment is in subpass.colour           -> Colour
    if attachment is in subpass.input            -> Input
    if subpass.depth has a value == attachment   -> Depth
    otherwise                                    -> None

@mine

@seen One test passes, `UseIn`'s own. Of the twenty-one waiting, sixteen wait for `DeriveDependencies`, which they use to
make a description or to compare with; three for `ValidateRenderPass`; one for `RenderPass::Create`; one for
`ValidateSecondaryInRenderPass`.

## Step 8 · The dependencies {think} `std::vector<DependencyDesc> DeriveDependencies(const RenderPassDesc& desc, Usage after);`

@job
`DeriveDependencies` works out the dependencies a render pass needs (all but Step 5's one limit), from its description
alone: which subpass uses which attachment and how, and each attachment's store. `after` is what comes after the render
pass, as one of Lesson 66's `Usage` values (`TransferSource`, a copy, in every test but Step 15's run on a swapchain,
which passes `Present`): what the stored attachments must be ready for.
The result is a list of `DependencyDesc`, at most one for each pair of subpasses, in a fixed order. Nothing fails: a
render pass whose subpasses share nothing gets an empty list.

@idea
1. **Lesson 65's edge rule, inside one render pass.** Walk each attachment's uses in subpass order. Wherever a use meets
   an earlier use of the same attachment and either of the two writes, the later subpass waits for the earlier one.
   `UseIn` (Step 7) says what each subpass does with the attachment: `Colour`, `Input`, `Depth` or `None`. Step 5 and
   its figure are the whole of it.
2. **Every earlier use, not only the one just before.** As Lesson 65's `DependenciesOf`: a dependency of its own from
   each conflicting earlier use, so that no subpass relies on two dependencies lining up into a chain.
3. **A small table of masks.** Each use waits with a stage and an access, and either writes or only reads: colour at
   `COLOR_ATTACHMENT_OUTPUT` with colour read and write; input at `FRAGMENT_SHADER` with `INPUT_ATTACHMENT_READ`, a read
   only; depth at both fragment test stages with depth read and write. One row for each use, the way
   [Lesson 66](lesson:66#step-7)'s `StageAccessFor` is one row for each `Usage` (it gives a stage and an access).
4. **The store, at the last use.** An attachment is written one last time by its store, at its last use (Step 3). So
   the last use's masks include the store's, and that use counts as a write even when the subpass only reads the
   attachment as input. `STORE` and `DONT_CARE` always write. `NONE` writes nothing only when the render pass wrote
   nothing to the attachment; otherwise it is `DONT_CARE` (Step 3 quotes the specification). "Wrote" here means: some
   subpass uses the attachment as colour or depth, or its load is `CLEAR` or `DONT_CARE`, the two loads the
   specification gives a write access. Whether a load counts, the specification does not say; counting it is the
   cautious reading, and costs one wait. Which store masks depends on the format: `AspectFromFormat`
   ([Lesson 26](lesson:26#step-12)) gives a format's aspects, and one with the depth aspect stores at the late fragment
   tests. An attachment no subpass uses has no last use: ask before reading it.
5. **Source: only the writes; destination: whole.** As in [Lesson 66](lesson:66#step-3): a read has nothing to make
   available, so the source access keeps only the writes (`kWriteAccesses`, Lesson 66's, in `RenderGraph.hpp`, every
   write access there is). Every dependency between two subpasses is by region: a pixel waits only for the same pixel
   (Step 2).
6. **After the render pass.** A stored attachment (`STORE`) is read after the render pass, so its last subpass gets a
   dependency to `VK_SUBPASS_EXTERNAL` too (Step 4): its destination is the row `StageAccessFor` gives for `after`. Not
   by region: what comes after is not a subpass.
7. **One for each pair, in order.** Two dependencies between the same two subpasses become one, their masks together;
   then the list is sorted by source, then destination, so the same description always gives the same list.

@plan
1. Above `DeriveDependencies`, in an unnamed namespace, write the [[helpers]]: a small struct of a stage mask, an access mask
   and a "writes" flag; a function from an `AttachmentUse` to it, one row for each use as in station 3 (nothing for
   `None`); `IsDepth`, true when `AspectFromFormat` of a format has `VK_IMAGE_ASPECT_DEPTH_BIT` (Step 9 uses it too);
   and a merge function that ORs a new dependency's four masks into the one already in the list with the same source
   and destination subpasses, by region only when both were, or appends it when there is none.
2. In `DeriveDependencies`, for each attachment: find its last use, the last subpass whose `UseIn` for it is not `None`
   (a `std::optional`, empty when no subpass uses it).
3. Note whether it is stored (its store is `VK_ATTACHMENT_STORE_OP_STORE`); whether the render pass writes it (its
   load is `VK_ATTACHMENT_LOAD_OP_CLEAR` or `VK_ATTACHMENT_LOAD_OP_DONT_CARE`, or some subpass's `UseIn` for it is
   `Colour` or `Depth`); whether its store writes (the store is anything but `VK_ATTACHMENT_STORE_OP_NONE`, or the
   render pass writes the attachment); and the store's masks: `VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT` with
   `VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT` for a depth format, `VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT`
   with `VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT` for any other.
4. The masks of the attachment's use in a subpass: its row of the table; and when that subpass is the last use and the
   store writes, the store's stage and access ORed in, and the use marked as writing. A lambda does this in one place.
5. For each subpass that uses the attachment, and each earlier subpass that uses it too: when either of the two writes,
   merge a dependency from the earlier subpass to the later. Its source: the earlier use's stage, and its access ANDed
   with `kWriteAccesses`. Its destination: the later use's stage and access. By region.
6. Then, if the attachment has a last use and is stored: merge a dependency from the last use to
   `VK_SUBPASS_EXTERNAL`, the source as in 5, the destination the stage and access `StageAccessFor` gives for `after`,
   not by region.
7. After every attachment, sort the list by source, then destination, with `std::stable_sort`, and return it.

@rules
== What each use waits with
a colour use: `COLOR_ATTACHMENT_OUTPUT` with `COLOR_ATTACHMENT_READ` and `COLOR_ATTACHMENT_WRITE`, and it writes | the header's "What must hold". The test of a colour use after a colour use expects the later one's destination access to be both: write after write.
an input use: `FRAGMENT_SHADER` with `INPUT_ATTACHMENT_READ`, and it only reads | the header. `subpassLoad` runs in the fragment shader (Step 3: waiting at the colour output stage instead was a hazard). The test of Step 2's render pass expects both in the destination of the dependency from 0 to 1.
a depth use: `EARLY_FRAGMENT_TESTS` and `LATE_FRAGMENT_TESTS` with `DEPTH_STENCIL_ATTACHMENT_READ` and `_WRITE`, and it writes | the header. The depth test runs in one of the two fragment test stages, early or late, and reads and writes there. The test of two attachments between the same two subpasses expects a source stage of colour output and both test stages.
== The store
`STORE` and `DONT_CARE` stores both write | the header. Step 3 measured the hazard for both, and quoted the specification on `DONT_CARE`: "For attachments with a color format, this uses the access type VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT". The test: a `DONT_CARE` store still adds `COLOR_ATTACHMENT_WRITE` to the destination.
a `VK_ATTACHMENT_STORE_OP_NONE` store writes too when the render pass writes the attachment: some subpass uses it as colour or depth, or its load is `CLEAR` or `DONT_CARE`. Only otherwise does it write nothing | the header; the specification (Step 3): "If values are written during the render pass, this behaves identically to VK_ATTACHMENT_STORE_OP_DONT_CARE". Layer 1.4.357 does not report this write (Step 3), so the tests are what hold it. With A drawn by subpass 0 and its store `NONE`, the destination into A's last use has `COLOR_ATTACHMENT_WRITE`; a depth attachment written as depth, its store `NONE`, gets `DEPTH_STENCIL_ATTACHMENT_WRITE` there; A read by two subpasses and written by none gets a dependency between them when its load is `CLEAR` or `DONT_CARE`, and none when its load is `LOAD`.
a store's masks: `COLOR_ATTACHMENT_OUTPUT` with `COLOR_ATTACHMENT_WRITE` for a colour format; `LATE_FRAGMENT_TESTS` with `DEPTH_STENCIL_ATTACHMENT_WRITE` for a format whose `AspectFromFormat` has the depth aspect | the header; Step 3, and Lesson 66, Step 2. The test with a `D32_SFLOAT` attachment written as depth and read as input expects `FRAGMENT_SHADER` and `LATE_FRAGMENT_TESTS`, `INPUT_ATTACHMENT_READ` and `DEPTH_STENCIL_ATTACHMENT_WRITE`, in the destination of the dependency into the reader.
the store's masks are added at the last use only, and that use then counts as writing | the header: "in the last subpass that uses the attachment". Without them, Step 3's write-after-write hazard. The two-subpass render pass's dependency from 0 to 1 must have the destination `FRAGMENT_SHADER` and `COLOR_ATTACHMENT_OUTPUT`, `INPUT_ATTACHMENT_READ` and `COLOR_ATTACHMENT_WRITE`, as the test expects. One test holds both "only" and "counts as writing": A drawn by subpass 0 and read by 1 and 2, its store `NONE`. The dependency from 1 to 2 must be there, since the last use writes after a use that only reads; and its source access must be empty, since the store is not at subpass 1 (`renders/mutations.out`, "08 derive: the store not counted as writing after a read" and "08 derive: the store at every use").
== Between subpasses
between each use and every earlier use of the same attachment, when either writes: a dependency from the earlier subpass to the later | the header: "As Lesson 65's DependenciesOf, every earlier use, so that no subpass relies on two dependencies lining up into a chain". The test has subpasses 0 and 1 writing A and subpass 2 reading it, and expects 0 to 1, 1 to 2 and 0 to 2.
two uses that both only read: no dependency | the header ("when either writes"); Lesson 65: read after read is no edge. The test has A loaded with `LOAD`, written by no subpass, read by 1 and 2, its store `NONE`, and expects no dependency from 1 to 2.
the source is the earlier use's stage, and of its access only the writes (`kWriteAccesses`); the destination is the later use's stage and access, whole | the header; Lesson 66, Step 3: a read has nothing to make available. The test expects a source access of `COLOR_ATTACHMENT_WRITE` alone from a colour use.
every dependency between two subpasses is by region | the header. Step 2: each pixel waits only for the same pixel, which is all an input attachment reads. The test checks `byRegion`.
== After the render pass
an attachment whose store is `STORE`, and that some subpass uses, gets one more: from its last use to `VK_SUBPASS_EXTERNAL`, the source as above, the destination the stage and access `StageAccessFor` gives for `after`, not by region | the header. Step 4: the copy after needs its own stage and access in the destination, and Lesson 66's table has them. The test expects 1 to external with source `COLOR_ATTACHMENT_OUTPUT` and `FRAGMENT_SHADER`, `COLOR_ATTACHMENT_WRITE`, destination `COPY` and `TRANSFER_READ`, not by region, and none from 0.
none to external for `DONT_CARE` or `NONE` | the header ("whose store is STORE"): only kept contents are read after the render pass. The test with both attachments `DONT_CARE` expects none. The `NONE` half is checked only by reading it: no test with a `NONE` store looks for a dependency to external that should not be there.
none for an attachment no subpass uses, even when stored | the header ("and that a subpass uses"). It has no last use: reading the value of the empty `std::optional` is undefined behaviour, and there is nothing to wait for. The test of subpasses that share nothing has a stored attachment no subpass uses, and expects an empty list.
no dependency from `VK_SUBPASS_EXTERNAL` into the render pass | Step 5: every attachment here starts in `UNDEFINED`, and nothing before the render pass touches it. The tests count the dependencies, so one more fails them.
== The list
two dependencies with the same `src` and `dst` become one: their four masks ORed, by region only when both were | the header. The test of two attachments between the same two subpasses expects one dependency, with both attachments' bits in its source stage, source access and destination stage. Here a pair between subpasses is always by region and a pair to external never, so "only when both" is checked only by reading it.
the list sorted by `src`, then `dst` | the header. The attachments are walked in their own order, which is not that one. `VK_SUBPASS_EXTERNAL` is the largest `uint32_t`, so it sorts last. The test expects 0 to 1 first although 1 to 2 is found first.

@checks

@hint
`UseIn` is Step 7's; `AspectFromFormat` is [Lesson 26](lesson:26#step-12)'s; `StageAccessFor`, its `StageAccess` and
`kWriteAccesses` are [Lesson 66](lesson:66#step-7)'s, in `RenderGraph.hpp`. The struct, the table, `IsDepth` and the
merge in an unnamed namespace keep the loops short. A lambda for "this use's masks, with the store's at the last use"
saves writing that condition twice. The trap is `std::optional`: the last use is empty for an attachment no subpass
uses, so ask before you read it.

@pseudo
in an unnamed namespace:
    Masks = { stage, access, writes }
    MasksOf(use):
        Colour -> COLOR_ATTACHMENT_OUTPUT,
                  COLOR_ATTACHMENT_READ | COLOR_ATTACHMENT_WRITE, writes
        Input  -> FRAGMENT_SHADER, INPUT_ATTACHMENT_READ, reads only
        Depth  -> EARLY_FRAGMENT_TESTS | LATE_FRAGMENT_TESTS,
                  DEPTH_STENCIL_ATTACHMENT_READ | _WRITE, writes
        None   -> nothing
    IsDepth(format): AspectFromFormat(format) has the DEPTH aspect
    Merge(out, d):
        if out has one with d's src and dst:
            OR d's four masks into it
            its byRegion = its byRegion and d.byRegion
        else: append d

DeriveDependencies(desc, after):
    out = empty
    for each attachment a:
        lastUse = the last subpass whose UseIn for a is not None
                  (empty when no subpass uses a)
        stored      = a's store is STORE
        written     = a's load is CLEAR or DONT_CARE, or some
                      subpass's UseIn for a is Colour or Depth
        storeWrites = a's store is not NONE, or written
        store = if IsDepth(a's format):
                    LATE_FRAGMENT_TESTS, DEPTH_STENCIL_ATTACHMENT_WRITE
                else:
                    COLOR_ATTACHMENT_OUTPUT, COLOR_ATTACHMENT_WRITE
        masksAt(s) = MasksOf(UseIn(subpass s, a)), and when
                     storeWrites and s is lastUse: OR in the store's
                     stage and access, and writes = true
        for each subpass s that uses a:
            for each earlier subpass e that uses a:
                before = masksAt(e);  now = masksAt(s)
                if before.writes or now.writes:
                    Merge(out, { e to s,
                        before.stage, before.access & kWriteAccesses,
                        now.stage, now.access, by region })
        if lastUse has a value and stored:
            next = StageAccessFor(after)
            Merge(out, { lastUse to VK_SUBPASS_EXTERNAL,
                masksAt(lastUse).stage,
                masksAt(lastUse).access & kWriteAccesses,
                next.stage, next.access, not by region })
    stable_sort out by src, then dst
    return out

@mine

@seen Nine: `UseIn`'s test, and the eight that only need the derived list.

## Step 9 · The checks {think} `std::vector<std::string> ValidateRenderPass(const RenderPassDesc& desc);`

@job
`ValidateRenderPass` reads a description and returns every mistake it finds, one message each, in words a person
reads; an empty list means none. It runs before Vulkan sees anything (Step 11 calls it first), so it catches the plain
mistakes, an attachment index that does not exist, a format that cannot be what the reference says, a dependency
backwards, and the two that Steps 2 and 3 measured: an input read with nothing ordering it after its writer (Step 2), and an
access that the dependency's stages cannot do (Step 3). No Vulkan call, no log.

@idea
1. **Before Vulkan sees anything.** Every mistake found here is one that the layer, or a driver, would meet later and
   less clearly, if at all. The result is a list of messages, so the caller can fix them all at once.
2. **The references of each subpass.** Each colour, input and depth index is checked against the number of attachments
   first, because only an attachment that exists has a format to look up. Then the format against the use: a depth
   reference needs a format with a depth aspect, a colour reference one without (`IsDepth`, Step 8, from
   `AspectFromFormat`). An input may be either: depth read as input is allowed (Step 5).
3. **The lists of each subpass.** An attachment both colour and input in one subpass is a feedback loop, written and
   read in one subpass: rules the framework does not take on.
4. **Each dependency.** One backwards, from a later subpass to an earlier one, is what Vulkan forbids (03084). One whose
   accesses its stages cannot do is another (03088 for the source, 03089 for the destination; Step 3 measured one). A
   small table says what stages can do: an input read needs the fragment shader, a colour access the colour output
   stage, a depth access a fragment test stage, and `ALL_GRAPHICS` or `ALL_COMMANDS` can do every one.
5. **Each input read, and its writer.** The value an input read sees was written by the latest earlier subpass that
   uses the attachment as colour or depth: that is the writer, and a dependency from any other subpass orders nothing
   that matters to this read. With no writer, there is nothing to wait for.
6. **Covered, or not.** Some dependency from the writer to this subpass must wait for the read: the fragment shader in
   its destination stages and the input read in its destination access. With none, the message ends in layer
   1.3.275's own words (Step 2). Layer 1.4.357 no longer reports a missing dependency at all, so with it this check is
   what says so, before anything is recorded or run.
7. **In the header's order.** References, then feedback loops, then dependencies, then input reads.

@plan
1. In the unnamed namespace, two [[helpers]]. One turns a subpass index into the words "subpass " and the number, with
   `std::to_string`. `Supports` takes a stage mask and an access mask and says whether those stages can do that access:
   yes when the stages hold `VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT` or `VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT`; no when the
   access holds `VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT` and the stages lack `VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT`;
   no when it holds a colour attachment access and they lack the colour output stage; no when it holds a depth-stencil
   attachment access and they have neither fragment test stage; yes otherwise.
2. In `ValidateRenderPass`, for each subpass and each of its colour, input and depth indices: if the index is not below
   the number of attachments, add the range message and go on to the next reference. Otherwise, for a depth reference
   whose format is not depth, add the depth message; for a colour reference whose format is depth, the colour message.
   A lambda given the word ("colour", "input" or "depth") and the use keeps the three kinds one piece of code.
3. For each subpass, each attachment that is in both its colour list and its input list: the feedback-loop message.
4. For each dependency, with its index in the list: the backwards message when neither side is `VK_SUBPASS_EXTERNAL`
   and the source subpass is after the destination; the source message when `Supports` refuses its source stage and
   access; the destination message when it refuses its destination stage and access.
5. For each subpass, each input index below the number of attachments: walk the earlier subpasses and keep the last
   whose `UseIn` for it is `Colour` or `Depth`. That is the writer; with none, go on to the next input.
6. Look through the dependencies for one from the writer to this subpass whose destination stages hold the fragment
   shader (or `ALL_GRAPHICS`, or `ALL_COMMANDS`) and whose destination access holds the input read (or
   `VK_ACCESS_2_MEMORY_READ_BIT`). With none, add the missing-dependency message.
7. Return the messages. The rules below give each message's exact words.

@rules
== The references
a colour, input or depth index not below the number of attachments: "subpass s: colour attachment a: there are only N attachments", with "input" or "depth" in place of "colour" for those, and nothing more about that reference | the header ("an attachment index that is not below attachments.size()"). The index first: a format can only be looked up for an attachment that exists. The test puts colour attachment 5 in subpass 1 of a two-attachment render pass and looks for "subpass 1: colour attachment 5: there are only 2 attachments". Not below: index 2 of 2 attachments does not exist either, and `>` there would read past the array. No test uses an index equal to the count, so `>=` against `>` is checked only by reading it.
a depth reference to a format with no depth aspect (`AspectFromFormat`): "subpass s: depth attachment a has a format with no depth aspect" | the header. The format decides what the attachment can be. The test looks for "subpass 0: depth attachment 1 has a format with no depth aspect".
a colour reference to a format with a depth aspect: "subpass s: colour attachment a has a depth format" | the header. The test looks for "subpass 1: colour attachment 1 has a depth format".
an input reference may be to either format: no message | the header: VUID-VkSubpassDescription2-pInputAttachments-02897 asks only for a format that can be a colour or a depth/stencil attachment, and Step 10 gives such an input its depth aspect. The test builds depth written in subpass 0 and read as input in subpass 1, with the derived dependencies, and expects no message at all.
== Feedback loops and dependencies
an attachment both colour and input in one subpass: "subpass s: attachment a is both colour and input: a feedback loop, which this engine does not support" | the header. The test looks for "subpass 1: attachment 0 is both colour and input".
dependency `k` (its index in the list) with `src` after `dst`, neither `VK_SUBPASS_EXTERNAL`: "dependency k: from subpass src to the earlier subpass dst (VUID-VkSubpassDependency2-srcSubpass-03084)" | the header; Vulkan's rule: `srcSubpass` "must be less than or equal to dstSubpass, unless one of them is VK_SUBPASS_EXTERNAL". The test adds a dependency from 1 to 0 and looks for "srcSubpass-03084": the full VUID name, not "03084" alone, is what a reader searches the specification for.
a dependency whose source access its source stages cannot do: "dependency k: a source access its stages cannot do (VUID-VkSubpassDependency2-srcAccessMask-03088)"; the same of its destination: "dependency k: a destination access its stages cannot do (VUID-VkSubpassDependency2-dstAccessMask-03089)" | the header. Step 3 measured one: "Any access flag included in dstAccessMask must be supported by one of the [[pipeline]] stages in dstStageMask". The test [[moves]] a derived dependency's destination stage to `COLOR_ATTACHMENT_OUTPUT` and looks for "dstAccessMask-03089", and its source stage to `FRAGMENT_SHADER` and looks for "srcAccessMask-03088".
what the stages can do: `INPUT_ATTACHMENT_READ` needs `FRAGMENT_SHADER`; a `COLOR_ATTACHMENT_` access needs `COLOR_ATTACHMENT_OUTPUT`; a `DEPTH_STENCIL_ATTACHMENT_` access needs a fragment test stage; `ALL_GRAPHICS` or `ALL_COMMANDS` in the stages can do every access; any other access is not checked | the header's list. The test [[moves]] the destination stage to `ALL_GRAPHICS` and expects no message. No test gives a depth access without a test stage, or uses `ALL_COMMANDS`: those halves are checked only by reading them.
== Input reads
an input read's writer is the latest earlier subpass whose use of it is colour or depth; with none, nothing to check | the header ("an attachment ... that an earlier subpass wrote"): the dependency must come from the subpass whose value the read sees. No test has two earlier writers of one input, so "the latest" is checked only by reading it (`renders/mutations.out`, "09 the first writer, not the latest (passes)").
with a writer, and no dependency from that writer to this subpass whose destination stages have `FRAGMENT_SHADER` (or `ALL_GRAPHICS`, `ALL_COMMANDS`) and whose destination access has `INPUT_ATTACHMENT_READ` (or `MEMORY_READ`): "subpass s reads attachment a, which subpass w wrote: A dependency between subpasses w and s must exist but one is not specified", `w` the writer | the header gives the words of layer 1.3.275, which Step 2 measured; layer 1.4.357 says nothing of a missing dependency, so this check is what says it. The test looks for "A dependency between subpasses 0 and 1 must exist but one is not specified", expects nothing once the derived dependencies are in, and, with 0 writing A, 1 writing B and 2 reading A and a dependency from 1 to 2 only, looks for "A dependency between subpasses 0 and 2 must exist". After the destination stage is [[moved]] to `COLOR_ATTACHMENT_OUTPUT` it must also say "must exist but one is not specified". `MEMORY_READ` and `ALL_COMMANDS` are checked only by reading them.
the messages in the order above: references, then feedback loops, then dependencies, then input reads | the header: "In this order". The tests search the list for each message (they do not read it by position), so the order is checked only by reading it (`renders/mutations.out`, "09 feedback loops reported after the dependencies (passes)").

@checks

@hint
`AspectFromFormat` ([Lesson 26](lesson:26#step-12)) and Step 8's `IsDepth` answer every format question. One lambda for
a reference, given the word "colour", "input" or "depth" and the use, keeps the three message forms one piece of code.
`std::to_string` turns the numbers into words. For the writer, a `std::optional<uint32_t>` overwritten by every
earlier writer ends as the latest. Two easy slips: `>` where "not below" means `>=`, and stopping at the first writer.

@pseudo
in the unnamed namespace:
    Subpass(s) = "subpass " + s
    Supports(stage, access):
        if stage has ALL_GRAPHICS or ALL_COMMANDS: true
        if access has INPUT_ATTACHMENT_READ
            and stage lacks FRAGMENT_SHADER: false
        if access has COLOR_ATTACHMENT_READ or _WRITE
            and stage lacks COLOR_ATTACHMENT_OUTPUT: false
        if access has DEPTH_STENCIL_ATTACHMENT_READ or _WRITE
            and stage has neither fragment test stage: false
        otherwise true

ValidateRenderPass(desc):
    messages = empty;  N = number of attachments
    for each subpass s, each colour, input and depth index a:
        if a >= N:
            "subpass s: <what> attachment a: there are only N attachments"
            nothing more about a
        if depth use and not IsDepth(a's format):
            "subpass s: depth attachment a has a format with no depth
             aspect"
        if colour use and IsDepth(a's format):
            "subpass s: colour attachment a has a depth format"
    for each subpass s, each a both in its colour and its input:
        "subpass s: attachment a is both colour and input: a feedback
         loop, which this engine does not support"
    for each dependency d, k its index:
        if neither side external and d.src > d.dst:
            "dependency k: from subpass src to the earlier subpass dst
             (VUID-VkSubpassDependency2-srcSubpass-03084)"
        if not Supports(d.srcStage, d.srcAccess):
            "dependency k: a source access its stages cannot do
             (VUID-VkSubpassDependency2-srcAccessMask-03088)"
        if not Supports(d.dstStage, d.dstAccess):
            "dependency k: a destination access its stages cannot do
             (VUID-VkSubpassDependency2-dstAccessMask-03089)"
    for each subpass s, each input a below N:
        w = the latest earlier subpass whose use of a is Colour or Depth
        if there is no w: next
        covered = some dependency from w to s whose dstStage has
                  FRAGMENT_SHADER, ALL_GRAPHICS or ALL_COMMANDS and
                  whose dstAccess has INPUT_ATTACHMENT_READ or MEMORY_READ
        if not covered:
            "subpass s reads attachment a, which subpass w wrote:
             A dependency between subpasses w and s must exist but
             one is not specified"
    return messages
(each message is one line; the breaks above are only for the page)

@mine

@seen Fourteen: the five tests of the checks, each looking for its message in the list.

## Step 10 · The create info {think} `VkRenderPassCreateInfo2 MakeRenderPassCreateInfo(const RenderPassDesc& desc, RenderPassStorage& storage);`

@job
`MakeRenderPassCreateInfo` translates a description into the `VkRenderPassCreateInfo2` that `vkCreateRenderPass2`
takes. Everything the create info points at, the attachment descriptions, the attachment references, the subpass
descriptions, the memory barriers that carry the masks and the subpass dependencies, lives in the caller's `storage`
(`RenderPassStorage`, given in the header), which must outlive the create info. No Vulkan call, nothing fails.

@idea
1. **Arrays of structures that point into more arrays.** A subpass description points into the attachment references;
   a dependency points at its barrier. All of them live in the caller's `storage`, five vectors, and the create info
   points into it.
2. **Filled anew.** The storage is emptied first, so the create info points only at this description's entries, even
   when the same storage was filled before.
3. **Reserve before the first pointer.** A `std::vector` that grows [[moves]] its elements to new memory, and every
   pointer taken into it before then points at freed memory. So each vector that is pointed into gets its whole size
   reserved before the first pointer into it is taken: the references (every subpass's colour, input and depth
   together) and the barriers (one for each dependency).
4. **Each reference from its use.** Its layout follows from what the subpass does with it, the layout the render pass
   changes the attachment to at the start of that subpass (Step 3 measured such a change). Its aspect follows from its
   attachment's format: `AspectFromFormat` ([Lesson 26](lesson:26#step-12)) gives the depth aspect for a depth format,
   so a depth image read as input is read through its depth aspect.
5. **The masks travel in a barrier.** Each dependency's 64-bit synchronization2 masks go in a `VkMemoryBarrier2` in its
   `pNext`, and Vulkan then ignores the 32-bit fields of the dependency itself.

@plan
1. Empty the storage: give it a fresh `RenderPassStorage`.
2. For each attachment of the description: a zeroed `VkAttachmentDescription2` (sType
   `VK_STRUCTURE_TYPE_ATTACHMENT_DESCRIPTION_2`) with the attachment's format, samples, load and store operations, and
   initial and final layouts. Its stencil load and store are `VK_ATTACHMENT_LOAD_OP_DONT_CARE` and
   `VK_ATTACHMENT_STORE_OP_DONT_CARE`: the description has no stencil fields, so nothing of a stencil is kept. Push it
   into the storage's attachments.
3. Count every subpass's colour and input references, and one more for each subpass with a depth attachment; reserve
   that many in the storage's references.
4. Write a lambda that makes one `VkAttachmentReference2` (sType `VK_STRUCTURE_TYPE_ATTACHMENT_REFERENCE_2`) of an
   attachment index and a layout, its aspect `AspectFromFormat` of that attachment's format, or
   `VK_IMAGE_ASPECT_COLOR_BIT` for an index past the end; it pushes the reference and returns the address of the new
   last element.
5. For each subpass: a zeroed `VkSubpassDescription2` (sType `VK_STRUCTURE_TYPE_SUBPASS_DESCRIPTION_2`), its bind point
   `VK_PIPELINE_BIND_POINT_GRAPHICS`, its colour count and its input count. A reference for each colour in
   `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`, the first one's address its colour pointer; each input likewise in
   `VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`; its depth, when it has one, in
   `VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL` as its depth pointer. Push it into the storage's subpasses.
6. Reserve one barrier for each dependency. For each dependency: a `VkMemoryBarrier2` (sType
   `VK_STRUCTURE_TYPE_MEMORY_BARRIER_2`) with its four masks, pushed into the barriers; then a `VkSubpassDependency2`
   (sType `VK_STRUCTURE_TYPE_SUBPASS_DEPENDENCY_2`) whose pNext is that barrier's address, with the dependency's source
   and destination subpasses, and `VK_DEPENDENCY_BY_REGION_BIT` in its flags when it is by region. Push it into the
   dependencies.
7. Return a `VkRenderPassCreateInfo2` (sType `VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO_2`) with the count and the
   `data()` of the storage's attachments, subpasses and dependencies.

@rules
the result points into `storage` and nowhere else, `storage` filled anew | the header: "Every pointer in the result points into storage, which is filled anew". The caller keeps the storage alive until Vulkan has read the create info. The tests give a new storage each time, so "filled anew" is checked only by reading it (`renders/mutations.out`, "10 the storage not emptied first (passes)").
one `VkAttachmentDescription2` for each attachment: its format, samples, load, store, initial and final layout from the description | Vulkan creates the attachment from these. The test reads back `loadOp` (`CLEAR` for one attachment, `LOAD` for the other), `initialLayout` and `finalLayout`.
`storage.references` reserved, before the first reference is made, for every subpass's colour, input and depth references together | the header: "references holds its whole size ... before the first is taken". A vector that grows [[moves]] its elements: every pointer taken into it before then points at freed memory. Without the reserve, the create-info test fails and the GPU test of two subpasses crashes (`renders/mutations.out`, "10 create info: no reserve").
a colour reference in `COLOR_ATTACHMENT_OPTIMAL`, an input in `SHADER_READ_ONLY_OPTIMAL`, a depth in `DEPTH_STENCIL_ATTACHMENT_OPTIMAL` | the header: "Each reference's layout follows from its use". The test reads all three back.
each reference's `aspectMask` from `AspectFromFormat` of its attachment's format | the header: "its aspect from the format". An input of a depth image is read through its depth aspect. The test expects `DEPTH` for a depth reference and for a depth input, `COLOR` for a colour one.
a subpass's `pColorAttachments` is the address of its first colour reference, `colorAttachmentCount` the number; the same for inputs; `pDepthStencilAttachment` its depth reference, or null with no depth | a subpass's colour references are consecutive in the vector, so the first and the count say them all. The test gives one subpass two colours and reads `pColorAttachments[0]` and `[1]` back as 0 and 1, and expects a null depth pointer for a subpass without one.
each dependency's four masks in a `VkMemoryBarrier2`, its `sType` set, chained in the `pNext` of its `VkSubpassDependency2`; `storage.barriers` reserved for every dependency first | the header: "Each dependency's masks are in a VkMemoryBarrier2 chained to it". The specification: "If a VkMemoryBarrier2 is included in the pNext chain, srcStageMask, dstStageMask, srcAccessMask, and dstAccessMask parameters are ignored." The test reads the barrier through `pNext`: its `sType` and its `dstAccessMask`. Without the barriers' reserve, the same two tests fail, the GPU one by crashing (`renders/mutations.out`, "10 no reserve for the barriers").
each dependency's `srcSubpass` and `dstSubpass` from `src` and `dst`, and `VK_DEPENDENCY_BY_REGION_BIT` in its flags when `byRegion` | the header ("BY_REGION is in its flags when byRegion"); Step 2. The test expects `BY_REGION` on the first and `VK_SUBPASS_EXTERNAL` as the second's `dstSubpass`.
the create info: the counts and the `data()` of the attachments, subpasses and dependencies | `vkCreateRenderPass2` reads every array through them. The test reads the counts and every array through the create info.

@checks

@hint
Value-initialise every structure (`{}`) and set its `sType`. After `push_back`, `&storage.references.back()` is the
new element's address, and stays its address only because the vector was reserved. `AspectFromFormat` is
[Lesson 26](lesson:26#step-12)'s. A lambda that makes one reference, pushes it and returns its address keeps the three
kinds of reference one piece of code.

@pseudo
storage = empty
for each attachment a:
    push { sType, a.format, a.samples, load = a.load,
           store = a.store, stencil load and store DONT_CARE,
           a.initialLayout, a.finalLayout }
reserve storage.references: every subpass's colour + input
                            + (1 if it has depth)
reference(a, layout):
    push { sType, attachment = a, layout,
           aspect = AspectFromFormat(a's format), or COLOR
                    when a is past the end }
    return its address
for each subpass s:
    x = { sType, GRAPHICS, counts of s.colour and s.input }
    each colour c:  r = reference(c, COLOR_ATTACHMENT_OPTIMAL)
                    the first r is x.pColorAttachments
    each input i:   r = reference(i, SHADER_READ_ONLY_OPTIMAL)
                    the first r is x.pInputAttachments
    a depth d:      x.pDepthStencilAttachment =
                        reference(d, DEPTH_STENCIL_ATTACHMENT_OPTIMAL)
    push x into storage.subpasses
reserve storage.barriers: the number of dependencies
for each dependency d:
    push { sType MEMORY_BARRIER_2, d's four masks } into barriers
    push { sType, pNext = that barrier, d.src, d.dst,
           flags = BY_REGION if d.byRegion } into dependencies
return { sType, counts and data() of attachments, subpasses
         and dependencies }

@mine

@seen Fifteen: the create info, read back field by field, with no GPU.

## Step 11 · The objects {quick} `static Core::Result<RenderPass> Create(const Devices::Device& device, const RenderPassDesc& desc);   VkRenderPass Handle() const noexcept;   uint32_t SubpassCount() const noexcept;   static Core::Result<Framebuffer> Create(const Devices::Device& device, const RenderPass& pass, std::span<const VkImageView> views, VkExtent2D extent);   VkFramebuffer Handle() const noexcept;`

@job
`RenderPass` owns one `VkRenderPass`, made from a description, and refuses a description that Step 9 finds wrong
before Vulkan sees it. `Framebuffer` owns one `VkFramebuffer`: the image views the render pass's attachments are, one
for each, in order, all `extent` large. Each has its deleter, which `UniqueHandle` ([Lesson 01](lesson:1)) calls, and a
`Handle`; the render pass also says how many subpasses it has.

@idea
1. **The thinking is done.** Step 9 says whether a description is valid; Step 10 builds what Vulkan reads. What is left
   is who owns what, and the two ways to fail.
2. **A wrong description is the caller's mistake.** `ValidateRenderPass` (Step 9) gives every message; any message
   makes one `InvalidArgument` error that lists them all, so the caller fixes them all at once, and Vulkan never sees
   the description.
3. **A refused call is `VulkanCallFailed`**, naming the call, as everywhere in the framework. Both errors are logged
   once, here, under the file's category (Step 7).
4. **The storage lives only for the call.** `MakeRenderPassCreateInfo` (Step 10) fills a storage that the create info
   points into; `vkCreateRenderPass2` reads it during the call and keeps nothing, so a local is enough.
5. **Owners.** `UniqueHandle` (Lesson 01) holds each handle with a deleter that knows the device: a default-made one
   knows none, and must not call Vulkan.
6. **The subpass count.** Kept for what runs the render pass: one `vkCmdNextSubpass2` fewer than subpasses, since a
   render pass must run every subpass (Step 4, VUID 03103).
7. **A framebuffer** is the render pass's handle, the views and their count, the size, and one layer.

@plan
1. Each deleter: when it has both a handle and a device, destroy the handle with `vkDestroyRenderPass` (or
   `vkDestroyFramebuffer`); otherwise do nothing. Each `Handle()` returns the owned handle; `SubpassCount()` the kept
   count.
2. `RenderPass::Create`: ask `ValidateRenderPass` about the description. If it gave any message, make one
   `ErrorCode::InvalidArgument` error whose detail is "the render pass is not valid:" followed by each message on a new
   line, indented two spaces; log it as an error and return it.
3. Otherwise fill a local `RenderPassStorage` with `MakeRenderPassCreateInfo`, and call `vkCreateRenderPass2` with the
   device's handle and that create info. A negative result is an `ErrorCode::VulkanCallFailed` error naming
   `vkCreateRenderPass2`, with the result: log it and return it.
4. Make the object (its constructor is private, and `Create` is a member, so it may): the handle owned with a deleter
   holding the device's handle, and the number of subpasses of the description. Return it.
5. `Framebuffer::Create`: a zeroed `VkFramebufferCreateInfo` (sType `VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO`) with the
   render pass's handle, the views' count and data, the extent's width and height, and `1u` layer; call
   `vkCreateFramebuffer`. A negative result is `ErrorCode::VulkanCallFailed` naming `vkCreateFramebuffer`, logged and
   returned; otherwise the handle, owned, in a new framebuffer.

@rules
each deleter calls `vkDestroyRenderPass` (or `vkDestroyFramebuffer`) only when it has both a device and a handle | the call needs a valid device (`VUID-vkDestroyRenderPass-device-parameter`, `VUID-vkDestroyFramebuffer-device-parameter`), which a default-made deleter has not. A null handle would be allowed (`VUID-vkDestroyRenderPass-renderPass-parameter`), but then there is nothing to destroy. No test destroys a default-made one: checked only by reading it (`renders/mutations.out`, "11 a deleter without a device calls Vulkan (passes)").
`RenderPass::Create` judges `ValidateRenderPass` first; any message makes one `ErrorCode::InvalidArgument` error whose detail holds every message, logged as an error, and nothing else is done | the header: "any message is one InvalidArgument error listing them all, and Vulkan never sees the description". The test gives the two-subpass description with no dependencies and checks the code and that the detail contains "must exist but one is not specified". It adds a log sink of its own around the call, so the logged error goes there and not to the console; it does not read it.
a negative result of `vkCreateRenderPass2` is `VulkanCallFailed`, naming `vkCreateRenderPass2`, logged once | the header. No test makes the call fail, so this is checked only by reading it (`renders/mutations.out`, "11 the failure names another call (passes)").
the render pass keeps its handle with the device's handle in its deleter, and the number of subpasses of the description | `SubpassCount` is what the commands that run a render pass need (Step 4, VUID 03103). The GPU test expects 2 and runs the subpasses with it; with the count lost, that test fails.
`Framebuffer::Create` makes a framebuffer of the render pass, the views and their count, the extent's width and height, and one layer; a failure is `VulkanCallFailed`, naming `vkCreateFramebuffer`, logged once | the header. The framebuffer's attachment count must be the render pass's (VUID-VkFramebufferCreateInfo-attachmentCount-00876). The GPU test makes one of two 16 by 16 views, clears both attachments through the render pass, copies them out, and expects red and blue and no message from the layer. No test makes the call fail.

@checks Both tests need a GPU: on a machine without one they are skipped, and say so. What you see now is from a machine with one (the course's GPU).

@hint
The constructors are private, so `Create`, a static member, makes the object and fills its members. The owner is
`UniqueHandle<VkRenderPass, RenderPassDeleter>(handle, RenderPassDeleter{device.Handle()})`, and the same for the
framebuffer. Errors are `Error(ErrorCode::VulkanCallFailed, "vkCreateRenderPass2", result)`, logged with
`LogError() << LogCategory() << error << End()` as in the framework's other files.

@pseudo
RenderPassDeleter(handle):  if handle and owner: vkDestroyRenderPass
FramebufferDeleter(handle): if handle and owner: vkDestroyFramebuffer
RenderPass::Handle = pass_.Get();   SubpassCount = subpasses_
Framebuffer::Handle = framebuffer_.Get()

RenderPass::Create(device, desc):
    problems = ValidateRenderPass(desc)
    if any:
        error = Error(InvalidArgument,
                      "the render pass is not valid:" + each problem,
                      each on a new line, indented two spaces)
        log it; return it
    storage (local);  info = MakeRenderPassCreateInfo(desc, storage)
    result = vkCreateRenderPass2(device, info, -> handle)
    if result < 0:
        log and return Error(VulkanCallFailed, "vkCreateRenderPass2",
                             result)
    pass_ = the handle, owned with the device's handle
    subpasses_ = number of desc.subpasses
    return the pass

Framebuffer::Create(device, pass, views, extent):
    info = { sType, pass.Handle(), views' count and data,
             extent.width, extent.height, layers = 1 }
    result = vkCreateFramebuffer(device, info, -> handle)
    if result < 0:
        log and return Error(VulkanCallFailed, "vkCreateFramebuffer",
                             result)
    own the handle with the device's handle; return it

@mine

@seen Seventeen: a wrong description refused before Vulkan sees it, and the two-subpass render pass made and run on
the GPU, with the layer saying nothing.

## Step 12 · Beginning, moving on, ending {quick} `void BeginRenderPass(VkCommandBuffer commandBuffer, const RenderPass& pass, const Framebuffer& framebuffer, VkRect2D area, std::span<const VkClearValue> clears, VkSubpassContents contents = VK_SUBPASS_CONTENTS_INLINE);   void NextSubpass(VkCommandBuffer commandBuffer, VkSubpassContents contents = VK_SUBPASS_CONTENTS_INLINE);   void EndRenderPass(VkCommandBuffer commandBuffer);`

@job
Three free functions at the end of `RenderPass.cpp`, each recording one Vulkan command into `commandBuffer`.
`BeginRenderPass` begins `pass` on `framebuffer` over `area`, with the clear values `clears`, one for each attachment
by its index, and says how the first subpass's commands come (`contents`). `NextSubpass` [[moves]] on to the next
subpass, and says the same of it. `EndRenderPass` ends the render pass. They return nothing: recording a command
reports no error, and a wrong one is the validation layer's to report.

@idea
1. **Three calls instead of three structures each time.** Until now, the measurements of Steps 2 to 4 and the GPU test
   of Step 11 filled `VkRenderPassBeginInfo`, `VkSubpassBeginInfo` and `VkSubpassEndInfo` by hand for every render
   pass. These three functions fill them once, for every render pass after this one.
2. **Begin: what, where, and the clears.** The render pass's handle and the framebuffer's (`Handle()`, Step 11, gives
   each), the rectangle to render, and the clear values. Vulkan reads a clear value by attachment index, and needs one
   for every attachment up to the last whose load is `CLEAR` (VUID 00902), so `clears` reaches Vulkan whole: its size is
   the count.
3. **How a subpass's commands come.** Each subpass's commands are either recorded into this command buffer
   (`VK_SUBPASS_CONTENTS_INLINE`) or recorded in secondaries that this one executes
   (`VK_SUBPASS_CONTENTS_SECONDARY_COMMAND_BUFFERS`, Lesson 61's secondaries; Step 14 makes them for a render pass).
   Vulkan asks it of each subpass where it begins: in a `VkSubpassBeginInfo`, which `BeginRenderPass` gives for the
   first subpass and `NextSubpass` for each later one.
4. **The "2" commands.** The course uses `vkCmdBeginRenderPass2`, `vkCmdNextSubpass2` and `vkCmdEndRenderPass2`, as
   Step 10 used `vkCreateRenderPass2`: they take their parameters in structures that can be extended. Ending a subpass
   is said with a `VkSubpassEndInfo`, which `NextSubpass` and `EndRenderPass` both give, and which here says nothing
   more than its type.
5. **Every subpass, in order, is the caller's.** A render pass runs all of its subpasses: one `NextSubpass` fewer than
   `SubpassCount()` (Step 11), then `EndRenderPass` (VUID 03103, measured in Step 4). These functions only record what
   they are told; the order is the caller's.

@figure sequence

@plan
1. At the end of `RenderPass.cpp`, still inside the namespace, `BeginRenderPass`: a zeroed `VkRenderPassBeginInfo`
   (sType `VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO`) with the render pass's handle, the framebuffer's handle, the area,
   the number of clear values given, and the address of the first.
2. A zeroed `VkSubpassBeginInfo` (sType `VK_STRUCTURE_TYPE_SUBPASS_BEGIN_INFO`) with the contents given.
3. Record both with `vkCmdBeginRenderPass2` into the command buffer.
4. `NextSubpass`: a `VkSubpassBeginInfo` with the contents given, and a zeroed `VkSubpassEndInfo` (sType
   `VK_STRUCTURE_TYPE_SUBPASS_END_INFO`); record them with `vkCmdNextSubpass2`.
5. `EndRenderPass`: a `VkSubpassEndInfo`; record it with `vkCmdEndRenderPass2`.

@rules
`BeginRenderPass` records `vkCmdBeginRenderPass2` with the render pass's handle, the framebuffer's handle and the area given | the header. The test begins Step 11's two-subpass render pass on a framebuffer of two 16 by 16 images, over the whole of them, and reads pixel (8, 8) of each back (`renders/mutations.out`, "12 the render area halved").
every clear value reaches Vulkan: `clearValueCount` the size of `clears`, `pClearValues` its first | the header's "What must hold". Vulkan reads a clear value by attachment index, and the count must be greater than the largest index whose load is `CLEAR` (VUID-VkRenderPassBeginInfo-clearValueCount-00902). The test clears A green and B red, and reads both back.
the contents given are in the `VkSubpassBeginInfo` of each: `vkCmdBeginRenderPass2`'s for the first subpass, `vkCmdNextSubpass2`'s for each later one | the header. A secondary may be executed in a subpass only when its contents say so (VUID-vkCmdExecuteCommands-contents-09680 in the 1.4.357 registry, -contents-06018 in 1.3.275's): Step 14's test begins its render pass with `VK_SUBPASS_CONTENTS_SECONDARY_COMMAND_BUFFERS` and executes a secondary in it. The first subpass's half is caught by that test (`renders/mutations.out`, "12 the first subpass's contents ignored"). No test executes a secondary in a later subpass, so `NextSubpass`'s half is checked only by reading it.
`NextSubpass` records `vkCmdNextSubpass2` | the header. Without it, the render pass ends in its first subpass (VUID-vkCmdEndRenderPass2-None-03103, measured in Step 4). The test runs both subpasses of the two-subpass render pass with the layer watching.
`EndRenderPass` records `vkCmdEndRenderPass2` | the header. A primary command buffer cannot end inside a render pass (VUID-vkEndCommandBuffer-commandBuffer-00060), and the copies after the render pass need it ended. Every GPU test of Steps 12 to 15 ends its render passes with it.

@checks The tests of Steps 12 to 15 need a GPU: on a machine without one they are skipped, and say so. What you see now is from a machine with one (the course's GPU).

@hint
Each function is a structure or two on the stack and one command: the structures need live only during the call,
since Vulkan reads them then. A `std::span` has `size()` and `data()`. The defaults of `contents` are in the header
only: the definitions in the `.cpp` do not repeat them.

@pseudo
BeginRenderPass(cb, pass, framebuffer, area, clears, contents):
    begin = { sType RENDER_PASS_BEGIN_INFO, pass.Handle(),
              framebuffer.Handle(), area,
              clearValueCount = clears.size(),
              pClearValues = clears.data() }
    subpass = { sType SUBPASS_BEGIN_INFO, contents }
    vkCmdBeginRenderPass2(cb, &begin, &subpass)

NextSubpass(cb, contents):
    begin = { sType SUBPASS_BEGIN_INFO, contents }
    end   = { sType SUBPASS_END_INFO }
    vkCmdNextSubpass2(cb, &begin, &end)

EndRenderPass(cb):
    end = { sType SUBPASS_END_INFO }
    vkCmdEndRenderPass2(cb, &end)

@mine

@seen Eighteen: the two-subpass render pass begun, [[moved]] on and ended with the three calls, both attachments holding
their clear colours, and nothing from the layer.

## Step 13 · A pipeline for a render pass {quick} `GraphicsPipelineBuilder& SetRenderPass(VkRenderPass pass, uint32_t subpass = 0u);   void AssembleGraphicsPipeline(const GraphicsPipelineDesc& desc, std::span<const VkShaderModule> modules, VkPipelineLayout layout, GraphicsPipelineAssembly& out);`

@job
Lesson 21's pipelines are made for dynamic rendering: they say only which formats they draw into. A pipeline that
draws inside a render pass is made for one subpass of it instead. `SetRenderPass` records the render pass and the
subpass in the builder's description (`GraphicsPipelineDesc` has `renderPass` and `subpass`, given). Then three lines
in your `AssembleGraphicsPipeline` ([Lesson 21](lesson:21#step-13)): when the description has a render pass, the create
info names it and its subpass, and carries no `VkPipelineRenderingCreateInfo`. Without a render pass, nothing changes.

@idea
1. **A pipeline belongs to one subpass.** At each draw, Vulkan asks that the bound pipeline was made for a render pass
   compatible with the one running (VUID-vkCmdDraw-renderPass-02684) and for the subpass it is in (VUID 02685,
   measured in Step 4). So a pipeline made for dynamic rendering cannot draw inside a render pass, nor the other way
   round (VUID-vkCmdDraw-renderPass-06198).
2. **The builder only remembers.** Like every setter of [Lesson 21](lesson:21)'s builder, `SetRenderPass` stores what
   it is given in the description and returns the builder, so calls chain. `Build` ([Lesson 21](lesson:21#step-24))
   does the rest, through `AssembleGraphicsPipeline`, which fills the create info from the description.
3. **The render pass says the formats.** With a render pass, the attachments and their formats come from its subpass.
   The `VkPipelineRenderingCreateInfo` that Lesson 21 chained first in the create info's `pNext` says the formats for
   dynamic rendering, and the two must not meet: the 1.4.357 registry has
   VUID-VkGraphicsPipelineCreateInfo-pNext-12427, "If VkPipelineRenderingCreateInfo is included in the pNext chain,
   then renderPass must be VK_NULL_HANDLE" (the 1.3.275 registry has no such rule). Layer 1.4.357 reports that VUID at
   `vkCreateGraphicsPipelines` for a create info that has both. The tests' messenger then stops the call, which fails
   with `VK_ERROR_VALIDATION_FAILED`, so the pipeline is not made. A messenger that lets every call through, as Step 2's
   program has, gets the report and the pipeline: llvmpipe made it and drew with it (`renders/m67rendering.out`, case
   F). So the structure is left out, as the header asks.
4. **Your own structures still go.** Lesson 21 chained the app's extension structures after the rendering structure:
   `LinkExtensionStructs` ([Lesson 06](lesson:6#step-14)) links them and gives the first, which became the rendering
   structure's `pNext`. With the rendering structure left out, the create info's `pNext` points straight at them.
5. **The colour attachments still count.** `AddColorAttachment` still gives each attachment its blend state, which the
   create info needs one of for each colour attachment of the subpass; their formats go unused (the header).

@figure pnext

@plan
1. In your `GraphicsPipelineBuilder.cpp` (Lesson 21), `SetRenderPass`: store the pass and the subpass in the
   description's `renderPass` and `subpass`; return the builder.
2. In `AssembleGraphicsPipeline`, after the line that points the create info's `pNext` at the rendering structure: if
   the description's render pass is not `VK_NULL_HANDLE`, point the create info's `pNext` at what the rendering
   structure's `pNext` holds (your extension structures, or null), and set the create info's `renderPass` and `subpass`
   to the description's.
3. Leave the rest of the function as Lesson 21 wrote it. Mine shows the whole function, with the three lines in it.

@rules
`SetRenderPass` stores the pass and the subpass in the description, and returns the builder | the header. The test reads `Desc()`'s `renderPass` and `subpass` back after the call. It asks for subpass 0, which is also the default, so the subpass half is checked only by reading it.
with a render pass, the create info's `renderPass` and `subpass` are the description's | the header; VUID-vkCmdDraw-renderPass-02684 and VUID-vkCmdDraw-subpass-02685. The test builds a pipeline for a one-subpass render pass, draws a triangle with it inside that render pass, reads a pixel inside the triangle (blue) and one outside it (the clear's black), and expects nothing from the layer.
with a render pass, no `VkPipelineRenderingCreateInfo` in the chain, and your extension structures still in it | the header: "AssembleGraphicsPipeline puts the pass and subpass in the create info and chains no VkPipelineRenderingCreateInfo"; VUID-VkGraphicsPipelineCreateInfo-pNext-12427 (1.4.357 registry). With the structure left in, layer 1.4.357 reports that VUID at `vkCreateGraphicsPipelines`; the tests' messenger stops the call, which fails with `VK_ERROR_VALIDATION_FAILED`, and the test's pipeline is never made (`renders/mutations.out`, "13 the rendering structure chained too"; that run's whole output is `renders/mutation13.out`). No test gives such a pipeline extension structures of its own, so "still in it" is checked only by reading it.
without a render pass, the create info is as Lesson 21 made it | Lesson 21's tests draw with dynamic rendering, and `TestEngine.bat 67 upto` runs them. This lesson's mutation run does not, so here it is checked only by reading it (`renders/mutations.out`, "13 no rendering structure even without a pass (passes)").

@checks

@hint
`SetRenderPass` is two assignments and `return *this`, like Lesson 21's other setters. In `AssembleGraphicsPipeline`,
the three lines go inside one `if`, after the create info's `pNext` is first set: setting `pNext` again there replaces
the rendering structure with what came after it, and nothing else in the function changes.

@pseudo
SetRenderPass(pass, subpass):
    desc_.renderPass = pass;  desc_.subpass = subpass
    return *this

AssembleGraphicsPipeline(desc, modules, layout, out):
    ... Lesson 21's lines, up to and including
        out.info.pNext = &out.rendering ...
    if desc.renderPass is not null:
        out.info.pNext      = out.rendering.pNext
        out.info.renderPass = desc.renderPass
        out.info.subpass    = desc.subpass
    ... the rest of Lesson 21's lines

@mine

@seen Nineteen: a pipeline made for the render pass's subpass draws its triangle there, and the layer says nothing.

## Step 14 · A secondary inside a render pass {think} `VkCommandBufferInheritanceInfo MakeInheritanceInfo(const InheritedQueries& queries, const InheritedRenderPass& pass) noexcept;   Core::Result<void> BeginSecondary(CommandBuffer& cb, const InheritedRenderPass& pass, const InheritedQueries& queries = {}, VkCommandBufferUsageFlags usage = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);   std::vector<std::string> ValidateSecondaryInRenderPass(const InheritedRenderPass& primary, uint32_t subpassCount, const InheritedRenderPass& secondary);`

@job
[Lesson 61](lesson:61)'s secondaries run inside dynamic rendering. A secondary that runs inside a subpass of a render
pass is told so differently: its inheritance names the render pass, the subpass, and the framebuffer when it is known.
Two overloads, beside Lesson 61's in your `Secondary.cpp`: `MakeInheritanceInfo` taking an `InheritedRenderPass`
(given in `Secondary.hpp`: `renderPass`, `subpass`, `framebuffer`), and `BeginSecondary` taking one. A null render pass
is a bug: an assertion, an `InvalidArgument` error, and the buffer is not begun.

A third function checks a secondary against the place it is run: `ValidateSecondaryInRenderPass` takes the primary's
render pass, subpass and framebuffer (an `InheritedRenderPass` too), the render pass's number of subpasses, and what
the secondary was begun with. It returns one message for each way they disagree, each naming its rule; none when the
secondary fits. No Vulkan call.

@idea
1. **What a secondary inside a subpass must say.** Its inheritance names the render pass and the subpass it continues:
   Vulkan asks that both are valid (VUID-VkCommandBufferBeginInfo-flags-06000 and -06001). The framebuffer may be null
   when it is not known yet (VUID-VkCommandBufferBeginInfo-flags-00055); a known one may help a driver (the header).
2. **The queries are Lesson 61's.** [Lesson 61](lesson:61#step-7)'s `MakeInheritanceInfo`, given the queries and no
   rendering structure (`nullptr`), returns the inheritance for the queries with its `pNext` null and its render pass
   fields empty. Set the three render pass fields on what it returns.
3. **`RENDER_PASS_CONTINUE`, always.** A secondary executed inside a render pass must have been begun with it
   (VUID-vkCmdExecuteCommands-pCommandBuffers-00096). Lesson 61's `BeginSecondary` added it only when it was given a
   rendering; this one always runs inside a render pass, so it always adds it, on top of the caller's usage.
4. **No render pass is a bug, not a request.** Begun with `RENDER_PASS_CONTINUE` and no render pass, Vulkan wants a
   `VkCommandBufferInheritanceRenderingInfo` instead (VUID-VkCommandBufferBeginInfo-flags-06002): that is Lesson 61's
   overload's job. So a null render pass here is the caller's mistake: `AssertionFailed`
   ([Lesson 05](lesson:5#step-18)) reports it, and the buffer is not begun.
5. **Begin.** `CommandBuffer::Begin` ([Lesson 59](lesson:59#step-16)) takes the usage and the address of the
   inheritance, begins the buffer and returns success or the error; return what it returns. The inheritance can live
   on the stack: Vulkan reads it during the call.
6. **A secondary is recorded early, and run later.** It may be recorded on another thread, frames before the primary
   that runs it. What it was told then must match where it runs. Vulkan states each part as a rule of
   `vkCmdExecuteCommands`, and the layer reports a break only when the primary records it. The check says it before,
   as [Lesson 61](lesson:61#step-9)'s `ValidateSecondaryInRendering` does for dynamic rendering.
7. **What must match, in order.**
   - A render pass at all. A secondary begun with none was begun for dynamic rendering, or for work outside any: it
     cannot run inside a render pass (`VUID-vkCmdExecuteCommands-pBeginInfo-06020`). Nothing else can be compared, so
     the check stops there.
   - The same render pass. Vulkan accepts any render pass compatible with the primary's (06020 again). Two handles say
     nothing of how their render passes were made, so the check accepts only the primary's own.
   - A subpass the render pass has: below its count (`VUID-VkCommandBufferBeginInfo-flags-06001`). The count is the
     primary's render pass's; for another render pass, the subpass is compared with that count all the same. A
     subpass that is not there cannot be compared with the primary's, so the check stops there too.
   - The primary's subpass: a secondary runs in exactly the subpass it was begun for
     (`VUID-vkCmdExecuteCommands-pCommandBuffers-06019`).
   - The framebuffer, when the secondary was told one: it must be the primary's
     (`VUID-vkCmdExecuteCommands-pCommandBuffers-00099`). A null one was not known, and is always allowed (idea 1).

@figure secondary

@plan
1. In your `Secondary.cpp` (Lesson 61), after Lesson 61's functions, `MakeInheritanceInfo` for a render pass: take
   what Lesson 61's `MakeInheritanceInfo` gives for the queries and `nullptr`; set its `renderPass`, `subpass` and
   `framebuffer` to the ones given; return it.
2. `BeginSecondary` for a render pass: if the given render pass is `VK_NULL_HANDLE`, call `AssertionFailed` with the
   condition `"a render pass to inherit"` and a sentence saying what happened, and return an
   `ErrorCode::InvalidArgument` error with that sentence, without beginning the buffer.
3. Otherwise, make the inheritance with the function of 1, and return what the buffer's `Begin()` gives for the usage
   given with `VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT` added, and the inheritance's address.
4. `ValidateSecondaryInRenderPass`: start an empty list of messages. If the secondary's render pass is
   `VK_NULL_HANDLE`, add the message for no render pass, and return the list.
5. If its render pass is not the primary's, add the message for another render pass.
6. If its subpass is not below the count, add the message for a subpass past the last, and return the list.
7. If its subpass is not the primary's, add the message for another subpass.
8. If its framebuffer is not `VK_NULL_HANDLE` and not the primary's, add the message for another framebuffer. Return
   the list.

@rules
the inheritance is what Lesson 61's `MakeInheritanceInfo` gives for the queries, with no `pNext`, then `renderPass`, `subpass` and `framebuffer` from `pass` | the header. The test makes one for a render pass with no queries and checks its `renderPass`, and that its `pNext` is null. Its subpass is 0 and its framebuffer null, as the defaults: those halves are checked only by reading them.
a null render pass: `AssertionFailed("a render pass to inherit", ...)`, an `InvalidArgument` error, and the buffer not begun | the header's "What must hold". The test begins a secondary with an empty `InheritedRenderPass`, expects exactly one assertion with that condition, and a result with no value.
begun with the usage given and `VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT` | the header; VUID-vkCmdExecuteCommands-pCommandBuffers-00096. The test begins a secondary for the render pass, clears its attachment to red in it, executes it inside the render pass, reads the red back, and expects nothing from the layer. It uses the default usage, so "the usage given" is checked only by reading it.
no render pass: exactly "the secondary was begun for no render pass: it cannot run inside one (VUID-vkCmdExecuteCommands-pBeginInfo-06020)", and nothing after it | the header: "then stop". The test gives no render pass, a subpass of 7 and another framebuffer, and expects that one message only.
another render pass: "the secondary was begun for another render pass than the primary's, which the check cannot show to be compatible (VUID-vkCmdExecuteCommands-pBeginInfo-06020)" | the header. The test expects it alone for a render pass that differs, and first of three when the subpass and the framebuffer differ too.
a subpass not below the count: "the secondary was begun for subpass S of a render pass of N (VUID-VkCommandBufferBeginInfo-flags-06001)", S and N as numbers, then nothing more | the header: "then stop". The test asks for subpass 2 of a render pass of 2: that one message. With another render pass and another framebuffer too: the render pass's message, then this one, and not the framebuffer's.
another subpass: "the secondary was begun for subpass S, and runs in subpass P (VUID-vkCmdExecuteCommands-pCommandBuffers-06019)" | the header. The test: begun for 0, run in 1.
another framebuffer, not null: "the secondary was begun for another framebuffer than the primary's (VUID-vkCmdExecuteCommands-pCommandBuffers-00099)"; a null one is no message | the header; idea 1. The test expects the message for another framebuffer, and none for a null one.
the messages in that order, and none for a secondary that fits | the header's "In this order". The test compares whole lists.
begun with the inheritance of `MakeInheritanceInfo` for the queries and `pass` | the header: "The inheritance is MakeInheritanceInfo(queries, pass)". Without the render pass in it, `RENDER_PASS_CONTINUE` needs a rendering structure (VUID-VkCommandBufferBeginInfo-flags-06002). The same test (`renders/mutations.out`, "14 begun with Lesson 61's inheritance").

@checks The check's test needs no GPU: its handles are made-up numbers, and nothing is given to Vulkan.

@hint
`MakeInheritanceInfo(queries, nullptr)` calls Lesson 61's overload: `nullptr` picks the one whose second parameter is
a pointer. `AssertionFailed` takes the condition and a message, logs them, and calls the assertion handler: with none
set the program stops there, and with one that returns, as the test's does, it carries on. So the `return` of an
`Error{ErrorCode::InvalidArgument, ...}` after it is still needed. `Secondary.cpp` already names `FRG::Core` from Lesson 61, for
`Result`, `Error` and `AssertionFailed`. The check's messages put numbers in with `std::to_string`.

@pseudo
MakeInheritanceInfo(queries, pass):
    info = MakeInheritanceInfo(queries, nullptr)     (Lesson 61's)
    info.renderPass  = pass.renderPass
    info.subpass     = pass.subpass
    info.framebuffer = pass.framebuffer
    return info

BeginSecondary(cb, pass, queries, usage):
    if pass.renderPass is null:
        AssertionFailed("a render pass to inherit", what happened)
        return Error(InvalidArgument, what happened)
    inheritance = MakeInheritanceInfo(queries, pass)
    return cb.Begin(usage | RENDER_PASS_CONTINUE, &inheritance)

ValidateSecondaryInRenderPass(primary, subpassCount, secondary):
    problems = empty
    if secondary.renderPass is null:
        add "...begun for no render pass..."; return problems
    if secondary.renderPass != primary.renderPass:
        add "...another render pass than the primary's..."
    if secondary.subpass >= subpassCount:
        add "...subpass S of a render pass of N..."; return problems
    if secondary.subpass != primary.subpass:
        add "...subpass S, and runs in subpass P..."
    if secondary.framebuffer is not null and != primary.framebuffer:
        add "...another framebuffer than the primary's..."
    return problems

@mine

@seen Twenty-one: a secondary recorded for the render pass's subpass clears it to red inside the render pass; the null
render pass is refused with one assertion; and each way a secondary does not fit its subpass is named.

## Step 15 · Framebuffers for the app's targets {quick} `Core::Result<std::vector<FrameGraph::Framebuffer>> MakeTargetFramebuffers(const FrameGraph::RenderPass& pass, std::span<const VkImageView> others = {}) const;`

@job
An app on the Framework module ([Lesson 37](lesson:37)) draws each frame into one of its targets: the offscreen image,
or, with a window, one of the swapchain's images. An app that draws with a render pass needs a framebuffer for each.
`App::MakeTargetFramebuffers` makes them: one for each target image, in `TargetImages()` order, the target's view as
attachment 0 and then `others` (a depth image's view, say), all the target's size. A failure returns
`Framebuffer::Create`'s error.

@idea
1. **A framebuffer names the images.** A render pass says what each attachment is; a framebuffer (Step 11) gives the
   image views. A frame draws into whichever target the framework gave it, so each target needs a framebuffer of its
   own.
2. **One for each target, in order.** `TargetImages()` ([Lesson 37](lesson:37#step-13)) lists them: the one offscreen
   image, or each image of the swapchain. A frame's target has an `Index()` into that list, so a list of framebuffers
   in the same order lets a frame pick its own by the same index.
3. **The target is attachment 0.** The framework decides where the target goes: first, then the app's own views, in
   the order given. The app's render pass must agree: its attachment 0 has the target's format, `TargetFormat()`, and
   leaves the target in the layout the frame must leave it in, the target's `FinalLayout()`.
4. **The target's size.** Each framebuffer is its target's `Extent()`, the size the framework made it (asked for with
   `--width` and `--height`). The window cannot be resized, so the framebuffers, like the targets, last as long as
   the app (the header).
5. **Failing as Create fails.** `Framebuffer::Create` (Step 11) gives the framebuffer, or an error it has already
   logged: return that error as it is.

@figure targets

@plan
1. In your `App.cpp` (Lesson 37), inside `FRG::Framework`. `App.hpp` already includes `RenderPass.hpp`, so the names of
   `FRG::FrameGraph` need only a using-namespace line for that module above the namespace, or to be written in full.
2. In `MakeTargetFramebuffers`, start an empty list of framebuffers.
3. For each target image in `TargetImages()`: a list of views holding the target's `View()`, then every view of the
   others given, in order.
4. Make a framebuffer of them with `Framebuffer::Create`: the app's `Device()`, the render pass, those views, the
   target's `Extent()`. If it fails, return its error as it is.
5. Otherwise move the framebuffer into the list. After every target, return the list.

@rules
one framebuffer for each target image, in `TargetImages()` order | the header: "Frame k draws into TargetImages()[frame.Target().Index()]: begin the render pass on that framebuffer". The test runs an app that clears its target to magenta through a render pass on these framebuffers, three frames, offscreen and on `VK_EXT_headless_surface` (a swapchain's images), and reads the captured third frame back. Offscreen there is one target, and it checks that one framebuffer was made; on the swapchain it checks only that there is at least one. So a framebuffer for the first target alone passes it (`renders/mutations.out`, "15 only the first target's framebuffer (passes)"): "one for each" is checked only by reading it.
the views: the target's view first, then `others`, in order | the header: "the target's view is attachment 0, then others". The test gives no others, so the order is checked only by reading it (`renders/mutations.out`, "15 the others before the target (passes)").
each framebuffer of the render pass given, the size of its target | the header: "all the target's size". The frame renders over its target's whole area, which must fit in the framebuffer (VUID-VkRenderPassBeginInfo-pNext-02852 and -02853); a run with a validation error fails (Lesson 37). The same test (`renders/mutations.out`, "15 framebuffers half the target's size").

@checks The test needs a GPU. It runs the app twice: offscreen, and on `VK_EXT_headless_surface`, which the course's
GPU offers (`vulkaninfo` lists it). On a Vulkan without that extension, the test skips the second run (it looks for the
extension first); that case could not be tried here, and no window was opened: this machine has no display.

@hint
`TargetImages()` gives a `std::span` of `TargetImage`, each with `View()` and `Extent()`. A `std::vector` of views
starts with the target's, and `insert` at its end adds the others. `Framebuffer` can be moved, not copied: move the
value out of the result into the list.

@pseudo
MakeTargetFramebuffers(pass, others):
    framebuffers = empty
    for each target in TargetImages():
        views = [ target.View() ] + others
        made = Framebuffer::Create(Device(), pass, views,
                                   target.Extent())
        if made failed: return made's error     (Create logged it)
        move made's value into framebuffers
    return framebuffers

@mine

@seen Twenty-two: the app's render pass clears the captured frame's target, offscreen and on the swapchain of the
headless surface.

# Run the tests

## Step 16 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 67)
TestEngine.bat 67
REM this lesson and every one before it
TestEngine.bat 67 upto
```

@tests
UseIn says what a subpass does with an attachment | each use
A colour attachment read as input later gets a dependency by region | Step 2's dependency
A stored attachment gets a dependency to what comes after | Step 4's
An attachment not stored needs nothing after the render pass | no false dependency
A store is a write of its own, at the last use | Step 3's store
Subpasses that share nothing need no dependency | no false dependency
Two attachments between the same two subpasses make one dependency | merged
Every earlier use that conflicts gets a dependency of its own | no chain to rely on
The dependencies come in order of source, then destination | sorted
An attachment index past the end is reported | the range
A depth reference must be to a depth format, and colour to a colour one | the aspect
An input read with no dependency from its writer is reported | layer 1.3.275's words
A dependency that waits at the wrong stage is reported | 03088, 03089
A dependency backwards, and a feedback loop, are reported | 03084
The create info points at storage, with each reference's layout from its use | the pointers
RenderPass::Create refuses a description that is not valid | before Vulkan
A render pass of two subpasses runs, and the layer says nothing | on the GPU
BeginRenderPass, NextSubpass and EndRenderPass run a render pass | the three calls, on the GPU
A pipeline made for a render pass draws inside its subpass | the create info's pass and subpass
A secondary runs inside the render pass it inherits | RENDER_PASS_CONTINUE, and the assertion
ValidateSecondaryInRenderPass names each way a secondary does not fit the subpass it runs in | the check, message by message
MakeTargetFramebuffers gives one framebuffer for each of the app's targets | offscreen and on a swapchain

**Done when** all 22 pass, and `TestEngine.bat 67 upto` passes too. Six need a GPU; on a machine without one they are
skipped, and say so.

`renders/mutations.py` makes 78 small changes to the reference code of this lesson, one at a time, and runs these 21
tests, and TestCraft's 4, on each: 25 in all. `renders/mutations.out` names the tests that catch each one. The tests
catch 69 of them. The other 9, whose names end in "(passes)", pass: each breaks a rule that the page above says is
checked only by reading it. Those runs came before `ValidateSecondaryInRenderPass` (Step 14, added 26 November): its
test is not in them.

@box At work
Render passes matter most on GPUs that render in tiles, which include most phone GPUs: there, a G-buffer that the
next subpass's lighting reads can stay in the tile. Desktop engines more often use dynamic rendering, as this
course does, and Vulkan has added a way for dynamic rendering to read the pixel's own value too
(`VK_KHR_dynamic_rendering_local_read`, which the course's GPU lists: `renders/make.out`, case 12). Either
way, the dependency is the part worth deriving rather than writing: Step 2's render pass drew the right picture
without it, so a picture cannot show that a dependency is missing.
@end

# Where this shows up next

- [Lesson 68](lesson:68) is a barrier in full: what each of its four masks promises, and which stages there are to
  name. Then two apps of yours, with a barrier of yours between every two of their steps.
