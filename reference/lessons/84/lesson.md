lesson: 84
title: Conditional rendering
emoji: 🚦
kind: Engine
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps, each tested.

# Warm-up

One fixit from Lesson 83, about ten minutes. A colleague's mesh pool gives its first two meshes the right vertices,
and its third mesh vertices past the end of the pool. Before you open a hint, say what `firstIndex` counts and what
`vertexOffset` counts.

@fixit 83a

# Before you start

@outcome
Commands the GPU runs or skips by a value in a buffer, read when they run: `VK_EXT_conditional_rendering`. With the
value written on the GPU, from an occlusion query, an object is drawn only if its box was seen, and the CPU never
waits for the answer. Measured first, on the course's GPU: which commands a condition of 0 skips, what the flag that
inverts it does, the rules of the value's place, and the value written from a query. Then
`ConditionalRendering.cpp`: what the device supports, the rules as a check, the two commands, and a query's answer
made into a condition.

**Time:** about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then four steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A condition read on the GPU {background}

Lesson 81's occlusion culling read last frame's answers on the CPU, a frame late. Conditional rendering [[moves]] the
decision to the GPU: `vkCmdBeginConditionalRenderingEXT` names a buffer and an offset, and the commands up to
`vkCmdEndConditionalRenderingEXT` run only if the 32-bit value there, the predicate, is not 0. A flag turns the test
round: with `VK_CONDITIONAL_RENDERING_INVERTED_BIT_EXT`, "if the 32-bit predicate read from buffer memory at offset is
zero, the rendering commands are not discarded, and if non zero, then they are discarded". The predicate is read on
the GPU, when the condition and its commands run, not when they are recorded, so the GPU can write it earlier in the
same command buffer. Write it before the begin, and leave it alone until the end: "If the value of the predicate in
buffer memory changes while conditional rendering is active, the rendering commands may be discarded in an
implementation-dependent way. Some implementations may latch the value of the predicate upon beginning conditional
rendering while others may read it before every rendering command." (The specification's prose on this page is quoted
from Vulkan-Docs 1.4.357, and its validity rules, each with its VUID, from the registry of the same version.)

@figure condition

## Step 2 · Measured: draws inside a condition {background}

The triangle of [Lesson 83](lesson:83#step-2), Step 2, in each quadrant of a 64 by 64 target; draws 0 and 1 always,
draws 2 and 3 inside a condition on a buffer's first 32 bits (`renders/measure84.cpp`, run by `renders/make.sh`; its
output is in `renders/make.out`, and the layer's words for each rule it reported are in `renders/words.out`). The
run's first line says what measured it: validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU, reporting
Vulkan 1.4.318), with a message callback that returns `VK_FALSE` (Step 4 says what that changes):

@terminal renders/make.out 1-16

A predicate of 1 ran the two draws, 0 skipped them, and 0 inverted ran them again. A predicate of 256, whose lowest
byte is 0, ran them: it is the whole 32-bit value that is tested, not a byte or a bit of it. The specification says
the same: "If the 32-bit value at offset in buffer memory is zero, then the rendering commands are discarded, otherwise
they are executed as normal."

## Step 3 · Measured: other commands inside a condition of 0 {background}

A dispatch that writes 7, a fill of 9, and, inside the rendering, a clear of the colour attachment to draw 2's colour:

@terminal renders/make.out 17-21

The dispatch was skipped, its word still 0; the fill ran; the clear, a `vkCmdClearAttachments`, was skipped. So a
condition covers draws, dispatches and `vkCmdClearAttachments`, the clear of an attachment inside a rendering; a
transfer, here a fill, runs regardless. This is not one GPU's choice: the specification names exactly
these, "These rendering commands are limited to drawing commands, dispatching commands, and clearing attachments with
vkCmdClearAttachments within a conditional rendering block", and "Other rendering commands remain unaffected by
conditional rendering". Work that must happen whatever the predicate says goes outside the condition.

## Step 4 · Measured: a predicate from an occlusion query {background}

An occluder, top-left; a box in an occlusion query, top-left behind it or top-right in the open; the rendering ended,
the query's count copied into the predicate with `vkCmdCopyQueryPoolResults`, waiting for it on the GPU; a barrier,
or none; the rendering begun again; and the object, bottom-left, inside a condition on the predicate. Then three
predicates that break a rule:

@terminal renders/make.out 22-47

@figure from_query

The box behind the occluder passed 0 samples, and the object was skipped; in the open, 338, and it was drawn. Nothing
was read by the CPU. Each of these cases also prints what `vkQueueSubmit` returned for the command buffer, and the
pixels of each quadrant: the occluder is top-left, the box top-right when it is in the open, the object bottom-left,
and nothing is drawn bottom-right. Without the barrier the course's GPU drew the same and the layer, synchronization validation
on, said nothing: as in Lesson 82, Step 4, its silence is no proof, and the barrier stays. The layer (1.4.357) did
report the three broken rules: the usage (01982), an offset of 2 (01984), and an offset of 16 in 16 bytes, "offset
must be less than the size of buffer by at least 32 bits" (01983). This program's message callback returns `VK_FALSE`, which lets
each reported call through to the driver: so here each condition was begun anyway, and the GPU read something each
time (at the two bad offsets the draws were skipped; through the storage buffer they ran). The tests' callback
returns `VK_TRUE`, and then the layer stops the call it reported: the end of this step shows what that changes.

Then case 8, the box in the open with a barrier, three more times, each with one thing wrong:

@terminal renders/make.out 49-67

- **The copy's usage.** The predicate made with the conditional rendering usage alone, every rule of its place kept:
  the copy into it needs `TRANSFER_DST` too, "dstBuffer must have been created with the
  `VK_BUFFER_USAGE_TRANSFER_DST_BIT` usage flag set" (00825).
- **The feature.** A device made with the extension and without its `conditionalRendering` feature still has the two
  commands, but the barrier to the condition's read may not name its stage: "If the conditionalRendering feature is not
  enabled, dstStageMask must not contain `VK_PIPELINE_STAGE_2_CONDITIONAL_RENDERING_BIT_EXT`" (03931). In this case and
  the one before, with the reported call let through, the course's GPU copied and drew anyway.
- **A query never begun.** The box drawn with no query around it, so its query was reset and never begun: "All queries
  used by the command must have been made available by prior executed commands" (08752). With the call let through, the
  course's GPU did not wait for it: the copy wrote nothing, the predicate kept the bytes `0xEE` it was filled with, not 0, and the object was
  drawn. `WAIT` "specifies that Vulkan will wait for each query's status to become available", and a query never
  begun never becomes available: the specification forbids the copy (08752) rather than say what such a wait does.
  The layer's own words, before the rule: "vkCmdCopyQueryPoolResults(): Requesting a copy from query to buffer on
  VkQueryPool 0x... query 0: waiting on a query that has been reset and not issued yet" (layer 1.4.357, in
  `renders/case15.out`; the handle differs from run to run).

The same cases 10 to 15 again, the callback returning `VK_TRUE` as the tests' does (`STOP=1 bash make.sh`; its output
is `renders/stop.out`):

@terminal renders/stop.out 38-72

- **Cases 10 to 12.** The layer stopped the begin, so no condition was begun; the end then had no condition to end, and
  was reported too, "Conditional rendering must be active" (01985, with 01986 beside it). All four draws ran.
- **Case 13.** The copy was stopped, when it was recorded: the predicate kept its `0xEE` bytes, which are not 0, so
  the object was drawn. The rest of the command buffer ran: `vkQueueSubmit` returned `VK_SUCCESS`, and the occluder and
  the box were drawn too.
- **Case 14.** The same report, and the same picture as before.
- **Case 15.** 08752 is checked when the command buffer is submitted, not when the copy is recorded: the layer refused
  the whole `vkQueueSubmit`, which returned `VK_ERROR_VALIDATION_FAILED_EXT`, and nothing in the command buffer ran,
  not even the occluder: 0 pixels in every quadrant. The predicate kept its `0xEE` bytes because no copy ran.

So under the tests a broken rule does not run some other way: the begin, the copy or the whole submit the layer
reported is not made at all.

## Step 5 · What the framework decides {background}

- **Ask first**: the extension and its feature, as Lesson 78 asked for robustness; and whether a secondary command
  buffer can inherit a condition, which on the course's GPU it cannot. The device must be made with both, the
  extension and the feature (Step 4, case 14).
- **When commands run**, as a function of its own: the predicate not 0, unless inverted.
- **The predicate's place, checked**: the usage, the offset a multiple of 4, four bytes from it inside the buffer.
- **The two commands, loaded**: they are the extension's, so a device made without it has neither.
- **A query's answer made a predicate**: the copy, waiting on the GPU, and the barrier to the condition's read, in one
  call, recorded between two renderings.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Commands/ConditionalRendering.cpp` (new) | the support; when commands run; the predicate's place; the commands; a query to a predicate | 7 to 10 |

Start the file as frg/src/README.md shows: the Commands module's `Pch.hpp` first, then the headers it uses; the
definitions inside the module's namespace, `FRG::Commands`, and above it a `using namespace` line for each other module
the file names: Core (`Result`, `Error`) and Devices (`Device`).

`Commands/ConditionalRendering.hpp` is given, with `ConditionalSupport` and `ConditionalRendering`. Run
`TestEngine.bat 84` (Linux: `./TestEngine.sh 84`) before writing anything. All 8 tests wait, for seven functions:

@terminal sim/step-0.txt 3-22

# Part 3 · Build it

## Step 7 · What the device supports {quick} `ConditionalSupport QueryConditionalRendering(VkPhysicalDevice physical);   bool Executes(uint32_t predicate, bool inverted) noexcept;`

@job
Two small functions, in the new `frg/src/Commands/ConditionalRendering.cpp`. `QueryConditionalRendering` says what a
GPU supports of conditional rendering: whether it has the extension `VK_EXT_conditional_rendering`, and, if it has,
its two features, `conditionalRendering` and `inheritedConditionalRendering`. It returns them as a
`ConditionalSupport`. `Executes` says whether the commands inside a condition run, for a given predicate and flag
(Step 1). Neither can fail.

@idea
1. **The extension, asked for by name.** `vkEnumerateDeviceExtensionProperties` gives the list of every extension the
   GPU has: called once with no list, it says how many; called again with a list that long, it fills it. Whether
   `VK_EXT_conditional_rendering` is in that list is the first answer, and everything else hangs on it.
2. **Its features, only with it.** The two features live in `VkPhysicalDeviceConditionalRenderingFeaturesEXT`, a
   structure only a GPU with the extension knows. So, as `QueryRobustness` did for robustness in
   [Lesson 78](lesson:78#step-7), Step 7, ask for it only when the extension is there: chained into the `pNext` of a
   `VkPhysicalDeviceFeatures2`, which `vkGetPhysicalDeviceFeatures2` fills. Without the extension, return at once:
   `ConditionalSupport`'s defaults already say "none of it".
3. **Each feature from its own member.** The structure's `conditionalRendering` becomes the support's
   `conditionalRendering`, and its `inheritedConditionalRendering` the support's `inheritedConditionalRendering`. On
   the course's GPU they differ (Step 2, case 1: 1 and 0), which is how a test sees one read from the other.
4. **When commands run: one comparison.** `Executes` is Step 1's rule. The predicate counts as true when its whole
   32-bit value is not 0, not one byte or one bit of it (Step 2: 256, whose lowest byte is 0, ran the draws), and the
   inverted flag turns the answer round. Two truths that must differ is "not equal" between two `bool`s. It compares
   two values and cannot fail, which is why the header declares it `noexcept`.

@plan
1. In `QueryConditionalRendering`, start from a default `ConditionalSupport`: everything false.
2. Call `vkEnumerateDeviceExtensionProperties` for the GPU with no list, to learn the count; make a list of that many
   `VkExtensionProperties`, and call it again to fill the list.
3. If any name in the list is `VK_EXT_CONDITIONAL_RENDERING_EXTENSION_NAME` (compare with `std::strcmp`), set the
   support's extension flag. If none is, return the support as it is.
4. Make a `VkPhysicalDeviceConditionalRenderingFeaturesEXT` and a `VkPhysicalDeviceFeatures2`, each with its own
   `sType`, the first in the second's `pNext`, and call `vkGetPhysicalDeviceFeatures2` with the GPU and the second.
5. Set each of the support's two feature flags from the structure's member of the same name (true when it is
   `VK_TRUE`), and return the support.
6. In `Executes`, return whether "the predicate is not 0" differs from the inverted flag.

@rules
the support's `extension` is true exactly when `VK_EXT_conditional_rendering` is in the GPU's list of extensions | the rest hangs on it. The test lists the GPU's extensions itself and compares; never finding it is caught (`renders/mutations.out`).
the feature structure goes into `vkGetPhysicalDeviceFeatures2` only when the GPU has the extension; without it, both features are false | the structure is the extension's ([Lesson 78](lesson:78#step-7), Step 7: a structure only for an extension the device has). The test expects both false on a GPU without the extension. The course's GPU has it, so asking without it passes every test there (`renders/mutations.out`, "(passes)"): checked only by reading it.
with the extension, each feature is what the GPU reports, from its own member | the test asks Vulkan for the same structure and compares each. On the course's GPU `conditionalRendering` is 1 and `inheritedConditionalRendering` 0 (Step 2, case 1), so reading one from the other is caught, and so is never reading `conditionalRendering`; so is the structure asked for without its `sType`, whose features then read as false (the comparison fails; the layer said nothing of it) (`renders/mutations.out`).
no validation error | the test listens to the layer while it runs and fails on any error. The `VkPhysicalDeviceFeatures2` without its `sType` is caught by it: the layer reported "vkGetPhysicalDeviceFeatures2(): pFeatures->sType must be VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2" (`VUID-VkPhysicalDeviceFeatures2-sType-sType`, layer 1.4.357; `renders/mutations.out`, each run's whole output in `renders/mutations.kept.out`).
`Executes` is true for any predicate that is not 0, unless inverted; inverted, it is true only for 0 | Step 2: the flag turns the whole test round, nothing else, and a test of one byte or one bit would have skipped the draws on 256. The test tries 1, 256 and `0xFFFFFFFF` (run), 0 (skipped), 0 inverted (run) and 1 inverted (skipped); ignoring the flag, and testing the lowest bit alone, are caught (`renders/mutations.out`).

@checks The support test needs a GPU; without one it is skipped, and says so.

@hint
`vkEnumerateDeviceExtensionProperties` takes the GPU, `nullptr` for the layer, the count, and the list (`nullptr` the
first time). The features are a `VkPhysicalDeviceConditionalRenderingFeaturesEXT` in the `pNext` of a
`VkPhysicalDeviceFeatures2`; both need their `sType`. Return early when the extension is missing.

@pseudo
QueryConditionalRendering(physical):
    support = ConditionalSupport{}          (everything false)
    extensions = vkEnumerateDeviceExtensionProperties(physical)
                 (count first, then the list)
    if any name is VK_EXT_CONDITIONAL_RENDERING_EXTENSION_NAME:
        support.extension = true
    if not support.extension: return support
    conditional = { sType ..._CONDITIONAL_RENDERING_FEATURES_EXT }
    features2 = { sType ..._FEATURES_2, pNext = &conditional }
    vkGetPhysicalDeviceFeatures2(physical, &features2)
    support.conditionalRendering =
        conditional.conditionalRendering is VK_TRUE
    support.inheritedConditionalRendering =
        conditional.inheritedConditionalRendering is VK_TRUE
    return support

Executes(predicate, inverted):
    return (predicate != 0) != inverted

@mine

@seen

## Step 8 · The predicate's place {quick} `std::vector<std::string> ValidatePredicate(VkBufferUsageFlags usage, VkDeviceSize bufferSize, VkDeviceSize offset, bool writtenByCopy = false);`

@job
`ValidatePredicate` checks where a predicate is: a buffer made with `usage`, of `bufferSize` bytes, the predicate at
`offset`. When `writtenByCopy` is true, the caller will also copy into it with Step 10's function. It returns every
rule broken, one string a problem, each ending with the VUID the layer gives it, and an empty list when nothing is
wrong.

@idea
1. **Every rule checked, every problem collected.** The rules do not depend on one another. Step 4 measured the layer
   reporting each one, and, with the call let through, the GPU reading something anyway each time; under the tests'
   callback the call is not made at all. So none is safe to leave out, and a caller should hear of all of them at
   once: each check adds to a list, and none returns early.
2. **The usage.** The buffer must have been made with `VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT` (case 11): one
   bit, tested in the usage flags.
3. **The offset's alignment.** A multiple of 4 (case 10): the predicate is one 32-bit value.
4. **The room, and its trap.** Four bytes must fit from the offset to the end, "less than the size of buffer by at
   least 32 bits" (case 12). In a buffer of 16 bytes, an offset of 12 fits (bytes 12 to 15); 13 does not, nor 16. An
   offset of 100 does not fit either, but 16 minus 100 on unsigned numbers wraps round to a huge number that looks like
   plenty of room: so ask whether the offset is past the size before subtracting.
5. **The copy's usage, only when asked.** A predicate Step 10 copies a query's count into also needs
   `VK_BUFFER_USAGE_TRANSFER_DST_BIT` (case 13). It is a rule of the copy, not of the place: a predicate the CPU
   writes needs no copy, so this one is checked only when `writtenByCopy` is true.
6. **Words for a person, then the VUID.** Each problem says what is wrong, with its numbers, and ends with the VUID the
   layer gives it, in brackets, so its reader can look the rule up.

@plan
1. In `ValidatePredicate`, start an empty list of problems. Each check below adds one string to it when its rule is
   broken; none of them returns.
2. If the usage lacks `VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT`, add a problem saying so, ending
   `"(VUID-VkConditionalRenderingBeginInfoEXT-buffer-01982)"`.
3. If the offset is not a multiple of 4, add a problem naming the offset, ending
   `"(VUID-VkConditionalRenderingBeginInfoEXT-offset-01984)"`.
4. If the offset is past the buffer's size, or (asked only when it is not) the size minus the offset is less than 4,
   add a problem naming the offset and the size, ending `"(VUID-VkConditionalRenderingBeginInfoEXT-offset-01983)"`.
5. If `writtenByCopy` is true and the usage lacks `VK_BUFFER_USAGE_TRANSFER_DST_BIT`, add a problem saying that a copy
   into the buffer needs that usage, ending `"(VUID-vkCmdCopyQueryPoolResults-dstBuffer-00825)"`.
6. Return the list.

@rules
a usage without `VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT` is a problem ending `(VUID-VkConditionalRenderingBeginInfoEXT-buffer-01982)` | measured (Step 4, case 11): the layer reported it, and with the call let through the GPU read the predicate anyway. The test passes a storage buffer; not checking it is caught (`renders/mutations.out`).
an offset that is not a multiple of 4 is a problem ending `(VUID-VkConditionalRenderingBeginInfoEXT-offset-01984)` | measured (case 10): reported, and with the call let through the GPU read something. The test uses an offset of 2; not checking it is caught (`renders/mutations.out`).
an offset with fewer than 4 bytes from it to the end, or past the end, is a problem ending `(VUID-VkConditionalRenderingBeginInfoEXT-offset-01983)`; the last 4 bytes are a valid place | "offset must be less than the size of buffer by at least 32 bits": the value is 4 bytes from the offset. Measured (case 12): an offset of 16 in 16 bytes. The test expects offsets 16, 13 and 100 in 16 bytes reported, and 12 not; "4 bytes are not enough" and "only an offset at or past the end" are both caught (`renders/mutations.out`).
the room test asks whether the offset is past the size first | the size minus a larger offset would wrap below 0, to a huge number. The test's offset of 100 in 16 bytes catches the room test without it, and so does its count of problems at an offset of 18 (`renders/mutations.out`).
with `writtenByCopy`, a usage without `VK_BUFFER_USAGE_TRANSFER_DST_BIT` is a problem ending `(VUID-vkCmdCopyQueryPoolResults-dstBuffer-00825)`; without `writtenByCopy`, it is never checked | Step 4, case 13: Step 10's copy into the predicate needs it, a rule of the copy, not of the place. The test expects nothing for the conditional rendering usage alone, then exactly this one problem with `writtenByCopy`, and nothing when both usages are there. Never checking it, and checking it always, are both caught (`renders/mutations.out`).
every rule is checked, and the problems are collected | Step 4: the layer reports each, and with the call let through the GPU read something each time, so none is safe to leave. The test expects 3 problems for a storage buffer at an offset of 18 in 16 bytes, and 4 with `writtenByCopy`; stopping at the first problem is caught (`renders/mutations.out`).
a predicate in the right place gives an empty list | a check that fires on a correct predicate teaches its reader to ignore it. The test puts one at offsets 0 and 12 of 16 bytes, with both usages.
the text before the VUID says what is wrong, with its numbers | it is read by a person. The tests look only for the VUIDs: the number for the first three, the whole `(VUID-vkCmdCopyQueryPoolResults-dstBuffer-00825)` with its brackets for the copy's. The offset's message (01984) without its number passes every test (`renders/mutations.out`, "(passes)"), and the tests read no number in any message: the numbers are checked only by reading them.

@checks

@hint
Each rule is an `if` that appends; there is no early `return`. Test a usage bit with `&` against the bit and compare with
0. `std::to_string` turns the offset and the size into text for the message.

@pseudo
problems = empty list
if usage lacks CONDITIONAL_RENDERING_BIT_EXT:
    add "the buffer was made without
        VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT
        (VUID-VkConditionalRenderingBeginInfoEXT-buffer-01982)"
if offset % 4 != 0:
    add "an offset of N, not a multiple of 4
        (VUID-VkConditionalRenderingBeginInfoEXT-offset-01984)"
if offset > bufferSize or bufferSize - offset < 4:
    add "an offset of N in a buffer of M bytes: no 32-bit value fits
        (VUID-VkConditionalRenderingBeginInfoEXT-offset-01983)"
if writtenByCopy and usage lacks TRANSFER_DST_BIT:
    add "the buffer was made without VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        which a copy into it needs
        (VUID-vkCmdCopyQueryPoolResults-dstBuffer-00825)"
return problems
(each "add" is one string; the line breaks here are only the box's)

@mine

@seen

## Step 9 · The commands {quick} `static Core::Result<ConditionalRendering> Load(const Devices::Device& device);   void Begin(VkCommandBuffer cmd, VkBuffer buffer, VkDeviceSize offset, bool inverted = false) const;   void End(VkCommandBuffer cmd) const;`

@job
`ConditionalRendering::Load` finds the extension's two commands on a device, and fails with `FeatureUnsupported` on a
device made without the extension. `Begin` records the start of a condition on the predicate at `offset` in `buffer`,
inverted or not; `End` records its end. Called on a `ConditionalRendering` that `Load` did not make, which holds no
commands, `Begin` and `End` report the bug and record nothing.

@idea
1. **Commands the loader does not hand out.** The two commands belong to the extension, so the device is asked for
   each by name: `vkGetDeviceProcAddr`, given the device's `VkDevice` (`Handle()`), returns a generic function pointer
   to cast to the command's own type, or null when the device was made without the extension. `SetObjectName` asked
   for `vkSetDebugUtilsObjectNameEXT` this way in [Lesson 15](lesson:15#step-11), Step 11, and `ExportMemoryFd` for
   `vkGetMemoryFdKHR` in [Lesson 79](lesson:79#step-9), Step 9. That null is the answer to "can this device do it".
2. **Both, or an error.** Either one null is `FeatureUnsupported`. Half the pair is no use: a condition begun and never
   ended is an error when the command buffer ends, "Conditional rendering must not be active"
   (`VUID-vkEndCommandBuffer-None-01978`).
3. **What `Load` cannot see.** A device made with the extension and without its `conditionalRendering` feature still
   has both commands (Step 4, case 14; the header says so too), so `Load` succeeds there; but the device may not use
   them, nor Step 10's barrier (`VUID-VkMemoryBarrier2-dstStageMask-03931`). For the commands that is the
   specification's general rule of features, "If a feature is supported by a physical device, it must be enabled when
   creating a VkDevice in order to use its associated functionality with that VkDevice": no rule of the begin or of
   the end names the feature, and in case 14 the layer reported the barrier's stage alone, not the begin or the end.
   Making the device with the feature is the caller's, as the tests' device is (below).
4. **Begin: one structure, one call; End: one call.** `Begin` fills a `VkConditionalRenderingBeginInfoEXT` with the
   buffer, the offset and the flag, and calls the loaded begin; `End` calls the loaded end.
5. **A guard against an object `Load` did not make.** The class holds the two pointers, null until `Load` fills them,
   so a `ConditionalRendering` made any other way holds two nulls, and a call through one would end the program. So
   each of `Begin` and `End` first checks its pointer: `FRG_ASSERT` reports the bug, and a `return` after it keeps
   the call from happening. By default a failed assertion aborts; a handler that returns, as a test's does, lets the
   program carry on ([Lesson 05](lesson:5#step-18), Step 18's `SetAssertHandler`), and then the `return` is what
   matters.

The draw test of this step is the first to use the commands, so it makes its device with the extension and the
feature (`MakeConditionalKit` in `Test84Conditional.cpp`):

```
    static VkPhysicalDeviceConditionalRenderingFeaturesEXT features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CONDITIONAL_RENDERING_FEATURES_EXT};
    features.conditionalRendering = VK_TRUE;
    return FRG::Test::MakeKit([](DeviceBuilder& b) {
        b.AddRequiredExtension(VK_EXT_CONDITIONAL_RENDERING_EXTENSION_NAME).AddExtensionStruct(&features);
    });
```

`static` so that the lambda, which captures nothing, can name the structure. A static also outlives the build of the
device, as it must: `AddExtensionStruct` keeps only the pointer.

@plan
1. In `ConditionalRendering::Load`, make a `ConditionalRendering`: its two pointers start null.
2. Ask `vkGetDeviceProcAddr`, with the device's handle, for `"vkCmdBeginConditionalRenderingEXT"`; cast the answer to
   `PFN_vkCmdBeginConditionalRenderingEXT` and keep it in the object's `begin_`. Do the same for
   `"vkCmdEndConditionalRenderingEXT"`, cast to `PFN_vkCmdEndConditionalRenderingEXT`, into `end_`.
3. If either is null, return the error `FeatureUnsupported` with the detail
   `"the device was made without VK_EXT_conditional_rendering"`; otherwise return the object.
4. In `Begin`: if `begin_` is null, fail `FRG_ASSERT` on it with the message
   `"ConditionalRendering::Begin on an object Load did not make"`, and return.
5. Otherwise fill a `VkConditionalRenderingBeginInfoEXT`: its `sType`, the buffer, the offset, and as its flags
   `VK_CONDITIONAL_RENDERING_INVERTED_BIT_EXT` when inverted, `0u` when not. Call `begin_` with the command buffer and
   it.
6. In `End`: the same guard on `end_`, with the message `"ConditionalRendering::End on an object Load did not make"`;
   then call `end_` with the command buffer.

@rules
`Load` asks `vkGetDeviceProcAddr` for `vkCmdBeginConditionalRenderingEXT` and `vkCmdEndConditionalRenderingEXT`, and either one null is the error `FeatureUnsupported` | the commands are the extension's: a device made without it gives null for both. The test makes a device without the extension and checks the error's code; no check at all is caught. On the course's GPU such a device had neither command (`renders/make.out`, case 16: "a device made without the extension: vkCmdBeginConditionalRenderingEXT null, vkCmdEndConditionalRenderingEXT null"), so checking only the begin passes every test (`renders/mutations.out`, "(passes)"): checking both is checked only by reading it.
`Begin` records a `VkConditionalRenderingBeginInfoEXT` of `buffer` and `offset`, its flags `VK_CONDITIONAL_RENDERING_INVERTED_BIT_EXT` when `inverted` and 0 otherwise | the draw test puts 0 and 1 at offsets 0 and 4 of an 8-byte predicate, draws inside a condition on each and on the 0 inverted, and expects the draw on 0 to cover no pixel, the other two 64 each, and the draw outside any condition 64. The flag ignored and the offset taken as 0 are both caught (`renders/mutations.out`).
`End` records the end through the loaded command | the draw test ends each of its three conditions, and fails on any validation error: a condition left active is one when the command buffer ends (`VUID-vkEndCommandBuffer-None-01978`). An `End` that records nothing is caught: the layer reported 01978 at `vkEndCommandBuffer` (and "Conditional rendering must not already be active", `VUID-vkCmdBeginConditionalRenderingEXT-None-01980`, at the next begin), `vkEndCommandBuffer` returned an error under the tests' callback, and both GPU tests failed with "the commands did not run" (`renders/mutations.out`; the words in `renders/mutations.kept.out`).
`Begin` and `End`, called on an object `Load` did not make, fail a `FRG_ASSERT` and return without recording | the header: "On an object Load did not make (no commands): FRG_ASSERT, and nothing is recorded". A call through a null pointer would end the whole program. No test makes such an object: with the guard missing, the test itself would crash every test after it. Without the `return`, every test passes (`renders/mutations.out`, two "(passes)"): checked only by reading it.

@checks Both tests need a GPU, and the draw test one with conditional rendering; elsewhere they are skipped, and say
so. The draw test's device is made with the extension and the feature (the code is in The idea above). If they say
"the GPU lacks conditional rendering" on a GPU that has it, as the course's does, Step 7's support is wrong: the tests
ask it.

@hint
`vkGetDeviceProcAddr` returns a generic function pointer: `reinterpret_cast` it to the command's own pointer type.
`Load` is a member, so it can fill the private `begin_` and `end_` of a local `ConditionalRendering` and return it.
The flag field is a `VkConditionalRenderingFlagsEXT`: a cast of the bit to it lets the two sides of `?:` have one type.

@pseudo
Load(device):
    out = ConditionalRendering{}
    out.begin_ = vkGetDeviceProcAddr(device.Handle(),
                     "vkCmdBeginConditionalRenderingEXT"), cast
    out.end_   = vkGetDeviceProcAddr(device.Handle(),
                     "vkCmdEndConditionalRenderingEXT"), cast
    if either is null:
        return Error(FeatureUnsupported,
            "the device was made without VK_EXT_conditional_rendering")
    return out

Begin(cmd, buffer, offset, inverted):
    if begin_ is null:
        FRG_ASSERT(begin_ != nullptr,
            "ConditionalRendering::Begin on an object Load did not make")
        return
    info = { sType, buffer, offset,
             flags = INVERTED_BIT if inverted else 0 }
    begin_(cmd, &info)

End(cmd):
    if end_ is null:
        FRG_ASSERT(end_ != nullptr,
            "ConditionalRendering::End on an object Load did not make")
        return
    end_(cmd)

@mine

@seen

## Step 10 · A query's answer as a predicate {think} `void RecordPredicateFromOcclusion(VkCommandBuffer cmd, VkQueryPool pool, uint32_t query, VkBuffer predicate, VkDeviceSize offset);`

@job
`RecordPredicateFromOcclusion` records, outside any rendering, the two things that turn an occlusion query's answer
into a predicate on the GPU: query `query` of `pool` copied into `predicate` at `offset` as one 32-bit value, the copy
waiting on the GPU for the query's result; then the barrier from that copy's write to conditional rendering's read.
Draws begun after it, inside a condition on that predicate, run only if the query's draws passed a sample. It returns
nothing: it only records.

@idea
1. **The GPU writes the predicate for itself.** Step 4's figure is the whole idea: the query's count is copied into the
   predicate in the same command buffer, and decides the draws after it. The CPU never waits, and never reads.
2. **The copy: one query, 32 bits, waiting on the GPU.** `vkCmdCopyQueryPoolResults` copies query results into a
   buffer, as 32-bit values or, with `VK_QUERY_RESULT_64_BIT`, 64-bit ones. The predicate is 32 bits, so no 64-bit
   flag: a 64-bit result would put its high half where the next predicate is. `VK_QUERY_RESULT_WAIT_BIT` makes the
   copy wait, on the GPU, for the count: it "specifies that Vulkan will wait for each query's status to become
   available".
3. **The barrier: the condition reads what the copy wrote.** So the read must be ordered after the write: one
   `VkMemoryBarrier2`, from the copy stage's transfer write to the conditional rendering stage's conditional rendering
   read, in a `VkDependencyInfo`, recorded with `vkCmdPipelineBarrier2`: the shape of the barrier that
   `RecordHostReadBarrier` records ([Lesson 26](lesson:26#step-15), Step 15), with other stages and accesses. Step 4
   measured the GPU drawing right without it, and the layer, synchronization validation on, saying nothing; its
   silence is no proof, and the barrier stays.
4. **What this function cannot see is the caller's.** Four rules of the specification, which the tests keep; the
   header's brief names the first, and lists the other three: the call is recorded outside any rendering, because the
   copy is a transfer ("This command must only be called outside of a render pass instance",
   `VUID-vkCmdCopyQueryPoolResults-renderpass`), so the caller ends its rendering before it and begins it again after;
   the predicate is made with `TRANSFER_DST` usage too (Step 4, case 13;
   `VUID-vkCmdCopyQueryPoolResults-dstBuffer-00825`; Step 8's `ValidatePredicate` with `writtenByCopy` checks it); the
   device is made with the `conditionalRendering` feature, which the barrier's stage needs (case 14;
   `VUID-VkMemoryBarrier2-dstStageMask-03931`; the tests' device is, by the code quoted in Step 9); and the query was
   begun and ended before the copy (case 15: a query reset and never begun is never available, "All queries used by
   the command must have been made available by prior executed commands", `VUID-vkCmdCopyQueryPoolResults-None-08752`;
   with the call let through, the course's GPU did not wait for it, the copy wrote nothing, and the object was drawn;
   with the tests' callback, the whole submit was refused, and nothing was drawn).

@figure from_query

@plan
1. In `RecordPredicateFromOcclusion`, record `vkCmdCopyQueryPoolResults` with the command buffer, the pool, the first
   query `query` and a count of `1u`, the predicate buffer and the offset, a stride of `4u`, and as its flags
   `VK_QUERY_RESULT_WAIT_BIT` alone.
2. Fill a `VkMemoryBarrier2` with its `sType`: source stage `VK_PIPELINE_STAGE_2_COPY_BIT`, source access
   `VK_ACCESS_2_TRANSFER_WRITE_BIT`, destination stage `VK_PIPELINE_STAGE_2_CONDITIONAL_RENDERING_BIT_EXT`,
   destination access `VK_ACCESS_2_CONDITIONAL_RENDERING_READ_BIT_EXT`.
3. Put it in a `VkDependencyInfo`, with its `sType`, as its one memory barrier, and record that with
   `vkCmdPipelineBarrier2`. There is nothing to return.

@rules
one query, `query`, is copied into `predicate` at `offset`, with a stride of 4, as a 32-bit value: `VK_QUERY_RESULT_64_BIT` is not in the flags | the predicate is 32 bits; a 64-bit result would put its high half in the next predicate. The test fills an 8-byte predicate with `0xEE`, copies a box in the open to offset 0 and a box out of sight to offset 4, reads back 64 (the box's 8 by 8 pixels) and 0, and fails on any validation error. Copying to offset 0 is caught; so is copying 64-bit values, which the layer reports at once: "dstOffset (4) is not a multiple of 8" (`VUID-vkCmdCopyQueryPoolResults-flags-00823`, layer 1.4.357; `renders/mutations.out`, the words in `renders/mutations.kept.out`).
the flags are `VK_QUERY_RESULT_WAIT_BIT` | it waits on the GPU, for the query's draws; the CPU waits for nothing. Without it, a copy of a count that is not ready yet writes nothing. Leaving it out was caught in 9 of 10 runs of that change alone on 21 November (`renders/nowait.out`) and in 6 of 10 on 23 November (`renders/nowait2.out`). It was missed in the whole run of 23 November (`renders/mutations.out`). In each of the 6 caught runs of 23 November, the test read back 4008636142, not 64: that is `0xEEEEEEEE`, the four `0xEE` bytes it had filled the predicate with (`renders/nowait2.kept.out`). In the other runs every test passed: the count happened to be ready when the copy ran, and was written. Whether it is ready in time is the GPU's timing, so the tests catch the mistake most times, not every time; the flag, not luck, is the rule.
after the copy, one `VkMemoryBarrier2`: from `VK_PIPELINE_STAGE_2_COPY_BIT` and `VK_ACCESS_2_TRANSFER_WRITE_BIT` to `VK_PIPELINE_STAGE_2_CONDITIONAL_RENDERING_BIT_EXT` and `VK_ACCESS_2_CONDITIONAL_RENDERING_READ_BIT_EXT`, recorded with `vkCmdPipelineBarrier2` | the condition reads what the copy wrote, so the read must be ordered after the write. Step 4: the GPU drew right without it, and the layer, synchronization validation on, said nothing; its silence is no proof, and the barrier stays. No test can see it missing (`renders/mutations.out`, "(passes)"): checked only by reading it.

@checks It needs a GPU with conditional rendering; elsewhere it is skipped, and says so.

@hint
`vkCmdCopyQueryPoolResults` takes the command buffer, the pool, the first query and how many, the buffer, its offset,
the stride between results, and the flags. The barrier is a `VkMemoryBarrier2` inside a `VkDependencyInfo`, as
Lesson 26, Step 15's `RecordHostReadBarrier` records one; both structures need their `sType`.

@pseudo
vkCmdCopyQueryPoolResults(cmd, pool, first = query, count = 1,
                          predicate, offset, stride = 4,
                          flags = VK_QUERY_RESULT_WAIT_BIT)
barrier = VkMemoryBarrier2 {
    src: COPY stage,                  TRANSFER_WRITE access
    dst: CONDITIONAL_RENDERING stage, CONDITIONAL_RENDERING_READ access }
dependency = VkDependencyInfo { one memory barrier: &barrier }
vkCmdPipelineBarrier2(cmd, &dependency)

@mine

@seen

# Run the tests

## Step 11 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 84)
TestEngine.bat 84
REM this lesson and every one before it
TestEngine.bat 84 upto
```

@tests
The support is what Vulkan reports for it | support
Commands run on a predicate that is not 0, or inverted, on 0 | when
A predicate in the right place has no problem | right
A buffer made without the usage, a misaligned offset and one past the end are reported | the rules
A predicate a copy writes needs TRANSFER_DST usage too | 00825
A device made without the extension has no commands to load | no extension
Draws inside a condition run as the predicate says, and those outside always | on the GPU
A predicate written from an occlusion query decides a draw with no CPU read | from a query

**Done when** all 8 pass, and `TestEngine.bat 84 upto` passes too. Four need a GPU, and the last two one with
conditional rendering; elsewhere they are skipped, and say so.

The maintainer made 28 small changes to the reference implementation's code for this lesson, one at a time, and ran
these tests on each (`renders/mutations.py`; its output, `renders/mutations.out`, 12 tests in each run: the 8 here and
the 4 of TestCraft.cpp, linked into every run; 10 in the four runs where a broken `QueryConditionalRendering` made
the two draw tests skip themselves. The whole output of each run is in `renders/mutations.kept.out`, run on
23 November 2026). Each
of the 21 changes that breaks a rule the tests can see in every run was caught by at least one test. One more, `WAIT`
left out of the copy (Step 10, marked "(timing)"), was missed in the run of 23 November, and caught in 9 of 10 runs of
that change alone on 21 November (`renders/nowait.out`) and in 6 of 10 on 23 November (`renders/nowait2.out`): whether
the query's count is ready when the copy runs is the GPU's timing. The six marked
"(passes)" were not caught, and the steps say so where their rules are:

- **The barrier left out** (Step 10), which Step 4 measured making no difference here.
- **The feature structure asked for without the extension** (Step 7): the course's GPU has the extension, so the
  structure is always asked of a GPU that knows it.
- **`Load` checking only the begin command** (Step 9): on the course's GPU a device made without the extension had
  neither command (`renders/make.out`, case 16), so checking one found the same as checking both.
- **`Begin` and `End` without the `return` of their guard** (Step 9): no test calls them on an object `Load` did not
  make, because with the guard missing that test would crash every test after it.
- **The offset's message without its number** (Step 8): the tests look only for the VUIDs.

@box At work
GPU occlusion culling often ends this way: each object's box is drawn in a query, the answers are copied into
predicates on the GPU, and each object's draw sits inside a condition on its own. The CPU records every draw and
decides none; the GPU skips what was hidden in the same frame. Lesson 86 builds culling with a depth pyramid instead.
@end

# Where this shows up next

- [Lesson 85](lesson:85) is compute frustum culling.
