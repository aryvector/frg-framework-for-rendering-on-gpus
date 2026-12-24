lesson: 82
title: Indirect command buffers
emoji: 📨
kind: Engine
time: about two hours: ten minutes of warm-up, thirty-five of reading with measurements, then three steps, each tested.
shape: 4

# Warm-up

One fixit from Lesson 81, about ten minutes. A colleague's overlay shows a dispatch doing no work and a vertex shader
running 1024 times, with no draw at all. Before you open a hint, say in which order a statistics query writes its
values.

@fixit 81a

# Before you start

@outcome
Draws whose numbers are read from a buffer instead of passed in the call: `vkCmdDrawIndirect`. The CPU records one
call; how many draws it makes, and of what, is in GPU memory, where a compute shader can write it. Measured first, on
the course's GPU: what the validation layer checks of such a call, commands a shader writes, and the CPU's cost. Then
`IndirectCommands.cpp`: the device's limits, the rules of a call as a check, and commands that identify themselves.

**Time:** about two hours. Ten minutes of warm-up, thirty-five of reading with measurements, then three steps, each
tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A draw read from a buffer {background}

**What it is for.** A scene of ten thousand objects, most of them off screen. A compute shader can test every object
against the camera, but then the GPU knows which ones to draw, and the CPU, which records the draws, does not. The
answer is a draw whose numbers are in a buffer, where a shader can write them. [Lesson 85](lesson:85) builds that
culling pass; this lesson builds the draw.

**Where it sits.** `vkCmdDraw` ([Lesson 08](lesson:8#step-2), Step 2) takes four numbers: how many vertices
(`vertexCount`), how many copies of them (`instanceCount`; Vulkan calls each copy an [[instance]]), and where each count
starts (`firstVertex`, `firstInstance`). The vertex shader reads the copy's number as `gl_InstanceIndex`, which starts
at `firstInstance`.

An **indirect draw** reads the same four numbers from a buffer, when the GPU runs the command rather than when the CPU
records it. The four, in that order, are one **command**, a `VkDrawIndirectCommand` of 16 bytes.

**One draw, by numbers.** Say the buffer holds 6, 1, 0, 5 at byte 0:

| In the buffer | When the GPU runs the indirect call | In the vertex shader |
|---|---|---|
| 6, 1, 0, 5 | it draws as `vkCmdDraw(cmd, 6, 1, 0, 5)` would: 6 vertices, one copy | `gl_InstanceIndex` is 5 |

One call of `vkCmdDrawIndirect` can read many commands. The **offset** is the byte where the first one starts: at an
offset of 8, command 0 is bytes 8 to 23. The **stride** is the bytes from the start of one command to the start of
the next. So command k starts at offset + k × stride: at a stride of 16, command 2 starts at byte 8 + 2 × 16 = 40.
`drawCount` is how many commands the call reads.

@figure layout

`vkCmdDrawIndexedIndirect` does the same for `vkCmdDrawIndexed` (also Lesson 08, Step 2): its command, a
`VkDrawIndexedIndirectCommand`, is five numbers, 20 bytes.

**Two features and one limit.** A feature is an optional ability that a device has only if it was made with it
turned on ([Lesson 06](lesson:6#step-6), Step 6). Without the feature `multiDrawIndirect`, a call's `drawCount` must
be 0 or 1.

Without the feature `drawIndirectFirstInstance`, every command's `firstInstance` must be 0. That field is how a draw
read from a buffer can know which draw it is (Step 2 measures it).

The limit `maxDrawIndirectCount` is the largest `drawCount` the GPU takes: 1 without `multiDrawIndirect`.

@details Deeper: the specification's words
"The members of VkDrawIndirectCommand have the same meaning as the similarly named parameters of vkCmdDraw". From its
page for `VkPhysicalDeviceFeatures`. `multiDrawIndirect`: without it, "the drawCount parameter to the
vkCmdDrawIndirect and vkCmdDrawIndexedIndirect commands must be 0 or 1", and "The maxDrawIndirectCount member of the
VkPhysicalDeviceLimits structure must also be 1 if this feature is not supported". `drawIndirectFirstInstance`: without
it, "the firstInstance member of all VkDrawIndirectCommand and VkDrawIndexedIndirectCommand structures that are
provided to the vkCmdDrawIndirect and vkCmdDrawIndexedIndirect commands must be 0". Every quote on this page is found
in Vulkan-Docs 1.4.357 by `renders/specquotes.py` (`renders/specquotes.out`).
@end

## Step 2 · Measured: sixteen draws from one call {background}

A 64 by 64 target. Draw i is an 8 by 8 square, placed by `gl_InstanceIndex` at (16 (i % 4), 16 (i / 4)). Its red
channel is i + 1, so the picture says which draw put each pixel there. Sixteen commands in one buffer, one
`vkCmdDrawIndirect` of 16 (`renders/measure82.cpp`, run by `renders/make.py`; its output is `renders/make.out`). It
ran on the course's GPU, lavapipe (llvmpipe (LLVM 21.1.7, 256 bits), a GPU in software), with validation layer
1.4.357. Its messenger (the function the layer calls with each report, [Lesson 10](lesson:10#step-9), Step 9) returns
`VK_FALSE`, so a reported call goes on.

@terminal renders/make.out 1-18

@figure squares

With each command's `firstInstance` its own index: sixteen squares in sixteen places (case 2). With 0 in all of
them: sixteen draws on top of each other, one square, and nothing else wrong (case 3). On a device made without
`drawIndirectFirstInstance`, `firstInstance` i drew all sixteen right, and the layer said nothing (case 4): its usual
checks look at the call, not at the commands in the buffer.

Only the layer's **GPU-assisted validation** reads the buffer: off by default, it adds checks to the work the GPU
itself runs ([Lesson 109](lesson:109#step-3), Step 3 measures it on a shader). Run with it on (case 4b), it reported
the broken rule, and the sixteen squares were still drawn.

@details Deeper: what case 4b reported
The rule's VUID (Step 3 says what a VUID is): VUID-VkDrawIndirectCommand-firstInstance-00501, "If the
drawIndirectFirstInstance feature is not enabled, firstInstance must be 0", 6 times in all. The program prints each
kind of report once, then the count. Why 6, when 15 of the commands have a `firstInstance` that is not 0, was not
looked into.
@end

## Step 3 · Measured: what the layer checks {background}

Calls that break a rule, each on a device with both features unless it says otherwise. Each `the layer:` line is
the VUID of a report, the specification's name for the rule broken ([Lesson 03](lesson:3#step-6), Step 6):

@terminal renders/make.out 19-43

The layer reported each broken rule under a VUID of its own (Step 8's table lists them). With no draws at all
(case 7c) it said nothing of an offset past the end: the specification has no size rule for 0 draws.

Case 5b is case 5 with the messenger returning `VK_TRUE`, as the tests' messenger does: the layer stopped the call,
and nothing was drawn. In the other cases the call went on, and the GPU drew what the buffer held (the Deeper box
below).

`vkCmdDrawIndexedIndirect` breaks the same rules under VUIDs of its own name, three of them with other numbers (Step
8's table). One rule could not be broken here: a `drawCount` above
`maxDrawIndirectCount` (02719), which on the course's GPU is 4294967295 (case 1).

@details Deeper: what cases 5 to 9 drew
The program writes each 16-byte command at offset + k × stride, only while it fits, into a buffer of zeros. Cases 5,
6 and 9 drew their commands; case 6 asked for only 15, because at an offset of 2 a 16th would not fit in the 256
bytes. Case 7b drew nothing: its one command did not fit, and a command of zeros has 0 vertices. Case 8's commands
were written 12 bytes apart. So the last 4 bytes of each, its `firstInstance`, were overwritten by the next one's
`vertexCount`, 6. Commands 0 to 14 drew on square 6 and command 15 on square 15, 2 squares in all.

Case 7's 16th command lay wholly past the end of the 240 bytes, so its four numbers were whatever bytes came after the
buffer, which nothing promises. The program runs each case in a process of its own and gives it 60 seconds. In four runs
{os|here|on Windows} (`make.out`, and the three of `renders/timing.out`), case 7 drew the 15 commands that fit twice, and twice was
still running when the 60 seconds were up{os|, as in `make.out`|. On Linux it drew the 15 that fit in all four runs}. What the GPU read past the end was not looked into. The
indexed call of case 9d, below, drew its 15 that fit.
@end

@details Deeper: the same rules broken by vkCmdDrawIndexedIndirect, whose commands are 20 bytes
@terminal renders/make.out 44-62

Three VUIDs have other numbers: the stride 00528, the size 00540 for more than one command and 00539 for one. The usage
(02709), the offset (02710) and the count against the feature (02718) have the same numbers as for `vkCmdDrawIndirect`.
Cases 9e and 9f drew as cases 7b and 8 did, for the same reasons: the program writes the 20-byte commands the same
way, 16 bytes apart in case 9f.
@end

## Step 4 · Measured: commands written on the GPU {background}

A compute shader writes the sixteen commands, an [[instance]] count of 0 for the odd ones: what a culling pass does to
the draws it leaves out. Then the same indirect call, with a barrier from the shader's writes to the indirect read, and
without one. A barrier ([Lesson 26](lesson:26#step-2), Step 2) makes the commands after it wait for the ones before it,
and makes the earlier writes visible to the later reads it names. Last, the commands written by `vkCmdUpdateBuffer`, a
transfer command that copies bytes recorded in the command buffer into a buffer, with no barrier:

@terminal renders/make.out 63-84

@figure gpu_written

The culled eight drew nothing. Without the barrier the course's GPU drew the same; the likely reason, not measured:
llvmpipe had finished the shader's writes before it read the commands. A missing barrier showed only in the layer's
synchronization validation (Lesson 26, Step 2: the part of the layer that reports two accesses nothing orders). It
reported the transfer's hazard (case 12), `SYNC-HAZARD-READ-AFTER-WRITE`, but not the compute shader's (cases 11 and
11b). Layer 1.4.357 counts a shader's reads and writes through its descriptors only with the setting
`syncval_shader_accesses_heuristic` on: off by default, on in your framework ([Lesson 37](lesson:37#step-14), Step
14). With it on (cases 10b to 11d), the barrier gave no report and its absence a hazard: the barrier the commands
need is from the compute shader's write to the indirect read.

@details Deeper: the report's words, and `writeonly`
The words are in `renders/words.out`, where the program prints each handle as 0x..., because a handle changes from run
to run. The draw "reads indirect VkBuffer 0x..., which was previously written by vkCmdDispatch", a read
(`VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT`) at `VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT` after a write
(`VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`) at `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT`. With the setting on, the layer
reported the hazard whether the buffer was declared `writeonly` or not (cases 11c and 11d): the qualifier changed
nothing it reported. [Lesson 85](lesson:85#step-4), Step 4 finds the same, and why: this layer goes by the shader's
instructions, a store into the buffer.
@end

## Step 5 · Measured: the CPU's cost, and what the framework decides {background}

4096 draws recorded as 4096 `vkCmdDraw`, and as one `vkCmdDrawIndirect` of 4096 commands already in a buffer:

@terminal renders/make.out 85-91

With the layer on or off, the many draws took more than 100 times as long to record as the one call: the program
compares the two medians itself and prints only that verdict. The reason, not a measurement: the CPU records one
indirect call whatever the count is, because the commands are in the buffer. What changed is where the draws are
decided: no longer in the CPU's calls, but in numbers in a buffer, which a shader can write.

@details Deeper: how the times were taken
The program prints each time against a bound, not the time itself, because times change from run to run and with the
machine's load. Each time is wall-clock time, the median of five, for recording a whole command buffer: begin, begin
rendering, bind the pipeline, the draws, end. Case 13 only records the draws; submitted, the GPU would still draw all
4096. These bounds gave the same words in `renders/make.out` and in {os|each of
the three runs of `renders/timing.out`, made one after another with nothing else of the course running|the first of
the three runs of `renders/timing.out`. In the other two, the 4096 `vkCmdDraw` of case 14 took less than 0.01 ms too}. The layer
checks every call it is given, so its checks are part of each call's cost. Only one count, 4096, was timed, so this
page does not show how either time grows with the number of draws.
@end

| What the framework does | Why | Step |
|---|---|---|
| asks the GPU for its two features and its limit | they bound every indirect call (Step 1) | 7 |
| checks every rule of a call's numbers before the call is recorded, each problem ending with its VUID | the layer reports only a recorded call, and an app's call goes on (Step 3) | 8 |
| finds the `firstInstance` values a device does not allow, and builds commands that place themselves | no report in Step 2's case 4 | 9 |

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Commands/IndirectCommands.cpp` (new) | the limits; the rules of a call; the commands | 7 to 9 |

The file starts as `frg/src/README.md` shows: the module's `Pch.hpp`, then its own header,
`Commands/IndirectCommands.hpp`. Its functions go inside the module's namespace, `FRG::Commands`. It needs no `using
namespace` line: it uses Vulkan's types and the standard library's, and no other module's.

`IndirectCommands.hpp` is given, with `IndirectLimits` and `IndirectBytesNeeded`, the bytes a call reads. Run
`TestEngine.bat 82` from the `frg` folder before writing anything. One test passes already, the one of
`IndirectBytesNeeded`; 12 wait:

@terminal sim/step-0.txt 4-32

# Part 3 · Build it

## Step 7 · The limits {quick sim=7} `IndirectLimits QueryIndirectLimits(VkPhysicalDevice physical);`

`QueryIndirectLimits` says what a GPU allows for indirect draws: Step 1's two features and its limit. It returns them
as an `IndirectLimits`, given in the header, whose three fields are, in order, `multiDrawIndirect`,
`drawIndirectFirstInstance` (two `bool`s) and `maxDrawIndirectCount`. Vulkan 1.0 keeps them in two places: the
features in a `VkPhysicalDeviceFeatures`, which `vkGetPhysicalDeviceFeatures` fills, and the limit in the `limits`
member of a `VkPhysicalDeviceProperties`, which `vkGetPhysicalDeviceProperties` fills. With `device` an FRG device on
the course's GPU:

```
IndirectLimits gpu = QueryIndirectLimits(device.PhysicalHandle());   // gpu: true, true, 4294967295
IndirectLimits made = gpu;                          // made: a copy, for a device made from this GPU
made.drawIndirectFirstInstance = false;             // made: true, false, 4294967295: the device was made without it
```

**The contract.** Each `bool` is true exactly when the GPU's feature of the same name is `VK_TRUE`, and
`maxDrawIndirectCount` is the GPU's limit. Nothing can fail: both Vulkan calls return nothing.

`QueryIndirectLimits` returns what a device on this GPU can be made with; a `DeviceBuilder` turns on neither feature
by itself. For a device made without one, the caller sets it false in a copy, as the trace's last two lines do;
otherwise Step 8 passes a call the layer reports (Step 3, case 5).

@byhand
Q: `multiDrawIndirect` filled from the GPU's `drawIndirectFirstInstance` by mistake. What is `gpu` on the course's GPU?
A: The same, true, true, 4294967295: the GPU has both features, so both members are `VK_TRUE`. All 13 tests pass ("7 limits: multi from first (passes)" in `renders/mutations.out`), so that each field comes from its own member is checked only by reading your code.
Q: `maxDrawIndirectCount` filled with 1. What is `gpu`, and what do the tests say?
A: true, true, 1. "The limits are what the device reports" fails, and the last test is skipped: it needs a limit of at least 16 ("7 limits: max 1").

**Also required.** The test of the limits listens to the layer while it runs and fails on any error; two questions to a
GPU draw none.

**Write** `QueryIndirectLimits`, in the new `IndirectCommands.cpp`.

@details Need a reminder? VkBool32
A `VkBool32` is a 32-bit unsigned number that Vulkan uses for yes and no: `VK_TRUE` (1) or `VK_FALSE` (0). `x ==
VK_TRUE` is a C++ `bool`.
@end

@mine

@seen Two of the 13: the limits' test now runs too.

## Step 8 · The rules of a call {think sim=8} `std::vector<std::string> ValidateIndirectDraw(uint64_t bufferSize, VkBufferUsageFlags bufferUsage, uint64_t offset, uint32_t drawCount, uint32_t stride, uint32_t commandSize, const IndirectLimits& limits);`

`ValidateIndirectDraw` takes the numbers of one indirect call and the limits of Step 7, and returns every rule of
Step 3 the call breaks, one string a problem. It calls no Vulkan function, so it runs before anything is recorded.
Step 3's cases, each with what broke, when the rule applies, and its VUID:

| Step 3's case: what broke | Checked when | `vkCmdDrawIndirect` | `vkCmdDrawIndexedIndirect` |
|---|---|---|---|
| 9: the usage lacks `VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT` | always | `buffer-02709` | `buffer-02709` |
| 6: the offset, 2, is not a multiple of 4 | always | `offset-02710` | `offset-02710` |
| 5: more than 1 draw without `multiDrawIndirect` | always | `drawCount-02718` | `drawCount-02718` |
| none (case 1: the limit is 4294967295): more draws than `maxDrawIndirectCount` | always | `drawCount-02719` | `drawCount-02719` |
| 8: the stride, 12, below the command's size, 16 (or not a multiple of 4) | more than 1 draw | `drawCount-00476` | `drawCount-00528` |
| 7: the buffer smaller than `IndirectBytesNeeded` | more than 1 draw | `drawCount-00488` | `drawCount-00540` |
| 7b: the same, for one command | exactly 1 draw | `drawCount-00487` | `drawCount-00539` |

A full VUID is `VUID-`, the command's name, `-`, then the table's part: `VUID-vkCmdDrawIndirect-offset-02710`. The
command is told by the size of one command: 20 bytes, a `VkDrawIndexedIndirectCommand`, is `vkCmdDrawIndexedIndirect`'s,
and any other size `vkCmdDrawIndirect`'s. `IndirectBytesNeeded`, given in the header, is the bytes a call reads: the
offset, a whole stride for each command but the last, and the last command's own size; for no draws, the offset.

```
IndirectLimits gpu{true, true, 4294967295u};                         // the course's GPU (Step 7)
VkBufferUsageFlags usage = VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;     // an indirect buffer's usage
std::vector<std::string> a = ValidateIndirectDraw(256u, usage, 0u, 16u, 16u, 16u, gpu);   // a: empty
std::vector<std::string> b = ValidateIndirectDraw(240u, usage, 0u, 16u, 16u, 16u, gpu);   // b: 1 problem, ending "drawCount-00488)"
std::vector<std::string> c = ValidateIndirectDraw(256u, usage, 2u, 15u, 16u, 16u, gpu);   // c: 1 problem, ending "offset-02710)"
std::vector<std::string> d = ValidateIndirectDraw(4096u, usage, 0u, 4u, 16u, 20u, gpu);   // d: 1 problem, ending "drawCount-00528)"
```

`b` and `c` are Step 3's cases 7 and 6; `d` is an indexed call at a stride of 16, below its 20-byte commands.

@details Deeper: `b[0]` and `d[0]` whole, in my answer
`b[0]` is "a buffer of 240 bytes, 256 needed (VUID-vkCmdDrawIndirect-drawCount-00488)" and `d[0]` is "a stride of 16,
which must be a multiple of 4 and at least the command's 20 bytes (VUID-vkCmdDrawIndexedIndirect-drawCount-00528)".
@end

**The contract.** One problem for each row of the table the call breaks, in the table's order, none for a valid call.
Each problem ends with its full VUID and `)`, the command's name chosen by `commandSize`.

Five more cases, each a test's:

| The call | Problems | Why |
|---|---|---|
| 0 draws at an offset of 64, in 16 bytes | none | no draws read nothing: no size rule (Step 3, case 7c) |
| 1 draw at a stride of 12 | none | one command is read at the offset: no stride is used |
| 4 draws, limits false, true, 1 | 02718, then 02719 | the second names `maxDrawIndirectCount`; a test reads them in this order |
| 4 indexed draws at a stride of 20, in 4096 bytes | none | 20 is the indexed command's own size |
| 1 command in 12 bytes | `drawCount-00487` | one draw: the size rule for one |

@byhand
Q: The test of everything at once: 8 bytes, a usage of 0, an offset of 2, 4 draws at a stride of 18, 16-byte commands, on a device without `multiDrawIndirect` (its limit 4294967295). Which problems, in which order?
A: Five, in the table's order: 02709, 02710, 02718, 00476 (18 is not a multiple of 4), 00488 (2 + 3 × 18 + 16 = 72 bytes needed, 8 there). A version that returns at the first problem gives only 02709 ("8 all: stop at the first" in `renders/mutations.out`).
Q: The size compared with "at most" instead of "smaller than". What is `a`?
A: One problem, "a buffer of 256 bytes, 256 needed (VUID-vkCmdDrawIndirect-drawCount-00488)": a buffer of exactly the bytes needed is valid. The size test fails, and so does the GPU test, which checks its own call first ("8 size: strict").
Q: Every stride compared with 20, the indexed command's size, whatever the command. Which of `a` to `d` changes?
A: `a`, `b` and `c`. Each has a stride of 16, now below 20, and gets a problem ending `drawCount-00476)`. So `a` has 1 problem, `b` and `c` 2 each. `d` stays at its 1: its commands are 20 bytes. Five tests fail, "A correct call has no problem" among them ("8 correct: stride against 20 always" in `renders/mutations.out`).

**Also required.** The words before the VUID are yours: the tests read only the VUID, with its `)`, and, in the 02719
problem, the name `maxDrawIndirectCount`. An indexed call's problems must not contain `vkCmdDrawIndirect-`: a test
looks.

**Write** `ValidateIndirectDraw`.

@details Need a reminder? std::to_string and joining strings
`std::to_string(240u)` is the `std::string` "240" (`<string>`). `"a buffer of " + std::to_string(n)` joins a C string
and a `std::string` into a new `std::string`; `+` goes on joining from there. `v.push_back(s)` adds `s` at the end of
a `std::vector`.
@end

@nudge
A call can break several rules at once. When you find one broken, what should happen before you look at the next?

@nudge
The command's name is the same in every VUID of one call. How many times does your function need to decide it?

@nudge
For 0 draws, what does `IndirectBytesNeeded` give, and which row of the table may report it?

@mine

@seen Ten of the 13: every test of the rules runs. Three wait for Step 9's functions.

## Step 9 · The commands {quick sim=9} `std::vector<uint32_t> FirstInstanceViolations(const std::vector<VkDrawIndirectCommand>& commands, const IndirectLimits& limits);   std::vector<VkDrawIndirectCommand> BuildSelfIdentifyingDraws(uint32_t count, uint32_t vertexCount);`

Two functions about the numbers inside the buffer. `BuildSelfIdentifyingDraws` makes `count` commands that each know
which draw they are: with one copy, a draw's `gl_InstanceIndex` is its `firstInstance` (Step 1).
`FirstInstanceViolations` finds the commands a device without `drawIndirectFirstInstance` does not allow (Step 2's
case 4).

@details Deeper: the specification on InstanceIndex, and commands a shader writes
"InstanceIndex begins at the firstInstance parameter to vkCmdDraw or vkCmdDrawIndexed or at the firstInstance member
of a structure consumed by vkCmdDrawIndirect or vkCmdDrawIndexedIndirect". Of what this
lesson measured, only the layer's GPU-assisted validation (Step 2) read the commands in a buffer. It was run only on
commands the CPU wrote, not on those a shader wrote (Step 4).
@end

```
std::vector<VkDrawIndirectCommand> draws = BuildSelfIdentifyingDraws(3u, 6u);   // draws: {6,1,0,0} {6,1,0,1} {6,1,0,2}
IndirectLimits without{true, false, 4294967295u};                          // a device made without the feature
std::vector<uint32_t> bad = FirstInstanceViolations(draws, without);        // bad: 1, 2
IndirectLimits with{true, true, 4294967295u};                              // the course's GPU
std::vector<uint32_t> none = FirstInstanceViolations(draws, with);          // none: empty
```

**The contract.** `BuildSelfIdentifyingDraws` returns `count` commands; command i is `vertexCount` vertices, one
[[instance]], from vertex 0, with `firstInstance` i. `FirstInstanceViolations` returns nothing when the limits have
the feature, and otherwise the index of every command whose `firstInstance` is not 0, in ascending order.

@byhand
Q: `BuildSelfIdentifyingDraws(0u, 6u)`?
A: An empty list: no commands asked for, none made. A test asks for it.
Q: Step 2's case 3, sixteen commands of `firstInstance` 0, given to `FirstInstanceViolations` with `without`. What comes back?
A: Nothing: 0 is allowed without the feature. Case 3's picture, one square for sixteen draws, breaks no rule of Vulkan's. Only the picture shows the mistake.

**Also required.** The last test puts `BuildSelfIdentifyingDraws(16u, 6u)` in a buffer of `INDIRECT_BUFFER` usage,
checks the call with Steps 7 and 8, and draws it with one `vkCmdDrawIndirect` of 16. It expects each draw's colour on
exactly 64 pixels, its 8 by 8 square, with no validation error. It needs a GPU with both features and a limit of at
least 16; elsewhere it is skipped, and says so.

**Write** `FirstInstanceViolations` and `BuildSelfIdentifyingDraws`.

@details Need a reminder? Filling a structure with one brace list
A structure whose members are all public can be given every value at once, in the order its members are declared:
`VkExtent2D e{64u, 32u};` sets `width` to 64 and `height` to 32. `v[i] = {...};` does the same for an element already
in a `std::vector`.
@end

@mine

@seen All 13.

# Run the tests

## Step 10 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 82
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

**Done when** all 13 pass, and `TestEngine.bat 82 upto` passes too. Two of this lesson's tests need a GPU, the last
one with both features; elsewhere they are skipped, and say so. Run here with the lesson's answer, the first said "13
of 13 passing", and the second "883 of 883 passing", with 7 GPU tests of earlier lessons skipped on the course's GPU,
each saying why.

@details Deeper: how the tests themselves were tested
29 wrong versions of the [[reference]] engine's code for this lesson, each one mistake against a rule of Steps 7 to 9,
were run through `TestEngine.bat 82` (`renders/mutations.py`, `renders/mutations.out`). 28 are caught, and none
crashed the run. In two of them, a limit of 1 and `drawIndirectFirstInstance` read as its opposite, the last test was
skipped, as on a GPU without what it needs, so those runs count 12 tests. The one marked "(passes)" cannot be seen on
the course's GPU, which has both features: `multiDrawIndirect` read from `drawIndirectFirstInstance` (Step 7).
@end

@box At work
GPU-driven renderers build on this. A compute pass culls a scene's objects and writes one command for each that
survives. One indirect call draws them all, so the CPU's cost no longer grows with the scene. With Vulkan 1.2's
`drawIndirectCount` the count itself can come from a buffer too, so the culling pass decides how many draws there are.
@end

# Where this shows up next

- [Lesson 83](lesson:83) is draw indirect and multi-draw.
