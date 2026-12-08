lesson: 59
title: Multi-queue submission
emoji: 🚦
kind: Engine
time: about three and a half hours: ten minutes of warm-up, fifty of reading with measurements, then ten steps, each checked.

# Warm-up

One fixit from Lesson 58, about ten minutes. A colleague's group sums come out at about half: before you open a hint,
say which of a group's 64 values their tree never reads.

@fixit 58a

# Before you start

@outcome
Everything a submission is made of, and what can go to more than one queue. Which queue family to use for drawing, for
compute beside it, and for uploads; when a resource that moves between families has to be handed over. A command
buffer's life as the specification draws it, and a framework that keeps track of it, because Vulkan
never says. Timeline
semaphores, a counter that the GPU and the CPU both raise and wait on, and submissions built from their three lists.
Measured first, on the course's GPU: its queue families, what the validation layer and the driver say to eight steps of a
command buffer's life that are not allowed, a GPU wait for a value nothing has signalled yet, a timeline signalled
backwards, and a binary semaphore waited on with nothing to signal it. The framework gains 46 functions in five
files: the family choices, the create-infos, the command pool builder, the lifecycle and `CommandBuffer`, timelines,
`SubmitBuilder`, and a second queue: your `Device` makes a compute queue of its own, of another family, where the GPU
has one, and gives the graphics queue for compute work where it has not. 37 tests, 10 of which need a GPU.

**Time:** about three and a half hours: ten minutes of warm-up, fifty of reading with measurements, then ten steps, each
checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One family, one queue, here {background}

A GPU's queues come in families (Lesson 06), and a family's flags say which work its queues take: `GRAPHICS`,
`COMPUTE`, `TRANSFER`. A device made with queues of two families can be given work on both at once, and that is what
this lesson's title means. The course's GPU, measured (`renders/measure59.cpp`, run by `renders/make.sh`; what it
printed, the loader's notices aside, is in `renders/make.out`), with the validation layer 1.4.357 on lavapipe
(llvmpipe, a software GPU; Vulkan 1.4.318):

@terminal renders/make.out 1-6

One family, and one queue in it. A device that asks for two queues of it gets `VK_SUCCESS` from the driver and a
validation error from the layer: `queueCount` "must be less than or equal to the queueCount member" the family
reports. So on this GPU there is no second queue to give work to. This lesson writes what chooses and feeds other
queues, and, in Steps 19 and 20, a `Device` that makes a second queue, for compute, of another family where the GPU
has one. Your GPU, an AMD Radeon RX 9070 XT, has one: its family 1 computes and transfers without drawing (the report
you sent lists five families). Here there is no other family, so the device keeps its one queue, and the tests check
the two-family case on made-up families. Work on two queues at once was not measured, because it cannot be here.

One thing about how these runs were made. The program's messenger answers `VK_FALSE`, as the specification asks of an
application and as FRG's own does ([Lesson 10](lesson:10#step-24), Step 24): the layer reports a call and still lets it
reach the driver, which is how these runs see what the driver does with it. The tests' own messenger (in
`tests/GpuDevice.hpp`) answers `VK_TRUE`, and then the layer, 1.4.357, stops each call it reports: the call returns
`VK_ERROR_VALIDATION_FAILED_EXT`, and the driver never sees it. `make.sh` runs every case that way too, into
`renders/make_stop.out`. There the device that asks for two queues is not made at all:

@terminal renders/make_stop.out 4-6

## Step 2 · Choosing a family, on a device that has several {background}

A device with several families offers a choice, and each kind of work has a best one. Drawing and presenting want one
family that does both, the question Lesson 06, Step 2 asked of each family: two families, one that draws and one that
presents, would need two queues and a hand-over between them. Compute beside the drawing wants a family without
`GRAPHICS`: its queues are not the graphics family's, so its work can run while the frame is drawn. Uploads want a
family that only transfers, so copies stay off the frame's queue.

@figure families

Each choice has a fallback. A device with no family of compute alone may still have compute in its graphics family;
and the specification allows transfer commands on every graphics or compute queue: "All commands that are allowed on a
queue that supports transfer operations are also allowed on a queue that supports either graphics or compute
operations", so "reporting the VK_QUEUE_TRANSFER_BIT capability separately for that queue family is optional". A search
for the bit alone can miss a family that transfers perfectly well. And a device need not have compute at all: the
specification promises a family with graphics and compute on "at least one physical device" of an implementation that
has graphics, not on every one.

## Step 3 · A resource that moves between families {background}

An image or buffer made with `VK_SHARING_MODE_EXCLUSIVE` belongs to one queue family at a time. [[Moving]] it to another
takes a queue family ownership transfer: a release barrier on a queue of the first family and a matching acquire on a
queue of the second. Taken without one, the specification says, its contents "are undefined". A resource made with
`VK_SHARING_MODE_CONCURRENT`, for a list of families, needs no transfer, and "may result in lower performance access"
than an exclusive one. `NeedsOwnershipTransfer`, given in `Queues.hpp`, is that rule: different families, and
exclusive.

On the course's GPU every queue is family 0's, so the question never comes up, and a missing transfer could not show
here even if one were needed. The rule is tested; a transfer was not run. Where Step 20's device has a compute queue of
its own, its family differs from the graphics queue's, and the question is real: `HasAsyncComputeQueue` says so.

## Step 4 · A command buffer's life {background}

The specification (Vulkan-Docs 1.4.357) gives a command buffer five states. Allocated, it is initial. `vkBeginCommandBuffer` makes it
recording; `vkEndCommandBuffer`, executable; a submission, pending. "Once commands in the command buffer have completed all
execution, the command buffer is immediately in either the executable state, or in the invalid state if it was recorded
with the VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT flag". A reset, by `vkResetCommandBuffer` or the pool's, discards what was recorded and makes it initial again,
from any state but pending. And a buffer that is not pending becomes invalid "if any memory or object ... that may be
accessed when the command buffer is accessed (e.g. an object bound to the command buffer) is destroyed or freed"; a
buffer in the invalid state "can be reset or freed".

@figure lifecycle

Two edges belong only to some buffers. A begin on an executable or invalid buffer resets it first, but only "if ... the
command buffer was allocated from a command pool with the VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT flag set".
And a buffer begun with `SIMULTANEOUS_USE` "can be resubmitted ... while it is in the pending state". Every other
step is not allowed.

## Step 5 · Measured: the steps that are not allowed {background}

Each case in a new device of its own, with the validation layer on. A buffer is kept pending for certain by submitting
it to wait for a value of a timeline semaphore, a counter that the host raises only after the step measured (Step 7 explains
timelines):

@terminal renders/make.out 7-22

The driver returned `VK_SUCCESS` to every one, and ran the buffer that was still recording: its fill wrote 7. Only the
layer said anything. Without the layer, nothing tells you a buffer was reset while the GPU may still be reading it;
and Vulkan has no call that says which state a buffer is in. So the framework keeps the state itself, and refuses a step
the lifecycle does not have before Vulkan sees it.

Under the tests' messenger (Step 1) the layer stops these calls instead: each returns `VK_ERROR_VALIDATION_FAILED_EXT`,
and the buffer that was still recording never runs:

@terminal renders/make_stop.out 10-13

That is how a test sees such a mistake: as a call that failed. An app's messenger lets the call through, so in an app
the layer's report is all there is.

## Step 6 · Measured: what completion leaves {background}

Each in a new device again: one buffer begun with `ONE_TIME_SUBMIT` and one without, each submitted, waited for, and
submitted again; then a begin on an executable buffer, with and without the pool's `RESET_COMMAND_BUFFER`, and a reset without it:

@terminal renders/make.out 23-42

The one-time buffer, submitted again, drew the layer's "single submit" error, and this driver ran it a second time
anyway. The other was executable again, as the specification says, and ran again with no error at all: a buffer
recorded once can be submitted every frame. The begin without the pool's flag drew 00050; the reset without it, 00046.
So FRG's `CommandBuffer` never relies on Begin's implicit reset: `Begin` on an executable or invalid buffer is
refused, and the caller calls `Reset` first. And it treats a one-time buffer that has run as invalid.

The driver ran the one-time buffer again because this program's messenger let the call through (Step 1). Under the
tests' messenger the layer stops that second submission, and the word is not written again
(`renders/make_stop.out`):

@terminal renders/make_stop.out 23-27

The begin and the reset without the pool's flag are stopped the same way: each returns
`VK_ERROR_VALIDATION_FAILED_EXT` (lines 37 to 42 of that file).

## Step 7 · A counter instead of a yes or no {background}

A fence is signalled or not, and a binary semaphore too: one signal, waited on once. A timeline semaphore holds a 64-bit
counter that only rises. A submission can wait for it to reach a value before it starts, and set it to a value when it
ends; the host can read it, raise it, and wait for a value. Here the largest difference the driver allows between its
value and any pending signal or wait is 2⁶⁴ − 1 (line 3). Frame N's work sets it to N; reusing frame N's resources waits for N:
one object for the whole run, and nothing to reset.

A timeline's wait may be submitted before anything signals the value it waits for. Measured: a fill submitted to wait
for 10 and then signal 11, on a timeline at 0. The fill writes 19, so a word of 19 means it ran:

@terminal renders/make.out 43-46

@figure timeline

Two hundred milliseconds later it had not run; when the host signalled 10, it ran, and its submission set 11. A host
wait that runs out of time is not a failure but an answer, "not yet", as Lesson 15's fence wait is:

@terminal renders/make.out 57-59

## Step 8 · Measured: two ways a timeline and a semaphore go wrong {background}

A host signal must be "greater than the current value of the semaphore". Signalled with 5, and with 7, when it is at 7:

@terminal renders/make.out 47-56

Both times this driver lost the device: `vkSignalSemaphore` returned `VK_ERROR_DEVICE_LOST`, and the next call on the
device, the read of the value, failed the same way (the 0 printed is the program's own, from a read that failed). A
lost device is the end of everything made from it. Under the tests' messenger (Step 1) the layer stops both calls
instead, and the timeline still reads 7 (`renders/make_stop.out`); but an app's messenger lets them through, as this
run did, and the driver loses the device. So FRG's `Signal` reads the value first, and refuses a value not above it.

A binary semaphore is the other way round: its wait may not be submitted before its signal. The specification requires
the wait to "reference a semaphore signal operation that has been submitted for execution". Waited on with no signal
submitted:

@terminal renders/make.out 60-62

The layer reported 03873, and then `vkQueueSubmit2` itself never returned: its result line was never printed, and the
process was stopped after 5 seconds. (Under the tests' messenger the layer stops that submission, which returns
`VK_ERROR_VALIDATION_FAILED_EXT`, and nothing hangs: `renders/make_stop.out`, lines 58 to 61. Its line 62 is the
layer's VUID-vkDestroyDevice-device-05137: the measuring program ends that case with objects of the device still alive,
which is the program's untidiness and no part of the measurement.) A timeline's wait for a value nothing will ever signal has nothing to end it
either: Step 7's wait held until the host signalled, and only that ended it. `TimelineWaitIsSatisfiable`, given in
`Sync.hpp`, is the check worth making before such a wait is submitted.

## Step 9 · A submission's three lists {background}

`vkQueueSubmit2` takes a `VkSubmitInfo2`: the semaphores to wait for, each with the stages it holds back and a value
for a timeline; the command buffers, in order; the semaphores to signal, each with the stages it follows. And a fence,
for the CPU.

@figure submission

A submission is also where mistakes arrive. Submitted with a fence that is already signalled:

@terminal renders/make.out 63-65

`VK_SUCCESS` from the driver again, and 04894 from the layer: "fence must be unsignaled". FRG's `Queue::Submit`
([Lesson 15](lesson:15#step-16)) returns an error either way. Where the call goes through (no messenger stops it, as when an app runs), the
`FRG_CHECK` inside `Submit` ([Lesson 10](lesson:10#step-6), Step 6) turns the layer's report into `ValidationFailed`. Under the tests' messenger,
which stops the call, it is `VulkanCallFailed`, with `VK_ERROR_VALIDATION_FAILED_EXT`: that is what Step 18's
failed-submission test gets (measured: `renders/probe_submit.out`). This lesson's `SubmitBuilder::Submit` logs the error once, at Error, because a submission
is where a lost device shows first too.

# Part 2 · Where the code goes

## Step 10 · Five files {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Devices/Queues.cpp` (new) | `FindGraphicsFamily`, `FindAsyncComputeFamily`, `FindTransferFamily`; `FindSeparateComputeFamily` | 11, 19 |
| `frg/src/Commands/Command.cpp` (yours, from Lesson 15) | three create-infos; `CommandPool::Create` and `AllocateBuffers` changed; `CommandPoolBuilder`; `IsLegalTransition`; `CommandBuffer` | 12 to 16 |
| `frg/src/Sync/Sync.cpp` (yours, from Lessons 15 and 36) | two create-infos; `Fence::Create` and `Semaphore::Create` changed; timelines; `MakeSubmitInfo` and `SubmitBuilder` | 12, 13, 17, 18 |
| `frg/src/Devices/Device.cpp` (yours, from Lesson 10) | `MakeQueueCreateInfos`; `Device::Create` changed; `ComputeQueue`, `HasAsyncComputeQueue` | 19, 20 |
| `frg/src/Devices/DeviceFeatureSet.cpp` (yours, from Lesson 10) | `ApplyTo` changed | 20 |

Each file's functions go inside its module's namespace: `FRG::Devices`, `FRG::Commands` and `FRG::Sync`
(frg/src/README.md: every `.cpp` puts its definitions in its module's namespace, and names the other modules it uses
with `using namespace` lines above it). `Queues.cpp` starts as that README shows: the module's `Pch.hpp`, then its own
header, `Devices/Queues.hpp`. Its four functions use nothing of another module, so it needs no `using` line.
`Command.cpp` and `Sync.cpp` already have at their top everything this lesson uses, from Lesson 15: the device's header
and `Devices/FeatureChain.hpp` (for `LinkExtensionStructs` and `AppendExtensionStruct`), the log's, the `using` lines
for `FRG::Core` and `FRG::Devices`, and each file's log category, given by `FRG_LOG_CATEGORY_FILE`: Command in one, Sync in the other.
`Device.cpp` needs one header more, `Devices/Queues.hpp`, for `QueueFamily` and `FindSeparateComputeFamily`, which
Step 20 uses; it is in `FRG::Devices` already, as is `DeviceFeatureSet.cpp`, which needs nothing new.

`Queues.hpp`, `Command.hpp` and `Sync.hpp` are given, with every structure; so are `DeviceDesc`'s `asyncCompute`,
`DeviceBuilder::SetAsyncCompute`, and `DeviceFeatureSet`'s `AsyncCompute` and `WantsAsyncCompute`, in the device's
headers. Run `TestEngine.bat 59` (Linux: `./TestEngine.sh 59`) before writing anything. Four tests pass already: the
two of `TimelineWaitIsSatisfiable`, the one of `NeedsOwnershipTransfer`, and the one of the switches above, which the
headers give. One fails: "ApplyTo passes the wish for a compute queue of its own to the builder", because your
`ApplyTo` from Lesson 10 does not pass it yet (Step 20). 32 wait, for 46 functions, each named with the file it goes
in:

@terminal sim/step-0.txt 93-147

Twenty-seven of the tests need no GPU; ten need one.

# Part 3 · Build it

## Step 11 · Choosing families {quick} `std::optional<uint32_t> FindGraphicsFamily(const std::vector<QueueFamily>& families) noexcept;   std::optional<uint32_t> FindAsyncComputeFamily(const std::vector<QueueFamily>& families) noexcept;   std::optional<uint32_t> FindTransferFamily(const std::vector<QueueFamily>& families) noexcept;`

@job
The three choices of Step 2, each made over the families a device reported (a `QueueFamily` is an index, the flags,
the queue count, and whether it can present), each answering with the chosen family's index, or with `std::nullopt`
when no family will do. `FindGraphicsFamily` finds one family that both draws and presents. `FindAsyncComputeFamily`
finds a family for compute, best one apart from the graphics family. `FindTransferFamily` finds a family for copies,
best one that does nothing else. They go in `frg/src/Devices/Queues.cpp`, a new file.

@idea
1. **A walk over what the device reported.** A `QueueFamily` (given, in `Queues.hpp`) is one family as a device
   reported it: its index, its flags (`GRAPHICS`, `COMPUTE`, `TRANSFER` and others), how many queues it has, and
   whether it can present. Each choice walks that list in order, and answers with the chosen family's index.
2. **Graphics is one question.** Drawing and presenting belong in one family, so that the frame needs one queue and no
   hand-over between families (Step 2). So there is one pass, and a family qualifies only with both: `GRAPHICS` in its
   flags and `supportsPresent`. It is the question [Lesson 06](lesson:6#step-2), Step 2 asked of each family.
3. **Compute and copies: the best kind first.** Each has a best answer: compute in a family without `GRAPHICS`, whose
   queues are not the frame's, so its work can run while the frame is drawn; copies in a family that does nothing
   else. The first pass looks through every family for that kind only. A single pass that stopped at the first family
   able to do the work would often return the graphics family while a better one sits later in the list.
4. **Then the fallback.** Only when no family of the best kind exists does a second pass take the first family that can
   do the work at all: any family with `COMPUTE`; for copies, any with `TRANSFER`, `GRAPHICS` or `COMPUTE`, because
   every graphics or compute queue takes transfer commands, whether or not its family reports `TRANSFER` (Step 2). The
   fallback may be the graphics family itself: the answer is an index, not a yes or no, so the caller can compare it
   with `FindGraphicsFamily`'s, as the header says. The figure is the two passes.
5. **No answer is an answer.** A device need not have compute at all (Step 2), and an index that does not exist is
   worse than none: after the last pass comes `std::nullopt`. A search over a list cannot fail, so all three are
   `noexcept`, as the header declares them.

@figure two_pass

@plan
1. In the new `Queues.cpp`, inside the module's namespace, `FRG::Devices`. `FindGraphicsFamily`: go through the
   families in order, and return the index of the first whose flags have `VK_QUEUE_GRAPHICS_BIT` and whose
   `supportsPresent` is true. After the loop, return `std::nullopt`.
2. `FindAsyncComputeFamily`: a first pass returns the index of the first family with `VK_QUEUE_COMPUTE_BIT` and
   without `VK_QUEUE_GRAPHICS_BIT`. A second pass returns the first with `VK_QUEUE_COMPUTE_BIT`. Then `std::nullopt`.
3. `FindTransferFamily`: a first pass returns the first family with `VK_QUEUE_TRANSFER_BIT` and neither
   `VK_QUEUE_GRAPHICS_BIT` nor `VK_QUEUE_COMPUTE_BIT`. A second pass returns the first with any of the three. Then
   `std::nullopt`.

@rules
graphics: the first family with `GRAPHICS` in its flags and `supportsPresent`, both in the one family | the header: "the first with GRAPHICS and supportsPresent"; Step 2: drawing and presenting in one family, not a family for each. The test expects family 0 of a made-up device with three families; none when that family cannot present; and family 1 when family 0 presents but has no `GRAPHICS`. A family that only draws, and one that only presents, each taken, are each caught (renders/mutations.out).
compute: first a family with `COMPUTE` and without `GRAPHICS`; failing that, any family with `COMPUTE` | the header's "What must hold". The test expects family 1 of the three-family device, whose family 0 has `COMPUTE` too and comes first; and family 0 of a device with one family that does everything. A single pass is caught (renders/mutations.out).
copies: first a family with `TRANSFER` and neither `GRAPHICS` nor `COMPUTE`; failing that, any family with `TRANSFER`, `GRAPHICS` or `COMPUTE` | the header; Step 2: reporting `TRANSFER` is optional for graphics and compute families, and they take copies anyway. The test expects family 2 of the three-family device (family 1, compute and transfer, is not a family of copies alone); family 0 of a family with `GRAPHICS` and `COMPUTE` but no `TRANSFER` bit; family 1 after a family of `SPARSE_BINDING` alone, when family 1 has `COMPUTE` alone. A fallback by the `TRANSFER` bit alone, and a family of compute and transfer taken as one of copies alone, are each caught (renders/mutations.out).
no family that can do the work is `std::nullopt` | the header: "None when no family has it", and for copies "None when no family can"; a device need not have compute at all. The test expects none for compute on a family of graphics and transfer, and on an empty list; and none for copies on a family of `SPARSE_BINDING` alone. Family 0 given when no family has compute is caught (renders/mutations.out).

@checks

@hint
`family.flags & VK_QUEUE_COMPUTE_BIT` tests one bit. "Neither of two" is the flags ANDed with both bits being 0; "any
of three" is the flags ANDed with the three being not 0. Each pass is a range-for that returns `family.index` the
moment a family qualifies; `return std::nullopt;` comes after the last pass.

@pseudo
FindGraphicsFamily(families):
    for each family: if GRAPHICS and supportsPresent: its index
    none: nullopt

FindAsyncComputeFamily(families):
    for each family: if COMPUTE and not GRAPHICS: its index
    for each family: if COMPUTE: its index
    none: nullopt

FindTransferFamily(families):
    for each family:
        if TRANSFER and neither GRAPHICS nor COMPUTE: its index
    for each family:
        if TRANSFER or GRAPHICS or COMPUTE: its index
    none: nullopt

@mine

@seen

## Step 12 · The create-infos {quick} `VkCommandPoolCreateInfo MakeCommandPoolCreateInfo(const CommandPoolDesc& desc) noexcept;   VkCommandBufferAllocateInfo MakeCommandBufferAllocateInfo(VkCommandPool pool, VkCommandBufferLevel level, uint32_t count) noexcept;   VkCommandBufferBeginInfo MakeCommandBufferBeginInfo(VkCommandBufferUsageFlags usage, const VkCommandBufferInheritanceInfo* inheritance = nullptr) noexcept;   VkFenceCreateInfo MakeFenceCreateInfo(const FenceDesc& desc) noexcept;   VkSemaphoreCreateInfo MakeSemaphoreCreateInfo(const SemaphoreDesc& desc, VkSemaphoreTypeCreateInfo& typeStorage) noexcept;`

@job
Five functions that each fill one Vulkan structure from what they are given, with no device and no Vulkan call: a
command pool's create-info, a command buffer's allocate-info and begin-info, in `Command.cpp`; a fence's and a
semaphore's create-info, in `Sync.cpp`. For a timeline semaphore, `MakeSemaphoreCreateInfo` also fills the
`VkSemaphoreTypeCreateInfo` it is handed, and points the create-info at it. None can fail.

@idea
1. **A translation, field by field.** Each function fills one Vulkan structure from what it is given, as
   [Lesson 15](lesson:15#step-10)'s `MakeBufferCreateInfo` did (Step 10). Written once, as functions, the fields are
   tested with no device, and the code that makes the objects (Step 13) cannot fill them differently.
2. **Zeroed, with its own sType.** Vulkan reads every member of a structure, so a member not named must be 0, not
   whatever was on the stack: `{}` zeroes it. And each structure's `sType` must name its own type, as the
   specification requires of every structure.
3. **Your structures, through `pNext`.** A description's list of your structures becomes a chain with
   `LinkExtensionStructs` ([Lesson 06](lesson:6#step-14), Step 14), which gives the first of them, or null when the
   list is empty. The pool's, the fence's and the semaphore's create-infos carry it.
4. **Four plain ones.** The pool's: the flags and the queue family of its description. The allocate-info: the pool, the
   level and the count, as given. The begin-info: the usage as its flags, and the inheritance pointer as given, null
   for a primary buffer. The fence's: `VK_FENCE_CREATE_SIGNALED_BIT` exactly when the description asks for a signalled
   start, and no flag otherwise.
5. **The semaphore: a timeline's type goes first.** A timeline is a semaphore whose chain holds a
   `VkSemaphoreTypeCreateInfo` that says `VK_SEMAPHORE_TYPE_TIMELINE` and the starting value. FRG chains it first (the
   test expects it there), and your structures follow it. A binary semaphore's create-info points straight at your structures, and the type structure is neither chained
   nor touched. The figure is the two chains.
6. **The caller keeps the type structure.** The create-info only points at it, so it must live until
   `vkCreateSemaphore` has read it. A structure inside the returned value would not do: a copy of the create-info would
   point at the original's member, the trap of [Lesson 11](lesson:11#step-6), Step 6. So the caller hands it in,
   `typeStorage`, and the header says why.
7. **Nothing can fail.** Filling fields cannot fail, so all five are `noexcept`, as the header declares them.

@figure type_chain

@plan
1. In `Command.cpp`, `MakeCommandPoolCreateInfo`: a zeroed `VkCommandPoolCreateInfo` with the sType
   `VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO`, its `pNext` what `LinkExtensionStructs` gives for the description's
   structures, and the description's flags and queue family. Return it.
2. `MakeCommandBufferAllocateInfo`: a zeroed `VkCommandBufferAllocateInfo` with the sType
   `VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO`, and the pool, the level and the count given.
3. `MakeCommandBufferBeginInfo`: a zeroed `VkCommandBufferBeginInfo` with the sType
   `VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO`, the usage as its flags, and the inheritance pointer given.
4. In `Sync.cpp`, `MakeFenceCreateInfo`: a zeroed `VkFenceCreateInfo` with the sType
   `VK_STRUCTURE_TYPE_FENCE_CREATE_INFO`, its `pNext` the chain of the description's structures, and the flags
   `VK_FENCE_CREATE_SIGNALED_BIT` when the description's signalled flag is set, `0u` otherwise.
5. `MakeSemaphoreCreateInfo`: a zeroed `VkSemaphoreCreateInfo` with the sType
   `VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO`, its `pNext` the chain of the description's structures.
6. If the description asks for a timeline: set the type storage to zero; give it the sType
   `VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO`, its `pNext` the chain the create-info has, the type
   `VK_SEMAPHORE_TYPE_TIMELINE` and the description's starting value; then point the create-info's `pNext` at the
   type storage. For a binary semaphore, leave the storage alone.
7. Return the create-info.

@rules
the pool's create-info: its sType, `flags` the description's flags, `queueFamilyIndex` the description's family, `pNext` the chain of its structures | the header: "The VkCommandPoolCreateInfo desc describes"; the specification requires each structure's own sType (VUID-VkCommandPoolCreateInfo-sType-sType, and the like for the others). The pool test reads the sType and all three, and that the default description's flags are `RESET_COMMAND_BUFFER`. The family lost, the chain lost, and the sType left out are each caught (renders/mutations.out).
the allocate-info: `commandPool`, `level` and `commandBufferCount` from the three arguments | the header: "The allocate-info for count buffers of level from pool". The test reads all three, for 4 secondary buffers. A count of 1 whatever was asked is caught (renders/mutations.out).
the begin-info: `flags` is the usage, as given, and `pInheritanceInfo` the inheritance pointer | the header: the usage and, "for a secondary buffer, inheritance". The test gives `RENDER_PASS_CONTINUE` with `SIMULTANEOUS_USE`, and an inheritance structure, and reads both back. The inheritance lost is caught (renders/mutations.out).
the fence's create-info: `VK_FENCE_CREATE_SIGNALED_BIT` exactly when the description's signalled flag is set, and `pNext` the chain of its structures | the header: "the SIGNALED flag when asked, your structures in pNext". The test asks for a signalled fence with an export structure, and for a default one, whose flags must be 0. The signalled flag ignored is caught (renders/mutations.out).
a timeline's create-info points at `typeStorage`, filled with `VK_SEMAPHORE_TYPE_TIMELINE` and the starting value, whose `pNext` is your chain | the header: for a timeline, typeStorage "is filled — TIMELINE and the initial value — and chained first, your structures after it". The test expects the create-info to point at its storage, the storage to say timeline and 40, and the storage to point at its export structure. Your structures lost behind the type is caught (renders/mutations.out).
a binary semaphore's create-info points at your chain, and `typeStorage` is not chained | the header fills the storage only for a timeline. The test expects a binary description's create-info to point straight at its export structure. A binary semaphore that chains the type is caught (renders/mutations.out).

@checks The pool's create-info is tested through `CommandPoolBuilder`, and the semaphore's through `SemaphoreBuilder`: their tests start passing at Steps 14 and 17, when those builders are written.

@hint
`LinkExtensionStructs` (Lesson 06, Step 14) turns a description's list into a `pNext` chain, null when the list is
empty. `{}` zeroes a structure. The type structure's `sType` is `VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO`. For the
semaphore, make the create-info with your chain first; for a timeline, the chain then [[moves]] to the type structure, and
the create-info points at the type structure instead.

@pseudo
MakeCommandPoolCreateInfo(desc):
    { sType, pNext = LinkExtensionStructs(desc.extensionStructs),
      flags = desc.flags, queueFamilyIndex = desc.queueFamily }

MakeCommandBufferAllocateInfo(pool, level, count):
    { sType, commandPool = pool, level, commandBufferCount = count }

MakeCommandBufferBeginInfo(usage, inheritance):
    { sType, flags = usage, pInheritanceInfo = inheritance }

MakeFenceCreateInfo(desc):
    { sType, pNext = the chain of desc.extensionStructs,
      flags = SIGNALED if desc.signalled, else 0 }

MakeSemaphoreCreateInfo(desc, typeStorage):
    info = { sType, pNext = the chain of desc.extensionStructs }
    if desc.timeline:
        typeStorage = {}
        typeStorage: sType, pNext = info.pNext,
                     semaphoreType = TIMELINE,
                     initialValue = desc.initialValue
        info.pNext = &typeStorage
    return info

(each structure starts as {}, so every field not named is 0)

@mine

@seen

## Step 13 · Lessons 15 and 36 use them {quick} `Core::Result<CommandPool> CommandPool::Create(const Devices::Device& device, const CommandPoolDesc& desc);   Core::Result<Fence> Fence::Create(const Devices::Device& device, const FenceDesc& desc = {});   Core::Result<Semaphore> Semaphore::Create(const Devices::Device& device, const SemaphoreDesc& desc);`

@job
Make the four places that filled these structures in place use Step 12's functions instead: `CommandPool::Create` and
`AllocateBuffers` in `Command.cpp` (Lesson 15), `Fence::Create` (Lesson 15) and `Semaphore::Create` (Lesson 36) in
`Sync.cpp`. Nothing they do changes: the same structures reach the same Vulkan calls, and the errors, names and logs
stay as they were.

@idea
1. **A promise kept.** [Lesson 15](lesson:15#step-12) (Steps 12 and 13) and [Lesson 36](lesson:36#step-14) (Step 14)
   filled these structures in place, a few fields being clearer than a helper not met yet. Lesson 15 said this lesson
   would move them, and the header says the same of Lesson 36's. Now the few lines that fill each structure become one call of Step 12's function, which returns it.
   `AllocateBuffers` is the helper in `Command.cpp`'s unnamed namespace that Lesson 15 wrote for the three `Allocate`
   functions.
2. **The same structures, and nothing else changes.** The headers say so: `CommandPool::Create` gives the pool "the
   flags, the queue family and the extension structures" of its description, "with the same result" once the create
   info [[moves]]; the fence and the semaphore the same. The failures stay `VulkanCallFailed` naming the call, logged
   where those lessons logged them, and the objects are still named from their descriptions.
3. **The semaphore's type structure, where the call is.** `MakeSemaphoreCreateInfo` points the create-info at a
   `VkSemaphoreTypeCreateInfo` you hand it (Step 12), and `vkCreateSemaphore` reads it through that pointer. So
   `Semaphore::Create` declares it in its own body, before the create-info, where it lives until the call returns.
   Lesson 36's own timeline block goes: two places that chain the type could differ, and Step 12's is tested.
4. **Checked by the earlier lessons' tests.** Nothing new is done, so no new test passes. Lessons 15 and 36's tests,
   which `TestEngine.bat 59 upto` runs, check that pools, fences and semaphores still work; and this lesson's GPU tests
   use all three.

@plan
1. In `Command.cpp`, `CommandPool::Create`: replace the lines that fill the pool's create-info with one call of
   `MakeCommandPoolCreateInfo` with the description. Leave the rest as Lesson 15 wrote it.
2. In `AllocateBuffers`: replace the lines that fill the allocate-info with `MakeCommandBufferAllocateInfo` with the
   pool, the level and the count.
3. In `Sync.cpp`, `Fence::Create`: replace the lines that fill the create-info with `MakeFenceCreateInfo` with the
   description.
4. `Semaphore::Create`: declare a zeroed `VkSemaphoreTypeCreateInfo` first, in the function's own body; then make the
   create-info with `MakeSemaphoreCreateInfo` from the description and that structure. Remove the function's own
   timeline block, and leave the rest as Lesson 36 wrote it.

@rules
`CommandPool::Create` and `AllocateBuffers` give Vulkan the structures they gave before: the pool's flags, queue family and your structures; the buffers' pool, level and count | the header: "Lesson 59 [[moves]] it into MakeCommandPoolCreateInfo(desc), with the same result". Lesson 15's tests check the buffers' level and count; this lesson's GPU tests reset a buffer from a pool made by `CommandPool::Create`, which needs its `RESET_COMMAND_BUFFER` flag (Step 6): a pool made without its flags is caught (renders/mutations.out), by `Reset` failing in `vkResetCommandBuffer` (renders/mut_13_pool_Create_loses_the_flags.txt).
`Fence::Create` gives Vulkan the structure it gave before | the header: Lesson 59 "[[moves]] it into MakeFenceCreateInfo(desc)". The failed-submission test (Step 18) makes a fence that starts signalled: a fence made without its signalled start is caught (renders/mutations.out).
`Semaphore::Create` gives Vulkan the structures it gave before, with the type structure declared in its own body, before the create-info | the header: "Lesson 59 [[moves]] it into MakeSemaphoreCreateInfo". `CreateTimeline` (Step 17) is `Create` with a timeline description, and the test waits on what it makes: a semaphore made without its timeline type is caught (renders/mutations.out). Where the type structure is declared is checked only by reading it: a structure that is gone may still read right.
the errors, the logs and the names stay as Lessons 15 and 36 wrote them | the headers: a failure is `VulkanCallFailed`, logged once; the object is named from its description. No test makes these calls fail or reads those names: a fence's failure returned without its log line passes every test (renders/mutations.out), so this is checked only by reading it.

@checks Nothing new passes because nothing new is done: these four are Lessons 15 and 36's, and those lessons' own tests, which
`TestEngine.bat 59 upto` runs, check they still work.

@hint
In `CommandPool::Create`, `AllocateBuffers` (in `Command.cpp`'s unnamed namespace) and `Fence::Create`, the lines that
fill `info` become one call of the matching Step 12 function; keep the variable's name and the rest follows unchanged.
A `const` create-info is fine: Vulkan takes them by pointer to `const`.

@pseudo
CommandPool::Create(device, desc):
    info = MakeCommandPoolCreateInfo(desc)          (was filled here)
    the rest as Lesson 15 wrote it

AllocateBuffers(device, pool, level, count):
    info = MakeCommandBufferAllocateInfo(pool, level, count)
    the rest as Lesson 15 wrote it

Fence::Create(device, desc):
    info = MakeFenceCreateInfo(desc)
    the rest as Lesson 15 wrote it

Semaphore::Create(device, desc):
    type = {}                        (a VkSemaphoreTypeCreateInfo,
                                      alive until vkCreateSemaphore)
    info = MakeSemaphoreCreateInfo(desc, type)
    the rest as Lesson 36 wrote it, without its own timeline block

@mine

@seen The twelve of Step 12 still pass: the structures are the ones the earlier lessons' tests already check
(`TestEngine.bat 59 upto` runs those; Linux: `./TestEngine.sh 59 upto`).

## Step 14 · The command pool builder {quick} `CommandPoolBuilder& SetQueueFamily(uint32_t index);   CommandPoolBuilder& SetResettable(bool resettable);   CommandPoolBuilder& SetTransient(bool transient);   CommandPoolBuilder& SetProtected(bool isProtected);   CommandPoolBuilder& AddFlags(VkCommandPoolCreateFlags flags);   CommandPoolBuilder& AddExtensionStruct(void* structure);   CommandPoolBuilder& SetDebugName(std::string name);   Core::Result<CommandPool> Build(const Devices::Device& device) const;`

@job
`CommandPoolBuilder` collects a `CommandPoolDesc` setting by setting, and `Build` makes the pool with
`CommandPool::Create`. Three switches each turn one flag on or off: `SetResettable` (`RESET_COMMAND_BUFFER`),
`SetTransient` (`TRANSIENT`), `SetProtected` (`PROTECTED`). `AddFlags` adds any other flag; the rest store the queue
family, your structures and the name. Every setter returns the builder. In `Command.cpp`.

@idea
1. **Setting by setting.** `CommandPoolBuilder` (given, in `Command.hpp`) holds a `CommandPoolDesc`. Each setter
   changes one thing in it and returns the builder, so the calls chain, as every builder of the course does.
2. **A switch must be able to say no.** The description starts with `RESET_COMMAND_BUFFER` already on, the default of
   `CommandPoolDesc`, because resetting one buffer on its own, as `CommandBuffer::Reset` (Step 16) does, needs it:
   Step 6 measured VUID 00046 without it. So `SetResettable(false)` must clear the bit, not only leave it unset.
3. **One bit, the others left alone.** Setting a bit is an OR with it; clearing it is an AND with every bit but that
   one. One small helper, given the flags, the bit and the switch's value, does it for all three switches.
4. **The rest store, or add.** `AddFlags` adds any other flag, and never takes one away. `SetQueueFamily` stores the
   family. `AddExtensionStruct` appends with `AppendExtensionStruct` ([Lesson 06](lesson:6#step-14), Step 14).
   `SetDebugName` stores the name, which `CommandPool::Create` gives the pool.
5. **One place makes a pool.** `Build` hands the description to `CommandPool::Create`
   ([Lesson 15](lesson:15#step-13), Step 13: a pool, or an error), so a pool is made the same way however it was
   described.

@plan
1. In `Command.cpp`'s unnamed namespace, write a helper that takes the pool flags by reference, one flag bit and a
   `bool`: when the `bool` is true, OR the bit into the flags; otherwise AND the flags with every bit but that one.
2. `SetResettable`, `SetTransient` and `SetProtected`: call the helper on the description's flags, with
   `VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT`, `VK_COMMAND_POOL_CREATE_TRANSIENT_BIT` and
   `VK_COMMAND_POOL_CREATE_PROTECTED_BIT` in turn, and the value given.
3. `AddFlags`: OR the flags given into the description's flags. `SetQueueFamily`: store the index. `AddExtensionStruct`:
   append the structure with `AppendExtensionStruct`. `SetDebugName`: move the name in.
4. Every setter returns the builder itself.
5. `Build`: return what `CommandPool::Create` gives for the device and the description.

@rules
a switch sets its bit when given true and clears it when given false; the other bits stay | `RESET_COMMAND_BUFFER` is on by default (`CommandPoolDesc`, in the header), so turning it off must clear it, and leave the others. The test makes a pool transient and not resettable and expects exactly `TRANSIENT`, and a protected one and expects `RESET_COMMAND_BUFFER` and `PROTECTED`. A switch that cannot clear is caught (renders/mutations.out).
`AddFlags` adds to the flags; it never takes one away | for a flag no switch names; the test of the remaining setters says the flags "add to its default, RESET_COMMAND_BUFFER", adds `TRANSIENT`, and expects both bits. An `AddFlags` that replaces the flags is caught (renders/mutations.out).
`SetQueueFamily` stores the family's index | the test sets 3 and reads it from the create-info. A `SetQueueFamily` that stores nothing is caught (renders/mutations.out).
`AddExtensionStruct` appends with `AppendExtensionStruct` | the switches test reads the create-info's `pNext`, and the test of the remaining setters (Step 18) the description's list. An `AddExtensionStruct` that stores nothing is caught (renders/mutations.out).
`SetDebugName` stores the name in the description | `CommandPool::Create` names the pool from its description (Step 13). The switches test sets the name "uploads" and no test reads it back, so this is checked only by reading it.
`Build` is `CommandPool::Create` with the builder's description | the header: "Build calls CommandPool::Create." The GPU test builds a transient pool on the graphics queue's family, allocates a primary buffer from it, and fails on any validation error. On the course's GPU that family is 0, as a default description's is, and any pool hands out a buffer: a `Build` that passes a default description passes every test (renders/mutations.out). That it passes the builder's own is checked only by reading it.

@checks

@hint
`~VkCommandPoolCreateFlags{bit}` is every bit but `bit`, in the flags' own type. A helper in `Command.cpp`'s unnamed
namespace that takes the flags by reference, the bit and the switch's value serves all three switches.

@pseudo
SetFlag(flags, bit, on):                       (an unnamed namespace)
    if on: flags |= bit
    else:  flags &= every bit but bit

SetQueueFamily(i):  desc_.queueFamily = i
SetResettable(on):  SetFlag(desc_.flags, RESET_COMMAND_BUFFER, on)
SetTransient(on):   SetFlag(desc_.flags, TRANSIENT, on)
SetProtected(on):   SetFlag(desc_.flags, PROTECTED, on)
AddFlags(f):        desc_.flags |= f
AddExtensionStruct(s): AppendExtensionStruct(desc_.extensionStructs, s)
SetDebugName(n):    desc_.debugName = n, moved in
every setter returns *this

Build(device) = CommandPool::Create(device, desc_)

@mine

@seen

## Step 15 · The lifecycle {think} `bool IsLegalTransition(RecordingState from, RecordingState to) noexcept;`

@job
Say whether the specification lets a command buffer go from one state to another (Step 4), for the steps every command
buffer has. Pure logic over two `RecordingState`s: no device, no Vulkan call, and it cannot fail. In `Command.cpp`.

@idea
1. **Read the lifecycle by where each arrow ends.** Step 4's figure has arrows between five states. Grouped by the
   state each arrow enters, every state is entered in one to four ways. So "may a buffer go from A to B" becomes "is A
   one of the states B may be entered from".
2. **A `switch` on the state entered.** One `case` for each of the five `RecordingState`s (given, in `Command.hpp`),
   each returning a comparison of the starting state with the states allowed: the whole function, one line a state.
   The figure is the five lines.
3. **Only the steps every buffer has.** Two steps exist only for some buffers: a begin on an executable or invalid
   buffer, an implicit reset that only a pool made with `RESET_COMMAND_BUFFER` allows; and a submission of a pending
   buffer, which only one begun with `SIMULTANEOUS_USE` may have. The header leaves both out, because the framework
   never takes them: its `CommandBuffer` refuses such a begin, so the caller resets first (Step 6), and it never submits a pending buffer.
4. **Pure logic.** Two values in, a `bool` out: testable on any machine, and nothing can fail, so it is `noexcept`, as
   declared. After the `switch` comes a `return` of `false`: a function that returns a value must return one on every
   path, and an enumeration can hold a value no case names.

@figure transitions

@plan
1. In `Command.cpp`: a `switch` on the state entered, with a case for each of the five states.
2. Entering `RecordingState::Initial`: return whether the starting state is anything but `RecordingState::Pending`.
3. Entering `RecordingState::Recording`: whether it is `RecordingState::Initial`.
4. Entering `RecordingState::Executable`: whether it is `RecordingState::Recording` or `RecordingState::Pending`.
5. Entering `RecordingState::Pending`: whether it is `RecordingState::Executable`.
6. Entering `RecordingState::Invalid`: whether it is `RecordingState::Recording`, `RecordingState::Executable` or
   `RecordingState::Pending`.
7. After the `switch`, return `false`.

@rules
into `Initial`: from every state but `Pending`, `Initial` itself included | the header's "What must hold": "any state but Pending to Initial (a reset)"; Step 4: a reset, by the buffer's or the pool's call, from any state but pending. The tests expect it from `Initial`, `Recording`, `Executable` and `Invalid`, and not from `Pending`. A reset allowed from `Pending` too is caught (renders/mutations.out).
into `Recording`: from `Initial` only | the header: "Initial to Recording (begin)", and Begin from Executable or Invalid left out, as only some pools allow it. A second begin while recording is VUID-vkBeginCommandBuffer-commandBuffer-00049. The tests expect none from `Recording`, `Executable`, `Invalid` or `Pending`. A begin from `Executable` allowed is caught (renders/mutations.out).
into `Executable`: from `Recording` (an end) or `Pending` (its execution completes) | the header: "Recording to Executable (end)", "Pending to Executable (its execution completes)"; Step 6 measured a completed buffer running again. The tests expect none from `Initial` or `Invalid`, and completion back to executable. Completion left out is caught (renders/mutations.out).
into `Pending`: from `Executable` only | the header: "Executable to Pending (submit)", and Pending to Pending left out; VUID-vkQueueSubmit2-commandBuffer-03874: a buffer submitted must be executable (or pending). The tests expect none from `Initial`, `Recording`, `Pending` or `Invalid`. Pending to Pending allowed is caught (renders/mutations.out).
into `Invalid`: from `Recording`, `Executable` or `Pending` | the header: "Recording or Executable to Invalid", which the specification gives when memory or an object the buffer may access is destroyed or freed (Step 4), and Pending to Invalid when a one-time buffer completes (Step 6). An initial buffer has recorded nothing that could be destroyed under it. The tests expect it from all three, and not from `Initial`. `Initial` allowed, and `Pending` left out, are each caught (renders/mutations.out).

@checks

@hint
`switch (to)` with a `case` for each of the five states, each returning a comparison of `from` with the states allowed.
The header's comment above `IsLegalTransition` lists the same edges in words.

@pseudo
switch on to:
    Initial:    from is not Pending
    Recording:  from is Initial
    Executable: from is Recording or Pending
    Pending:    from is Executable
    Invalid:    from is Recording, Executable or Pending
after the switch: false

@mine

@seen

## Step 16 · A command buffer that knows its state {think} `explicit CommandBuffer(VkCommandBuffer handle) noexcept;   VkCommandBuffer Handle() const noexcept;   RecordingState State() const noexcept;   Core::Result<void> Begin(VkCommandBufferUsageFlags usage = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT, const VkCommandBufferInheritanceInfo* inheritance = nullptr);   Core::Result<void> End();   Core::Result<void> Reset(VkCommandBufferResetFlags flags = 0u);   void MarkSubmitted() noexcept;   void MarkComplete() noexcept;`

@job
A `CommandBuffer` holds one `VkCommandBuffer` and the state the specification says it is in, which Vulkan never reports
(Step 5). `Begin`, `End` and `Reset` make their Vulkan call only when the lifecycle allows that step, and otherwise
refuse it with `InvalidArgument`, changing nothing. `MarkSubmitted` and `MarkComplete` record two steps that happen
outside it: a submission, and the end of its execution. It does not own the handle. In `Command.cpp`.

@idea
1. **A handle and its state, side by side.** Vulkan never says which state a buffer is in (Step 5), so `CommandBuffer`
   keeps it beside the handle, starting `Initial`, as a buffer just allocated is. It does not own the handle: the header
   gives it no destructor, and the pool frees its buffers ([Lesson 15](lesson:15#step-13), Step 13).
2. **Ask first, then act.** `Begin` and `Reset` ask `IsLegalTransition` (Step 15: whether the lifecycle has that step)
   before anything else. `End` asks whether the buffer is `Recording` itself, because `IsLegalTransition` also allows
   Pending to Executable, which is completion, not an end. Only an allowed step calls Vulkan, through `FRG_CHECK`
   ([Lesson 10](lesson:10), which returns the call's error from the function it is written in), and [[moves]] the state.
3. **A refusal is the caller's mistake.** Step 5 measured the driver accepting every forbidden step, so the framework is
   the only thing that can say no: `InvalidArgument`, with no Vulkan call and no change of state. `Begin` says why:
   "Reset it first" for an executable or invalid buffer, because `Begin` never relies on the implicit reset that some
   pools forbid (Step 6); "only an initial one can begin" for one recording or pending. The state's name in words, for
   the messages, comes from a small helper of your own.
4. **Remember how it was begun.** Completion leaves a buffer begun with `ONE_TIME_SUBMIT` invalid, and any other
   executable (Step 6). That is decided long after `Begin`, so `Begin` keeps its usage. Its default usage, from the
   header, is `ONE_TIME_SUBMIT`.
5. **The two Marks report what happened elsewhere.** A submission and a completion happen outside the wrapper;
   `MarkSubmitted` and `MarkComplete` tell it. Called out of turn, they are a bug in the code calling them, not a failure
   to return: `FRG_ASSERT` ([Lesson 05](lesson:5#step-18), Step 18), and the state stays as it was. In a program the
   assert stops there; in the tests a handler counts it and returns, so the state must still be the old one. The
   figure is the wrapper's steps.

@figure engine_buffer

@plan
1. In `Command.cpp`: the constructor keeps the handle (the header starts the state at `RecordingState::Initial`).
   `Handle()` and `State()` return the two.
2. In the unnamed namespace, a helper that gives a state's name in words: `"initial"`, `"recording"`,
   `"executable"`, `"pending"`, `"invalid"`.
3. `Begin`: if `IsLegalTransition` from the current state to `RecordingState::Recording` says no, return an
   `ErrorCode::InvalidArgument` error: `"Begin on a "`, the state's name, `" command buffer: "`, and then
   `"Reset it first"` for an executable or invalid buffer, or `"only an initial one can begin"` otherwise.
4. Otherwise make the begin-info with `MakeCommandBufferBeginInfo` from the usage and the inheritance, call
   `vkBeginCommandBuffer` under `FRG_CHECK`, keep the usage, move to `RecordingState::Recording`, and return success.
5. `End`: if the state is not `RecordingState::Recording`, return an `ErrorCode::InvalidArgument` error: `"End on a "`,
   the state's name, `" command buffer: only a recording one can end"`. Otherwise call `vkEndCommandBuffer` under
   `FRG_CHECK`, move to `RecordingState::Executable`, and return success.
6. `Reset`: if `IsLegalTransition` to `RecordingState::Initial` says no, return an `ErrorCode::InvalidArgument` error,
   `"Reset on a pending command buffer: wait for its execution to complete first"`. Otherwise call
   `vkResetCommandBuffer` with the flags under `FRG_CHECK`, move to `RecordingState::Initial`, and return success.
7. `MarkSubmitted`: ask whether the step to `RecordingState::Pending` is allowed; assert it with `FRG_ASSERT` and
   `"MarkSubmitted on a command buffer that was not executable"`; only if it is allowed, move to
   `RecordingState::Pending`.
8. `MarkComplete`: ask whether the state is `RecordingState::Pending`; assert it, with
   `"MarkComplete on a command buffer that was not pending"`; only if it is, move to `RecordingState::Invalid` when the
   kept usage has `VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT`, and to `RecordingState::Executable` otherwise.

@rules
the constructor keeps the handle and the state starts `Initial`; `Handle` and `State` return them | the GPU test checks the handle is the one it gave and the first state `Initial`; the Mark test marks a new buffer submitted and expects an assert. A buffer that starts `Executable` is caught (renders/mutations.out).
a refused step is refused before the Vulkan call, and changes no state | Step 5: the course's driver returned `VK_SUCCESS` to every one of these; FRG is the only thing that can say no. The test expects `Begin` and `Reset` refused while pending, and the state still `Pending` after. A `Reset` not refused while pending is caught (renders/mutations.out).
`Begin` from `Initial` only; otherwise `InvalidArgument`, "Begin on a STATE [[command buffer]]: ", then "Reset it first" for `Executable` and `Invalid`, or "only an initial one can begin" for `Recording` and `Pending` | the header: "from Initial only. Refused, with InvalidArgument, in every other state", with those two reasons. The test expects `Begin` refused while recording, while pending, and on an invalid buffer, that one with `InvalidArgument`; it does not read the words. A `Begin` that asks nothing is caught (renders/mutations.out).
`Begin` calls `vkBeginCommandBuffer` with `MakeCommandBufferBeginInfo(usage, inheritance)`, through `FRG_CHECK`, then keeps the usage and [[moves]] to `Recording` | the header names the call and its begin-info; completion depends on how the buffer was begun (Step 6), and the wrapper is the only place that remembers. The GPU test begins with the default, `ONE_TIME_SUBMIT`, and expects the buffer `Invalid` once it has completed. The usage not kept is caught (renders/mutations.out).
`End` from `Recording` only; otherwise `InvalidArgument`; then `vkEndCommandBuffer` through `FRG_CHECK`, and `Executable` | the header: "Refused, with InvalidArgument, unless recording". `IsLegalTransition(Pending, Executable)` is true, for completion, so `End` checks `Recording` itself. The test expects `End` refused on a buffer never begun. An `End` from any state is caught (renders/mutations.out).
`Reset` from any state but `Pending`; then `vkResetCommandBuffer` with the flags, through `FRG_CHECK`, and `Initial` | the header: "back to Initial, from any state but Pending (refused, with InvalidArgument)". The test resets an invalid buffer, expects `Initial`, and begins and ends it again. A `Reset` that leaves the state as it was is caught (renders/mutations.out).
`MarkSubmitted`: `Executable` to `Pending`; from any other state, `FRG_ASSERT`, and the state stays | the header: "from any other state it is a bug: FRG_ASSERT, and the state stays". The test marks a new buffer submitted and complete, expects one assert and then two, and the state `Initial` after each. No assert, and a mark from any state, are each caught (renders/mutations.out).
`MarkComplete`: `Pending` to `Invalid` when the buffer was begun with `ONE_TIME_SUBMIT`, to `Executable` otherwise; from any other state, `FRG_ASSERT`, and the state stays | the header; Step 6: a one-time buffer is invalid once it has run, another is executable again. The GPU tests expect `Invalid` after a one-time buffer completes, and `Executable` after each of two runs of a buffer begun with usage 0. Completion always to `Executable`, and always to `Invalid`, are each caught (renders/mutations.out).

@checks Only the asserts test passes here. The two GPU tests these rules quote need
`SubmitBuilder` (Step 18), and the first, which follows a buffer's state through its life, a timeline (Step 17) too; both pass at Step 18.

@hint
`FRG_CHECK` (Lesson 10) returns the call's error from the function it is written in. `FRG_ASSERT(condition, message)`
(Lesson 05) reports a bug; the two Marks return nothing, so put the condition in a `bool` first, assert it, and change
the state only if it holds. A small function in `Command.cpp`'s unnamed namespace that gives each state's name in
words, `initial`, `recording` and so on, makes the messages.

@pseudo
CommandBuffer(handle): handle_ = handle      (state_ starts Initial)
Handle = handle_      State = state_

Begin(usage, inheritance):
    if not IsLegalTransition(state_, Recording):
        return Error(InvalidArgument, "Begin on a " + state's name
            + " command buffer: " + ("Reset it first" if Executable
            or Invalid, else "only an initial one can begin"))
    FRG_CHECK(vkBeginCommandBuffer(handle_,
              MakeCommandBufferBeginInfo(usage, inheritance)))
    usage_ = usage;  state_ = Recording;  success

End:
    if state_ is not Recording:
        return Error(InvalidArgument, "End on a " + state's name
            + " command buffer: only a recording one can end")
    FRG_CHECK(vkEndCommandBuffer(handle_));  state_ = Executable
    success

Reset(flags):
    if not IsLegalTransition(state_, Initial):
        return Error(InvalidArgument, "Reset on a pending command
            buffer: wait for its execution to complete first")
    FRG_CHECK(vkResetCommandBuffer(handle_, flags));  state_ = Initial
    success

MarkSubmitted:
    legal = IsLegalTransition(state_, Pending)
    FRG_ASSERT(legal, "MarkSubmitted on a command buffer that was
               not executable")
    if legal: state_ = Pending

MarkComplete:
    pending = (state_ is Pending)
    FRG_ASSERT(pending, "MarkComplete on a command buffer that was
               not pending")
    if pending: state_ = Invalid if usage_ has ONE_TIME_SUBMIT,
                         else Executable

@mine

@seen One test more, the two asserts, which need no GPU. The two GPU tests of `CommandBuffer` wait for Steps 17 and 18: one holds its buffer pending with a timeline, and both submit with `SubmitBuilder`. Both catch an assert of yours
rather than let it end the run: a Mark call out of turn fails that test, with the assert's message, and the tests after
it still run.

## Step 17 · Timelines {think} `static Core::Result<TimelineSemaphore> Create(const Devices::Device& device, uint64_t initialValue = 0u);   VkSemaphore Handle() const noexcept;   Core::Result<uint64_t> Value() const;   Core::Result<void> WaitFor(uint64_t value, uint64_t timeoutNanoseconds = UINT64_MAX) const;   Core::Result<void> Signal(uint64_t value);   static Core::Result<Semaphore> CreateTimeline(const Devices::Device& device, uint64_t initialValue = 0u);   Core::Result<void> WaitValue(uint64_t value, uint64_t timeoutNanoseconds = UINT64_MAX) const;   SemaphoreBuilder& SetTimeline(uint64_t initialValue = 0u);   SemaphoreBuilder& AddExtensionStruct(void* structure);`

@job
Two ways to hold a timeline (Step 7). A `TimelineSemaphore` is always one: made at a starting value, it reads its
counter (`Value`), waits from the host until the counter reaches a value (`WaitFor`), and raises the counter from the
host (`Signal`), refusing a value that would not raise it. Lesson 36's `Semaphore` gains a timeline form too:
`CreateTimeline` makes one, and `WaitValue` waits as `WaitFor` does, refusing a binary semaphore. `SemaphoreBuilder`
gains `SetTimeline` and `AddExtensionStruct`. All in `Sync.cpp`, with the `TimelineSemaphore`'s deleter.

@idea
1. **Made at a starting value.** A `TimelineSemaphore` is always a timeline: its create-info is Step 12's
   `MakeSemaphoreCreateInfo`, given a description with `timeline` set and the starting value, and a type structure
   declared in `Create`, alive until `vkCreateSemaphore` returns (Step 13's reason). It keeps its `VkDevice` beside the
   handle, because `Value`, `WaitFor` and `Signal` need it and the deleter's copy is private to `UniqueHandle`, as the
   header says. The device needs the `timelineSemaphore` feature: every GPU test here makes its device with
   `DeviceBuilder::SetTimelineSemaphores(true)`.
2. **Destroyed by its deleter.** `UniqueHandle` ([Lesson 01](lesson:1)) calls the deleter once, when it holds a handle
   and is destroyed. The deleter destroys the semaphore with `vkDestroySemaphore`, and only when it has both a device
   and a handle: one made with no device must not call Vulkan.
3. **Reading the counter.** `vkGetSemaphoreCounterValue` gives the value, through `FRG_CHECK`.
4. **A host wait has three answers,** as Lesson 15's fence wait had ([Lesson 15](lesson:15#step-12), Step 12's
   figure): the value was reached; the time ran out, which is "not yet", an answer and not a failure, so `Timeout` and
   not logged; or something went wrong, logged, with a lost device given its own code, `DeviceLostDuringWait`.
   `TimelineSemaphore::WaitFor` and `Semaphore::WaitValue` wait in exactly that way, so the wait can be written once,
   for one semaphore and one value, and both call it.
5. **Signal checks before Vulkan sees it.** Step 8 measured the danger: given a value not above the current one, this
   driver lost the device, and a lost device takes everything made from it. So `Signal` reads the value first (and
   returns the read's error if it fails: after a lost device the read fails too), refuses a value not above it with
   `InvalidArgument`, and only then calls `vkSignalSemaphore`. The figure is `Signal`. It cannot see everything, as the
   header says: a GPU signal that lands between the read and the call gets past it, and so does a value not below a GPU
   signal already submitted, which Vulkan also forbids (VUID-VkSemaphoreSignalInfo-value-03259).
6. **Lesson 36's semaphore gains a timeline form.** `CreateTimeline` is `Create` ([Lesson 36](lesson:36#step-14),
   Step 14) with a timeline description. `WaitValue` refuses a binary semaphore: it has no value, and waiting on it
   would be invalid (VUID-VkSemaphoreWaitInfo-pSemaphores-03256). The builder's `SetTimeline` and `AddExtensionStruct`
   fill its description.

@figure signal_flow

@plan
1. In `Sync.cpp`, the timeline's deleter: if it has both a handle and its `owner` device, destroy the semaphore with
   `vkDestroySemaphore`.
2. `TimelineSemaphore::Create`: make a `SemaphoreDesc` with `timeline` true and the starting value; declare a zeroed
   `VkSemaphoreTypeCreateInfo`; make the create-info with `MakeSemaphoreCreateInfo`; call `vkCreateSemaphore`.
3. On a negative result, make an `ErrorCode::VulkanCallFailed` error naming `"vkCreateSemaphore (timeline)"` with the
   result, log it with `LogError()` in the file's category, and return it. Otherwise make the timeline: the handle in
   its `UniqueHandle` with a deleter holding the device's handle, and the device's handle in its `device_` too.
4. `Handle()`: the handle. `Value()`: call `vkGetSemaphoreCounterValue` under `FRG_CHECK` into a `uint64_t`, and
   return it.
5. In the unnamed namespace, a wait helper taking a device, one semaphore, one value and the timeout: a
   `VkSemaphoreWaitInfo` for that one semaphore and value, given to `vkWaitSemaphores`. `VK_SUCCESS` is success.
   `VK_TIMEOUT` is an `ErrorCode::Timeout` error, not logged. Anything else is `ErrorCode::DeviceLostDuringWait` for
   `VK_ERROR_DEVICE_LOST` and `ErrorCode::VulkanCallFailed` otherwise, naming `"vkWaitSemaphores"`: log it, return it.
6. `WaitFor`: the helper, with the timeline's device and handle, the value and the timeout.
7. `Signal`: read `Value()`; if that failed, return its error. If the value given is not above the one read, return an
   `ErrorCode::InvalidArgument` error: `"Signal("`, the value, `") on a timeline at "`, the value read, and
   `": a timeline only rises"`. Otherwise call `vkSignalSemaphore` under `FRG_CHECK`, with a `VkSemaphoreSignalInfo`
   naming the semaphore and the value, and return success.
8. `Semaphore::CreateTimeline`: return `Create` with a description of `timeline` true and the starting value.
   `Semaphore::WaitValue`: on a binary semaphore, return an `ErrorCode::InvalidArgument` error,
   `"WaitValue on a binary semaphore: only a timeline has a value to wait for"`; otherwise the wait helper, with the
   semaphore's device and handle.
9. `SemaphoreBuilder::SetTimeline`: set the description's `timeline` and `initialValue`. `AddExtensionStruct`: append
   with `AppendExtensionStruct`. Both return the builder.

@rules
the deleter destroys the semaphore with `vkDestroySemaphore`, and only when it has both a device and a handle | a semaphore never destroyed is still alive when its device is destroyed, which the validation layer reports, and the GPU tests fail on any validation error: a deleter that destroys nothing is caught (renders/mutations.out; the layer's words, "has 1 leaked objects that have not been destroyed", are in renders/mut_17_timeline_the_deleter_destroys_nothing.txt). The guard: `vkDestroySemaphore` needs a valid device (VUID-vkDestroySemaphore-device-parameter); a null handle would be allowed (VUID-vkDestroySemaphore-semaphore-parameter), but then there is nothing to destroy. No test destroys a default-made timeline, so the guard is checked only by reading it.
`Create` makes a timeline at its starting value | the header: "The counter's starting value". The test reads the value of a timeline made at 5. The starting value lost is caught (renders/mutations.out).
a failed `vkCreateSemaphore` is `VulkanCallFailed`, naming "vkCreateSemaphore (timeline)" and the result, logged once and returned | as `Semaphore::Create`'s failure is (Step 13): the caller gets the call's name and the log has it once. No test can make this call fail, so this is checked only by reading it.
the timeline keeps its `VkDevice` | the header: "Value, WaitFor and Signal need it; the deleter's copy is private to UniqueHandle". Every timeline test reads or raises the counter. A timeline that does not keep its device is caught, as a crash: the first timeline test ends the run (the loader says "vkGetSemaphoreCounterValue: Invalid device", then the program aborts: renders/mut_17_timeline_device_not_kept.txt), and the 15 tests after it never run (renders/mutations.out: CRASHED, 25 passing of the 41 the test program holds, this lesson's 37 and the test kit's own 4).
`Handle` returns the semaphore's handle | the GPU tests hand it to `SubmitBuilder`'s `AddWait` and `AddSignal`, and release a held submission with it through plain `vkSignalSemaphore`. A null `Handle` is caught (renders/mutations.out).
`Value` is `vkGetSemaphoreCounterValue`, through `FRG_CHECK` | the header: "The counter's current value, read from the device". The test reads 5 after `Create`, and 7 after `Signal(7)`. A `Value` that never asks the device is caught (renders/mutations.out).
a wait is `vkWaitSemaphores` for one semaphore and one value: `VK_SUCCESS` is success; `VK_TIMEOUT` is `ErrorCode::Timeout`, not logged | the header's "What must hold": "VK_TIMEOUT is not an error and is reported apart from a real failure: Timeout, not logged". The test waits for 7 at 7 with no time at all and expects success; waits 1 ms for 8 and expects `Timeout`, and no record at Error or above. A time-out logged as a failure is caught (renders/mutations.out).
a lost device is `DeviceLostDuringWait`, any other failure `VulkanCallFailed`, each logged | the header, the same "What must hold": the lost device is the one result after which nothing will work again. No test can lose a device on purpose: a lost device returned as `VulkanCallFailed` passes every test (renders/mutations.out), so this is checked only by reading it.
`Signal` reads the counter first: a value not above it is `InvalidArgument`, "Signal(5) on a timeline at 7: a timeline only rises", and Vulkan is not called; a failed read returns its error | the header's "What must hold"; Vulkan requires a host signal "greater than the current value of the semaphore" (VUID-VkSemaphoreSignalInfo-value-03258), and this driver lost the device for 5 and for 7 at 7 (Step 8). The test signals 5 and 7 at 7, expects `InvalidArgument` each time, then reads 7, signals 8 and reads 8; any validation error fails it. No check at all, and a check that lets 7 through at 7, are each caught (renders/mutations.out). No test loses a device, so the failed read is checked only by reading it.
otherwise `vkSignalSemaphore` with the value, through `FRG_CHECK` | the header: "Raises the counter from the host, with vkSignalSemaphore". The test's `Signal(7)` at 5 must show in `Value`. A `Signal` that never calls Vulkan is caught: that check fails, and so do the refusal test's last read and "A GPU wait holds work back until the host raises the timeline", whose work, still waiting for 10, does not signal 11 within its 5 seconds (renders/mutations.out has the three failures; renders/mut_17_timeline_Signal_never_calls_Vulkan.txt has that test's words, "the timeline did not reach 11 in time"). The test then releases the work itself, with a plain `vkSignalSemaphore` of 10, so the run goes on.
`Semaphore::CreateTimeline` is `Create` with a description of `timeline` true and the starting value | the header says so. The test makes one at 3, expects `IsTimeline()`, a wait for 3 to succeed and a 1 ms wait for 4 to fail. A `CreateTimeline` that makes a binary semaphore is caught (renders/mutations.out).
`WaitValue` on a binary semaphore is `InvalidArgument`, and Vulkan is not called | the header: "On a binary semaphore, InvalidArgument, with no call"; every semaphore waited on must be a timeline (VUID-VkSemaphoreWaitInfo-pSemaphores-03256). The test expects `InvalidArgument`, and no validation error. A `WaitValue` that waits anyway is caught (renders/mutations.out).
`SetTimeline(initialValue)` sets `timeline` and `initialValue`; `AddExtensionStruct` appends with `AppendExtensionStruct` | Step 12's chain test builds its description with these two, and expects the timeline's type, its value 40, and the export structure after it. A `SetTimeline` that loses the value is caught (renders/mutations.out).

@checks Step 12's test of the semaphore's chain, "A timeline semaphore chains its type first; a binary one does not", passes here: it builds its description with `SetTimeline` and `AddExtensionStruct`. Every GPU test here makes its device with `DeviceBuilder::SetTimelineSemaphores(true)`: without the `timelineSemaphore` feature a timeline is invalid (VUID-VkSemaphoreTypeCreateInfo-timelineSemaphore-03252).

@hint
`VkSemaphoreWaitInfo` takes arrays: `semaphoreCount` 1, and `pSemaphores` and `pValues` pointing at your one semaphore
and one value. `vkWaitSemaphores` returns `VK_TIMEOUT`, a positive result, when the time runs out.
`VkSemaphoreSignalInfo` names the semaphore and the value. A helper in `Sync.cpp`'s unnamed namespace taking the
device, the semaphore, the value and the timeout serves `WaitFor` and `WaitValue`. In `Signal`, the read is a
`Result<uint64_t>`: when it failed, return its `GetError()`, since a `Result<void>` cannot be made from it.

@pseudo
deleter(handle): if handle and owner: vkDestroySemaphore(owner, handle)

TimelineSemaphore::Create(device, initialValue):
    desc = { timeline = true, initialValue }
    type = {};  info = MakeSemaphoreCreateInfo(desc, type)
    result = vkCreateSemaphore(device, &info, ...)
    if result < 0: log and return
        Error(VulkanCallFailed, "vkCreateSemaphore (timeline)", result)
    it owns the handle; device_ = the device's handle; return it

Handle = the handle
Value:  FRG_CHECK(vkGetSemaphoreCounterValue(device_, handle, &v));
        return v

WaitForValue(device, semaphore, value, timeout):  (an unnamed namespace)
    info = { sType, 1 semaphore: semaphore, its value: value }
    result = vkWaitSemaphores(device, &info, timeout)
    SUCCESS -> success
    TIMEOUT -> Error(Timeout, "the timeline did not reach V in time",
                     result), not logged
    otherwise:
        code = DeviceLostDuringWait if DEVICE_LOST, else VulkanCallFailed
        log and return Error(code, "vkWaitSemaphores", result)
WaitFor(value, timeout) = WaitForValue(device_, handle, value, timeout)

Signal(value):
    now = Value();  on failure: return its error
    if value <= now:
        return Error(InvalidArgument, "Signal(V) on a timeline at N:
                     a timeline only rises")      (Vulkan not called)
    FRG_CHECK(vkSignalSemaphore(device_, { sType, semaphore, value }))
    success

Semaphore::CreateTimeline(device, initialValue):
    return Create(device, { timeline = true, initialValue })
Semaphore::WaitValue(value, timeout):
    if not timeline_: return Error(InvalidArgument, "WaitValue on a
        binary semaphore: only a timeline has a value to wait for")
    return WaitForValue(device_, handle, value, timeout)

SemaphoreBuilder::SetTimeline(v): timeline = true; initialValue = v
SemaphoreBuilder::AddExtensionStruct(s): AppendExtensionStruct
every builder setter returns *this

@mine

@seen

## Step 18 · Submissions {quick} `VkSubmitInfo2 MakeSubmitInfo(const SubmitDesc& desc) noexcept;   SubmitBuilder& AddWait(VkSemaphore semaphore, VkPipelineStageFlags2 stages, uint64_t value = 0u);   SubmitBuilder& AddCommandBuffer(VkCommandBuffer commandBuffer);   SubmitBuilder& AddSignal(VkSemaphore semaphore, VkPipelineStageFlags2 stages, uint64_t value = 0u);   SubmitBuilder& AddFlags(VkSubmitFlags flags);   SubmitBuilder& AddExtensionStruct(void* structure);   Core::Result<void> Submit(const Devices::Queue& queue, VkFence fence = VK_NULL_HANDLE) const;`

@job
`MakeSubmitInfo` turns a `SubmitDesc` into the `VkSubmitInfo2` of Step 9: its waits, its command buffers and its
signals, each list as a count and a pointer, with the flags and your structures. `SubmitBuilder` fills that description
one entry at a time, in the order added, and `Submit` hands it to a queue with a fence, saying once, at Error, when
that fails. In `Sync.cpp`.

@idea
1. **Three lists, as Vulkan reads them.** `VkSubmitInfo2` (Step 9) holds each list as a count and a pointer: the waits,
   the command buffers, the signals. `SubmitDesc` (given, in `Sync.hpp`) keeps the three as vectors, and
   `MakeSubmitInfo` points the submit-info at them, with the flags and your structures, chained by
   `LinkExtensionStructs`.
2. **One small structure an entry.** A wait or a signal is a `VkSemaphoreSubmitInfo`: the semaphore, the stages (a wait
   holds those stages back; a signal follows them), and a value, which a timeline needs and a binary semaphore ignores,
   so one shape serves both and one helper makes it for `AddWait` and `AddSignal`. A command buffer is a
   `VkCommandBufferSubmitInfo`. Each is added in the order the builder is called.
3. **A wait once per semaphore.** For a binary semaphore one signal satisfies one wait; for a timeline the higher value
   alone says the same. So a second wait on a semaphore already waited on is a bug in the caller, and the header says it
   is refused with an assert and not added. Inside the loop that has just found the repeat, calling `AssertionFailed`
   ([Lesson 05](lesson:5#step-18), Step 18), which `FRG_ASSERT` calls when its condition is false, says the same.
4. **The submit-info lives no longer than the description.** It points into the description, so `Submit` makes it from
   the builder's own member and submits at once, through `Queue::Submit` ([Lesson 15](lesson:15#step-16), Step 16:
   success, or the error), with the fence passed on.
5. **A failure, said once.** `Queue::Submit` returns its error without logging it. A submission is where a lost device
   shows first, and where the validation layer's error about a submission arrives, as an error (Step 9). So
   `Submit` logs the error once, at Error, in the file's category, and returns it. Its text already names
   `vkQueueSubmit2`, because `Queue::Submit`'s `FRG_CHECK` puts the call into it.

@plan
1. In `Sync.cpp`, `MakeSubmitInfo`: a zeroed `VkSubmitInfo2` with the sType `VK_STRUCTURE_TYPE_SUBMIT_INFO_2`, its
   `pNext` the chain of the description's structures, its flags, and for each of the three lists the vector's size as
   the count and its data as the pointer. Return it.
2. In the unnamed namespace, a helper that makes a zeroed `VkSemaphoreSubmitInfo` with the sType
   `VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO`, the semaphore, the stages as its `stageMask`, and the value.
3. `AddWait`: if a wait in the description already names this semaphore, call `AssertionFailed` with
   `"wait once per semaphore"` and `"a submission waits on the same semaphore twice"`, and return the builder without
   adding anything. Otherwise append the helper's structure to the waits.
4. `AddSignal`: append the helper's structure to the signals. `AddCommandBuffer`: append a zeroed
   `VkCommandBufferSubmitInfo` with the sType `VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO` and the buffer.
5. `AddFlags`: OR the flags in. `AddExtensionStruct`: append with `AppendExtensionStruct`. Every setter returns the
   builder.
6. `Submit`: call the queue's `Submit()` with what `MakeSubmitInfo` gives for the builder's description, and the fence
   given. If that failed, log its error with `LogError()` in the file's category. Return what it gave.

@rules
`MakeSubmitInfo`: `pNext` the chain of the description's structures, its flags, and each list's count and pointer from its vector | the header: "The VkSubmitInfo2 desc describes, pointing at its three lists. Points into desc: keep it alive". The test reads `sType`, `pNext`, the flags, the three counts and the entries through the pointers. The waits not counted, the chain lost, and the flags lost are each caught (renders/mutations.out).
`AddWait` and `AddSignal` each append one `VkSemaphoreSubmitInfo`, with its `sType`, the semaphore, `stageMask` the stages, and the value | the header: "with the [[pipeline]] stage each wait blocks and each signal follows, and a value for timeline semaphores (ignored for binary ones)". The test reads two waits (the first's semaphore and stages, the second's value, 17) and one signal (its semaphore and its stages); a GPU test raises a timeline with a signal's value. A signal's value lost, and its stages lost, are each caught (renders/mutations.out).
a second wait on a semaphore already waited on is `AssertionFailed("wait once per semaphore", ...)`, and is not added | the header: "A second wait on the same semaphore is refused (FRG_ASSERT) and not added". The test waits on one semaphore twice and expects one assert and one wait, and no assert for two different semaphores; it counts the asserts and does not read their words. A second wait allowed is caught (renders/mutations.out).
`AddCommandBuffer` appends a `VkCommandBufferSubmitInfo` with its `sType` and the buffer | the header: "in the order added". The test adds two and reads the second's buffer and the first's `sType`. A buffer not added is caught (renders/mutations.out).
`AddFlags` adds to the flags; `AddExtensionStruct` appends with `AppendExtensionStruct` | the tests read both from the description and from the submit-info. An `AddFlags` that stores nothing is caught (renders/mutations.out).
`Submit` is `queue.Submit(MakeSubmitInfo(desc_), fence)`, Lesson 15's `Queue::Submit`, with the fence passed on | the header: "queue.Submit(MakeSubmitInfo(Desc()), fence)". Two GPU tests wait on that fence, and the failed-submission test below needs it to be seen. The fence dropped is caught (renders/mutations.out).
a failed `Submit` logs the error once, at Error, in this file's category, "Sync", and returns it | the header: "A failure ... is logged once, at Error"; `Queue::Submit` returns the error without logging it. The test submits with a fence already signalled, which the validation layer reports (VUID-vkQueueSubmit2-fence-04894) and, under the tests' messenger, stops: `Queue::Submit` returns `VulkanCallFailed` (Step 9; renders/probe_submit.out); it expects exactly one Error record in the category "Sync", naming `vkQueueSubmit2`. The layer's own report is an Error record too, in the category "Validation": Submit's is the one in "Sync". The failure not logged is caught (renders/mutations.out).

@checks The failed-submission test is skipped when the validation layer is not installed: then nothing reports the mistake it makes.

@hint
The `sType`s are `VK_STRUCTURE_TYPE_SUBMIT_INFO_2`, `..._SEMAPHORE_SUBMIT_INFO` and `..._COMMAND_BUFFER_SUBMIT_INFO`. A
helper in the unnamed namespace that makes one `VkSemaphoreSubmitInfo` from a semaphore, its stages and a value serves
both `AddWait` and `AddSignal`. `AssertionFailed` (Lesson 05) takes the condition's text and a message. The header says the second wait is refused
"(FRG_ASSERT)": `FRG_ASSERT` is `AssertionFailed` called when its condition is false, and inside the loop that has just
found the repeat, calling `AssertionFailed` itself says the same. Log the error
itself, as Lesson 15's `Create` functions do: its text already names `vkQueueSubmit2`, because `Queue::Submit`'s
`FRG_CHECK` puts the call into it.

@pseudo
MakeSubmitInfo(desc):
    { sType, pNext = the chain of desc.extensionStructs,
      flags = desc.flags,
      wait count and pointer           = desc.waits,
      command buffer count and pointer = desc.commandBuffers,
      signal count and pointer         = desc.signals }

SemaphoreAt(semaphore, stages, value):      (an unnamed namespace)
    { sType, semaphore, stageMask = stages, value }

AddWait(semaphore, stages, value):
    if a wait already names semaphore:
        AssertionFailed("wait once per semaphore",
            "a submission waits on the same semaphore twice")
        return *this                                    (not added)
    waits += SemaphoreAt(semaphore, stages, value)
AddSignal(semaphore, stages, value):
    signals += SemaphoreAt(semaphore, stages, value)
AddCommandBuffer(cb):  commandBuffers += { sType, commandBuffer = cb }
AddFlags(f):           flags |= f
AddExtensionStruct(s): AppendExtensionStruct(desc_.extensionStructs, s)
every setter returns *this

Submit(queue, fence):
    sent = queue.Submit(MakeSubmitInfo(desc_), fence)
    if sent failed: log its error, once, at Error
    return sent

@mine

@seen

## Step 19 · A compute queue of its own: the family, and the create-infos {quick} `std::optional<uint32_t> FindSeparateComputeFamily(const std::vector<QueueFamily>& families, uint32_t graphicsFamily) noexcept;   std::vector<VkDeviceQueueCreateInfo> MakeQueueCreateInfos(const DeviceDesc& desc, std::optional<uint32_t> computeFamily);`

@job
Two functions for the second queue, which Step 20's `Device::Create` uses, and which need no GPU.
`FindSeparateComputeFamily`, in `Queues.cpp`: given the families a GPU reported and the family the device's graphics
queue comes from, the family a compute queue of its own should come from, or `std::nullopt` when there is none, as on
the course's GPU. `MakeQueueCreateInfos`, in `Device.cpp`: given the device's description and that answer, the
`VkDeviceQueueCreateInfo`s that `vkCreateDevice` will be given: one for the graphics family, and a second for the
compute family when there is one.

@idea
1. **Never the graphics family.** The device's graphics queue is queue 0 of one family, and a device lists a family
   once for each set of flags (VUID-VkDeviceCreateInfo-queueFamilyIndex-02802); with no flags, as here, once. A queue of another family is also what
   makes Step 3's ownership transfer real: two queues of one family share every resource without one. So both passes
   below skip the family given, whatever its flags.
2. **Compute alone first, then any compute.** The order of `FindAsyncComputeFamily` (Step 11): a family with `COMPUTE`
   and no `GRAPHICS` has queues that are not the frame's, so its work can run while the frame is drawn; failing that,
   another family that also draws still gives compute a queue of its own. Two passes, as in Step 11's figure.
3. **None is not an error.** A GPU with one family, as the course's, has no other family to choose: `std::nullopt`, and
   Step 20's device keeps its one queue. The answer is an index or nothing, so the caller can make one create-info or
   two from it.
4. **One create-info a family.** `vkCreateDevice` takes the queues it makes as an array of `VkDeviceQueueCreateInfo`,
   each naming a family, how many queues of it, and a pointer to one priority for each queue. `MakeQueueCreateInfos`
   fills the graphics family's, then copies it for the compute family: the second is the same but for its family. Both
   point at the description's queue priority, which lives until `Create` returns: the one priority both queues share.
5. **Tested without a second family.** Both functions take what a GPU reported, or will be given, as plain data. So the
   tests hand them made-up families, and the five families your GPU, an AMD Radeon RX 9070 XT, reports (from the
   report you sent: family 0 draws, computes and transfers; family 1 computes and transfers without drawing; family 2
   transfers without computing; families 3 and 4 encode and decode video; families 0, 1 and 2 also bind sparse memory). There, family 1 is the answer, and two create-infos are
   made. The course's GPU could not show that case; these tests do.

@plan
1. In `Queues.cpp`, `FindSeparateComputeFamily`: a first pass over the families returns the index of the first whose
   index is not the graphics family given, whose flags have `VK_QUEUE_COMPUTE_BIT`, and do not have
   `VK_QUEUE_GRAPHICS_BIT`.
2. A second pass returns the index of the first whose index is not the graphics family given and whose flags have
   `VK_QUEUE_COMPUTE_BIT`. After it, return `std::nullopt`.
3. In `Device.cpp`, inside `FRG::Devices` and outside the unnamed namespace, `MakeQueueCreateInfos`: a zeroed
   `VkDeviceQueueCreateInfo` with the sType `VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO`, the description's queue
   family, a queue count of `1`, and its priorities pointing at the description's queue priority; a
   `std::vector` holding it.
4. If the compute family given has a value, and that value is not the description's queue family, append a copy of
   the first with the compute family as its family. Return the vector.

@rules
never the graphics family given, in either pass | the header: "Never graphicsFamily, whatever its flags", for VUID-VkDeviceCreateInfo-queueFamilyIndex-02802. The test gives the made-up three-family device with family 1, its family of compute alone, as the graphics family, and expects family 0; and a device of two families that both draw, with each as the graphics family, and expects the other. The graphics family skipped in the first pass only, and in the second only, are each caught (renders/mutations.out).
first a family with `COMPUTE` and without `GRAPHICS`; failing that, any other family with `COMPUTE` | the header: "FindAsyncComputeFamily's order". The test expects family 2 of a device whose families 0 and 1 both draw and family 2 computes alone, though family 1 comes first; and family 1 of your GPU's five. A single pass is caught (renders/mutations.out).
no other family with `COMPUTE` is `std::nullopt` | the header: "None when no other family has COMPUTE, as on a GPU with one family (the course's): then the device keeps one queue." The test expects none for the device of one family, for one whose other family only transfers, and for an empty list. The graphics family given back instead is caught (renders/mutations.out).
the first create-info: the description's family, one queue, its sType, no `pNext`, no flags, and its priorities pointing at the description's queue priority | the header's "What must hold". The test reads each of these in both create-infos, and compares the priorities' address with the description's own. Two queues a family, a priority of its own, and no sType are each caught (renders/mutations.out).
a second create-info only when the compute family has a value other than the description's family, and then for that family | VUID-VkDeviceCreateInfo-queueFamilyIndex-02802: "The combination of the values in the queueFamilyIndex and flags members of each element of pQueueCreateInfos must be unique within pQueueCreateInfos" (the 1.4.357 registry); these have no flags, so their families must differ. The test expects two create-infos, the second for family 1, when the graphics family is 2 and the compute family 1; one for none; one when the compute family given is the graphics family; and families 0 and 1 for your GPU. The graphics family listed twice, no second create-info, and a second for the graphics family are each caught (renders/mutations.out).

@checks

@hint
Step 11's `FindAsyncComputeFamily` with one more condition in each pass: `family.index != graphicsFamily`. In
`MakeQueueCreateInfos`, a structure is copied by one assignment, then its family changed. An `std::optional` tests
true when it has a value, and `*computeFamily` is the value.

@pseudo
FindSeparateComputeFamily(families, graphicsFamily):
    for each family whose index is not graphicsFamily:
        if COMPUTE and not GRAPHICS: its index
    for each family whose index is not graphicsFamily:
        if COMPUTE: its index
    none: nullopt

MakeQueueCreateInfos(desc, computeFamily):
    graphics = { sType, queueFamilyIndex = desc.queueFamilyIndex,
                 queueCount = 1,
                 pQueuePriorities = &desc.queuePriority }
    infos = [ graphics ]
    if computeFamily has a value, other than desc.queueFamilyIndex:
        infos += graphics, with queueFamilyIndex = *computeFamily
    return infos

@mine

@seen

## Step 20 · The device makes the second queue {think} `static Core::Result<Device> Create(const Instance& instance, const DeviceDesc& desc);   const Queue& ComputeQueue() const noexcept;   bool HasAsyncComputeQueue() const noexcept;   Core::Result<void> ApplyTo(DeviceBuilder& builder, VkPhysicalDevice gpu);`

@job
Your `Device::Create` ([Lesson 10](lesson:10)) gains a second queue: when the description's `asyncCompute` asks for one
and `FindSeparateComputeFamily` finds a family for it, the device is made with a queue of that family too, and the log
line says so. `ComputeQueue` gives that queue, or the graphics queue when there is none; `HasAsyncComputeQueue` says
which. And your `DeviceFeatureSet::ApplyTo` passes an app's wish for it to the builder, so that an app asks with one
call. In `Device.cpp` and `DeviceFeatureSet.cpp`. Nothing new can fail: a GPU without another family is not an error.

@idea
1. **Only when asked.** Most apps need one queue, and one that wants a second says so once. It asks with
   `AsyncCompute()` of its `DeviceFeatureSet` (given, in the header: it also asks for compute on the graphics family,
   so that one queue can take the compute work where there is no other); `ApplyTo` ([Lesson 10](lesson:10#step-37),
   Step 37) hands the wish to the builder with `SetAsyncCompute` (given), whose description `Create` reads.
2. **Which family.** Ask the GPU for its families with `vkGetPhysicalDeviceQueueFamilyProperties`, called twice, as
   `DescribePhysicalDevice` does ([Lesson 10](lesson:10#step-27), Step 27); turn each into a `QueueFamily`; `FindSeparateComputeFamily` (Step 19)
   gives the family, or none. Presenting is not asked about: no choice made from this list needs it.
3. **The create-infos.** `MakeQueueCreateInfos` (Step 19) gives one or two; `vkCreateDevice` takes their count and
   their address, in place of the one structure `Create` filled before. Everything else in `Create` stays as it is.
4. **Fetch what was made.** `vkGetDeviceQueue` gives queue 0 of a family the device was made with: the graphics
   queue's as before, and, when there is a compute family, its queue too, kept as the `Queue` of that family.
5. **One accessor for every GPU.** `ComputeQueue` gives the compute queue when it has a handle, and the graphics queue
   otherwise: an app gives its compute work to `ComputeQueue()` and runs everywhere, on a queue of its own where
   there is one. `HasAsyncComputeQueue` says which, so the app knows whether a resource [[moving]] between the two needs
   Step 3's ownership transfer. The figure is the whole decision.
6. **The log line says it.** The Info line `Create` writes gains `, compute queue family ` and the family's index at its
   end when there is a second queue, and nothing when there is not: the run's log then shows which GPU gave what.

@figure second_queue

@plan
1. In `Device.cpp`'s unnamed namespace, a helper that, given the GPU, asks `vkGetPhysicalDeviceQueueFamilyProperties`
   twice (the count, then the list) and returns a `std::vector` of `QueueFamily`: each family's index, its flags, its
   queue count, and `false` for presenting.
2. In `Create`, where it filled the one queue create-info: an empty optional family; if the description's
   `asyncCompute` is true, set it to `FindSeparateComputeFamily` of the helper's list and the description's queue
   family.
3. Give the description and that family to `MakeQueueCreateInfos`; the device create-info's queue count is the
   vector's size, and its queue create-infos the vector's data.
4. After the graphics queue is fetched: if the family has a value, fetch queue 0 of it with `vkGetDeviceQueue` and
   keep it in the compute queue member as a `Queue` of that family.
5. The Info line: after the queue family, if the family has a value, `", compute queue family "` and its index.
6. `ComputeQueue`: the compute queue member when its `Handle()` is not null, else the graphics queue member.
   `HasAsyncComputeQueue`: whether the compute queue member's `Handle()` is not null.
7. In `DeviceFeatureSet.cpp`, `ApplyTo`: where it calls `SetComputeRequired` on the builder, also call
   `SetAsyncCompute` with the set's wish, which `WantsAsyncCompute()` gives.

@rules
a second queue only when the description's `asyncCompute` is true | the header: "Create makes the second queue only when this is true and such a family exists". The test makes a device without asking and expects `HasAsyncComputeQueue()` false and `ComputeQueue()` to be the graphics queue. On the course's GPU no family is found either way: a `Create` that never looks, and one that looks without being asked, both pass every test (renders/mutations.out). Checked only by reading it.
its family is `FindSeparateComputeFamily`'s, of the GPU's families and the description's queue family | the header. The test finds the family itself, by the same rule written out again, so a mistake in your Step 19 function cannot hide one here; on the course's GPU it finds none. The reference's choice without its preference for compute alone passes here (renders/mutations.out). On your GPU the test expects family 1. Checked here only by reading it.
the second create-info given to `vkCreateDevice`, and queue 0 of that family fetched and kept | VUID-VkDeviceCreateInfo-queueFamilyIndex-02802; `vkGetDeviceQueue` gives only a queue the device was made with. The test checks, where there is a family, that `HasAsyncComputeQueue()` is true, that `ComputeQueue()` is of that family and is the very queue `vkGetDeviceQueue` gives for it, and that no validation error was reported. Neither runs on the course's GPU: the second create-info left out, and the queue fetched from the graphics family, both pass here (renders/mutations.out). Checked here only by reading it; on your GPU the test runs them.
`ComputeQueue()` is the compute queue when it has a handle, and the graphics queue otherwise, never a null handle | the header: "Always a queue of this device, never one with a null handle". The test requires a handle, and the graphics queue's on a GPU with one family. A `ComputeQueue` that gives its own member, null or not, is caught (renders/mutations.out).
`HasAsyncComputeQueue()` is true exactly when there is a compute queue of its own | the header: "True exactly when Create made the second queue". The test expects false without asking, and false on the course's GPU when asked. One that always says yes is caught (renders/mutations.out).
the log line ends `, compute queue family ` and the index only when there is a second queue | the header's "What to log". The test reads the Info line that begins `Device created: ` and expects no "compute queue" in it on the course's GPU, and that ending where there is a family. A line that names a compute family always is caught (renders/mutations.out).
`ApplyTo` passes the set's wish to the builder | the header: "ApplyTo passes the wish to the builder (DeviceBuilder::SetAsyncCompute)". The test asks with `AsyncCompute()`, applies the set to a builder, and reads the builder's description; and expects no wish from a set that did not ask. The wish dropped is caught (renders/mutations.out).

@checks

@hint
`std::optional<uint32_t> computeFamily;` starts empty. `MakeQueueCreateInfos` returns a `std::vector`: its `size()`,
cast to `uint32_t`, and its `data()` go into the device create-info, and it must live until `vkCreateDevice` returns,
so keep it in a local. A `Queue` is made from a handle and a family: `Queue(handle, family)`. The log line's ending:
`(computeFamily ? ", compute queue family " + std::to_string(*computeFamily) : std::string())`.

@pseudo
QueueFamiliesOf(gpu):                              (an unnamed namespace)
    properties = vkGetPhysicalDeviceQueueFamilyProperties(gpu)
    return for each i: QueueFamily{i, flags, queueCount, false}

Create(instance, desc):          (only the queues change)
    ... as before, up to the queue create-info ...
    computeFamily = none
    if desc.asyncCompute:
        computeFamily = FindSeparateComputeFamily(
            QueueFamiliesOf(desc.physicalDevice), desc.queueFamilyIndex)
    queues = MakeQueueCreateInfos(desc, computeFamily)
    info.queueCreateInfoCount = queues.size()
    info.pQueueCreateInfos = queues.data()
    ... vkCreateDevice, the graphics queue, as before ...
    if computeFamily:
        computeQueue_ = Queue(vkGetDeviceQueue(*computeFamily, 0),
                              *computeFamily)
    log "Device created: ..., queue family G"
        + ", compute queue family C" when computeFamily

ComputeQueue():         computeQueue_ if its handle is not null,
                        else graphicsQueue_
HasAsyncComputeQueue(): computeQueue_'s handle is not null

ApplyTo(builder, gpu):   as before, but
    builder.SetPhysicalDevice(gpu).SetComputeRequired(compute_)
           .SetAsyncCompute(asyncCompute_)

@mine Only the queues part of `Create` changed, with its log line; the rest is your `Create` as Lesson 45 left it, shown whole because a function is written whole.

@seen

# Run the tests

## Step 21 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 59)
TestEngine.bat 59
REM this lesson and every one before it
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

The maintainer's `renders/mutations.py` makes 81 small changes to the reference's code for this lesson, at least one
for each rule above; `renders/mutations.out` shows which tests fail for each, and the rules say where none can.

@box At work
A renderer that uses several queues is easiest to get right when it decides the families once, at start-up, and writes
down for each resource which family uses it when. Timelines carry the order between queues; a frame's number is the value. The bugs are the ones measured
here and the one that could not be: a submission that was invalid but ran, a reset of a buffer still in flight, and an
exclusive resource used on a second family without its hand-over, which shows only on a device whose families really
are different hardware. Test the choices with made-up devices, as these tests do, and run on a device with more than one
family before trusting the hand-overs.
@end

# Where this shows up next

- [Lesson 60](lesson:60) gives each recording thread its own command pool.
- [Lesson 70](lesson:70)'s two apps give their compute work to `ComputeQueue()`: a queue of its own on a GPU with a
  family for it, the graphics queue here. Where the two families differ, one app makes an image for both
  (`CONCURRENT`), and the other hands a buffer between them with Step 3's ownership transfers.
