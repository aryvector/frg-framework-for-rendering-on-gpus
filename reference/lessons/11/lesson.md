lesson: 11
title: The memory allocator
emoji: 🧮
kind: Engine
time: about three hours, in two sittings: the warm-up and Steps 1 to 11 (the free list, no GPU needed), then Steps 12 to 16 (the allocator; its tests from Step 13 on need a GPU). Step 11 is a good place to stop.
shape: 4

# Warm-up

One fixit from Lesson 09, about ten minutes. It is a colleague's lighting shader: before you open a hint, say which
way each of its three directions points.

@fixit 09a

# Before you start

@outcome
The framework's memory allocator. It asks Vulkan for a few large blocks of GPU memory and hands out ranges of them to
buffers and images. Its bookkeeping, which bytes of a block are free, is a class of its own, `FreeList`, tested
without a GPU. Every buffer and image from Lesson 15 on gets its memory here.

**Time:** about three hours, in two sittings. The warm-up and Steps 1 to 11 (the free list, no GPU needed), then Steps
12 to 16 (the allocator; its tests from Step 13 on need a GPU). Step 11 is a good place to stop.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One allocation per resource does not scale {background}

**What it is for.** Most of what the GPU works on (a model's corners, a picture, a shader's numbers) lives in a buffer or
an image, and needs memory for its bytes. Lesson 04's push constants are the exception, handed to a draw directly.
Three words, one at a time.

A {{buffer|buffer|buffer,buffers|A Vulkan object that stands for a run of bytes the GPU will use: how many, and what for. It has no memory of its own; its bytes are device memory bound to it.}}
is a Vulkan object that stands for a run of bytes the GPU will use: how many, and what for (a shader's data, the
source of a copy, ...). Its handle has the type `VkBuffer` (a handle is a number naming an object the driver keeps:
Lesson 01, Step 2). A buffer has **no memory of its own**.

*Device memory* is the bytes themselves: a `VkDeviceMemory`, a number of bytes the driver sets aside when you call
`vkAllocateMemory`.

*Binding* joins the two: `vkBindBufferMemory(device, buffer, memory, offset)` says the buffer's bytes are the ones that
start at `offset` in that memory. An *image*, a picture the GPU reads or draws into (Lesson 26), is the same, with
`vkBindImageMemory`.

**One buffer, by numbers**, measured on the course's machine (Windows 11, with Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, as its GPU):

| You call | What exists afterwards |
|---|---|
| `vkCreateBuffer`: 1000 bytes, for a shader's storage | a buffer, 1000 bytes long, with no bytes behind it |
| `vkGetBufferMemoryRequirements` on it | its *memory requirements*: 1000 bytes, starting at a multiple of 64, of memory type 0 (`memoryTypeBits` is `0x1`; Step 5 says what a type is) |
| `vkAllocateMemory`: 1000 bytes of type 0 | a `VkDeviceMemory` of 1000 bytes, used by nothing yet |
| `vkBindBufferMemory`: that memory, offset 0 | the buffer's bytes are bytes 0 to 999 of that memory |

The obvious program makes those four calls for every buffer and image. It is wrong twice over:

- **There is a limit.** The specification promises only 4096 allocations alive at once (`maxMemoryAllocationCount`
  is at least 4096). The course's machine reports 4,294,967,295, so one allocation per buffer runs there, and breaks
  the rule on a GPU that reports 4096, at its 4097th.
- **It is slow.** On the course's machine one `vkAllocateMemory` of 4 KiB took 0.49 to 1.47 µs; one take or give on a
  free list like Step 2's, with 16 ranges, took 14 to 18 ns. Divided out, some 27 to 107 times less.

@details Deeper: past the limit, and how the times were measured
Allocating past the device's limit breaks `VUID-vkAllocateMemory-maxMemoryAllocationCount-04101`. The validation layer
checks it (read in layer 1.4.357's source; not run here, since this machine's limit cannot be reached). With a
messenger that returns `VK_TRUE`, as the tests' does, the layer stops the call. With one that returns `VK_FALSE`, as
FRG's own does, the call reaches the driver, and what the driver does then is undefined: `vkAllocateMemory` has no
error code that means "too many".

The times are wall-clock times, measured on 3 December 2026, in `renders/make.out`. They are the best of seven runs
with 100 to 5000 allocations alive (0.49 to 1.05 µs), and three cold runs of 1000 (1.22 to 1.47 µs).
The free list's times are Going deeper's table, for 16 ranges. This machine's GPU is a software one, lavapipe; a
hardware driver's allocation usually involves the operating system, which was not measured here.
@end

So the framework asks Vulkan for a few large {{memory blocks|memory-block|memory block,memory blocks|One large vkAllocateMemory that the allocator carves into ranges for many buffers and images.}},
64 MiB each by default, and hands out ranges of them:

@figure block

An `Allocation` is one such range, as a plain value: the block's memory, an offset, a size, and a CPU pointer to the
range when the CPU can reach the block (Step 5). It owns nothing: Lesson 15's `Buffer` owns its allocation.

## Step 2 · The free list {background}

**What it is for.** For each block, the allocator must know which bytes are free. Most of the mistakes are in that
bookkeeping, so it is a class of its own, `FreeList`, with no Vulkan in it: its tests need no GPU.

A {{free list|free-list|free list,free lists|The record of which ranges of a block are free; here a vector of offset and size, sorted by offset.}}
is the record of which ranges of a block are free. `FreeList` keeps a `std::vector` of ranges, each written
`{offset, size}`: `size` free bytes, starting at `offset`. They are kept sorted by offset. A new list holds one range,
the whole block.

Two functions change it. `Take(size, alignment)` finds a free range with room, marks those bytes used, and returns the
offset where they start, or nothing. `Give(offset, size)` puts a range back.

**One block, by numbers:**

```
FreeList list{1024};            // free: {0, 1024}
auto a = list.Take(256, 1);     // a holds 0.      free: {256, 768}
auto b = list.Take(256, 1);     // b holds 256.    free: {512, 512}
list.Give(*a, 256);             // free: {0, 256} {512, 512}
list.Give(*b, 256);             // free: {0, 1024}, one range again
```

@details Need a reminder? std::optional
`Take` returns a `std::optional<VkDeviceSize>`: a box that holds one offset, or nothing. `if (a)` asks which. `*a` is
the offset inside. `std::nullopt` is the box with nothing in it.
@end

Two rules make it correct, one in each of the next two steps.

## Step 3 · Aligning eats bytes {background}

Vulkan says where a resource may start: at a multiple of its
{{alignment|alignment|alignment,alignments|The number an offset must be a multiple of; for memory, VkMemoryRequirements::alignment, a power of two.}},
the number in `VkMemoryRequirements::alignment`, always a power of two. Step 1's buffer must start at a multiple of 64.

So `Take` must move a range's start up to the next multiple of the alignment before it can hand it out. The bytes it
skips, the *padding*, count against the range. The tests' own example:

@figure align

The padding is not lost: it stays free, as a range of its own. (Step 14's first trace shows it on the course's
machine: 3 bytes at offset 0, then an allocation with the requirements of Step 1's buffer, 1000 bytes aligned to 64,
at 64. 1003 bytes in use, not 1064.)

## Step 4 · Merging, or fragmentation {background}

Give back three neighbouring ranges, and the free list should hold one range, not three:

@figure merge

Without merging, a block used and freed for hours ends up in thousands of small ranges. It can be nearly empty and
still unable to serve a large request: plenty free, none of it in one piece. That is
{{fragmentation|fragmentation|fragmentation,fragmented|Free memory split into many small ranges, so a large request fails though the total free would hold it.}},
and it looks like running out of memory on a machine with memory free. So the free list reports two numbers:
`TotalFree`, all the free bytes, and `LargestFree`, the largest single range. The gap between them is the
fragmentation.

Merging is by touching, not by being free. After `Give(a)` above, `a` and the free range at the end are both free, but
`b` and `c` lie between them, still in use.

## Step 5 · Which memory, and mapping it once {background}

**Memory types, again.** A GPU offers several
{{memory types|memory-type|memory type,memory types|One kind of memory a GPU offers, numbered from 0, with its property flags (device-local, host-visible, coherent, cached, among others); a resource may live only in the types its memoryTypeBits allow.}},
numbered from 0, each with a set of properties ([Lesson 10, Step 33](lesson:10#step-33)). A resource's memory
requirements say which types it may live in: bit `i` of `memoryTypeBits` set means type `i` will do. `FindMemoryType`
returns the first type whose bit is set and that has every property asked for, as a `Result` (Lesson 10): a value, or
an error. `device` here is a `Device`, Lesson 10's object for the GPU in use.

```
Result<uint32_t> found = device.FindMemoryType(0x1, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);   // found holds 0
Result<uint32_t> none = device.FindMemoryType(0x0, 0);      // none holds a NotSupported error: no bit set
```

The properties, one at a time:

- **Device-local** memory is the memory the GPU reads fastest: on a graphics card, the memory on the card.
- {{Host-visible|host-visible|host-visible,host visible|Memory the CPU can map: give it a CPU address and read or write it through a pointer.}}
  memory can be *mapped*: `vkMapMemory` gives the CPU (the *host*, in Vulkan's words) a pointer to it, and the CPU
  reads and writes it through that pointer.
- {{Coherent|host-coherent|host-coherent,coherent memory|Mapped memory that needs no flush or invalidate. The CPU's writes still reach only work submitted after them, and the GPU's writes reach the CPU only after a barrier and a fence (Lesson 16, Step 4).}}
  mapped memory needs no *flush* or *invalidate*. Elsewhere the CPU's writes can wait in its cache: a flush pushes them
  out to the memory, and an invalidate throws away the cache's old copy before the CPU reads. Coherent or not, the
  CPU's writes reach only work submitted after them. The GPU's writes reach the CPU only after a *barrier*, a command
  that makes what follows wait for earlier writes, and a *fence*, a flag the GPU sets when a submission has finished.
  The whole order: [Lesson 16, Step 4](lesson:16#step-4) (flush and invalidate in Lesson 16, fences in Lesson 15,
  barriers in Lesson 26).
- **Cached** mapped memory keeps a copy in the CPU's cache, which makes reading it back fast.

A caller says what it wants with a `MemoryUsage`. Each usage is a list of property sets, best first, and the first set
`FindMemoryType` finds a type for wins:

| `MemoryUsage` | Tried, in order | For |
|---|---|---|
| `DeviceLocal` | device-local; then any type at all | what only the GPU reads: a model's corners, a picture to draw with |
| `HostVisible` | host-visible and coherent | what the CPU writes for the GPU to read |
| `HostCached` | host-visible, cached and coherent; host-visible and cached; host-visible and coherent | what the CPU reads back |

`HostCached`'s second choice, cached but not coherent, asks more of the caller: Lesson 16 is about that memory.

**One map per block.** A block is all of one memory type. A host-visible block is mapped once, when it is made, for
its whole life, and each allocation's pointer is the block's pointer plus its offset. Mapping per allocation is not
allowed: memory already mapped must not be mapped again (`VUID-vkMapMemory-memory-00678`). A VUID is the
specification's name for one rule (Lesson 03, Step 6); the validation layer (Lesson 10, Step 5) names it when a call
breaks the rule.

## Step 6 · What vkAllocateMemory is told {background}

**The chain, again.** Most Vulkan structures begin with two members: `sType`, which says which structure it is, and
`pNext`, a pointer to one more structure, or null. A call reads the structure it is given, then follows `pNext` from
structure to structure until it meets null: a *chain* ([Lesson 06, Step 5](lesson:6#step-5)).
`LinkExtensionStructs` ([Lesson 06, Step 14](lesson:6#step-14)) links a list of your structures that way and returns
the first, or null for an empty list.

Each block is one `vkAllocateMemory`, given a `VkMemoryAllocateInfo`: the block's size and memory type. The rest is
set once, in an `AllocatorDesc`: the block size, the *allocate flags*, and structures of yours.

One flag matters later: from Lesson 75 on, a shader can reach a buffer by its address in GPU memory, its *device
address*, which needs memory allocated with `VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT`. The flag goes in a
`VkMemoryAllocateFlagsInfo`, chained after the info.

@figure chain

`MakeMemoryAllocateInfo` builds that chain for one block. The flags structure is not part of what it returns: the
caller passes it in. Here is why:

@figure dangling

## Step 7 · Owning raw memory {background}

**Owners, again.** From [Lesson 01](lesson:1): every handle has exactly one *owner*, the code that destroys it,
once. An owning class destroys what it holds in its destructor. A move (Lesson 01, Step 8) hands what an object owns to
another and leaves the first one empty, so that its destructor destroys nothing. In Lesson 01's examples, `Handle` is
a wrapper whose handles are plain numbers, and `counting` a deleter that counts its calls:

```
Handle source{7, counting};           // source: [7]
Handle target{std::move(source)};     // target: [7]    source: [empty]
```

The allocator owns many blocks at once, each a raw `VkDeviceMemory` that nothing else frees, so it writes its own
destructor and moves (Lesson 01's Going deeper said so). A block never freed is reported by the validation layer when
the device is destroyed (`VUID-vkDestroyDevice-device-05137`). Step 13
has the contract.

**Slots stay.** Every allocation names its block by its index in the allocator's list. `TrimEmptyBlocks` frees blocks
with nothing live, but leaves each one's place in the list, empty: erasing it would change the index of every block
after it.

The allocator is not thread-safe, as its header says: a program that allocates from several threads guards it with a
lock.

@details Deeper: why the moves cannot be left to the compiler, measured
A defaulted move constructor would happen to work: a moved `std::vector` is left empty (MSVC's standard library does
that, and the tests pass), but nothing in the code would say that the source owns nothing. A defaulted move
assignment is wrong: it destroys the target's old blocks as plain values, without `vkFreeMemory`. The test of
assignment fails on code written
that way, and layer 1.4.357 names `VUID-vkDestroyDevice-device-05137` to the tests' messenger
(`renders/mutations.vuids.out`). A small program of its own, `renders/leak.cpp`, whose messenger returns `VK_FALSE` and
only prints, shows the same report for one block never freed (`renders/layer.out`).
@end

# Part 2 · Where the code goes

## Step 8 · One file {background}

Everything goes in `frg/src/GpuMemory/MemoryAllocator.cpp`, which is new. Start it as every `.cpp` starts
([Lesson 05, Step 7](lesson:5#step-7)):

- its module's `Pch.hpp`
- its own header
- the other headers whose names it uses
- using lines for `FRG::Core` and `FRG::Devices` (the log, `Result` and the device live there)
- the definitions inside `namespace FRG::GpuMemory`.

`MemoryAllocator.hpp` holds the declarations, and the private `Block` each allocator keeps: its memory, size, memory
type, mapped pointer, how many allocations are live in it, and its `FreeList`, called `ranges`. The header also declares
five functions and one `Block` field that are Lesson 16's, each marked so in its comment: `MappedAlignment`,
`MakeMappedRange`, `IsCoherent`, `Flush`, `Invalidate` and the field `properties`. Leave them for that lesson.

Run `TestEngine.bat 11` before writing anything. Every test waits, each for the first function it needs:

@terminal sim/step-0.txt 4-7

@terminal sim/step-0.txt 53-56

Eleven of the 23 tests run on your GPU, and six of those also fail on any validation-layer error reported during
them. Without a Vulkan device the eleven are reported as skipped, never as passed.

# Part 3 · Build it

## Step 9 · The free list: a whole block, and three counts {quick sim=9} `explicit FreeList(VkDeviceSize blockSize);   VkDeviceSize LargestFree() const noexcept;   VkDeviceSize TotalFree() const noexcept;   size_t RangeCount() const noexcept;`

The constructor starts the bookkeeping of one block. The three counts read it. The header declares the two members:
`blockSize_`, and the vector `ranges_` of `Range`, a struct declared inside `FreeList`, with `offset` and `size`.

```
FreeList fresh{1024};                          // free: {0, 1024}
VkDeviceSize total = fresh.TotalFree();        // total is 1024
VkDeviceSize largest = fresh.LargestFree();    // largest is 1024
size_t count = fresh.RangeCount();             // count is 1
```

**The contract.** A new list holds one range, `{0, blockSize}` (none for a block of 0 bytes). `TotalFree` sums the
ranges' sizes, `LargestFree` is the largest, `RangeCount` how many: all 0 with no ranges.

Further cases:

| Free ranges | `TotalFree` | `LargestFree` | `RangeCount` |
|---|---|---|---|
| `{0, 512}` `{768, 256}` (256 bytes taken between them) | 768 | 512 | 2 |
| none: a block used up (Step 10) | 0 | 0 | 0 |
| none: `FreeList{0}` | 0 | 0 | 0 |

"Nothing free" is always no range at all, never a range of size 0: a range of 0 bytes is not free memory.

@byhand
Q: A version whose `LargestFree` returns the size of the last range. What does it give for the first row of the table?
A: 256, where it should be 512. The test of separate ranges builds exactly that list, the larger range first, to catch it.
Q: A version whose constructor always adds `{0, blockSize}`. What is `FreeList{0}`'s `RangeCount`?
A: 1: a range of 0 bytes, which says "free" about nothing. No test makes a block of 0 bytes, so only reading your code catches this.

**Write** the constructor and the three counts, in `MemoryAllocator.cpp`.

@nudge
What must `blockSize_` hold after the constructor, and when does `ranges_` get its one range?

@nudge
Each count is one walk over `ranges_`. What does each keep as it goes, and what does it start from?

@mine

@seen One passes: a fresh list. Every other free-list test takes something first.

## Step 10 · Taking a range {think sim=10} `std::optional<VkDeviceSize> Take(VkDeviceSize size, VkDeviceSize alignment);`

`Take` hands out `size` bytes that start at a multiple of `alignment`. This is Step 3's figure as code:

```
FreeList list{300};                    // free: {0, 300}
auto first = list.Take(10, 1);         // first holds 0.     free: {10, 290}
auto big = list.Take(64, 256);         // big holds nothing: from 256, only 44 bytes are left
                                       //                    free: {10, 290}
auto fits = list.Take(44, 256);        // fits holds 256.    free: {10, 246}
```

**The contract.** Returns where `size` bytes start in the first free range (by offset) that holds them once its start
is [[moved]] up to a multiple of `alignment`, and marks them used. No room, or `size` 0: nothing, and no change.

Further cases. The first three are the other ways a range can end up:

| Free before | Call | Returns | Free after |
|---|---|---|---|
| `{0, 1024}` | `Take(256, 1)` | 0 | `{256, 768}`: no padding, the range starts later |
| `{0, 256}` | `Take(256, 1)` | 0 | none: used exactly, so the range is erased |
| `{10, 1014}` | `Take(64, 256)` | 256 | `{10, 246}` `{320, 704}`: the padding, and what is left after |
| `{0, 128}` | `Take(256, 1)` | nothing | `{0, 128}` |
| `{1, 1023}` | `Take(2^64 - 9, 16)` | nothing | `{1, 1023}` |
| `{0, 1024}` | `Take(0, 16)` | nothing | `{0, 1024}`; no test asks for 0 bytes |
| `{0, 1024}` | `Take(8, 0)` | 0 | `{8, 1016}`: an alignment of 0 means no rounding, as 1 does; no test asks for it |

`2^64 - 9` is a request close to the largest number a `VkDeviceSize` holds, 2^64 - 1. Asked for by mistake, it must be
refused like any request too big, though a sum near 2^64 - 1 wraps round past it to a small number.

@byhand
Q: A version that asks whether `size` fits in the range before it [[moves]] the start up. In the trace, what does `big` hold?
A: 256. The 64 bytes from 256 run to 320, past the block's end at 300: memory that is not free. That is why the test leaves 290 bytes free from offset 10.
Q: A version that asks whether the padding plus the size is more than the range's size, as one sum. What does the `{1, 1023}` row return?
A: 16. The padding is 15, and 15 + (2^64 - 9) wraps round past 2^64 - 1 to 6. Six bytes fit, so the request "fits", and offset 16 comes back for bytes that do not exist.
Q: A version that leaves a used-up range in the list with size 0. After the `{0, 256}` row, what do `TotalFree`, `LargestFree` and `RangeCount` say?
A: 0, 0 and 1. The test of a full block checks the first two and that a further `Take(1, 1)` is refused, which this version passes too; only `RangeCount` shows the stray range, and no test reads it there.
Q: A version that puts what is left after the allocation at the end of the list. With free ranges `{0, 512}` `{768, 256}`: `Take(10, 1)`, then `Take(64, 256)`, then give those 64 bytes back. What is the list?
A: `{10, 310}` `{768, 256}` `{320, 192}`: three ranges, out of order, where there should be two, `{10, 502}` `{768, 256}`. The 192 bytes were not where the give looked, so they were not joined. All 23 tests pass this version, with no warning.

**Also required.** What is left after the allocation goes right after the padding, so the list stays sorted: no test
reads the order (By hand 4).

**Write** `Take`.

@details Need a reminder? Inserting into and erasing from a vector by index
`v.insert(v.begin() + i, x)` puts `x` before the element at index `i`, and `v.erase(v.begin() + i)` removes that
element. Either shifts every element after `i`.
@end

@nudge
How do you round a number up to the next multiple of another with integer division? Try 10 and 256 on paper.

@nudge
"Does it fit once aligned?" is two questions: does the padding fit inside the range, and does `size` fit in what the
range has after the padding? Why ask them one after the other, and never as one sum?

@nudge
The table's first three rows are three of the four ways a range can end up. What decides which? What is the fourth?

@nudge
After cutting a range you have changed the vector the loop walks over. What do you do straight away?

@mine

@seen Five more: taking, aligning, padding counted, a request too big refused, a full block offering nothing.

## Step 11 · Giving a range back {think sim=11} `void Give(VkDeviceSize offset, VkDeviceSize size);`

`Give` makes `size` bytes at `offset` free again. This is Step 4's figure as code:

```
FreeList list{1024};
auto a = list.Take(256, 1);     // a holds 0
auto b = list.Take(256, 1);     // b holds 256
auto c = list.Take(256, 1);     // c holds 512.    free: {768, 256}
list.Give(*a, 256);             // free: {0, 256} {768, 256}
list.Give(*c, 256);             // free: {0, 256} {512, 512}
list.Give(*b, 256);             // free: {0, 1024}
```

**The contract.** The range is free again, in its place by offset, joined to the free range just before it and the one
just after it whenever they touch: one ends exactly where the other starts. A `size` of 0 changes nothing.

Further cases:

| Free before | Call | Free after |
|---|---|---|
| `{128, 128}` `{768, 3328}` | `Give(256, 512)` | `{128, 3968}`: joined with both neighbours |
| `{256, 768}` | `Give(0, 128)` | `{0, 128}` `{256, 768}`: 128 bytes still in use lie between them |
| `{0, 1024}` | `Give(512, 0)` | `{0, 1024}`; no test gives back 0 bytes |

The first row is the middle of one round of the 200-round test: `Take(128, 64)`, then `Take(512, 256)`, then both given
back, the second one first. Its padding, 128 bytes from offset 128, is what the range given back must join from below.

@byhand
Q: A version that joins a range only with the one after it. In the trace, what is the list at the end?
A: `{0, 256}` `{256, 768}`. `b` joined `c`'s range, but not `a`'s: two ranges for a block that is wholly free. The 200-round test ends the same way, with two ranges where it expects one.
Q: A version that joins a range with its neighbours in the list whether or not they touch. What is the list after the fourth line of the trace, `list.Give(*a, 256)`?
A: `{0, 512}`: one range over `a`'s bytes and `b`'s, though `b` is still in use, and the free bytes from 768 are in the list no more. The next `Take(512, 1)` would hand out `b`'s bytes a second time. The test of separate ranges expects two ranges where this version has one.

**Write** `Give`.

@nudge
Where in the list must the range go, so that its neighbours in memory are its neighbours in the list?

@nudge
"Touches the one after" is one comparison of offsets and a size. Which?

@nudge
Once it has joined the range after it, which range sits at its place in the list? Does the join with the one before
still work from there?

@mine

@seen Four more pass, including 200 rounds of taking and giving that must end as one range again. The free list is finished, and none of it needed a GPU.

## Step 12 · What vkAllocateMemory is told, and the builder {think sim=12} `VkMemoryAllocateInfo MakeMemoryAllocateInfo(const AllocatorDesc& desc, VkDeviceSize size, uint32_t memoryTypeIndex, VkMemoryAllocateFlagsInfo& flagsStorage);   AllocatorBuilder& SetBlockSize(VkDeviceSize bytes);   AllocatorBuilder& SetDeviceAddresses(bool enabled);   AllocatorBuilder& AddAllocateFlags(VkMemoryAllocateFlags flags);   AllocatorBuilder& AddExtensionStruct(void* structure);   Core::Result<MemoryAllocator> Build(const Devices::Device& device) const;`

Two small jobs, with a test each: do one, then the other.

**First: the allocate info**, Step 6's chain for one block. "A structure of yours" here is a
`VkMemoryPriorityAllocateInfoEXT`, which tells a driver how much memory matters; here it is only something to chain.

```
VkMemoryPriorityAllocateInfoEXT priority{};
priority.sType = VK_STRUCTURE_TYPE_MEMORY_PRIORITY_ALLOCATE_INFO_EXT;
AllocatorDesc desc;
desc.allocateFlags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
desc.extensionStructs = {&priority};
VkMemoryAllocateFlagsInfo flags{};          // storage the caller keeps
VkMemoryAllocateInfo info = MakeMemoryAllocateInfo(desc, 1 << 20, 3, flags);
    // info:  sType MEMORY_ALLOCATE_INFO, 1 MiB, memory type 3.    info.pNext is &flags
    // flags: sType MEMORY_ALLOCATE_FLAGS_INFO, the device-address bit.    flags.pNext is &priority
```

**The contract.** The info holds its `sType`, the size and the type. With flags, `flagsStorage` gets its `sType` and
the flags and comes first, your structures after it; with none, your structures follow the info (null if none).

Further cases:

| The description | `info.pNext` |
|---|---|
| no flags, `priority` as its one structure | `&priority` |
| `AllocatorDesc{}`: no flags, no structures | null |

**Second: the builder.** A builder (Lesson 05, Step 19) collects settings in a description, one setter at a time, and
`Build` makes the object from it: here by handing the description to `MemoryAllocator::Create` (Step 13).
`AddAllocateFlags` adds to the flags there; `AddExtensionStruct` adds a structure through `AppendExtensionStruct`
(Lesson 06, Step 14). A bug is reported with `AssertionFailed` (Lesson 05, Step 18: it logs the bug, then stops the
program, or calls the handler and returns). `DEVICE_MASK` is another allocate flag (for several
GPUs working as one), here only a second bit that must survive. `priority` is the first trace's. The first line
counts assertions with a handler, as the tests do:

```
int asserts = 0;   SetAssertHandler([&asserts](const AssertionInfo&) { ++asserts; });
AllocatorBuilder b;
b.SetBlockSize(16 << 20);                                // blockSize: 16 MiB
b.SetDeviceAddresses(true);                              // allocateFlags: DEVICE_ADDRESS
b.AddAllocateFlags(VK_MEMORY_ALLOCATE_DEVICE_MASK_BIT);  // allocateFlags: DEVICE_ADDRESS and DEVICE_MASK
b.SetDeviceAddresses(false);                             // allocateFlags: DEVICE_MASK
b.SetBlockSize(0);                                       // asserts is 1.   blockSize: still 16 MiB
b.AddExtensionStruct(&priority);                         // extensionStructs: &priority
SetAssertHandler(nullptr);                               // the default handler again: stop the program
```

**The contract.** Each setter changes one field and returns the builder. `SetBlockSize(0)` is a bug, reported with
`AssertionFailed`, and keeps the old size; `SetDeviceAddresses` sets or clears that one bit, and no other.

@details Need a reminder? Shifting to the left
`a << n` [[moves]] the bits of `a` n places to the left, which multiplies it by 2^n. `1 << 20` is 1,048,576 bytes, one MiB,
and `16 << 20` is 16 MiB.
@end

@byhand
Q: A version that turns device addresses off by clearing every allocate flag. After the trace's sixth line?
A: No flags at all. `DEVICE_MASK`, which the caller asked for, is gone. The builder test expects it to survive.
Q: In the first trace, change `desc.allocateFlags` to 0. Does `flags` change? What is `info.pNext`?
A: `flags` stays as the caller made it, and `info.pNext` is `&priority`. No test reads `flags` there; it follows from the contract.

**Also required.** That the flags add up, and that `AppendExtensionStruct` refuses a repeated structure, no test checks:
only reading your code does.

**Write** the four setters and `Build`, and `MakeMemoryAllocateInfo`.

@nudge
`LinkExtensionStructs` gives you the head of your own chain. Where does that head go when there are flags, and where
when there are none?

@nudge
`flagsStorage` may hold anything when it arrives. How do you make sure no field of it is left over?

@nudge
How do you clear one bit of a set of flags and keep the others? (`~` on the bit's enumerator works in `int`: cast the
bit to `VkMemoryAllocateFlags` first.)

@nudge
`SetBlockSize(0)` must report the bug and leave everything as it was. Where does the `return` go?

@mine

@seen Two more: the builder's fields, and the chain in the order Step 6 drew it.

## Step 13 · Creating, owning and counting {think sim=13} `static Core::Result<MemoryAllocator> Create(const Devices::Device& device, const AllocatorDesc& desc = {});   ~MemoryAllocator();   MemoryAllocator(MemoryAllocator&& other) noexcept;   MemoryAllocator& operator=(MemoryAllocator&& other) noexcept;   AllocatorStats Stats() const noexcept;`

`Create` makes an allocator for a device. The destructor and the moves are Step 7's owner, written out. `Stats` adds up
the blocks with memory: their number and bytes, the bytes used (size less `TotalFree`), the live allocations, and
the largest free range.

From here on the traces run on the GPU. `device` is a `Device` made as Lesson 10 makes one, with the validation layer
on, as the tests' own does. `~0u` as the type bits means every bit set: any memory type will do. `Result` (Lesson 10)
holds a value or an error: `->` reaches the value, and `std::move(made).Value()` takes a move-only value out
(Lesson 10, Step 3). `Allocate`, the next step, makes the first block.

```
Result<MemoryAllocator> made = MemoryAllocator::Create(device);
    // made holds an allocator: 0 blocks, 0 live allocations. vkAllocateMemory was not called.
    // the log: "Memory allocator created: 64 MiB blocks, device addresses off"
Allocation x = made->Allocate(1000, 256, ~0u, MemoryUsage::DeviceLocal).Value();
    // made: 1 block of 64 MiB, 1000 bytes used, 1 live allocation
{
    MemoryAllocator a = std::move(made).Value();    // a: 1 block.    made's allocator: 0 blocks
    MemoryAllocator b = std::move(a);               // b: 1 block.    a: 0 blocks
    b.Free(x);                                      // b: 1 block, 0 live allocations
}                                                   // b frees its block; a frees nothing
```

When the device is destroyed afterwards, the validation layer reports nothing: every block was freed, once. `a`, moved
from, may still be destroyed, assigned to or asked for `Stats`, but not allocated from.

**The contract.** `Create` keeps the device and description, logs one Info line, allocates nothing; the destructor
unmaps and frees every block. A move leaves the source no blocks and no device; assignment frees the old ones first.

Move assignment, with each block named:

```
MemoryAllocator target = MemoryAllocator::Create(device).Value();
MemoryAllocator source = MemoryAllocator::Create(device).Value();
Allocation old = target.Allocate(1000, 256, ~0u, MemoryUsage::DeviceLocal).Value();    // target: block A
Allocation kept = source.Allocate(2000, 256, ~0u, MemoryUsage::DeviceLocal).Value();   // source: block B
target = std::move(source);         // block A is freed now.  target: block B, 1 live.  source: 0 blocks
MemoryAllocator& same = target;     // a second name for target
target = std::move(same);           // nothing changes.  target: block B, 1 live
target.Free(kept);                  // target: block B, 0 live
```

The log line for other descriptions:

| The description | The line |
|---|---|
| `AllocatorBuilder().SetDeviceAddresses(true)` | `Memory allocator created: 64 MiB blocks, device addresses on` |
| a block size of 512 KiB | `Memory allocator created: 0 MiB blocks, device addresses off`: whole MiB, rounded down |

@byhand
Q: A destructor that never calls `vkFreeMemory`. What happens at the end of the first trace?
A: The block outlives the allocator, so when the device is destroyed the layer reports `VUID-vkDestroyDevice-device-05137`. Five of the tests fail this way, the trim test among them.
Q: A move assignment with no check for an allocator assigned to itself. After `target = std::move(same);`, what does `target` hold?
A: Nothing: 0 blocks. It gave its blocks up to be freed, and then took what `other` had, which was itself, already emptied. Block B is freed while `kept` still uses it.
Q: In the first trace, after the `Allocate` line, what are `Stats().totalBytes` and `Stats().usedBytes`?
A: 67,108,864 (64 MiB) and 1000.

**Also required.** The line is logged in the class's own category, `LogCategory()` ("Memory": Lesson 05, Step 5).
`usedBytes` is read by no test. Both are checked only by reading your code.

**Write** `Create`, the destructor, the two moves and `Stats`.

@nudge
`MemoryAllocator` has no public constructor. Which constructor can `Create`, a member, use?

@nudge
One MiB is `1 << 20` bytes. Which operator turns a number of bytes into whole MiB?

@nudge
After a move, what must the source hold so that its destructor frees nothing?

@nudge
Move assignment must free the target's old blocks. Something you have already written in this step frees blocks. How
can the old blocks reach it before you take `other`'s?

@nudge
What if `other` is the target itself?

@mine

@seen One more: a new allocator is empty and says how it was made. The move, assignment and trim tests check this step's code too, but they also allocate and give back, so they pass at Step 15.

## Step 14 · Allocating {think sim=14} `Result<Allocation> Allocate(VkDeviceSize size, VkDeviceSize alignment, uint32_t typeBits, MemoryUsage usage);`

`Allocate` finds room for `size` bytes, aligned, in a memory type that `typeBits` allows and that suits `usage`.
Step 3's padding on this machine, as code:

```
MemoryAllocator allocator = MemoryAllocator::Create(device).Value();
Allocation small = allocator.Allocate(3, 1, ~0u, MemoryUsage::HostVisible).Value();
    // small: block 0, offset 0, 3 bytes, mapped: the block's pointer.     1 block of 64 MiB
Allocation buffer = allocator.Allocate(1000, 64, 0x1, MemoryUsage::HostVisible).Value();
    // buffer: block 0, offset 64, 1000 bytes, mapped: the block's pointer + 64
    // still 1 block: 2 live allocations, 1003 bytes used
```

**The contract.** Fails for 0 bytes and when no type suits. Otherwise the range comes from a block with room of the
first type `FindMemoryType` finds for the usage (Step 5), else from a new block; it counts one more live there.

Further cases:

| Call | Result | Blocks after |
|---|---|---|
| `Allocate(0, 16, ~0u, DeviceLocal)` | one `AssertionFailed`, then an `InvalidArgument` error | none |
| `Allocate(256, 16, 0, DeviceLocal)` | a `NotSupported` error whose text names the usage, `device local` | none |
| 1000, 24, 4096, 7 and 500 bytes, each at an alignment of 256 | offsets 0, 1024, 1280, 5376 and 5632 | 1 block, 5 live |
| with 1 MiB blocks, `Allocate(3 << 20, 256, ~0u, DeviceLocal)` | a block of its own, 3 MiB, and a Warning in the log | 1 block, 3 MiB |

A large picture must not fail for being larger than a block, but it is a sign the block size is wrong: hence the Warning.

@byhand
Q: On the course's machine, `Allocate(1000, 64, 0x1, MemoryUsage::DeviceLocal)`. Which memory type, and does it come back mapped?
A: Type 0, the only one, and yes: type 0 is device-local and host-visible at once. It lands in the same block as a host-visible allocation would.
Q: A version that never sets a new block's memory type, so every block says type 0. What changes on the course's machine?
A: Nothing: there is only type 0, so all 23 tests still pass. On a GPU with several types, a resource could get a range of memory it cannot use, and binding it there is invalid (`VUID-vkBindBufferMemory-memory-01035`; not run here: this machine has one type).
Q: A version that never raises the block's live count. In the five-allocation row, what does `Stats().liveAllocations` say?
A: 0, where it should be 5. And `TrimEmptyBlocks` would free that block though five allocations still use it.

**Also required.**

- Every block is allocated through `MakeMemoryAllocateInfo`, so with the description's flags: the device-address
  test binds a buffer that needs them.
- A host-visible block is mapped whole (offset 0, `VK_WHOLE_SIZE`) when it is made: the real-buffer test expects a
  pointer.

No test reaches the rest, so they are checked only by reading your code:

- `mapped` includes the offset (Step 5), but the tests check only that it is not null: a version without the offset
  passes all 23 with no warning, and in the trace `buffer.mapped` would equal `small.mapped`.
- Everything that can throw `std::bad_alloc` (reserving room for the slot, making the `Block` and its `FreeList`)
  comes before `vkAllocateMemory`: after it, a throw would leave memory nobody holds.
- A new block goes into the first slot `TrimEmptyBlocks` left empty (Step 15), or at the end.
- A refused `vkAllocateMemory` is an `OutOfMemory` error, carrying its `VkResult`.
- A refused `vkMapMemory` frees the block, then is a `VulkanCallFailed` error, carrying its `VkResult`.
- Each failure is logged once, here, in `LogCategory()`; a Debug line names each new block.

@details Need a reminder? std::bad_alloc
When `new`, or a `std::vector` that must grow, cannot get memory from the system, it throws `std::bad_alloc`. An
exception leaves the function at once, from wherever it was thrown, skipping the lines after it.
@end

**Write** `Allocate`.

@nudge
Step 5's table, row by row: what do you ask `FindMemoryType` for each preference, and when do you stop?

@nudge
Carving a range out of a block is needed twice: for a block that has room, and for the new block. How can you write it
once? (A lambda that returns nothing on one path and an `Allocation` on another needs its return type written.)

@nudge
Which of the new block's preparations can throw? Which call must come after all of them?

@nudge
The block's pointer is a `void*`, and standard C++ does no arithmetic on a `void*`: MSVC 19.51 refuses it, with
`error C2036: 'void *': unknown size` (`renders/voidptr.out`). How do you add an offset to it?

@nudge
`"no memory type suits " + UsageName(usage)` does not compile when both are `const char*`. What must stand on the left
of the `+`?

@mine

@seen Two more: an allocation no type can hold fails, as `NotSupported`, naming the usage, and 0 bytes is a bug. The other GPU tests give their allocations back, which is the next step.

## Step 15 · Giving memory back {quick sim=15} `void Free(const Allocation& allocation) noexcept;   void TrimEmptyBlocks();`

`Free` gives an allocation's range back; `TrimEmptyBlocks` gives back (unmapped first, if mapped) the blocks with nothing live. The trim test, as a
trace:

```
AllocatorDesc desc;
desc.blockSize = 1 << 20;                        // 1 MiB blocks
MemoryAllocator allocator = MemoryAllocator::Create(device, desc).Value();
Allocation a = allocator.Allocate(900 << 10, 256, ~0u, MemoryUsage::DeviceLocal).Value();   // block 0
Allocation b = allocator.Allocate(900 << 10, 256, ~0u, MemoryUsage::DeviceLocal).Value();   // block 1
allocator.Free(a);                    // block 0: nothing live.  2 blocks, 1 live allocation
allocator.TrimEmptyBlocks();          // block 0 freed, its slot left empty.  1 block
Allocation c = allocator.Allocate(100, 256, ~0u, MemoryUsage::DeviceLocal).Value();   // block 1, after b
allocator.Free(b);                    // b names block 1, which is still block 1.  1 live allocation
```

`b` went to a block of its own because 900 KiB do not fit in the 124 KiB block 0 had left.

**The contract.** `Free` gives the range back through its block's `FreeList::Give` (Step 11) and counts one fewer live;
with no memory or no such block, nothing. `TrimEmptyBlocks` frees each block with nothing live, leaving `Block{}`.

Further case, the merge test: four quarters of a 1 MiB block, the middle two given back. They join into one range of
half the block, and a half-block allocation fits there, still in one block.

@byhand
Q: A `TrimEmptyBlocks` that erases each empty slot from the list. In the trace, what does `allocator.Free(b)` do?
A: Nothing. After the erase there is one block, at index 0, and `b` names index 1. So `b`'s range is never given back: 2 live allocations, where the test expects 1.
Q: `allocator.Free(Allocation{})`: a default-made allocation. What changes?
A: Nothing. It has no memory, so there is no block to give it to; nothing to give back is not an error.

**Also required**, reached by no test, so checked only by reading your code. `Free` runs from destructors, so it never
fails and never reports. The live count, unsigned, is lowered only when above 0: 0 less 1 would wrap to 4,294,967,295,
and the block would never count as empty again. `Free` gives nothing back to a block whose memory is not the
allocation's (Deeper, below).

**Write** `Free` and `TrimEmptyBlocks`.

@details Deeper: why the memory check is a guard, not a guarantee
`TrimEmptyBlocks` frees only blocks with nothing live, so an allocation can name a trimmed slot only if it was freed
already. If the slot now holds a new block, a second `Free` would give the old range to it and corrupt its list.
Comparing the memory catches that only when the new block's handle differs, and Vulkan may hand back the same value.
On the course's machine, without the validation layer, a new allocation got the very handle value just freed {os|71 and 25
times in 1000, in two runs. It got some value freed before it 992 and 976 times. With layer 1.4.357|every time: 1000
times in 1000, in each of two runs. With layer 1.4.370} it never did
(`renders/layer.out`). Freeing twice stays the caller's bug. Without the comparison, all 23
tests still pass (`renders/mutations.out`).
@end

@nudge
Before you index `blocks_` with the allocation's block index, what must you know about that index?

@nudge
What is a `Block{}`? Which of its members say "empty slot" to the rest of your code?

@mine

@seen All 23 pass.

# Run the tests

## Step 16 · Run the tests {quick}

```
cd frg
REM this lesson
TestEngine.bat 11
REM this lesson and every one before it
TestEngine.bat 11 upto
```

@tests
A fresh list offers the whole block
A fully used block offers nothing
A request larger than the block is refused
A returned offset honours the requested alignment
Alignment padding is counted against the range
Taking bytes reduces what is free
Adjacent free ranges merge back into one
Many allocate and free cycles do not leak space
Non-adjacent ranges stay separate
Returned ranges become available again
A block's allocate info carries its flags, then your structures
An allocator builder sets block size, flags and structures
An allocator is created, starts empty, and says how it was made
An allocation no memory type can hold fails, and says why
An allocation of 0 bytes is a bug
A moved allocator keeps its blocks, and nothing is freed twice
Allocations share a block, aligned, and never overlap
An allocation larger than a block gets one of its own, with a warning
An allocation serves a real buffer: bound at its offset, without complaint
Assigning an allocator frees what it held, and takes the other's blocks
Emptied blocks can be trimmed, and every block is freed at the end
Freed ranges merge, and are used again
Memory for device addresses is allocated with the flag

**Done when** the summary says 23 passing (not skipped: Step 8), and `TestEngine.bat 11 upto` passes too.

@box At work
Out-of-memory reports from a long-running program are rarely a leak. The first question: is the memory free but in
pieces (`largestFreeRange` far below what was asked for), free but of the wrong memory type, or really used up?
`AllocatorStats` answers the first and the last. Write a test that allocates and frees in a random order for a few
thousand rounds, then checks that every block is one range again. It catches merge bugs a test that frees in order
never sees.
@end

# Going deeper

@details A sorted vector or a linked list?
The free list is a sorted `std::vector`. A linked list (`std::list`) looks like the textbook choice: inserting and
erasing in the middle cost nothing, where a vector shifts every element after the place. Measured on the course's
machine (an AMD Ryzen 5 9600X, as Windows names it; MSVC 19.51 with `/O2`), a free list like Step 2's, written both
ways, was timed over 20,000 random takes and gives. Both versions held holes 256 bytes long, aligned to 256, followed
by one large free range at the end. The table gives the best of five, in three runs, per operation, as
`renders/make.out` prints them (wall-clock time, measured on 3 December 2026):

| free ranges in the list | asking 256: vector | list | asking 512: vector | list |
|---|---|---|---|---|
| 16 | 13.8 to 14.5 ns | 20.2 to 20.4 ns | 17.8 to 18.2 ns | 28.2 to 29.4 ns |
| 256 | 33.3 to 34.5 ns | 20.5 to 20.9 ns | 87.4 to 89.2 ns | 217.6 to 238.6 ns |
| 4096 | 490.6 to 499.9 ns | 20.0 to 20.4 ns | 1,126.0 to 1,153.2 ns | 5,529.5 to 5,596.8 ns |

With 16 ranges the vector is faster both ways: 29 to 38 percent less time than the list in each run (by arithmetic on
the table). Asking 256 bytes, the first hole fits. With thousands of ranges the vector loses badly: every take and
give near the front shifts thousands of ranges behind it, while the list only relinks two nodes. Asking 512 bytes, no
256-byte hole fits, so first fit walks past every 256-byte hole before it finds room further on. The walk is the cost,
and the list pays more for it. The list takes about 2.5 to 2.7 times the vector's time with 256 ranges, and 4.8 to 5.0 times
with 4096, in each of the three runs (by arithmetic on the table). Each step of the list's walk follows a pointer to a
node of its own, where the vector's ranges lie side by side in memory; whether that is where the time goes was not
measured. (The list's nodes here were allocated in order; a long-running program scatters them over the heap, and that
case was not measured here.) The free list stays a vector for the reason in Step 4: merged after every give, a block's
list stays short, and short is where the vector is faster, and simpler.

{os||On Linux the same program, built by GCC 16.2 with `-O2` on the same machine, gives the same order. With 16 ranges
the vector takes 10 to 24 percent less time. Asking 512 bytes, the list takes 2.3 to 2.5 times the vector's time with
256 ranges, and 3.0 to 3.1 times with 4096.}
@end

@details What the allocator does not do
It does not reliably detect an allocation freed twice: `Give` would insert the range again, and the list would claim
memory free that is not (Step 15's comparison catches only some cases). It does not keep apart resources that should
have an allocation of their own. `VkMemoryDedicatedRequirements`, core since Vulkan 1.1, says when a driver prefers
that for a resource (`prefersDedicatedAllocation`) and when it requires it (`requiresDedicatedAllocation`, where
sub-allocating the resource is invalid). And it does not respect `bufferImageGranularity`, the
limit on how close a linear resource (a buffer) and an optimal-tiled image may sit in one block. On the course's
machine it is 64 bytes, and images there ask for an alignment of 64 anyway (every image `renders/alloc_best.cpp` made;
both numbers are in `renders/layout.out`). On a GPU with a larger granularity,
Vulkan requires the gap, and this allocator would not leave it. [Lesson 26, Step 18](lesson:26#step-18) makes each
image keep the gap itself.
@end

# Where this shows up next

- [Lesson 15](lesson:15) gives every buffer its memory from this allocator, and gives it back when the buffer goes.
- [Lesson 15](lesson:15)'s test of `Buffer::DeviceAddress` makes an allocator with `SetDeviceAddresses(true)`, and
  [Lesson 75](lesson:75) is where shaders use those addresses.
