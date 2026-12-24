lesson: 67
title: Render passes and subpasses
emoji: 🎞️
kind: Engine
time: about three hours: ten minutes of warm-up, forty of reading with measurements, then nine steps, each checked.
shape: 4

# Warm-up

One fixit from Lesson 66, about ten minutes. A colleague's shadow map is copied out with the right value and five
errors from the layer: before you open a hint, say which row of Lesson 66's table a shadow map's rendering belongs to.

@fixit 66a

# Before you start

@outcome
The other way Vulkan describes a rendering: a render pass object, declared before anything is recorded, with its
attachments, its subpasses and the dependencies between them. A second subpass can read what the first wrote at the
same pixel, and Vulkan must be told when it may. Measured first on this machine: a render pass of two subpasses, right
and with each likely mistake. Then you derive its dependencies, check a description, make the objects, and add the
four tools that use a render pass. Your FRG gains `RenderPass.cpp` and additions to three of your files; 22 tests, 6
of which need a GPU.

**Time:** about three hours. Ten minutes of warm-up, forty of reading with measurements, then nine steps, each
checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A rendering described in advance {background}

Since Lesson 21 the course has used dynamic rendering: `vkCmdBeginRendering` ([Lesson 45](lesson:45#step-5)) names
the attachments when it is recorded. A **render pass** object says everything about a rendering in advance. It is
drawn in one or more **subpasses**: phases of drawing, begun in order inside it. It lists:

- its **attachments**: each image's format, its load at the start (`CLEAR`, `LOAD` or `DONT_CARE`), its store at the
  end, and the layouts it arrives and leaves in. `STORE` keeps the contents, `DONT_CARE` does not, `NONE` leaves
  them untouched if the render pass wrote nothing;
- its subpasses: for each, the attachments it writes as colour, its depth attachment, and the ones it reads as
  **input attachments**;
- its **dependencies**: which subpass's work must finish before another's starts, with stages and accesses, as in a
  barrier ([Lesson 66](lesson:66)).

A **framebuffer** gives one image view for each attachment. A pipeline is made for one subpass of one render pass.

A fragment shader reads an input attachment with `subpassLoad`, which takes no coordinates: it reads the fragment's
own pixel, the value an earlier subpass wrote there. A GPU that renders in tiles can keep that pixel in fast tile
memory between subpasses, so it need not go out to the image and back. This machine's GPU renders on the CPU, so
nothing here measures that.

The render pass measured below: subpass 0 draws attachment A; subpass 1 reads A as an input attachment and writes B,
A's colour with red and blue swapped.

@figure structure

## Step 2 · Measured: the dependency between two subpasses {background}

`renders/measure67.cpp` draws a full-screen triangle in each subpass, A as (51, 102, 153), then copies pixel (8, 8) of
A and B out. `renders/make.py` builds and runs it: `renders/make.out` is what it printed, `renders/words.out` the
layer's words. It ran on lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, a GPU that runs on the CPU, under validation
layer 1.4.357 with its synchronization checks on, and with the setting the framework adds for what a shader reads
([Lesson 37](lesson:37#step-14)). Its messenger answers `VK_FALSE`: it keeps what the layer says and lets every call
through. Case 1 has a dependency from subpass 0 to 1 and one from subpass 1 to the copy; case 2 has no dependency from
0 to 1; case 3 has it without `BY_REGION`:

@terminal renders/make.out 1-15

With the dependency, B is A swapped and the layer says nothing. Without it, layer 1.4.357 reports three hazards
([Lesson 26](lesson:26#step-2)'s synchronization validation). Each name gives the later access first:
`READ-AFTER-WRITE` is a read of what an earlier write wrote, with nothing ordering the two well enough, and
`WRITE-AFTER-WRITE` the same for two writes. `RACING` in place of `AFTER` means no dependency joins the two
subpasses, so the layer counts them as able to run at the same time. Two hazards are against subpass 0's write of A:
subpass 1's change of A's layout at `vkCmdNextSubpass2`, and A's store at `vkCmdEndRenderPass2`. The third is subpass
1's read of A in the fragment shader. The picture was right anyway; nothing here shows whether subpass 0 had finished
before subpass 1 read A. Another GPU may read A before it is drawn. So a picture cannot show that a dependency is
missing, and layer 1.4.357 does not name it either. Step 9's check names it before anything is recorded.

`BY_REGION` lets each pixel of subpass 1 wait only for the same pixel of subpass 0. An input attachment is read at its
own pixel, so that is enough. Without the flag (case 3) every pixel waits for all of subpass 0: right, but more waiting
than needed.

## Step 3 · Measured: where the read happens, and the store {background}

Case 4: the dependency waits at `COLOR_ATTACHMENT_OUTPUT` instead of `FRAGMENT_SHADER`:

@terminal renders/make.out 16-20

VUID 03089: "Any access flag included in dstAccessMask must be supported by one of the pipeline stages in
dstStageMask, as specified in the table of supported access types". `INPUT_ATTACHMENT_READ` happens in the fragment
shader. At the colour output stage nothing reads an input attachment, so the read was not waited for at all: the
read-after-write hazard, against A's change of layout at `vkCmdNextSubpass2` (`renders/words.out`).

An attachment is written one last time by its store, at the end of the last subpass that uses it: for A, subpass 1.
Cases 8 to 11 have no draws, so only the clears, the layout changes and the stores run. Case 8 has Step 2's
dependencies. Case 9 adds A's store to what the dependency from 0 to 1 waits for: `COLOR_ATTACHMENT_OUTPUT` and
`COLOR_ATTACHMENT_WRITE`. Cases 10 and 11 repeat both with A's store `DONT_CARE`:

@terminal renders/make.out 36-51

The hazard is A's store against A's change of layout at the start of subpass 1: the dependency ordered that change
before the read, and a store is no read. `DONT_CARE` is a write too. The specification (1.4.357, "Render Pass Store
Operations"): "For attachments with a color format, this uses the access type VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT".
With subpass 1's draw reading A (Step 2, case 1) the layer reported nothing for the same dependency; without the draw,
it does. A dependency that also waits for the store is right in both cases. That is the one this lesson derives.

@details Deeper: `STORE_OP_NONE`, measured
The specification (1.4.357, "Render Pass Store Operations") says `NONE` "specifies the contents within the render
area are not accessed by the store operation as long as no values are written to the attachment during the render
pass. If values are written during the render pass, this behaves identically to VK_ATTACHMENT_STORE_OP_DONT_CARE and
with matching access semantics."
Subpass 0 draws A, so a `NONE` store of A is a write. Cases 12 to 14, 16 and 17 draw in subpass 0, or in both; case
15 draws nowhere:

@terminal renders/make.out 52-75

{os|Case 12 (`STORE`) is the write-after-write hazard; case 13, the same with `NONE`, is not reported. Nor are cases 15
and 16, whose dependency waits for the read alone too, though case 16 draws A in subpass 0. Layer 1.4.357 reported the
store when it was `STORE` (case 12) or `DONT_CARE` (case 10), and never when it was `NONE`: it did not count a `NONE`
store as a write in these runs. So for `NONE` this lesson's rule rests on the specification alone.|Case 12 (`STORE`) is the write-after-write hazard, and so is case 13, the same with `NONE`. Case 14, which also waits
for the store, is not reported. Case 15 is: no subpass draws A there, but its load, `CLEAR`, writes it. Case 16 waits
for the read alone too and is not reported: as in Step 2's case 1, subpass 1's draw reads A. So layer 1.4.370 counts a
`NONE` store as a write when the render pass wrote the attachment, as this lesson's rule does. (Layer 1.4.357, in the
Windows recording, reported neither case 13 nor case 15.)} Case 17 is the
dependency Step 8 derives, with both draws: nothing reported, and B is A swapped.
@end

## Step 4 · Measured: after the render pass, and its subpasses {background}

Case 5 has no dependency from subpass 1 to the copy; case 6 binds subpass 0's pipeline in subpass 1; case 7 ends the
render pass after subpass 0:

@terminal renders/make.out 21-35

Case 5: the copy reads A and B, each "previously written during an image layout transition initiated by
vkCmdEndRenderPass2" (`renders/words.out`): two read-after-write hazards. A dependency to `VK_SUBPASS_EXTERNAL`, the
copy's stage and access as its destination, orders them: Lesson 66's `StageAccessFor(Usage::TransferSource)`.

Case 6: a pipeline belongs to one subpass. VUID 02685: "The subpass index of the current render pass must be equal to
the subpass member of the VkGraphicsPipelineCreateInfo structure specified when creating the VkPipeline bound to
VK_PIPELINE_BIND_POINT_GRAPHICS". The messenger let the draw through, and B is A's colour: subpass 0's shader ran.
That shader reads no input, so, as with no draws in Step 3, nothing orders A's store after A's change of layout.

Case 7: a render pass must run every subpass. VUID 03103: "The current subpass index must be equal to the number of
subpasses in the render pass minus one". B's subpass never ran, so B was never even cleared: (0, 0, 0) here and in
`renders/make.run2.out`, (112, 194, 98) in `renders/make.run3.out`, the same program run again.

## Step 5 · Dependencies, worked out {background}

A render pass's dependencies follow from what its subpasses do with each attachment, as a graph's edges followed from
its passes in Lesson 65, so the framework derives them:

- For each attachment, its uses in subpass order. Between each use and every earlier one, when either writes (colour
  and depth write; input only reads): a dependency from the earlier subpass to the later, by region. Every earlier
  one, as Lesson 65's `DependenciesOf`: then no subpass relies on two dependencies lining up into a chain.
- Its source: the earlier use's stage, and of its access only the writes, as in Lesson 66. Its destination: the later
  use's stage and access.
- The last use includes the store (Step 3): `COLOR_ATTACHMENT_OUTPUT` and `COLOR_ATTACHMENT_WRITE` for a colour
  format, `LATE_FRAGMENT_TESTS` and `DEPTH_STENCIL_ATTACHMENT_WRITE` for depth. `STORE` and `DONT_CARE` always write;
  `NONE` writes when the render pass wrote the attachment: a subpass drew it, or its load was `CLEAR` or `DONT_CARE`.
- A `STORE`d attachment also gets a dependency from its last subpass to `VK_SUBPASS_EXTERNAL`, its destination Lesson
  66's row for what comes next (Step 4). Not by region: what comes next is not a subpass.
- Two dependencies between the same two subpasses become one, their masks together.
- None into the render pass from `VK_SUBPASS_EXTERNAL`: here every attachment starts in `UNDEFINED`, and nothing before
  the render pass touches it. An attachment loaded with `LOAD` after other work would need one; the framework does not
  derive it.

@figure derive

A load is looked at for one thing only: whether a `NONE` store writes (Step 8). The specification gives a `CLEAR` or
`DONT_CARE` load a write access, but does not say whether that counts as writing the attachment during the render
pass. The rule takes the cautious reading, that it does: one wait more. {os|No run here shows a difference, since layer
1.4.357 reported no `NONE` store at all (Step 3).|Layer 1.4.370 reads it so too: in Step 3's case 15 only
a `CLEAR` load wrote A, and the layer reported its `NONE` store.} An attachment first used as input with a `CLEAR` load is the rules'
limit: no dependency names that clear as its source. No render pass here has one.

The check of a description comes from the same measurements: an input read with no dependency from its writer (Step
2), an access its stages cannot do (Step 3), and the plain mistakes. A depth format read as input is allowed: deferred
lighting reads depth that way.

# Part 2 · Where the code goes

## Step 6 · One new file, and three of yours {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/FrameGraph/RenderPass.cpp` (new) | `UseIn`, `DeriveDependencies`, `ValidateRenderPass`, `MakeRenderPassCreateInfo`, `RenderPass`, `Framebuffer`, `BeginRenderPass`, `NextSubpass`, `EndRenderPass` | 7 to 12 |
| `frg/src/Pipelines/GraphicsPipelineBuilder.cpp` (yours, Lesson 21) | `SetRenderPass`, and three lines in `AssembleGraphicsPipeline` | 13 |
| `frg/src/Commands/Secondary.cpp` (yours, Lesson 61) | `MakeInheritanceInfo` and `BeginSecondary` for a render pass, and `ValidateSecondaryInRenderPass` | 14 |
| `frg/src/Framework/App.cpp` (yours, Lesson 37) | `App::MakeTargetFramebuffers` | 15 |

`RenderPass.hpp` is given: `AttachmentDesc`, `SubpassDesc`, `DependencyDesc`, `RenderPassDesc`, `AttachmentUse` and
`RenderPassStorage`. So are the additions to `Secondary.hpp`, `GraphicsPipelineBuilder.hpp` and `App.hpp`.
`RenderPass.cpp` starts as every file in `frg/src` does (`frg/src/README.md`): its module's `Pch.hpp`, its headers, a
`using namespace` line for `FRG::Core`, `FRG::Devices` and `FRG::Resources`, then its definitions inside
`namespace FRG::FrameGraph`. Run `TestEngine.bat 67` from the `frg` folder before writing anything. All 22 tests wait,
each for the first function it needs:

@terminal sim/step-0.txt 4-51

# Part 3 · Build it

## Step 7 · What a subpass does with an attachment {quick sim=7} `AttachmentUse UseIn(const SubpassDesc& subpass, uint32_t attachment) noexcept;`

Every rule of Step 5 is said per use, so each pair of a subpass and an attachment needs one answer. `AttachmentUse`,
in the header, holds one: `Colour`, `Input`, `Depth` or `None`. A subpass names attachments in three places: its
`colour` list, its `input` list, and `depth`, a `std::optional<uint32_t>` that most subpasses leave empty. The test's
subpass:

```
SubpassDesc s;
s.colour = {2u};
s.input = {0u};
s.depth = 3u;
AttachmentUse a = UseIn(s, 2u);   // Colour
AttachmentUse b = UseIn(s, 0u);   // Input
AttachmentUse c = UseIn(s, 3u);   // Depth
AttachmentUse n = UseIn(s, 1u);   // None: the subpass names attachment 1 nowhere
```

**The contract.** `Colour` if the attachment is in `colour`, else `Input` if in `input`, else `Depth` if `depth`
holds it, else `None`. Colour first: two lists naming one attachment is Step 9's mistake, and the writer matters most.

Further cases, this page's own:

| Subpass | Call | Result |
|---|---|---|
| `colour = {0}`, `input = {0}` | `UseIn(s, 0u)` | `Colour` |
| `colour = {1}`, `depth` empty | `UseIn(s, 0u)` | `None` |

@byhand
Q: A version that looks through `input` before `colour`. The first further case?
A: `Input`. No test puts one attachment in two lists of a subpass: checked only by reading (`renders/mutations.out`,
"07 input looked for before colour (passes)").

**Also required.** The file's log category, `FRG_LOG_CATEGORY_FILE(RenderPass)` ([Lesson 05](lesson:5)), once at the
top of `namespace FRG::FrameGraph`: Step 11 logs under it.

**Write** `UseIn`, the first function of the new `RenderPass.cpp`.

@details Need a reminder? `std::optional`
`std::optional<uint32_t> d;` is empty, and `d = 3u;` gives it a value. `if (d)` asks whether it holds one; `*d` reads
it. Reading `*d` while `d` is empty is undefined behaviour, so ask first.
@end

@nudge
Three places, in a fixed order, and the first that names the attachment answers. Which of the three needs a question
before you compare?

@mine

@seen One test passes, `UseIn`'s own. Of the twenty-one waiting, sixteen wait for `DeriveDependencies`, three for
`ValidateRenderPass`, one for `RenderPass::Create` and one for `ValidateSecondaryInRenderPass`.

## Step 8 · The dependencies {think sim=8} `std::vector<DependencyDesc> DeriveDependencies(const RenderPassDesc& desc, Usage after);`

Step 5's rules as code. `after` is what comes after the render pass, one of Lesson 66's `Usage` values: what the
stored attachments must be ready for. Each use waits with a stage and an access, and either writes or only reads:

| Use | Stage | Access | Writes |
|---|---|---|---|
| `Colour` | `COLOR_ATTACHMENT_OUTPUT` | `COLOR_ATTACHMENT_READ`, `COLOR_ATTACHMENT_WRITE` | yes |
| `Input` | `FRAGMENT_SHADER` | `INPUT_ATTACHMENT_READ` | no |
| `Depth` | `EARLY_FRAGMENT_TESTS`, `LATE_FRAGMENT_TESTS` | `DEPTH_STENCIL_ATTACHMENT_READ`, `_WRITE` | yes |

The render pass Steps 2 to 4 measured, as a description:

```
AttachmentDesc colour;                                        // load CLEAR, store STORE, from UNDEFINED: the defaults
colour.format = VK_FORMAT_R8G8B8A8_UNORM;
colour.finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;    // ready for the copy after the render pass
RenderPassDesc d;
d.attachments = {colour, colour};                             // A is attachment 0, B is 1
SubpassDesc first, second;
first.colour = {0u};                                          // subpass 0 draws A
second.input = {0u};                                          // subpass 1 reads A at its pixel ...
second.colour = {1u};                                         // ... and draws B
d.subpasses = {first, second};
std::vector<DependencyDesc> deps = DeriveDependencies(d, Usage::TransferSource);
    // deps.size(): 2
    // deps[0]: 0 to 1, by region. Source: COLOR_ATTACHMENT_OUTPUT, COLOR_ATTACHMENT_WRITE. Destination:
    //          FRAGMENT_SHADER | COLOR_ATTACHMENT_OUTPUT, INPUT_ATTACHMENT_READ | COLOR_ATTACHMENT_WRITE
    // deps[1]: 1 to VK_SUBPASS_EXTERNAL, not by region. Source: COLOR_ATTACHMENT_OUTPUT | FRAGMENT_SHADER,
    //          COLOR_ATTACHMENT_WRITE. Destination: COPY, TRANSFER_READ
```

`deps[0]`'s destination holds A's store, since subpass 1 is A's last use. `deps[1]` merges the dependencies of A and B
to the copy: B's last use is subpass 1 too.

**The contract.** Step 5's dependencies: between conflicting uses by region, and from a stored attachment's last use
to `VK_SUBPASS_EXTERNAL` with `StageAccessFor(after)`. One for each pair of subpasses, sorted by `src`, then `dst`.

Further cases, from the tests unless marked:

| Render pass | Dependencies |
|---|---|
| A drawn by subpasses 0 and 1, read as input by 2; stores `DONT_CARE` | 0 to 1 (destination `COLOR_ATTACHMENT_OUTPUT`, colour read and write), 1 to 2, 0 to 2 |
| Step 8's, both stores `DONT_CARE` | 0 to 1 only, its destination as above: the `DONT_CARE` store still writes |
| Step 8's, A loaded with `LOAD`, its store `NONE` | 0 to 1 as above: subpass 0 drew A, so the store writes |
| `D32_SFLOAT` drawn as depth by 0, read as input by 1, stored | 0 to 1: source both test stages, `DEPTH_STENCIL_ATTACHMENT_WRITE`; destination `FRAGMENT_SHADER` and `LATE_FRAGMENT_TESTS`, `INPUT_ATTACHMENT_READ` and `DEPTH_STENCIL_ATTACHMENT_WRITE`. 1 to external: source `FRAGMENT_SHADER` and `LATE_FRAGMENT_TESTS`, `DEPTH_STENCIL_ATTACHMENT_WRITE` |
| the same, depth loaded with `LOAD`, its store `NONE` | 0 to 1 still with `DEPTH_STENCIL_ATTACHMENT_WRITE` |
| subpasses that share nothing, and a stored attachment no subpass uses | none |
| colour and depth drawn by 0, both read as input by 1 | one, by region, both attachments' bits in its source and destination |
| A drawn by 0, read by 1 and 2, its store `NONE` | 0 to 1, 0 to 2, and 1 to 2: source access empty, destination `INPUT_ATTACHMENT_READ` and `COLOR_ATTACHMENT_WRITE` |
| the same, A drawn by nobody and loaded with `LOAD` | no 1 to 2; with a `CLEAR` or `DONT_CARE` load, there is one: the cautious reading of Step 5 |
| attachment 0 drawn by 1, read by 2; attachment 1 drawn by 0, read by 1 | 0 to 1 first, then 1 to 2, though 1 to 2 is found first |
| Step 8's, `after` = `Usage::Present` (this page's check) | 1 to external's destination is `StageAccessFor(Usage::Present)`'s row |

@byhand
Q: A version that keeps the earlier use's reads in the source access. `deps[0]`'s source access?
A: `COLOR_ATTACHMENT_READ | COLOR_ATTACHMENT_WRITE`. The tests expect the write alone.
Q: A version that never adds the store at the last use. `deps[0]`'s destination?
A: `FRAGMENT_SHADER` and `INPUT_ATTACHMENT_READ` alone: Step 3's write-after-write hazard, which the tests catch.
Q: A version where a `NONE` store never writes. The third further case?
A: The destination of 0 to 1 is `INPUT_ATTACHMENT_READ` alone. The test expects `COLOR_ATTACHMENT_WRITE` too.
Q: A version that adds the store's masks at every use. A read by 1 and 2, store `NONE`: 1 to 2's source access?
A: `COLOR_ATTACHMENT_WRITE`, where the test expects none: the store happens only at subpass 2.
Q: A version without the sort. The tenth further case?
A: 1 to 2 first, then 0 to 1. The test expects 0 to 1 first.

**Also required.** Merged pairs are by region only when both were. Here a pair between subpasses is always by region
and one to external never, so this is checked only by reading.

**Write** `DeriveDependencies`. `AspectFromFormat` ([Lesson 26](lesson:26#step-12)) tells a depth format by its depth
aspect; `StageAccessFor` and `kWriteAccesses` are [Lesson 66](lesson:66#step-7)'s, in `RenderGraph.hpp`.

@details Need a reminder? `std::stable_sort` with a comparison
`std::stable_sort(v.begin(), v.end(), less)` sorts `v` by `less(x, y)`, true when `x` goes first; equal elements keep
their order. `[](const T& x, const T& y) { return x.key < y.key; }` is such a function, written in place.
@end

@nudge
For one attachment, which subpass is its last use, and is it stored? Answer those before the pairs of uses.

@nudge
`VK_SUBPASS_EXTERNAL` is the largest `uint32_t`. Where does it land when the list is sorted by destination?

@nudge
A lambda that gives "this use's masks, with the store's added at the last use" saves writing that rule twice.

@mine

@seen Nine: `UseIn`'s test, and the eight that need only the derived list.

## Step 9 · The checks {think sim=9} `std::vector<std::string> ValidateRenderPass(const RenderPassDesc& desc);`

Every mistake in a description, one message each, before Vulkan sees it; an empty list means none. In the header's
order:

1. Each colour, input and depth index against the number of attachments; then the format against the use: a depth
   reference needs a format with a depth aspect, a colour reference one without. An input may be either.
2. An attachment both colour and input in one subpass: a feedback loop, which this engine does not support.
3. Each dependency that runs backwards (VUID 03084), or has an access its stages cannot do (03088 for the source,
   03089 for the destination). An input read needs `FRAGMENT_SHADER`, a colour access `COLOR_ATTACHMENT_OUTPUT`, a
   depth access a fragment test stage; `ALL_GRAPHICS` or `ALL_COMMANDS` can do all of them.
4. Each input read and its writer, the latest earlier subpass that draws the attachment as colour or depth. Some
   dependency from the writer to the reader must have `FRAGMENT_SHADER` (or `ALL_GRAPHICS`, `ALL_COMMANDS`) in its
   destination stage and `INPUT_ATTACHMENT_READ` (or `MEMORY_READ`) in its destination access.

The last message ends in the words older validation layers, of Vulkan 1.3, used for a missing dependency; layer
1.4.357 no longer reports one. `d` is Step 8's description before its dependencies:

```
std::vector<std::string> m = ValidateRenderPass(d);
    // m: one message, "subpass 1 reads attachment 0, which subpass 0 wrote: A dependency between subpasses
    //    0 and 1 must exist but one is not specified"
d.dependencies = DeriveDependencies(d, Usage::TransferSource);
m = ValidateRenderPass(d);                                                   // m: empty
d.dependencies[0].dstStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;   // Step 3's case 4
m = ValidateRenderPass(d);
    // m: "dependency 0: a destination access its stages cannot do
    //    (VUID-VkSubpassDependency2-dstAccessMask-03089)", then the missing dependency's message again
```

**The contract.** One message for each mistake of the four kinds, in that order, in the header's words. A
description with none gives an empty list.

Further cases, from the tests:

| Description (Step 8's, changed) | A message holds |
|---|---|
| subpass 1 draws attachment 5 | "subpass 1: colour attachment 5: there are only 2 attachments" |
| subpass 0's depth is attachment 1, a colour format | "subpass 0: depth attachment 1 has a format with no depth aspect" |
| attachment 1 made `D32_SFLOAT`, drawn as colour | "subpass 1: colour attachment 1 has a depth format" |
| depth drawn by 0, read as input by 1, derived dependencies | no message |
| subpass 1 draws attachment 0, which it reads | "subpass 1: attachment 0 is both colour and input: a feedback loop, which this engine does not support" |
| derived, plus one from 1 to 0 | "dependency 2: from subpass 1 to the earlier subpass 0 (VUID-VkSubpassDependency2-srcSubpass-03084)" |
| derived, the first's source stage `FRAGMENT_SHADER` | only "dependency 0: a source access its stages cannot do (VUID-VkSubpassDependency2-srcAccessMask-03088)" |
| derived, the first's destination stage `ALL_GRAPHICS` | no message |
| three subpasses: 0 draws A, 1 draws B, 2 reads A; one dependency, 1 to 2 | "A dependency between subpasses 0 and 2 must exist but one is not specified" |

@byhand
Q: A version whose stage table has no `ALL_GRAPHICS` shortcut. The `ALL_GRAPHICS` case?
A: The 03089 message alone. The read is still covered: the coverage test asks for `ALL_GRAPHICS` itself.
Q: A version that takes the first earlier writer, not the latest. The three-subpass case, with subpass 1 drawing A too?
A: "subpass 2 reads attachment 0, which subpass 0 wrote: A dependency between subpasses 0 and 2 must exist but one is
not specified". The answer gives none: 1 is the writer, and 1 to 2 covers it. No test has two writers before a read:
checked only by reading (`renders/mutations.out`, "09 the first writer, not the latest (passes)").

**Also required.** The order of the four kinds. The tests look for each message anywhere in the list, never at its
place. So the order is checked only by reading ("09 feedback loops reported after the dependencies (passes)").

**Write** `ValidateRenderPass`.

@details Need a reminder? Building a message
`std::to_string(5u)` is `"5"`, and `+` joins a `std::string` with another string or a literal:
`"subpass " + std::to_string(s)` is `"subpass 1"` when `s` is 1. `messages.push_back(text)` adds one to the list.
@end

@nudge
Only an attachment that exists has a format to look up. Which check must come first for each index?

@nudge
For an input read, walk the earlier subpasses and keep the last one that draws the attachment. Then look for one
dependency from it to this subpass whose destination covers the read.

@mine

@seen Fourteen: the five tests of the checks, each looking for its message.

## Step 10 · The create info {think sim=10} `VkRenderPassCreateInfo2 MakeRenderPassCreateInfo(const RenderPassDesc& desc, RenderPassStorage& storage);`

The `VkRenderPassCreateInfo2` that `vkCreateRenderPass2` takes is arrays of structures that point into more arrays.
A subpass description points at its attachment references. A dependency's `pNext` points at a `VkMemoryBarrier2`
that holds its four 64-bit masks. Everything lives in the caller's `storage`, five vectors, emptied first.
Each reference's layout follows from its use: `COLOR_ATTACHMENT_OPTIMAL` for colour, `SHADER_READ_ONLY_OPTIMAL` for
input, `DEPTH_STENCIL_ATTACHMENT_OPTIMAL` for depth. Its aspect is `AspectFromFormat` of its attachment's format. `d`
is Step 8's description with its derived dependencies:

```
RenderPassStorage out;
VkRenderPassCreateInfo2 ci = MakeRenderPassCreateInfo(d, out);
    // ci: 2 attachments, 2 subpasses, 2 dependencies, each array the data() of one of out's vectors
const VkAttachmentReference2& read = ci.pSubpasses[1].pInputAttachments[0];
    // read: attachment 0, layout SHADER_READ_ONLY_OPTIMAL, aspect COLOR
const VkAttachmentReference2& drawn = ci.pSubpasses[1].pColorAttachments[0];
    // drawn: attachment 1, layout COLOR_ATTACHMENT_OPTIMAL
const VkSubpassDependency2& first = ci.pDependencies[0];
    // first: srcSubpass 0, dstSubpass 1, dependencyFlags BY_REGION; its masks in its pNext
const auto* masks = static_cast<const VkMemoryBarrier2*>(first.pNext);
    // masks: sType MEMORY_BARRIER_2, the four masks of Step 8's deps[0]
```

**The contract.** Every attachment, subpass and dependency of `desc`, in order, in `storage`, and a create info
pointing at them. Each pointer into `storage` stays valid as long as `storage` is not changed.

Further cases, from the tests:

| Description | In the create info |
|---|---|
| Step 8's | attachment 0's `finalLayout` `TRANSFER_SRC_OPTIMAL`; dependency 1 to `VK_SUBPASS_EXTERNAL`, flags 0 |
| one subpass drawing attachments 0 and 1 | `colorAttachmentCount` 2, `pColorAttachments[0]` and `[1]` naming 0 and 1, no depth reference |
| subpass 0 draws 0 with depth 1 (`D32_SFLOAT`, loaded with `LOAD`); subpass 1 reads 1 | loads `CLEAR`, `LOAD`; stencil ops `DONT_CARE`; depth reference: 1, `DEPTH_STENCIL_ATTACHMENT_OPTIMAL`, aspect `DEPTH`; the input reads it with aspect `DEPTH`; bind point `GRAPHICS` |

@byhand
Q: A version that sets no `pNext` on a dependency. `masks`?
A: Null: Vulkan would then read the dependency's own 32-bit masks, all zero. The test reads the masks and fails.
Q: A version that never reserves the references. Is subpass 0's `pColorAttachments` still `out.references.data()`?
A: No: the vector grew after the pointer was taken, so the pointer is into freed memory. The test catches it.

**Also required, checked only by reading.**

- The storage emptied first, so a storage filled before holds only this description's entries. No test fills one
  twice ("10 the storage not emptied first (passes)").
- The barriers reserved too. Without it, a dependency's `pNext` can point into freed memory{os|, yet all 22 tests passed on
  this machine|. On Linux the tests do see this one: the create info's test fails, and the next test crashes} (`renders/mutations.out`, "10 no reserve for the barriers").

**Write** `MakeRenderPassCreateInfo`.

@details Need a reminder? A pointer into a `std::vector`
`&v.back()` and `v.data()` point into the vector's memory. A `push_back` past its capacity moves every element to new
memory, and every pointer taken before points at freed memory. `v.reserve(n)` makes room for `n` elements at once.
@end

@nudge
Count every subpass's colour, input and depth references before the first one is pushed. Which vector does that
count go to, and which other vector is pointed into the same way?

@mine

@seen Fifteen: the create info, read back field by field, with no GPU.

## Step 11 · The objects {quick sim=11} `static Core::Result<RenderPass> Create(const Devices::Device& device, const RenderPassDesc& desc);   VkRenderPass Handle() const noexcept;   uint32_t SubpassCount() const noexcept;   static Core::Result<Framebuffer> Create(const Devices::Device& device, const RenderPass& pass, std::span<const VkImageView> views, VkExtent2D extent);   VkFramebuffer Handle() const noexcept;`

`RenderPass` owns one `VkRenderPass`; `Framebuffer` owns one `VkFramebuffer`. Each holds its handle in a
`UniqueHandle` ([Lesson 01](lesson:1)) whose deleter knows the device. The traces of Steps 11 and 12 run on this
machine's GPU, under a messenger that answers `VK_FALSE`, as an app's does: a reported call goes on. `d` is Step 8's
description, before its dependencies; `a` and `b` are two 16 by 16 RGBA8 images:

```
Result<RenderPass> refused = RenderPass::Create(device, d);
    // no value: InvalidArgument, "the render pass is not valid:\n  subpass 1 reads attachment 0, which subpass 0
    // wrote: A dependency between subpasses 0 and 1 must exist but one is not specified"; logged once
d.dependencies = DeriveDependencies(d, Usage::TransferSource);
Result<RenderPass> pass = RenderPass::Create(device, d);              // made; pass->SubpassCount(): 2
const VkImageView views[2]{a.View(), b.View()};                       // A and B: two 16 x 16 RGBA8 images
Result<Framebuffer> framebuffer = Framebuffer::Create(device, *pass, views, VkExtent2D{16u, 16u});
    // made; the layer reports nothing
```

**The contract.** `Create` calls `ValidateRenderPass` first: any message makes one `InvalidArgument` listing them all,
and Vulkan never sees the description. A failed Vulkan call is `VulkanCallFailed` naming it; each error is logged once.

@byhand
Q: A version of `Create` without the check. What happens to `refused`?
A: A render pass is made: layer 1.4.357 reports nothing at `vkCreateRenderPass2`, and nothing is logged. The test
"RenderPass::Create refuses a description that is not valid" fails.

**Also required.**

- The framebuffer: the render pass's handle, the views and their count, the extent, one layer. A framebuffer given
  one view for the two attachments is caught by the GPU tests: under the tests' messenger layer 1.4.357 reports
  VUID-VkFramebufferCreateInfo-attachmentCount-00876 and stops the call ("11 a framebuffer of one view").
- A deleter calls Vulkan only when it has a device and a handle: a default-made one has no device. No test destroys
  one: checked only by reading ("11 a deleter without a device calls Vulkan (passes)").
- A failed `vkCreateRenderPass2` is `VulkanCallFailed` naming that call; no test makes it fail: checked only by reading
  ("11 the failure names another call (passes)").

**Write** `RenderPass` and `Framebuffer`: deleters, `Handle`, `SubpassCount` and both `Create`s.

@details Need a reminder? A static member that builds its object
The constructors are private, so `Create`, a static member function, makes a default object and fills its private
members, then returns it. Returning an `Error` instead gives a `Result` with no value ([Lesson 10](lesson:10#step-2)).
@end

@nudge
`vkCreateRenderPass2` reads the storage during the call and keeps nothing. How long must your `RenderPassStorage` live?

@mine

@seen Seventeen: a wrong description refused before Vulkan sees it, and the two-subpass render pass made and run on
the GPU, with nothing from the layer.

## Step 12 · Beginning, moving on, ending {quick sim=12} `void BeginRenderPass(VkCommandBuffer commandBuffer, const RenderPass& pass, const Framebuffer& framebuffer, VkRect2D area, std::span<const VkClearValue> clears, VkSubpassContents contents = VK_SUBPASS_CONTENTS_INLINE);   void NextSubpass(VkCommandBuffer commandBuffer, VkSubpassContents contents = VK_SUBPASS_CONTENTS_INLINE);   void EndRenderPass(VkCommandBuffer commandBuffer);`

Three functions, each recording one command: `vkCmdBeginRenderPass2`, `vkCmdNextSubpass2`, `vkCmdEndRenderPass2`.
Each takes its parameters in structures:

- `VkRenderPassBeginInfo`: pass, framebuffer, area, clear values;
- `VkSubpassBeginInfo`: how the next subpass's commands come, `INLINE` in this buffer or in secondaries (Step 14);
- `VkSubpassEndInfo`, which says nothing more than its type.

A clear value is read by attachment index. With `pass`, `framebuffer`, `a` and `b` of Step 11, and `cb` a primary
buffer being recorded:

```
VkClearValue clears[2]{};
clears[0].color = {{0.f, 1.f, 0.f, 1.f}};                             // A: green
clears[1].color = {{1.f, 0.f, 0.f, 1.f}};                             // B: red
BeginRenderPass(cb, pass, framebuffer, VkRect2D{{0, 0}, {16u, 16u}}, clears);   // recorded: subpass 0 begins
NextSubpass(cb);                                                      // recorded: subpass 1 begins
EndRenderPass(cb);                                                    // recorded: the render pass ends
    // run, then pixel (8, 8) of each copied out: A green, B red; the layer reported nothing
```

@figure sequence

**The contract.** Each function records its one command, with every clear value given and the `contents` given.
Running every subpass in order, one `NextSubpass` fewer than `SubpassCount()`, is the caller's job.

@byhand
Q: A version of `NextSubpass` that records nothing. What does the layer say at `EndRenderPass`?
A: VUID-vkCmdEndRenderPass2-None-03103: the render pass ends in subpass 0 of 2 (Step 4, case 7).
Q: A version that passes one clear value. What does the layer say?
A: VUID-VkRenderPassBeginInfo-clearValueCount-00902: B is cleared too, so it needs a clear value.

**Also required.** `area` reaches Vulkan as given: the test clears the whole 16 by 16 and reads pixel (8, 8), which a
half area would miss.

**Write** `BeginRenderPass`, `NextSubpass` and `EndRenderPass`.

@details Need a reminder? A `std::span`
A `std::span<const T>` is a view of contiguous elements, here an array of clear values: `clears.size()` is their count,
`clears.data()` points at the first. A C array or a `std::vector` converts to one when passed.
@end

@nudge
Which structure carries `contents` for subpass 0, and which for each later subpass?

@mine

@seen Eighteen: the render pass begun, moved on and ended with the three calls, both attachments holding their clear
colours, nothing from the layer.

## Step 13 · A pipeline for a render pass {quick sim=13} `GraphicsPipelineBuilder& SetRenderPass(VkRenderPass pass, uint32_t subpass = 0u);   void AssembleGraphicsPipeline(const GraphicsPipelineDesc& desc, std::span<const VkShaderModule> modules, VkPipelineLayout layout, GraphicsPipelineAssembly& out);`

Lesson 21's pipelines are made for dynamic rendering: a `VkPipelineRenderingCreateInfo` first in the create info's
`pNext` says the formats, and the app's own structures follow it. A pipeline that draws inside a render pass is made
for one subpass of it instead (Step 4, case 6), and the render pass says the formats. `SetRenderPass` records the pass
and subpass in the description; your `AssembleGraphicsPipeline` ([Lesson 21](lesson:21#step-13)) puts them in the
create info and leaves the rendering structure out. No GPU here. The handle is made up, and nothing reaches Vulkan:

```
const VkRenderPass pass = reinterpret_cast<VkRenderPass>(uintptr_t{0x50});   // made up: nothing reaches Vulkan
GraphicsPipelineBuilder builder;
builder.AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).SetRenderPass(pass, 1u);
    // builder.Desc(): renderPass 0x50, subpass 1
GraphicsPipelineAssembly out;
AssembleGraphicsPipeline(builder.Desc(), {}, VK_NULL_HANDLE, out);
    // out.info: renderPass 0x50, subpass 1, pNext null: no VkPipelineRenderingCreateInfo
```

@figure pnext

**The contract.** With a render pass: the create info names it and its subpass, and its `pNext` is the app's own
structures. Without one, nothing changes.

Further cases, this page's own: no render pass gives `pNext` `&out.rendering` and a null `renderPass`; a render pass
and an extension structure give `pNext` that structure; `SetRenderPass(pass)` alone is subpass 0. The first is checked
by Lesson 21's test, not by this lesson's (`frg/tests/Test21Pipeline.cpp`, its pipeline made with no render pass), and
`TestEngine.bat 67 upto` runs it. A version that leaves the structure out even with no render pass passes all 22 of
this lesson's tests ("13 no rendering structure even without a pass (passes)").

@details Need a reminder? A handle made from a number
A Vulkan handle such as `VkRenderPass` is a value that names an object; `VK_NULL_HANDLE` names none.
`reinterpret_cast<VkRenderPass>(uintptr_t{0x50})` gives the number 0x50 a handle's type, so it can be stored and
compared like one. It names no object: passed to Vulkan, it would be a bug.
@end

@byhand
Q: A version that leaves the rendering structure chained beside the render pass. `out.info.pNext`?
A: `&out.rendering`. Layer 1.4.357 reports VUID-VkGraphicsPipelineCreateInfo-pNext-12427, "If
VkPipelineRenderingCreateInfo is included in the pNext chain, then renderPass must be VK_NULL_HANDLE". Under the
tests' messenger the call is stopped, and the pipeline test fails.

@details Deeper: both, under a messenger that lets the call through
Case 18 of `renders/make.out` makes both of Step 2's pipelines with the structure chained too:

@terminal renders/make.out 76-80

The layer reports 12427 at `vkCreateGraphicsPipelines`; lavapipe makes the pipelines anyway, and they draw the right
picture. Another driver need not.
@end

**Also required.** `AddColorAttachment` still gives each colour attachment its blend state, which the create info
needs; with a render pass its format goes unused.

**Write** `SetRenderPass`, and the three lines in `AssembleGraphicsPipeline`.

@nudge
Where in Lesson 21's assembly is `pNext` set, and what does `out.rendering.pNext` already hold?

@mine

@seen Nineteen: a pipeline made for the render pass's subpass draws its triangle there, and the layer says nothing.

## Step 14 · A secondary inside a render pass {think sim=14} `VkCommandBufferInheritanceInfo MakeInheritanceInfo(const InheritedQueries& queries, const InheritedRenderPass& pass) noexcept;   Core::Result<void> BeginSecondary(CommandBuffer& cb, const InheritedRenderPass& pass, const InheritedQueries& queries = {}, VkCommandBufferUsageFlags usage = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);   std::vector<std::string> ValidateSecondaryInRenderPass(const InheritedRenderPass& primary, uint32_t subpassCount, const InheritedRenderPass& secondary);`

[Lesson 61](lesson:61)'s secondaries run inside dynamic rendering. One that runs inside a subpass names, in its
inheritance, the render pass, the subpass, and the framebuffer if known (VUID-VkCommandBufferBeginInfo-flags-06000,
-06001; a null framebuffer is allowed, -00055). `InheritedRenderPass`, in `Secondary.hpp`, holds the three. Two
overloads go beside Lesson 61's:

- `MakeInheritanceInfo` takes Lesson 61's for the queries ([Step 7](lesson:61#step-7) there, with `nullptr` for the
  rendering) and sets the three fields.
- `BeginSecondary` begins with `RENDER_PASS_CONTINUE` added to `usage`
  (VUID-vkCmdExecuteCommands-pCommandBuffers-00096), through `CommandBuffer::Begin` ([Lesson 59](lesson:59#step-16)).
  A null render pass is the caller's bug, since Lesson 61's overload serves dynamic rendering: `AssertionFailed`
  ([Lesson 05](lesson:5#step-18)), `InvalidArgument`, and the buffer is not begun.

A secondary is recorded early, perhaps on another thread, and run later. `ValidateSecondaryInRenderPass` checks what it
was begun with against where it runs, as Lesson 61's `ValidateSecondaryInRendering` does. In order:

1. A render pass at all; if none, that message, and stop.
2. The primary's own render pass. Vulkan accepts any compatible one; two handles cannot show that, so the check
   names any other.
3. A subpass below `subpassCount`; if not, that message, and stop: there is nothing to compare.
4. The primary's subpass.
5. The primary's framebuffer, when the secondary was given one.

Each message ends in the VUID it breaks; `Secondary.hpp` gives the words. Made-up handles, no GPU:

```
const VkRenderPass pass = reinterpret_cast<VkRenderPass>(uintptr_t{0x10});          // made-up handles:
const VkFramebuffer framebuffer = reinterpret_cast<VkFramebuffer>(uintptr_t{0x20});  // nothing reaches Vulkan
VkCommandBufferInheritanceInfo info = MakeInheritanceInfo(InheritedQueries{}, InheritedRenderPass{pass, 1u, framebuffer});
    // info: renderPass 0x10, subpass 1, framebuffer 0x20; pNext null and no queries: Lesson 61's part
CommandBuffer cb;                                                     // no buffer at all: it is never reached
Result<void> refused = BeginSecondary(cb, InheritedRenderPass{});
    // no value: InvalidArgument; AssertionFailed was called once, its condition "a render pass to inherit"
InheritedRenderPass primary{pass, 1u, framebuffer};                  // the primary runs subpass 1 of a render pass of 2
std::vector<std::string> fits = ValidateSecondaryInRenderPass(primary, 2u, {pass, 1u, VK_NULL_HANDLE});
    // fits: empty: a framebuffer not known when the secondary was recorded is no mistake
std::vector<std::string> wrong = ValidateSecondaryInRenderPass(primary, 2u, {pass, 0u, framebuffer});
    // wrong: "the secondary was begun for subpass 0, and runs in subpass 1
    //        (VUID-vkCmdExecuteCommands-pCommandBuffers-06019)"
```

**The contract.** The inheritance names the render pass, subpass and framebuffer; `BeginSecondary` adds
`RENDER_PASS_CONTINUE`. The check gives one message for each of the five that fails, in order, stopping after 1 and 3.

Further cases, from the test (`primary` as above; the secondary's render pass, subpass and framebuffer):

| Secondary | Messages, by the VUID each ends in |
|---|---|
| null, 7, 0x21 | no render pass (06020), only |
| 0x11, 1, 0x20 | another render pass (06020) |
| 0x10, 2, 0x20 | subpass 2 of a render pass of 2 (`VkCommandBufferBeginInfo-flags-06001`) |
| 0x10, 1, 0x21 | another framebuffer (00099) |
| 0x11, 0, 0x21 | another render pass; subpass 0, run in subpass 1 (06019); another framebuffer |
| 0x11, 2, 0x21 | another render pass; subpass 2 of 2; nothing more |

@byhand
Q: A version that does not stop when there is no render pass. The first further case?
A: Three messages: no render pass, another render pass, and subpass 7 of a render pass of 2. The test expects one.
Q: A version that does not stop at a subpass past the end. The last further case?
A: Four: the two above, then subpass 2 run in subpass 1, and another framebuffer. The test expects two.

**Write** the two overloads and `ValidateSecondaryInRenderPass`, in your `Secondary.cpp`.

@details Need a reminder? An early `return`
Inside a function returning a vector `v`, `return v;` ends the function at once with what `v` holds so far.
The checks after it never run.
@end

@nudge
After which two checks is there nothing left that can be compared, and why?

@mine

@seen Twenty-one: a secondary recorded for the subpass clears it to red inside the render pass; the null render pass
is refused with one assertion; and each way a secondary does not fit is named.

## Step 15 · Framebuffers for the app's targets {quick sim=15} `Core::Result<std::vector<FrameGraph::Framebuffer>> MakeTargetFramebuffers(const FrameGraph::RenderPass& pass, std::span<const VkImageView> others = {}) const;`

An app on the Framework module ([Lesson 37](lesson:37)) draws each frame into one of its targets: the offscreen image,
or one of the swapchain's images. `TargetImages()` lists them, and a frame's `Target().Index()` is its place in that
list. An app that draws with a render pass needs one framebuffer for each target, in that order. The test's app makes
a render pass whose attachment 0 is the target. Then, in its `Setup` (`app` is the test's app):

```
Result<std::vector<Framebuffer>> made = app.MakeTargetFramebuffers(*app.pass);
    // offscreen: one framebuffer, for the one target; frame 2's capture is the clear, magenta
```

@figure targets

**The contract.** One framebuffer for each target, in `TargetImages()` order: the target's view as attachment 0, then
`others` in order, the target's `Extent()`. A failure returns `Framebuffer::Create`'s error, already logged.

**Also required, checked only by reading.**

- The test runs the app offscreen, with one target, and passes. Its second run, on a swapchain, needs
  `VK_EXT_headless_surface`, which {os|this machine's lavapipe lacks: that run does not happen here, and nothing in
  `TestEngine.bat`'s output says so. So "one for each target" is checked only by reading|lavapipe has on Linux. So the test does check "one for each target": with a framebuffer for the first target only, it crashes} ("15 only the first target's
  framebuffer (passes)").
- The test gives no `others`, so their place after the target is {os|too|checked only by reading} ("15 the others before the target (passes)").
- A failed `Framebuffer::Create`, its error returned: no test makes one fail.

**Write** `App::MakeTargetFramebuffers`, in your `App.cpp`.

@details Need a reminder? Moving out of a `Result`
`Framebuffer` can be moved but not copied. `std::move(made).Value()` moves the value out of a `Result`, and
`list.push_back(std::move(x))` moves it into a vector.
@end

@nudge
Each target has `View()` and `Extent()`. What vector of views does one framebuffer need?

@mine

@seen Twenty-two: the app's render pass clears the captured frame's target to magenta.

# Run the tests

## Step 16 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 67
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
An input read with no dependency from its writer is reported | an older layer's words
A dependency that waits at the wrong stage is reported | 03088, 03089
A dependency backwards, and a feedback loop, are reported | 03084
The create info points at storage, with each reference's layout from its use | the pointers
RenderPass::Create refuses a description that is not valid | before Vulkan
A render pass of two subpasses runs, and the layer says nothing | on the GPU
BeginRenderPass, NextSubpass and EndRenderPass run a render pass | the three calls, on the GPU
A pipeline made for a render pass draws inside its subpass | the create info's pass and subpass
A secondary runs inside the render pass it inherits | RENDER_PASS_CONTINUE, and the assertion
ValidateSecondaryInRenderPass names each way a secondary does not fit the subpass it runs in | the check, message by message
MakeTargetFramebuffers gives one framebuffer for each of the app's targets | {os|offscreen here|offscreen, then on a swapchain}

**Done when** all 22 pass, and `TestEngine.bat 67 upto` passes too. Six need a GPU; on a machine without one they are
skipped, and say so.

@details Deeper: how the tests themselves were tested
78 wrong versions of the reference engine's code for this lesson, each one mistake against a rule of Steps 7 to 15,
were run through `TestEngine.bat 67` (`renders/mutations.py`, `renders/mutations.out`; each run's whole output is in
`renders/mutations_kept/`). {os|68|70} fail at least one of the 22 tests. {os|One of them, `EndRenderPass` recording nothing,
crashed a test and then never ended: it was stopped after 900 seconds. The 10 that pass all 22 are the nine whose
names end in "(passes)", and the barriers left unreserved (Step 10). Eight of the nine|Four of them crash a test: an attachment index not checked (Step 9), the references or the barriers left unreserved (Step 10), and a framebuffer for the first target only (Step 15). The 8 that pass all 22 are the others whose names end in "(passes)". Seven of the eight} are rules the steps call
checked only by reading; the {os|ninth|eighth}, the rendering structure left in with no render pass, is checked by Lesson 21's
test (Step 13). None of the 78 changes `ValidateSecondaryInRenderPass`; Step 14's By-hand answers are this page's own
runs.
@end

@box At work
Render passes matter most on GPUs that render in tiles, which include most phone GPUs: a G-buffer that the next
subpass's lighting reads can stay in the tile. Desktop engines more often use dynamic rendering, as this course does,
and Vulkan has added a way for it to read the pixel's own value too, `VK_KHR_dynamic_rendering_local_read`, which this
machine's lavapipe lists (`renders/make.out`, case 19). Either way, derive the dependency: Step 2's render pass drew
the right picture without it, so only a check and the layer's hazards show it is missing.
@end

# Where this shows up next

- [Lesson 68](lesson:68) is a barrier in full: what each of its four masks promises, and which stages there are to
  name. Then two apps of yours, with a barrier of yours between every two of their steps.
