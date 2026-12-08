lesson: 61
title: Secondary command buffers and inherited queries
emoji: 🪆
kind: Engine
time: about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then five steps, each checked.

# Warm-up

One fixit from Lesson 60, about ten minutes. A colleague resets every pool at the start of each frame, "to be safe",
and frame 1 cannot begin: before you open a hint, say which pools hold the buffers the GPU is still running.

@fixit 60a

# Before you start

@outcome
One rendering recorded in parts, on several threads at once. A secondary command buffer is recorded on its own and run
by a primary; one that draws must be told, when it begins, the attachments it will draw into, because it is recorded
apart from the rendering it will run in. What it is told is checked when a primary records `vkCmdExecuteCommands` with
it; what it is not told, it does not have. Measured
first, on the course's GPU: a secondary that draws in a primary's rendering, each way the two can disagree and what the
validation layer and the driver say to it, a pipeline bound in the primary that the secondary does not get, two threads
recording the two parts of one picture, and a secondary inside a query on a GPU without the feature that allows it.
The framework gains six functions of `Secondary.hpp`, in its Commands module: the two inheritance structures,
beginning a secondary, the two checks before one runs, and running them. 15 tests, 5 of which need a GPU.

**Time:** about two and a half hours: ten minutes of warm-up, forty of reading with measurements, then five steps, each
checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A rendering recorded in parts {background}

[Lesson 60](lesson:60)'s pools let threads record at once, but each into a primary command buffer of its own, and one rendering
lives in one command buffer: its `vkCmdBeginRendering` and `vkCmdEndRendering` and everything between. A secondary
command buffer is the way to split it. Allocated with `VK_COMMAND_BUFFER_LEVEL_SECONDARY` (`AllocateSecondary`,
[Lesson 15](lesson:15#step-13), Step 13), recorded on any thread from that thread's pool, it is never submitted: a primary runs it with
`vkCmdExecuteCommands`, as if its commands were the primary's own, in the order the primary names them.

@figure nesting

Measured (`renders/measure61.cpp`, run by `renders/make.sh`; what it printed is in `renders/make.out`, and the
specification's words the layer quoted with each report in `renders/words.out`), with the validation layer 1.4.357 on
lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318). Its messenger lets every call the layer reports go on to the driver (it
returns `VK_FALSE`), so that what the driver then does can be seen too; the tests' messenger does the opposite, and
asks the layer to stop such a call (it returns `VK_TRUE`). First a secondary that clears the whole picture green inside
the primary's rendering, and two threads that each record a secondary, one clearing columns 0 and 1 red, the other the
rest blue:

@terminal renders/make.out 2-4

@terminal renders/make.out 40-45

## Step 2 · What a secondary is told {background}

A secondary that draws is recorded before the rendering it will run in exists, so its begin-info tells it the
rendering instead: a `VkCommandBufferInheritanceRenderingInfo` with the colour attachments' formats, in order, the depth
and stencil formats, the samples and the [[view]] mask, in the `pNext` of a `VkCommandBufferInheritanceInfo`. And it is
begun with `RENDER_PASS_CONTINUE`: its commands run inside a rendering. The primary, in turn, begins its rendering with
`VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT`. Each way the two can disagree, one at a time (the stencil, and
three more, follow):

@terminal renders/make.out 5-22

Every one got the layer's error (1.4.357), each its own VUID of `vkCmdExecuteCommands`; and, the call let through,
every one drew the green anyway on this driver. The specification's words for each are in `renders/words.out`: the count "must be equal to the
VkRenderingInfo::colorAttachmentCount parameter to vkCmdBeginRendering", and so on. Those words also say where a
format counts, which was not measured here: the rules for a colour format (06028) and for the depth format (06029)
each hold only if that attachment's image view "is not VK_NULL_HANDLE". So a mismatch is checked only where the primary
has something to compare; not for an attachment with no image view, nor for a depth format the rendering does not
have. Nothing on this GPU shows the mistake in the picture; what another driver draws, the specification does
not say.

Four more, each recorded in a process of its own and never run, since the layer speaks as `vkCmdExecuteCommands` is
recorded: the stencil format; the samples, where the rendering has only a depth or only a stencil attachment (the
depth-only rendering first with a secondary that matches it, to show that the layer then says nothing); and a
rendering begun `SUSPENDING` as well, its `CONTENTS` flag aside (`SUSPENDING` is Vulkan's other way to split a
rendering: one begun with it is taken up again by a later one begun `RESUMING`, usually in another command buffer):

@terminal renders/make.out 52-61

The samples are three rules, one for each kind of attachment: 06035 for colour (the 4-samples case above), 06036 for
depth and 06037 for stencil. And the secondary's own rendering flags, which FRG always leaves 0, must equal the
rendering's apart from `CONTENTS`: 06026.

## Step 3 · How it is begun, and how often it runs {background}

Two more mistakes, measured the same way: a secondary begun without `RENDER_PASS_CONTINUE`, and one secondary named
twice. Then the second case put right:

@terminal renders/make.out 23-31

A secondary run inside a rendering must have been begun with `RENDER_PASS_CONTINUE` (00096); one without it is for work
outside any rendering, a copy or a dispatch, and there it must not have it: that is the specification's rule
`VUID-vkCmdExecuteCommands-pCommandBuffers-00100`, which was not measured here. One secondary named twice in one
`vkCmdExecuteCommands` needs `SIMULTANEOUS_USE` (00093); with it, nothing was reported. And a primary is never run by
another (00088):

@terminal renders/make.out 38-39

## Step 4 · What a secondary is not given {background}

The specification (Vulkan-Docs 1.4.357) is short about the rest: "the secondary command buffer inherits no state from
the primary command buffer", and after `vkCmdExecuteCommands`, "all state of the primary command buffer is undefined".
One exception matters here: inside a rendering, "the render pass and subpass state is not disturbed by executing
secondary command buffers", so the rendering itself goes on, and the primary is still inside it. What a secondary
does have is what its own begin-info defines, which Step 2 listed. Measured, with a pipeline that draws one white triangle over the picture: bound, with its viewport and
scissor, in the primary before the secondary runs, and then in the secondary itself:

@terminal renders/make.out 32-37

The secondary that only drew was reported as it was recorded: "a valid pipeline must be bound" (08606). Let through,
this driver then drew white, as if the primary's pipeline were the secondary's, which a correct program cannot count on. A secondary binds what it uses;
the primary binds again after it, if it draws more.

@figure inherited

## Step 5 · Queries, and a feature this GPU lacks {background}

A query is a number the GPU counts between a begin and an end recorded around other commands, read back afterwards
([Lesson 81](lesson:81) teaches the two kinds named here, [Lesson 80](lesson:80) the timestamp kind). A primary may
have a query running around its rendering: an occlusion query, counting the samples that pass (exactly, when it is
begun with the flag `PRECISE`; without it, the count tells only zero from not zero), or a [[pipeline]]-statistics
query, counting such things as the runs of the vertex shader. Running a secondary inside one needs the device feature `inheritedQueries`, and the
secondary told so: `occlusionQueryEnable`, the query's flags, the statistics. The course's GPU has no
`inheritedQueries` (line 1):

@terminal renders/make.out 1-1

@terminal renders/make.out 46-51

So here no secondary can run while any query is active: "If the inheritedQueries feature is not enabled, commandBuffer
must not have any queries active" (00101); and one begun with `occlusionQueryEnable` is itself an error without the
feature (00056). The layer also reported 00102, the secondary's missing `occlusionQueryEnable`, which no secondary can
set here. With the feature, three rules follow, in the specification's words (00102 as the layer quoted it, in
`renders/words.out`; 00103 and 00104 from the registry the layer 1.4.357 comes with, `validusage.json`, not from a run):
the secondary
"must have been recorded with VkCommandBufferInheritanceInfo::occlusionQueryEnable set to VK_TRUE" (00102), "with
VkCommandBufferInheritanceInfo::queryFlags having all bits set that are set for the query" (00103), and with
"pipelineStatistics having all bits set that are set in the VkQueryPool the query uses" (00104). Those three were not
run here: the check of Step 10 tests them with made-up states only.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Commands/Secondary.cpp` (new) | the two inheritance structures, `BeginSecondary`, the two checks, `ExecuteSecondaries` | 7 to 11 |

The file starts as frg/src/README.md shows: the module's `Pch.hpp`, then its own header, `Commands/Secondary.hpp`. Its
six functions go inside the module's namespace, `FRG::Commands`, with a `using namespace FRG::Core;` line above it, for
`Result`, `Error` and `NameOf`.

`Secondary.hpp` is given, with `InheritedRendering`, `InheritedQueries` and `ActiveQueries`. It also declares
`InheritedRenderPass`, and a second `MakeInheritanceInfo` and a second `BeginSecondary` that take one: those two are
[Lesson 67](lesson:67)'s. Leave them unwritten; nothing calls them here. Run `TestEngine.bat 61`
(Linux: `./TestEngine.sh 61`) before writing anything. All 15 tests wait, for six functions:

@terminal sim/step-0.txt 36-49

Ten of the tests need no GPU; five need one.

# Part 3 · Build it

## Step 7 · What a secondary is told {quick} `VkCommandBufferInheritanceRenderingInfo MakeInheritanceRendering(const InheritedRendering& rendering) noexcept;   VkCommandBufferInheritanceInfo MakeInheritanceInfo(const InheritedQueries& queries, const VkCommandBufferInheritanceRenderingInfo* rendering) noexcept;`

@job
Two translations, from the framework's descriptions into Vulkan's structures. `MakeInheritanceRendering` turns an
`InheritedRendering` (the attachments a secondary will draw into) into a `VkCommandBufferInheritanceRenderingInfo`.
`MakeInheritanceInfo` turns an `InheritedQueries` (the queries it may run inside) into a
`VkCommandBufferInheritanceInfo`, with the rendering structure, or null, as its `pNext`. Both go in the new file
`Secondary.cpp`; neither calls Vulkan, and neither can fail.

@idea
1. **The rendering, field by field.** Step 2 listed what a secondary that draws is told: the colour attachments'
   formats, in order, the depth and stencil formats, the samples and the [[view]] mask. `MakeInheritanceRendering` puts
   each into its field of the Vulkan structure, and sets the structure's type, which Vulkan reads before anything else.
2. **Pointing, not copying.** The Vulkan structure holds no formats: it has a count and a pointer. The count is the
   vector's size, and the pointer is the vector's own memory, inside the `InheritedRendering` the caller gave. So that
   description must outlive the structure; the header says so ("keep it alive").
3. **The queries.** `MakeInheritanceInfo` says which of the primary's queries the secondary may run inside (Step 5):
   whether an occlusion query, with which flags, and which statistics (statistics may be named only where the device
   has the `pipelineStatisticsQuery` feature enabled, `VUID-VkCommandBufferInheritanceInfo-pipelineStatistics-00058`;
   Step 5's first line shows this GPU has it). Vulkan's `occlusionQueryEnable` is a `VkBool32`,
   a number, so the description's `bool` becomes one of Vulkan's two values, `VK_TRUE` or `VK_FALSE`.
4. **Nested through `pNext`.** The rendering structure extends the inheritance info: the info's `pNext` points at it.
   A secondary that runs outside any rendering, a copy or a fill, has only the outer structure, and a null `pNext`.
   Again a pointer, not a copy: the rendering structure must outlive the info.
5. **No render pass.** The info also has a render pass, a subpass and a framebuffer, for primaries that use render pass
   objects ([Lesson 67](lesson:67) adds a second `MakeInheritanceInfo` for those). The framework draws with dynamic
   rendering ([Lesson 21](lesson:21)), so they stay null: a structure made value-initialised starts with every field
   zero or null, and these are simply not set.
6. **Nothing can fail.** Both functions only fill a structure, so the header declares them `noexcept`, and they
   return the structures themselves, not a `Result`.

@plan
1. In `Secondary.cpp`, inside `FRG::Commands`, `MakeInheritanceRendering`: make a value-initialised
   `VkCommandBufferInheritanceRenderingInfo`, and set its type to
   `VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_RENDERING_INFO`.
2. Set its colour attachment count to the number of colour formats the description has, as a `uint32_t`, and its
   colour formats pointer to that vector's own data.
3. Copy the description's depth format, stencil format, samples and [[view]] mask into the fields of the same meaning.
   Return the structure.
4. `MakeInheritanceInfo`: make a value-initialised `VkCommandBufferInheritanceInfo`, set its type to
   `VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO`, and its `pNext` to the rendering pointer given.
5. Set `occlusionQueryEnable` to `VK_TRUE` when the queries' occlusion flag is set and `VK_FALSE` when not;
   `queryFlags` to the queries' occlusion flags; `pipelineStatistics` to their statistics. Return the structure, its
   render pass, subpass and framebuffer left null.

@rules
`sType` of each structure set | Vulkan reads a structure's type before anything else. The two first tests check both types, and the three drawing tests check them before they hand the structures to Vulkan. The rendering structure's type left unset is caught (renders/mutations.out, "rendering: sType not set").
`colorAttachmentCount` is the number of colour formats, and `pColorAttachmentFormats` the vector's own memory | the header: "pColorAttachmentFormats points into rendering: keep it alive". The test compares the pointer with the description's `colorFormats.data()`: a copy fails it. The pointer left out is caught, by the first test and by every test that draws (renders/mutations.out, "rendering: formats pointer lost").
`depthAttachmentFormat`, `stencilAttachmentFormat`, `rasterizationSamples` and `viewMask` copied as given | the header: "its count, formats, samples and [[view]] mask". The test sets each to a value of its own (`D32_SFLOAT`, `S8_UINT`, 4 samples, [[view]] mask 3) and reads each back. The stencil copied from the depth, and the samples left out, are each caught (renders/mutations.out, "rendering: stencil from depth", "rendering: samples lost").
`pNext` of the inheritance info is the rendering pointer given | the header: "with rendering (null outside rendering) as its pNext". The test checks both cases. Not chained, it is caught by the test and by every test that draws (renders/mutations.out, "info: rendering not chained").
`occlusionQueryEnable` is `VK_TRUE` or `VK_FALSE` from the queries' occlusion flag; `queryFlags` the occlusion flags; `pipelineStatistics` the statistics | Step 5: they say which of the primary's queries the secondary may run inside. The test sets all three and reads them back. Occlusion ignored, and the statistics left out, are each caught (renders/mutations.out, "info: occlusion ignored", "info: statistics lost").
no render pass, subpass or framebuffer | the header: "Its render pass, subpass and framebuffer stay null: the engine draws with dynamic rendering". The test checks that `renderPass` is `VK_NULL_HANDLE`. A render pass named is caught by that test, and by the three drawing tests: the layer 1.4.357 reports their secondaries' begin, "renderPass Invalid VkRenderPass Object 0x1", the made-up handle, and the tests' messenger (`VK_TRUE`) stops the call, so `BeginSecondary` fails (renders/mutations.out, "info: a render pass named"; that run's whole output is renders/mutation-runs/27.txt, and the layer's words are line 81 of renders/unguarded-runs/05.txt, the same mistake run with the tests' two guards off).

@checks

@hint
Value-initialise each structure (`{}`) so that every field you do not set is zero or null; then set `sType` and the
fields above. `size()` is a `size_t` and the count a `uint32_t`: `static_cast<uint32_t>`. The `VkBool32` comes from a
`?:` on the `bool`.

@pseudo
MakeInheritanceRendering(rendering):
    info = zeroed, sType = COMMAND_BUFFER_INHERITANCE_RENDERING_INFO
    colorAttachmentCount    = rendering.colorFormats.size()
    pColorAttachmentFormats = rendering.colorFormats.data()
    depthAttachmentFormat   = rendering.depthFormat
    stencilAttachmentFormat = rendering.stencilFormat
    rasterizationSamples    = rendering.samples
    viewMask                = rendering.viewMask
    return info

MakeInheritanceInfo(queries, rendering):
    info = zeroed, sType = COMMAND_BUFFER_INHERITANCE_INFO
    pNext                = rendering            (null outside rendering)
    occlusionQueryEnable = VK_TRUE if queries.occlusion else VK_FALSE
    queryFlags           = queries.occlusionFlags
    pipelineStatistics   = queries.statistics
    return info                                 (render pass stays null)

@mine

@seen

## Step 8 · Beginning a secondary {quick} `Core::Result<void> BeginSecondary(CommandBuffer& cb, const InheritedRendering* rendering, const InheritedQueries& queries = {}, VkCommandBufferUsageFlags usage = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);`

@job
Begin a secondary command buffer with what it inherits. `rendering` is the rendering it will run inside, or null for a
secondary that runs outside any rendering (a copy, a fill); `queries` are the queries it may run inside; `usage` the
begin flags the caller wants. The result is Lesson 59's `CommandBuffer::Begin`'s: success, or why the buffer could not
be begun.

@idea
1. **The two structures, from Step 7.** `MakeInheritanceRendering` gives the rendering structure, when a rendering is
   given; `MakeInheritanceInfo` gives the inheritance info, always, pointing at the rendering structure or at nothing.
2. **They live as long as the call.** `vkBeginCommandBuffer` reads both structures during the call and keeps nothing,
   so locals of this function will do (the header: "the stack will do"). But a local made inside an `if` is gone at
   that `if`'s end: the rendering structure is made where it lasts until the begin, and only filled when there is a
   rendering.
3. **Always an inheritance info.** A secondary's begin must have one, even one that runs outside any rendering:
   "If commandBuffer is a secondary command buffer, the pInheritanceInfo member of pBeginInfo must be a valid
   VkCommandBufferInheritanceInfo structure" (`VUID-vkBeginCommandBuffer-commandBuffer-00051`). Outside a rendering,
   its `pNext` is null.
4. **The flag follows the rendering.** A secondary run inside a rendering must be begun with `RENDER_PASS_CONTINUE`,
   and one run outside must not be (Step 3). Whether `rendering` is null is exactly that question, so the caller never
   has to remember the flag: it is added to the usage when a rendering is given, and only then.
5. **The begin itself.** `CommandBuffer::Begin` ([Lesson 59](lesson:59#step-16), Step 16) takes the usage and a
   pointer to the inheritance info, begins the buffer, and keeps its state: a secondary has the same lifecycle as any
   command buffer, and begins from Initial only. It returns a `Result<void>`, success or why not, which is this
   function's result as it is.

@plan
1. In `BeginSecondary`: make a value-initialised `VkCommandBufferInheritanceRenderingInfo` at the top of the function.
   If a rendering was given, fill it with `MakeInheritanceRendering` of that rendering.
2. Make the inheritance info with `MakeInheritanceInfo`: the queries, and a pointer to that rendering structure when a
   rendering was given, null when not.
3. If a rendering was given, add `VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT` to the usage.
4. Begin the buffer with its `Begin()`, given the usage and a pointer to the inheritance info, and return what it
   returns.

@rules
the inheritance info is passed whether or not `rendering` is given | `VUID-vkBeginCommandBuffer-commandBuffer-00051`, above. The test that begins a secondary with no rendering fails on any validation error. The info left out when there is no rendering is caught (renders/mutations.out, "begin: no inheritance outside rendering").
given a rendering: `usage` plus `RENDER_PASS_CONTINUE`, and the rendering structure in the info's `pNext` | the header: "plus RENDER_PASS_CONTINUE when rendering is given, since a secondary run inside rendering must be begun with it"; Step 3: without it, `VUID-vkCmdExecuteCommands-pCommandBuffers-00096`. The three drawing tests check it first, when the validation layer is installed (without it this check is skipped): they record a fill, never run, into a secondary `BeginSecondary` began with a rendering, and the layer must report it as a command inside a render pass (`VUID-vkCmdFillBuffer-renderpass`). The flag left out is caught by the three that way (renders/mutations.out, "begin: no RENDER_PASS_CONTINUE"). The rendering left out of the info is caught by the same three sooner: the layer 1.4.357 reports the begin itself, "pNext chain must include a VkCommandBufferInheritanceRenderingInfo structure" (`VUID-VkCommandBufferBeginInfo-flags-06002`), and the tests' messenger (`VK_TRUE`) stops the call, so `BeginSecondary` fails (renders/mutations.out, "begin: rendering not passed"; that run's whole output is renders/mutation-runs/09.txt, and the layer's words are line 68 of renders/unguarded-runs/04.txt, the same mistake run with the tests' two guards off).
no rendering: `usage` as given, without `RENDER_PASS_CONTINUE` | the header: "and must not otherwise". The test that begins a secondary with no rendering records a fill in it, runs it, and expects no validation error and the buffer's first word `0x61`. The flag added always is caught at the begin, before any fill: `RENDER_PASS_CONTINUE` with no render pass and no rendering structure is itself invalid (`VUID-VkCommandBufferBeginInfo-flags-06002`, the words of the row above). The layer 1.4.357 reports it, the tests' messenger (`VK_TRUE`) stops the call, and `BeginSecondary` fails, where the test stops (renders/mutations.out, "begin: RENDER_PASS_CONTINUE always"; that run's whole output is renders/mutation-runs/08.txt, the layer's words its line 47).

@checks The tests that pass at Step 9 are the next step's own. `BeginSecondary`'s tests pass at Step 11: every test that begins a secondary also runs it, with `ExecuteSecondaries`.

@hint
`CommandBuffer::Begin(usage, inheritance)` (Lesson 59, Step 16) takes the usage and a pointer to the inheritance info.
Declare the rendering structure before the `if`, so that its address is still good when the info points at it; a
structure made inside the `if` is gone at its closing brace. `usage` is a by-value parameter: you may add the flag to
it with `|=`.

@pseudo
inheritedRendering = zeroed VkCommandBufferInheritanceRenderingInfo
if rendering is given:
    inheritedRendering = MakeInheritanceRendering(*rendering)
info = MakeInheritanceInfo(queries,
           &inheritedRendering if rendering is given, else null)
if rendering is given:
    usage |= RENDER_PASS_CONTINUE
return cb.Begin(usage, &info)

@mine

@seen None of the tests of `BeginSecondary` passes yet at this step: the four that begin a secondary also run it, with `ExecuteSecondaries`, which Step 11 writes.
Before the drawing tests record anything, they check what Steps 7 and 8 build: the two structures' fields, without
Vulkan; and that a secondary `BeginSecondary` began has `RENDER_PASS_CONTINUE`, by recording a fill in it, never run,
which the layer must report as a command inside a rendering. A mistake there fails with a message that names the
function at fault. Measured without those two checks, with the layer 1.4.357 and the tests' messenger, which stops a
call the layer reports (`renders/unguarded.out`, with each run's whole output kept beside it): with a lost formats
pointer (`renders/unguarded-runs/01.txt`) or a sample count of 0 (`renders/unguarded-runs/02.txt`), the layer reports
the secondary's begin, the call is stopped, and `BeginSecondary` fails. A clear recorded into a secondary without
`RENDER_PASS_CONTINUE` is reported as it is recorded: "This call must be issued inside an active render pass"
(`renders/unguarded-runs/03.txt`, its line 85).
The same tests fail and nothing crashed, but the message is then the layer's, about Vulkan's structures, not about
your function.

## Step 9 · Checking the rendering {think} `std::vector<std::string> ValidateSecondaryInRendering(VkRenderingFlags primaryFlags, const InheritedRendering& primary, const InheritedRendering& secondary);`

@job
Before a secondary runs, say every way what it was told disagrees with the rendering it is to run in: `primaryFlags` and
`primary` are what the primary's `vkCmdBeginRendering` had, `secondary` what the secondary was begun with. One message
for each mismatch, each naming the VUID the validation layer would report, and none for a secondary that matches. No
Vulkan call; it compares numbers.

@idea
1. **Step 2's list, in the header's order.** The flags, then the colour attachment count, each colour format, the
   depth format, the stencil format, the samples and the [[view]] mask: the order `Secondary.hpp` gives, each with its VUID
   of `vkCmdExecuteCommands`. The figure is the list, with when each check is made.
2. **Everything, not the first.** A mismatch found does not stop the others: each that holds adds its message, so one
   run of the check names everything to fix. The list of messages is the answer, empty for a secondary that matches.
3. **The flags, two ways.** The rendering must have been begun with `CONTENTS_SECONDARY_COMMAND_BUFFERS` (06024). And
   the secondary's own rendering flags must equal the rendering's, `CONTENTS` aside (06026); `MakeInheritanceRendering`
   (Step 7) never sets the secondary's flags, so every secondary here is told 0, and any other flag of the rendering's
   is a mismatch.
4. **A count that differs stops the pairing.** With one attachment told and two rendered into, there is no second
   attachment to compare formats with: one message about the count says what to fix, and the formats are compared only
   when the counts agree.
5. **Only against something real.** Vulkan compares only where the rendering has something: an attachment with no
   image view (its format `UNDEFINED`), a depth or stencil format the rendering does not have, or samples where it has
   no attachment at all, have nothing to disagree with.
6. **The samples: one message, each kind's rule.** Step 2 measured the layer naming the samples rule by the kind of
   attachment the rendering has: 06035 for colour, 06036 for depth, 06037 for stencil. One message names every rule
   that applies, so it points at the one the layer reports.
7. **Messages that say what to fix.** Each names the VUID in full (`VUID-vkCmdExecuteCommands-` and its name), so a
   search finds the rule, and what each side has. A format is written by its name: `NameOf`, in `Core/VkNames.hpp`
   ([Lesson 05](lesson:5)), gives the name, or an empty text for a format it does not know, which is better written
   "format N" with its number than left blank.

@figure rendering_checks

@plan
1. In `ValidateSecondaryInRendering`: start an empty list of messages.
2. If the primary's flags lack `VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT`, add a message that says so and
   names VUID-vkCmdExecuteCommands-flags-06024.
3. Take the flags with that bit removed. If any bit is left, add a message giving them and naming
   VUID-vkCmdExecuteCommands-flags-06026.
4. If the two lists of colour formats differ in length, add a message with both counts, naming
   VUID-vkCmdExecuteCommands-colorAttachmentCount-06027. Otherwise, for each attachment whose primary format is not
   `VK_FORMAT_UNDEFINED` and differs from the secondary's, add a message beginning `"colour attachment "` and the
   attachment's index, with both formats' names, naming VUID-vkCmdExecuteCommands-imageView-06028. `NameOf` is
   declared in `Core/VkNames.hpp`, which neither `Pch.hpp` nor `Secondary.hpp` brings in: the file needs that header
   too.
5. If the primary has a depth format and the secondary's differs, add a message with both names, naming
   VUID-vkCmdExecuteCommands-pDepthAttachment-06029. The stencil the same way, naming
   VUID-vkCmdExecuteCommands-pStencilAttachment-06030.
6. Make the samples' list of rules, joined with `", "`: VUID-vkCmdExecuteCommands-pNext-06035 if any of the primary's
   colour formats is not `VK_FORMAT_UNDEFINED`, VUID-vkCmdExecuteCommands-pNext-06036 if it has a depth format,
   VUID-vkCmdExecuteCommands-pNext-06037 if it has a stencil format. If that list is not empty and the samples
   differ, add one message with both sample counts and the list in brackets.
7. If the [[view]] masks differ, add a message with both, naming VUID-vkCmdExecuteCommands-viewMask-06031.
8. Return the list.

@rules
each message names in full the VUID it breaks: `VUID-vkCmdExecuteCommands-` and its name | the header: "each message naming its VUID of vkCmdExecuteCommands"; it is what the layer reports, and points at the specification's words. The tests look for the VUID text in the messages, the test of 06024 for the whole of it. A VUID named short is caught (renders/mutations.out, "check: VUID named short").
`primaryFlags` without `VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT`: `flags-06024` | Step 2: a rendering that runs secondaries must say so when it begins. Flags 0 with matching attachments must give exactly one message. Not checked, it is caught (renders/mutations.out, "check: flags not checked").
`primaryFlags` with any other bit: `flags-06026` | the header: "the secondary's flags must equal the rendering's, CONTENTS aside, and MakeInheritanceRendering tells every secondary 0". `CONTENTS` with `SUSPENDING` must give exactly one message; `RESUMING` alone, without `CONTENTS`, two: 06024 and 06026. Not checked, it is caught (renders/mutations.out, "check: other flags not checked").
the colour attachment counts differ: `colorAttachmentCount-06027`, and no per-attachment message | the header: "A count that differs stops the per-attachment comparison: there is nothing to pair". One attachment against two must give exactly one message. The count not checked, and the formats paired after a count that differs, are each caught (renders/mutations.out, "check: count not checked", "check: pairing after a count mismatch").
counts equal: for each attachment `i` whose primary format is not `UNDEFINED` and differs, `imageView-06028`, with the text `colour attachment i` and both formats' names | the header: "for each colour attachment the primary has a format for". The test gives three attachments: 0 alike, 1 `UNDEFINED` in the primary, 2 different; it expects exactly one message, containing `colour attachment 2`, `VK_FORMAT_B8G8R8A8_UNORM` and `VK_FORMAT_R8G8B8A8_UNORM`, the names `NameOf` gives. `UNDEFINED` compared, and the index left out, are each caught (renders/mutations.out, "check: UNDEFINED compared", "check: format index lost").
the depth format, only when the primary has one, and it differs: `pDepthAttachment-06029`; the stencil the same: `pStencilAttachment-06030` | the header: "when the primary has one". The test gives a secondary told a depth format the primary lacks, and expects nothing; and a primary with a depth and a stencil the secondary was not told, and expects both. A depth compared without one, and the stencil not checked, are each caught (renders/mutations.out, "check: depth compared without one", "check: stencil not checked").
the samples, when the primary has any attachment (a colour format not `UNDEFINED`, a depth or a stencil) and they differ: one message, naming `pNext-06035` if it has a colour attachment, `pNext-06036` if a depth, `pNext-06037` if a stencil | the header: "in one message naming the rule of each kind it has". A primary with one colour, a depth and a stencil attachment, and a secondary told the same colour, no depth or stencil, 4 samples and [[view]] mask 1: exactly 4 messages (depth, stencil, samples, [[view]] mask), with 06035, 06036 and 06037 all named; a depth-only rendering, one message with 06036 and not 06035; a stencil-only one, 06037 and not 06035; no attachment at all, nothing. Samples compared with no attachment, and the colour rule named always, are each caught (renders/mutations.out, "check: samples with no attachment", "check: samples always the colour rule").
the [[view]] masks differ: `viewMask-06031` | Step 2's last field; compared always. Not checked, it is caught (renders/mutations.out, "check: [[view]] mask not checked").
the messages come in the header's order | the header: "In this order". No test reads the order, only which VUIDs appear and how many messages there are: the stencil's message before the depth's passes every test (renders/mutations.out, "check: stencil before depth (passes)"). Checked only by reading it.
it agrees with the layer | the GPU test records four secondaries, and for each a primary that runs it in a rendering of one RGBA8 attachment with one sample, and submits that primary: one secondary that matches, one told two attachments, one told BGRA, one told 4 samples. For each, a message from your check and an error from the layer must come together or not at all. For a mismatched one the layer reports `vkCmdExecuteCommands` as it is recorded and, with the tests' messenger (`VK_TRUE`), stops that call, so the driver never runs the secondary; only the matching one is run. The count not checked fails it too (renders/mutations.out, "check: count not checked"). It is skipped without the validation layer, and it needs `ExecuteSecondaries`, so it passes at Step 11.

@checks

@hint
A small function in an unnamed namespace that turns a `VkFormat` into its name, with `NameOf` from `VkNames.hpp` and
the "format N" fallback, keeps the format messages short. For "any other bit", mask `CONTENTS` out with
`~VkRenderingFlags(VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT)`: the cast makes the complement a 32-bit flags value, not
the `int` that `~` makes of an enum. `std::to_string` takes the numbers; a sample count is an enum, and
`static_cast<int>` says plainly that its number is meant.
Build the samples' list of VUIDs first, and add the message only when that list is not empty.

@pseudo
messages = empty
if CONTENTS not in primaryFlags: add "... (VUID-...-flags-06024)"
if primaryFlags has any bit besides CONTENTS:
    add "... (VUID-vkCmdExecuteCommands-flags-06026)"
if the two colour counts differ:
    add "... told N, the rendering has M (...colorAttachmentCount-06027)"
else for each attachment i:
    if primary's is not UNDEFINED and differs:
        add "colour attachment i: the secondary was told NAME,
             the rendering has NAME (VUID-...-imageView-06028)"
if primary has a depth format and they differ:  add "... -06029"
if primary has a stencil format and they differ: add "... -06030"
rules = the samples' VUIDs that apply, joined with ", ":
    "VUID-vkCmdExecuteCommands-pNext-06035" if a colour format
        is not UNDEFINED
    "...-pNext-06036" if a depth format
    "...-pNext-06037" if a stencil format
if rules not empty and the samples differ:
    add one message: both sample counts, then "(" rules ")"
if the view masks differ: add "... (VUID-...-viewMask-06031)"
return messages
    (each "..." names the VUID in full: VUID-vkCmdExecuteCommands-...)

@mine

@seen

## Step 10 · Checking the queries {think} `std::vector<std::string> ValidateInheritedQueries(const ActiveQueries& active, const InheritedQueries& secondary, bool inheritedQueriesFeature);`

@job
Before a secondary runs, say every way it may not run where the primary has queries active: `active` is what the
primary has running, `secondary` what the secondary was told it may run inside, and `inheritedQueriesFeature` whether
the device has the feature that allows it at all. One message for each rule broken, each naming its VUID; none when
no query is active, or when the secondary was told enough.

@idea
1. **Is any query active?** An occlusion query, or a [[pipeline]]-statistics query (any statistic). If not, there is
   nothing to inherit: no message, whether the device has the feature or not.
2. **Then: has the device the feature?** Without `inheritedQueries`, no secondary may run inside any query (00101,
   Step 5), and nothing the secondary says can change that; it may not even say it (00056). So one message, and stop.
   Step 5 measured the layer reporting 00102 as well; the header leaves it out, because no secondary can meet it
   without the feature: the message says what can be fixed.
3. **With the feature: three rules, each on its own.** Step 5's three, each about one thing the secondary must have
   been told: `occlusionQueryEnable` for an occlusion query (00102); all of that query's flags (00103); all of the
   active query's statistics (00104). Each that is broken adds its message, so one run names everything to fix.
4. **"All of the query's bits".** For the flags and the statistics, more in the secondary is fine, fewer is not. The
   bits the query has and the secondary lacks are the query's bits with the secondary's taken away: any left over is
   the problem.
5. **The flags belong to an occlusion query.** They are compared only when an occlusion query is active.
6. **Made-up states only.** The course's GPU has no `inheritedQueries` (Step 5), so no secondary runs inside a query
   here: the three rules are tested with made-up states, and were not run.

The figure is that order:

@figure query_checks

@plan
1. In `ValidateInheritedQueries`: start an empty list of messages. If no occlusion query is active and the active
   statistics are `0u`, return it.
2. If the device lacks the feature, add a message naming VUID-vkCmdExecuteCommands-commandBuffer-00101, and return
   the list.
3. If an occlusion query is active and the secondary was not told occlusion, add a message naming
   VUID-vkCmdExecuteCommands-commandBuffer-00102.
4. If an occlusion query is active and any of its flags is missing from the secondary's occlusion flags, add a message
   naming VUID-vkCmdExecuteCommands-commandBuffer-00103.
5. If any active statistic is missing from the secondary's statistics, add a message naming
   VUID-vkCmdExecuteCommands-commandBuffer-00104.
6. Return the list.

@rules
no occlusion query active and no statistics: no message, feature or not | there is nothing to inherit; the test checks both with and without the feature. Checking on regardless is caught (renders/mutations.out, "queries: nothing active, still checked").
any query active and no `inheritedQueriesFeature`: one message naming `commandBuffer-00101`, and stop | the header: "any query active without the feature (commandBuffer-00101), then stop". The test gives an occlusion query and a secondary told `occlusion`, and expects exactly one message; a statistics query alone must give one too. The feature not checked, no stop after the message, and a statistics query alone ignored, are each caught (renders/mutations.out, "queries: feature not checked", "queries: no stop without feature", "queries: statistics alone ignored").
with the feature, an occlusion query active and the secondary not told `occlusion`: `commandBuffer-00102` | "must have been recorded with VkCommandBufferInheritanceInfo::occlusionQueryEnable set to VK_TRUE" (Step 5). The test with an occlusion query, `PRECISE`, two statistics and a secondary told nothing expects 3 messages, naming 00102, 00103 and 00104. Not checked, it is caught (renders/mutations.out, "queries: occlusionQueryEnable not checked").
with the feature, an occlusion query whose flags are not all in the secondary's: `commandBuffer-00103` | "with VkCommandBufferInheritanceInfo::queryFlags having all bits set that are set for the query". The 3-message test needs it; not checked, it is caught (renders/mutations.out, "queries: flags not checked"). "All", not "any": an occlusion query has one flag, `PRECISE`, so a check for any bit in common gives the same answers here, and no test can tell them apart (renders/mutations.out, "queries: flags any, not all (passes)"). That part is checked only by reading it.
with the feature, statistics of the active query not all in the secondary's: `commandBuffer-00104` | "pipelineStatistics having all bits set that are set in the VkQueryPool the query uses". The test's query has two statistics: a secondary told those two and one more must give nothing, one told one of the two must give one message. "Any" in place of "all" is caught (renders/mutations.out, "queries: statistics any, not all").
the flags are compared only when an occlusion query is active | the header: "an occlusion query whose flags the secondary's do not all include". No test gives flags without an occlusion query, so comparing them anyway passes every test (renders/mutations.out, "queries: flags without an occlusion query (passes)"): checked only by reading it.

@checks

@hint
Two early `return`s, then three independent `if`s. "Not all of A's bits are in B" is `(A & ~B) != 0u`. The header,
`Secondary.hpp`, lists the order and the four VUIDs.

@pseudo
messages = empty
if not active.occlusion and active.statistics == 0: return messages
if not inheritedQueriesFeature:
    add "... no inheritedQueries
         (VUID-vkCmdExecuteCommands-commandBuffer-00101)"
    return messages
if active.occlusion and not secondary.occlusion:
    add "... (VUID-vkCmdExecuteCommands-commandBuffer-00102)"
if active.occlusion and
   (active.occlusionFlags & ~secondary.occlusionFlags) != 0:
    add "... (VUID-vkCmdExecuteCommands-commandBuffer-00103)"
if (active.statistics & ~secondary.statistics) != 0:
    add "... (VUID-vkCmdExecuteCommands-commandBuffer-00104)"
return messages

@mine

@seen

## Step 11 · Running them {quick} `Core::Result<void> ExecuteSecondaries(VkCommandBuffer primary, std::span<const VkCommandBuffer> secondaries);`

@job
Record into `primary` the running of the secondaries, in the order given: one `vkCmdExecuteCommands`. An empty list is
refused, with no call, as `InvalidArgument`.

@idea
1. **One call, for all of them.** `vkCmdExecuteCommands` takes the primary, a count and a pointer to the secondaries'
   handles, and runs them in that order (Step 1). A `std::span` already is a count and a pointer: one secondary or
   many, from a vector or an array, without a copy.
2. **The empty list, refused first.** Vulkan forbids a count of 0: "commandBufferCount must be greater than 0"
   (`VUID-vkCmdExecuteCommands-commandBufferCount-arraylength`). But only the layer says so, and only when it is on.
   Refused here, before the call, the caller hears it every time, from the framework's own function: an `Error` with
   the code `InvalidArgument` ([Lesson 10](lesson:10)).

@plan
1. In `ExecuteSecondaries`: if the span is empty, return an `Error` with `ErrorCode::InvalidArgument` and a text that
   says Vulkan requires at least one, without calling Vulkan.
2. Otherwise call `vkCmdExecuteCommands` with the primary, the span's size as a `uint32_t`, and its `data()`.
3. Return success.

@rules
an empty `secondaries` is `InvalidArgument`, and `vkCmdExecuteCommands` is not called | the header: "An empty list is refused, InvalidArgument, with no call". The test gives a real primary, begun, and an empty span; it requires a failure with code `InvalidArgument`, and no validation error, so a call made anyway fails it. The empty list allowed is caught (renders/mutations.out, "execute: empty allowed").
otherwise one `vkCmdExecuteCommands` with every secondary given, in order | the header: "vkCmdExecuteCommands(primary, the secondaries)". The two-thread test runs two secondaries and reads both halves of the picture back. A count of 1 whatever the span holds is caught (renders/mutations.out, "execute: one secondary only").

@checks Five tests start passing here: the empty list's, and the four that begin a secondary and run it, as Step 8's note said. One of the four, the agreement test, needs the validation layer: without it, it is reported as skipped.

@hint
`span.empty()`, `span.size()` (a `size_t`: cast it to `uint32_t`) and `span.data()`. `Error(ErrorCode::InvalidArgument,
text)` makes the refusal; `return {};` is success.

@pseudo
if secondaries is empty:
    return Error(InvalidArgument,
        "ExecuteSecondaries with no secondaries:
         Vulkan requires at least one")
vkCmdExecuteCommands(primary, secondaries.size(), secondaries.data())
return success

@mine

@seen The test of the empty list gives `ExecuteSecondaries` a real primary, begun and never submitted: a call made by
mistake is then the validation layer's report, "commandBufferCount must be greater than 0"
(commandBufferCount-arraylength), and a failed test. Measured with the mutation "execute: empty allowed": its whole
output is renders/mutation-runs/25.txt, the layer's words its line 30. A made-up handle in that place could crash the
whole run instead (not tried).

# Run the tests

## Step 12 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 61)
TestEngine.bat 61
REM this lesson and every one before it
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
skipped, and say so. The agreement test is skipped when the validation layer is not installed.

The maintainer's `renders/mutations.py` makes 36 small changes to the reference's code for this lesson, at least one
for each rule of Steps 7 to 11; `renders/mutations.out` shows which tests fail for each (its counts are out of 19:
TestCraft's 4 tests are linked beside this lesson's 15). Each run's whole output is kept too:
`renders/mutation-runs/00.txt` is the unchanged run's, and the files numbered 01 to 36 beside it are the mutations',
in the order of `renders/mutations.out`. 33 were caught by a test that
failed, and none crashed the run. The three not caught are the three the rules say no test can see: the messages of
Step 9 in another order; and, in Step 10, the occlusion query's flags tested for any bit in common instead of all (an
occlusion query has one flag, `PRECISE`, so the two tests are the same), and the flags compared with no occlusion query
active.

@box At work
One way a renderer that records on many threads uses them: a frame split into passes, a pass's draws into secondaries,
one a thread, run in order by the pass's primary. Each secondary binds its own pipeline and descriptor sets and sets its own dynamic
state: Step 4 is why. The checks of Steps 9 and 10 belong where the secondaries are planned, in debug builds; the
layer finds the same mistakes, but only when it is on, and this driver, the calls let through, drew the green through
each of the six that Step 2 ran.
@end

# Where this shows up next

- [Lesson 62](lesson:62) turns to the shader again: subgroups, and what they do for a reduction like Lesson 58's.
