lesson: 31
title: Descriptor writing and update
emoji: ✍️
kind: Engine
time: about two hours: ten minutes of warm-up, forty minutes for Steps 1 to 9 (what a write is, measured on the course's GPU), then four build steps. Step 9 is a good place to stop.
shape: 4

# Warm-up

One fixit from Lesson 30, about ten minutes. A colleague's particles all move, and the validation layer objects:
before you open a hint, read the shader's two declarations against the set layout's two bindings.

@fixit 30a

# Before you start

@outcome
A set from Lesson 30's pool holds nothing until it is written. This lesson writes it: one `vkUpdateDescriptorSets`
call, carrying one write per binding. Then FRG's `DescriptorWriter`, which collects the writes and applies them, and
`ValidateDescriptorWrites`, a check of the writes against the set layout that runs without a GPU. Your FRG gains 11
functions; 2 of the 18 tests need a GPU.

**Time:** about two hours. Ten minutes of warm-up, forty minutes for Steps 1 to 9 (what a write is, measured on the
course's GPU), then four build steps. Step 9 is a good place to stop.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What a write says {background}

**What it is for.** A shader finds a buffer or a texture by a set and a binding (Lesson 30, Step 1), where it reads a
descriptor, a small record of where the resource is (Lesson 17, Step 7). Lesson 30 allocated a set; it holds nothing
until written (Lesson 30, Step 4).

**Where it sits.** A binding declared with a count of 4 (`AddBinding`'s count, Lesson 30, Step 11) is an array of 4
descriptors, its *elements* 0 to 3. A *write* is one `VkWriteDescriptorSet`: which set, which binding, from which
element, how many descriptors, their type, and a pointer to what they describe. `vkUpdateDescriptorSets` takes a list
of writes and performs them "in the order they appear in the array". Every quotation on this page is from the Vulkan
specification, version 1.4.357, the version of the SDK installed here.

**One write, by numbers.** Binding 1 an array of 4 sampled images, and a write of 2 descriptors from element 2:

@figure write

The type chooses the pointer:

| Descriptor type | The write's pointer | Each entry holds |
|---|---|---|
| uniform or storage buffer | `pBufferInfo` | a buffer, an offset, a range (Step 5) |
| sampler, sampled image, storage image, combined image sampler | `pImageInfo` | a sampler, an image view, an image layout, each used if the type needs it (Step 6) |
| uniform or storage texel buffer | `pTexelBufferView` | a buffer view |
| acceleration structure | none: a structure on the write's `pNext` (Step 11) | the structure's handle |

Three types are new. A *storage image* is an image a shader reads and writes by integer texel coordinates, with no
sampler ([Lesson 56](lesson:56)). A *texel buffer* is a buffer a shader sees as texels of one format, through a buffer view that names
the buffer, the format and the range. An *acceleration structure* is a scene's triangles in a tree that rays are
tested against ([Lesson 114](lesson:114)). This lesson only writes their descriptors.

## Step 2 · A texture through a set {background}

**What it is for.** Every shader lesson so far was handed its texture by `shadertool`. This is how: an image, its view
and a sampler (Lessons 26 to 28), written into a set.

**Where it sits.** The tests' `sample.comp` reads a 2 by 1 texture, black then white, at 0.5 across, between the two
texel centres (Lesson 27, Step 1), and writes the red it got into a buffer:

```
#version 450
layout(local_size_x = 1) in;
layout(set = 0, binding = 0) uniform sampler2D tex;
layout(set = 0, binding = 1) buffer Out { float v[]; } outBuf;
void main() { outBuf.v[0] = texture(tex, vec2(0.5, 0.5)).r; }
```

Binding 0 is a *combined image sampler*: one descriptor holding the image's view, the sampler and the layout, from one
image info. Binding 1 is a storage buffer.

**One sample, by numbers.** Every run on this page is on the course's GPU, Mesa's lavapipe, `llvmpipe (LLVM 21.1.7,
256 bits)`, on Windows 11, with this validation layer:

@terminal renders/make.out 4-4

Written with a linear sampler:

@terminal renders/make.out 24-25

The linear filter (Lesson 28, Steps 1 and 2) blended black and white: 127.5 of 255, which this GPU rounds {os|up|to the even level} (Lesson
28, Step 5) to 128 of 255, 0.502.

## Step 3 · A wrong write {background}

**What it is for.** `vkUpdateDescriptorSets` returns `void`: it has no result to fail with. A wrong write is reported by
the validation layer (Lesson 10, Step 5), at the update, or by nothing.

**Where it sits.** Three wrong writes into a set whose set layout has one storage buffer at binding 0:

@terminal renders/make.out 5-10

**Three writes, by numbers.** Binding 3 breaks 00315: the binding "must be less than or equal to the maximum value of
binding" in the set layout, here 0. A uniform buffer breaks 00319: the type "must match the type of dstBinding". Two
descriptors where binding 0 holds one break 00321, because no binding comes after it (Step 4 says why that matters).

A report does not stop a call by itself. The layer hands its message to a messenger (Lesson 10, Step 5). FRG's
messenger answers `VK_FALSE`, and the call goes on to the driver. The tests' messenger answers `VK_TRUE`, and the
layer stops the call, as a rule (Step 6 has a report that did not stop its call). Every run on this page keeps the
tests' messenger, except those marked "let through" (FRG's way) and those with every layer off. Measured, each run a
process of its own:

@terminal renders/make.out 49-56

An access violation is a touch of memory the process may not use. A wrong write passed on is undefined; here it was a
{os|crash, in all 40 runs.|crash in 20 of the 40 runs, and in the other 20 the call returned.}

@details Deeper: writes to a binding that holds no descriptors
A binding number the set layout skips, or one declared with a count of 0, breaks 00316. The binding "must be a binding
with a non-zero descriptorCount", and "Bindings that are not specified have a descriptorCount and stageFlags of zero".
A set layout of no bindings at all has a rule of its own, 10009: the binding "must be a binding with a non-zero ...
bindingCount". Each case in processes of its own, with the layer (stopping what it reports) and with every layer
turned off:

@terminal renders/make.out 32-48

{os|`vulkan_lvp.dll` is lavapipe: one call, sometimes a crash and sometimes not.|Here every call returned, in every run. On Windows the last case, with every layer off, crashed in 19 of its 20 runs: a wrong write can pass without a sign on one driver and crash on another.} The second case, let through:

@terminal renders/make.out 57-59

Without the layer, FRG's check (Step 10) is the only report of all four, and it comes before the call{os| that crashes|}.
@end

## Step 4 · A write that runs on into the next binding {background}

**What it is for.** Step 3's third write had no binding after binding 0. With one, the same write is valid. The
specification calls it a *consecutive binding update*: "If the dstBinding has fewer than descriptorCount array elements
remaining starting from dstArrayElement, then the remainder will be used to update the subsequent binding".

**Where it sits.** The bindings carried into "must have identical VkDescriptorType, VkShaderStageFlags,
VkDescriptorBindingFlagBits, and immutable samplers references".

**One carry, by numbers.** A set layout of two storage buffers, and one write of two descriptors at binding 0. Its two
buffer infos are bytes 0 to 1023 and bytes 2048 to 3071 of one buffer (words 0 to 255 and 512 to 767). A shader,
`fill2.comp`, fills words 0 to 255 of each binding's range:

@terminal renders/make.out 11-13

@figure carry

Both bindings were written, by one write that names only binding 0. The rule's other half, measured:

@terminal renders/make.out 14-15

Let through, the layer reports 00321 as well: it counts no room in a binding of another type.

@terminal renders/make.out 60-63

Under the tests' messenger again:

@terminal renders/make.out 30-31

## Step 5 · Buffers: where they start, and how much {background}

**What it is for.** A buffer info says which bytes of a buffer the shader sees: `offset`, where they start, and
`range`, how many. `VK_WHOLE_SIZE` as the range means "the range from offset to the end of the buffer".

**Where it sits.** The offset must be a multiple of the device's alignment for that kind of buffer
(VUID-VkWriteDescriptorSet-descriptorType-00327 for uniform buffers, 00328 for storage buffers). The range must not be
larger than the device's maximum for the type, `VK_WHOLE_SIZE` included. The course's GPU:

@terminal renders/make.out 1-3

**One offset, by numbers.** 8 is not a multiple of 16:

@terminal renders/make.out 16-17

A uniform buffer that is a slice of a large buffer gets the slice's size as its range, not
`VK_WHOLE_SIZE`: this GPU allows 65,536 bytes for a uniform buffer.

## Step 6 · Images: the layout written, and immutable samplers {background}

**What it is for.** An image info names a layout (Lesson 26): "the layout that the image subresources accessible from
imageView will be in at the time this descriptor is accessed". Not the layout now: the one when the shader reads it.

**Where it sits.** The layer can compare the two only at the submit, the first moment it knows both.

**One layout, by numbers.** Measured on Step 2's texture:

@terminal renders/make.out 26-27

The shader ran: the result was set to -1 before each submission. {os|The report names the draw commands' VUID; the
dispatch's own, VUID-vkCmdDispatch-None-09600, has the same words.|The report names the dispatch's
own VUID.} It did not stop the submission, though the tests'
messenger answered `VK_TRUE`: `vkQueueSubmit` returned 0, `VK_SUCCESS`. That is measured here, not explained. What
another GPU reads from an image in the wrong layout is not defined.

An *immutable sampler* (Lesson 30, Step 8) is part of the set layout, and a write cannot replace it. For a `SAMPLER`
binding, a write is not allowed at all (VUID-VkWriteDescriptorSet-descriptorType-02752): the binding holds its samplers
from allocation. For a combined image sampler, the write goes through and half of it counts: "the image views are
updated, but the sampler updates are ignored". Measured:

@terminal renders/make.out 28-29

1.0 is white: the nearest sampler took column floor(0.5 × 2) = 1, the white texel (Lesson 28, Step 1).

## Step 7 · When a set may be written {background}

**What it is for.** Vulkan does not say whether a command buffer takes a set's descriptors when it is recorded or when
it runs. So the specification forbids the cases where the answer would matter.

**Where it sits.** If a set "is bound, accessed, or modified by any command that was recorded to a command buffer which
is currently in the recording or executable state", writing it means "that command buffer becomes invalid". And the
set written "must not be used by any command that was recorded to a command buffer which is in the pending state"
(VUID-vkUpdateDescriptorSets-None-03047).

@figure when

**One frame, by numbers.** Both cases, on the course's GPU:

@terminal renders/make.out 18-23

00070 says the command buffer must be "in the pending or executable state": the write after recording made it invalid.
-1000011001 is `VK_ERROR_VALIDATION_FAILED`, the answer for a call the layer stopped (Step 3). Lesson 30, Step 19 is
the same rule for resetting a pool; Lesson 42, Step 2 has the flags that relax it.

## Step 8 · The framework's two halves {background}

**What it is for.** FRG adds two things to `vkUpdateDescriptorSets`. A *writer*, `DescriptorWriter`, collects the
writes of one set, a call each, and applies them in one `vkUpdateDescriptorSets`. A *check*,
`ValidateDescriptorWrites`, compares a writer's writes with the bindings of the set layout, which Lesson 30's `Build`
kept for this (`DescriptorSetLayout::Bindings`, Lesson 30, Step 14).

**Where it sits.**

@figure writer

The check is pure comparison. It is not part of `Update` because a set does not say which set
layout it came from; the caller has both, and calls the check in a test or a debug build.

**One check, by numbers.** Step 1's set layout and write, with a write of binding 0 added. The check returns one
message: `binding 1 has 2 of its 4 elements never written, the first at element 0: a shader that uses the array uses
them all, unless the binding is PARTIALLY_BOUND`. It judges the writes as all a new set is given.

It reports the layer's rules of Step 3 and 02752 (Step 6), with their VUIDs, and a write of no descriptors. It adds two
rules of FRG's own: a write that runs on into the next binding (Step 4), and an element written twice, where the
second write wins silently. Two writes to one binding meet only where their elements do:

@figure overlap

The layer can report a binding or element never written only later, at a dispatch or draw that uses it. The check
finds them at once. It sorts one binding's writes by their first element and walks them with one number, how far the
elements are covered so far:

@figure gaps

# Part 2 · Where the code goes

## Step 9 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Descriptors/DescriptorSetLayout.cpp` (yours, from Lesson 30) | the check of the writes, then `DescriptorWriter` | 10 to 13 |

They go after Lesson 30's functions, inside `namespace FRG::Descriptors`, before its closing brace. The check names
types with Lesson 30's `DescriptorTypeName` (Lesson 30, Step 18), which sits in the file's unnamed namespace: a
function there is private to the file and seen only below it. Run `TestEngine.bat 31` from the `frg` folder before
writing anything. All 18 tests wait (the first two shown):

@terminal sim/step-0.txt 4-9

@terminal sim/step-0.txt 46-61

# Part 3 · Build it

## Step 10 · The check of the writes {think sim=10} `std::vector<std::string> ValidateDescriptorWrites(const std::vector<DescriptorBinding>& layout, const std::vector<PlannedWrite>& writes);`

`ValidateDescriptorWrites` is Step 8's check. `layout` is what `Bindings()` gives, each a `DescriptorBinding` (number,
type, count, stages, then flags and immutable samplers). `writes` is the writes planned for a new set, each a
`PlannedWrite`: binding, type, count, first element. Step 8's example, as code:

```
std::vector<DescriptorBinding> layout{
    {0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT},   // binding 0: one uniform buffer
    {1u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 4u, VK_SHADER_STAGE_COMPUTE_BIT}};   // binding 1: an array of 4 images
std::vector<PlannedWrite> writes{
    {0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1u, 0u},      // binding 0: 1 descriptor, from element 0
    {1u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 2u, 2u}};      // binding 1: 2 descriptors, from element 2
std::vector<std::string> problems = ValidateDescriptorWrites(layout, writes);
    // problems: one message, "binding 1 has 2 of its 4 elements never written, the first at element 0: a shader
    // that uses the array uses them all, unless the binding is PARTIALLY_BOUND"
writes.push_back({1u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 2u, 0u});    // binding 1: elements 0 and 1 as well
problems = ValidateDescriptorWrites(layout, writes);                 // problems: empty
```

**The contract.** One message per problem, in the order found, each naming the binding and, where Vulkan has a rule,
its VUID. Empty when every binding that must be filled is filled, each element once, with the binding's type.

Further cases. A write is given as its binding, then its count and first element where they matter; `...` stands for
the rest of a message shown in full above it. First, writes with nothing to compare against, in a set layout of
binding 0, one uniform buffer, and binding 2, a uniform buffer of count 0 (declared, holding nothing, and the highest):

| The writes | `problems` |
|---|---|
| 0, then 3 | `a write to binding 3, which the set layout does not declare (VUID-VkWriteDescriptorSet-dstBinding-00315)`: past the highest, 2 |
| 0, then 1 | the same for binding 1, with 00316: a number the set layout skips |
| 0, then 2 | `a write to binding 2, which the set layout does not declare with any descriptors (VUID-VkWriteDescriptorSet-dstBinding-00316)` |
| 0, into a set layout of no bindings | the same as the first row for binding 0, with 10009 (Step 3) |
| 0 with a count of 0, into one uniform buffer | `a write to binding 0 of no descriptors (VUID-VkWriteDescriptorSet-descriptorCount-arraylength)`, then `binding 0 is never written: a dispatch or draw whose shader uses it is invalid (VUID-vkCmdDispatch-None-08114, for a dispatch)` |

Each of these ends that write's checks. Types next; "the second" is a set layout of binding 0 a `SAMPLER` with an
immutable sampler, binding 1 a sampled image, binding 2 a combined image sampler with an immutable sampler:

| The set layout | The writes | `problems` |
|---|---|---|
| 0 a combined image sampler | a uniform buffer | `binding 0 is a combined image sampler in the set layout, and the write a uniform buffer (VUID-VkWriteDescriptorSet-descriptorType-00319)` |
| 0 a storage image | a sampled image | the same words, `a storage image` and `a sampled image` |
| the second | 0 as a `SAMPLER`, 1, 2 | `binding 0 has immutable samplers, which a write may not replace (VUID-VkWriteDescriptorSet-descriptorType-02752)` |
| the second | 0 as a sampled image, 1, 2 | 00319, `a sampler` and `a sampled image`: 02752 is for writes of type `SAMPLER` |
| the second | 1, 2 | nothing: binding 0 holds its sampler from allocation |
| the second | 1 | `binding 2 is never written: ...`: its sampler is fixed, its image is not |

A wrong type does not end the checks: the range still says which elements were meant. Ranges, on combined image
samplers:

| The set layout | The writes | `problems` |
|---|---|---|
| 0 of 4 | 6 from 0 | `the write of elements 0 to 5 of binding 0 runs past its 4: one write, one binding (VUID-VkWriteDescriptorSet-dstArrayElement-00321)` |
| 0 and 1, 4 each | 0: 6 from 0; 1: 4 from 0 | the same, ending `(Vulkan would carry the rest into the bindings after it, if they match)`: the 2 left over fit in binding 1 |
| 0 of 4, 1 of count 0 | 6 from 0 | the first row's message, 00321: a binding of count 0 holds none of the rest |
| 0 and 1, 4 each | 10 from 0 | `elements 0 to 9 ...` with 00321 (6 left over, room for 4), then `binding 1 is never written: ...` |
| 0 of 4 | 2 from 4,294,967,295 | `elements 4294967295 to 4294967296 ...` with 00321, then `binding 0 is never written: ...` |
| 0 of 4 | 4 from 0, or 2 from 2 | no "runs past": a write that ends at the count is inside |
| 0 one uniform buffer | it, twice | `binding 0 has elements written twice: the second write wins` |
| the same | it, three times | that message twice, once per write after the first |
| 0 of 8 | 1 from 0, 1 from 1, 6 from 2 | nothing: three slots that meet nowhere |
| 0 of 8 | 4 from 0, 2 from 3 | written twice (element 3), then `binding 0 has 3 of its 8 elements never written, the first at element 5: ...` |

The walk, after the last write:

| The set layout | The writes | `problems` |
|---|---|---|
| 0 of 4 | 2 from 2, then 2 from 0 | nothing |
| 0 of 4 | 1 from 0, 1 from 3 | `binding 0 has 2 of its 4 elements never written, the first at element 1: ...` |
| 0 of 8 | 2 from 2, 2 from 6 | `4 of its 8 ..., the first at element 0` (Step 8's figure) |
| 0 a uniform buffer, 1 a combined image sampler | 0 | `binding 1 is never written: ...` |
| 0 of 4, `PARTIALLY_BOUND` | 2 from 2 | nothing |
| 0 a uniform buffer, 1 of count 0, 2 of 1,024 `PARTIALLY_BOUND` | 0 | nothing |
| no bindings | none | nothing |

@byhand
Q: A version that adds the first element and the count in 32 bits. 2 from element 4,294,967,295 into a binding of 4?
A: Only `binding 0 has 7 of its 4 elements never written, the first at element 0: ...`. 4,294,967,295 + 2 wraps round to 1 in 32 bits, which is not past 4, so nothing "runs past". The walk then meets a range that ends before it starts. Elements 0 to 3 count as missing before its start, its end moves the mark to 1, and elements 1 to 3 are counted again.
Q: A version that finds the highest binding among those with descriptors only. The first table's write to binding 2?
A: The same words with 00315 in place of 00316: binding 0 becomes the highest, and 2 looks past it.
Q: A version that takes a binding of count 0 as declared. The same write?
A: `the write of elements 0 to 0 of binding 2 runs past its 0: one write, one binding (VUID-VkWriteDescriptorSet-dstArrayElement-00321)`, and no "does not declare".
Q: A version that, finding an earlier range this one meets, does not stop looking. One uniform buffer written three times?
A: Three "written twice" messages: one for the second write, two for the third, which meets both earlier ones.
Q: A version that reports two writes to one binding whatever their elements. 1 from 0, 1 from 1, 6 from 2, into 8?
A: Two "written twice" messages, for writes that meet nowhere: a bindless table written a slot at a time would be reported at every slot.
Q: A version that walks the ranges in the order they were written. 2 from 2, then 2 from 0, into 4?
A: `binding 0 has 2 of its 4 elements never written, the first at element 0: ...`. [2, 4) comes first, starts past the mark at 0, and moves the mark to 4, the end: the walk stops before [0, 2) is seen.
Q: A version whose walk counts a range's start without the limit of the binding's count. 2 from 4,294,967,295 into 4?
A: `binding 0 has 4294967295 of its 4 elements never written, the first at element 0: ...`, after the "runs past" message, in place of `binding 0 is never written`.
Q: A version that walks a `PARTIALLY_BOUND` binding like any other. 2 from 2 into 4, `PARTIALLY_BOUND`?
A: `binding 0 has 2 of its 4 elements never written, the first at element 0: ...`, where that binding is allowed its gaps.

**Write** `ValidateDescriptorWrites` (Step 9 says where).

@details Need a reminder? std::find_if, std::map, and sorting pairs
`std::find_if(v.begin(), v.end(), predicate)` gives an iterator to the first element for which the predicate (a lambda)
is true, or `v.end()`. `m[key]` on a `std::map` gives the value for that key, and makes an empty one first if there is
none. `std::sort` on a vector of `std::pair`s orders them by `first`, and by `second` where the firsts are equal.
@end

@nudge
Before any write is looked at, two numbers about the whole set layout are needed: one tells 00315 from 00316, the other
tells 00321 from "Vulkan would carry the rest". Which two?

@nudge
A write covers the elements [first, end). In which type must end be added up, and why?

@nudge
Step 8's figure walks ranges that end inside the binding. Where must the walk cut a range to the binding's count, and
when can it stop before the last range?

@mine

@seen Eleven: every test of the check.

## Step 11 · The writes as Vulkan reads them {think sim=11} `DescriptorWriter& WriteImage(uint32_t binding, VkImageView view, VkSampler sampler, VkImageLayout layout, VkDescriptorType type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, uint32_t arrayElement = 0u);   DescriptorWriter& WriteImages(uint32_t binding, std::span<const VkDescriptorImageInfo> images, VkDescriptorType type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, uint32_t firstElement = 0u);   DescriptorWriter& WriteBuffer(uint32_t binding, VkBuffer buffer, VkDeviceSize offset, VkDeviceSize range, VkDescriptorType type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, uint32_t arrayElement = 0u);   DescriptorWriter& WriteBuffers(uint32_t binding, std::span<const VkDescriptorBufferInfo> buffers, VkDescriptorType type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, uint32_t firstElement = 0u);   DescriptorWriter& WriteTexelBuffer(uint32_t binding, VkBufferView view, VkDescriptorType type = VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, uint32_t arrayElement = 0u);   DescriptorWriter& WriteAccelerationStructure(uint32_t binding, VkAccelerationStructureKHR structure, uint32_t arrayElement = 0u);   std::vector<VkWriteDescriptorSet> MakeWrites(VkDescriptorSet set) const &;`

The writer's six `Write` functions collect writes, one per call, each returning the writer so that calls chain.
`MakeWrites` then builds Step 1's `VkWriteDescriptorSet` list for a set. Nothing here calls Vulkan, so the trace uses
made-up handles:

```
VkBuffer buffer = reinterpret_cast<VkBuffer>(uintptr_t{0xB0});          // a made-up handle: nothing here calls Vulkan
VkImageView view = reinterpret_cast<VkImageView>(uintptr_t{0x7});       // made up too
VkDescriptorSet set = reinterpret_cast<VkDescriptorSet>(uintptr_t{0x5E7});    // and the set
DescriptorWriter writer;                                                // writer: no writes
writer.WriteBuffer(0u, buffer, 64u, 256u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);   // writer: 1 write, to binding 0
writer.WriteImage(1u, view, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE);
                                                                        // writer: 2 writes; the second to binding 1
writer.WriteBuffer(2u, buffer, 128u, 512u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);  // writer: 3 writes
std::vector<VkWriteDescriptorSet> writes = writer.MakeWrites(set);
    // writes[0]: binding 0, element 0, count 1, STORAGE_BUFFER; pBufferInfo: buffer, offset 64, range 256
    // writes[1]: binding 1, STORAGE_IMAGE; pImageInfo: view, layout GENERAL
    // writes[2]: binding 2; pBufferInfo: offset 128, range 512, its own info; every dstSet is set
```

Two things make this work, and both are about where the infos live.

**A copy of everything.** Vulkan reads the list's pointers at the update, when the caller's variables may be gone
(`WriteBuffer`'s info is made inside the call). So every `Write` copies its infos to the end of a vector of the
writer's own, one per kind: image infos, buffer infos, texel buffer views, acceleration structures.

**An index, not a pointer.** A vector that grows past its capacity moves every element to a new block of memory, so a
pointer taken at one write may dangle after the next. The header's `PendingWrite` keeps `first` instead: that vector's
size just before the copy. `MakeWrites` runs when nothing grows any more, and turns each `first` into a pointer:

@figure pointers

**The contract.** Each `Write` call adds one write, copies what it was given to the end of its kind's vector, and
returns the writer. `MakeWrites` gives one `VkWriteDescriptorSet` per write, in order, for `set`, each pointing at that
write's own copies, by the one pointer its kind uses.

Further cases:

| The calls | What `MakeWrites` gives |
|---|---|
| `WriteBuffers(3u, infos, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)`, `infos` two buffer infos | one write: binding 3, count 2; `pBufferInfo[1]` is the second info |
| `WriteImages(2u, images, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 100u)`, `images` three image infos | one write: element 100, count 3; `pImageInfo[2]` is the third |
| `WriteImage(0u, view, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)` | the defaults: `COMBINED_IMAGE_SAMPLER`, element 0 |
| `WriteTexelBuffer(4u, v1, VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER)`, later `WriteTexelBuffer(7u, v2)` | `pTexelBufferView[0]` is `v1`, and for the second `v2`, type `UNIFORM_TEXEL_BUFFER` |
| `WriteAccelerationStructure(5u, t1)`, then `WriteAccelerationStructure(6u, t2)` | each: type `ACCELERATION_STRUCTURE_KHR`, count 1, no info pointer; `pNext` at a `VkWriteDescriptorSetAccelerationStructureKHR` of its own, with its `sType`, `accelerationStructureCount` 1, and `pAccelerationStructures[0]` `t1` (the second, `t2`) |

The last row is the one kind with no pointer in `VkWriteDescriptorSet`: Vulkan reads the handle from a structure
chained to the write's `pNext`, whose count must equal the write's (VUID-VkWriteDescriptorSet-descriptorType-02382).
`MakeWrites` builds those structures in the writer's `structureWrites_`, sized before any write points into it, so it
never moves under them. Each call builds them again: only the latest list is valid.

**Also required.** The header deletes `MakeWrites` on a temporary writer, whose copies would be gone before the list
was used: for `DescriptorWriter().MakeWrites(set)`, MSVC 19.51 names `MakeWrites(VkDescriptorSet) const &&` and says
`error C2280`, "attempting to reference a deleted function". A chain, `DescriptorWriter().WriteBuffer(...).MakeWrites(set)`,
does compile (`WriteBuffer` returns a reference), and its list dangles at the end of the line. Keep a writer in a
variable to call `MakeWrites`; a chain that ends in `Update` (Step 13) is safe.

@byhand
Q: A version that takes `first` after copying the infos. In the trace, what does `writes[0].pBufferInfo` show?
A: Offset 128, range 512: the next buffer write's info. And `writes[2]`'s points one past the end of the buffer infos.
Q: A version that leaves `+ first` out for buffers. `writes[2]`?
A: Offset 64, range 256: `writes[0]`'s info, the start of the vector.
Q: A version of `WriteImages` that gives every write a count of 1. The three images at element 100?
A: One write of count 1: elements 101 and 102 never written, and the second and third infos never read.
Q: `WriteImage` building its info as `{view, sampler, layout}`, in the order it takes them. What happens?
A: It does not compile: `VkDescriptorImageInfo` holds the sampler first, and MSVC 19.51 says `error C2440: '<function-style-cast>': cannot convert from 'initializer list' to 'VkDescriptorImageInfo'`.
Q: A version that fills one structure for every acceleration-structure write. The two writes of the last row?
A: Both `pNext` point at the same structure, which names `t2`: the write meant for `t1` would write `t2`.

@details Need a reminder? std::span, reinterpret_cast and mutable
A `std::span<const T>` is a view of elements something else owns: a pointer and a count, nothing copied. An array
turns into one by itself, and one can be made from a pointer and a count. `reinterpret_cast<VkBuffer>(uintptr_t{0xB0})`
turns a number into a handle type, the handle 0xB0. A member declared `mutable` may be changed by a `const` member
function.
@end

@nudge
`WriteImage` gets one info, `WriteImages` a span of them. How can one be written as a call of the other?

@nudge
A `PendingWrite` built with braces takes its fields in its own order. What is that order in the header, and what type
is a span's size?

@nudge
`MakeWrites` is `const`, yet it fills `structureWrites_`. What in the header lets it, and why must the vector be sized
before the loop?

@mine

@seen Fourteen: each write lands with its binding, element, count and info; texel buffers and acceleration structures;
several buffers in one write.

## Step 12 · What was planned, and starting again {quick sim=12} `std::vector<PlannedWrite> Planned() const;   DescriptorWriter& Reset() noexcept;`

`Planned` gives the writer's writes as Step 10's check reads them. `Reset` empties the writer for the next set.
`images` is three image infos, as in Step 11:

```
DescriptorWriter writer;
writer.WriteImages(2u, images, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 100u);   // writer: 1 write, 3 images from element 100
std::vector<PlannedWrite> planned = writer.Planned();
    // planned: one PlannedWrite, {binding 2, SAMPLED_IMAGE, count 3, element 100}
writer.Reset();                                       // writer: no writes
std::vector<PlannedWrite> after = writer.Planned();   // after: empty
```

**The contract.** `Planned` gives one `PlannedWrite` per write, in order. `Reset` empties every vector of the writer,
the copied infos as well as the writes, and returns the writer.

Mind the order: `PlannedWrite` is binding, type, count, element; `PendingWrite` is binding, type, element, count.
Further case, a bindless table, binding 2 an array of 4,096 sampled images, `PARTIALLY_BOUND`:
`ValidateDescriptorWrites(table, writer.Planned())` is empty. Without `PARTIALLY_BOUND`, it is `binding 2 has 4093 of
its 4096 elements never written, the first at element 0: ...`.

@byhand
Q: A version of `Planned` that fills each `PlannedWrite` in `PendingWrite`'s order. What is `planned[0]`, and does the bindless check notice?
A: Count 100, element 3. It compiles, both fields being `uint32_t`, and the check says nothing: 100 from element 3 is inside 4,096. The test of the array reads the planned write back, and fails.
Q: A `Reset` that clears only the list of writes. What do `Planned` and `MakeWrites` give after it?
A: Both empty, so no test can tell: the old infos stay in the writer, growing with every set. That part is checked only by reading it.

**Write** `Planned` and `Reset`.

@nudge
Which vectors does the writer hold? `clear()` cannot throw, which is why `Reset` can be `noexcept`.

@mine

@seen Sixteen: the array of images checked against its binding, and Reset.

## Step 13 · The update {quick sim=13} `void Update(const Devices::Device& device, VkDescriptorSet set);`

`Update` gives Step 11's list to Vulkan in one `vkUpdateDescriptorSets` call, with the device's handle,
`Device::Handle()` (Lesson 10, Step 28). The call's last two parameters are copies from set to set ([Lesson
32](lesson:32)): none here. In the trace, `set` is what Lesson 30's `Allocate` returned for a set layout of one storage
buffer at binding 0 (a `Result`; `*set` is the set). `out` is a host-visible buffer of 1,024 bytes (Lesson 15):

```
DescriptorWriter writer;
writer.WriteBuffer(0u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);   // writer: 1 write
writer.Update(device, *set);           // set: binding 0 points at out, all of it; fill.comp, dispatched through set, fills out
```

**The contract.** `MakeWrites(set)`'s list, all of it, in one `vkUpdateDescriptorSets` call. It returns nothing and
checks nothing.

@byhand
Q: An `Update` that gives Vulkan only the first write, a count of 1 in place of the list's size. One writer writes storage buffers at bindings 0 and 1, and a shader that fills both is dispatched through the set. What happens?
A: Binding 1 was never written: the validation layer reports VUID-vkCmdDispatch-None-08114 for the dispatch, and under a messenger that stops reported calls, as the tests' does, neither buffer is filled. The sampler test catches it (`renders/mutations.out`, "13 update: only the first write").

**Write** `Update`.

@nudge
`vkUpdateDescriptorSets` takes the device's handle, a count and a pointer for the writes, then the same for copies.
Where do the count and the pointer come from?

@mine

@seen All 18: a buffer written into a set and filled by `fill.comp`, and a texture sampled through a set, nearest
giving one texel and linear within 0.01 of 0.5 (Step 2 measured 0.502), with no validation message.

# Run the tests

## Step 14 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 31
TestEngine.bat 31 upto
```

@tests
A matching set of writes is accepted | no message
Writing a binding the set layout does not declare is reported | 10009, 00315, 00316, a count of 0
A write of no descriptors is reported | on to the next write
A type mismatch is reported, naming both types | `DescriptorTypeName`, 00319
A write running past the end of an array binding is reported | 64 bits, 00321 or FRG's own rule
Elements of an array left out are reported, unless the binding is partially bound | the ranges, sorted
Two writes to one binding are reported only where their elements meet | ranges, not binding numbers
A binding left unwritten is reported | never written
A binding with no descriptors, or partially bound, need not be written | the two exceptions
A binding of immutable samplers is not written, and need not be | 02752, and the third exception
An empty set layout with no writes is fine | empty in, empty out
Each write lands with its binding, array element, count and data | `MakeWrites`
Texel buffers and acceleration structures are written too | `pTexelBufferView`, `pNext`
WriteBuffers writes several buffers with one write | one write, a count of 2
A whole array of images is one write, from its first element | `Planned`, checked
Reset forgets every write | every vector
WriteBuffer points the shader at the buffer | `Update`, judged by `fill.comp`
A sampler filters as its settings say: nearest picks a texel, linear blends two | a texture through a set

**Done when** all 18 pass, and `TestEngine.bat 31 upto` passes too. The last two need a GPU; on a machine without one
they are skipped, and say so. Both watch the validation layer, where it is installed, and fail on any validation error.

@details Deeper: how the tests themselves were tested
`renders/mutations.py` makes 33 small changes to the reference engine's code for this lesson, each aimed at one thing
Steps 10 to 13 ask, and runs these tests on each; `renders/mutations.out` says which test caught it. 29 were caught.
The 4 that pass leave every message the tests look for as it was:

- in Step 10, a write to a binding of count 0, or of no descriptors, checked further, and a wrong type that ends the
  write's checks;
- in Step 12, a `Reset` that clears only the writes (Step 12 says why no test can tell).
@end

@box At work
"The texture is black" and "the texture is the wrong one" are often descriptors: written with the wrong binding or
layout, written after the command buffer was recorded, or not written at all. The habits:

- write a set, then record the command buffer that uses it, and write it again only after that command buffer's fence;
- check a set's writes against its set layout in tests and debug builds;
- when a picture is wrong, run with the validation layer before reading shaders.
@end

# Going deeper

@details Descriptor update templates
`vkUpdateDescriptorSetWithTemplate` writes a whole set from one block of the program's own memory, by a template made
once (`vkCreateDescriptorUpdateTemplate`) that says where in the block each binding's info is. It suits a renderer
that writes the same shape of set many times a frame: no `VkWriteDescriptorSet` list is built each time. FRG does not
use it. Lesson 32's push descriptors can be written with a template too (`vkCmdPushDescriptorSetWithTemplateKHR`).
@end

@details Writing several sets at once
One `vkUpdateDescriptorSets` call can write any number of sets: each write names its own `dstSet`. `Update` writes one
set, because a writer's writes are planned against one set layout; the lists of several writers' `MakeWrites` can be
joined and given to one call by hand.
@end

# Where this shows up next

- [Lesson 32](lesson:32) is push descriptors, dynamic offsets and descriptor copies, and sets with no write at all.
- [Lesson 41](lesson:41) hands out a bindless table's slots, and [Lesson 42](lesson:42) writes them a slot at a
  time, which Step 10's check allows, with the binding flags that relax Step 7's rules.
