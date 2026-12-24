lesson: 59
title: Multi-queue submission
emoji: 🚦
kind: Engine
time: about three hours: ten minutes of warm-up, forty of reading with measurements, then ten steps, each checked.
shape: 4

# Warm-up

One fixit from Lesson 58, about ten minutes. A colleague's group sums come out at about half: before you open a hint,
say which of a group's 64 values their tree never reads.

@fixit 58a

# Before you start

@outcome
Which queue family does which work, and what a submission is made of. A command buffer's life as the specification
draws it, kept by the framework because Vulkan never reports it. Timeline semaphores, a counter the GPU and the CPU
both raise and wait on. Submissions built from three lists. A second queue, for compute, where the GPU has a family
for it. Measured first, on the course's GPU: its one queue family, and what the validation layer and the driver do
with steps a command buffer may not take. 46 new functions in four files, and a change to a fifth; 37 tests, 10 of
which need a GPU.

**Time:** about three hours. Ten minutes of warm-up, forty of reading with measurements, then ten steps, each checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One family, one queue, here {background}

A GPU's queues come in families (Lesson 06), and a family's flags say which work its queues take: `GRAPHICS`,
`COMPUTE`, `TRANSFER`. A device made with queues of two families can be given work on both at once: that is what
this lesson's title means. The course's GPU is lavapipe (llvmpipe, a GPU in software; Vulkan 1.4.318), with the
validation layer 1.4.357, both as [Lesson 06](lesson:6)'s `renders/make.out` printed them. `renders/measure59.cpp`,
run by `renders/make.py`, asked it (`renders/make.out`):

@terminal renders/make.out 1-6

{os|One family, and one queue in it. A device that asks for two queues of it draws the layer's 00382, "must be less than
or equal to the queueCount member" the family reports. So there is no second queue here, and work on two queues at
once could not be measured.|One family, and two queues in it. A device may ask for as many queues as the family reports, so the one that asks for
two is made. (A family with one queue, as in the Windows recording, draws the layer's 00382: the count "must be less
than or equal to the queueCount member".) This lesson's measurements use one queue: work on two queues at once was not
measured.} Your GPU, an AMD Radeon RX 9070 XT, has five families by the report you sent (driver
25.8.1, Windows 11); that report cannot be repeated on this machine. The tests check the case of several families on
made-up lists, the RX 9070 XT's among them.

The program's messenger answers `VK_FALSE`, as FRG's own does ([Lesson 10](lesson:10#step-24), Step 24): the layer
reports a call and lets it reach the driver, so these runs see what the driver does. The tests' messenger
(`tests/GpuDevice.hpp`) answers `VK_TRUE`: the layer stops each call it reports, which returns
`VK_ERROR_VALIDATION_FAILED_EXT` and never reaches the driver. `make.py` runs every case that way too, into
`renders/make_stop.out`. {os|There the device with two queues is not made:|There too the device with two queues is made:}

@terminal renders/make_stop.out 4-6

## Step 2 · Choosing a family, on a device that has several {background}

Each kind of work has a best family. Drawing and presenting want one family that does both, the question
[Lesson 06](lesson:6#step-2), Step 2 asked: two families would need two queues and a hand-over between them. Compute
beside the drawing wants a family without `GRAPHICS`, whose queues are not the frame's, so its work can run while the
frame is drawn. Uploads want a family that only transfers, so copies stay off the frame's queue.

@figure families

@linux
The figure's "1 queue" is the Windows recording's. On Linux the family has two, and the answer is the same: one family,
nothing to choose.
@end

Each choice has a fallback. Compute may live only in the graphics family. And "All commands that are allowed on a
queue that supports transfer operations are also allowed on a queue that supports either graphics or compute
operations". So "reporting the VK_QUEUE_TRANSFER_BIT capability separately for that queue family is optional". A
search for that bit alone can miss a family that copies perfectly well. A device need not have compute.

## Step 3 · A resource that moves between families {background}

An image or buffer made with `VK_SHARING_MODE_EXCLUSIVE` belongs to one queue family at a time. Used by another, it
needs a queue family ownership transfer first: a release barrier on a queue of the first family and a matching acquire
on a queue of the second. Without it, the specification says, its contents "are undefined". One made with
`VK_SHARING_MODE_CONCURRENT`, for a list of families, needs none, and "may result in lower performance access".
`NeedsOwnershipTransfer`, given in `Queues.hpp`, is that rule: two different families, and exclusive.

Here every queue is family 0's, so a missing transfer could not show even if one were needed: the rule is tested, a
transfer was not run.

## Step 4 · A command buffer's life {background}

The specification (1.4.357) gives a command buffer five states:

@figure lifecycle

Allocated, it is *initial*. `vkBeginCommandBuffer`
makes it *recording*; `vkEndCommandBuffer`, *executable*; a submission, *pending*. When its commands complete, it is
"in either the executable state, or in the invalid state if it was recorded with the
VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT flag". A reset, by `vkResetCommandBuffer` or by its pool, makes it initial
again, from any state but pending. A buffer that is not pending becomes *invalid* when an object it recorded is
destroyed or freed.

Two edges belong only to some buffers. A begin on an executable or invalid buffer resets it first, but only "if ... the
command buffer was allocated from a command pool with the VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT flag set".
A buffer begun with `SIMULTANEOUS_USE` may be submitted again while pending. Every other step is not allowed.

## Step 5 · Measured: the steps that are not allowed {background}

Each case in a new device. A buffer is kept pending for certain by a submission that waits for a value of a timeline
semaphore. Such a semaphore holds a number (Step 7); the host can raise it, and a submission can wait for a value.
The host raises it only after the step measured:

@terminal renders/make.out 7-22

The driver returned `VK_SUCCESS` to every one, and ran the buffer that was still recording: its fill wrote 7. {os|Only the
layer said anything, and Vulkan has no call|Only the
layer said anything, and not each time: it did not report the first, the second begin on a buffer that is recording.
Vulkan has no call} that says which state a buffer is in. So the framework keeps the state
itself, and refuses a step the lifecycle does not have before Vulkan sees it. {os|Under the tests' messenger each call
returns|Under the tests' messenger each call the layer reports
returns} `VK_ERROR_VALIDATION_FAILED_EXT`, and the buffer still recording never runs:

@terminal renders/make_stop.out 10-13

## Step 6 · Measured: what completion leaves {background}

A buffer begun with `ONE_TIME_SUBMIT` and one without, each submitted, waited for, and submitted again; then a begin on
an executable buffer, its pool with and without `RESET_COMMAND_BUFFER`, and a reset without it:

@terminal renders/make.out 23-42

The one-time buffer, submitted again, drew the layer's `UNASSIGNED-DrawState-CommandBufferSingleSubmitViolation`, and
the driver ran it again anyway. The other was executable again and ran again with no error: a buffer recorded once can
be submitted every frame. The begin without the pool's flag drew 00050; the reset without it, 00046. So FRG's
`CommandBuffer` never relies on Begin's reset: `Begin` on an executable or invalid buffer is refused, and the caller
resets first. Under the tests' messenger the second one-time submission is stopped (`renders/make_stop.out` 23-27),
and so are the begin and reset without the flag (37-42).

## Step 7 · A counter instead of a yes or no {background}

A fence is signalled or not, and so is a binary semaphore ([Lesson 36](lesson:36)): one signal, waited on once. A
*timeline semaphore* holds a 64-bit counter that only rises. A submission can wait for it to reach a value before it
starts, and set it to a value when it ends; the host can read it, raise it, and wait for a value. Frame N's work sets
it to N, and reusing frame N's resources waits for N: one object for the whole run, and nothing to reset.

A timeline's wait may be submitted before anything signals its value. A fill was submitted to wait for 10 and then
signal 11, on a timeline at 0; the fill writes 19:

@terminal renders/make.out 43-46

@figure timeline

A host wait that runs out of time is not a failure but an answer, "not yet", as Lesson 15's fence wait is:

@terminal renders/make.out 57-59

## Step 8 · Measured: two ways a timeline and a semaphore go wrong {background}

A host signal must be "greater than the current value of the semaphore". Signalled with 5, and with 7, at 7:

@terminal renders/make.out 47-56

Both times the driver lost the device, and the next call failed the same way (the 0 is the program's own, from a read
that failed). A lost device is the end of everything made from it. Under the tests' messenger the layer stops both
calls and the timeline still reads 7 (`renders/make_stop.out` 47-54); an app's messenger lets them through. So FRG's
`Signal` reads the value first, and refuses a value not above it.

A binary semaphore is the other way round: its wait must "reference a semaphore signal operation that has been
submitted for execution". Waited on with no signal submitted:

@terminal renders/make.out 60-62

The layer reported 03873, and `vkQueueSubmit2` never returned: the program stopped the case after 5 seconds. Under the
tests' messenger that submission returns `VK_ERROR_VALIDATION_FAILED_EXT` and nothing hangs (`renders/make_stop.out`
58-61). `TimelineWaitIsSatisfiable`, given in `Sync.hpp`, is the check worth making before a timeline's wait for a value
nothing may ever signal.

## Step 9 · A submission's three lists {background}

`vkQueueSubmit2` takes a `VkSubmitInfo2`:

- the semaphores to wait for. Each has the pipeline stages it holds back (the parts of the GPU's work a barrier
  names, [Lesson 26](lesson:26#step-2): a compute shader, the colour output) and a value for a timeline;
- the command buffers, in order;
- the semaphores to signal, each with the stages it follows.

And a fence, for the CPU.

@figure submission

A submission is also where mistakes arrive. Submitted with a fence that is already signalled:

@terminal renders/make.out 63-65

`VK_SUCCESS` from the driver, and 04894 from the layer, "fence must be unsignaled". Under the tests' messenger the
call returns `VK_ERROR_VALIDATION_FAILED_EXT`, and FRG's `Queue::Submit` ([Lesson 15](lesson:15#step-16)) returns
`VulkanCallFailed`: Step 18's trace shows it.

# Part 2 · Where the code goes

## Step 10 · Five files {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Devices/Queues.cpp` (new) | `FindGraphicsFamily`, `FindAsyncComputeFamily`, `FindTransferFamily`; `FindSeparateComputeFamily` | 11, 19 |
| `frg/src/Commands/Command.cpp` (yours, from Lesson 15) | three create-infos; `CommandPool::Create` and `AllocateBuffers` changed; `CommandPoolBuilder`; `IsLegalTransition`; `CommandBuffer` | 12 to 16 |
| `frg/src/Sync/Sync.cpp` (yours, from Lessons 15 and 36) | two create-infos; `Fence::Create` and `Semaphore::Create` changed; timelines; `MakeSubmitInfo` and `SubmitBuilder` | 12, 13, 17, 18 |
| `frg/src/Devices/Device.cpp` (yours, from Lesson 10) | `MakeQueueCreateInfos`; `Device::Create` changed; `ComputeQueue`, `HasAsyncComputeQueue` | 19, 20 |
| `frg/src/Devices/DeviceFeatureSet.cpp` (yours, from Lesson 10) | `ApplyTo` changed | 20 |

`Queues.cpp` starts as `frg/src/README.md` shows: the module's `Pch.hpp`, then `Devices/Queues.hpp`, and its functions
inside `namespace FRG::Devices`; it needs no `using` line. `Command.cpp` and `Sync.cpp` already have what this lesson
uses, from Lesson 15. `Device.cpp` needs one header more, `Devices/Queues.hpp`.

`Queues.hpp`, `Command.hpp` and `Sync.hpp` are given, with every structure; so are `DeviceDesc`'s `asyncCompute`,
`DeviceBuilder::SetAsyncCompute`, and `DeviceFeatureSet`'s `AsyncCompute` and `WantsAsyncCompute`. Run
`TestEngine.bat 59` from the `frg` folder before writing anything. Four tests pass already, on what the headers give.
"ApplyTo passes the wish for a compute queue of its own to the builder" fails until Step 20. 32 wait:

@terminal sim/step-0.txt 94-148

# Part 3 · Build it

## Step 11 · Choosing families {quick sim=11} `std::optional<uint32_t> FindGraphicsFamily(const std::vector<QueueFamily>& families) noexcept;   std::optional<uint32_t> FindAsyncComputeFamily(const std::vector<QueueFamily>& families) noexcept;   std::optional<uint32_t> FindTransferFamily(const std::vector<QueueFamily>& families) noexcept;`

The three choices of Step 2, over the families a device reported. A `QueueFamily` (given) is a family's `index`, its
`flags`, its queue `count`, and `supportsPresent`. Each answer is a family's index, or `std::nullopt`, an empty
`std::optional`, when no family will do. A made-up device of three families, then one family like the course's GPU
(the tests' `Integrated()`, which also presents):

```
std::vector<QueueFamily> three = {
    {0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 1u, true},   // draws, and presents
    {1u, VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 2u, false},                          // computes and copies
    {2u, VK_QUEUE_TRANSFER_BIT, 1u, false}};                                                // copies only
std::optional<uint32_t> g = FindGraphicsFamily(three);       // 0
std::optional<uint32_t> c = FindAsyncComputeFamily(three);   // 1: compute without drawing
std::optional<uint32_t> t = FindTransferFamily(three);       // 2: copies and nothing else
std::vector<QueueFamily> here = {{0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 1u, true}};
std::optional<uint32_t> c0 = FindAsyncComputeFamily(here);   // 0: the fallback, the graphics family itself
std::optional<uint32_t> none = FindAsyncComputeFamily({});     // std::nullopt
```

**The contract.** Graphics: the first family with `GRAPHICS` and `supportsPresent`. Compute: the first with `COMPUTE`
and without `GRAPHICS`, else the first with `COMPUTE`. Copies: the first with `TRANSFER` and neither `GRAPHICS` nor
`COMPUTE`, else the first with any of the three. Otherwise `std::nullopt`.

Further cases, from the tests:

| Families | Call | Result |
|---|---|---|
| `three`, but family 0 cannot present | `FindGraphicsFamily` | `std::nullopt`: no family both draws and presents |
| 0: `COMPUTE`, presents; 1: all three, presents | `FindGraphicsFamily` | 1 |
| 0: `GRAPHICS` and `TRANSFER` | `FindAsyncComputeFamily` | `std::nullopt` |
| 0: `GRAPHICS` and `COMPUTE`, no `TRANSFER` bit | `FindTransferFamily` | 0: it takes copies whether or not it says so (Step 2) |
| 0: `SPARSE_BINDING` alone; 1: `COMPUTE` alone | `FindTransferFamily` | 1 |
| 0: `SPARSE_BINDING` alone | `FindTransferFamily` | `std::nullopt` |

@byhand
Q: A `FindAsyncComputeFamily` with one pass, which takes the first family with `COMPUTE`. What is `c`?
A: 0. Family 0 computes too, and comes first: the frame's own family, while family 1 sits later in the list.
Q: A `FindTransferFamily` whose first pass leaves out only the families with `GRAPHICS`. What is `t`?
A: 1: family 1 copies, and computes too. The test expects 2, the family that does nothing else.
Q: A `FindGraphicsFamily` that asks for `GRAPHICS` or `supportsPresent`. The second further case?
A: 0, a family that presents but cannot draw.
Q: A `FindTransferFamily` whose second pass asks for the `TRANSFER` bit alone. The fourth further case?
A: `std::nullopt`, for a family that takes copies perfectly well.

**Write** the three functions, in the new `Queues.cpp`.

@details Need a reminder? Testing bits, and std::optional
`family.flags & VK_QUEUE_COMPUTE_BIT` is not 0 when the family has that bit. `flags & (A | B)` is 0 when it has
neither. A function returning `std::optional<uint32_t>` returns a `uint32_t` for a value, or `std::nullopt` for none.
@end

@nudge
Compute has a best answer and a fallback. If one walk over the families stops at the first that can compute, which
family does it find when the graphics family comes first?

@nudge
What must the walk return when it reaches the end of the list without a match?

@mine

@seen Six tests more: the choices, on made-up devices.

## Step 12 · The create-infos {quick sim=12} `VkCommandPoolCreateInfo MakeCommandPoolCreateInfo(const CommandPoolDesc& desc) noexcept;   VkCommandBufferAllocateInfo MakeCommandBufferAllocateInfo(VkCommandPool pool, VkCommandBufferLevel level, uint32_t count) noexcept;   VkCommandBufferBeginInfo MakeCommandBufferBeginInfo(VkCommandBufferUsageFlags usage, const VkCommandBufferInheritanceInfo* inheritance = nullptr) noexcept;   VkFenceCreateInfo MakeFenceCreateInfo(const FenceDesc& desc) noexcept;   VkSemaphoreCreateInfo MakeSemaphoreCreateInfo(const SemaphoreDesc& desc, VkSemaphoreTypeCreateInfo& typeStorage) noexcept;`

Five functions that each fill one Vulkan structure from what they are given, as [Lesson 15](lesson:15#step-10)'s
`MakeBufferCreateInfo` did: three in `Command.cpp`, two in `Sync.cpp`. No device, no Vulkan call, so the handle below
is made up. A *timeline* semaphore is one whose create-info chains a `VkSemaphoreTypeCreateInfo` saying
`VK_SEMAPHORE_TYPE_TIMELINE` and the starting value. The caller hands that structure in as `typeStorage`, because the
create-info only points at it and it must live until `vkCreateSemaphore` has read it (the trap of
[Lesson 11](lesson:11#step-6), Step 6).

@figure type_chain

```
CommandPoolDesc pd;                                   // family 0, flags RESET_COMMAND_BUFFER: the defaults
pd.queueFamily = 3u;
VkCommandPoolCreateInfo p = MakeCommandPoolCreateInfo(pd);
    // sType COMMAND_POOL_CREATE_INFO, queueFamilyIndex 3, flags RESET_COMMAND_BUFFER, pNext null
VkCommandPool made = reinterpret_cast<VkCommandPool>(uintptr_t{0x70});   // made up: nothing reaches the GPU
VkCommandBufferAllocateInfo a = MakeCommandBufferAllocateInfo(made, VK_COMMAND_BUFFER_LEVEL_SECONDARY, 4u);
    // commandPool 0x70, level SECONDARY, commandBufferCount 4
VkCommandBufferBeginInfo b = MakeCommandBufferBeginInfo(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);
    // flags ONE_TIME_SUBMIT, pInheritanceInfo null: a primary buffer's
FenceDesc fd;
fd.signalled = true;
VkFenceCreateInfo f = MakeFenceCreateInfo(fd);       // flags SIGNALED, pNext null
SemaphoreDesc sd;
sd.timeline = true;
sd.initialValue = 40u;
VkSemaphoreTypeCreateInfo storage{};
VkSemaphoreCreateInfo s = MakeSemaphoreCreateInfo(sd, storage);
    // s.pNext is &storage; storage: sType SEMAPHORE_TYPE_CREATE_INFO, TIMELINE, initialValue 40, pNext null
```

**The contract.** Each structure starts zeroed, with its own `sType`, and takes the fields given; a description's
`extensionStructs` become its `pNext` through `LinkExtensionStructs` ([Lesson 06](lesson:6#step-14), Step 14). For a
timeline, `typeStorage` is filled, chained first, and your structures follow it; a binary one leaves it untouched.

Further cases, from the tests:

| Call | Result |
|---|---|
| `MakeCommandPoolCreateInfo` of a description with one structure of yours | `pNext` is that structure |
| `MakeCommandBufferBeginInfo(RENDER_PASS_CONTINUE \| SIMULTANEOUS_USE, &inherit)` | `flags` both bits, `pInheritanceInfo` `&inherit` |
| `MakeFenceCreateInfo(FenceDesc{})` | `flags` 0 |
| a fence description with a `VkExportFenceCreateInfo` | `pNext` is it |
| a timeline at 40 with a `VkExportSemaphoreCreateInfo` | `pNext` is `&storage`, and `storage.pNext` the export structure |
| a binary description with that export structure | `pNext` is the export structure (the test checks this half); `storage` keeps `sType` 0 and `pNext` null (only this page's check) |

@byhand
Q: A `MakeCommandPoolCreateInfo` that fills the flags but not the family. What is `p.queueFamilyIndex`?
A: 0, from the zeroed structure: a pool for family 0 while the description asked for 3.
Q: A `MakeSemaphoreCreateInfo` that chains the type but never sets `typeStorage.pNext`. The fifth further case?
A: `storage.pNext` is null: the export structure is lost behind the type.
Q: One that chains the type for a binary semaphore too. The last further case?
A: `pNext` is `&storage`, a type structure the caller never meant to send.

**Write** the five functions.

@details Need a reminder? A zeroed structure
`VkImageCreateInfo info{};` sets every member to 0 or null; then set `sType` and the members you mean. Vulkan reads
every member, so one not set must be 0, not whatever was on the stack.
@end

@nudge
For a timeline, the create-info points at the type structure. What should the type structure point at, so that your
own structures are not lost?

@mine

@seen Two tests more: the allocate- and begin-infos, and the fence's. The pool's and the semaphore's are tested
through their builders, at Steps 14 and 17.

## Step 13 · Lessons 15 and 36 use them {quick sim=13} `Core::Result<CommandPool> CommandPool::Create(const Devices::Device& device, const CommandPoolDesc& desc);   Core::Result<Fence> Fence::Create(const Devices::Device& device, const FenceDesc& desc = {});   Core::Result<Semaphore> Semaphore::Create(const Devices::Device& device, const SemaphoreDesc& desc);`

[Lesson 15](lesson:15#step-12) (Steps 12 and 13) filled the fence's and the pool's structures in place, and said this
lesson would move them. [Lesson 36](lesson:36#step-14) (Step 14) filled the semaphore's, and left the test of a
timeline to this lesson. `CommandPool::Create` and `AllocateBuffers` (the helper in
`Command.cpp`'s unnamed namespace behind the three `Allocate` functions), `Fence::Create` and `Semaphore::Create` now
take theirs from Step 12. On a device made with timeline semaphores on:

```
CommandPool pool = CommandPool::Create(device, CommandPoolDesc{}).Value();   // flags RESET_COMMAND_BUFFER, family 0
VkCommandBuffer cb = pool.AllocatePrimary().Value();
VkResult r = vkResetCommandBuffer(cb, 0u);       // VK_SUCCESS, and no report: the pool allows a reset of one buffer
Fence fence = FenceBuilder().SetSignalled(true).Build(device).Value();   // IsSignalled(): true
SemaphoreDesc sd;
sd.timeline = true;
sd.initialValue = 3u;
Semaphore s = Semaphore::Create(device, sd).Value();   // IsTimeline(): true; its counter, read with Vulkan: 3
```

**The contract.** Each gives Vulkan the structures it gave before, now from Step 12's function. Errors, logs and names
stay as Lessons 15 and 36 wrote them.

`Semaphore::Create` declares the `VkSemaphoreTypeCreateInfo` in its own body, before the create-info, and its own
timeline block goes: two places that chain the type could differ.

@byhand
Q: A `CommandPool::Create` that makes the pool with flags 0. What is `r`, and what does the layer say?
A: In an app, `VK_SUCCESS`, and the layer reports VUID-vkResetCommandBuffer-commandBuffer-00046, as in Step 6.
Under the tests' messenger `Reset` fails, and so does a test (`renders/mut_13_pool_Create_loses_the_flags.txt`).

**Also required.** Lessons 15 and 36's tests, which `TestEngine.bat 59 upto` runs, check that pools, fences and
semaphores still work. No test makes these calls fail or reads the names: those parts are checked only by reading.

**Write** the four changes.

@nudge
Which local must `Semaphore::Create` declare before it calls `MakeSemaphoreCreateInfo`, and why there?

@mine

@seen Nothing new passes: these are Lessons 15 and 36's functions, and their tests still pass.

## Step 14 · The command pool builder {quick sim=14} `CommandPoolBuilder& SetQueueFamily(uint32_t index);   CommandPoolBuilder& SetResettable(bool resettable);   CommandPoolBuilder& SetTransient(bool transient);   CommandPoolBuilder& SetProtected(bool isProtected);   CommandPoolBuilder& AddFlags(VkCommandPoolCreateFlags flags);   CommandPoolBuilder& AddExtensionStruct(void* structure);   CommandPoolBuilder& SetDebugName(std::string name);   Core::Result<CommandPool> Build(const Devices::Device& device) const;`

`CommandPoolBuilder` (given, in `Command.hpp`) holds a `CommandPoolDesc` and fills it setting by setting, each setter
returning the builder. Three switches each turn one flag on or off: `SetResettable`, `SetTransient`, `SetProtected`.
The first sets `RESET_COMMAND_BUFFER`, on by default because `CommandBuffer::Reset` needs it (Step 6). `Build` makes
the pool.

```
CommandPoolBuilder b;                                // flags RESET_COMMAND_BUFFER, the default
b.SetQueueFamily(3u).SetTransient(true).SetResettable(false);   // flags TRANSIENT: the default bit cleared
b.SetProtected(true);                                // TRANSIENT | PROTECTED
b.AddFlags(VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);   // all three
```

**The contract.** A switch sets its bit for true and clears it for false, the other bits untouched; `AddFlags` only
adds. The other setters store, `AddExtensionStruct` with `AppendExtensionStruct`; `Build` is `CommandPool::Create`.

Further cases, from the tests:

| Calls | `Desc()` |
|---|---|
| `SetProtected(true)` on a new builder | `flags` `RESET_COMMAND_BUFFER \| PROTECTED` |
| `AddFlags(TRANSIENT).AddExtensionStruct(&extra)` on a new builder | `flags` `TRANSIENT \| RESET_COMMAND_BUFFER`; `extensionStructs` `{&extra}` |
| on the GPU, `SetQueueFamily` of the graphics queue's family, `AddFlags(TRANSIENT)`, `Build` | a pool that hands out a primary buffer, with no report |

@byhand
Q: A switch that can only set its bit. What are the flags after the second line?
A: `TRANSIENT | RESET_COMMAND_BUFFER`: `SetResettable(false)` left the default on.
Q: An `AddFlags` that replaces the flags. What are they after the last line?
A: `RESET_COMMAND_BUFFER` alone: the switches' work is gone.

**Also required.** A `Build` that hands `CommandPool::Create` a default description passes every test here: the
graphics family is 0, which is also the default's. A `SetDebugName` that stores nothing passes them too: a test calls
it, and none reads the name. Both are checked only by reading.

**Write** the builder's eight functions.

@details Need a reminder? A cast to the flags' type
With `VkQueueFlagBits one` a parameter, `VkQueueFlags(one)` turns the enumeration into the flags' own type, the 32-bit
unsigned `VkQueueFlags`. Write such a cast with parentheses. `VkQueueFlags{one}`, with braces, does not compile: cl
(MSVC 19.51) stops with error C2397, because braces refuse a narrowing conversion, and a `VkQueueFlagBits` that is not
a constant is one. The pool's flags and their bits are the same.
@end

@nudge
`SetResettable(false)` on a new builder: the bit is on already. What must happen to it, and to the other two bits?

@nudge
To clear one bit, AND the flags with a mask of every bit but that one. Which operator makes that mask from the bit,
and of which type must the bit be first?

@mine

@seen Two tests more: the switches become flags, and `Build` makes a pool that hands out a buffer. The test of the
remaining setters waits for Step 18's `SubmitBuilder`.

## Step 15 · The lifecycle {think sim=15} `bool IsLegalTransition(RecordingState from, RecordingState to) noexcept;`

Whether the specification lets a command buffer go from one state to another (Step 4), for the steps every buffer has.
Two `RecordingState`s (given, in `Command.hpp`) in, a `bool` out: no device.

```
bool a = IsLegalTransition(RecordingState::Initial, RecordingState::Recording);      // true: begin
bool b = IsLegalTransition(RecordingState::Pending, RecordingState::Executable);     // true: its execution completes
bool c = IsLegalTransition(RecordingState::Executable, RecordingState::Recording);   // false: not every pool allows it
bool d = IsLegalTransition(RecordingState::Pending, RecordingState::Initial);        // false: the GPU may be reading it
bool e = IsLegalTransition(RecordingState::Initial, RecordingState::Invalid);        // false: nothing recorded
```

**The contract.** True exactly for the edges of Step 4's figure that every buffer has. Begin on an executable or
invalid buffer, and pending to pending, are left out: the framework never takes them.

Every pair, from on the left, to across the top:

| from | Initial | Recording | Executable | Pending | Invalid |
|---|---|---|---|---|---|
| Initial | yes: a reset | yes | no | no | no |
| Recording | yes | no | yes: an end | no | yes |
| Executable | yes | no | no | yes: a submission | yes |
| Pending | no | no | yes: completion | no | yes: one-time, completed |
| Invalid | yes | no | no | no | no |

@byhand
Q: A version that leaves completion out of the ways into `Executable`. What is `b`?
A: false. A buffer begun without `ONE_TIME_SUBMIT` could never leave pending to run again, which Step 6 measured it
does.
Q: A version that allows a reset from every state. What is `d`?
A: true: a reset of a buffer the GPU may still be reading, Step 5's 00045.
Q: Why is Initial to Invalid false?
A: An initial buffer has recorded nothing, so nothing destroyed under it can make it invalid.

**Write** `IsLegalTransition`, in `Command.cpp`.

@details Need a reminder? A switch that returns
`switch (to) { case RecordingState::Initial: return ...; ... }` returns from each case. Put `return false;` after the
switch: an enumeration can hold a value no case names, and a function that ends without a `return` gives back
nothing defined. cl (MSVC 19.51) does not warn when every enumerator has its case, so nothing reminds you.
@end

@nudge
Read the table by columns: for each state, from which states may a buffer enter it?

@nudge
Which one column has a "no" only for `Pending`?

@mine

@seen Seven tests more: the lifecycle's edges.

## Step 16 · A command buffer that knows its state {think sim=16} `explicit CommandBuffer(VkCommandBuffer handle) noexcept;   VkCommandBuffer Handle() const noexcept;   RecordingState State() const noexcept;   Core::Result<void> Begin(VkCommandBufferUsageFlags usage = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT, const VkCommandBufferInheritanceInfo* inheritance = nullptr);   Core::Result<void> End();   Core::Result<void> Reset(VkCommandBufferResetFlags flags = 0u);   void MarkSubmitted() noexcept;   void MarkComplete() noexcept;`

A `CommandBuffer` holds a `VkCommandBuffer` and the state it is in, which Vulkan never reports (Step 5), starting
`Initial`. It does not own the handle: the pool frees it, as `Command.hpp` says of `CommandBuffer`. `Begin`,
`End` and `Reset` call Vulkan only when the lifecycle allows the step. A submission and a completion happen outside it,
so `MarkSubmitted` and `MarkComplete` tell it. Below, `pool` is a command pool of the graphics family, `word` a
host-visible buffer of one 32-bit word at 0. `fence` is an unsignalled fence, and `submit` a `VkSubmitInfo2` for this
one buffer, filled by hand (Step 18 builds them).

```
CommandBuffer cb(pool.AllocatePrimary().Value());   // State(): Initial
Result<void> early = cb.End();   // InvalidArgument: "End on a initial command buffer: only a recording one can end"
Result<void> begun = cb.Begin();                    // Recording, its usage ONE_TIME_SUBMIT (the default)
vkCmdFillBuffer(cb.Handle(), word.Handle(), 0u, VK_WHOLE_SIZE, 7u);
Result<void> ended = cb.End();                      // Executable
Result<void> again = cb.Begin();    // InvalidArgument: "Begin on a executable command buffer: Reset it first"
Result<void> sent = device.GraphicsQueue().Submit(submit, fence.Handle());   // the GPU has it
cb.MarkSubmitted();                                 // Pending
Result<void> busy = cb.Reset();
    // InvalidArgument: "Reset on a pending command buffer: wait for its execution to complete first"
Result<void> waited = fence.Wait();
cb.MarkComplete();                                  // Invalid: begun with ONE_TIME_SUBMIT; the word is 7
Result<void> stale = cb.Begin();    // InvalidArgument: "Begin on a invalid command buffer: Reset it first"
Result<void> reset = cb.Reset();                    // Initial
```

**The contract.** A step `IsLegalTransition` refuses (for `End`: any state but `Recording`) is `InvalidArgument`, with
no Vulkan call and no change of state; an allowed one calls Vulkan through `FRG_CHECK` and [[moves]] the state. A Mark
out of turn is an `FRG_ASSERT`, and the state stays.

The messages are `Begin on a STATE command buffer: ` then `Reset it first` (executable or invalid) or `only an initial
one can begin` (recording or pending); `End on a STATE command buffer: only a recording one can end`; and `Reset`'s
above. STATE is `initial`, `recording`, `executable`, `pending` or `invalid`. `Begin` keeps its usage: `MarkComplete`
moves to `Invalid` if it held `ONE_TIME_SUBMIT`, else to `Executable`. Further cases, from the tests:

| Calls | Result |
|---|---|
| `MarkSubmitted()` on a new buffer | an assert, "MarkSubmitted on a command buffer that was not executable"; still `Initial` |
| then `MarkComplete()` | a second assert, "MarkComplete on a command buffer that was not pending"; still `Initial` |
| `Begin()` while recording | `Begin on a recording command buffer: only an initial one can begin` |
| begun with `Begin(0u)`, submitted, `Begin()` while pending | `Begin on a pending command buffer: only an initial one can begin` |
| the same buffer completed, twice over | `Executable` each time, and its fill ran each time |

@byhand
Q: A `Reset` that does not ask the lifecycle. What is `busy`, and what does the layer say?
A: In an app, success, and the layer reports VUID-vkResetCommandBuffer-commandBuffer-00045: a reset of a buffer the
GPU may still be reading. Under the tests' messenger the layer stops the call (Step 1), and this mistake fails a test
(`renders/mutations.out`, "16 buffer: reset while pending").
Q: A `Begin` that never keeps its usage. The state after `MarkComplete()`?
A: `Executable`: with no usage kept, nothing says the buffer was one-time.
Q: A `Reset` that calls Vulkan but leaves the state. The state after the last line?
A: `Invalid`, though the buffer is initial again.
Q: A `MarkSubmitted` that moves to `Pending` whatever the state. The first further case?
A: `Pending`, for a buffer that was never submitted.

**Write** the eight functions, in `Command.cpp`.

@details Need a reminder? FRG_CHECK and FRG_ASSERT
`FRG_CHECK(call)` ([Lesson 10](lesson:10)) returns the call's error from the function it is written in.
`FRG_ASSERT(condition, message)` ([Lesson 05](lesson:5#step-18), Step 18) reports a bug when the condition is false; in
the tests a handler counts it and returns, so the code after it still runs.
@end

@nudge
`IsLegalTransition(Pending, Executable)` is true. Why can `End` not ask it?

@nudge
`MarkComplete` happens long after `Begin`. What must `Begin` leave behind for it?

@mine

@seen One test more, the asserts, which needs no GPU. The two GPU tests of `CommandBuffer` wait for Steps 17 and 18:
both submit with `SubmitBuilder`, and one holds its buffer pending with a timeline.

## Step 17 · Timelines {think sim=17} `static Core::Result<TimelineSemaphore> Create(const Devices::Device& device, uint64_t initialValue = 0u);   VkSemaphore Handle() const noexcept;   Core::Result<uint64_t> Value() const;   Core::Result<void> WaitFor(uint64_t value, uint64_t timeoutNanoseconds = UINT64_MAX) const;   Core::Result<void> Signal(uint64_t value);   static Core::Result<Semaphore> CreateTimeline(const Devices::Device& device, uint64_t initialValue = 0u);   Core::Result<void> WaitValue(uint64_t value, uint64_t timeoutNanoseconds = UINT64_MAX) const;   SemaphoreBuilder& SetTimeline(uint64_t initialValue = 0u);   SemaphoreBuilder& AddExtensionStruct(void* structure);`

A `TimelineSemaphore` is always a timeline (Step 7): made at a starting value, it reads its counter, waits for it from
the host, and raises it from the host. It keeps its `VkDevice` beside the handle, because the deleter's copy is private
to `UniqueHandle`. Lesson 36's `Semaphore` gains a timeline form, and its builder two setters. The device was made with
`DeviceBuilder::SetTimelineSemaphores(true)`: without that feature a timeline is invalid.

```
TimelineSemaphore t = TimelineSemaphore::Create(device, 5u).Value();   // a counter at 5
uint64_t now = t.Value().Value();                                       // 5
Result<void> up = t.Signal(7u);                                         // the counter: 7
Result<void> back = t.Signal(7u);       // InvalidArgument: "Signal(7) on a timeline at 7: a timeline only rises"
Result<void> ready = t.WaitFor(7u, 0u);                                 // success: 7 is reached already
Result<void> early = t.WaitFor(8u, 1'000'000u);                         // Timeout after 1 ms; nothing logged
Semaphore s = Semaphore::CreateTimeline(device, 3u).Value();            // IsTimeline(): true
Result<void> three = s.WaitValue(3u, 0u);                               // success
Semaphore binary = Semaphore::Create(device).Value();
Result<void> no = binary.WaitValue(1u, 0u);
    // InvalidArgument: "WaitValue on a binary semaphore: only a timeline has a value to wait for"
```

**The contract.** `Value` is `vkGetSemaphoreCounterValue`; a wait is `vkWaitSemaphores`, where `VK_TIMEOUT` is
`Timeout`, not logged. `Signal` reads the value first and refuses one not above it, with no Vulkan call (Step 8);
`WaitValue` refuses a binary semaphore.

The rest, from the header: `Create` uses Step 12's `MakeSemaphoreCreateInfo`; its failure is `VulkanCallFailed`
naming `vkCreateSemaphore (timeline)`, logged. The deleter destroys the semaphore only when it has a device and a
handle. A failed wait is `DeviceLostDuringWait` for `VK_ERROR_DEVICE_LOST`, else `VulkanCallFailed`, each logged; a
failed read in `Signal` returns its error. `CreateTimeline` is `Create` with `timeline` set; `SetTimeline(v)` sets
`timeline` and `initialValue`. Further cases, from the tests:

| Calls | Result |
|---|---|
| `Signal(5u)` on a timeline at 7 | `InvalidArgument`, "Signal(5) on a timeline at 7: a timeline only rises" |
| then `Signal(8u)` | success; `Value()` 8; no report |
| `WaitValue(4u, 1'000'000u)` on a timeline semaphore at 3 | `Timeout` |
| `SemaphoreBuilder().SetTimeline(40u).AddExtensionStruct(&exportInfo).Desc()` | `timeline`, `initialValue` 40, `extensionStructs` `{&exportInfo}` |

@byhand
Q: A `Create` that never puts the starting value in the description. What is `now`?
A: 0.
Q: A `Signal` that checks and returns success but never calls `vkSignalSemaphore`. What does `t.Value()` give after
`up`?
A: 5. And work held by a GPU wait for 10, released by that `Signal`, never runs: the test of it fails when its
5-second wait for 11 runs out (`renders/mut_17_timeline_Signal_never_calls_Vulkan.txt`).
Q: A wait that logs its `Timeout` at Error. What changes after `early`?
A: One Error record: a "not yet" that the caller asked for, reported as a failure.
Q: Why read the value in `Signal` at all, when the layer reports a value not above it?
A: An app's messenger lets the call through, and this driver then lost the device (Step 8).

**Also required.** No test can lose a device or make `vkCreateSemaphore` fail: a lost device returned as
`VulkanCallFailed` passes every test, so those parts are checked only by reading.

**Write** the nine functions, and the timeline's deleter, in `Sync.cpp`.

@details Need a reminder? A Result of another type
`Result<uint64_t> count = timeline.Value();` holds a value or an error. In a function that returns
`Result<void>`, return `count.GetError()` when it failed: an `Error` converts to any `Result`, a `Result<uint64_t>`
does not.
@end

@nudge
`TimelineSemaphore::WaitFor` and `Semaphore::WaitValue` wait the same way for one semaphore and one value. Where can
that wait be written once?

@nudge
Which of a wait's three results is not a failure?

@mine

@seen Three tests more: on the GPU, a timeline counts and times out, and a host signal that would not raise it is
refused; and Step 12's semaphore chain test, through `SetTimeline`.

## Step 18 · Submissions {quick sim=18} `VkSubmitInfo2 MakeSubmitInfo(const SubmitDesc& desc) noexcept;   SubmitBuilder& AddWait(VkSemaphore semaphore, VkPipelineStageFlags2 stages, uint64_t value = 0u);   SubmitBuilder& AddCommandBuffer(VkCommandBuffer commandBuffer);   SubmitBuilder& AddSignal(VkSemaphore semaphore, VkPipelineStageFlags2 stages, uint64_t value = 0u);   SubmitBuilder& AddFlags(VkSubmitFlags flags);   SubmitBuilder& AddExtensionStruct(void* structure);   Core::Result<void> Submit(const Devices::Queue& queue, VkFence fence = VK_NULL_HANDLE) const;`

`SubmitDesc` (given) keeps Step 9's three lists as vectors. `SubmitBuilder` fills it one entry at a time, in the order
added, and `MakeSubmitInfo` points a `VkSubmitInfo2` at them. A wait or a signal is a `VkSemaphoreSubmitInfo`: the
semaphore, `stageMask`, and a value, which a binary semaphore ignores. The handles here are made up:

```
VkSemaphore imageAvailable = reinterpret_cast<VkSemaphore>(uintptr_t{1});   // made up: nothing reaches the GPU
VkSemaphore timeline = reinterpret_cast<VkSemaphore>(uintptr_t{2});
VkCommandBuffer cb = reinterpret_cast<VkCommandBuffer>(uintptr_t{0x10});
SubmitBuilder b;
b.AddWait(imageAvailable, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT);   // waits: 1, value 0 (a binary one)
b.AddWait(timeline, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, 17u);             // waits: 2, the second for 17
b.AddCommandBuffer(cb).AddSignal(timeline, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 18u);   // one buffer, one signal
b.AddWait(timeline, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 20u);               // an assertion; still 2 waits
VkSubmitInfo2 info = MakeSubmitInfo(b.Desc());
    // waitSemaphoreInfoCount 2, commandBufferInfoCount 1, signalSemaphoreInfoCount 1, each pointing into b.Desc()
```

`Submit` hands `MakeSubmitInfo(Desc())` to Lesson 15's `Queue::Submit` with the fence, and logs a failure once. Under
the tests' messenger (Step 1), with a fence already signalled (Step 9):

```
Fence done = FenceBuilder().SetSignalled(true).Build(device).Value();   // already signalled
Result<void> sent = SubmitBuilder().Submit(device.GraphicsQueue(), done.Handle());
    // VulkanCallFailed, VK_ERROR_VALIDATION_FAILED_EXT: the layer reported 04894, and its answer stopped the call;
    // one Error record in the category "Sync", naming vkQueueSubmit2
```

**The contract.** Each list keeps the order added, every entry with its `sType`; a second wait on one semaphore is
`AssertionFailed("wait once per semaphore", ...)` and not added. `Submit` logs a failure once, at Error, and returns it.

`MakeSubmitInfo` also carries the flags and your structures, as `AddFlags` and `AddExtensionStruct` (with
`AppendExtensionStruct`) left them. The layer's own report is an Error record too, but in the category "Validation"
(the trace above counts it). Further cases on the GPU, from the tests: a fill submitted to wait for 10 on a timeline
at 0 and signal 11 has not run after 50 ms. After `Signal(10u)`, `WaitFor(11u)` succeeds, with the fill's word
written.

@byhand
Q: An `AddSignal` that drops the value. What is `b.Desc().signals[0].value`?
A: 0, where the caller asked for 18.
Q: An `AddWait` that adds every wait. The fourth line?
A: No assertion, and three waits: two waits on one semaphore in one submission.
Q: A `MakeSubmitInfo` that never sets `waitSemaphoreInfoCount`. What is it in `info`?
A: 0, from the zeroed structure: the two waits in the vector are never read, and the GPU waits for nothing.
Q: An `AddCommandBuffer` that adds nothing. The GPU further case?
A: The submission succeeds with no command buffer: the timeline reaches 11, but the word stays 0.

**Write** the seven functions, in `Sync.cpp`.

@details Need a reminder? AssertionFailed
`FRG_ASSERT(condition, message)` calls `AssertionFailed(conditionText, message)` ([Lesson 05](lesson:5#step-18),
Step 18) when the condition is false. Inside a loop that has just found the repeat, calling `AssertionFailed` yourself
says the same.
@end

@nudge
A wait and a signal are the same structure. What small helper serves both `AddWait` and `AddSignal`?

@nudge
`MakeSubmitInfo` points into the description. How long must the description live?

@mine

@seen Seven tests more: the lists and the remaining setters, the failed submission, a timeline raised and waited on
by the GPU, and the two GPU tests of the command buffer's life.

## Step 19 · A compute queue of its own: the family, and the create-infos {quick sim=19} `std::optional<uint32_t> FindSeparateComputeFamily(const std::vector<QueueFamily>& families, uint32_t graphicsFamily) noexcept;   std::vector<VkDeviceQueueCreateInfo> MakeQueueCreateInfos(const DeviceDesc& desc, std::optional<uint32_t> computeFamily);`

Two functions for Step 20's second queue, which need no GPU. `FindSeparateComputeFamily`, in `Queues.cpp`, picks the
family a compute queue of its own comes from, never the graphics family. `MakeQueueCreateInfos`, in `Device.cpp`,
makes the `VkDeviceQueueCreateInfo`s `vkCreateDevice` takes: each names a family, a queue count, and a pointer to one
priority per queue. Your GPU's five families, by your report, then one family like the course's GPU (the tests'
`Integrated()`):

```
std::vector<QueueFamily> rx9070 = {                  // your GPU's five families, from your report
    {0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT | VK_QUEUE_SPARSE_BINDING_BIT, 8u, true},
    {1u, VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT | VK_QUEUE_SPARSE_BINDING_BIT, 8u, false},
    {2u, VK_QUEUE_TRANSFER_BIT | VK_QUEUE_SPARSE_BINDING_BIT, 2u, false},
    {3u, VK_QUEUE_VIDEO_ENCODE_BIT_KHR, 1u, false},
    {4u, VK_QUEUE_VIDEO_DECODE_BIT_KHR, 1u, false}};
std::optional<uint32_t> second = FindSeparateComputeFamily(rx9070, 0u);   // 1: computes without drawing
DeviceDesc desc;                                     // queueFamilyIndex 0, queuePriority 1.0: the defaults
std::vector<VkDeviceQueueCreateInfo> two = MakeQueueCreateInfos(desc, second);
    // 2: family 0, then family 1; queueCount 1 each; both pQueuePriorities &desc.queuePriority
std::vector<QueueFamily> here = {{0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 1u, true}};
std::optional<uint32_t> none = FindSeparateComputeFamily(here, 0u);     // std::nullopt: no other family
std::vector<VkDeviceQueueCreateInfo> one = MakeQueueCreateInfos(desc, none);   // 1: family 0 alone
```

**The contract.** `FindAsyncComputeFamily`'s two passes, skipping `graphicsFamily` in both. The first create-info is the
description's family; a second, a copy for the compute family, only when that has a value other than the first's.

Each create-info is zeroed, with its `sType`, one queue, and the description's own `queuePriority` as its priorities. A
family may be listed once (VUID-VkDeviceCreateInfo-queueFamilyIndex-02802). Further cases, from the tests:

| Call | Result |
|---|---|
| `FindSeparateComputeFamily(three, 0u)`, Step 11's `three` | 1 |
| `FindSeparateComputeFamily(three, 1u)` | 0: family 1 is the device's own, whatever its flags |
| 0 and 1 both draw, 2 computes alone; graphics 0 | 2, though family 1 comes first |
| 0 and 1 both draw; graphics 0, then graphics 1 | 1, then 0 |
| 0 draws; 1 only transfers; graphics 0 | `std::nullopt` |
| an empty list | `std::nullopt` |
| `MakeQueueCreateInfos` of a description of family 2, priority 0.5, and compute family 1 | two: family 2, then 1; both `pQueuePriorities` `&desc.queuePriority`, `pNext` null, `flags` 0 |
| the same with compute family 2 | one |

@byhand
Q: A `FindSeparateComputeFamily` whose first pass forgets to skip the graphics family. The second further case?
A: 1: the device's own family, offered as a second.
Q: One whose fallback forgets to skip it. The fourth further case, graphics 0?
A: 0: the graphics family again, where family 1 would do.
Q: One that returns the graphics family when there is no other. What is `none`?
A: 0, and Step 20's device would ask for family 0 twice.
Q: A `MakeQueueCreateInfos` that adds the second whenever the compute family has a value. The last further case?
A: Two create-infos for family 2, against the rule of VUID-VkDeviceCreateInfo-queueFamilyIndex-02802.

**Write** the two functions.

@details Need a reminder? Copying a structure, and std::optional
`VkDeviceQueueCreateInfo second = first;` copies every member; then change the family. An `std::optional` tests true
when it has a value, and `*computeFamily` is the value.
@end

@nudge
Step 11's compute choice, with one condition more in each pass. Which?

@mine

@seen Three tests more, on made-up families, your GPU's among them.

## Step 20 · The device makes the second queue {think sim=20} `static Core::Result<Device> Create(const Instance& instance, const DeviceDesc& desc);   const Queue& ComputeQueue() const noexcept;   bool HasAsyncComputeQueue() const noexcept;   Core::Result<void> ApplyTo(DeviceBuilder& builder, VkPhysicalDevice gpu);`

Your `Device::Create` ([Lesson 10](lesson:10)) gains a second queue: when `desc.asyncCompute` asks, it reads the GPU's
families with `vkGetPhysicalDeviceQueueFamilyProperties`, called twice as `DescribePhysicalDevice` does
([Lesson 10](lesson:10#step-27), Step 27), and asks Step 19 for a family. `ComputeQueue` gives that queue, or the
graphics queue when there is none. An app asks with `DeviceFeatureSet::AsyncCompute()`, which `ApplyTo`
([Lesson 10](lesson:10#step-37), Step 37) passes to the builder. On this GPU, one family:

```
Device plain = DeviceBuilder().SetPresentRequired(false).Build(instance).Value();
bool own = plain.HasAsyncComputeQueue();                   // false: not asked for
Device asked = DeviceBuilder().SetPresentRequired(false).SetAsyncCompute(true).Build(instance).Value();
    // log: "Device created: llvmpipe (LLVM 21.1.7, 256 bits), 0 extensions, queue family 0"
bool second = asked.HasAsyncComputeQueue();                // false: this GPU has one family
VkQueue compute = asked.ComputeQueue().Handle();           // the graphics queue's handle
DeviceFeatureSet set;
set.AsyncCompute();
DeviceBuilder builder;
Result<void> applied = set.ApplyTo(builder, asked.PhysicalHandle());   // builder.Desc().asyncCompute: true
```

**The contract.** Asked, and given a family, `Create` gives `vkCreateDevice` both create-infos, keeps queue 0 of that
family, and ends its Info line `, compute queue family N`. `ComputeQueue()` is never a null handle;
`HasAsyncComputeQueue()` says whether the two differ. `ApplyTo` passes the wish on.

The list `Create` builds from Vulkan's report sets `supportsPresent` to false: no choice made from it needs presenting.
A GPU with no other family is not an error.

@byhand
Q: A `HasAsyncComputeQueue` that always says yes. What is `own`?
A: true, for a device that never asked: an app would hand resources between "two" families that are one.
Q: A `ComputeQueue` that returns its own member, whatever it holds. What is `compute`?
A: `VK_NULL_HANDLE`: there is no compute queue of its own here.
Q: An `ApplyTo` that forgets `SetAsyncCompute`. The last line?
A: `builder.Desc().asyncCompute` stays false: the app asked, and the device never hears it.

**Also required.** On this GPU no family is found either way. So the second create-info, the fetch of its queue and
`Create`'s choice of family run only on a GPU with another family. The tests check them there; here they are checked
only by reading. A `Create` that never looks, or looks without being asked, passes every test here.

**Write** the changes to `Create` and `ApplyTo`, and the two accessors.

@details Need a reminder? A vector's data for Vulkan
Vulkan takes an array as a count and a pointer: a `std::vector`'s `size()`, cast to `uint32_t`, and its `data()`.
Keep the vector in a local: it must live until `vkCreateDevice` returns.
@end

@nudge
`vkGetDeviceQueue` gives only a queue the device was made with. Which family's queue 0 can you fetch, and when?

@nudge
What should `ComputeQueue()` give an app on a GPU like this one, so the same code runs everywhere?

@mine Only the queues part of `Create` and its log line changed; the rest is Lesson 45's, shown whole.

@seen All 37.

# Run the tests

## Step 21 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 59
TestEngine.bat 59 upto
```

@tests
The ordinary life is begin, end, submit, and back to executable | Step 4's four edges
A one-time buffer becomes invalid when it completes, and only a reset brings it back | Step 6
A buffer that is recording or recorded cannot simply begin again | no implicit reset
Only an ended buffer is submitted | Step 5's 03874
Only its completion takes a buffer out of pending | Step 5's three
A reset is allowed from every state but pending | the reset edges
Only a buffer with something recorded can become invalid | none from Initial
A timeline wait below the current value is already satisfied | given
A wait beyond anything queued can never complete | given
A dedicated compute family is preferred over the graphics one | the first pass
With no dedicated family, compute falls back rather than failing | the second pass
With no compute family at all, there is no answer | `std::nullopt`
A dedicated transfer family is preferred | the first pass
Any graphics or compute family can transfer, whether it says so or not | Step 2's optional bit
Graphics and present are one question, not two | Lesson 06's question
Ownership transfer is needed only across families, and only when exclusive | given
A compute queue of its own comes from another family, one without graphics first | never the graphics family
Without a family of compute alone, another family with compute will do; with none, there is no second queue | the fallback, then `std::nullopt`
The queue create-infos ask for one queue of each family, the graphics family's first | one or two, and your GPU's five families
Asking for a compute queue of its own is off until asked, and asks for compute as well | given
A command pool's switches become its flags | set and clear
Buffers are allocated primary or secondary, and begun with their usage | two create-infos
A fence can start signalled, and carry structures of yours | the fence's
A timeline semaphore chains its type first; a binary one does not | the chain
A submission lists its waits, command buffers and signals, in order | the three lists
A timeline counts, is raised from the host, and a wait that runs out is not an error | on the GPU
A host signal that does not raise the timeline is refused before Vulkan sees it | Step 8
The GPU raises a timeline through SubmitBuilder, and the CPU waits for exactly that value | a GPU signal
A GPU wait holds work back until the host raises the timeline | Step 7, as a test
A command buffer's state follows its life, and a step it does not have is refused | on the GPU
A buffer begun without ONE_TIME_SUBMIT is executable again when it completes, and runs again | Step 6, as a test
Marking a step a buffer did not take is a bug, and changes nothing | the two asserts
A submission that fails says so once, at Error | Step 9
The remaining submit and command pool setters land in the description | every setter
CommandPoolBuilder builds a pool that hands out command buffers | `Build`
ApplyTo passes the wish for a compute queue of its own to the builder | the app's one call
Asked for, the device has a compute queue of another family where the GPU has one, and the graphics queue where not | here, the graphics queue

**Done when** all 37 pass, and `TestEngine.bat 59 upto` passes too. Ten need a GPU; on a machine without one they are
skipped, and say so. The failed-submission test is skipped when the validation layer is not installed: then nothing
reports the mistake it makes.

@details Deeper: how the tests themselves were tested
81 wrong versions of the reference engine's code for this lesson, each one mistake against a rule of Steps 11 to 20,
were run through `TestEngine.bat 59` (`renders/mutations.py`, `renders/mutations.out`). 73 fail at least one of the
37 tests. One of them, a timeline that does not keep its device, {os|ends the whole run: the loader prints
`vkGetSemaphoreCounterValue: Invalid device`, and the test program stops with exit code -1073740791 (0xC0000409)
before any summary (`renders/mut_17_timeline_device_not_kept.txt`)|crashes its test, and the run stops there: 25 tests pass, and 11 are not run}. 8 pass all 37, and the steps say so where they
belong:

- a fence's failed `Create` not logged (Step 13);
- a `Build` with a default description (Step 14);
- a lost device returned as `VulkanCallFailed` (Step 17);
- five changes to `Create`'s second queue, which a GPU with one family never reaches (Step 20).
@end

@box At work
A renderer that uses several queues is easiest to get right when it decides the families once, at start-up, and writes
down for each resource which family uses it when. Timelines carry the order between queues; a frame's number is the
value. The bugs are the ones measured here and the one that could not be:

- a submission that was invalid but ran;
- a reset of a buffer still in flight;
- an exclusive resource used on a second family without its hand-over, which shows only on a device whose families
  really are different hardware.

Test the choices with made-up devices, as these tests do, and run on a device with more than one family before
trusting the hand-overs.
@end

# Going deeper

@details How far a timeline may run ahead
Line 3 of `renders/make.out` is this driver's `maxTimelineSemaphoreValueDifference`: 18446744073709551615, which is
2⁶⁴ − 1 (arithmetic), the largest a 64-bit counter holds. It bounds the distance between a timeline's value and
any signal or wait pending on it. A frame counter that rises by one a frame never comes near it; a driver may give less,
and the specification's least is 2³¹ − 1.
@end

# Where this shows up next

- [Lesson 60](lesson:60) gives each recording thread its own command pool.
- [Lesson 70](lesson:70)'s two apps give their compute work to `ComputeQueue()`: a queue of its own on a GPU with a
  family for it, the graphics queue here. Where the two families differ, one app makes an image for both
  (`CONCURRENT`), and the other hands a buffer between them with Step 3's ownership transfers.
