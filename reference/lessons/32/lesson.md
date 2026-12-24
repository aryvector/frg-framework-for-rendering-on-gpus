lesson: 32
title: Push descriptors, dynamic offsets and descriptor copies
emoji: 📌
kind: Engine
time: about two and a half hours, in two sittings: the warm-up and Steps 1 to 9 (the three ways, each measured on a GPU), then Steps 10 to 17 (the code). Step 9 is a good place to stop.
shape: 4

# Warm-up

One fixit from Lesson 31, about ten minutes. A colleague's frames each fill their buffer, and the validation layer
objects twice a frame: before you open a hint, say in what order a frame's set must be written, recorded and
submitted.

@fixit 31a

# Before you start

@outcome
Three ways to hand a shader its buffer other than a set written for every use. One set is bound at many *dynamic
offsets* into one buffer. *Push descriptors* are recorded into a command buffer, with no set. Descriptors are *copied*
from one set into another. Each is measured on a GPU, working and with its rules broken. Your FRG gains 11 functions
in a new file; 5 of the 12 tests need a GPU.

**Time:** about two and a half hours, in two sittings. The warm-up and Steps 1 to 9 (the three ways, each measured on
a GPU), then Steps 10 to 17 (the code). Step 9 is a good place to stop.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Four ways to give a shader a buffer {background}

**What it is for.** A renderer that draws a thousand objects gives each its own few bytes (where it stands, its
colour). One shader reads them all, so it needs a thousand different answers to "where is my buffer?".

**Where it sits.** Lessons 30 and 31 gave the answer with a *descriptor set*: a group of *descriptors*, small records
that tell a shader where one resource is. A set has the shape of a *set layout*, which lists its *bindings* (each a
number, a descriptor type and a count). Lesson 31's `DescriptorWriter` writes the set, and `vkCmdBindDescriptorSets`
*binds* it: attaches it, at a set number, to the commands recorded after it. A thousand objects, a thousand sets.

Vulkan has three other ways. Each changes where the buffer is named:

@figure three

- a **dynamic offset** keeps one set, written once, and each bind [[moves]] its range along the buffer;
- a **push descriptor** has no set: the descriptors are recorded into the command buffer itself;
- a **copy** fills a new set from one already written.

**How it is measured.** Every run on this page uses Lesson 30's `fill.comp`, a compute shader: its run number `i`
writes `i * 7 + 1` into word `i` of the buffer that set 0, binding 0 names. A dispatch of 4 groups of 64 runs writes
256 words, 1024 bytes. Which words come out filled says which part of which buffer the shader was given. The GPU is
lavapipe, Mesa's Vulkan 1.4.318 driver, `llvmpipe (LLVM 21.1.7, 256 bits)`, which runs on the CPU, on Windows 11 with
the Vulkan SDK 1.4.357's validation layer.

## Step 2 · One set, many slices: dynamic offsets {background}

**What it is for.** One buffer holds every object's slice, and one set serves them all.

**Where it sits.** A binding of type `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC` (or `..._UNIFORM_BUFFER_DYNAMIC`) is
written like a plain storage buffer, with a buffer, an offset and a range. Then each `vkCmdBindDescriptorSets` adds
its own offset, the *dynamic offset*. The specification: "The effective offset used for dynamic uniform and storage
buffer bindings is the sum of the relative offset taken from pDynamicOffsets, and the base address of the buffer plus
base offset in the descriptor set."

**One set, by numbers.** A set written once, with offset 0 and range 1024, bound at 2048, then at 6144, each bind
followed by a dispatch of `fill.comp`:

@terminal renders/make.out 30-32

@figure slices

A word is 4 bytes, so byte 2048 is word 512: the first dispatch wrote words 512 to 767, the second 1536 to 1791. A
thousand objects would take this one set.

## Step 3 · How many offsets, and in what order {background}

**What it is for.** A set may hold several dynamic bindings, and arrays of them. Each bind must say which offset is
whose.

**Where it sits.** The specification: "pDynamicOffsets includes one element for each array element in each dynamic
descriptor type binding in each set. ... within a set, entries are ordered by the binding numbers in the descriptor set
layouts; and within a binding array, elements are in order."

**One set layout, by numbers.** Step 11's test declares binding 5 (two dynamic storage buffers) first and binding 0 (a
dynamic uniform buffer) second. A bind takes three offsets. Whatever order the bindings were added in, the first goes
to binding 0, the second and third to binding 5's elements 0 and 1:

@figure order

**A wrong count.** A *VUID* is the name the specification gives one rule (Lesson 03, Step 6), and the validation layer
(Lesson 10, Step 5) names each rule it sees broken. Step 2's set bound with no offset:

@terminal renders/make.out 33-34

The count "must be equal to the total number of dynamic descriptors".

## Step 4 · Where a slice may start, and end {background}

**What it is for.** A GPU reads a buffer in aligned pieces, so a slice must start on the device's boundary, and it must
end inside the buffer.

**Where it sits.** A dynamic uniform buffer's offset is a multiple of the device's `minUniformBufferOffsetAlignment`
(VUID 01971), a dynamic storage buffer's a multiple of `minStorageBufferOffsetAlignment` (01972); each is a power of
two, at most 256. And the slice must end inside the buffer (01979). The course's GPU:

@terminal renders/make.out 1-4

Both alignments are 16. Step 2's set bound at an offset of 8, then at 7680, whose 1024-byte slice ends at byte 8704 of
an 8192-byte buffer:

@terminal renders/make.out 35-38

So slices of one buffer sit a *stride* apart: a slice's size rounded up to the alignment. 64-byte slices with an
alignment of 256 are 256 bytes apart. FRG's `DynamicStride` (Step 10) does that arithmetic.

One more rule catches a set written with a range of `VK_WHOLE_SIZE`, as Lesson 31's examples write one. Its dynamic
offset must be 0 (VUID-vkCmdBindDescriptorSets-pDescriptorSets-06715):

@terminal renders/make.out 39-40

A dynamic binding is written with one slice's size as its range.

@details Deeper: how many dynamic buffers a pipeline layout may hold
Two limits count them across all the sets of a pipeline layout: `maxDescriptorSetUniformBuffersDynamic`, at least 8 on
every device, and `maxDescriptorSetStorageBuffersDynamic`, at least 4. The course's GPU allows {os|500,000|507,904} of each (the
run's lines 2 and 3).
@end

## Step 5 · Descriptors in the command buffer: push descriptors {background}

**What it is for.** A draw that needs a few descriptors, different every time, with no pool to size and no set to keep
alive.

**Where it sits.** The specification: "Push descriptors are a small bank of descriptors whose storage is internally
managed by the command buffer rather than being written into a descriptor set and later bound to a command buffer."
The same `VkWriteDescriptorSet` list Lesson 31's `MakeWrites` builds goes to `vkCmdPushDescriptorSetKHR`, with a
pipeline layout and a set number, and "the dstSet member is ignored":

@figure push

The command belongs to `VK_KHR_push_descriptor`, a device *extension*: an optional piece of Vulkan that a program asks
for by name (Lesson 05, Step 3). Vulkan 1.4 made it core, as `vkCmdPushDescriptorSet`. FRG makes the device with the
extension and finds the command by name with `vkGetDeviceProcAddr`. The set layout pushed into is made with
`VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR`: a *push set layout*.

**One push, by numbers.** A device made with the extension, its limit, the command found, then `fill.comp` with its
buffer pushed at offset 1024:

@terminal renders/make.out 5-14

Byte 1024 is word 256: filled, with no pool, no set and no `vkUpdateDescriptorSets`. "Push descriptors do not use
dynamic offsets": to give the next draw another slice, push again with another offset.

**The push's two rules.** It takes at least one write (a rule whose VUID ends in `arraylength`). Pushed with none:

@terminal renders/make.out 15-17

And `set` must be the number of the pipeline layout's one push set layout (VUID-vkCmdPushDescriptorSet-set-00364 and
00365).

**Stopped, or let through.** Every test of the course keeps a *messenger* (Lesson 10, Step 9) whose callback returns
`VK_TRUE`, which the layer takes as "do not pass the call on" (Lesson 31, Step 3): *the tests' messenger*. FRG's own
messenger only logs: the call is *let through* to the driver. Breaking a rule is *undefined behaviour*: the driver
need not check it, and anything may happen, a crash included. A push at set 1 of a pipeline layout with one set, let
through, crashed the program in every run (the box below).

@details Deeper: a push at the wrong set number, measured
A push at set 1 of a pipeline layout with one set. Ten runs of each case, each a process of its own:

- with a dispatch after it, under the tests' messenger;
- the same, let through;
- let through, with no dispatch.

@terminal renders/make.out 73-83

The layer reported the push (00364) and the dispatch, whose shader reads a set 0 that nothing was pushed to (08600).
Stopped, the reported calls never reached the driver, and every run ended normally. {os|Let through, the program crashed
in every run, after `vkQueueSubmit` returned, with or without the dispatch.|Let through, the program crashed
in every run, with or without the dispatch: in 3 of the 20 before `vkQueueSubmit` returned, in the others after it.} "SIGSEGV - Segmentation violation signal"
is doctest's name for a {os|Windows *access violation* (exception 0xC0000005)|*segmentation fault*}: a read or write of memory the process may
not touch. When doctest catches one, it prints that name{os| and ends the program with exit code 1|, and the signal ends the program: exit code 0xFFFFFFF5 is -11, signal 11}.
@end

## Step 6 · The rules of a push set layout {background}

**What it is for.** A push set layout holds descriptors that live in a command buffer, so some types and flags are
kept out of it.

**Where it sits.** Four of its rules broken, under the tests' messenger:

@terminal renders/make.out 18-29

Every one reported, and none made: -1000011001 is `VK_ERROR_VALIDATION_FAILED_EXT`. The same four let through:

@terminal renders/make.out 55-67

Reported again, and made by the driver every time (result 0). Nothing but the validation layer stands between these
mistakes and an object that breaks the rules.

@details Deeper: the eight rules, in one table
The four just measured, and four more, not measured, that keep other types and flags out. "FRG checks it" means
`ValidatePushDescriptorLayout` reports it before Vulkan sees the set layout. Each VUID starts with `VUID-`.

| The rule | VUID | Measured here (layer 1.4.357) | FRG checks it |
|---|---|---|---|
| no set is allocated from a push set layout | VkDescriptorSetAllocateInfo-pSetLayouts-00308 | reported; let through, the set was made | no: a rule of allocation, not of the set layout |
| no dynamic buffer in it (why Step 5 pushes again with a new offset instead) | VkDescriptorSetLayoutCreateInfo-flags-00280 | reported; let through, made | yes |
| at most `maxPushDescriptors` descriptors in all (32 on the course's GPU, the specification's minimum) | VkDescriptorSetLayoutCreateInfo-flags-00281 | reported; let through, made | yes |
| at most one push set layout in a pipeline layout | VkPipelineLayoutCreateInfo-pSetLayouts-00293 | reported; let through, made | no: a rule of the pipeline layout |
| no inline uniform block | VkDescriptorSetLayoutCreateInfo-flags-02208 | not measured | yes |
| no mutable descriptor | VkDescriptorSetLayoutCreateInfo-flags-04591 | not measured | yes |
| not also `VK_DESCRIPTOR_SET_LAYOUT_CREATE_HOST_ONLY_POOL_BIT_EXT` | VkDescriptorSetLayoutCreateInfo-flags-04590 | not measured | yes |
| no binding flagged update-after-bind, update-unused-while-pending or variable-count (three of the four flags of the bindless table, Lesson 42, Step 2) | VkDescriptorSetLayoutBindingFlagsCreateInfo-flags-03003 | not measured | yes |
@end

@details Deeper: the rule FRG leaves out
Vulkan 1.4 has one rule more, VUID-VkDescriptorSetLayoutCreateInfo-flags-10354: "If flags contains
VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT, and the VK_KHR_push_descriptor extension is not enabled,
pushDescriptor must be enabled" (1.4's feature for the same thing). It asks nothing of a device made with the
extension, which is the device FRG pushes on (Step 14). And which extensions and features a device has is not in a set
layout's description, so `ValidatePushDescriptorLayout` leaves the rule out: its header lists it under "Not checked".
@end

## Step 7 · Copying descriptors {background}

**What it is for.** Many sets that share most of their descriptors: write one, copy it into the others, and write only
what differs.

**Where it sits.** `vkUpdateDescriptorSets` takes copies as well as writes: its last two parameters, which Lesson 31's
`Update` passed as 0 and null. A `VkCopyDescriptorSet` names a source set, binding and element, a destination set,
binding and element, and a count. The copy is made when the call is made, not recorded into a command buffer.

**One copy, by numbers.** Set A written with a buffer at bytes 4096 to 5119; its binding 0 copied into set B, never
written; then `fill.comp` through set B:

@terminal renders/make.out 41-45

@figure copy

Byte 4096 is word 1024: `fill.comp` through B wrote words 1024 to 1279, A's range. A copy carries the descriptor itself,
the buffer and the range.

**Its rules.** The two bindings' types must be equal (VUID 02632). The same copy into a dynamic storage buffer:

@terminal renders/make.out 46-47

A `SAMPLER` binding with immutable samplers keeps them against a copy as against a write (02753):

@terminal renders/make.out 53-54

And a copy is a write to its destination set: a command buffer that bound the set before the copy "becomes invalid",
the warm-up's rule. Set B bound, then copied into, then submitted:

@terminal renders/make.out 50-52

## Step 8 · Two rules the layer does not report {background}

**What it is for.** A rule the validation layer does not report is broken silently, unless your own check catches it.

**A copy onto itself.** Source and destination may be one set, with one rule, VUID-VkCopyDescriptorSet-srcSet-00349:
"the source and destination ranges of descriptors must not overlap". Set A's binding 0 copied onto itself, under the
tests' messenger, then let through:

@terminal renders/make.out 48-49

@terminal renders/make.out 68-69

Nothing, either way: the validation layer installed here ({os|1.4.357|1.4.370}) does not report it.

**A copy from a binding of count 0.** A binding may be declared with a count of 0, and hold no descriptors. The rule
against copying from one, VUID-VkCopyDescriptorSet-srcBinding-12533 (and 12534 for the destination), {os|is not in the
1.4.357 registry installed here; the 1.4.367 specification has it.|is a newer
one: the 1.4.357 registry does not have it, the 1.4.367 specification does.} Set A's binding 0, of count 0, copied into set B, twenty times, each run a process of
its own:

@terminal renders/make.out 70-72

{os|Nothing, in every run.|Layer 1.4.370 reports it, in every run, so here only the copy onto itself goes unreported. Windows' layer, 1.4.357, reported neither.} FRG's `ValidateDescriptorCopy` (Step 15) reports both rules, and its test checks that it does.

# Part 2 · Where the code goes

## Step 9 · One new file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Descriptors/DescriptorCommands.cpp` (new) | dynamic offsets, then push descriptors, then copies | 10 to 16 |

`frg/include/Descriptors/DescriptorCommands.hpp` declares the eleven functions, and its comments say what each checks.
Everything in the file goes inside `namespace FRG::Descriptors`. A test that pushes makes its device with
`DeviceBuilder::AddRequiredExtension(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME)`: FRG needs no setter of its own for an
extension with no features to turn on. Run `TestEngine.bat 32` before writing anything. All 12 tests wait (the first
two shown):

@terminal sim/step-0.txt 4-9

@terminal sim/step-0.txt 34-49

# Part 3 · Build it

## Step 10 · Dynamic buffers counted {quick sim=10} `bool IsDynamicBuffer(VkDescriptorType type) noexcept;   uint32_t CountDynamicOffsets(const std::vector<DescriptorBinding>& bindings) noexcept;   VkDeviceSize DynamicStride(VkDeviceSize size, VkDeviceSize alignment) noexcept;`

Three small answers about dynamic buffers, none of which needs a GPU or can fail. `IsDynamicBuffer` says whether a
type takes an offset at each bind (Step 2), `CountDynamicOffsets` how many offsets a bind of these bindings takes (Step
3), `DynamicStride` how far apart two slices must start (Step 4). A `DescriptorBinding` is one binding as a set layout
keeps it: `binding`, `type`, `count`, `stages`, `flags`, `immutableSamplers`. `DescriptorSetLayoutBuilder` (Lesson 30,
Step 11) collects them, and `Desc().bindings` is the list:

```
DescriptorSetLayoutBuilder b;
b.AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, VK_SHADER_STAGE_COMPUTE_BIT)       // binding 0: 1 dynamic uniform buffer
 .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, VK_SHADER_STAGE_COMPUTE_BIT, 3u)   // binding 1: 3 dynamic storage buffers
 .AddBinding(2u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT, 8u);  // binding 2: 8 image samplers
bool dynamic = IsDynamicBuffer(b.Desc().bindings[1].type);   // dynamic: true
uint32_t offsets = CountDynamicOffsets(b.Desc().bindings);   // offsets: 4, one per dynamic element
VkDeviceSize stride = DynamicStride(64u, 256u);              // stride: 256, a 64-byte slice rounded up to 256
```

**The contract.** `IsDynamicBuffer` is true for the two `..._DYNAMIC` buffer types only. `CountDynamicOffsets` adds up
the counts of the dynamic bindings. `DynamicStride` rounds `size` up to a multiple of `alignment`, a power of two; an
alignment of 0 or 1 means none, and gives `size` back.

Further cases:

| The call | Gives |
|---|---|
| `IsDynamicBuffer` of `UNIFORM_BUFFER_DYNAMIC` | true |
| `IsDynamicBuffer` of `UNIFORM_BUFFER`, `STORAGE_BUFFER`, `COMBINED_IMAGE_SAMPLER` | false |
| `CountDynamicOffsets({})`, no bindings | 0 |
| `CountDynamicOffsets` of a plain uniform buffer and a plain storage buffer | 0 |
| `DynamicStride(256u, 256u)` / `(257u, 256u)` / `(0u, 256u)` | 256 / 512 / 0 |
| `DynamicStride(100u, 1u)` / `(100u, 0u)` | 100 / 100 |

@byhand
Q: A version that adds 1 for each dynamic binding in place of its count. What is `offsets`?
A: 2, where a bind takes 4: binding 1 is an array of 3, and each element takes its own offset.
Q: A version that clears the low bits of `size` without adding anything first. What is `stride`? And `DynamicStride(257u, 256u)`?
A: 0, and 256: it rounds down. A 64-byte slice would get no room at all.
Q: A version that gives `size` back only for an alignment of 1, and uses the mask for 0. What is `DynamicStride(100u, 0u)`?
A: 0. One less than 0 wraps round to all ones in an unsigned number, the complement of all ones is 0, and every size masked with 0 is 0.

**Write** the three, at the top of the new file, inside `namespace FRG::Descriptors`.

@details Need a reminder? Rounding up with a mask
For a power of two `a`, `a - 1` has every bit below `a`'s own bit set: 256 - 1 is 255, eight ones. `~(a - 1)` flips
every bit, so `x & ~(a - 1)` clears those low bits: it rounds `x` down to a multiple of `a`. 300 & ~255 is 256.
@end

@nudge
Rounding down to a multiple of 256 is `& ~255`. What can you add to `size` first, so that rounding down gives the next
multiple up, and leaves an exact multiple where it is?

@nudge
For which two alignments must the mask not be used at all?

@mine

@seen The type test, the count of offsets, and the stride.

## Step 11 · The offsets checked {think sim=11} `std::vector<std::string> ValidateDynamicOffsets(const std::vector<DescriptorBinding>& bindings, std::span<const uint32_t> offsets, const VkPhysicalDeviceLimits& limits);`

`ValidateDynamicOffsets` checks a list of dynamic offsets, as `vkCmdBindDescriptorSets` would take them for one set of
these bindings, against the device's two alignments (Steps 3 and 4), before anything is recorded. It returns one
message per problem; empty means the offsets fit. `VkPhysicalDeviceLimits` is Vulkan's structure of a device's limits
(a device's are in `device.Properties().limits`, Lesson 10, Step 28); a test fills in only the two it needs:

```
DescriptorSetLayoutBuilder b;
b.AddBinding(5u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, VK_SHADER_STAGE_COMPUTE_BIT, 2u)   // first: binding 5, 2 elements
 .AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, VK_SHADER_STAGE_COMPUTE_BIT);      // second: binding 0
VkPhysicalDeviceLimits limits{};                     // every limit 0
limits.minUniformBufferOffsetAlignment = 256u;       // a dynamic uniform buffer's offsets: multiples of 256
limits.minStorageBufferOffsetAlignment = 64u;        // a dynamic storage buffer's: multiples of 64
const uint32_t byNumber[] = {256u, 64u, 128u};
std::vector<std::string> fine = ValidateDynamicOffsets(b.Desc().bindings, byNumber, limits);
                                // fine: empty. 256 to binding 0; 64 and 128 to binding 5's elements 0 and 1
const uint32_t declared[] = {64u, 128u, 256u};
std::vector<std::string> wrong = ValidateDynamicOffsets(b.Desc().bindings, declared, limits);
                                // wrong: one message, "dynamic offset 0 (binding 0, element 0) is 64, not a
                                // multiple of 256 (VUID-vkCmdBindDescriptorSets-pDynamicOffsets-01971)"
```

**The contract.** A list whose length is not `CountDynamicOffsets(bindings)` gets one message, 00359, and nothing more.
Otherwise each offset is paired with the dynamic bindings by binding number and element. It gets a message when it is
not a multiple of its own type's alignment above 1: 01971 for a uniform buffer, 01972 for a storage buffer.

The messages, word for word:

- `dynamic offsets: N given, M needed, one per dynamic descriptor (VUID-vkCmdBindDescriptorSets-dynamicOffsetCount-00359)`
- `dynamic offset I (binding B, element E) is V, not a multiple of A (VUID-vkCmdBindDescriptorSets-pDynamicOffsets-01971)`,
  with I the offset's place in the list, and `01972` in place of `01971` for a storage buffer

Further cases, with the trace's `limits` and the tests' set layout (binding 0 a dynamic uniform buffer, binding 1 a
dynamic storage buffer):

| `offsets` | Gives |
|---|---|
| 512, 64 | empty |
| 512 | one message: `dynamic offsets: 1 given, 2 needed, ...00359)` |
| none | one message: `dynamic offsets: 0 given, 2 needed, ...00359)` |
| 64, 64 | one message, 01971: 64 is right for the storage buffer, wrong for the uniform one |
| 256, 32 | one message: `dynamic offset 1 (binding 1, element 0) is 32, not a multiple of 64 (...01972)` |
| 7, 13, with both alignments 1, or both 0 | empty: 1 asks for nothing, and 0 is no real limit |
| the trace's bindings and 256, 64, 100 | one message: `dynamic offset 2 (binding 5, element 1) is 100, not a multiple of 64 (...01972)` |

Not checked: 01979 and 06715 (Step 4) need the buffer's size and the written range, which the bindings do not hold.

@byhand
Q: A version that pairs the offsets with the bindings in the order they were declared, without sorting. What is `wrong`?
A: Empty. Binding 5's elements get 64 and 128, binding 0 gets 256, and all three are multiples of their alignments. The offsets the GPU would use are the other way round (Step 3), so a bind that Vulkan rejects passes the check.
Q: A version that judges every offset by `minStorageBufferOffsetAlignment`. What is `wrong`, and what do the tests' 64, 64 give?
A: Both empty: 64 is a multiple of 64. Binding 0 is a uniform buffer, and 01971 asks for a multiple of 256.
Q: A version that moves to the next offset once per binding, not once per element. What do 256, 64, 100 give?
A: Empty. Both of binding 5's elements are judged by the second offset, 64, and the 100 is never read.
Q: A version that does not stop after the count message. What happens to a list of one offset for two bindings?
A: It goes on to pair the offsets, and reads a second offset past the end of a list of one; for an empty list, its first offset through a null pointer. In C++ too that is undefined behaviour: anything may happen, a crash included. The test "Dynamic offsets are checked for their number and their alignment" passes a list of one and then an empty list. Measured with the stop taken out (`renders/mutations.out`, "11 offsets: going on after the count message"), it crashed with doctest's "SIGSEGV - Segmentation violation signal" (Step 5). The crash ended the run at 3 of 12 passing. The run does not show which of the two reads crashed. The test does not count the messages, so it catches the missing stop only through that crash, which undefined behaviour does not promise.

**Write** `ValidateDynamicOffsets`.

@details Need a reminder? std::sort with a lambda
`std::sort(v.begin(), v.end(), less)` puts `v` in order, where `less(x, y)` says whether `x` goes before `y`. A lambda
writes `less` in place: `[](const T* x, const T* y) { return x->n < y->n; }` sorts pointers by the `n` they point at.
It comes from `<algorithm>`.
@end

@nudge
Which step's function says how many offsets a bind of these bindings takes? What should happen at once if the list
holds another number?

@nudge
Vulkan pairs by binding number, whatever the declared order. What can you collect, and sort, without copying the
bindings themselves?

@nudge
How many offsets does an array binding of 2 take, and where does the index into `offsets` move?

@mine

@seen The number and alignment of the offsets, and their order.

## Step 12 · A set bound with its offsets {quick sim=12} `void BindDescriptorSet(VkCommandBuffer commandBuffer, VkPipelineBindPoint bindPoint, VkPipelineLayout layout, uint32_t setIndex, VkDescriptorSet set, std::span<const uint32_t> dynamicOffsets = std::span<const uint32_t>()) noexcept;`

`BindDescriptorSet` records the bind of one set, at index `setIndex` of a pipeline layout, with its dynamic offsets: a
set without dynamic buffers is bound with none, the default. It is Step 2's run in code. Here `set` is one set of one
dynamic storage buffer, written once with offset 0 and range 1024 of `out`, an 8192-byte buffer; `fill` holds
`fill.comp`'s pipeline and pipeline layout over that set layout. `ImmediateSubmit` (Lesson 15, Step 16) records, submits
and waits, and `RecordHostReadBarrier` (Lesson 26, Step 15) lets the CPU read what the shader wrote:

```
const uint32_t first[] = {2048u};                    // the first slice starts at byte 2048
const uint32_t second[] = {6144u};                   // the second at byte 6144
Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, fill.pipeline);
    BindDescriptorSet(cb, VK_PIPELINE_BIND_POINT_COMPUTE, fill.layout, 0u, set, first);    // recorded: set 0, at 2048
    vkCmdDispatch(cb, 4u, 1u, 1u);                                                         // recorded: 256 words
    BindDescriptorSet(cb, VK_PIPELINE_BIND_POINT_COMPUTE, fill.layout, 0u, set, second);   // recorded: set 0, at 6144
    vkCmdDispatch(cb, 4u, 1u, 1u);                                                         // recorded: 256 more
    RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT);
});
// ran: success. out's words 512 to 767 and 1536 to 1791 hold 1, 8, 15, ...; words 0 to 255 are still 0
```

**The contract.** One `vkCmdBindDescriptorSets` of one set, with `setIndex` as its `firstSet`, and the offsets passed on
as given: their number and their data. Nothing is checked here and nothing returned; Step 11's check is the caller's.

Further cases:

| The call | Records |
|---|---|
| the trace's `set`, offset `{0u}` | the set's own range: words 0 to 255 filled, and nothing reported |
| a set with no dynamic buffer, no offsets given | a bind with a count of 0 offsets, whose pointer Vulkan does not read |
| `setIndex` 1, in a pipeline layout of two sets | the set at index 1; whatever is bound at 0 stays there |

@byhand
Q: A version that always binds at index 0, whatever `setIndex` says. What is `ran`, and which words are filled?
A: The same as the trace: the trace binds at 0. Bound at 1 instead, over another set bound at 0 first, the difference shows. `fill.comp` reads set 0, so the other set's buffer is filled and `out` is not. The wrong version puts `set` at 0 and fills `out`. The test binds at 1 over a decoy set, with `fill1.comp`, a copy of `fill.comp` that reads set 1, and fails (`renders/mutations.out`, "12 bind: set index always 0").
Q: A version that leaves the offsets out of the call. What does the layer say at each bind?
A: 00359: a set with one dynamic buffer bound with no offset, Step 3's run. The test fails on any validation error (`renders/mutations.out`, "12 bind: the offsets not passed").

**Write** `BindDescriptorSet`.

@details Need a reminder? std::span and its default
A `std::span<const uint32_t>` is a pointer and a count, made from an array, a vector or nothing. A default
`std::span<const uint32_t>()` is empty: `size()` 0, `data()` null. Its `size()` is a `size_t`, and Vulkan's counts are
`uint32_t`: `static_cast<uint32_t>(offsets.size())` says the narrowing is meant.
@end

@nudge
`vkCmdBindDescriptorSets` binds any number of sets in a row, from `firstSet` on. How do you hand it exactly one, the
`set` parameter?

@mine

@seen One set bound at index 1 at two dynamic offsets filled two slices, and left the start of the buffer alone.

## Step 13 · The push limit, and a push set layout's rules {think sim=13} `uint32_t MaxPushDescriptors(const Devices::Device& device);   std::vector<std::string> ValidatePushDescriptorLayout(const DescriptorSetLayoutDesc& desc, uint32_t maxPushDescriptors);`

Two functions for push set layouts. `MaxPushDescriptors` reads from the device the most descriptors a push set layout may
hold (Step 6's 00281). `ValidatePushDescriptorLayout` checks a set layout's description against the rules of Step 6's
table that the description alone shows, and its count against that limit, before Vulkan sees it. It returns one
message per rule broken, empty when all are kept. Here `device` is made with `VK_KHR_push_descriptor`:

```
uint32_t limit = MaxPushDescriptors(device);          // limit: 32 on the course's GPU
DescriptorSetLayoutBuilder push;
push.AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
    .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR);                // one storage buffer, flagged
std::vector<std::string> fine = ValidatePushDescriptorLayout(push.Desc(), limit);    // fine: empty
DescriptorSetLayoutBuilder plain;
plain.AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);  // the same, not flagged
std::vector<std::string> notPush = ValidatePushDescriptorLayout(plain.Desc(), limit);
                     // notPush: one message, "the set layout lacks
                     // VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR: add it with AddFlags"
```

**The contract.** `MaxPushDescriptors` answers 0 when the physical device does not list `VK_KHR_push_descriptor`, and
otherwise the extension's `maxPushDescriptors`. `ValidatePushDescriptorLayout` gives every message below that applies.

The messages, word for word, with `N` the binding's number:

- `the set layout lacks VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR: add it with AddFlags`
- `a push set layout cannot also have VK_DESCRIPTOR_SET_LAYOUT_CREATE_HOST_ONLY_POOL_BIT_EXT (VUID-VkDescriptorSetLayoutCreateInfo-flags-04590)`
- `binding N is a dynamic buffer (VUID-VkDescriptorSetLayoutCreateInfo-flags-00280), which a push set layout cannot hold`,
  with `an inline uniform block (VUID-VkDescriptorSetLayoutCreateInfo-flags-02208)` or
  `a mutable descriptor (VUID-VkDescriptorSetLayoutCreateInfo-flags-04591)` in place of `a dynamic buffer (...)`
- `binding N has an update-after-bind, update-unused-while-pending or variable-count flag, which a push set layout cannot have (VUID-VkDescriptorSetLayoutBindingFlagsCreateInfo-flags-03003)`
- `the set layout holds T descriptors, and a push set layout at most M (VUID-VkDescriptorSetLayoutCreateInfo-flags-00281)`

Further cases, each set layout flagged as a push set layout unless the row says otherwise, with a limit of 32:

| The set layout | Gives |
|---|---|
| binding 0 a dynamic uniform buffer | one message: `binding 0 is a dynamic buffer (...00280), ...` |
| binding 2 an inline uniform block of 16 bytes, binding 3 a mutable descriptor | two messages, in that order: 02208 for binding 2, 04591 for binding 3 |
| binding 0 flagged update-after-bind, binding 1 flagged partially bound | one message, 03003 for binding 0: partially bound is the one bindless flag 03003 does not name |
| a storage buffer and 31 image samplers | empty; with a limit of 31, one message: `the set layout holds 32 descriptors, and a push set layout at most 31 (...00281)` |
| `MaxPushDescriptors` of a device made without the extension | 32: the physical device still lists it |

@byhand
Q: A version that never chains the push-descriptor structure to `VkPhysicalDeviceProperties2`. What are `limit` and `fine`?
A: `limit` is 0: the structure was never filled. `fine` holds one message, `the set layout holds 1 descriptors, and a push set layout at most 0 (...00281)`.
Q: A version that never asks `IsDynamicBuffer` about a binding's type. What does the first further case give?
A: Nothing: a dynamic uniform buffer passes, and Vulkan forbids it in a push set layout (Step 5: a push takes a new offset by being pushed again).
Q: A version that reports every binding flag, partially bound too. What does the third further case give?
A: Two messages, where one is right: 03003 names update-after-bind, update-unused-while-pending and variable-count only.

**Also required.**

- `MaxPushDescriptors` asks for the extension first: Vulkan allows the structure in a `pNext` chain only where the
  physical device supports it. The 0 is never seen here (the last further case): checked only by reading it.
- The total is added up in 64 bits, so that many 32-bit counts cannot wrap round to a small total. No test has counts
  that large: checked only by reading it.

**Write** the two.

@details Need a reminder? A structure chained to pNext
Many Vulkan structures start with `sType`, which says what the structure is, and `pNext`, a pointer to one more
structure. `vkGetPhysicalDeviceProperties2` fills a `VkPhysicalDeviceProperties2` and every structure chained after it,
so a `VkPhysicalDevicePushDescriptorPropertiesKHR` whose address is in its `pNext` comes back filled. Each structure needs
its own `sType`, or the driver does not know what it is.
@end

@nudge
Where is the limit, if not in `VkPhysicalDeviceLimits`? Which call fills a structure an extension adds, and what must you
ask the physical device before you chain it?

@nudge
`vkEnumerateDeviceExtensionProperties` on `device.PhysicalHandle()` is called twice. What does each call give you?

@nudge
Which of the five messages belong to the whole set layout, and which to one binding? Does any of them stop the others?

@mine

@seen A push set layout's rules, and the limit read from a device with the extension.

## Step 14 · The push {think sim=14} `Core::Result<void> PushDescriptors(const Devices::Device& device, VkCommandBuffer commandBuffer, VkPipelineBindPoint bindPoint, VkPipelineLayout layout, uint32_t set, const DescriptorWriter& writer);`

`PushDescriptors` records a writer's descriptors straight into a command buffer, as the descriptors of set number `set`
of a pipeline layout, with no set allocated or written: Step 5's run in code. Here `device` is made with
`VK_KHR_push_descriptor`, `out` is a 4096-byte buffer, and `fill` holds `fill.comp`'s pipeline and pipeline layout over
a push set layout of one storage buffer. A `DescriptorWriter` is Lesson 31's list of writes:

```
DescriptorWriter writer;
writer.WriteBuffer(0u, out.Handle(), 1024u, 1024u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);   // binding 0: bytes 1024 to 2047
DescriptorWriter nothing;                                                               // no writes at all
Result<void> refused;
Result<void> pushed;
Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, fill.pipeline);
    refused = PushDescriptors(device, cb, VK_PIPELINE_BIND_POINT_COMPUTE, fill.layout, 0u, nothing);
                                              // refused: InvalidArgument, and nothing recorded
    pushed = PushDescriptors(device, cb, VK_PIPELINE_BIND_POINT_COMPUTE, fill.layout, 0u, writer);
                                              // pushed: success; recorded: set 0's binding 0 is out's bytes 1024 to 2047
    vkCmdDispatch(cb, 4u, 1u, 1u);
    RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT);
});
// ran: success. out's words 256 to 511 filled; the validation layer reported nothing
```

**The contract.** The command comes from `vkGetDeviceProcAddr(device.Handle(), "vkCmdPushDescriptorSetKHR")`: null
is `FeatureUnsupported`. Then the writes, `writer.MakeWrites(VK_NULL_HANDLE)` (Lesson 31, Step 11; "the dstSet member
is ignored"): none is `InvalidArgument`. Each refusal is logged at Error and returned, with nothing recorded; otherwise
the push is recorded with the caller's bind point, pipeline layout, set number and every write.

The two details, word for word:

- `vkCmdPushDescriptorSetKHR is not available: the device was made without VK_KHR_push_descriptor (DeviceBuilder::AddRequiredExtension(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME))`
- `the writer holds no writes, and a push needs at least one (VUID-vkCmdPushDescriptorSet-descriptorWriteCount-arraylength)`

Further cases:

| The push | Gives |
|---|---|
| `nothing` or `writer`, on a device made without the extension | `FeatureUnsupported`: on the course's GPU, `vkGetDeviceProcAddr` gives null for the name there |
| `writer` at set 1 of a pipeline layout of one set | undefined behaviour: Step 5's run crashed every time it was let through |

@byhand
Q: A version that asks for the writes before it asks for the command. What does an empty writer on a device without the extension give?
A: `InvalidArgument`, where the device cannot push at all: the test "A push on a device without the extension is refused, naming it" expects `FeatureUnsupported`.
Q: A version that refuses an empty writer with `FeatureUnsupported`. What is `refused`?
A: `FeatureUnsupported`. The test expects `InvalidArgument` with `arraylength` in the detail: the device can push, the writer is what is wrong.

**Also required.**

- Each refusal is logged once, at Error, under the category `DescriptorWriter` (Lesson 05, Step 14; Lesson 10,
  Step 16). No test reads the log, and none pushes to any set but 0 (`renders/mutations.out`, "14 push: an empty
  writer refused without a log line" and "14 push: set number always 0"). Both are checked only by reading them.
- Lesson 10's `DeviceFunctions` (Step 38) has no member for this command: it is Vulkan 1.4's `vkCmdPushDescriptorSet`
  under its extension's name, and `DeviceFunctions` holds no core command. So the lookup is made here, at every push.

Not checked here: whether another Vulkan 1.4 driver gives a pointer for the name on a device made without the extension
(the 1.4.357 specification's table for `vkGetDeviceProcAddr` does not say plainly).

**Write** `PushDescriptors`.

@details Need a reminder? reinterpret_cast of a function pointer
`vkGetDeviceProcAddr` returns `PFN_vkVoidFunction`, a pointer to a function of no parameters. Calling the push needs the
pointer as its real type, `PFN_vkCmdPushDescriptorSetKHR`: `reinterpret_cast<PFN_vkCmdPushDescriptorSetKHR>(...)` says
"the same address, read as this type". Of C++'s named casts, only `reinterpret_cast` converts one function pointer
type into another.
@end

@nudge
What happens if you call a null function pointer? So which question comes before any other?

@nudge
The list `MakeWrites` returns points into the writer. How long must the writer and the list live?

@mine

@seen An empty push refused, a buffer pushed and filled by `fill.comp`, and the push refused on a device without the extension.

## Step 15 · A copy checked {think sim=15} `std::vector<std::string> ValidateDescriptorCopy(const std::vector<DescriptorBinding>& src, const std::vector<DescriptorBinding>& dst, const DescriptorCopy& copy, bool sameSet);`

`ValidateDescriptorCopy` checks one copy against the bindings of the source and destination set layouts, before Vulkan
sees it; `sameSet` says whether the copy's source and destination are one set. A `DescriptorCopy` holds five numbers, in
this order: `srcBinding`, `srcElement`, `dstBinding`, `dstElement`, `count` (1 unless set). The result is one message per
problem; empty means the copy fits:

```
DescriptorSetLayoutBuilder a;
a.AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT, 4u)          // a's binding 0: 4 storage buffers
 .AddBinding(1u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);             // a's binding 1: a uniform buffer
DescriptorSetLayoutBuilder b;
b.AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT, 2u)          // b's binding 0: 2 storage buffers
 .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, VK_SHADER_STAGE_COMPUTE_BIT);     // b's binding 1: a dynamic one
const std::vector<DescriptorBinding>& from = a.Desc().bindings;
const std::vector<DescriptorBinding>& to = b.Desc().bindings;
std::vector<std::string> fine = ValidateDescriptorCopy(from, to, DescriptorCopy{0u, 2u, 0u, 0u, 2u}, false);
                                            // fine: empty. a's elements 2 and 3 into b's 0 and 1
std::vector<std::string> types = ValidateDescriptorCopy(from, to, DescriptorCopy{1u, 0u, 1u, 0u, 1u}, false);
                                            // types: one message, "source binding 1 and destination binding 1 are
                                            // of different types (VUID-VkCopyDescriptorSet-dstBinding-02632)"
```

**The contract.** Every message below that applies. After any of the first three kinds (a binding
missing, a binding of count 0, a copy of none), nothing more: there is nothing left to compare.

The messages, word for word, with `N`, `S` and `D` binding numbers, `F` to `L` the elements, `C` the binding's count:

- `the source set layout has no binding N (VUID-VkCopyDescriptorSet-srcBinding-00345)`, and for the destination
  `the destination set layout has no binding N (VUID-VkCopyDescriptorSet-dstBinding-00347)`
- `source binding N has no descriptors (VUID-VkCopyDescriptorSet-srcBinding-12533)`, and
  `destination binding N has no descriptors (VUID-VkCopyDescriptorSet-dstBinding-12534)`
- `a copy of no descriptors`, FRG's own rule with no VUID: Vulkan allows a copy of 0, which does nothing, and is
  almost always a count left at 0
- `the copy reads elements F to L of source binding N, which has C (VUID-VkCopyDescriptorSet-srcArrayElement-00346)`,
  and `the copy writes elements F to L of destination binding N, which has C (VUID-VkCopyDescriptorSet-dstArrayElement-00348)`
- `source binding S and destination binding D are of different types (VUID-VkCopyDescriptorSet-dstBinding-02632)`
- `destination binding N has immutable samplers, which a copy may not replace (VUID-VkCopyDescriptorSet-dstBinding-02753)`
- `within one set, the copy's source and destination elements overlap (VUID-VkCopyDescriptorSet-srcSet-00349)`

Further cases, with the trace's `from` and `to` unless the row says otherwise. Each message alone is one case; these combine them or sit on an edge:

| The copy | Gives |
|---|---|
| `{3u, 0u, 7u, 0u, 0u}` | three messages, 00345, 00347 and the copy of none, and nothing more |
| a `SAMPLER` into a `SAMPLER` with immutable samplers / out of one | 02753 / empty |
| a `COMBINED_IMAGE_SAMPLER` into one with immutable samplers | empty: 02753 is for `SAMPLER` only |
| `from` onto itself, `{0u, 0u, 0u, 1u, 2u}`, `sameSet` true | one message, 00349: elements 0 and 1 onto 1 and 2 |
| the same with `{0u, 0u, 0u, 2u, 2u}`, or with `sameSet` false | empty: apart, or two sets |
| one set, binding 0 element 0 onto binding 1 element 0, `sameSet` true | empty: two bindings hold different descriptors |

@byhand
Q: A version that never compares the two types. What is `types`?
A: Empty: a uniform buffer copied into a dynamic storage buffer passes, and Vulkan reports 02632 (Step 7's run).
Q: A version that reports a missing source and stops there, before it looks at the destination. What does `{3u, 0u, 7u, 0u, 1u}` give?
A: One message, 00345, where two are right: 00345 and 00347. The test checks each case on its own, so this version passes all 12 (`renders/mutations.out`, "15 copy: the destination asked about only when the source is fine"): checked only by reading it.
Q: A version that refuses immutable samplers in a destination of any type. What does the combined image sampler row give?
A: One message, 02753, for a copy Vulkan allows.
Q: A version that judges overlap whatever `sameSet` says. What does the row with `sameSet` false give?
A: One message, 00349, for two sets, which never overlap.
Q: A version that judges overlap by element numbers alone, on any two bindings. What does the last row give?
A: One message, 00349, though binding 0's element 0 and binding 1's element 0 are different descriptors.

**Also required.**

- The element plus the count is summed in 64 bits: an element near 2^32 plus a count wraps round in 32 bits to a small
  number that fits. No test copies that far (`renders/mutations.out`, "15 copy: the destination range summed in 32
  bits"): checked only by reading it.

**Write** `ValidateDescriptorCopy`.

@nudge
Which messages leave nothing to compare after them? Report all of those before you stop.

@nudge
A small lambda that finds a binding by number, and returns a pointer or `nullptr`, serves both sides. What do you do
when it finds nothing?

@nudge
Two ranges of length n, one starting at a and one at b, overlap when each starts before the other ends. Which two
conditions must hold before that question is asked at all?

@mine

@seen A copy's rules that its bindings show, the overlap within one set included.

## Step 16 · The copy {quick sim=16} `VkCopyDescriptorSet MakeDescriptorCopy(VkDescriptorSet src, VkDescriptorSet dst, const DescriptorCopy& copy) noexcept;   void CopyDescriptors(const Devices::Device& device, VkDescriptorSet src, VkDescriptorSet dst, std::span<const DescriptorCopy> copies);`

`MakeDescriptorCopy` turns one of FRG's copies into the `VkCopyDescriptorSet` Vulkan reads, from set `src` to set
`dst`. `CopyDescriptors` applies a list of copies from one set to another: Step 7's run in code. Here `a` and `b` are two
sets of one set layout, one storage buffer at binding 0. `a` is written with `out`, bytes 4096 to 5119, and `b` with
bytes 0 to 1023. `fill` holds `fill.comp`'s pipeline and pipeline layout over that set layout:

```
VkCopyDescriptorSet made = MakeDescriptorCopy(a, b, DescriptorCopy{1u, 2u, 3u, 4u, 5u});
                 // made: sType VK_STRUCTURE_TYPE_COPY_DESCRIPTOR_SET, pNext null; srcSet a, srcBinding 1,
                 // srcArrayElement 2; dstSet b, dstBinding 3, dstArrayElement 4; descriptorCount 5
const DescriptorCopy first{0u, 0u, 0u, 0u, 1u};                        // binding 0, element 0 into binding 0, element 0
CopyDescriptors(device, a, b, std::span<const DescriptorCopy>(&first, 1u));   // b's binding 0: out, bytes 4096 to 5119
Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, fill.pipeline);
    BindDescriptorSet(cb, VK_PIPELINE_BIND_POINT_COMPUTE, fill.layout, 0u, b);   // recorded: b at set 0, no offsets
    vkCmdDispatch(cb, 4u, 1u, 1u);
    RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT);
});
// ran: success. out's words 1024 to 1279 filled: the range a was written with; no validation message
```

**The contract.** Each field from its own: the two sets into `srcSet` and `dstSet`, the bindings into `srcBinding` and
`dstBinding`, `srcElement` into `srcArrayElement`, `dstElement` into `dstArrayElement`, `count` into `descriptorCount`,
with `sType` set and `pNext` null. `CopyDescriptors` gives every copy of the list, in order, to one
`vkUpdateDescriptorSets` with no writes. Neither checks anything (that is Step 15) or can fail.

Further cases:

| The call | Gives |
|---|---|
| `CopyDescriptors` with an empty list | a `vkUpdateDescriptorSets` of nothing, which does nothing |
| a set written and copied in one go | not this function: Vulkan does the writes of one `vkUpdateDescriptorSets` first, then its copies, so write with Lesson 31's `Update`, then copy |

@byhand
Q: A version that puts `srcElement` into `dstArrayElement`, and `dstElement` into `srcArrayElement`. What are `made`'s two elements?
A: `srcArrayElement` 4 and `dstArrayElement` 2. All five numbers are `uint32_t`, so crossing any two compiles; only five different numbers, read back each from its own field, show it.
Q: A version that fills `dstBinding` from `srcBinding`. What is `made.dstBinding`? And the GPU part of the trace?
A: 1. The GPU part copies binding 0 to binding 0, so it fills words 1024 to 1279 all the same: only the five different numbers catch it.

**Also required.**

- Every copy goes in one `vkUpdateDescriptorSets`, in the list's order, as Lesson 31's `Update` gives all its writes
  at once. The test copies one descriptor, so one call per copy passes it (`renders/mutations.out`, "16 copy: one call
  per copy"): checked only by reading it.

**Write** the two.

@details Need a reminder? Value-initialising a Vulkan structure
`VkBufferCreateInfo info{};` sets every member to zero: `pNext` null, every number 0, every handle null. Then only the
members that matter are set. Without the `{}`, a local structure's members hold whatever was in that memory.
@end

@nudge
`vkUpdateDescriptorSets` takes writes and copies. What do you pass for the writes, to make the call a copy and nothing
else?

@mine

@seen A copy carried set A's descriptor into set B, and `fill.comp` through B filled A's buffer.

# Run the tests

## Step 17 · Run the tests {quick}

```
cd frg
REM this lesson
TestEngine.bat 32
REM this lesson and every one before it
TestEngine.bat 32 upto
```

@tests
Only the two dynamic buffer types take dynamic offsets | `IsDynamicBuffer`
A dynamic array binding takes one offset per element | `CountDynamicOffsets`
A stride is the size rounded up to the alignment | the mask
Dynamic offsets are checked for their number and their alignment | 00359, 01971, 01972
Dynamic offsets go to the bindings in order of binding number | sorted by number
One set bound at two dynamic offsets fills two slices of one buffer | `BindDescriptorSet`
A push set layout's rules are checked before Vulkan sees it | the flag, 04590, 00280, 02208, 04591, 03003, 00281
The push descriptor limit is read from the device | `MaxPushDescriptors`
Pushed descriptors reach the shader with no set at all | `PushDescriptors`, and the empty push
A push on a device without the extension is refused, naming it | the null pointer
A copy's rules are checked before Vulkan sees it | 00345, 12533, 00347, 12534, 00346, 00348, 02632, 02753, 00349, and FRG's own "a copy of no descriptors"
A copy carries what one set says into another | `CopyDescriptors`

**Done when** all 12 pass, and `TestEngine.bat 32 upto` passes too. Five need a GPU; on a machine without one they
are skipped, and say so. Three of them watch the validation layer, where it is installed, and fail on any validation
error.

@box At work
The price of one buffer for many objects: on a device whose offset alignment is 256, each slice wastes up to 255
bytes.
@end

# Going deeper

@details Deeper: what the tests catch
`renders/mutations.py` breaks the reference engine's Lesson 32 code one way at a time, 40 ways, and runs
`TestEngine.bat 32` against each (its output is `renders/mutations.out`). 33 are caught. The 7 that pass all 12 tests
are the ones this page calls "checked only by reading it":

- the limit read without asking for the extension;
- the push set layout's total, and the copy's destination range, added up in 32 bits;
- an empty push refused without a log line;
- every push to set 0;
- the destination asked about only when the source is fine;
- one call per copy.

Two of the 33 were caught only by a crash, which undefined behaviour does not promise:

- going on after the count message (Step 11);
- a missing destination binding not reported, whose next line reads that binding's count through a null pointer.
@end

@details Push descriptor templates
`vkCmdPushDescriptorSetWithTemplateKHR` pushes a whole set from a block of the program's own memory, by a template
(`vkCreateDescriptorUpdateTemplate` with `VK_DESCRIPTOR_UPDATE_TEMPLATE_TYPE_PUSH_DESCRIPTORS_KHR`) that says where in
the block each binding's info is. So no `VkWriteDescriptorSet` list is built per draw. It is the same idea as
Lesson 31's update templates, for pushes. FRG does not use it.
@end

@details Dynamic offsets and push constants
Per-object data has reached a shader three ways so far:

- a slice of a buffer through a dynamic offset (this lesson);
- a push descriptor pointing at the slice, pushed again with another offset for the next draw (Step 5);
- push constants, a few bytes recorded straight into the command buffer with `vkCmdPushConstants`.

Push constants are the smallest and need no buffer at all, but hold `maxPushConstantsSize` bytes (128 on any device,
256 on every Vulkan 1.4 device, Lesson 30, Step 6).
@end

# Where this shows up next

- [Lesson 41](lesson:41) hands out a bindless table's slots, and [Lesson 42](lesson:42) builds the table: one set
  with thousands of slots, written a slot at a time, which needs neither offsets nor pushes.
