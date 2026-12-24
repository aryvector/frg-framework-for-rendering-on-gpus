lesson: 16
title: Mapped memory: coherent or not
emoji: 🧽
kind: Engine
time: about two and a half hours, in one or two sittings: the warm-up and Steps 1 to 8 (caches, atoms, the order of a round trip), then Steps 9 to 14 (the code). Step 8 is a good place to stop.
shape: 4

# Warm-up

One fixit from Lesson 15, about fifteen minutes. A colleague's loader returns a fence and still lets the GPU's copy read
memory that has been given back: before you run it, find the line where its staging buffer is destroyed.

@fixit 01d

# Before you start

@outcome
Lesson 15 wrote bytes through a mapped pointer and the GPU saw them. On the course's machine that needed no flush, because
its memory is coherent. Some GPUs also offer mapped memory that is not coherent, where the CPU's writes and the GPU's
reach each other only when the program asks. This lesson adds the asking: `Flush` and `Invalidate`, on the allocator
and on `Buffer`, and an allocator that keeps two allocations in such memory from getting in each other's way.

**Time:** about two and a half hours, in one or two sittings. The warm-up and Steps 1 to 8 cover caches, atoms and the
order of a round trip; then Steps 9 to 14 are the code. Step 8 is a good place to stop.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two copies of the same bytes {background}

**What it is for.** Every upload and read-back through a mapped pointer, such as Lesson 15's `Buffer::Write`.
A GPU offers its memory as a few *memory types*, each with a set of property flags ([Lesson 11, Step 5](lesson:11#step-5)).
Host-visible memory is memory the CPU can *map*: `vkMapMemory` gives the CPU a pointer to it. FRG's allocator takes
memory in large *blocks* and carves each into allocations ([Lesson 11, Step 1](lesson:11#step-1)), and it maps each
block once, when it is made. Lesson 11 named a second property, *coherent*: the hardware keeps the CPU's [[view]] of
those bytes the same as the memory, with no call from the program. The GPU's side needs more (Step 4). This lesson is
about host-visible memory without that property.

**Where it sits.** A CPU does not write straight to memory. It writes into its *cache*: a small, fast copy, inside the
CPU, of the bytes it has used lately, which it writes out to memory later. Once bytes are in the cache, the CPU also
reads the cache's copy. The GPU reads and writes the memory itself. So one mapped byte can be in two places at once.

**One value, by numbers.** One value in mapped memory that is not coherent, 0 everywhere at first.

| What happens | In the CPU's cache | In memory | What the other side reads now |
|---|---|---|---|
| the CPU writes 7 | 7 | 0 | the GPU reads 0: the 7 has not left the cache |
| the program flushes the value | 7 | 7 | the GPU reads 7 |
| the GPU writes 9 | 7 | 9 | the CPU reads 7, its own old copy |
| the program invalidates the value | nothing | 9 | the CPU reads 9, fetched from memory |

Two words, one for each half of the table:

- To {{flush|flush|flush,flushes,flushed,flushing|To push the CPU's writes to mapped memory that is not coherent out of its cache to the memory itself, with vkFlushMappedMemoryRanges, so that the GPU can see them.}}
  a range is to push the CPU's writes to it out to memory, with `vkFlushMappedMemoryRanges`: the second row.
- To {{invalidate|invalidate-mapped|invalidate,invalidates,invalidated,invalidating|To throw away the CPU's cached copy of a range of mapped memory that is not coherent, with vkInvalidateMappedMemoryRanges, so that its next read fetches what the GPU wrote.}}
  a range is to throw away the cache's copy of it, with `vkInvalidateMappedMemoryRanges`, so that the CPU's next read
  fetches the memory: the last row.

@figure caches

In memory without `VK_MEMORY_PROPERTY_HOST_COHERENT_BIT`, a forgotten call is not an error Vulkan reports: one side
reads old bytes. The table is a model, and Steps 1 to 4 come from the specification, not from a run: this machine's
memory is coherent (Step 5).

## Step 2 · Atoms {background}

Hardware keeps memory in step in runs of bytes, not byte by byte. This machine's CPU caches 64 at a time (the first
line of the run in this step's Deeper box). Vulkan gives the unit as one of the device's limits,
`nonCoherentAtomSize`, a power of two: 64 on the course's GPU. An
{{atom|atom|atom,atoms|A run of nonCoherentAtomSize bytes, starting at a multiple of it: the unit in which mapped memory that is not coherent is flushed and invalidated.}}
is a run of that many bytes that starts at a multiple of it: bytes 0 to 63, 64 to 127, and so on.

A flush or an invalidate is told what to work on by a `VkMappedMemoryRange`: a memory, an offset in it, and a size.
Two rules apply to it:

- its offset is a multiple of the atom (`VUID-VkMappedMemoryRange-offset-00687`);
- its size is a whole number of atoms, unless the range ends at the end of the memory
  (`VUID-VkMappedMemoryRange-size-01390`).

A size of `VK_WHOLE_SIZE` means "to the end of the mapping": the end of the block, since FRG maps blocks whole.

**One range, by numbers.** A program wants bytes 100 to 149 flushed. That breaks both rules:

@figure atoms

@details Deeper: what the validation layer says about a range that is not widened
Measured on the course's machine, {os|Windows 11|Linux} with Mesa's lavapipe ({os|`llvmpipe (LLVM 21.1.7, 256 bits)`|`llvmpipe (LLVM 23.1.7, 256 bits)`}, a software
GPU), by a small program of raw Vulkan calls (`renders/atoms.cpp`) with the validation layer on. `make.py` prints the
CPU's cache line, as {os|Windows|Linux} reports it; then the program prints the layer's version, the GPU's Vulkan version, the
first 120 characters of each report, and each call's result:

@terminal renders/make.out 1-9

Offset 3 and size 70 are each reported, and the report says which rule. Both calls still return 0, which is
`VK_SUCCESS`: this program's messenger returns `VK_FALSE`, so the layer passes the call on to the driver after
reporting it. (The tests' messenger returns `VK_TRUE`, which stops such a call in the layer.)
@end

## Step 3 · Two allocations in one atom {background}

Lesson 11's allocator packs allocations as tightly as their alignment allows: each starts at the next multiple of its
alignment ([Lesson 11, Step 3](lesson:11#step-3)). Two allocations of 100 bytes with alignment 16 land at 0 and 112:

@figure shared

Widening one range then reaches bytes of the other. Nothing reports it, and whether data is lost depends on what the
cache did. The specification: "If a range of
non-coherent memory is written by the host and then invalidated without first being flushed, its contents are
undefined" (Vulkan 1.4.357, chapter "Memory Allocation"). So the allocator prevents it: in
host-visible memory that is not coherent, an allocation's alignment is the larger of the one it asked for and the atom.
Both are powers of two (Vulkan requires it of both), so the larger is a multiple of the smaller, and obeys both. B then
starts at 128. The end needs no rule: the next allocation starts on an atom, so widening an end reaches only padding.

@details Deeper: the specification's own form of the rule
The chapter "Memory Allocation" (Vulkan 1.4.357), on host access to mapped memory: "If the device memory was allocated
without the VK_MEMORY_PROPERTY_HOST_COHERENT_BIT set, these guarantees must be made for an extended range: the
application must round down the start of the range to the nearest multiple of
VkPhysicalDeviceLimits::nonCoherentAtomSize, and round the end of the range up to the nearest multiple of
VkPhysicalDeviceLimits::nonCoherentAtomSize."
@end

## Step 4 · The order of a round trip {background}

Lesson 15's read-back is the whole trip: the CPU writes a buffer, the GPU copies it into a second one, the CPU reads the
second. Two words come from Lesson 15, Step 4. A *submit* hands a command buffer, a list of commands written down for
the GPU, to a queue, which runs it. A *fence* is a flag the GPU sets when that work has finished, and the CPU can wait
on it. One word is new here. A *barrier* is a command recorded between two pieces of work that makes the first one's
writes visible to what comes after it. [Lesson 26](lesson:26) teaches barriers; this lesson needs only one. It names
two things: a *stage*, a part of the GPU's work (here the copy; `HOST` stands for the CPU), and an *access*, the kind
of use (here the CPU's reads).

@figure order

- **Flush before the submit.** A submit makes the CPU's writes visible to the work it submits, but in memory that is
  not coherent only the writes that have been flushed.
- **A barrier after the GPU's writes, then the fence.** A fence says the work has run, not that its writes are visible
  to the CPU. A chain of three makes them visible. First, a memory barrier from the writes' stage to
  `VK_PIPELINE_STAGE_2_HOST_BIT`, with `VK_ACCESS_2_HOST_READ_BIT`, recorded after the writes. Then the fence and the
  CPU's wait on it. Then, in memory that is not coherent, the invalidate. This lesson's last test records that barrier,
  and so does Lesson 15's read-back test.
- **Invalidate after the wait, never before.** The invalidate makes visible only GPU writes that have already reached
  memory; invalidated early, the cache may fetch the bytes again while the GPU is still writing them.

On coherent memory the flush and the invalidate are not needed, but the barrier is: it is about the GPU's caches and the
order of its work, not the CPU's cache.

@details Deeper: where the specification says so
All from Vulkan 1.4.357.

- Flush before the submit. "Synchronization and Cache Control": "If a memory object does not have the
  VK_MEMORY_PROPERTY_HOST_COHERENT_BIT property, then vkFlushMappedMemoryRanges must be called in order to guarantee
  that writes to the memory object from the host are made available to the host domain". Its section "Host Write
  Ordering Guarantees" says a submit covers "all host writes to mappable device memory that are available to the host
  memory domain".
- The fence alone is not enough. The same chapter, a note on fences: "Signaling a fence and waiting on the host does
  not guarantee that the results of memory accesses will be visible to the host".
- Invalidate after the wait. "Memory Allocation": "vkInvalidateMappedMemoryRanges guarantees that device writes to the
  memory ranges described by pMemoryRanges, which have been made available to the host memory domain using the
  VK_ACCESS_HOST_WRITE_BIT and VK_ACCESS_HOST_READ_BIT access types, are made visible to the host"; and the
  application must "guarantee that any previously submitted command that writes to this range has completed before
  the host reads from or writes to that range".
@end

## Step 5 · What this machine can show, and what it cannot {background}

The course's GPU has one memory type, type 0 ([Lesson 11, Step 14](lesson:11#step-14) met it), with four
properties at once: device-local, host-visible, coherent and cached. The program in Step 2's Deeper box printed it:

@terminal renders/make.out 4-4

So here `IsCoherent` is true for every allocation, `Flush` and `Invalidate` return at once without calling Vulkan, and
the atom never raises an alignment. The tests check the arithmetic (on flags this machine has and has not), the
refusals, the ranges under the validation layer, and a whole round trip. No test can show a missing flush losing data,
or `Allocate` raising an alignment.

The page's traces go one step further, and say so where they do. Their file puts a stand-in in front of
`vkGetPhysicalDeviceMemoryProperties`: once a trace sets `pretend.notCoherent = true`, it reports memory type 0 without
`HOST_COHERENT`. The allocator then behaves as on a GPU whose memory is not coherent: it raises alignments, and it calls
`vkFlushMappedMemoryRanges` and `vkInvalidateMappedMemoryRanges`. Two more stand-ins count them in `calls.flushes` and
`calls.invalidates`, with the last range in `calls.last`. The memory is still coherent, so this shows the calls
and their ranges, not a lost byte. Nothing here was run on a GPU whose memory is not coherent.

## Step 6 · Three ways to count a byte {background}

**Where it sits.** A flush passes through three levels, and each counts bytes from its own start:

| Level | Written in | Offset 0 is | Its range must stay inside |
|---|---|---|---|
| the buffer | `Buffer::Flush`, Step 13 | the buffer's first byte | the buffer's size |
| the allocation | `MemoryAllocator::Flush`, Step 12 | the allocation's first byte | the allocation's size |
| the block | `MakeMappedRange`, Step 10, then Vulkan | the block's first byte | the block's size |

The allocator does the work because it has what a flush needs: the block's `VkDeviceMemory` and size, whether its
memory type is coherent, and the device's atom. The buffer checks its own bounds and forwards.

**One flush, by numbers.** In memory reported as not coherent (Step 5), 100 bytes are allocated, then a 1000-byte
buffer. Its allocation starts at 128 in the block: a buffer here needs an alignment of 64
([Lesson 15, Step 3](lesson:15#step-3)), and 100 rounded up to it is 128, with the atom rule or without. Then
`buffer.Flush(3u, 5u)`:

| Level | Offset | Size | Why |
|---|---|---|---|
| the buffer | 3 | 5 | bytes 3 to 7 of the buffer |
| the allocation | 3 | 5 | a buffer is bound at the start of its allocation (Lesson 15, Step 14) |
| the block | 131 | 5 | the allocation's own offset, 128, added |
| handed to Vulkan | 128 | 64 | widened to the atom of bytes 128 to 191 |

`VK_WHOLE_SIZE` means "the rest of me", so each level turns it into a number before handing it down. Handed down as it
is, it would mean more: the rest of the allocation, which can be larger than the buffer, or the rest of the block,
which holds other allocations. In the same trace `buffer.Flush()` hands Vulkan offset 128, size 1024: block bytes 128
to 1127, widened to bytes 128 to 1151.

`Buffer::Write` does not flush: a caller often writes several pieces, then flushes once (`Buffer.hpp`, `Write`'s comment).

## Step 7 · Sums near the top {background}

A `VkDeviceSize` holds 0 to 2^64 - 1. A sum past that does not fail: it wraps round and starts again from 0, and the
result looks small. [Lesson 11, Step 10](lesson:11#step-10) met this in `Take`. A range's end is such a sum:

```
VkDeviceSize offset = 100u;             // where the range starts, in a memory of 4096 bytes
VkDeviceSize size = UINT64_MAX - 50u;   // 2^64 - 51: a size passed by mistake
VkDeviceSize end = offset + size;       // 49: the sum went past 2^64 - 1 and wrapped round
bool tooBig = size > 4096u - offset;    // true: compared with what is left, 3996, nothing wraps
```

`UINT64_MAX` is 2^64 - 1. An end of 49 for a range that starts at 100 is nonsense. Asking whether the size is more
than what is left cannot wrap, because the offset is inside the memory.

Rounding up has the same trap. The usual way to round up to a multiple of 64 is to add 63, then round down. Near the
top that sum wraps too: 2^64 - 6, plus 63, is 57, which rounds down to 0.

And the last atom can be short. A large allocation gets a block of exactly its own size
([Lesson 11, Step 14](lesson:11#step-14)). In a block of 4090 bytes the last atom starts at 4032 and holds 58 bytes; an
end inside it, rounded up to 4096, would pass the memory's end. That is why Step 2's second rule lets a range that
ends at the memory's end have a size that is not whole atoms.

@details Need a reminder? Unsigned numbers
`VkDeviceSize` is `uint64_t`: it has no negative numbers. Its sums and differences are taken modulo 2^64: with
`VkDeviceSize x = 0u;`, `x - 1u` is 2^64 - 1.
@end

# Part 2 · Where the code goes

## Step 8 · Two files {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/GpuMemory/MemoryAllocator.cpp` (yours, from Lesson 11) | `MappedAlignment`, `MakeMappedRange`, the atom rule in `Allocate`, `IsCoherent`, `Flush`, `Invalidate` | 9, 10, 11, 12 |
| `frg/src/Resources/Buffer.cpp` (yours, from Lesson 15) | `Buffer::Flush` and `Buffer::Invalidate` | 13 |

`MemoryAllocator.hpp` and `Buffer.hpp` already declare all of it. Run `TestEngine.bat 16` before writing anything.
All ten wait, each for the first function it needs (the first test is shown here), and the functions to write come
after the results:

@terminal sim/step-0.txt 4-7

@terminal sim/step-0.txt 27-43

Seven functions, not eight: `Allocate` is not on the list, because you wrote it in Lesson 11 and it links. Step 11
changes it all the same, and no waiting test points you to it: Step 11 is your reminder.

Four of the six tests that run on your GPU also fail on a validation-layer error (Step 14 says what happens with no
GPU).

# Part 3 · Build it

## Step 9 · The alignment rule {quick sim=9} `VkDeviceSize MappedAlignment(VkDeviceSize alignment, VkMemoryPropertyFlags properties, VkDeviceSize atomSize) noexcept;`

Step 3's rule, as a function of three numbers: the alignment asked for, a memory type's property flags, and the atom.
It needs no device, so the test checks it on flags this machine does not have.

```
const VkMemoryPropertyFlags visible = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;     // the CPU can map it
const VkMemoryPropertyFlags coherent = VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;   // kept in step by the hardware
const VkMemoryPropertyFlags cached = VK_MEMORY_PROPERTY_HOST_CACHED_BIT;       // the CPU's cache keeps a copy

VkDeviceSize a = MappedAlignment(16u, visible, 64u);             // 64: visible, not coherent
VkDeviceSize b = MappedAlignment(256u, visible | cached, 64u);   // 256: already a multiple of 64
VkDeviceSize c = MappedAlignment(16u, visible | coherent, 64u);  // 16: coherent memory needs no flush
VkDeviceSize d = MappedAlignment(16u, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, 64u);
                                                                 // 16: the CPU cannot map it
```

**The contract.** In memory whose flags include `HOST_VISIBLE` and not `HOST_COHERENT`, returns the larger of
`alignment` and `atomSize`. In any other memory, returns `alignment` as it is.

@byhand
Q: A version that returns the atom itself in host-visible memory that is not coherent. Which line of the trace changes?
A: `b`: 64, where 256 was asked for. An allocation that needs 256 would be placed where it is not allowed to be.
Q: A version that gives the atom to all host-visible memory. Which line changes?
A: `c`: 64. Up to 48 bytes of padding would be spent on every allocation for nothing.
Q: Why not give the atom to device-local memory as well, to be safe?
A: Memory the CPU cannot map has no copy in the CPU's cache to keep in step: the atom would only waste bytes.

**Write** `MappedAlignment`.

@details Need a reminder? One bit of a set of flags, and std::max
`(usage & VK_BUFFER_USAGE_TRANSFER_SRC_BIT) != 0u` is true when that bit is set in `usage`. `std::max(x, y)` returns
the larger of two values of the same type, from `<algorithm>`.
@end

@nudge
The rule asks two questions of the flags. Which, and which pair of answers is the only one that needs atoms?

@nudge
Why is the larger of two powers of two always a multiple of the smaller?

@mine

@seen One more: the alignment rule, on property flags with and without `HOST_COHERENT`. No allocation uses it yet: that is Step 11.

## Step 10 · Widening a range to atoms {think sim=10} `VkMappedMemoryRange MakeMappedRange(VkDeviceMemory memory, VkDeviceSize memorySize, VkDeviceSize offset, VkDeviceSize size, VkDeviceSize atomSize) noexcept;`

Step 2's widening, with Step 7's edges, as a function. It fills in a `VkMappedMemoryRange` and calls nothing: Step 12
hands it to Vulkan. The trace's first line makes a handle out of a number: on a 64-bit build a `VkDeviceMemory` is a
pointer.

```
VkDeviceMemory memory = reinterpret_cast<VkDeviceMemory>(uintptr_t{0x1234u});
                                     // a made-up handle: MakeMappedRange only copies it
VkMappedMemoryRange r = MakeMappedRange(memory, 4096u, 200u, 10u, 64u);
                                     // r: offset 192, size 64 (bytes 192 to 255),
                                     //    sType VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
                                     //    pNext null, memory 0x1234
```

**The contract.** Returns a range of `memory`, with its `sType` and a null `pNext`, from `offset` rounded down to an
atom to the end rounded up to one, never past `memorySize`. The further cases hold the edges.

Further cases. The first column is `memorySize`; the atom is 64 except in the last row but one. An offset at or past
`memorySize` gives size 0, whatever the size asked; from inside the memory, `VK_WHOLE_SIZE` stays `VK_WHOLE_SIZE`; an
atom of 0 is taken as 1.

| Memory | Offset | Size asked | Range offset | Range size | Why |
|---|---|---|---|---|---|
| 4096 | 100 | 50 | 64 | 128 | Step 2's range |
| 4096 | 128 | 64 | 128 | 64 | already whole atoms: unchanged |
| 4096 | 70 | 1 | 64 | 64 | one byte is a whole atom |
| 4096 | 4000 | 96 | 3968 | 128 | the end is the memory's end, and on an atom |
| 4090 | 4050 | 40 | 4032 | 58 | Step 7's short last atom: it ends at 4090 |
| 4096 | 4090 | 1000 | 4032 | 64 | asked to run past the end: stops at 4096 |
| 4096 | 100 | `VK_WHOLE_SIZE` | 64 | `VK_WHOLE_SIZE` | to the end of the mapping |
| 4096 | 5000 | `VK_WHOLE_SIZE` | 4992 | 0 | starts past the end: nothing in range |
| 2^64 - 2 | 2^64 - 11 | 5 | 2^64 - 64 | 62 | near the top: it ends at the memory's end |
| 4096 | 101 | 7, atom 1 or 0 | 101 | 7 | no rounding at all |
| 4096 | 100 | 2^64 - 51 | 64 | 4032 | Step 7's size passed by mistake: stops at 4096 |

@details Deeper: which of these ranges Vulkan accepts
A range that starts past the end is not valid Vulkan (`VUID-VkMappedMemoryRange-size-00685` and `-00686` want a range
inside the mapping), and Step 12 never hands one on. `VK_WHOLE_SIZE` from an offset inside the memory is valid, because
the mapping ends where the memory does (`VUID-VkMappedMemoryRange-size-01389`).
@end

@byhand
Q: A version that asks about `VK_WHOLE_SIZE` before it asks whether the offset is past the end. The row from 5000?
A: Offset 4992, size `VK_WHOLE_SIZE`: a range that starts past the memory, where the size should be 0.
Q: A version that rounds the end up without comparing with the memory's end. The row of 4090 bytes?
A: Offset 4032, size 64: it ends at 4096, 6 bytes past the memory, which Vulkan forbids.
Q: A version that rounds the end up by adding 63 and rounding down (Step 7). The row near the top?
A: The end, 2^64 - 6, plus 63 wraps to 57, which rounds down to 0. The range's offset plus its size comes out 0, not 2^64 - 2: an end before its start.
Q: A version that forms `offset + size` first, then cuts it back to `memorySize` when it is larger. Which row tells it apart?
A: Only the last: the sum wraps to 49, and the range comes out offset 64, size 0, where it should end at 4096. Every other row comes out right. No test asks for such a size, so the tests pass that version, and "never past `memorySize`" for a size near 2^64 is checked only by reading your code.

**Write** `MakeMappedRange`.

@details Need a reminder? Integer division and the remainder
`150 / 64` is 2: on whole numbers, division drops the remainder. `150 % 64` is 22: the remainder itself.
@end

@nudge
Two cases have no end to work out at all. Which, and which must be asked first? Rows 7 and 8 decide.

@nudge
How do you find the end without forming a sum that could pass the memory's end? Step 7's trace compares something first.

@nudge
`end % atom` says how far into its atom the end is. What is the step up to the next atom, and what must it be compared
with before it is added?

@nudge
The offset has [[moved]] down. From where is the size measured now?

@mine

@seen Five: the three on atoms, the alignment rule, and the ranges against the validation layer, which flushes each range with raw Vulkan. Without the layer installed that test checks nothing and still counts as passing (read in the code: that test returns early, Test16Mapped.cpp, without recording itself as skipped, which is what `TestMain.cpp` counts; not run here without the layer).

## Step 11 · Allocations that start on an atom {quick sim=11} `Result<Allocation> Allocate(VkDeviceSize size, VkDeviceSize alignment, uint32_t typeBits, MemoryUsage usage);`

Lesson 11's `Allocate` chooses a memory type with `FindMemoryType` ([Lesson 10, Step 33](lesson:10#step-33)). It asks
each block of that type to `Take` the size at the alignment ([Lesson 11, Step 10](lesson:11#step-10)), and makes a new
block, mapped if host-visible, when none has room. Two things change; the contract names them.

Here `allocator` is a Lesson 11 allocator on the course's GPU, `pretend` is Step 5's stand-in, and `HostCached` is the
usage that accepts cached memory that is not coherent ([Lesson 11, Step 5](lesson:11#step-5)).

```
pretend.notCoherent = true;          // memory type 0 is now reported without HOST_COHERENT
auto a = allocator.Allocate(100u, 16u, ~0u, MemoryUsage::HostCached);
                                     // a: offset 0, in a new block
auto b = allocator.Allocate(100u, 16u, ~0u, MemoryUsage::HostCached);
                                     // b: offset 128, the next atom; not 112
```

**The contract.** The alignment is what `MappedAlignment` (Step 9) gives for the chosen type's flags and the device's
atom. Every new block keeps those flags in `properties` (the header's `Block` has it), for Step 12's `IsCoherent`.

On the real memory, which is coherent, the same two allocations land at 0 and 112: the atom changes nothing there.

@details Need a reminder? Result, and ~0u
`Allocate` returns a `Result<Allocation>` (Lesson 10): an `Allocation` or an error. `if (a)` asks which, `*a` is the
`Allocation` and `a->offset` one of its members. `~0u` is a `uint32_t` with every bit set: as `typeBits`, every memory
type is allowed.
@end

@byhand
Q: In a second new allocator, again reported as not coherent: 100 bytes, then `Allocate(10u, 4u, ~0u, MemoryUsage::HostCached)`. Where does the second start? And without the atom rule?
A: 128: the larger of 4 and the atom, 64. Without the rule, 100, which is already a multiple of 4.
Q: A version that leaves the alignment as it was. What does the trace show, and which test sees it?
A: `b` at 112, sharing the atom of bytes 64 to 127 with `a`: Step 3's figure. No test sees it (Step 5).
Q: A version whose new blocks never keep their flags. Which test sees it, and when?
A: "The allocator says whether an allocation's memory is coherent", at Step 12: `IsCoherent` reads a `properties` of 0 and says false for a `HostVisible` allocation on this machine.

**Also required.** The new alignment is set before the first block is searched: the alignment decides which free range
fits (Lesson 11, Step 10). No test can see the order, so it is checked only by reading your code.

**Write** the two changes in `Allocate`.

@nudge
Which Vulkan call gives every memory type's property flags? Lesson 11's `Allocate` already makes it, later, where it
maps a new block. Can it move up, so that one call serves all three uses?

@nudge
The atom is one of the device's limits. Which accessor from Lesson 10, Step 28 gives you the device's properties?

@mine

@seen That is expected (Step 5); the flags the blocks keep are first read by Step 12.

## Step 12 · The allocator flushes and invalidates {think sim=12} `bool IsCoherent(const Allocation& allocation) const noexcept;   Result<void> Flush(const Allocation& allocation, VkDeviceSize offset = 0u, VkDeviceSize size = VK_WHOLE_SIZE) const;   Result<void> Invalidate(const Allocation& allocation, VkDeviceSize offset = 0u, VkDeviceSize size = VK_WHOLE_SIZE) const;`

Step 6's middle level: the question every flush asks first, then the flush itself. Lesson 11's `Allocation` carries its
block's `memory`, its `offset` in the block, its `size`, its `mapped` pointer (null if not mapped) and its `blockIndex`.
`HostVisible` asks for host-visible, coherent memory ([Lesson 11, Step 5](lesson:11#step-5)).

```
auto a = allocator.Allocate(300u, 16u, ~0u, MemoryUsage::HostVisible);
                                            // a: 300 bytes of coherent, mapped memory
bool coherent = allocator.IsCoherent(*a);   // true: its block kept HOST_COHERENT
Result<void> f = allocator.Flush(*a);       // success; calls.flushes 0: nothing to do
Result<void> g = allocator.Flush(*a, 0u, 301u);
                                            // InvalidArgument: one byte past the end
Result<void> h = allocator.Invalidate(*a, 301u);
                                            // InvalidArgument: it starts past the end
Result<void> i = allocator.Flush(Allocation{});
                                            // InvalidArgument: not this allocator's
bool none = allocator.IsCoherent(Allocation{});
                                            // false, for the same reason
```

**The contract.** `IsCoherent` is true only for this allocator's allocations in `HOST_COHERENT` memory. `Flush` and
`Invalidate` refuse (`InvalidArgument`) what is not theirs, not mapped or past the end; else one call, if a byte needs it.

The same calls on memory reported as not coherent (Step 5), where Vulkan is called:

```
pretend.notCoherent = true;
auto a = allocator.Allocate(100u, 16u, ~0u, MemoryUsage::HostCached);
                                            // a: offset 0
auto b = allocator.Allocate(100u, 16u, ~0u, MemoryUsage::HostCached);
                                            // b: offset 128 (Step 11)
bool coherent = allocator.IsCoherent(*b);   // false
Result<void> f = allocator.Flush(*b, 10u, 20u);
                                            // success; calls.flushes 1, with the range
                                            // offset 128, size 64: b's bytes 10 to 29 are
                                            // block bytes 138 to 157, widened
Result<void> w = allocator.Invalidate(*b);  // success; calls.invalidates 1, with the range
                                            // offset 128, size 128: all of b, block bytes
                                            // 128 to 227, widened to 128 to 255
Result<void> z = allocator.Flush(*b, 100u, 0u);
                                            // success; calls.flushes still 1: no byte
```

Further cases, on the first trace's `a`:

| Call | Result |
|---|---|
| `allocator.Flush(*a, 0u, 300u)` | success: it ends exactly at the end |
| `allocator.Flush(*a, 300u, 0u)` | success: no byte, at the end |
| `allocator.Invalidate(*a, 10u, 20u)` | success |
| `allocator.Invalidate(Allocation{})` | `InvalidArgument`, as the trace's `Flush` |
| `Flush`, `Invalidate` or `IsCoherent` of an allocation from a second allocator, whose `blockIndex` is 0 as `a`'s is | `InvalidArgument`, `InvalidArgument`, false: its memory is not this allocator's block 0's |

@byhand
Q: A version that takes an allocation as this allocator's when its block index is inside the list of blocks. The second allocator's allocation: what does `Flush` return?
A: Success. It is taken for one of this allocator's, and the flush goes to this allocator's block 0, at the other allocation's offset: someone else's bytes. In the trace's run of that version, `IsCoherent` (still right) calls it not coherent, so `Flush` even makes the Vulkan call, on the wrong block.
Q: A version that checks the range as one sum: is `offset + size` more than the allocation's size? `allocator.Flush(*a, 10u, 2^64 - 6)`?
A: Accepted: 10 plus 2^64 - 6 wraps to 4, which fits (Step 7). No test asks for such a size: checked only by reading your code.
Q: In the second trace, a version that hands `VK_WHOLE_SIZE` on to `MakeMappedRange` as it is. What range does `Invalidate(*b)` give Vulkan?
A: Offset 128, size `VK_WHOLE_SIZE`: to the end of the block, over every allocation after `b` (Step 6).
Q: A version that also flushes coherent memory. What changes in the first trace?
A: `calls.flushes` is 1, not 0. The result is still success: flushing coherent memory is allowed (the validation layer, on in the trace, objects to nothing), so no test sees it.

**Also required.** An allocation that is not mapped is `InvalidArgument`: on this machine every allocation is mapped,
so no test or trace reaches it. The Vulkan call goes under `FRG_CHECK` ([Lesson 10, Step 6](lesson:10#step-6)), which
returns a negative result as `VulkanCallFailed` and a validation error during the call as `ValidationFailed`.

**Write** `IsCoherent`, `Flush` and `Invalidate`.

@nudge
The block index alone cannot say whose an allocation is: the second allocator's is 0 too. What else does an
`Allocation` carry that its block also has? And what must be true before you may even look at `blocks_[index]`?

@nudge
A caller's offset 10 is inside the allocation. Where is it in the block? (Step 6's second table.)

@nudge
In what order do the remaining questions go: mapped, inside, nothing to do? Which of them needs the size worked out
from `VK_WHOLE_SIZE` first?

@nudge
`Flush` and `Invalidate` differ in one Vulkan call. How can one function of yours do both? Put it in an unnamed
namespace, `namespace { ... }`, so only this file sees it. The members are `const`, so the device it gets is a
`const Device&`.

@mine

@seen Seven: the allocator's coherence, and the flushes and invalidates of what it holds and what it does not.

## Step 13 · The buffer flushes and invalidates {quick sim=13} `Result<void> Flush(VkDeviceSize offset = 0u, VkDeviceSize size = VK_WHOLE_SIZE) const;   Result<void> Invalidate(VkDeviceSize offset = 0u, VkDeviceSize size = VK_WHOLE_SIZE) const;`

Step 6's top level: code that has a `Buffer` flushes it without seeing an `Allocation`. Lesson 15 gave the buffer the
members this needs: `allocator_` (null once moved from, [Lesson 15, Step 14](lesson:15#step-14)), `allocation_` and
`size_`. Here `buffer` is a 1000-byte `HostVisible` buffer, made with Lesson 15's `BufferBuilder`.

```
Result<void> f = buffer.Flush();             // success: the whole buffer
Result<void> g = buffer.Flush(1000u, 0u);    // success: no byte, at the end
Result<void> h = buffer.Flush(998u, 3u);     // InvalidArgument: one byte past the end
Result<void> i = buffer.Invalidate(1001u);   // InvalidArgument: it starts past the end
Buffer moved = std::move(buffer);            // buffer owns nothing now
Result<void> j = buffer.Flush();             // InvalidArgument: no memory to flush
Result<void> k = moved.Flush();              // success
```

**The contract.** Both refuse, as `InvalidArgument`, a buffer that owns no memory and a range past the buffer's end.
Otherwise they return what the allocator's call returns for the buffer's allocation, with `VK_WHOLE_SIZE` made a number.

Further cases:

| Call | Result |
|---|---|
| `buffer.Invalidate(997u, 3u)` | success: it ends exactly at the end |
| `buffer.Invalidate()` | success: the whole buffer |
| `buffer.Flush(3u, 5u)`, on memory reported as not coherent | Step 6's second table |

@byhand
Q: A version with no check for a missing allocator. `buffer.Flush()` on the moved-from buffer?
A: It follows a null pointer, and the test program crashes: the test is reported `CRASHED` with `SIGSEGV - Segmentation violation signal`, the test framework's name for an access violation (renders/mutations.out, "buffer: no allocator not refused").
Q: On a GPU where a 1000-byte buffer needs 1024 bytes of memory, a version that leaves the bounds to the allocator. `buffer.Flush(998u, 3u)`?
A: Accepted: the range is inside the 1024-byte allocation, though it runs past the buffer. On this machine the two sizes are equal (Lesson 15, Step 14), so no test or trace can see it; this answer is reasoned, not run.

**Also required.** `Invalidate` calls the allocator's `Invalidate`. That, and the contract's `VK_WHOLE_SIZE`, cannot be
seen on this machine: checked only by reading your code.

**Write** `Buffer::Flush` and `Buffer::Invalidate`.

@nudge
Two refusals come before the allocator is asked. Which, and against which size is the range checked?

@nudge
Does the allocator want the buffer's offset, or something else? (Step 6's second table.)

@mine

@seen All 10 pass.

# Run the tests

## Step 14 · Run the tests {quick}

```
cd frg
REM this lesson
TestEngine.bat 16
REM this lesson and every one before it
TestEngine.bat 16 upto
```

@tests
A range is widened to whole atoms | the offset rounded down, the end rounded up
A range at the end of the memory stops there | the rounded end cut back to the memory's end
Atoms of one byte change nothing | an atom of 1, or 0, rounds nothing
The alignment rule gives the atom to non-coherent memory only | the larger of the alignment and the atom, only there
The allocator says whether an allocation's memory is coherent | the block's memory type, `HOST_COHERENT`
The allocator flushes and invalidates only what it holds | the block's memory against the allocation's
Flush and Invalidate accept a buffer's own range, and refuse any other | the buffer's size: the offset first, then what is left
A buffer that owns no memory cannot be flushed | a null `allocator_` is `InvalidArgument`
The ranges MakeMappedRange builds pass the validation layer | the layer's two atom VUIDs, and the control it must report
What the CPU writes and flushes, the GPU reads | flush before the submit, invalidate after the wait

**Done when** all 10 pass, and `TestEngine.bat 16 upto` passes too. Six of them run on your GPU: without a Vulkan
device they are reported as skipped, so check the summary says 10 passing.

@box At work
A missing flush is a bug that passes on one GPU and fails on another. On coherent memory forgetting it costs nothing,
so it can ship unnoticed. It appears only on hardware with memory that is not coherent. There the specification no
longer guarantees the GPU sees the bytes: a flush "must be called in order to guarantee that writes to the memory object
from the host are made available" (Step 4). Then the GPU reads old or half-written data, sometimes, depending on what
the cache did (not run here: Step 5). Engines therefore call `Flush` after every write the GPU is to see and
`Invalidate` before every read of what it wrote, coherent or not. They let a coherent memory type make those calls
free, as `IsCoherent` does here. A review of upload code asks two questions of every mapped write: where is
it flushed, and is the flush before the submit?
@end

# Going deeper

@details Why Allocate does not round the size up to an atom
It could: then each allocation would also end on an atom. It is not needed for the rule of Step 3, because the next
allocation starts on an atom whatever the size of this one. So the bytes between this allocation's end and the next
atom are padding that no one else owns. Rounding the size as well would only make the
padding part of the allocation, and change what `Allocation::size` reports.
@end

@details What changes on a GPU with non-coherent memory
`Allocate` raises alignments in that memory, so slightly more of each block goes to padding. `Flush` and `Invalidate`
reach Vulkan, and their cost is the cache work, which is expected to grow with the range (not measured here: this
machine has no such memory). So flush what was written, not the whole buffer, when only part of it changed.
`HostVisible` asks only for coherent memory (Lesson 11, Step 5). So this matters first in `HostCached`, whose second
choice is cached memory that is not coherent, and in `DeviceLocal`, whose last choice is any memory type at all.
@end

# Where this shows up next

- [Lesson 26](lesson:26) brings barriers, the GPU's half of Step 4, with images and their layouts.
- [Lesson 68](lesson:68) is barriers in full: stages, access masks, and what each one orders.
