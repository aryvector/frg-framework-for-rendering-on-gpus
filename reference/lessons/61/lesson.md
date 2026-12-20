lesson: 61
title: Secondary command buffers and inherited queries
emoji: 🪆
kind: Engine
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then five steps, each checked.
shape: 4

# Warm-up

One fixit from Lesson 60, about ten minutes. A colleague resets every pool at the start of each frame, "to be safe",
and frame 1 cannot begin: before you open a hint, say which pools hold the buffers the GPU is still running.

@fixit 60a

# Before you start

@outcome
One rendering recorded in parts, on several threads at once, into secondary command buffers that one primary runs.
First measured on the course's GPU: a secondary drawing inside a primary's rendering, each way the two can disagree,
what a secondary is not given, and a secondary inside a query. Your FRG gains six functions in `Secondary.cpp`: two
structures a secondary is begun with, the begin, two checks, and the run; 15 tests, 5 of which need a GPU.

**Time:** about two and a half hours. Ten minutes of warm-up, forty of reading with measurements, then five steps, each
checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A rendering recorded in parts {background}

**What it is for.** [Lesson 60](lesson:60)'s pools let several threads record at once, each into a command buffer of
its own. But one rendering, everything from its `vkCmdBeginRendering` to its `vkCmdEndRendering`, lives in one command
buffer, so a big pass still records on one thread. A secondary command buffer splits it.

**Where it sits.** A command buffer is one of two kinds, fixed when it is allocated
([Lesson 15](lesson:15#step-4), Step 4): a *primary* is submitted to a queue; a *secondary* never is.
`AllocateSecondary` ([Lesson 15](lesson:15#step-13), Step 13) hands out secondaries. A primary runs them with one
command, `vkCmdExecuteCommands(primary, count, secondaries)`: their commands run as if recorded in the primary at that
point, in the order given. Each secondary can be recorded on its own thread, from that thread's own pool:

@figure nesting

**By numbers.** `renders/measure61.cpp`, run by `renders/make.py`, in plain Vulkan on the course's GPU, lavapipe
(llvmpipe, a GPU in software), with validation layer 1.4.357. Its messenger answers `VK_FALSE`, as FRG's does
([Lesson 10](lesson:10#step-24), Step 24): a call the layer reports still reaches the driver, so what the driver then
draws can be seen. Each case runs in a process of its own. First, one secondary that clears the 64 by 64 picture green
inside the primary's rendering. Then two threads, each recording a secondary from its own pool, one clearing columns 0
and 1 red, the other the rest blue:

@terminal renders/make.out 2-4

@terminal renders/make.out 40-45

The layer reported nothing either time, and each pixel printed has the colour its secondary cleared it to: pixel
(0, 0) green; in row 0, pixels 0 and 1 red, 2 and 3 blue.

## Step 2 · What a secondary is told {background}

A secondary that draws is recorded before the rendering it will run in has begun. The rendering's *attachments*, the
images its draws write into ([Lesson 21](lesson:21#step-1), Step 1), are named only when `vkCmdBeginRendering` is
recorded, so the secondary is told them when it is begun, in a `VkCommandBufferInheritanceRenderingInfo`:

| Field | What it says | One RGBA8 attachment |
|---|---|---|
| `colorAttachmentCount`, `pColorAttachmentFormats` | the colour attachments' formats, in order: a count and a pointer | 1, `R8G8B8A8_UNORM` |
| `depthAttachmentFormat`, `stencilAttachmentFormat` | the depth and the stencil attachment's format, `UNDEFINED` for none | `UNDEFINED`, `UNDEFINED` |
| `rasterizationSamples` | the samples each pixel has ([Lesson 45](lesson:45#step-1), Step 1) | 1 |
| `viewMask` | which array layers each draw renders into, a bit each (multiview: [Lesson 21](lesson:21#step-15), Step 15's Deeper box); 0 is off | 0 |
| `flags` | the rendering's own flags; FRG leaves them 0 | 0 |

That structure goes in the `pNext` chain ([Lesson 06](lesson:6#step-5), Step 5) of a `VkCommandBufferInheritanceInfo`,
the *inheritance info* `vkBeginCommandBuffer` takes for a secondary. The secondary is begun with
`VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT`: its commands will run inside a rendering. The primary begins the
rendering with `VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT`.

What the secondary was told is checked against the rendering when the primary records `vkCmdExecuteCommands`. Each way
the two can disagree, one at a time, with the same green secondary:

@terminal renders/make.out 5-22

Each one is an error of the layer (1.4.357), its own VUID of `vkCmdExecuteCommands`. Let through, each drew the green
anyway on this driver. What another driver draws, the specification does not say. Its words for each
rule are in `renders/words.out`. They also say where a format counts: the colour rule (06028) and the depth rule
(06029) hold only where that attachment's image view "is not VK_NULL_HANDLE". So a format is compared only where the
rendering has the attachment; that was read there, not measured.

Five more runs, four of them mistakes, recorded and never run, since the layer speaks as `vkCmdExecuteCommands` is
recorded:

- the stencil format
- the samples, where the rendering has only a depth or only a stencil attachment (the depth-only one first with a
  secondary that matches it)
- a rendering begun `SUSPENDING` as well.

A rendering begun `SUSPENDING` is carried on by a later rendering begun `RESUMING`, usually in another command buffer;
each still begins and ends in one. That is Vulkan's other way to split one pass's drawing over command buffers.

@terminal renders/make.out 52-61

So the samples have three rules, one for each kind of attachment the rendering has: 06035 colour, 06036 depth, 06037
stencil. And the secondary's own `flags` must equal the rendering's, `CONTENTS_SECONDARY_COMMAND_BUFFERS` aside
(06026).

## Step 3 · How it is begun, and how often it runs {background}

Two more mistakes: a secondary begun without `RENDER_PASS_CONTINUE`, and one secondary named twice in one
`vkCmdExecuteCommands`. Then the second put right with `SIMULTANEOUS_USE`, the flag that lets one command buffer be in
use more than once at a time ([Lesson 59](lesson:59#step-4), Step 4):

@terminal renders/make.out 23-31

A secondary run inside a rendering must have been begun with `RENDER_PASS_CONTINUE` (00096). One that runs outside any
rendering, for a copy or a fill, is begun without it: with it, and no rendering to inherit, the begin itself is an
error (06002), which Step 8 shows. A secondary named twice needs `SIMULTANEOUS_USE` (00093). And a primary is never run
by another:

@terminal renders/make.out 38-39

## Step 4 · What a secondary is not given {background}

The specification (Vulkan-Docs 1.4.357, chapter "[[Command Buffers]]") is short: "the secondary command buffer
inherits no state from the primary command buffer", and after `vkCmdExecuteCommands`, "all state of the primary command
buffer is undefined". *State* is what a draw uses without naming it:

- the [[pipeline]] bound ([Lesson 21](lesson:21#step-1), Step 1)
- the viewport and scissor ([Lesson 18](lesson:18#step-1), Step 1)
- the descriptor sets ([Lesson 30](lesson:30#step-1), Step 1)
- the push constants ([Lesson 04](lesson:4#step-1), Step 1).

One exception: inside a rendering, "the render pass and subpass state is not disturbed by executing secondary command
buffers", so the primary is still inside its rendering afterwards.

Measured with a [[pipeline]] whose one triangle covers the picture in white. It is bound, with its viewport and
scissor, in the primary before the secondary runs; then bound and set in the secondary itself:

@terminal renders/make.out 32-37

The secondary that only drew was reported as it was recorded: "a valid pipeline must be bound" (08606,
`renders/words.out`). Let through, this driver drew white with the primary's [[pipeline]], which a correct program
cannot count on. A secondary binds and sets what it uses; the primary binds again after it, if it draws more.

@figure inherited

## Step 5 · Queries, and a feature this GPU lacks {background}

A *query* counts while the GPU runs commands: begun before them, ended after them, read back later
([Lesson 81](lesson:81#step-1), Step 1 teaches it). An *occlusion query* counts the samples that pass the depth test
and the other tests of each fragment; begun with `VK_QUERY_CONTROL_PRECISE_BIT`, its count is exact, and without it
only zero or not zero is promised. A *[[pipeline]]-statistics query* counts what stages did, such as the runs of the
vertex shader. A secondary may run while a query of its primary's is active only on a device with the feature
`inheritedQueries`, and only if its inheritance info says so: `occlusionQueryEnable`, `queryFlags`,
`pipelineStatistics`. The course's GPU lacks the feature; it has `pipelineStatisticsQuery`, the feature a statistics
query needs (line 1). Then a secondary run inside an occlusion query, and one only begun with `occlusionQueryEnable`:

@terminal renders/make.out 1-1

@terminal renders/make.out 46-51

Without the feature, "commandBuffer must not have any queries active" (00101), and `occlusionQueryEnable` must be
`VK_FALSE` (00056). The layer also reported 00102, the `occlusionQueryEnable` the first secondary lacked, which no
secondary can set here. With the feature, a secondary must have been told each query it runs inside:
`occlusionQueryEnable` for an occlusion query (00102), and two more rules. Their words are from the registry the layer
comes with (`validusage.json`), not from a run, since no secondary runs inside a query here. 00103: "If commandBuffer
has a VK_QUERY_TYPE_OCCLUSION query active, then each element of pCommandBuffers must have been recorded with
VkCommandBufferInheritanceInfo::queryFlags having all bits set that are set for the query". 00104: "If commandBuffer
has a VK_QUERY_TYPE_PIPELINE_STATISTICS query active, then each element of pCommandBuffers must have been recorded with
VkCommandBufferInheritanceInfo::pipelineStatistics having all bits set that are set in the VkQueryPool the query uses":
the statistics of the query's pool.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Commands/Secondary.cpp` (new) | `MakeInheritanceRendering`, `MakeInheritanceInfo`, `BeginSecondary`, `ValidateSecondaryInRendering`, `ValidateInheritedQueries`, `ExecuteSecondaries` | 7 to 11 |

The file starts as `frg/src/README.md` shows: the module's `Pch.hpp`, then `Commands/Secondary.hpp`. Its functions go
inside `namespace FRG::Commands`, with a `using namespace FRG::Core;` line above it, for `Result`, `Error` and
`NameOf`.

`Secondary.hpp` is given, with `InheritedRendering`, `InheritedQueries` and `ActiveQueries`. It also declares
`InheritedRenderPass`, a second `MakeInheritanceInfo` and `BeginSecondary` that take one, and
`ValidateSecondaryInRenderPass`: those are [Lesson 67](lesson:67)'s. Leave them unwritten; nothing calls them here.
Run `TestEngine.bat 61` from the `frg` folder before writing anything. All 15 tests wait, for six functions:

@terminal sim/step-0.txt 4-50

# Part 3 · Build it

## Step 7 · What a secondary is told {quick sim=7} `VkCommandBufferInheritanceRenderingInfo MakeInheritanceRendering(const InheritedRendering& rendering) noexcept;   VkCommandBufferInheritanceInfo MakeInheritanceInfo(const InheritedQueries& queries, const VkCommandBufferInheritanceRenderingInfo* rendering) noexcept;`

Two translations, from the framework's descriptions into Vulkan's structures, neither calling Vulkan.
`MakeInheritanceRendering` turns an `InheritedRendering`, Step 2's table as `Secondary.hpp` holds it, into the
`VkCommandBufferInheritanceRenderingInfo`. `MakeInheritanceInfo` turns an `InheritedQueries`, Step 5's three fields,
into the inheritance info, with the rendering structure, or null, as its `pNext`.

```
InheritedRendering r;
r.colorFormats = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R16G16B16A16_SFLOAT};   // two colour attachments
r.depthFormat = VK_FORMAT_D32_SFLOAT;           // no stencil: UNDEFINED; samples 1 and view mask 0, the defaults
VkCommandBufferInheritanceRenderingInfo ri = MakeInheritanceRendering(r);
    // sType ..._INHERITANCE_RENDERING_INFO; colorAttachmentCount 2, pColorAttachmentFormats r.colorFormats.data();
    // depthAttachmentFormat D32_SFLOAT, stencilAttachmentFormat UNDEFINED; rasterizationSamples 1; viewMask 0
InheritedQueries q;
q.occlusion = true;                             // it may run inside an occlusion query; flags 0, statistics 0
VkCommandBufferInheritanceInfo info = MakeInheritanceInfo(q, &ri);
    // sType ..._INHERITANCE_INFO; pNext &ri; occlusionQueryEnable VK_TRUE, queryFlags 0, pipelineStatistics 0;
    // renderPass VK_NULL_HANDLE, subpass 0, framebuffer VK_NULL_HANDLE
```

**The contract.** Each structure's `sType` set; every field from the description, `occlusion` as `VK_TRUE` or
`VK_FALSE`, and the formats by a pointer into the description's own vector. `pNext` is `rendering`; nothing else set.

The render pass, subpass and framebuffer left null are for render pass objects ([Lesson 67](lesson:67)); FRG draws with
dynamic rendering. Further cases, from the tests:

| Call | Result |
|---|---|
| `MakeInheritanceInfo(InheritedQueries{}, nullptr)`: outside any rendering | `pNext` null, `occlusionQueryEnable` `VK_FALSE`, `queryFlags` and `pipelineStatistics` 0 |
| `MakeInheritanceRendering` of two colour formats, `D32_SFLOAT`, `S8_UINT`, 4 samples, [[view]] mask 3 | each as given, the count 2 |
| `MakeInheritanceInfo` of `occlusion`, `PRECISE` and the fragment shader's runs | `VK_TRUE`, `PRECISE`, that statistic |

@byhand
Q: A version that copies the formats into a vector of its own and points at that. What is `ri.pColorAttachmentFormats`?
A: A pointer to the same two formats in another place, not `r.colorFormats.data()`. The first test compares the two
pointers and fails.
Q: A version that never sets the rendering structure's `sType`. What is `ri.sType`?
A: 0, which is `VK_STRUCTURE_TYPE_APPLICATION_INFO`: a driver would read the wrong structure. The first test fails.
Q: A version that copies the stencil format from the depth's. The second further case's stencil?
A: `D32_SFLOAT`. The first test sets the two apart, and fails.
Q: A version that leaves `pNext` null. What is `info.pNext`, and what does a secondary begun with it lack?
A: Null: nothing tells the secondary the attachments. The second test reads `pNext`; Step 8 shows what the layer says.

**Write** `MakeInheritanceRendering` and `MakeInheritanceInfo`, in the new `Secondary.cpp`.

@details Need a reminder? A zeroed structure, and a vector's memory
`VkBufferCreateInfo bi{};` sets every member to 0 or null; then set `sType` and the members you mean.
A `std::vector<int> ids` keeps its elements in a block of its own: `ids.data()` points at the first of them, and a copy
of `ids` has its own block, at another address. `ids.size()` counts them, as a `size_t`; `static_cast` makes a
narrower integer type of a number: `static_cast<uint16_t>(n)`.
@end

@nudge
Step 2's table names what a secondary is told. Which field of the Vulkan structure takes each, and which two of them
are a count and a pointer?

@nudge
`rendering` may be null. What is `pNext` then, and does anything need to change for it?

@mine

@seen Two tests: the two structures, field by field.

## Step 8 · Beginning a secondary {quick sim=8} `Core::Result<void> BeginSecondary(CommandBuffer& cb, const InheritedRendering* rendering, const InheritedQueries& queries = {}, VkCommandBufferUsageFlags usage = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);`

Begin a secondary with what it inherits: `rendering` is the rendering it will run in, or null for one that runs
outside any rendering; `queries` the queries it may run inside; `usage` the begin flags. It begins `cb` with Lesson 59's
`CommandBuffer::Begin(usage, inheritance)` ([Step 16](lesson:59#step-16) there, with `State()`). That call begins
from `Initial` only and returns why not, as an `Error` whose code says it ([Lesson 10](lesson:10#step-2), Step 2):
`InvalidArgument` for a buffer not `Initial`, `VulkanCallFailed` for a begin Vulkan refused. `vkBeginCommandBuffer`
reads the structures during the call and keeps nothing. Below, `pool` is a command pool of the graphics family and
`words` a host-visible buffer of one word, under the tests' messenger, which answers `VK_TRUE`: a call the layer
reports is stopped.

```
InheritedRendering rendering;
rendering.colorFormats = {VK_FORMAT_R8G8B8A8_UNORM};            // one colour attachment, 1 sample
CommandBuffer cb(pool.AllocateSecondary(1u).Value().front());   // a secondary of pool; State(): Initial
Result<void> begun = BeginSecondary(cb, &rendering);            // success; State(): Recording
vkCmdFillBuffer(cb.Handle(), words.Handle(), 0u, 4u, 7u);
    // the layer reports VUID-vkCmdFillBuffer-renderpass: a fill must be outside a rendering, and this secondary is inside one
CommandBuffer fill(pool.AllocateSecondary(1u).Value().front());
Result<void> outside = BeginSecondary(fill, nullptr);           // success; State(): Recording
vkCmdFillBuffer(fill.Handle(), words.Handle(), 0u, 4u, 0x61u);  // the layer says nothing: outside any rendering
```

**The contract.** With a `rendering`: `usage` plus `RENDER_PASS_CONTINUE`, and the rendering structure in `pNext`.
Without: `usage` alone and a null `pNext`. Always an inheritance info; the result is `Begin`'s.

An inheritance info even outside a rendering, because "If commandBuffer is a secondary command buffer, the
pInheritanceInfo member of pBeginInfo must be a valid VkCommandBufferInheritanceInfo structure"
(VUID-vkBeginCommandBuffer-commandBuffer-00051). Further cases, from the tests, then this page's own:

| Calls | Result |
|---|---|
| `fill`, ended, run by a primary with Step 11's `ExecuteSecondaries` | the word is `0x61`, and the layer reports nothing |
| a secondary begun with `rendering`, a clear of the whole picture green, run in a primary's rendering of one `R8G8B8A8_UNORM` attachment | row 0's pixels 0 and 63 green, nothing reported |
| `BeginSecondary` again on a buffer already recording | `InvalidArgument`, "Begin on a recording command buffer: only an initial one can begin" (only this page's check) |

@byhand
Q: A version that never adds `RENDER_PASS_CONTINUE`. What does the layer say of the first fill?
A: Nothing: the secondary is outside any rendering, where a fill is allowed. The three drawing tests record such a fill
first and stop: "BeginSecondary, given a rendering, did not begin the secondary with RENDER_PASS_CONTINUE".
Q: A version that adds it always. What is `outside`?
A: `VulkanCallFailed`: the layer reports VUID-VkCommandBufferBeginInfo-flags-06002, `RENDER_PASS_CONTINUE` with no
rendering to inherit, and the begin is stopped. The test of a secondary outside rendering fails there.
Q: A version that leaves the rendering structure out of the info. What is `begun`?
A: `VulkanCallFailed`, with the same 06002: `RENDER_PASS_CONTINUE`, and no rendering in `pNext`. `cb` stays `Initial`.
Q: A version that passes no inheritance info when `rendering` is null. What is `outside`?
A: `VulkanCallFailed`: the layer reports VUID-vkBeginCommandBuffer-commandBuffer-00051.

**Write** `BeginSecondary`.

@details Need a reminder? A local's lifetime
A variable declared inside an `if` is destroyed at the `if`'s closing brace, and a pointer to it then points at
nothing. One declared before the `if` lives to the end of the function.
@end

@nudge
`Begin` reads the inheritance info, and the info points at the rendering structure. Where must the rendering structure
be declared, so that it is still there when `Begin` reads it?

@nudge
Which of the two cases needs `RENDER_PASS_CONTINUE`, and what tells this function which case it is?

@mine

@seen No new test yet: the four tests that begin a secondary also run it, with `ExecuteSecondaries`, so they pass at
Step 11.

@details Deeper: what the drawing tests check before they draw
Before the drawing tests record anything, they check what Steps 7 and 8 build: the two structures' fields, without
Vulkan; and that a secondary `BeginSecondary` began has `RENDER_PASS_CONTINUE`. For that they record a fill in it,
never run, which the layer must report as a command inside a rendering. A mistake there fails with a message that
names the function at fault. The maintainer ran five of the 36 changes of `renders/mutations.out` (Step 12's Deeper
box) with those two checks taken out (`renders/unguarded.out`; each run's whole output is in
`renders/unguarded-runs/`, `00.txt` the unchanged code's).
With a lost formats pointer (`01.txt`, line 29) or a sample count of 0 (`02.txt`, line 29), the layer reports the
secondary's begin. The tests' messenger stops the call, and the drawing tests fail with "BeginSecondary failed". A
clear recorded into a secondary without `RENDER_PASS_CONTINUE` is reported as it is recorded: "This call must be
issued inside an active render pass" (`03.txt`, line 16). The same tests fail and none crashed, but the message is
then the layer's, about Vulkan's structures, not about your function.
@end

## Step 9 · Checking the rendering {think sim=9} `std::vector<std::string> ValidateSecondaryInRendering(VkRenderingFlags primaryFlags, const InheritedRendering& primary, const InheritedRendering& secondary);`

Before a secondary runs, every way what it was told disagrees with the rendering it is to run in, so the mistake is
found without the layer. `primaryFlags` and `primary` are what the primary's `vkCmdBeginRendering` had, `secondary`
what the secondary was told. Each message names in full the VUID of `vkCmdExecuteCommands` the layer reports (Step 2),
and `Secondary.hpp` lists them in order. A format is written by its name, from `NameOf` in `Core/VkNames.hpp`
([Lesson 05](lesson:5#step-16), Step 16), which neither `Pch.hpp` nor `Secondary.hpp` includes. For a format it does
not know, `NameOf` gives an empty text, and the message says `format` and the number instead. In `primary`, a colour
attachment whose image view is `VK_NULL_HANDLE` has the format `VK_FORMAT_UNDEFINED`, as `Secondary.hpp` says: so
Step 2's "is not VK_NULL_HANDLE" reads "is not `UNDEFINED`" here.

```
InheritedRendering primary;                     // what the rendering has
primary.colorFormats = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_UNDEFINED};   // attachment 1 has no image view
primary.depthFormat = VK_FORMAT_D32_SFLOAT;
InheritedRendering told = primary;              // what the secondary was told
told.colorFormats = {VK_FORMAT_B8G8R8A8_UNORM, VK_FORMAT_R16G16_SFLOAT};
told.samples = VK_SAMPLE_COUNT_4_BIT;
std::vector<std::string> m =
    ValidateSecondaryInRendering(VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT, primary, told);
    // 2 messages: "colour attachment 0: the secondary was told VK_FORMAT_B8G8R8A8_UNORM, the rendering has
    // VK_FORMAT_R8G8B8A8_UNORM (VUID-vkCmdExecuteCommands-imageView-06028)", and "the secondary was told 4 samples,
    // the attachments have 1 (VUID-vkCmdExecuteCommands-pNext-06035, VUID-vkCmdExecuteCommands-pNext-06036)"
```

**The contract.** One message for each rule of the header broken, in its order; none for a secondary that matches.
Colour formats, depth, stencil and samples count only where the rendering has them; a count that differs stops the
pairing.

Further cases, from the tests, then this page's own (flags `CONTENTS` means `CONTENTS_SECONDARY_COMMAND_BUFFERS`):

| Flags | The rendering | The secondary | Messages |
|---|---|---|---|
| 0 | one `R8G8B8A8_UNORM` | the same | 1: "the rendering was begun without VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT (VUID-vkCmdExecuteCommands-flags-06024)" |
| `CONTENTS`, `SUSPENDING` | one `R8G8B8A8_UNORM` | the same | 1: "the rendering was begun with flags 2 besides [[CONTENTS_SECONDARY_COMMAND_BUFFERS]], and a secondary is told none (VUID-vkCmdExecuteCommands-flags-06026)" |
| `RESUMING` | one `R8G8B8A8_UNORM` | the same | 2: 06024 and 06026 |
| `CONTENTS` | one `R8G8B8A8_UNORM` | two colour formats | 1, the count's (06027), beginning "the secondary was told 2 colour attachments, the rendering has 1"; no format compared |
| `CONTENTS` | one colour, `D32_SFLOAT`, `S8_UINT` | one colour, 4 samples, [[view]] mask 1 | 4: depth (06029), stencil (06030), "the secondary was told 4 samples, the attachments have 1 (VUID-vkCmdExecuteCommands-pNext-06035, VUID-vkCmdExecuteCommands-pNext-06036, VUID-vkCmdExecuteCommands-pNext-06037)", [[view]] mask (06031) |
| `CONTENTS` | `D32_SFLOAT` only | the same, 4 samples | 1: "the secondary was told 4 samples, the attachments have 1 (VUID-vkCmdExecuteCommands-pNext-06036)" |
| `CONTENTS` | `S8_UINT` only | the same, 4 samples | 1: "the secondary was told 4 samples, the attachments have 1 (VUID-vkCmdExecuteCommands-pNext-06037)" |
| `CONTENTS` | no attachment | 4 samples | none |
| `CONTENTS` | one `R8G8B8A8_UNORM` | the same, and a `D32_SFLOAT` depth | none: the rendering has no depth |
| `CONTENTS` | one `R8G8B8A8_UNORM` | the same, [[view]] mask 1 | 1: "the secondary was told [[view]] mask 1, the rendering has 0 (VUID-vkCmdExecuteCommands-viewMask-06031)" |
| `CONTENTS` | one `R8G8B8A8_UNORM` | format 123456, which `NameOf` does not know | 1: "colour attachment 0: the secondary was told format 123456, the rendering has [[VK_FORMAT_R8G8B8A8_UNORM]] (VUID-vkCmdExecuteCommands-imageView-06028)" (only this page's check) |

@byhand
Q: A version that compares a colour format even where the rendering's is `UNDEFINED`. How many messages in `m`?
A: 3: attachment 1 too, "the rendering has VK_FORMAT_UNDEFINED". The test with an attachment the rendering leaves
without an image view expects 1.
Q: A version that numbers every format message "colour attachment 0". The rendering has three colour attachments,
`R8G8B8A8_UNORM`, `UNDEFINED`, `R8G8B8A8_UNORM`, and the secondary was told the same but `B8G8R8A8_UNORM` for the
third. The message?
A: One, beginning "colour attachment 0: ", though it is about attachment 2. The test of a colour format that differs
looks for "colour attachment 2", and fails.
Q: A version that names 06035 for the samples whatever attachments the rendering has. The depth-only further case?
A: One message naming 06035 and 06036, where the layer names only 06036 (Step 2). The test requires 06035 absent.
Q: A version that compares the formats even after the counts differed. The fourth further case?
A: 2 messages: the count's, and a second for colour attachment 0, `B8G8R8A8_UNORM` against `R8G8B8A8_UNORM`. The test
expects 1.
Q: A version that checks the stencil before the depth. The fifth further case?
A: The same four messages, the stencil's first. No test reads the order: checked only by reading.

**Also required.** Each VUID in full, `VUID-vkCmdExecuteCommands-` and its name: the test of 06024 looks for the
whole of it.

**Write** `ValidateSecondaryInRendering`.

@details Need a reminder? Numbers and bits in a message
`std::to_string(42u)` is `"42"`, and `+` joins a `std::string` with another or with a literal; `std::string(view)`
makes one of a `std::string_view`. An enum's value is a number: after `enum Colour { Red, Green, Blue };`,
`static_cast<int>(Blue)` is 2.
On flags, `a & b` keeps the bits set in both, and `~b` turns every bit of `b` over: `0b1100u & 0b1010u` is `0b1000u`,
and `~0b1010u`, in 32 bits, has every bit set but bits 1 and 3.
@end

@nudge
When the colour counts differ, what is there to pair the formats with?

@nudge
The samples have three rules. Which of them apply, and when is there nothing to compare at all?

@nudge
Which message comes first, and which last? `Secondary.hpp` lists the order.

@mine

@seen Six tests more: a matching secondary, the flags two ways, the count, a colour format, and depth, stencil,
samples and [[view]] mask. The test of your check against the layer needs `ExecuteSecondaries`: it passes at Step 11.

## Step 10 · Checking the queries {think sim=10} `std::vector<std::string> ValidateInheritedQueries(const ActiveQueries& active, const InheritedQueries& secondary, bool inheritedQueriesFeature);`

Before a secondary runs where the primary has queries active, every rule of Step 5 it breaks, one message each, naming
its VUID of `vkCmdExecuteCommands`. `active` is what the primary has running, `secondary` what the secondary was told,
and `inheritedQueriesFeature` whether the device has the feature. The course's GPU lacks it, so these rules are tested
with made-up states only.

```
ActiveQueries active;                           // what the primary has running
active.occlusion = true;
active.occlusionFlags = VK_QUERY_CONTROL_PRECISE_BIT;          // an exact count
InheritedQueries told;                          // what the secondary was told
told.occlusion = true;                          // occlusionFlags 0, statistics 0
std::vector<std::string> without = ValidateInheritedQueries(active, told, false);
    // 1 message: "a query is active, and the device has no inheritedQueries
    // (VUID-vkCmdExecuteCommands-commandBuffer-00101)"
std::vector<std::string> with = ValidateInheritedQueries(active, told, true);
    // 1 message: "the occlusion query's flags are not all in the secondary's queryFlags
    // (VUID-vkCmdExecuteCommands-commandBuffer-00103)"
```

**The contract.** No query active: none. A query active without the feature: 00101 alone. With it, one for each of
00102, 00103 and 00104 broken: all of the query's flags (with an occlusion query only) and all of its statistics.

A query active without the feature breaks 00101 whatever the secondary was told, so the one message says what to fix;
for an occlusion query the layer reported 00102 as well (Step 5). Further cases, from the tests, then this page's own:

| Active | Told | Feature | Messages |
|---|---|---|---|
| nothing | nothing | either | none |
| a statistics query: the vertex shader's runs | nothing | no | 1: 00101 |
| occlusion, `PRECISE`, two statistics | nothing | yes | 3: 00102, 00103, 00104 |
| the same | `occlusion`, `PRECISE`, those two statistics and a third | yes | none: more than needed is fine |
| the same | `occlusion`, `PRECISE`, one of the two statistics | yes | 1: 00104 |
| no occlusion query; `PRECISE` given anyway, one statistic | that statistic | yes | none (only this page's check) |

@byhand
Q: A version that goes on after 00101. What is `without`?
A: 2 messages: 00101, then 00103, for the `PRECISE` the secondary was not told. The test with a statistics query alone
expects one.
Q: A version that asks whether the secondary has any of the active statistics, not all. The fifth further case?
A: None: one statistic in common is "any". The test expects 00104.
Q: The same for the flags: any of the occlusion query's flags. What is `with`?
A: The same one message. An occlusion query has one flag, `PRECISE`, so "any" and "all" agree on every case: checked
only by reading.
Q: A version that returns at once when no occlusion query is active, whatever the statistics. The second further case?
A: None: the statistics query is missed. The test expects 00101.
Q: A version that compares the flags with no occlusion query active. The last further case?
A: 1 message, 00103, for flags no query has. No test gives flags without an occlusion query: checked only by reading.

**Write** `ValidateInheritedQueries`.

@nudge
Which question comes first, so that a primary with no query active gets nothing, feature or not?

@nudge
Without the feature, can anything the secondary was told make 00101 hold?

@nudge
Which bits of the active statistics are not in the secondary's? With Step 9's reminder on `&` and `~`, how do you ask
whether there are any?

@mine

@seen Two tests more: without the feature, and with it.

## Step 11 · Running them {quick sim=11} `Core::Result<void> ExecuteSecondaries(VkCommandBuffer primary, std::span<const VkCommandBuffer> secondaries);`

Record into `primary` the running of the secondaries, in the order given: one `vkCmdExecuteCommands` for all of
them. Vulkan forbids a count of 0 ("commandBufferCount must be greater than 0",
VUID-vkCmdExecuteCommands-commandBufferCount-arraylength), but only the layer says so, and only when it is on: refused
here, the caller hears it every time. Below, `primary` is begun, inside a rendering of one 64 by 64 `R8G8B8A8_UNORM`
attachment begun with `CONTENTS_SECONDARY_COMMAND_BUFFERS`; `left` and `right` are secondaries begun by Step 8, each
clearing half the picture; under the tests' messenger.

```
const VkCommandBuffer halves[2]{left, right};   // two secondaries: columns 0 to 31 red, 32 to 63 blue
Result<void> none = ExecuteSecondaries(primary, {});
    // InvalidArgument, "ExecuteSecondaries with no secondaries: Vulkan requires at least one"; no Vulkan call
Result<void> both = ExecuteSecondaries(primary, halves);       // success: one vkCmdExecuteCommands, for the two
// the rendering ended, the primary submitted and waited for: row 0 red at pixels 0 to 31, blue at 32 to 63
```

**The contract.** An empty list: `InvalidArgument`, "ExecuteSecondaries with no secondaries: Vulkan requires at least
one", and no call. Otherwise one `vkCmdExecuteCommands` with every secondary, in order, and success.

Further cases, from the tests:

| Call | Result |
|---|---|
| one secondary, `std::span<const VkCommandBuffer>(&secondary, 1u)` | success: Step 8's fill ran |
| `halves` recorded on two threads, each from its own pool of Lesson 60's `CreateCommandPools` | the same row 0 |

@byhand
Q: A version that always passes a count of 1. Row 0 after the run?
A: Red at pixels 0 to 31 and black at 32 to 63: `right` never ran, and the rendering's clear left its half black. The
test of two threads fails.
Q: A version that calls Vulkan with the empty span too. What is `none`, and what does the layer say?
A: Success, and the layer reports VUID-vkCmdExecuteCommands-commandBufferCount-arraylength; the tests' messenger stops
the call. The test of the empty list fails: it allows no validation error.

**Write** `ExecuteSecondaries`.

@details Need a reminder? A span, and an error
A `std::span<const int> s` views elements that live elsewhere, as a pointer to the first and a count: it has the same
two members a `std::vector` has for them (Step 7's reminder). A span of count 0 is empty; `{}` passes one. A function
that returns `Result<void>` fails by returning an `Error` of a code and a text ([Lesson 10](lesson:10#step-2), Step 2),
and succeeds with `return {};`.
@end

@nudge
What must be decided before anything is recorded?

@mine

@seen All 15: the five that waited for `ExecuteSecondaries`, which are Step 8's four and the empty list's.

# Run the tests

## Step 12 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 61
TestEngine.bat 61 upto
```

@tests
The rendering a secondary inherits becomes VkCommandBufferInheritanceRenderingInfo | every field
The queries a secondary may run inside become VkCommandBufferInheritanceInfo | and its `pNext`
A secondary that matches the rendering it runs in draws no message | no false alarm
A rendering begun without CONTENTS_SECONDARY_COMMAND_BUFFERS is reported | 06024
A rendering begun with any other flag is reported: a secondary is told none | 06026
A different number of colour attachments is reported, and stops the pairing | 06027
A colour format that differs is reported with its attachment and both formats | 06028
Depth, stencil, samples and viewMask are each compared, and all are reported | the rest
Without inheritedQueries, a secondary may run inside no query at all | 00101
With inheritedQueries, a secondary must have been told every query it runs inside | 00102 to 00104
Executing no secondaries is refused before Vulkan sees it | the empty list
A secondary begun by BeginSecondary runs inside the primary's rendering, and draws | on the GPU
Two threads record a secondary each, from their own pools, and one primary runs both | Lesson 60's pools
A secondary begun outside rendering runs outside it | no `RENDER_PASS_CONTINUE`
ValidateSecondaryInRendering agrees with the validation layer | against Vulkan's checks

**Done when** all 15 pass, and `TestEngine.bat 61 upto` passes too. Five need a GPU; on a machine without one they are
skipped, and say so. The last one is skipped when the validation layer is not installed: it compares your check with
the layer's reports.

@details Deeper: how the tests themselves were tested
The maintainer's `renders/mutations.py` makes 36 small changes to the [[reference]]'s code for this lesson, at least one
for each rule of Steps 7 to 11; `renders/mutations.out` shows which of the 15 tests fail for each. Each run's whole
output is kept too: `renders/mutation-runs/00.txt` is the unchanged run's, and the files numbered 01 to 36 beside it
are the mutations', in the order of `renders/mutations.out`. 33 were caught by a test that failed, and none crashed
the run. The three not caught are the three this page checks only by reading. One is the messages of Step 9 in
another order. In Step 10, one tests the occlusion query's flags for any bit in common instead of all (an occlusion
query has one flag, `PRECISE`, so the two tests are the same). The other compares the flags with no occlusion query
active. The empty list sent to Vulkan by mistake ("execute: empty allowed", `renders/mutation-runs/25.txt`) shows the
layer's words at its line 11: "commandBufferCount must be greater than 0".
@end

@box At work
One way a renderer that records on many threads uses them: a frame split into passes, a pass's draws into secondaries,
one a thread, run in order by the pass's primary. Each secondary binds its own [[pipeline]] and descriptor sets and sets
its own viewport and scissor: Step 4 is why. Checks like those of Steps 9 and 10 belong where the secondaries are
planned, in debug builds. That is because the layer finds the same mistakes only when it is on, and a driver may draw
through them (Step 2).
@end

# Where this shows up next

- [Lesson 62](lesson:62) turns to the shader again: subgroups, and what they do for a reduction like Lesson 58's.
