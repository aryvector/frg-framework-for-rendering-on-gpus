lesson: 82
title: Indirect command buffers
emoji: 📨
kind: Engine
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then three steps, each tested.

# Warm-up

One fixit from Lesson 81, about ten minutes. A colleague's overlay shows a dispatch doing no work and a vertex shader
running 1024 times, with no draw at all. Before you open a hint, say in which order a statistics query writes its
values.

@fixit 81a

# Before you start

@outcome
Draws whose numbers are read from a buffer instead of passed in the call: `vkCmdDrawIndirect`. The CPU records one
call; how many draws it makes, and of what, is in GPU memory, where a compute shader can write it. Measured first, on
the course's GPU: sixteen draws from one call, each placing itself; what the validation layer checks of a call and
what its usual checks cannot see; commands written on the GPU, with and without a barrier; and the CPU's time for
many draws against one indirect call. Then `IndirectCommands.cpp`: the device's limits, every rule of Step 3 on a
call's numbers as a check, and commands that identify themselves.

**Time:** about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then three steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A draw read from a buffer {background}

`vkCmdDraw` takes four numbers: vertices, [[instances]], the first vertex, the first [[instance]]. `vkCmdDrawIndirect` takes a
buffer instead, an offset, a count and a stride, and reads the four numbers of each draw from the buffer when the
command runs: "The members of VkDrawIndirectCommand have the same meaning as the similarly named parameters of
vkCmdDraw." The buffer can be written by the CPU, or by a shader in the same frame.

@figure layout

Two features decide how much one call can do. `multiDrawIndirect`: without it, "the drawCount parameter to the
vkCmdDrawIndirect and vkCmdDrawIndexedIndirect commands must be 0 or 1", and "The maxDrawIndirectCount member of the
VkPhysicalDeviceLimits structure must also be 1 if this feature is not supported". And `drawIndirectFirstInstance`:
without it, "the firstInstance member of all VkDrawIndirectCommand and VkDrawIndexedIndirectCommand structures that are
provided to the vkCmdDrawIndirect and vkCmdDrawIndexedIndirect commands must be 0" (the specification's page for
`VkPhysicalDeviceFeatures`). The first [[instance]] matters because it is how a draw knows which it is: it arrives in the
vertex shader as `gl_InstanceIndex`.

## Step 2 · Measured: sixteen draws from one call {background}

A 64 by 64 target. Draw i is an 8 by 8 square placed by `gl_InstanceIndex` at (16 (i % 4), 16 (i / 4)), its red
channel i + 1, so the picture says which draw put each pixel there. Sixteen commands in one buffer, one
`vkCmdDrawIndirect` of 16 (`renders/measure82.cpp`, run by `renders/make.sh`; everything it printed is in
`renders/make.out`, and the layer's words for each report in `renders/words.out`). Its first line names the validation
layer it ran with, 1.4.357: every report on this page is that layer's unless it says otherwise. The course's GPU is
lavapipe (llvmpipe, a software GPU, which runs on the CPU; Vulkan 1.4.318). The program's own messenger counts the
layer's reports and returns `VK_FALSE`, so a reported call goes on; Step 3 says where that matters.

@terminal renders/make.out 1-21

@figure squares

With each command's first [[instance]] its own index, sixteen squares in sixteen places. With 0 in all of them, sixteen
draws on top of each other at the first place: one square, and nothing else wrong. And on a device made without
`drawIndirectFirstInstance`, the commands with first [[instance]] i drew all sixteen right, and the layer, with its
usual settings, said nothing: its default checks look at the call, not at the commands in the buffer. Its
GPU-assisted validation, off by default and slower, does read the buffer. Run again with it on (case 4b), the layer
first printed a warning of its own, that with both kinds of checks on it "will be very slow"; then it reported
VUID-VkDrawIndirectCommand-firstInstance-00501, "If the drawIndirectFirstInstance feature is not enabled, firstInstance
must be 0", 6 times in all (the program prints each kind of report once, and then the count). Why 6, when 15 of the
commands have a first [[instance]] that is not 0, was not looked into. The sixteen squares were still drawn.

## Step 3 · Measured: what the layer checks {background}

Calls that break a rule, each on a device with both features unless it says otherwise:

@terminal renders/make.out 22-46

The layer checked each call's numbers: the count against the feature (02718), the offset (02710), the buffer's size
(00488 for more than one command, 00487 for one), the stride (00476), the buffer's usage (02709). With no draws at all
(case 7c) it said nothing of an offset past the end: the specification's size rules are for one draw and for more than
one, and none is for 0.

The program's messenger returns `VK_FALSE`, which lets each call go on after the layer's report, so these cases show
what the course's GPU then did. Case 5b is case 5 with the messenger returning `VK_TRUE`, as the tests' messenger does:
the layer then stopped the call, and nothing was drawn. Let through, the course's GPU drew anyway, or drew what it
could. Where the last command did not fit (case 7), it drew 15 of the 16. Case 6 asked for only 15 draws, because at
an offset of 2 a 16th would not fit, and drew all 15. With a stride of 12 every command read the next one's
`vertexCount`, 6, as its own first [[instance]]: commands 0 to 14 all landed on square 6 and command 15 on square 15,
so only 2 squares show.

The same rules broken by `vkCmdDrawIndexedIndirect`, whose commands are 20 bytes:

@terminal renders/make.out 47-65

Each VUID carries the command's own name, `VUID-vkCmdDrawIndexedIndirect-...`, and three have other numbers: the stride
00528, the size 00540 for more than one command and 00539 for one. The usage (02709), the offset (02710, case 9c) and
the count against the feature (02718) have the same numbers as for `vkCmdDrawIndirect`. Layer 1.3.275, which this
course used before, said nothing for case 9c (`renders/make275.out`, the same program run with it). One rule could not
be broken here at all: a `drawCount` above `maxDrawIndirectCount` (02719), which on the course's GPU is 4294967295.

Step 2's first [[instance]] was in the buffer, where the layer's default checks do not look. So FRG checks what it
can of the commands before it writes them, the first [[instances]] against the feature: caught before the GPU runs,
with the layer's usual settings.

## Step 4 · Measured: commands written on the GPU {background}

A compute shader writes the sixteen commands, an [[instance]] count of 0 for the odd ones: what a culling pass does to the
draws it leaves out. Then the same indirect call, with a barrier from the shader's writes to the indirect read, and
without one; then the commands written by `vkCmdUpdateBuffer`, a transfer, with no barrier:

@terminal renders/make.out 66-87

@figure gpu_written

The culled eight drew nothing; the other eight drew as before. Without the barrier the course's GPU drew the same.
The likely reason, which this page does not measure: llvmpipe is a software GPU, and it had finished the shader's
writes before it read the commands. Here a missing barrier showed only in the layer's report.

The layer's synchronization validation, which Lesson 41 used, reported the transfer's hazard (case 12),
`SYNC-HAZARD-READ-AFTER-WRITE`. It said nothing about the compute shader's (case 11), nor with the shader's buffer
declared `writeonly` (case 11b).

That silence comes from a setting. Layer 1.4.357 counts what a shader reads and writes through its descriptors only
with `syncval_shader_accesses_heuristic` on; it is off by default, and your framework turns it on
([Lesson 37](lesson:37#step-14), Step 14). With it on (cases 10b to 11d), the barrier still gave no report, and without
the barrier the layer reported the hazard, whether the buffer was declared `writeonly` or not: the qualifier changed
nothing it reported. [Lesson 85](lesson:85#step-4), Step 4 finds the same, and why: this layer goes by the shader's
instructions, a store into the buffer.

Layer 1.3.275, which this course used before, went by the qualifier instead. The same program run with it
(`renders/make275.sh`, its output in `renders/make275.out`) reported the shader's hazard only with the buffer declared
`writeonly` (cases 11b and 11d), in the cases with the setting and in those without it. Layer 1.3.275 has no such
setting: its library does not contain the name `syncval_shader_accesses_heuristic`, and layer 1.4.357's does. So for
1.3.275, cases 10b to 11d only repeat cases 10 to 11b.

The words of layer 1.4.357's report are in `renders/words.out`, where the program prints each handle as 0x..., because
a handle changes from run to run: the draw "reads indirect VkBuffer 0x..., which was previously written by
vkCmdDispatch", a read (`VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT`) at `VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT` after a
write (`VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`) at `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT`. So the layer's silence is
no proof. The barrier is what makes the shader's writes visible to the indirect read: from that write at that stage,
to that read at that stage.

## Step 5 · Measured: the CPU's cost {background}

4096 draws recorded as 4096 `vkCmdDraw`, and as one `vkCmdDrawIndirect` of 4096 commands already in a buffer:

@terminal renders/make.out 88-94

The program prints each time against a bound, not the time itself: times change from run to run and with the machine's
load, and these bounds gave the same words with layer 1.4.357 (`renders/make.out`, the same in each of three runs on
23 November 2026 with nothing else running on the machine) and with layer 1.3.275 (`renders/make275.out`). Each time
is wall-clock time, the median of five, for recording a whole command buffer: begin, begin rendering, bind the pipeline,
the draws, end. With the layer on, recording the one with 4096 `vkCmdDraw` took more than 1 ms, and the one with the
single indirect call less than 0.1 ms; with it off, 0.01 to 1 ms against less than 0.01 ms. The layer checks every call
it is given, so its checks are part of each call's cost: with it on, the 4096 `vkCmdDraw` went from under 1 ms to over
it. Either way the many draws took more than 100 times as long as the one call.

The reason, not a measurement: the CPU records one indirect call whatever the count is, because the commands are in
the buffer and the GPU reads them. Only one count, 4096, was timed, so this page does not show how either time changes
with the number of draws.

Submitted, the GPU would still draw all 4096 (case 13 only records them; Step 2's one call drew sixteen); what
[[moved]] is who decides them. Three things for the framework, then: what the device allows; every rule of Step 3 on a
call's numbers, checked before it is recorded; and commands that place themselves.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Commands/IndirectCommands.cpp` (new) | the limits; the rules of a call; the commands | 7 to 9 |

The file starts as frg/src/README.md shows: the module's `Pch.hpp`, then its own header, `Commands/IndirectCommands.hpp`.
Its functions go inside the module's namespace, `FRG::Commands`. It needs no `using namespace` line: it uses Vulkan's
types and the standard library's, and no other module's.

`IndirectCommands.hpp` is given, with `IndirectLimits` and `IndirectBytesNeeded`, the bytes a call reads. Run
`TestEngine.bat 82` (Linux: `./TestEngine.sh 82`) before writing anything. One test passes already, the one of
`IndirectBytesNeeded`; 12 wait:

@terminal sim/step-0.txt 3-31

# Part 3 · Build it

## Step 7 · The limits {quick} `IndirectLimits QueryIndirectLimits(VkPhysicalDevice physical);`

@job
`QueryIndirectLimits`, in the new `frg/src/Commands/IndirectCommands.cpp`, says what a GPU allows for indirect draws:
whether it has the two features of Step 1, `multiDrawIndirect` and `drawIndirectFirstInstance`, and its limit
`maxDrawIndirectCount`. It returns the three as an `IndirectLimits`, the structure the header gives. Nothing in it can
fail: the two Vulkan calls it needs return nothing.

@idea
1. **Two places to ask.** Vulkan 1.0 keeps a GPU's features and its limits apart: the features in a
   `VkPhysicalDeviceFeatures`, which `vkGetPhysicalDeviceFeatures` fills, the limits in the `limits` member of a
   `VkPhysicalDeviceProperties`, which `vkGetPhysicalDeviceProperties` fills. Both calls return nothing, so the
   function cannot fail, and two questions to a GPU draw nothing from the layer.
2. **A feature is a number.** Each feature is a `VkBool32`, a 32-bit `VK_TRUE` or `VK_FALSE`; compared with `VK_TRUE`,
   it becomes the `bool` the structure holds. Each field comes from the member of its own name: the two features sit
   side by side with similar names, and on a GPU that has both, a mix-up would not show.
3. **The limit goes with the features.** Without `multiDrawIndirect`, `maxDrawIndirectCount` is 1 (Step 1). Together
   the three say what one call may do, and Step 8 checks a call against all three.
4. **What the GPU can do, not what a device has.** The answer says whether a device on this GPU can be made with each
   feature, not whether one was: a `FRG::Devices::DeviceBuilder` enables neither by itself. For a device made without
   one of them, the caller sets it false in the `IndirectLimits` it passes on, as the header says, or Step 8 passes a
   call the layer reports (Step 3, case 5) and, under the tests' messenger, stops (case 5b). How this lesson's last
   test makes its device with both is after the rules.

@plan
1. In `IndirectCommands.cpp`, `QueryIndirectLimits`: ask `vkGetPhysicalDeviceFeatures` for the GPU's features, and
   `vkGetPhysicalDeviceProperties` for its properties.
2. Return an `IndirectLimits` holding, in its order: whether the GPU's `multiDrawIndirect` is `VK_TRUE`, whether its
   `drawIndirectFirstInstance` is `VK_TRUE`, and the `maxDrawIndirectCount` of the properties' limits.

@rules
`multiDrawIndirect` and `drawIndirectFirstInstance` are each `true` exactly when the GPU's member of the same name is `VK_TRUE` | the header: "What physical supports: its two features and its maxDrawIndirectCount", which Steps 8 and 9 check calls and commands against. The test asks Vulkan for the same features itself and compares each field; `drawIndirectFirstInstance` read as its opposite is caught (`renders/mutations.out`). On the course's GPU both features are supported, so `multiDrawIndirect` read from `drawIndirectFirstInstance` passes every test (`renders/mutations.out`): that each field is read from its own member is checked only by reading it.
`maxDrawIndirectCount` is the one in the `limits` of the GPU's properties | the header, as above. The test compares it with what Vulkan reports; on the course's GPU it is 4294967295 (Step 3). A limit of 1 in its place is caught (`renders/mutations.out`).

@p
**What the caller does.** A device made with a `FRG::Devices::DeviceBuilder` has neither feature unless it asks. This
lesson's last test asks for both, chained through `AddExtensionStruct` ([Lesson 06](lesson:6#step-15), Step 15), in
`Test82Indirect.cpp`:

```
        static VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        features.features.multiDrawIndirect = VK_TRUE;
        features.features.drawIndirectFirstInstance = VK_TRUE;
        auto kit = FRG::Test::MakeKit([](DeviceBuilder& b) { b.AddExtensionStruct(&features); });
```

It does so only after `QueryIndirectLimits` said the GPU has both: a device asked for a feature its GPU lacks is not
made ([Lesson 78](lesson:78#step-5), Step 5).

@checks It needs a GPU; without one it is skipped, and says so. It listens to the layer while it runs and fails on any error.

@hint
`vkGetPhysicalDeviceFeatures` fills a `VkPhysicalDeviceFeatures`; `vkGetPhysicalDeviceProperties` fills a
`VkPhysicalDeviceProperties`, whose member `limits` is the `VkPhysicalDeviceLimits`. A feature is a `VkBool32`, a
32-bit number: compare it with `VK_TRUE` to make a `bool`. The fields of `IndirectLimits` are, in order,
`multiDrawIndirect`, `drawIndirectFirstInstance`, `maxDrawIndirectCount`, so one brace list can return them.

@pseudo
features   = vkGetPhysicalDeviceFeatures(physical)
properties = vkGetPhysicalDeviceProperties(physical)
return {
    multiDrawIndirect         = features.multiDrawIndirect is VK_TRUE,
    drawIndirectFirstInstance = features.drawIndirectFirstInstance
                                is VK_TRUE,
    maxDrawIndirectCount      = properties.limits.maxDrawIndirectCount }

@mine

@seen

## Step 8 · The rules of a call {think} `std::vector<std::string> ValidateIndirectDraw(uint64_t bufferSize, VkBufferUsageFlags bufferUsage, uint64_t offset, uint32_t drawCount, uint32_t stride, uint32_t commandSize, const IndirectLimits& limits);`

@job
`ValidateIndirectDraw` takes the numbers of one `vkCmdDrawIndirect` or `vkCmdDrawIndexedIndirect` call: the buffer's
size and usage, the offset, the count of draws, the stride, the size of one command. With the device's limits from
Step 7, it returns every rule of Step 3 that the call breaks, one string a problem, each ending with the rule's VUID.
A valid call gives an empty list. It calls no Vulkan function: it is arithmetic and text, so it can run before anything
is recorded.

@idea
1. **Which command it is.** The size of one command says so: 20 bytes, a `VkDrawIndexedIndirectCommand`, is
   `vkCmdDrawIndexedIndirect`'s, and any other size `vkCmdDrawIndirect`'s (Step 1's figure). The layer named each rule
   after the command that broke it (Step 3), and three of the indexed call's rules have other numbers. So the start of
   every VUID, the command's name included, is chosen once, at the top, and each rule adds its own part.
2. **Every rule, none stopping the others.** The rules do not depend on one another. Check each, add a problem for each
   that is broken, and go on: a list of all of them is one fix a run, where stopping at the first is one fix a problem.
   Their order is free but for one pair: 02718 before 02719, which a test reads in that order.
3. **What a problem says.** A person fixing the call reads it, so it says what is wrong with its numbers (the offset,
   the count, the stride, the sizes), and then, after a space and in parentheses, the VUID: what the layer would print,
   so the two can be matched.
4. **Four rules for any count.** The buffer's usage, the offset, the count against `multiDrawIndirect` (more than one
   draw needs it) and the count against `maxDrawIndirectCount`.
5. **Two rules that depend on how many draws.** The stride is only used between commands, so it is checked only for
   more than one. The size: `IndirectBytesNeeded`, given in the header, gives the bytes a call reads (the last command
   needs only its own size, not a whole stride; no draws read nothing past the offset). A buffer smaller than that
   breaks one VUID for one draw and another for more than one; for no draws the specification has no size rule
   (Step 3, case 7c). The table is every rule, with the VUID it ends with for each command, and the figure shows which
   rules a call of 0, 1 or more draws can break:

| The rule broken | Checked when | `vkCmdDrawIndirect` | `vkCmdDrawIndexedIndirect` |
|---|---|---|---|
| the usage lacks `VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT` | always | `buffer-02709` | `buffer-02709` |
| the offset is not a multiple of 4 | always | `offset-02710` | `offset-02710` |
| more than 1 draw without `multiDrawIndirect` | always | `drawCount-02718` | `drawCount-02718` |
| more draws than `maxDrawIndirectCount` | always | `drawCount-02719` | `drawCount-02719` |
| the stride not a multiple of 4, or below the command's size | more than 1 draw | `drawCount-00476` | `drawCount-00528` |
| the buffer smaller than `IndirectBytesNeeded` | more than 1 draw | `drawCount-00488` | `drawCount-00540` |
| the buffer smaller than `IndirectBytesNeeded` | exactly 1 draw | `drawCount-00487` | `drawCount-00539` |

@figure which_rules

@plan
1. In `ValidateIndirectDraw`: the call is indexed when the command's size is 20 bytes, the size of a
   `VkDrawIndexedIndirectCommand`.
2. Make the start of every VUID once: the text `" (VUID-vkCmdDrawIndexedIndirect-"` when indexed,
   `" (VUID-vkCmdDrawIndirect-"` otherwise. Start an empty list of problems.
3. Each problem below is words saying what is wrong, with its numbers, then that start, then the rule's own ending. Make
   each check in turn, adding its problem when it is broken and going on to the next.
4. The usage lacks `VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT`: the ending `"buffer-02709)"`.
5. The offset is not a multiple of 4: `"offset-02710)"`.
6. More than one draw, and the limits say no `multiDrawIndirect`: `"drawCount-02718)"`.
7. Then more draws than the limits' `maxDrawIndirectCount`: words that name `maxDrawIndirectCount`, and the ending
   `"drawCount-02719)"`.
8. More than one draw, and a stride that is not a multiple of 4 or is below the command's size: `"drawCount-00528)"`
   when indexed, `"drawCount-00476)"` otherwise.
9. Work out the bytes the call reads with `IndirectBytesNeeded`, given the offset, the count, the stride and the
   command's size. If there is at least one draw and the buffer is smaller, add a problem naming both sizes, ending,
   for more than one draw, `"drawCount-00540)"` when indexed and `"drawCount-00488)"` otherwise; for one draw,
   `"drawCount-00539)"` and `"drawCount-00487)"`.
10. Return the list.

@rules
the command is `vkCmdDrawIndexedIndirect` when `commandSize` is `sizeof(VkDrawIndexedIndirectCommand)`, 20, and `vkCmdDrawIndirect` otherwise | the header: "a commandSize of 20, sizeof(VkDrawIndexedIndirectCommand), is vkCmdDrawIndexedIndirect's ..., any other vkCmdDrawIndirect's". Every problem named after the plain command, and every problem named after the indexed one, are each caught (`renders/mutations.out`).
every problem ends with its rule's VUID, `VUID-COMMAND-PART`, COMMAND the command's name and PART the table's | the header: "each problem ending with the rule's VUID". My answer writes it as `" (VUID-COMMAND-PART)"`, a space and the VUID in parentheses: that form is my answer's, and no test reads the space or the `(`. Step 3: the layer named each rule after the command that broke it, and three of an indexed call's rules have other numbers; a problem that names the other command's rule cannot be matched with what the layer prints. Two tests search for the whole VUID with its `)`: the 02719 check and the indexed test; the others look for the number. The indexed test also fails if any problem of an indexed call contains `vkCmdDrawIndirect-`. The 02719 problem without its VUID is caught (`renders/mutations.out`).
the usage without `VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT` is a problem ending `buffer-02709)` | the header's list. Measured (Step 3, case 9): the layer reported it, and, the program letting the call go on, the course's GPU drew from the storage buffer anyway. The test passes a storage buffer with nothing else wrong and expects exactly one problem; leaving the check out is caught (`renders/mutations.out`).
an offset that is not a multiple of 4 is a problem ending `offset-02710)`, whatever the count | the header's list. Measured in case 6, even for drawing what was there. The test uses an offset of 6 with one draw and expects exactly one problem; leaving the check out is caught (`renders/mutations.out`). The rule has the same number for both commands, and the layer reported an indexed call's offset of 2 as `VUID-vkCmdDrawIndexedIndirect-offset-02710` (case 9c): the check reports it for both.
more than one draw without `multiDrawIndirect` is a problem ending `drawCount-02718)`; one draw or none is not | the header's list, and the feature's description: without it, `drawCount` "must be 0 or 1". Measured (case 5): the layer reported 16 draws, and, the program letting the call go on, the GPU drew all 16 anyway; with the tests' messenger the layer stops the call (case 5b). The test also tries 1 and 0 draws without the feature and expects nothing. One draw counted, and the check left out, are each caught (`renders/mutations.out`).
more draws than `maxDrawIndirectCount` is a problem that contains the word `maxDrawIndirectCount` and ends `drawCount-02719)`, and it comes after the 02718 problem | the header's list. The test breaks both with 4 draws and a limit of 1, expects exactly two problems, and reads the second for the limit's name and its VUID. The check left out, its VUID left out, and the two checks in the other order are each caught (`renders/mutations.out`). 02719 is not measured: the course's GPU allows 4294967295 draws, so no call breaks it here; the VUID is the specification's (`VUID-vkCmdDrawIndirect-drawCount-02719`).
the stride is checked only for more than one draw: a multiple of 4, and at least `commandSize`; otherwise a problem ending `drawCount-00476)`, `drawCount-00528)` when indexed | the header's list. A single command is read at the offset and no stride is used: the test expects one draw at a stride of 12 to pass. Measured (case 8), the program letting the call go on: a stride of 12 for 16-byte commands made every command read part of the next, and 2 squares were drawn of 16. The test tries 12 (below the command) and 18 (not a multiple of 4). The stride checked for one draw too, either half of the check left out, and the indexed call given the plain call's number are each caught (`renders/mutations.out`).
for one draw or more, a buffer smaller than `IndirectBytesNeeded(offset, drawCount, stride, commandSize)` is a problem that ends `drawCount-00488)` for more than one draw, `drawCount-00487)` for one; indexed, `00540` and `00539`. A buffer of exactly that size is valid | the header's list; `IndirectBytesNeeded` counts what the specification counts: the last command needs only its own size, not a whole stride. Measured, the program letting each call go on: 16 commands in 240 bytes (00488) and the GPU drew 15; one command in 12 bytes (00487) and nothing drawn. The test expects 16 commands in 256 bytes to pass. "At most" in place of "smaller than", the check left out, 00488 for one draw too, and the indexed call given the plain call's numbers are each caught (`renders/mutations.out`).
no draws have no size rule | the header: "No draws read nothing: the specification has no size rule for them". Step 3, case 7c: the layer said nothing of 0 draws at an offset past the end. The test passes 0 draws at an offset of 64 in a buffer of 16 bytes and expects nothing; the size checked for no draws too is caught (`renders/mutations.out`).
every rule is checked, and no problem stops the others | the header: "Every rule ... these numbers breaks". The test breaks five at once (8 bytes, no usage, an offset of 2, 4 draws without the feature, a stride of 18) and expects five problems; returning at the first problem is caught (`renders/mutations.out`).
a correct call gives an empty list | the header: "Empty when none". A check that fires on a correct call teaches its reader to ignore it. The test passes 100 plain draws in 4096 bytes, and 4 indexed ones at a stride of 20; a stride held to the indexed command's 20 bytes for both commands is caught (`renders/mutations.out`).

@checks

@hint
`IndirectBytesNeeded` is already in the header: use it, and the count of 0 is handled for you (computing `drawCount - 1`
yourself would wrap round to 4294967295). Build the start of the VUID, `" (VUID-vkCmdDrawIndirect-"` or
`" (VUID-vkCmdDrawIndexedIndirect-"`, once at the top, and add each rule's part to it. `std::to_string` turns the numbers
into text. Keep the 02718 check before the 02719 check.

@pseudo
indexed = commandSize == sizeof(VkDrawIndexedIndirectCommand)
vuid = " (VUID-vkCmdDrawIndexedIndirect-" if indexed
       else " (VUID-vkCmdDrawIndirect-"
problems = empty list

if usage lacks INDIRECT_BUFFER_BIT:
    add "the buffer was made without ..." + vuid + "buffer-02709)"
if offset % 4 != 0:
    add "an offset of N, not a multiple of 4" + vuid + "offset-02710)"
if drawCount > 1 and not limits.multiDrawIndirect:
    add "N draws without the multiDrawIndirect feature"
        + vuid + "drawCount-02718)"
if drawCount > limits.maxDrawIndirectCount:
    add "N draws, above maxDrawIndirectCount, M"
        + vuid + "drawCount-02719)"
if drawCount > 1 and (stride % 4 != 0 or stride < commandSize):
    add "a stride of N, which must be ..." + vuid
        + ("drawCount-00528)" if indexed else "drawCount-00476)")
needed = IndirectBytesNeeded(offset, drawCount, stride, commandSize)
if drawCount > 0 and bufferSize < needed:
    add "a buffer of N bytes, M needed" + vuid + one of:
        more than one draw: "drawCount-00540)" indexed,
                            "drawCount-00488)" otherwise
        one draw:           "drawCount-00539)" indexed,
                            "drawCount-00487)" otherwise
return problems

@mine

@seen

## Step 9 · The commands {quick} `std::vector<uint32_t> FirstInstanceViolations(const std::vector<VkDrawIndirectCommand>& commands, const IndirectLimits& limits);   std::vector<VkDrawIndirectCommand> BuildSelfIdentifyingDraws(uint32_t count, uint32_t vertexCount);`

@job
Two functions about the commands themselves, the numbers inside the buffer. `FirstInstanceViolations` finds the
commands a device without `drawIndirectFirstInstance` does not allow: it returns the index of every command whose
first [[instance]] is not 0, and nothing when the device has the feature. `BuildSelfIdentifyingDraws` makes `count`
commands that each know which draw they are: `vertexCount` vertices, one [[instance]], from vertex 0, and the first
[[instance]] the command's own index.

@idea
1. **The gap it fills.** Step 2: the layer's default checks look at the call, not at the commands in the buffer, so a
   first [[instance]] the device does not allow drew right and was not reported. Only the layer's GPU-assisted
   validation, off by default and slower, read the buffer and reported it (case 4b). Checked on the CPU, before the
   commands are written, it is caught whatever the layer's settings. That holds only for commands the CPU writes. This
   check never sees commands a shader writes (Step 4): for those there is only GPU-assisted validation, or a shader
   that keeps every first [[instance]] 0.
2. **With the feature, nothing to report.** Any first [[instance]] is allowed then, so the answer is an empty list,
   given before looking at a single command.
3. **Without it, every command that breaks it.** Go through the commands in order and keep the index of each whose
   first [[instance]] is not 0: the order of the walk is the ascending order of the answer. One index a command, so the
   caller can say which commands to fix.
4. **A command that knows which draw it is.** "InstanceIndex begins at the firstInstance parameter to vkCmdDraw or
   vkCmdDrawIndexed or at the firstInstance member of a structure consumed by vkCmdDrawIndirect or
   vkCmdDrawIndexedIndirect" (the specification, "InstanceIndex"). So with one [[instance]], a draw's
   `gl_InstanceIndex` is its first [[instance]]: set it to the command's index, and each draw finds its own place, or
   its own object's data, with nothing else. Step 2's figure is that.
5. **The rest of each command.** `vertexCount` vertices, one [[instance]], from vertex 0; as many commands as asked
   for, and none for a count of 0.

@plan
1. `FirstInstanceViolations`: if the limits say the device has `drawIndirectFirstInstance`, return an empty list.
2. Otherwise go through the commands in order, and keep the index of each whose first instance is not `0u`. Return the
   indices kept.
3. `BuildSelfIdentifyingDraws`: make a list of as many commands as the count. Fill each command with the vertex count
   given, an instance count of `1u`, a first vertex of `0u`, and a first instance equal to its own index in the list.
   Return the list.

@rules
with `drawIndirectFirstInstance`, `FirstInstanceViolations` returns an empty list | the header: "Empty with the feature". Any first [[instance]] is allowed then. The test passes the same commands with the feature and expects nothing; the feature ignored is caught (`renders/mutations.out`).
without it, the list is the index of every command whose `firstInstance` is not 0, in ascending order, and a command with 0 is not in it | the header: "The indices, ascending, of the commands ... whose firstInstance is not 0"; `VUID-VkDrawIndirectCommand-firstInstance-00501`: "If the drawIndirectFirstInstance feature is not enabled, firstInstance must be 0". The test builds 4 self-identifying commands and expects exactly 1, 2 and 3, in that order; the wrong commands reported is caught (`renders/mutations.out`).
`BuildSelfIdentifyingDraws` returns exactly `count` commands, and none for a count of 0 | the header: "count commands". The test asks for 5, then for 0 and expects an empty list; one command too many is caught (`renders/mutations.out`).
command i is `vertexCount` vertices, an `instanceCount` of 1, a `firstVertex` of 0, and a `firstInstance` of i | the header: "count commands of vertexCount vertices, one instance each from vertex 0, and firstInstance the command's own index". The test checks all four fields of each of 5 commands of 36 vertices; the last test puts 16 commands of 6 vertices in a buffer with `INDIRECT_BUFFER` usage, checks that `ValidateIndirectDraw` finds no problem with the call, draws them with one `vkCmdDrawIndirect` of 16, and expects each draw's colour on exactly 64 pixels, its 8 by 8 square, with no validation error. A first [[instance]] of 0, a first vertex of i, and two [[instances]] are each caught (`renders/mutations.out`).

@checks The last test needs a GPU with both features and a `maxDrawIndirectCount` of at least 16; elsewhere it is
skipped, and says so. It also runs Steps 7 and 8 on its own call.

@hint
`VkDrawIndirectCommand`'s four fields are, in order, `vertexCount`, `instanceCount`, `firstVertex`, `firstInstance`,
so one brace list fills a command. A `std::vector` made with a size holds that many zeroed commands to fill in. In the
first function, answer the feature first, with an early `return`.

@pseudo
FirstInstanceViolations(commands, limits):
    violations = empty list
    if limits.drawIndirectFirstInstance: return violations
    for each index i of commands:
        if commands[i].firstInstance != 0: append i
    return violations

BuildSelfIdentifyingDraws(count, vertexCount):
    commands = a list of count commands
    for i from 0 to count - 1:
        commands[i] = { vertexCount, instanceCount 1,
                        firstVertex 0, firstInstance i }
    return commands

@mine

@seen

# Run the tests

## Step 10 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 82)
TestEngine.bat 82
REM this lesson and every one before it
TestEngine.bat 82 upto
```

@tests
The limits are what the device reports | the limits
The last command needs only its own size, not a whole stride | the bytes
A correct call has no problem | correct
Many draws without multiDrawIndirect are reported, one or none are not | 02718
A stride below the command, or not a multiple of 4, is reported | 00476
An offset that is not a multiple of 4 is reported | 02710
A buffer too small for the last command is reported | 00488, 00487
An indexed call's problems carry vkCmdDrawIndexedIndirect's VUIDs | indexed
A buffer made without INDIRECT_BUFFER usage is reported | 02709
Every broken rule is reported | all of them
Each built draw identifies itself through firstInstance | built
A firstInstance the device does not allow is reported, command by command | firstInstance
One indirect call of self-identifying draws draws each in its place | on the GPU

**Done when** all 13 pass, and `TestEngine.bat 82 upto` passes too. Two need a GPU, and the last a GPU with both
features and a `maxDrawIndirectCount` of at least 16; elsewhere they are skipped, and say so.

The maintainer made 29 small changes to the reference implementation's code for this lesson, one at a time, and ran
these tests on each (`renders/mutations.py`; its output, `renders/mutations.out`, 17 tests in each run: the 13 here and
the 4 of TestCraft.cpp, linked into every run; its first line names the validation layer the runs found, 1.4.357).
28 were caught by at least one test. In two of them, a limit of 1 and `drawIndirectFirstInstance` read as its opposite,
the last test was skipped, as on a GPU without what it needs, and the run counts 16. The one not caught cannot be seen
on the course's GPU: `multiDrawIndirect` read from `drawIndirectFirstInstance`, where both are supported (Step 7).

@box At work
GPU-driven renderers build on this: a compute pass culls a scene's objects and writes one command for each that
survives, and one indirect call draws them all, so the CPU's cost no longer grows with the scene. With Vulkan 1.2's
`drawIndirectCount` the count itself can come from a buffer too, so the culling pass decides how many draws there are.
@end

# Where this shows up next

- [Lesson 83](lesson:83) is draw indirect and multi-draw.
