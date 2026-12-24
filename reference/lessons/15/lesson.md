lesson: 15
title: Buffers and staging
emoji: 📦
kind: Engine
time: about four hours, in two or three sittings: the warm-up and Steps 1 to 13 (the routes in, fences, pools), then Steps 14 to 20 (buffers on the GPU, submitting, staging, a buffer in one call). Step 13 is a good place to stop.
shape: 4

# Warm-up

One fixit from Lesson 11, about fifteen minutes. It is a colleague's free list whose own tests all pass: before you
write a test, read their `Take` and say which it does first, check the size or align the start.

@fixit 11b

# Before you start

@outcome
The first work your framework gives the GPU: buffers with Lesson 11's memory bound to them, filled through a mapping
or copied in from a staging buffer. Around them, what makes the GPU work at all (command pools and buffers, a queue, a
fence, `ImmediateSubmit`), names for the validation layer's reports, and `HostBuffer`, a filled buffer in one call.

**Time:** about four hours, in two or three sittings. First the warm-up and Steps 1 to 13 (the routes in, fences,
pools), then Steps 14 to 20 (buffers on the GPU, submitting, staging, a buffer in one call). Step 13 is a good
place to stop.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two kinds of memory, and the way into each {background}

**What it is for.** A model's corners, a shader's numbers: the GPU reads them from a buffer. Lesson 11, Step 1 taught
the word. A *buffer* is a Vulkan object that stands for a run of bytes the GPU will use, how many and what for, with
no memory of its own. Its bytes are device memory bound to it. This lesson makes buffers and fills them.

**Where it sits.** How bytes get in depends on the memory behind the buffer. Lesson 11, Step 5 named the two kinds.
*Host-visible* memory can be mapped, so the CPU has a pointer to it. *Device-local* memory is what the GPU reads
fastest, and on many GPUs the CPU cannot see it.

@figure routes

Memory the CPU cannot see is written by the GPU: the bytes go first into a
{{staging buffer|staging-buffer|staging buffer,staging buffers|A temporary host-visible buffer the CPU fills, so that the GPU can copy the bytes on into memory the CPU cannot see.}},
a temporary host-visible buffer the CPU fills, and the GPU copies them across with `vkCmdCopyBuffer`. A copy may only
write into a buffer made with `VK_BUFFER_USAGE_TRANSFER_DST_BIT` (`VUID-vkCmdCopyBuffer-dstBuffer-00120`), so such
memory in a buffer made without it has no way in, though the buffer is created without complaint.

**One buffer, by numbers.** 256 bytes to put into a 1024-byte buffer:

| The buffer's memory | Can the CPU see it? | How the 256 bytes get in |
|---|---|---|
| host-visible | yes | one `memcpy` of 256 bytes, through the mapping |
| device-local, on a graphics card | often not | `memcpy` into a 256-byte staging buffer, then the GPU copies 256 bytes across |
| device-local, on the course's machine | yes: its one memory type has every property ([Lesson 10, Step 33](lesson:10#step-33)) | one `memcpy` |

So code asks the buffer whether it can be written directly, never the memory it asked for (no hardware GPU was
measured here).

## Step 2 · Deciding before doing {background}

Which route a write takes, if any, is a decision over a few numbers and two yes-or-no facts, so it is a function of
its own, `ChooseUploadPath`, tested without a GPU. Most of the mistakes are at the edges. In a 256-byte buffer:

| The write | Allowed? | Why |
|---|---|---|
| 200 bytes at offset 100 | no | it would end at 300, past the end, in whatever the allocator put next: another buffer, silently |
| `2^64 - 9` bytes at offset 16 | no | the end, `16 + (2^64 - 9)`, wraps round past the largest 64-bit number to 7, which looks small |
| 256 bytes at offset 0 | yes | it ends exactly at the end |
| 0 bytes at offset 0 | yes | nothing to write: no work at all, whatever the memory |
| 0 bytes at offset 256 | yes | an offset exactly at the end, with room for 0 bytes |

The second row is why the check is two comparisons and never a sum: the offset against the size, then the count
against what is left after the offset (256 - 16 = 240). Lesson 11, Step 10 met the same wrap in `Take`.

## Step 3 · A buffer and its memory, one object {background}

[Lesson 11, Step 1](lesson:11#step-1) made a buffer by hand, in four calls in the order Vulkan fixes: create it, ask
what memory it needs, allocate that, bind the two. Its *memory requirements* are a size, an alignment and the memory
types that will do. Lesson 11's allocator now does the allocating. On the course's machine, for 1000 bytes that a
copy reads:

| You call | What exists afterwards |
|---|---|
| `vkCreateBuffer`, 1000 bytes, `TRANSFER_SRC` usage | a buffer with no bytes behind it |
| `vkGetBufferMemoryRequirements` | 1000 bytes, at a multiple of 64, of memory type 0 (`memoryTypeBits` `0x1`) |
| `allocator.Allocate(1000, 64, 0x1, ...)` | an `Allocation`: a block's memory, an offset in it, and the mapped pointer |
| `vkBindBufferMemory` at the allocation's offset | the buffer's bytes are that range of the block |

A buffer with no memory bound is unusable, and memory given back while a buffer still uses it is a use-after-free. So
FRG keeps the two in one object, `Buffer`, that owns both and gives both back: the buffer first, then the range,
because memory must outlive whatever is bound to it.

A `Buffer` moves as the `UniqueHandle` inside it does (Lesson 01): the source is left owning nothing.

@figure moves

## Step 4 · Making the GPU do something {background}

**What it is for.** Until now nothing in your framework has asked the GPU to do any work (`shadertool`, which ran the
shader lessons, did its own submitting). A copy is work: the GPU carries it out. Four new things, one at a time.

@figure submit

A {{command buffer|command-buffer|command buffer,command buffers|A list of commands written down for the GPU; recording one runs nothing, and a queue runs it later.}}
is a list of commands written down for the GPU. Recording `vkCmdCopyBuffer` into one runs nothing: it adds a line to
the list. You *begin* a command buffer, record into it, and *end* it.

Command buffers come from a {{command pool|command-pool|command pool,command pools|What command buffers are allocated from: made for one queue family, and used by one thread.}},
made for one queue family ([Lesson 06, Step 2](lesson:6#step-2): a group of a GPU's queues that do the same kinds of
work). A command buffer is one of two kinds, fixed when it is allocated: a *primary* is handed to a queue; a
*secondary* cannot be, and runs only from inside a primary, through `vkCmdExecuteCommands`.

A {{queue|queue|queue,queues|Where the GPU takes submitted command buffers from and runs them, in order of submission.}}
runs command buffers. *Submitting* hands one over, and may name a fence for the GPU to signal when the work is done.

A {{fence|fence|fence,fences|A flag the GPU sets when a submission has finished, which the CPU can wait on.}} is a
flag the GPU sets when a submission has finished. The CPU can wait on it, ask without waiting, or lower it again (*reset*
it) for the next use.

`ImmediateSubmit` does it all in one call, for work done once, an upload at load time say, and waits until the GPU
has finished. In a frame loop that wait would make the CPU and the GPU take turns: [Lesson 37](lesson:37) measures how
long the CPU waits with one, two and three frames in flight.

## Step 5 · Waiting has three answers {background}

`vkWaitForFences` waits up to a timeout, in nanoseconds. A frame loop often asks with a short one: is it done yet?
Its answers are not all failures. `VK_TIMEOUT` is a positive `VkResult` ([Lesson 10, Step 5](lesson:10#step-5):
negative results are failures):

| `vkWaitForFences` returns | What it means | `Fence::Wait` returns | Logged? |
|---|---|---|---|
| `VK_SUCCESS` | the fence is signalled | success | no |
| `VK_TIMEOUT` | not yet | `ErrorCode::Timeout` | no: a loop that asks often would fill the log with "errors" that are not |
| `VK_ERROR_DEVICE_LOST` | the GPU stopped working; nothing more will | `ErrorCode::DeviceLostDuringWait` | yes, at once |
| any other failure (out of memory) | the wait itself failed | `ErrorCode::VulkanCallFailed` | yes |

## Step 6 · How long a staging buffer lives {background}

`StageUpload` makes the staging buffer, writes your bytes into it, and records the copy into a command buffer you are
recording. The copy runs later, when that command buffer is submitted and executes:

@figure staging

So `StageUpload` returns the staging buffer. Destroyed at the end of `StageUpload`, its memory would go back to the
allocator before the GPU had read it, and the copy would read memory that might already belong to something else.
Returning it makes keeping it alive the caller's visible job: keep it until the fence of the submission has signalled.

## Step 7 · Names {background}

A validation message, or a capture in RenderDoc (a free tool that records a frame's GPU work for you to inspect),
identifies objects by handle: `VkBuffer 0x20000000002` says nothing about
which buffer. Vulkan's `VK_EXT_debug_utils` extension, which FRG's instance enables whenever it validates
([Lesson 10, Step 9](lesson:10#step-9)), lets a program give any object a name with `vkSetDebugUtilsObjectNameEXT`,
and from then on the layer can name it too.

Each report lists the objects it is about (the callback's `pObjects`, each with its `pObjectName`), whatever its text
says. A raw-Vulkan program names a buffer `named-probe`, made without `TRANSFER_DST` usage, then fills it. It prints the
layer's version, the message, then each listed object with its name (type 9 is a buffer, type 6 the command buffer):

@terminal renders/names2.out 1-10

This text names the buffer, so the name stands beside its handle. A fill at an offset that is not a multiple of 4 gets
a message whose text names no object. The buffer and its name are still in the list (the same program, its fourth
case):

@terminal renders/names2.out 41-46

FRG's messenger ([Lesson 10, Step 24](lesson:10#step-24)) logs the text only, so a name reaches FRG's log only when
the text names the object. The naming test reads the list. `Device::SetObjectName` names every kind of object; a name is
a convenience, never a reason to stop, so it never fails.

# Part 2 · Where the code goes

## Step 8 · Four files {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Resources/Buffer.cpp` (new) | the decision, the create info, the builder, `Buffer`, `StageUpload`, `HostBuffer` | 9, 10, 14, 15, 17, 18, 19 |
| `frg/src/Devices/Device.cpp` (yours, from Lesson 06) | `Device::SetObjectName` and `Queue::Submit`, added | 11, 16 |
| `frg/src/Sync/Sync.cpp` (new) | `Fence` and `FenceBuilder` | 12 |
| `frg/src/Commands/Command.cpp` (new) | `CommandPool` and `ImmediateSubmit` | 13, 16 |

Each file's definitions go inside its module's namespace: `namespace FRG::Resources { ... }` in `Buffer.cpp`,
`FRG::Devices` in `Device.cpp`, `FRG::Sync` in `Sync.cpp`, `FRG::Commands` in `Command.cpp`, with a
`using namespace` line above it for each other module the file uses (`frg/src/README.md`). `Sync.hpp` and
`Command.hpp` also declare what Lessons 36 and 59 write. `Commands/Recording.hpp` is given whole.

Run `TestEngine.bat 15` before writing anything. Every test waits, each for the first function it needs, and the list
of functions to write comes after the results:

@terminal sim/step-0.txt 4-7

@terminal sim/step-0.txt 61-61

The list begins like this; on your screen it goes on, file by file, to all 42 functions:

@terminal sim/step-0.txt 64-69

Fifteen of the 27 tests run on your GPU, and twelve of those fail on any validation-layer error; without a Vulkan
device they are reported as skipped, never as passed. Every GPU trace here ran on Windows 11, on Mesa's lavapipe (a
software GPU, `llvmpipe (LLVM 21.1.7, 256 bits)`, Vulkan 1.4.318) with validation layer 1.4.357; no hardware GPU was
tried. From Step 11 on, the traces have `device`, a `Device`; `allocator`, Lesson 11's `MemoryAllocator`; and `pool`, a
`CommandPool` on the graphics queue's family (Step 13). They run as an app does, under FRG's own messenger, which lets a
call the layer reports go on. The tests add a messenger that stops such a call in the layer (Step 16's Deeper box);
where that changes a result, the page gives both.

# Part 3 · Build it

## Step 9 · Choosing the route in {think sim=9} `UploadPath ChooseUploadPath(const UploadQuery& query) noexcept;`

Step 2's decision, as a function. `UploadQuery` holds the facts: whether the buffer's memory is host visible, the
buffer's size, the write's byte count and offset, and whether the buffer has `TRANSFER_DST` usage (`canTransfer`).
The answer is an `UploadPath`: `Direct`, `Staging` or `Rejected`.

```
UploadQuery q{.hostVisible = false, .bufferSize = 1024u, .byteCount = 256u, .offset = 0u, .canTransfer = true};
UploadPath p = ChooseUploadPath(q);   // Staging: the CPU cannot see the memory, and a copy can reach it
q.hostVisible = true;
p = ChooseUploadPath(q);              // Direct: the CPU writes it through the mapping
q.offset = 900u;
p = ChooseUploadPath(q);              // Rejected: 256 bytes from 900 would end at 1156, past 1024
```

**The contract.** A write that does not fit is `Rejected`, whatever else is true. Otherwise 0 bytes or host-visible
memory is `Direct`; device-local memory is `Staging` with `canTransfer` and `Rejected` without.

Further cases, the tests' own:

| `hostVisible` | `bufferSize` | `byteCount` | `offset` | `canTransfer` | Answer |
|---|---|---|---|---|---|
| true | 256 | 512 | 0 | true | `Rejected` |
| true | 256 | 200 | 100 | true | `Rejected` |
| true | 256 | 156 | 100 | true | `Direct`: it ends exactly at 256 |
| true | 256 | `2^64 - 9` | 16 | true | `Rejected` |
| true | 256 | 256 | 0 | true | `Direct` |
| false | 256 | 256 | 0 | true | `Staging` |
| false | 1024 | 256 | 0 | false | `Rejected`: no way in |
| true | 1024 | 256 | 0 | false | `Direct`: the CPU writes it, no copy needed |
| false | 1024 | 0 | 0 | true | `Direct`: nothing to copy |
| true | 256 | 0 | 300 | true | `Rejected`: past the end, even with nothing to write |
| true | 256 | 0 | 256 | true | `Direct` |

@byhand
Q: A version checks the end as a sum, `offset + byteCount > bufferSize`. Which row of the table does it get wrong, and what does it answer?
A: The fourth, `Direct` where it should be `Rejected`: Step 2's wrap round to 7.
Q: A version asks about host-visible memory before it asks whether the write fits. Which rows does it get wrong?
A: The first, second, fourth and tenth: every host-visible write that does not fit becomes `Direct`. The tests of the bounds use host-visible memory to catch exactly that.
Q: A version answers 0 bytes with `Direct` before it checks the bounds. Which row does it get wrong?
A: The tenth: 0 bytes at offset 300 of a 256-byte buffer becomes `Direct`. An offset past the end is the caller's mistake even with nothing to write.
Q: A version compares the count with what is left using `>=` instead of `>`. Which rows change?
A: The third, fifth, sixth and last: every write that ends exactly at the end becomes `Rejected`. Refusing an exact fit would make every buffer one byte larger than it needs to be.
Q: 0 bytes into device-local memory with no `TRANSFER_DST` usage. What is the answer?
A: `Direct`: there is nothing to copy, so no way in is needed.

**Write** `ChooseUploadPath`, in `Buffer.cpp`.

@details Need a reminder? Naming the members as you fill them
`UploadQuery q{.hostVisible = false, .bufferSize = 1024u, ...}` is a *designated initialiser* (C++20): each member
named, in the order the struct declares them. A member left out takes its default from the struct.
@end

@nudge
Which question has to come first, so that no later answer can let a write past the end through?

@nudge
Step 2 gave the two comparisons. In what order must they come, so that the second never wraps?

@nudge
After the bounds, which matters more for 0 bytes: the memory, or the usage?

@mine

@seen Eight pass: every test of the decision. None of them needed a GPU.

## Step 10 · The create info, and the builder {quick sim=10} `VkBufferCreateInfo MakeBufferCreateInfo(const BufferDesc& desc) noexcept;   BufferBuilder& SetSize(VkDeviceSize bytes);   BufferBuilder& AddUsage(VkBufferUsageFlags usage);   BufferBuilder& SetMemory(GpuMemory::MemoryUsage memory);   BufferBuilder& SetDebugName(std::string name);   BufferBuilder& AddFlags(VkBufferCreateFlags flags);   BufferBuilder& AddQueueFamily(uint32_t index);   BufferBuilder& AddExtensionStruct(void* structure);`

A `BufferDesc` describes a buffer; the `BufferBuilder` fills one setter by setter, as Lesson 05's `InstanceBuilder`
did ([Lesson 05, Step 19](lesson:5#step-19)). Two requests only a bug can make, a size of 0
(`VUID-VkBufferCreateInfo-size-00912`) and a family named twice, are reported with `AssertionFailed`
([Lesson 05, Step 18](lesson:5#step-18)). It calls the assert handler, which stops the program by default; the handler
`SetAssertHandler` installs here, a lambda (Lesson 05, Step 17's reminder), counts and returns:

```
int assertions = 0;
SetAssertHandler([&assertions](const AssertionInfo&) { ++assertions; });   // count each one, and carry on
BufferBuilder builder;
builder.SetSize(65536u);                                 // size 65536
builder.AddUsage(VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);     // usage VERTEX_BUFFER
builder.AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT);      // usage VERTEX_BUFFER | TRANSFER_DST
builder.SetSize(0u);                                     // assertions 1. size still 65536
builder.AddQueueFamily(0u);                              // queueFamilies {0}
builder.AddQueueFamily(0u);                              // assertions 2. still {0}
builder.AddQueueFamily(2u);                              // queueFamilies {0, 2}
SetAssertHandler(nullptr);                               // the default handler again
```

`MakeBufferCreateInfo` makes the `VkBufferCreateInfo` that `vkCreateBuffer` takes. Its one decision is who shares the
buffer: one queue family at a time, `VK_SHARING_MODE_EXCLUSIVE`, the faster case; or several, `CONCURRENT`, with the list.

```
VkBufferOpaqueCaptureAddressCreateInfo capture{};    // a structure of yours, to chain
capture.sType = VK_STRUCTURE_TYPE_BUFFER_OPAQUE_CAPTURE_ADDRESS_CREATE_INFO;
BufferDesc wanted;
wanted.size = 256u;
wanted.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
wanted.extensionStructs = {&capture};
VkBufferCreateInfo one = MakeBufferCreateInfo(wanted); // size 256, usage STORAGE_BUFFER, pNext &capture,
                                                       // EXCLUSIVE, queueFamilyIndexCount 0, pQueueFamilyIndices null
wanted.queueFamilies = {3u};
VkBufferCreateInfo alone = MakeBufferCreateInfo(wanted); // one family is no sharing: EXCLUSIVE, count 0, null
wanted.queueFamilies = {0u, 3u};
VkBufferCreateInfo two = MakeBufferCreateInfo(wanted);  // CONCURRENT, count 2,
                                                        // pQueueFamilyIndices == wanted.queueFamilies.data()
```

**The contract.** Each setter stores into the description, usage and flags ORed in; a size of 0 or a repeated family
is one assertion, with nothing stored. The create info is the description, structures chained into `pNext`, and
`CONCURRENT` only for two or more families.

Lesson 06's [[helpers]] ([Step 14](lesson:6#step-14)) do the chain: `AppendExtensionStruct(list, s)` adds a structure to a
list; `LinkExtensionStructs(list)` links it in order and returns the first structure, or null for an empty list.

@byhand
Q: A version stores the usage with `=` instead of ORing it in. What is the usage after the trace's second `AddUsage`?
A: `TRANSFER_DST` alone. A vertex buffer that is also a copy's destination needs both bits.
Q: A version chooses `CONCURRENT` for one family or more. What does `alone` hold?
A: `CONCURRENT`, count 1. Vulkan rejects `CONCURRENT` with fewer than two families unless the device enabled the `maintenance11` feature (`VUID-VkBufferCreateInfo-sharingMode-00914`, as the 1.4.357 registry words it).
Q: `two` points into `wanted`'s own list. What must therefore be true of `wanted` while `two` is used?
A: It must still exist: `two.pQueueFamilyIndices` is `wanted.queueFamilies.data()`, and the header warns of it.
Q: `AddFlags(VK_BUFFER_CREATE_PROTECTED_BIT)` then `AddFlags(VK_BUFFER_CREATE_DEVICE_ADDRESS_CAPTURE_REPLAY_BIT)`. What are the flags?
A: Both bits: flags are ORed in, as usage is.

**Also required.** The messages: `"bytes > 0"`, `"a buffer of 0 bytes"`; `"unique queue family"`,
`"queue family 0 named twice"` (the family's number). The test counts the assertions, so the words are checked only by
reading your code.

**Write** `MakeBufferCreateInfo` and the seven setters, in `Buffer.cpp`.

@details Need a reminder? Empty braces
`T x{};` makes a struct with every member zero, or null for a pointer, as `capture{}` in the trace does.
@end

@nudge
Which member of the create info does Lesson 06's `LinkExtensionStructs` fill?

@nudge
For a repeated family, how do you ask a `std::vector` whether it already holds a number?

@mine

@seen Three more: the builder's fields, the create info, and the sharing mode.

## Step 11 · Naming an object {quick sim=11} `void Device::SetObjectName(VkObjectType type, uint64_t handle, std::string_view name) const noexcept;`

Step 7's names: the caller gives the object's type, its handle as a 64-bit number, and the name. `buffer` is a 64-byte
buffer (Steps 14 and 15 write `Buffer`); "reports about it" means the layer's next report about it:

```
uint64_t number = reinterpret_cast<uint64_t>(buffer.Handle());   // the buffer's handle, as a number
device.SetObjectName(VK_OBJECT_TYPE_BUFFER, number, "vertices");   // reports about it: "vertices"
device.SetObjectName(VK_OBJECT_TYPE_BUFFER, number, "");           // nothing happens: still "vertices"
device.SetObjectName(VK_OBJECT_TYPE_BUFFER, 0u, "nothing");        // nothing happens: no report
```

**The contract.** An empty name or a null handle does nothing. Otherwise the object is named through
`vkSetDebugUtilsObjectNameEXT`; when the device has no such function, nothing happens.

@byhand
Q: A version passes the empty name on to Vulkan. What do reports about the buffer say after the trace's third line?
A: No name. An empty name removes "any previously set name" (the specification's words, Vulkan-Docs 1.4.357).
Q: A version passes the null handle on. What happens on the fourth line?
A: Layer 1.4.357 reports `VUID-vkSetDebugUtilsObjectNameEXT-pNameInfo-02588`: a null handle is not an object. In an app, FRG's messenger lets the call go on. The layer also reports `VUID-VkDebugUtilsObjectNameInfoEXT-objectType-02590`. On the course's machine the program is then killed for touching memory it may not (an access violation, exception code `0xC0000005`). In the tests the layer stops the call, nothing crashes, and the naming test fails: "it reported 5" (renders/messengers.out, renders/mutations.out).
Q: Vulkan reads the name up to a zero byte. Does a `std::string_view` end in one?
A: Not necessarily: it is a pointer and a length, and may point into the middle of another string. Every name the tests pass happens to end in one, so this is checked only by reading your code.

**Also required.** A null function pointer means return: calling it would crash. Every test runs with validation on, so
the lookup never gives null here: checked only by reading it.

**Write** `Device::SetObjectName`, in your `Device.cpp`.

@details Need a reminder? reinterpret_cast
`reinterpret_cast<uint64_t>(p)` reads a pointer's bits as a number. On a 64-bit system a `VkBuffer` is a pointer, and
`static_cast` will not turn a pointer into a number.
@end

@nudge
Which two inputs mean there is nothing to name?

@nudge
The loader does not export extension functions to link against. Which call, given the device's `Handle()`
([Lesson 10, Step 28](lesson:10#step-28)), finds one by name, and which `PFN_` type do you cast what it returns to?

@nudge
A `std::string` made from the `string_view`: what does its `c_str()` end in?

@mine

@seen The fence and pool code of Steps 12 and 13 calls it, so their tests need it written; the test that reads a name back, and calls it with a null handle and an empty name, passes at Step 15, when buffers exist.

## Step 12 · Fences {think sim=12} `static Core::Result<Fence> Create(const Devices::Device& device, const FenceDesc& desc = {});   VkFence Handle() const noexcept;   Result<void> Wait(uint64_t timeoutNanoseconds = UINT64_MAX) const;   Result<void> Reset() const;   bool IsSignalled() const noexcept;   FenceBuilder& SetSignalled(bool signalled);   FenceBuilder& AddExtensionStruct(void* structure);   FenceBuilder& SetDebugName(std::string name);   Core::Result<Fence> Build(const Devices::Device& device) const;`

A `Fence` owns one `VkFence` (Step 4) in a `UniqueHandle` (Lesson 01), and keeps the `VkDevice` beside it for `Wait`
and `Reset`: the deleter's copy is private to `UniqueHandle`. `FenceBuilder` fills a `FenceDesc`. A frame loop needs a
fence made signalled, so its first wait does not block for ever; a one-off submission's starts unsignalled.

```
Fence fence = Fence::Create(device).Value();           // made unsignalled: nothing will signal it
bool now = fence.IsSignalled();                        // false
Result<void> waited = fence.Wait(0u);                  // Timeout, at once; nothing logged
Fence ready = FenceBuilder().SetSignalled(true).Build(device).Value();   // signalled from the start
bool at = ready.IsSignalled();                         // true
Result<void> w = ready.Wait(1'000'000'000ull);         // success, at once
Result<void> reset = ready.Reset();                    // success
bool after = ready.IsSignalled();                      // false: lowered again
```

`Value()` takes the fence out of the `Result` ([Lesson 10, Step 13](lesson:10#step-13)).

**The contract.** `Create` makes the fence, signalled exactly when the description asks, and names it (Step 11).
`Wait` answers as Step 5's table says, `Reset` lowers the fence, `IsSignalled` asks without waiting.

@byhand
Q: A version treats `VK_TIMEOUT` like any other failure. What does `fence.Wait(0u)` give, and what is logged?
A: `VulkanCallFailed`, and one Error line in the log: "not yet" reported as a failure. The timeout test fails.
Q: A version never sets `VK_FENCE_CREATE_SIGNALED_BIT`. What do `at` and `w` hold?
A: `false`, and a `Timeout`, after waiting the whole second.
Q: `FenceBuilder().SetDebugName("frame fence")`. What is the description's name?
A: `"frame fence"`. `AddExtensionStruct` likewise appends: the test passes a `VkExportFenceCreateInfo` and finds it first in the list.

**Also required.**

- `Sync.cpp` is new: `FRG_LOG_CATEGORY_FILE(Sync)` at its top ([Lesson 05, Step 5](lesson:5#step-5)), and the
  deleter, which calls `vkDestroyFence` only with both a device and a handle (`VUID-vkDestroyFence-device-parameter`).
- A failed `vkCreateFence` is logged once at Error and returned as `VulkanCallFailed`, naming the call and its result:
  each failure logged once, where it is found (Lesson 10). No test makes it fail, or loses a device.
- Your structures go in `pNext`; `IsSignalled` is `vkGetFenceStatus` answering `VK_SUCCESS`; `Build` is `Create`.
- `Reset` is `vkResetFences` under `FRG_CHECK` ([Lesson 10, Step 6](lesson:10#step-6): a negative result returns
  `VulkanCallFailed`, a validation error during the call `ValidationFailed`).

**Write** `Fence` and `FenceBuilder`, in the new `Sync.cpp`. Fill the create info in place: [Lesson 59](lesson:59)
[[moves]] it into `MakeFenceCreateInfo`, with tests of its own.

@nudge
Which `VkFenceCreateInfo` member decides the starting state, and with which bit?

@nudge
`vkWaitForFences` takes a list of fences. How many, and does "wait for all" matter for one?

@nudge
Step 5's table has four rows. How many `if`s does that take, and which row needs none?

@mine

@seen Three more: a fence that starts as asked, a timeout that is not an error, and the builder.

## Step 13 · Command pools {quick sim=13} `static Core::Result<CommandPool> Create(const Devices::Device& device, const CommandPoolDesc& desc);   VkCommandPool Handle() const noexcept;   Result<VkCommandBuffer> AllocatePrimary();   Result<std::vector<VkCommandBuffer>> AllocatePrimary(uint32_t count);   Result<std::vector<VkCommandBuffer>> AllocateSecondary(uint32_t count);   Result<void> Reset(VkCommandPoolResetFlags flags = 0u);`

A `CommandPool` owns one `VkCommandPool` (Step 4), made from a `CommandPoolDesc`. A command buffer may only be
submitted to a queue of its pool's family, so the tests make theirs on the graphics queue's family.

```
CommandPoolDesc desc;
desc.queueFamily = device.GraphicsQueue().FamilyIndex();         // 0 on this machine
CommandPool commands = CommandPool::Create(device, desc).Value();   // commands.Handle(): a pool, not null
VkCommandBuffer one = commands.AllocatePrimary().Value();             // one primary
std::vector<VkCommandBuffer> three = commands.AllocatePrimary(3u).Value();   // three more primaries
std::vector<VkCommandBuffer> two = commands.AllocateSecondary(2u).Value();   // two secondaries
                                                                    // six handles, none null, no two the same
Result<void> reset = commands.Reset();     // success
```

**The contract.** `Create` makes the pool for the description's family, flags and structures, names it, and keeps the
`Device`'s address. Each `Allocate` hands out as many new command buffers as asked, at its level; `Reset` resets them all.

The three `Allocate`s differ only in the level (`VK_COMMAND_BUFFER_LEVEL_PRIMARY` or `_SECONDARY`) and the count,
which go, with the pool, in a `VkCommandBufferAllocateInfo` for `vkAllocateCommandBuffers`.

@byhand
Q: A version allocates `AllocateSecondary`'s buffers at the primary level. The test records a fill into one and runs it from a primary with `vkCmdExecuteCommands`. What happens?
A: The layer reports `VUID-vkCmdExecuteCommands-pCommandBuffers-00088`: only secondaries may be executed. The level cannot be changed after allocation.

**Also required.**

- `Command.cpp` is new, with `FRG_LOG_CATEGORY_FILE(Command)` and a deleter, as `Sync.cpp`; a failed
  `vkCreateCommandPool` is handled as the fence's create.
- The `Device`'s address is kept because allocating needs its handle later. Allocating and `vkResetCommandPool` run
  under `FRG_CHECK`.
- The graphics family here is 0, what an unset family would be: leaving it out goes unseen (renders/mutations.out).

**Write** `CommandPool`, in the new `Command.cpp`. [Lesson 59](lesson:59) [[moves]] its create info into a function
of its own.

@nudge
Three functions, one difference in level and count. What could all three call?

@nudge
`AllocatePrimary()` returns one handle, not a vector. Where does it get it from?

@mine

@seen One more: the pool reports its handle. The other pool tests record real work, which needs a buffer and a submission. A good place to stop.

## Step 14 · A buffer: made, destroyed, moved {think sim=14} `static Core::Result<Buffer> Create(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator, const BufferDesc& desc);   ~Buffer();   Buffer(Buffer&& other) noexcept;   Buffer& operator=(Buffer&& other) noexcept;   Core::Result<Buffer> BufferBuilder::Build(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator) const;`

Step 3's four calls, inside `Buffer::Create`, and the object that owns the result. `allocator.Stats()` (Lesson 11,
Step 13) counts the live allocations and the bytes in use.

```
BufferDesc vertices;
vertices.size = 1000u;
vertices.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
vertices.memory = MemoryUsage::HostVisible;
vertices.debugName = "vertices";
Result<Buffer> made = Buffer::Create(device, allocator, vertices);
    // a VkBuffer, with 1000 bytes of the allocator's memory bound to it   live allocations 1
    // the log, at Debug: Buffer 'vertices': 1000 bytes, host visible, mapped
{
    Buffer first = std::move(made).Value();      // first owns the buffer and its range
    Buffer second = std::move(first);            // second owns them. first: no handle, no allocator
}                                  // second gives both back; first gives nothing   live allocations 0, bytes used 0
```

From here on, `MakeBuffer(size, usage, memory)` is `BufferBuilder` with that size, usage and memory, then `Build` and
`Value()`, as the tests' helper of the same name; the usage is `TRANSFER_SRC` and the memory host visible unless given.

```
Buffer target = MakeBuffer(512u);        // live allocations 1
Buffer source = MakeBuffer(256u);        // live allocations 2
target = std::move(source);              // target's old buffer and its 512 bytes given back now   live 1
                                         // target: source's buffer, Size() 256.  source: nothing
Buffer& alias = target;                  // a second name for target
target = std::move(alias);               // nothing changes: Size() 256, live allocations 1
```

**The contract.** `Create` makes the buffer, binds memory from the allocator at the allocation's offset, names it and
logs one Debug line; the destructor gives both back in Step 3's order. A move empties the source; assignment frees the
target's own first, and changes nothing when a buffer is assigned to itself.

The Debug line is what was asked for, then whether it came back mapped, since the two can differ (Step 1): `mapped`
or `not mapped`, the memory in words (`device local`, `host visible`, `host cached`).

@byhand
Q: A version's move constructor copies the members and leaves the source as it was. In the first trace, what does the allocator report once both are gone?
A: A number of bytes in use close to 2^64. The range is given back more often than it was taken, so the count goes below zero and wraps round. The validation layer reports nothing: to Vulkan the block is still one allocation.
Q: A version's move assignment does not give back what the target held. After `target = std::move(source)`, how many live allocations?
A: 2: the 512-byte range leaks. The old `VkBuffer` is still destroyed, by `UniqueHandle`'s move assignment (Lesson 01, Step 10), but its memory is not.
Q: A version with no same-object check, on the last line. What does `target` hold afterwards?
A: Nothing: it gave back its own buffer and range, then, as the source, emptied itself. `Size()` 0, 0 live allocations.
Q: Binding at offset 0 instead of the allocation's offset. What goes wrong when two buffers share a block?
A: The buffer is bound to the wrong bytes: the block's first ones, which another buffer may own. Six of the 27 tests fail (renders/mutations.out).

**Also required.**

- The `Buffer` owns the handle as soon as `vkCreateBuffer` returns it, so every early `return` cleans up.
- It keeps the device's handle, the usage and the size asked for. The requirement's size may be larger; here they are
  equal, so keeping it instead goes unseen (renders/mutations.out): checked only by reading it.
- A failed `vkCreateBuffer` or `vkBindBufferMemory` is logged and returned as `VulkanCallFailed` by hand, since
  `FRG_CHECK` would return before `Create` could log.
- A failed `Allocate` has logged itself (Lesson 11, Step 14). Add a frame with `Context`
  ([Lesson 10, Step 15](lesson:10#step-15)), and log nothing (renders/logonce.out: one Error record each).
- The create info is `MakeBufferCreateInfo`'s; `Build` is `Create`. `Buffer.cpp` gets `FRG_LOG_CATEGORY_FILE(Buffer)`
  and a deleter, as `Sync.cpp`.
- No test sees the destructor's order, the Debug line or the failures: checked only by reading them.

**Write** `Buffer::Create`, the destructor, the two moves and `BufferBuilder::Build`, in `Buffer.cpp`.

@details Need a reminder? Taking a value out of a Result, and the error
`Result<T>` ([Lesson 10](lesson:10)): `if (!r)` asks whether it failed; `r.GetError()` is the error; `*r` and `r->`
reach the value; `std::move(r).Value()` moves it out. A function returning `Result<T>` may `return` an `Error` or a `T`.
@end

@nudge
After `vkCreateBuffer`, what should own the handle, so that no `return` below needs cleanup of its own?

@nudge
What does `vkGetBufferMemoryRequirements` give that `Allocate` takes?

@nudge
A move takes six members. Which of the source's must be cleared, so that its destructor gives nothing back?

@mine

@seen Every buffer test also asks the buffer for its handle or its size: Step 15.

## Step 15 · A buffer: its accessors, and Write {quick sim=15} `VkBuffer Handle() const noexcept;   VkDeviceSize Size() const noexcept;   bool IsHostVisible() const noexcept;   VkBufferUsageFlags Usage() const noexcept;   void* MappedData() const noexcept;   Result<void> Write(std::span<const std::byte> data, VkDeviceSize offset = 0u);`

Five accessors read what `Create` kept. `Write` is Step 9's `Direct` route, done: it copies bytes into the buffer
through its mapping, at an offset.

```
Buffer buffer = MakeBuffer(1000u);       // Size() 1000, Usage() TRANSFER_SRC, IsHostVisible() true
std::vector<std::byte> bytes(8, std::byte{0x7F});            // 8 bytes, each 0x7F
Result<void> a = buffer.Write(bytes, 992u);                  // success: bytes 992 to 999 are 0x7F
Result<void> b = buffer.Write(bytes, 993u);                  // InvalidArgument: it would end at 1001
Result<void> c = buffer.Write(bytes, UINT64_MAX - 4u);       // InvalidArgument: the offset is past the end
```

The one kind of buffer with no mapping on the course's machine is one moved from. `one` is a vector of a single byte:

```
Buffer local = MakeBuffer(64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::DeviceLocal);
                                         // IsHostVisible() true: on this machine every memory is mapped
Buffer taken = std::move(local);         // local: no mapping now. MappedData() null, IsHostVisible() false
Result<void> nothing = local.Write({});  // success: nothing to write needs no mapping
Result<void> some = local.Write(one);    // InvalidArgument: past the end of a buffer whose Size() is now 0
```

**The contract.** `IsHostVisible` is whether the allocation is mapped. `Write` refuses a write past the end, then
succeeds for 0 bytes, then refuses a buffer with no mapping, saying to stage it, then copies to the mapping plus the offset.

The allocation's mapped pointer already points at this buffer's own range ([Lesson 11, Step 14](lesson:11#step-14)).
No flush here: a `HostVisible` buffer's memory is host-visible and coherent (Lesson 11, Step 5), and on the course's
machine every memory is. Mapped memory that is not coherent is [Lesson 16](lesson:16).

@byhand
Q: A version checks the end as a sum, `offset + data.size() > Size()`. What happens on the first trace's last line?
A: `UINT64_MAX - 4` plus 8 wraps round to 3, which is not past 1000, so the copy goes ahead, to the mapping plus `2^64 - 5`: 5 bytes before the buffer's start. On the course's machine, at this step, the test that writes there is reported `CRASHED` with {os|`(exception 0xC0000374)`, a corrupted heap|`(Segmentation fault)`}, and the other tests still run (renders/writesum.out).
Q: A version asks for the mapping before it asks whether there is anything to write. What does `nothing` hold?
A: An `InvalidArgument` error. `ChooseUploadPath` promised `Direct` for 0 bytes whatever the memory, and `Write` must agree.
Q: An `IsHostVisible` that always says true. After `Buffer taken = std::move(local);`, what does `local.IsHostVisible()` give?
A: `true`, where it should be `false`. No test asks a moved-from buffer, and every other buffer here is mapped, so the tests pass (renders/mutations.out): checked only by reading your code.

**Also required.**

- `Usage` returns the usage kept at `Create`: Vulkan cannot be asked it, and Steps 17 and 18 need it.
- The tests check only that `Write` failed, so its error codes are checked only by reading them.
- No buffer here has something to write and no mapping, so that refusal is checked only by reading it
  (renders/mutations.out).

**Write** the five accessors and `Write`, in `Buffer.cpp`.

@details Need a reminder? std::span and std::byte
`std::span<const std::byte>` is a pointer and a length together, so they cannot disagree: `data.data()`, `data.size()`
(in bytes here), `data.empty()`. `std::byte` is a byte with no arithmetic: raw memory. A `std::vector<std::byte>`
turns into one on its own. `std::memcpy(to, from, n)` copies `n` bytes.
@end

@nudge
`MappedData()` is a `void*`. What must it become before you can add a number of bytes to it?

@nudge
Which three questions does `Write` ask before it copies, and in what order?

@mine

@seen Three more: a buffer made with its memory and size, the moves, and a buffer's name in the validation layer's report. The naming test needs the validation layer: without it there is no message to read, and the test is reported as skipped.

## Step 16 · Submitting, and ImmediateSubmit {think sim=16} `Result<void> Queue::Submit(const VkSubmitInfo2& submit, VkFence fence = VK_NULL_HANDLE) const;   Core::Result<void> ImmediateSubmit(const Devices::Device& device, CommandPool& pool, const std::function<void(VkCommandBuffer)>& record);`

`Queue::Submit` hands one submission to the queue and names the fence to signal when it is done. `ImmediateSubmit` does
Step 4's whole round trip.

Two new commands. `vkCmdFillBuffer` writes one 4-byte word over a range of a buffer. `RecordHostReadBarrier` records
a *barrier*, which makes what the GPU wrote visible to the CPU's reads. You write it in
[Lesson 26, Step 15](lesson:26#step-15) (barriers are that lesson's Step 2); here it stands for the barrier the tests
record by hand. Here `submit` is a `VkSubmitInfo2` naming one command buffer, already recorded with a fill of the
64-byte `target` with `0x5EED5EED`, then that barrier:

```
Fence fence = Fence::Create(device).Value();
Result<void> sent = device.GraphicsQueue().Submit(submit, fence.Handle());   // success: the GPU has it
Result<void> done = fence.Wait(5'000'000'000ull);            // success: the GPU has run it
uint32_t word = static_cast<const uint32_t*>(target.MappedData())[15];   // 0x5EED5EED
```

The same with `ImmediateSubmit`, which takes a function to call with the command buffer:

```
Buffer target = MakeBuffer(64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
    vkCmdFillBuffer(cb, target.Handle(), 0u, VK_WHOLE_SIZE, 0xC0FFEE00u);    // written down; nothing runs
    RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
});                                                 // success, and the GPU has run the fill
uint32_t word = static_cast<const uint32_t*>(target.MappedData())[15];   // 0xC0FFEE00
```

**The contract.** `Submit` is one `vkQueueSubmit2` with the fence given, under `FRG_CHECK`. `ImmediateSubmit` allocates,
begins, calls `record`, ends, submits with a new fence, waits, and only then returns, freeing the command buffer on every way out.

One failure is special: `ValidationFailed` from the submit means the layer objected but the driver took the work, and
it is running. So wait first, then return that error. After any other failure nothing reached the queue: return at once.

@byhand
Q: A version's `Submit` passes `VK_NULL_HANDLE` instead of the fence. What does the first trace's wait give?
A: `Timeout`, after 5 seconds: nothing signals the fence. `ImmediateSubmit` waits with no limit (`UINT64_MAX` nanoseconds, some 584 years), so with this mistake it never returns, and the tests stop there.
Q: Why must the command buffer go back to the pool on every way out, a failed begin, end or submit included?
A: Each failed attempt would leak one. No test makes those calls fail, and a pool gives back its buffers when it is destroyed, so leaving this out goes unseen here (renders/mutations.out): checked only by reading it. No test makes a submit fail with `ValidationFailed` either, so the wait after it is checked only by reading it too.

**Also required.**

- Begin with `VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT`: it is submitted once and thrown away. No test reads it.
- The submission goes to `device.GraphicsQueue()`, so the pool must be made for that family
  (`VUID-vkQueueSubmit2-commandBuffer-03878`).

**Write** `Queue::Submit` in your `Device.cpp`, and `ImmediateSubmit` in `Command.cpp`.

@details Need a reminder? A lambda passed as a function
`[&](VkCommandBuffer cb) { ... }` is a function written on the spot; `&` lets it use the variables around it by
reference. `std::function<void(VkCommandBuffer)>` holds any such function; `record(cb)` calls it.
@end

@details Deeper: copies on a graphics queue, and vkQueueSubmit2
A graphics queue can copy too: the specification (a note in Vulkan-Docs 1.4.357) allows every transfer command on a
queue that supports graphics or compute. `vkQueueSubmit2` is core since Vulkan 1.3, with the `synchronization2`
feature, which FRG's `DeviceBuilder` turns on by default.
@end

@details Deeper: when ValidationFailed comes back from a submit
It comes under a messenger that lets the call go on, as FRG's own does (its callback returns `VK_FALSE`). The tests'
messenger returns `VK_TRUE`, and then the layer stops the call. Measured with layer 1.4.357, a submission with a fence
already signalled, once under each kind of messenger (renders/names2.out, lines 32 and 40): "vkQueueSubmit2 returned 0
(VK_SUCCESS)", then "vkQueueSubmit2 returned -1000011001 (VK_ERROR_VALIDATION_FAILED_EXT)".
@end

@details Deeper: if the run stops at this step
If `Submit` drops the fence, a test that calls `ImmediateSubmit` waits for ever. At this step each test runs on its own
and the results are printed together at the end, so the screen stays at {os|`building with cl...`|`building with g++...`}: no failure, no hint.
Stop it with Ctrl+C{os|. The prompt asks `Terminate batch job (Y/N)?`, and on the course's machine both `Y` and `N` ended
the run with nothing more printed (renders/ctrlc.out)|: the run ends there}.
@end

@nudge
Every `return` after the command buffer exists must free it. What C++ object frees something whenever its scope ends?

@nudge
The submission is a `VkSubmitInfo2` holding a `VkCommandBufferSubmitInfo`. Which member of each points the way to the
command buffer?

@nudge
After the submit, which result do you look at first, and when do you wait anyway?

@mine

@seen Five more: a submission by hand, the pool's primary and secondary command buffers, `ImmediateSubmit` itself, the GPU reading what `Write` wrote, and the two buffer functions of `Recording.hpp`, given whole: `RecordFillBuffer` records `vkCmdFillBuffer`, and `RecordUpdateBuffer` records `vkCmdUpdateBuffer`, up to 65536 bytes carried inside the command buffer itself. Both take offsets and sizes in bytes, each a multiple of 4, and a size that is not 0 (a fill may also be `VK_WHOLE_SIZE`); a broken one is an assertion, and nothing is recorded.

## Step 17 · Staging an upload {think sim=17} `Core::Result<Buffer> StageUpload(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator, VkCommandBuffer commandBuffer, Buffer& destination, std::span<const std::byte> data);`

Step 9's `Staging` route, done, and Step 6's timeline. `std::as_bytes(std::span(values))` is the bytes of `values`.

```
Buffer destination = MakeBuffer(1024u, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                                MemoryUsage::DeviceLocal);
std::vector<uint32_t> values(256, 0xA5A5A5A5u);              // 256 words: 1024 bytes
std::optional<Buffer> staging;                               // empty: somewhere to keep one
Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
    Result<Buffer> s = StageUpload(device, allocator, cb, destination, std::as_bytes(std::span(values)));
            // s: a 1024-byte host-visible buffer named "staging", holding values,
            // and in cb, a copy from it into destination: recorded, not run
    staging.emplace(std::move(s).Value());                   // kept: it outlives the callback
});                                                // the copy has run: destination holds values
staging.reset();                                   // now the staging buffer may go
```

**The contract.** A destination without `TRANSFER_DST`, or smaller than the data, is `InvalidArgument`, with nothing made
or recorded. Otherwise the data goes into a new host-visible `TRANSFER_SRC` buffer named `staging`, the copy is recorded,
and the staging buffer is returned.

Further cases, each refused before anything is made (the allocator's live count does not change):

| The call | Result |
|---|---|
| 2000 bytes into the 1024-byte `destination` | `InvalidArgument`: a copy past the end is invalid (`VUID-vkCmdCopyBuffer-size-00116`), and a GPU may then write whatever follows |
| 16 bytes into a buffer made with `STORAGE_BUFFER` usage only | `InvalidArgument`: no copy may write it (`VUID-vkCmdCopyBuffer-dstBuffer-00120`) |

@byhand
Q: A version makes the staging buffer with `TRANSFER_DST` usage instead of `TRANSFER_SRC`. What happens at the copy?
A: Layer 1.4.357 reports `VUID-vkCmdCopyBuffer-srcBuffer-00118`: a copy may only read from a buffer made for it. The staging test fails (renders/mutations.out).
Q: The callback does not keep `s`: it lets it go when the callback ends. What happens?
A: The staging buffer is destroyed while the command buffer is still being recorded, so the command buffer becomes invalid. Layer 1.4.357 reports it at `vkEndCommandBuffer`, naming `VkBuffer ...[staging] was destroyed` (`VUID-vkEndCommandBuffer-commandBuffer-00059`). In an app, FRG's messenger lets the call go on, and `ImmediateSubmit` returns `ValidationFailed`. In the tests the layer stops `vkEndCommandBuffer`, which returns `VK_ERROR_VALIDATION_FAILED_EXT`, and `ImmediateSubmit` returns `VulkanCallFailed`. Either way nothing was submitted (renders/messengers.out has the raw calls).
Q: Why at least 1 byte, and why no copy for 0 bytes?
A: A buffer of 0 bytes is invalid (`VUID-VkBufferCreateInfo-size-00912`), and so is a copy region of 0 bytes (`VUID-VkBufferCopy-size-01988`). No test stages 0 bytes: checked only by reading it.

**Write** `StageUpload`, in `Buffer.cpp`.

@details Need a reminder? std::optional, emplace and reset
`std::optional<Buffer>` holds a `Buffer` or nothing. `emplace(...)` puts one in, made from what it is given;
`reset()` destroys it and leaves the optional empty. A `Buffer` cannot be made empty on its own, so a test that needs
somewhere to put one later uses this.
@end

@nudge
`vkCmdCopyBuffer` takes the two buffers and a list of `VkBufferCopy` regions. What are a region's three numbers here?

@nudge
What can you ask the destination, before you make anything, to refuse both cases?

@nudge
Which earlier function already writes bytes into a host-visible buffer, and checks the bounds?

@mine

@seen One more: bytes staged into a device-local buffer arrive, and an upload too large, or into a buffer without `TRANSFER_DST`, is refused.

## Step 18 · A buffer's device address {quick sim=18} `Result<VkDeviceAddress> DeviceAddress() const;`

A buffer's *device address* is the number a shader can use as a pointer to it ([Lesson 75](lesson:75)). Three things
must all be there: the device's `bufferDeviceAddress` feature, memory allocated with the address flag (Lesson 11,
Step 6), and the buffer's own `SHADER_DEVICE_ADDRESS` usage. Here the device and the allocator were made with both.

```
Buffer addressed = MakeBuffer(256u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
                              MemoryUsage::DeviceLocal);
Result<VkDeviceAddress> a = addressed.DeviceAddress();     // a number, not 0
Buffer plain = MakeBuffer(256u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::DeviceLocal);
Result<VkDeviceAddress> b = plain.DeviceAddress();         // InvalidArgument, and Vulkan was not asked
```

**The contract.** Without the usage, an `InvalidArgument` error, before Vulkan is asked anything. Otherwise
`vkGetBufferDeviceAddress`, given a `VkBufferDeviceAddressInfo` naming the buffer; 0, the null address, is a
`FeatureUnsupported` error.

@byhand
Q: A version asks Vulkan whatever the usage. What does `b` hold on the course's machine?
A: Layer 1.4.357 reports `VUID-VkBufferDeviceAddressInfo-buffer-02601`: asking is invalid, and what a driver answers then is undefined. In an app, FRG's messenger lets the call go on, and lavapipe answers an address, a number other than 0. In the tests the layer stops the call, which answers 0, so `b` is `FeatureUnsupported`, and the test fails on the layer's report (renders/messengers.out).

**Write** `Buffer::DeviceAddress`, in `Buffer.cpp`.

@nudge
Which member, kept by `Create`, says whether the buffer may have an address?

@mine

@seen 25 of 27: every test but the two of `HostBuffer`, which wait for Step 19.

## Step 19 · A host-visible buffer in one call {quick sim=19} `Core::Result<Buffer> HostBuffer(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator, std::span<const std::byte> data, VkBufferUsageFlags usage, std::string debugName = {});`

Most small buffers an app makes, a few vertices or a few of a shader's constants, are written once from the CPU. `HostBuffer` makes
one in a single call, with nothing submitted. The typed form beside it in `Buffer.hpp` is given: it takes any
contiguous container (a vector, an array, a span) and passes its bytes on to this one.

```
std::vector<float> corners{-1.f, -1.f, 0.f, 1.f, -1.f, 0.f};    // 6 floats: 24 bytes
Result<Buffer> made = HostBuffer(device, allocator, corners, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "corners");
    // a 24-byte host-visible buffer, made for VERTEX_BUFFER, named "corners", holding the 24 bytes
Result<Buffer> none = HostBuffer(device, allocator, std::span<const std::byte>{}, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
    // InvalidArgument, "HostBuffer of no data", and one Error line in the log, under Buffer
```

**The contract.** No data is `InvalidArgument`, `"HostBuffer of no data"`, logged once at Error under `Buffer`. Otherwise
`BufferBuilder` with exactly the data's size, the usage, `HostVisible` and the name, then `Write`; failures come back as they were.

It is logged here because it is found here. It is a failure, not a bug like Step 10's `SetSize(0)`: the data may have
come from a file a person chose.

@byhand
Q: `std::array<uint16_t, 3> indices{0u, 1u, 2u}`, passed whole, with `INDEX_BUFFER` usage. What is the buffer's `Size()`?
A: 6: three 16-bit numbers, two bytes each.
Q: Why host-visible memory, and not the memory a vertex buffer would like best?
A: The CPU writes it, so it must be memory the CPU can see on every GPU. On the course's machine every buffer is mapped, so device-local memory would go unseen here (renders/mutations.out): checked only by reading it.

**Also required.**

- The usage is the caller's: a buffer bound as a draw's vertices must have been made with
  `VK_BUFFER_USAGE_VERTEX_BUFFER_BIT` (`VUID-vkCmdBindVertexBuffers-pBuffers-00627`).
- No test reads the name back, or makes `Build` fail: both are checked only by reading them (renders/mutations.out).

**Write** `HostBuffer`, in `Buffer.cpp`.

@nudge
Which of Step 10's setters does this call need, and what ends the chain?

@nudge
The log line is the one Step 12 wrote for a failed `vkCreateFence`. Which category does it name here?

@mine

@seen All 27 pass.

# Run the tests

## Step 20 · Run the tests {quick}

```
cd frg
REM this lesson
TestEngine.bat 15
REM this lesson and every one before it
TestEngine.bat 15 upto
```

@tests
Host-visible memory is written directly | `Direct` when the CPU can see the memory
Device-local memory goes through staging | `Staging` when it cannot
A write larger than the buffer is refused | the count against the size
A write that overflows because of its offset is refused | the count against what is left after the offset, never their sum
A write that exactly fills the buffer is allowed | `>`, not `>=`
Device-local memory without transfer usage cannot be filled | `Rejected` without `canTransfer`
A zero-length write is allowed and needs no work | 0 bytes is `Direct`, after the bounds
An offset at the very end with nothing to write is allowed | an offset equal to the size is not past it
A buffer builder fills every field of the description | `|=` for usage and flags, and the two assertions
The create-info is what the description says | every field, `pNext` linked
Two queue families share a buffer concurrently; one or none, exclusively | two or more for `CONCURRENT`
A fence starts as asked, is waited on, and is reset | `SIGNALED` from `desc.signalled`
A wait that runs out is a timeout, not an error | `Timeout`, and nothing logged
A queue submits work and signals the fence it was given | the fence passed to `vkQueueSubmit2`
A command pool hands out primary and secondary command buffers | the level, one per function
ImmediateSubmit runs the commands, and returns only once they have run | the wait before returning
A buffer is made with its memory bound, and Write stays inside it | the size asked for; the bounds in `Write`; 0 bytes allowed with no mapping
The GPU sees what Write wrote | the mapped pointer plus the offset
StageUpload reaches a device-local buffer | the staging buffer returned; the size and the usage checked
A buffer made for device addresses has one; any other says why not | the usage checked first
A moved or assigned buffer keeps its memory, and returns it exactly once | the source emptied; the old buffer freed; `this != &other`
A named buffer is named in the validation layer's reports | `SetObjectName` from `Create`; called directly, a null handle and an empty name do nothing
FenceBuilder keeps the name and the structures it is given | stored, and appended
A command pool reports its handle | the handle `Create` made
HostBuffer holds the data it was given, in a buffer of exactly its size | the data's own size, the usage, and `Write`
HostBuffer of no data is refused, and logged once | `InvalidArgument`, and one Error record under `Buffer`
RecordFillBuffer and RecordUpdateBuffer write a buffer from the command buffer, in 4-byte steps | given: `ImmediateSubmit` runs what they record

**Done when** all 27 pass, and `TestEngine.bat 15 upto` passes too. Fifteen of them run on your GPU: without a Vulkan
device they are reported as skipped, and without the validation layer the naming test is skipped too, so check the
summary says 27 passing.

@box At work
Most "nothing renders" reports about uploads are one of Step 1's routes taken wrongly. One is a copy into a buffer
without `TRANSFER_DST` (layer 1.4.357 reports `VUID-vkCmdCopyBuffer-dstBuffer-00120`, renders/names2.out line 12).
The others are a staging buffer freed before its copy ran, and a host-visible assumption on a GPU where device-local
memory is not. Named objects let the reports say which buffer. A test of a copy reads the destination back with a
pattern that changes every round, so a copy that never ran cannot pass on the previous round's data, as
`ImmediateSubmit`'s test does.
@end

# Going deeper

@details Why the GPU tests make the device first, in place
`CommandPool` and `MemoryAllocator` keep a pointer to the `Device` they were made from. That is fine for as long as the
`Device` object stays where it is, and wrong the moment it is moved: the pointer then names the moved-from shell. The
tests' helper puts the device on the heap, in place, before making the allocator and the pool, for exactly that reason,
and says so in its comment. A program does the same: make the device where it will live, then everything after it.
@end

@details What this lesson does not write
`Sync.hpp` also declares semaphores and timeline semaphores, and `Command.hpp` declares `MakeCommandPoolCreateInfo`,
`MakeCommandBufferAllocateInfo`, `MakeCommandBufferBeginInfo`, a `CommandBuffer` that tracks its own state, and a
`CommandPoolBuilder`. They belong to Lessons 36 and 59, which need them; no test here does. `Buffer.hpp`'s
`StagingRing`, one staging buffer shared by many uploads, is a workshop item, tested by TestEngine's bonus tests.
@end

@details Whether resetting a pool whole is faster
`vkResetCommandPool` returns every buffer the pool gave out to its first state at once, and needs no
`RESET_COMMAND_BUFFER` flag for it. Whether that is faster than resetting the buffers one by one depends on the driver:
[Lesson 60](lesson:60) measures it, and on the course's GPU it was not.
@end

# Where this shows up next

- [Lesson 16](lesson:16) is mapped memory that is not coherent, where a write needs a flush before the GPU sees it.
- [Lesson 21](lesson:21) binds buffers as a draw's vertices and indices, which needs the usage they were made with.
- [Lesson 26](lesson:26) gives images their memory and their uploads the same way, with a layout to change as well.
- [Lesson 36](lesson:36) brings semaphores, so that one submission can wait for another on the GPU itself.
- [Lesson 37](lesson:37) is about frames in flight: the CPU recording one frame while the GPU draws another, rather than waiting on each fence the way `ImmediateSubmit` does.
