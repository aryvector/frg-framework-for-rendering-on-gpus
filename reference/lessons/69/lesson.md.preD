lesson: 69
title: Events and split barriers
emoji: 🚦
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each checked.

# Warm-up

One fixit from Lesson 68, about ten minutes. A colleague's second dispatch waits for the first, and the layer still
reports a hazard: before you open a hint, say which of a barrier's two promises their barrier makes.

@fixit 68a

# Before you start

@outcome
A barrier in two halves: an event set after the work it waits for, and waited for before the work that needs it, with
other work free to run between. Measured first, on the course's GPU, with the validation layer's synchronization
checks on: a split barrier around a dispatch that touches nothing it guards, and every likely mistake with events,
one of which waits for ever. Then where a render graph can split its barriers, from Lesson 65's edges. Your FRG
gains a new file, `Events.cpp`. 14 tests, 2 of which need a GPU.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One barrier, in two halves {background}

A pipeline barrier waits where it is recorded: everything after it, in its destination stages, waits for everything
before it, in its source stages. Work recorded after it that has nothing to do with what it guards waits too. An event
splits it. `vkCmdSetEvent2`, recorded after the work to wait for, carries the barrier's first half: the work before it,
in its source stages. `vkCmdWaitEvents2`, recorded before the work that needs it, carries the second: the work after it,
in its destination stages. Work recorded between the two is in neither:

@figure split

Both take a `VkDependencyInfo`, the same one: the specification's words, as validation layer 1.4.357 carries them
(VUID-vkCmdWaitEvents2-pEvents-10788), are "that command's dependencyInfo parameter must be exactly equal to the ith
element of pDependencyInfos". The rule has one exception, a dependency flag of the newer extension
`VK_KHR_maintenance9` (`VK_DEPENDENCY_ASYMMETRIC_EVENT_BIT_KHR`: with it, the set carries only the source stages, in one
memory barrier and no image or buffer barriers: VUID-vkCmdSetEvent2-dependencyFlags-10785, -10786 and -10787); the
framework does not use it, so in this lesson the two infos are always equal.

A barrier that changes an image's layout changes it at the set, not at the wait. The specification (Vulkan-Docs
1.4.357, `vkCmdSetEvent2`): "The second synchronization scope includes only the event signal operation, and any [[queue
family]] ownership transfers and image layout transitions defined by pDependencyInfo." Step 6 needs this.

## Step 2 · Measured: a barrier split around other work {background}

Three dispatches: W writes image A, X writes image B, which nothing else touches, and R reads A at the next column and
writes C. The barrier on A, split by an event around X, then no synchronization at all
(`renders/measure69.cpp`, run by `renders/make.sh`; everything it printed is in `renders/make.out`, the layer's words
in `renders/words.out`). The GPU is lavapipe (llvmpipe, a software GPU that renders on the CPU; Vulkan 1.4.318). The
layer is 1.4.357, as the run's first line says, with its synchronization checks on and the setting the framework adds
for what a shader reads and writes ([Lesson 37](lesson:37#step-14)), without which [Lesson 68](lesson:68#step-4)
found this layer reporting no hazard on a shader's accesses at all; and no cap on how often one message is reported,
so every error is counted. The program's messenger only collects what the layer says: unlike the tests', it lets every
call through.

@terminal renders/make.out 1-9

Split, nothing reported, and C right. With no event and no barrier (X still runs between W and R), the
read-after-write hazard of Lesson 68, and C right anyway. Whether the split lets X start earlier was not measured here:
the program times nothing, and this GPU renders on the CPU. On a GPU that runs dispatches at once, X is the work that
can now overlap W.

## Step 3 · Measured: the wait's info, and work between that is not free {background}

The wait with another dependency info than the set's, its destination stage `FRAGMENT_SHADER`; then X writing A, between
the set and the wait:

@terminal renders/make.out 10-21

C came out right on this GPU, but layer 1.4.357 reported two errors for the wait with another info
(`renders/words.out`): the mismatch, VUID-vkCmdWaitEvents2-pEvents-10788, in Step 1's words, and a hazard at R's
dispatch, whose words say the synchronization allows the read at `FRAGMENT_SHADER` but must allow it at
`COMPUTE_SHADER`. The layer judged the wait by the wait's own info. By the specification it is worse than a wrong
stage: a set's signal counts for a wait only when "The event was signaled by a vkCmdSetEvent2 command that occurred
earlier in submission order with a dependencyInfo parameter exactly equal to the element of pDependencyInfos at index
i" (Vulkan-Docs 1.4.357, `vkCmdWaitEvents2`). A wait whose info is not the set's does not count that set at all.

X writing A is work the event does not order: the set covers the work before it, and X is after it. R read X's black,
C wrong in every column, as the commands say: the last write to A before R's read is X's, which nothing orders. X's
write after W's is a write-after-write as well, which nothing orders either. The layer reported both, the
write-after-write at X's dispatch and the read-after-write at R's: two errors in all here. Work between a set and its
wait must not touch what the event guards.

## Step 4 · Measured: an event nothing sets, and the host {background}

The wait recorded and the set not; then the event made without `DEVICE_ONLY` and set by the host, 100 ms after the
submit:

@terminal renders/make.out 22-34

Nothing set the event, and the GPU waited for it: the fence was still unsignalled after 2 seconds, and would have been
for ever. Layer 1.4.357 reported the hazard, and the mistake itself, VUID-vkCmdWaitEvents2-pEvents-03841, in the
specification's words: "if [[barriers]] in the ith element of pDependencyInfos do not include host operations, the ith
element of pEvents must be signaled by a corresponding vkCmdSetEvent2 that occurred earlier in submission order".

Set by the host, the GPU waited until it was (the fence still unsignalled after 100 ms), then went on: the program's
messenger let the host's set through. The same words forbid it, and two more: an event set by `vkSetEvent` may be
waited for only with barriers whose first scope (the work the wait waits for) holds host operations alone
(VUID-vkCmdWaitEvents2-pEvents-03839), and then "must be signaled before vkCmdWaitEvents2 is executed"
(VUID-vkCmdWaitEvents2-pEvents-03840). The layer reported a third rule at the host's set,
VUID-vkSetEvent-event-09543: "event must not be waited on by a [[command buffer]] in the pending state" (pending:
submitted, and not yet finished). So the framework's events are device-only.

## Step 5 · Measured: the second run {background}

The command buffer of Step 2 submitted twice, the event not reset; then reset at the end, after R:

@terminal renders/make.out 35-44

Both ran, and layer 1.4.357 said nothing about either. An event is one flag: left set, the second run's wait can find it
set by the first run, ahead of this run's set, and wait for nothing. Nothing here showed it. The specification says
what becomes of that run's set (Vulkan-Docs 1.4.357, `vkCmdSetEvent2`): "If event is already in the signaled state when
vkCmdSetEvent2 is executed on the device, then vkCmdSetEvent2 has no effect, no event signal operation occurs, and no
dependency is generated." The reset at the end is what makes each run start with the event unset.

Where the reset may go has a rule of its own, VUID-vkCmdResetEvent2-event-03832: "There must be an execution dependency
between vkCmdResetEvent2 and the execution of any vkCmdWaitEvents2 that includes event in its pEvents parameter". A
reset recorded after the wait, at the stage of the work after the wait (`COMPUTE_SHADER` here, after R; `COPY` in this
lesson's GPU test, after the copy), is ordered after it: that work waits for the wait, and the reset waits for that
work. Recorded at no stage instead (`VK_PIPELINE_STAGE_2_NONE`), the reset waits for no work, and layer 1.4.357
reported that rule:

@terminal renders/make.out 60-63

The specification's sentence about a set of an event already set also settles a second set inside one run: it has no
effect, so the event stays set by the first set, and a wait is held to the first set's info. Two sets with no reset
between, the second after X and with another info (its destination stage `FRAGMENT_SHADER`), and the wait with each of
the two infos in turn:

@terminal renders/make.out 45-59

Waited for with the second set's info, the layer reported the mismatch of Step 3
(VUID-vkCmdWaitEvents2-pEvents-10788); with the first set's info, it did not. Both times it reported the two sets
themselves, twice, in its own words (`renders/words.out`): the event "is set after a previous vkCmdSetEvent2 without
an intervening execution dependency. This is a race condition and may result in data hazards." And both times, with
the second set there, it reported the read-after-write at R's dispatch, which Step 2's split, with one set, did not
have. C came out right on this GPU each time. A second set before a reset is a mistake, whatever its info.

## Step 6 · Where a graph can split {background}

Lesson 65's edges say which pass waits for which. An edge whose two passes are next to each other in the order has
nothing to let run between them: one barrier. An edge with passes between them can be split, its set after the earlier
pass and its wait before the later, unless a pass between uses the same resource. If that pass writes it, that is
Step 3's mistake, work between the set and the wait touching what the event guards. If it only reads it, the reason is
the specification's, and was not measured here: a split barrier that changes the layout changes it at the set (Step 1),
before the pass between runs, so that pass would meet the image already in the later pass's layout. The plan keeps one
rule for both. Then it is one barrier too:

@figure plan

The plan decides only where to split. Which barrier each edge gets is Lesson 66's `BarrierFor`, from the uses on its
two sides; a resource that a pass between also uses has that pass's own edges, and their barriers say which layout the
resource is in by then. The order must be valid (Lesson 65's `OrderIsValid`): the plan never splits an edge whose two
passes are the wrong way round.

A check of a recording's event commands, before it is recorded, comes from Steps 3 to 5: a wait with nothing set
before it (Step 4), a wait whose info is not its set's (Step 3), a set of an event already set (Step 5), and, for a
recording submitted again, an event left set at the end (Step 5).

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Sync/Events.cpp` (new) | `Event`; `ImageBarrierFor`, `MakeDependencyInfo`, the three commands; `CheckEventSteps`; `PlanSplits` | 8 to 11 |

`Events.hpp` is given, with `Event`, `EventCommand`, `EventStep` and `SplitPoint`. `Events.cpp` starts as every file
in `frg/src` does (`frg/src/README.md`): its module's `Pch.hpp`, the headers it uses, a `using namespace` line for each
other module whose names it uses (`FRG::Core` for `Result` and the log, `FRG::Devices` for `Device`, `FRG::FrameGraph`
for Lesson 66's `Barrier` and Lesson 65's `PassDescription`), then its definitions inside `namespace FRG::Sync`. Run
`TestEngine.bat 69` (Linux: `./TestEngine.sh 69`) before writing anything. All 14 tests wait:

@terminal sim/step-0.txt 3-51

# Part 3 · Build it

## Step 8 · The event {quick} `static Core::Result<Event> Create(const Devices::Device& device);   VkEvent Handle() const noexcept;`

@job
An `Event` owns one `VkEvent`: the flag that a split barrier's two halves share (Step 1). `Create` makes one, unset,
that only commands will ever set, wait for or reset; `Handle` gives the handle to the commands of Step 9. Its file,
`frg/src/Sync/Events.cpp`, is new: it needs its log category, `FRG_LOG_CATEGORY_FILE(Event)`, and the deleter
that `UniqueHandle` calls.

@idea
1. **Made like a fence.** An event is made the way [Lesson 15](lesson:15#step-12)'s `Fence::Create` makes a fence: a
   create info, one create call, and the handle owned by a `UniqueHandle` ([Lesson 01](lesson:1)) whose deleter knows
   the device. Most of this step is that plumbing.
2. **The one decision: who may touch it.** Step 4 measured the host setting an event that a dispatch waits for, and
   the specification forbids it. An event made with `VK_EVENT_CREATE_DEVICE_ONLY_BIT` says, once and for all, that no
   host will touch it, and Vulkan holds the program to that: the host may then not set it either
   (VUID-vkSetEvent-event-03941).
3. **A refused call is `VulkanCallFailed`**, naming the call, as everywhere in the framework, logged once under the
   file's category, which `FRG_LOG_CATEGORY_FILE` ([Lesson 05](lesson:5)) declares at the top of the file.
4. **A deleter that may have nothing to do.** A default-made event has no device: its deleter must not call Vulkan.

@plan
1. Start `Events.cpp` as Step 7 says, and at the top of the namespace `FRG::Sync` name the file's log category with
   `FRG_LOG_CATEGORY_FILE` and the name `Event`.
2. The deleter: when it has both a handle and a device, destroy the handle with `vkDestroyEvent`; otherwise do nothing.
   `Handle()` returns the owned handle.
3. `Create`: a zeroed `VkEventCreateInfo` (sType `VK_STRUCTURE_TYPE_EVENT_CREATE_INFO`) whose flags are
   `VK_EVENT_CREATE_DEVICE_ONLY_BIT`; call `vkCreateEvent` with the device's handle and it.
4. A negative result is an `ErrorCode::VulkanCallFailed` error naming `vkCreateEvent`, with the result: log it as an
   error and return it.
5. Otherwise make an `Event` (its constructor is private, and `Create` is a member, so it may), owning the handle with a
   deleter that holds the device's handle, and return it.

@rules
the deleter calls `vkDestroyEvent` only when it has both a device and a handle | `vkDestroyEvent` needs a valid device (`VUID-vkDestroyEvent-device-parameter`), which a default-made deleter has not. A null handle would be allowed (`VUID-vkDestroyEvent-event-parameter`), but then there is nothing to destroy. No test destroys a default-made event: checked only by reading it (`renders/mutations.out`, "08 a deleter without a device calls Vulkan (passes)").
the event is made with `VK_EVENT_CREATE_DEVICE_ONLY_BIT` | the header's "What must hold". Step 4: a host set of an event a dispatch waits for is forbidden; the flag says no host will touch it, and brings its own rule, VUID-vkSetEvent-event-03941: "event must not have been created with VK_EVENT_CREATE_DEVICE_ONLY_BIT". Nothing in Vulkan reads the flag back, and the tests never let the host touch the event, so this is checked only by reading it (`renders/mutations.out`, "08 event: not device-only (passes)").
a failed `vkCreateEvent` is `VulkanCallFailed`, naming `vkCreateEvent`, logged once | the header. No test makes it fail, so this is checked only by reading it (`renders/mutations.out`, "08 the failure names another call (passes)").
the event keeps the device's handle in its deleter, and `Handle` returns the owned handle | the test makes an event and expects a handle that is not `VK_NULL_HANDLE` (`renders/mutations.out`, "08 Handle gives no handle").

@checks The test makes a real event, so it needs a GPU: on a machine without one it is skipped, and says so. What you see now is from a machine with one (the course's GPU).

@hint
`Create` is a static member, so it can use the private default constructor. The structure is `VkEventCreateInfo`;
its only field to set besides `sType` is `flags`. The owner is
`UniqueHandle<VkEvent, EventDeleter>(handle, EventDeleter{device.Handle()})`.
`FRG_LOG_CATEGORY_FILE(Event)` goes once at the top of the file, inside `namespace FRG::Sync`: it declares the
`LogCategory()` that the error's logging line names. Mine has it as the first line of this step's code.

@pseudo
FRG_LOG_CATEGORY_FILE(Event)
    (once, at the top of the file, inside namespace FRG::Sync)

EventDeleter(handle): if handle and owner: vkDestroyEvent(owner, handle)
Handle = event_.Get()

Create(device):
    info = { sType, flags = VK_EVENT_CREATE_DEVICE_ONLY_BIT }
    result = vkCreateEvent(device, info, -> handle)
    if result < 0:
        log and return Error(VulkanCallFailed, "vkCreateEvent", result)
    event_ = the handle, owned with the device's handle
    return the event

@mine

@seen One test passes, the event's own. The rest wait for the commands, the check and the plan.

## Step 9 · The commands {quick} `VkImageMemoryBarrier2 ImageBarrierFor(const FrameGraph::Barrier& barrier, VkImage image, VkImageAspectFlags aspect) noexcept;   VkDependencyInfo MakeDependencyInfo(std::span<const VkImageMemoryBarrier2> barriers) noexcept;   void RecordSetEvent(VkCommandBuffer commandBuffer, const Event& event, const VkDependencyInfo& info) noexcept;   void RecordWaitEvent(VkCommandBuffer commandBuffer, const Event& event, const VkDependencyInfo& info) noexcept;   void RecordResetEvent(VkCommandBuffer commandBuffer, const Event& event, VkPipelineStageFlags2 stage) noexcept;`

@job
Five small functions. `ImageBarrierFor` turns one of Lesson 66's `Barrier`s, the one `BarrierFor` derives for an
edge, into the `VkImageMemoryBarrier2` that Vulkan takes, on the whole of `image`. `MakeDependencyInfo` wraps a span of
such barriers in a `VkDependencyInfo`. `RecordSetEvent`, `RecordWaitEvent` and `RecordResetEvent` record the three
commands of a split barrier into a command buffer. None of them can fail: they fill structures and record commands.

@idea
1. **The table's barrier, in Vulkan's structure.** [Lesson 66](lesson:66#step-9)'s `BarrierFor` gives the `Barrier`
   an edge needs: two stages, two accesses, two layouts. It returns a `std::optional<Barrier>`, empty when no barrier
   is needed, and `ImageBarrierFor` takes the `Barrier` inside it (the test passes `*b`). `ImageBarrierFor` copies
   those six into a `VkImageMemoryBarrier2` and adds what the table does not say: the image, all of it (every level and every layer,
   through the aspect given), and no queue family transfer, which is [Lesson 59](lesson:59)'s, with barriers of its own.
2. **One info for both halves.** The set and the wait must carry the same dependency info, exactly (Step 1). The way to
   make that true is to make the info once, with `MakeDependencyInfo`, and pass that one value to both commands:
   nothing is typed twice, so nothing can differ.
3. **The info points; it does not copy.** A `VkDependencyInfo` holds the address of its barriers, so the barriers must
   outlive it (the header). That is the caller's to keep: an array of barriers that lives as long as the recording.
4. **One command each.** The set is `vkCmdSetEvent2` with the event and the info. The wait is `vkCmdWaitEvents2`, which
   takes an array of events and an array of infos: one event's handle in a local, and its address, is an array of one.
   The reset is `vkCmdResetEvent2` with a stage.
5. **The reset's stage.** Step 5 answered it: the stage of the work recorded after the wait. That work waits for the
   wait, and the reset waits for that work, so the reset is ordered after the wait (VUID 03832).
6. **Nothing to fail.** The three Vulkan commands return nothing, so there is no result to pass on.

@plan
1. `ImageBarrierFor`: a zeroed `VkImageMemoryBarrier2` (sType `VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2`) with the
   barrier's two stages, two accesses and two layouts, each in its field; both queue family indices
   `VK_QUEUE_FAMILY_IGNORED`; the image given; a subresource range of the aspect given, base level `0u`, level count
   `VK_REMAINING_MIP_LEVELS`, base layer `0u`, layer count `VK_REMAINING_ARRAY_LAYERS`. Return it.
2. `MakeDependencyInfo`: a zeroed `VkDependencyInfo` (sType `VK_STRUCTURE_TYPE_DEPENDENCY_INFO`), its image-barrier
   count the span's size and its image barriers the span's data; nothing else. Return it.
3. `RecordSetEvent`: record `vkCmdSetEvent2` with the command buffer, the event's handle and the info's address.
4. `RecordWaitEvent`: put the event's handle in a local, and record `vkCmdWaitEvents2` with a count of `1u`, the local's
   address and the info's address.
5. `RecordResetEvent`: record `vkCmdResetEvent2` with the event's handle and the stage given.

@rules
`ImageBarrierFor` copies the barrier's six fields: `srcStage`, `srcAccess`, `dstStage`, `dstAccess`, `oldLayout`, `newLayout` | the header's "What must hold": "The six fields (the two stages, the two accesses, the two layouts) are barrier's". The reason: both halves are then the table's, with nothing typed by hand to differ between the set and the wait. The test takes `BarrierFor(TransferDest, TransferSource)` and reads each of the six back, and the `sType`.
both queue families `VK_QUEUE_FAMILY_IGNORED` | the header: "there is no queue family transfer (IGNORED on both sides)". The test checks both.
`image`, and the range: `aspect`, every level (`VK_REMAINING_MIP_LEVELS`) and every layer (`VK_REMAINING_ARRAY_LAYERS`), from level 0 and layer 0 | the header: "the range is every mip level and layer of image, through aspect". The test checks the aspect, the level count and the layer count.
`MakeDependencyInfo`: its `sType`, `imageMemoryBarrierCount` and `pImageMemoryBarriers` from the span; every other field 0 | the header: "A dependency info of barriers, pointing at them". The test checks the `sType`, the count, that the pointer is the array it gave, and that there are no memory or buffer barriers. No test reads `pNext` or `dependencyFlags` back, and no run here measured a wrong one. A `vkCmdSetEvent2` info's `dependencyFlags` must be 0, or the asymmetric flag of Step 1 that the framework does not use (`VUID-vkCmdSetEvent2-dependencyFlags-03825`, in the 1.4.357 registry's words), and a zeroed info's is 0.
`RecordSetEvent` records `vkCmdSetEvent2` with the event's handle and the info | the header. The GPU test sets the event after a copy into A and waits for it before the copy out of A. With nothing set, layer 1.4.357 reports the wait at the submit (VUID-vkCmdWaitEvents2-pEvents-03841), the tests' messenger stops the submit, and the test fails at once: "the submit failed". A layer that let the submit through would leave the wait waiting for ever (Step 4); the test then ends the run after five seconds and says why (`renders/mutations.out`, "09 set: nothing recorded"; `renders/hang.out`, both ways).
`RecordWaitEvent` records `vkCmdWaitEvents2` with one event and the same info | the header: "The wait's info must be the set's, exactly". Without the wait, nothing orders the copy out of A after the copy into it (`renders/mutations.out`, "09 the wait records nothing").
`RecordResetEvent` records `vkCmdResetEvent2` with `stage` | the header: "the stage of the work after which the event is reset". Step 5: a reset at the stage of the work after the wait is ordered after the wait (VUID-vkCmdResetEvent2-event-03832). The GPU test resets at `COPY`, after the copy that follows the wait. Step 5 measured a reset at no stage in a plain program: layer 1.4.357 reported that VUID (`renders/make.out`, run 11); with the same change here, the GPU test fails (`renders/mutations.out`, "09 the reset at no stage").

@checks The GPU test records a barrier into each image (made with `ImageBarrierFor` and `MakeDependencyInfo`), a copy into A, the set, a copy into B, the wait, a copy out of A and the reset, and expects the layer silent and pixel 5 of A read back as it was written. It needs a GPU. If `RecordSetEvent` records nothing, validation layer 1.4.357 reports the wait for an event nothing set when the commands are submitted (VUID-vkCmdWaitEvents2-pEvents-03841), the tests' messenger stops the submit, and the test fails at once with "the submit failed: vkQueueSubmit2(handle_, 1, &submit, [[fence]])" (measured: `renders/hang.out`, run 1, under 0.2 seconds of wall-clock time for the lesson's tests; in that run the layer had already reported a read-after-write hazard at the copy out of A, while the commands were recorded, so a learner sees two errors before the FAILED line). Where the submit goes through, the wait waits for ever (Step 4), and the test waits for its commands at most five seconds: then it prints its FAILED line with the reason and ends the whole run there, so the tests after it do not run (`renders/hang.out`, run 2, with that one message muted: 5.1 seconds of wall-clock time in all). What you see now is from a machine with a GPU (the course's), and a `RecordSetEvent` that records.

@hint
`Barrier` and `BarrierFor` are [Lesson 66](lesson:66#step-9)'s, in `RenderGraph.hpp`. A `VkImageSubresourceRange` is
`{aspect, baseMipLevel, levelCount, baseArrayLayer, layerCount}`. `std::span` has `size()` and `data()`. The three
Vulkan calls are `vkCmdSetEvent2`, `vkCmdWaitEvents2` and `vkCmdResetEvent2`; the wait takes a count and pointers,
so `&handle` of a local `VkEvent` is the array of one.

@pseudo
ImageBarrierFor(barrier, image, aspect):
    m = zeroed VkImageMemoryBarrier2, sType set
    m.srcStageMask, srcAccessMask, dstStageMask, dstAccessMask,
      oldLayout, newLayout = the barrier's six fields
    m.src and dst queue family = VK_QUEUE_FAMILY_IGNORED
    m.image = image
    m.subresourceRange = { aspect, level 0, VK_REMAINING_MIP_LEVELS,
                           layer 0, VK_REMAINING_ARRAY_LAYERS }
    return m

MakeDependencyInfo(barriers):
    info = zeroed VkDependencyInfo, sType set
    info.imageMemoryBarrierCount = barriers.size()
    info.pImageMemoryBarriers    = barriers.data()
    return info

RecordSetEvent(cb, event, info):   vkCmdSetEvent2(cb, event, &info)
RecordWaitEvent(cb, event, info):
    handle = event.Handle()
    vkCmdWaitEvents2(cb, 1, &handle, &info)
RecordResetEvent(cb, event, stage): vkCmdResetEvent2(cb, event, stage)

@mine

@seen 4 of 14 pass. Ten wait: five for `CheckEventSteps`, five for `PlanSplits`.

## Step 10 · The check {think} `std::vector<std::string> CheckEventSteps(const std::vector<EventStep>& steps, bool resubmitted);`

@job
`CheckEventSteps` checks a recording's event commands before anything is recorded, as data: a list of `EventStep`s,
each a command (`Set`, `Wait` or `Reset`), a number that names its event and a number that names its dependency info,
and whether the recording will be submitted again. It returns one message for each mistake of Steps 3 to 5, in the
order found; empty when there is none. No Vulkan call.

@idea
1. **An event is one flag** (Step 5). So walk the steps keeping, for each event, the flag and the info of the set that
   raised it, the way the GPU would: a set raises the flag, a reset lowers it, and a wait only looks.
2. **One state for each event, made when first named.** An event no step has named yet is not set: a map from the
   event's number to its state makes an unset one the first time it is asked, and keeps the events in number order.
3. **At a wait, two questions, in order.** Is the flag up at all? If not, the wait waits for ever (Step 4), and that
   is the mistake to name: there is no set whose info counts. If it is up, was it raised with this info (Step 3)? A step
   adds at most one message.
4. **At a set: is it already up?** Then this set has no effect (Step 5, the specification's sentence): the flag stays
   up, with the info of the set that raised it. It is still a mistake worth naming: the layer reports two sets with
   no reset between as a race (Step 5). Only a set that finds the flag down raises it, with its own info.
5. **At the end, only for a recording that runs again.** Any flag still up is found set by the next run's wait (Step
   5): one message for each such event, in event order.
6. **Messages in the order found.** As the steps are walked, the end's last: the order a reader goes through the
   recording.

@plan
1. Inside `CheckEventSteps`, a small struct of a "set" flag (false to start) and an info number (`0u`), and a
   `std::map` from event number to it.
2. For each step: take its event's state from the map, and the event's number in words with `std::to_string`.
3. A `Wait`: if the state is not set, add the hang message; otherwise, if the state's info is not the step's, add the
   info message. Change nothing.
4. A `Set`: if the state is set, add the second-set message and change nothing. Otherwise mark it set, with the
   step's info.
5. A `Reset`: mark it not set.
6. After the steps, only when the recording is resubmitted: for each event in the map, in order, that is still set,
   add the left-set message. Return the messages. The rules below give each message's exact words.

@rules
one state for each event number, unset until a step names it: whether it is set, and the info of the set that set it | the header: "An event no step has named yet is not set". One flag for each event (Step 5). The test sets event 0 and waits for event 1, and expects the message about event 1 and none that mentions "event 0".
a `Wait` for an event not set: "waits for event N, which nothing set before it: the GPU waits for ever" | the header. Step 4: a wait with nothing set is the one that hangs, so it is asked first. The test waits with no set, and after a set and a reset, and looks for the message both times.
else, a `Wait` whose info is not the set's: "waits for event N with another dependency info than its set's" | the header. Step 3: layer 1.4.357 reported the mismatch, but only after the commands that use it were recorded (its report came after the hazard at R's dispatch); the check names it before anything is recorded. The test sets with info 7 and waits with 8 (the message), then with 7 (no message).
a wait for an unset event gets only the first message | the header: "A step adds at most one message, the first that applies". The tests search the list for each message, so a second one here would pass them: this is checked only by reading it (`renders/mutations.out`, "10 both messages for an unset wait (passes)").
a `Wait` changes nothing | waiting reads the flag; only a reset lowers it (the header). The test of an event left set does a set, then a wait, and expects the event still set at the end: a wait that lowered the flag would lose that message (`renders/mutations.out`, "10 a wait lowers the flag").
a `Set` of an event already set: "sets event N again before a reset", and the state stays as it was, with the first set's info; a `Set` of an event not set sets it, with this step's info | the header: "A Set of an event already set changes nothing: the event keeps the info of the Set that set it". Step 5: the specification's sentence, and the measurement: for a wait with the second set's info layer 1.4.357 reported the mismatch, for a wait with the first set's it did not, and the two sets it reported as a race. The test sets event 2 twice and looks for the message; then it sets event 0 with info 7 and again with info 8, and expects the info message for a wait with 8, and none for a wait with 7 (`renders/mutations.out`, "10 a second set replaces the info").
a `Reset`: the event is not set | the header: "a Reset makes it not set". The next set starts clean. With a reset that does nothing, three tests fail: the wait after a set and a reset, the second set after a reset, and the event left set (`renders/mutations.out`, "10 check: reset ignored").
when `resubmitted`: each event still set at the end, in event order: "event N is still set at the end: the next submission's wait finds it set, and waits for nothing" | the header. Step 5: once, an event left set is harmless; run again, the next run's wait can find it set by the run before. The test expects no message for a set and a wait submitted once, this one when submitted again, and none with a reset at the end.
the messages in the order of the steps, the end's last | the header: "after the steps' messages". The tests search the list, so the order is checked only by reading it (`renders/mutations.out`, "10 the messages in reverse order (passes)").

@checks

@hint
A `std::map<uint32_t, State>`, `State` a small struct of `set` and `info`, does both jobs: `events[step.event]` makes
an unset state the first time an event is named, and walking the map at the end goes in event order. A `switch` on
`step.command` keeps the three cases apart; `std::to_string` makes N.

@pseudo
State = { set = false, info = 0 }
events = map from event number to State;  messages = empty
for each step:
    e = events[step.event]                  (made unset if new)
    N = step.event
    Wait:
        if not e.set:
            "waits for event N, which nothing set before it:
             the GPU waits for ever"
        else if e.info != step.info:
            "waits for event N with another dependency info than
             its set's"
    Set:
        if e.set: "sets event N again before a reset"
                  (nothing changes: the first set's info stays)
        else:     e.set = true;  e.info = step.info
    Reset:
        e.set = false
if resubmitted:
    for each event N, in order, whose state is set:
        "event N is still set at the end: the next submission's
         wait finds it set, and waits for nothing"
return messages
(each message is one line; the breaks above are only for the page)

@mine

@seen 9 of 14 pass. The five tests of the plan wait for `PlanSplits`.

## Step 11 · The plan {think} `std::vector<SplitPoint> PlanSplits(const std::vector<FrameGraph::PassDescription>& passes, const std::vector<uint32_t>& order);`

@job
`PlanSplits` decides, for every edge of Lesson 65's graph and every resource the edge is on, whether an event can split
its barrier. `order` is the order the passes run in. The result is one `SplitPoint` for each edge and resource: the
earlier pass (`writer`), the later one (`reader`), the resource, and `split`, true when the barrier's first half can go
after the writer and its second before the reader. Which barrier each edge gets is not decided here (Step 6). No
Vulkan call, nothing fails.

@idea
1. **The edges are Lesson 65's.** [Lesson 65](lesson:65#step-8)'s `DependenciesOf` gives, for one pass, the passes it
   must wait for, as pass numbers. Each such edge is a barrier somewhere in the frame; the only question here is
   whether it can be split. Step 6 and its figure are the whole of it.
2. **Positions, not numbers.** "Between" means between in the order the frame runs, not between in pass numbers. So the
   first thing to know is each pass's position in `order`.
3. **One point for each resource.** An edge can be on several resources, and each is its own image with its own
   barrier and layouts: the resources both passes use, where at least one of the two writes. Two reads need no wait.
4. **Worth splitting?** Only when something runs between the two passes: with the reader's position more than one past
   the writer's. Next to each other, a split is two commands where one barrier does.
5. **Allowed?** Only when nothing that runs between touches the resource, reading or writing. A write there is Step
   3's mistake, work between a set and its wait touching what the event guards; a read there meets the layout change
   that a split barrier makes at its set (Step 6).
6. **The trap is the comparison.** An order that is not valid puts a reader before its writer, and a difference of
   unsigned positions then wraps round to a large number: "split". Compared with "greater than", such an edge is never
   split. The order is the caller's to check ([Lesson 65](lesson:65#step-9)'s `OrderIsValid`); every edge is planned
   anyway, split or not, because the caller needs a barrier for each.

@plan
1. A table of positions, one entry for each pass: for each index of the order, the pass at that index has that
   position.
2. For each pass of the order in turn, the reader: its edges are what `DependenciesOf` gives for the passes and that
   reader; sort them by position, with `std::sort` and a lambda that compares two passes' positions.
3. For each of those, the writer: collect each resource that a use of the reader and a use of the writer share, where
   at least one of the two accesses is not `Access::Read`, each once (`std::find` before adding), and sort them by
   number.
4. For each such resource: there is room when the reader's position is greater than the writer's position plus one
   (compared, never subtracted). While there is room, look at each pass at a position strictly between the two; if any
   of its uses names the resource, there is no room.
5. Append a `SplitPoint` of the writer, the reader, the resource, and the room as its split. After every reader, return
   the plan.

@rules
`position[p]` is pass `p`'s index in `order` | the header ("at least one pass runs between the two in order"): the passes between are those between in the order the frame runs. The test of every edge runs the passes in the order 1, 0, 2, 3, where numbers and positions differ.
each pass of `order` in turn is the reader; its edges are `DependenciesOf(passes, reader)`, Lesson 65's, taken in order of their position | the header: "In order of the reader's position, then the writer's". An edge is exactly a wait: no edge, no barrier to split. The test expects d's two edges with b, at position 0, before a, at position 1.
for each edge, the resources both passes use where at least one of the two writes (an access that is not `Read`), each once, in order of resource number | the header: "each resource both touch with at least one write", "then the resource". Each resource is its own image, with its own barrier and layouts. The test gives one edge resources 5 and 4, named 5 first, and expects 4 then 5. Two passes that both only read a resource get no point on it: the test's c and e both read resource 0, and their only point is on resource 2, which c writes. No test has a pass that names one resource twice, so "each once" is checked only by reading it.
`writer` is the edge's earlier pass, even when it only reads | the header: "the earlier pass of the edge ... on a write-after-read edge it only reads". `DependenciesOf` gives write-after-read edges too. The test has r read resource 5 and w then write it, and expects a point with r as `writer` (`renders/mutations.out`, "11 writer and reader swapped").
`split` only when `position[reader] > position[writer] + 1` | the header: "Adjacent, there is nothing to run between: one barrier". Step 6: next to each other, a plain barrier is one command, not two. The test runs a and c next to each other and expects no split.
compared with `>`, never by a difference | the header: "An edge whose two passes are the wrong way round is still planned, and never split". In such an order `position[reader] - position[writer]` in `uint32_t` wraps round to a number above 1. The test runs c before a, and expects that edge planned and not split.
and only when no pass at a position between the two uses the resource at all, reading or writing | the header: "none of the passes between uses that resource". Step 3 measured a write between a set and its wait; for a read between, Step 6 gives the specification's reason, the layout change at the set, which no run here measured. The test with b reading resource 0 between a and c expects no split; with b touching only resource 1, a split.
every edge and resource gets a point, split or not | the header: "One SplitPoint for each pass in order, each of its DependenciesOf, each resource". The caller needs a barrier for each, split or whole. The test of every edge expects exactly three points for its four passes, and checks their fields (`renders/mutations.out`, "11 only split edges planned").

@checks

@hint
`DependenciesOf` is [Lesson 65](lesson:65#step-8)'s, in `RenderGraph.hpp`; it returns pass numbers. `std::sort` with a
lambda that compares `position[x]` and `position[y]` puts them in run order. For the shared resources, a small vector,
`std::find` to keep each once, and `std::sort`. The loop over the passes between goes from `position[writer] + 1` up
to, not including, `position[reader]`.

@pseudo
position[p] = the index of p in order, for each p in order
plan = empty
for each pass reader, in order:
    writers = DependenciesOf(passes, reader),
              sorted by position
    for each writer:
        shared = each resource that reader and writer both use,
                 where at least one access is not Read; each once;
                 sorted by number
        for each resource in shared:
            room = position[reader] > position[writer] + 1
            for each position k strictly between the two, while room:
                if pass order[k] uses resource: room = false
            append { writer, reader, resource, split = room }
return plan

@mine

@seen All 14 pass.

# Run the tests

## Step 12 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 69)
TestEngine.bat 69
REM this lesson and every one before it
TestEngine.bat 69 upto
```

@tests
An image barrier carries a Lesson 66 barrier whole | the six fields
A dependency info points at its barriers | one info
A wait for an event nothing set is reported | the hang
A wait must use its set's dependency info | exactly equal
An event set twice before a reset is reported | a second set
An event left set is reported when the recording is submitted again | the reset
Events are checked one by one | one flag each
A barrier with work between its two passes can be split | split
Work between that touches the resource keeps the barrier whole | Step 3's rule
Two passes next to each other get one barrier | not split
Every edge is planned, on every resource it shares | every edge
Two reads of one resource need no event | no false edge
An event can be made | a handle
A split barrier orders a copy after the write it waits for, with other work between | on the GPU

**Done when** all 14 pass, and `TestEngine.bat 69 upto` passes too. Two need a GPU; on a machine without one they are
skipped, and say so. With a `RecordSetEvent` that records nothing, the last one fails at once: validation layer
1.4.357 reports the wait, and the tests' messenger stops the submit. Where the submit goes through, the wait waits for ever (Step 4),
and the test waits for its commands at most five seconds, then says so and ends the run, rather than hanging it.

`renders/mutations.py` makes 33 small changes to the reference code of this lesson, one at a time, and runs these tests
on each (18 in each run: these 14, and the 4 of the test framework's own `TestCraft.cpp`); `renders/mutations.out`
names the tests that catch each one. 28 are caught. The changes whose names end in "(passes)" break a
rule that the page above says is checked only by reading it: among them the event made without `DEVICE_ONLY`, which
nothing in Vulkan reads back; the flag changes what the host may do with the event, and these tests never let the host
touch it. One change is a `RecordSetEvent` that records nothing: on layer 1.4.357 the GPU test failed at once, the
submit stopped by the tests' messenger (`renders/hang.out`, run 1); with that one message muted, the test ended the run
after its five seconds, saying why (run 2, 5.1 seconds of wall-clock time in all).

@box At work
Split barriers are how a renderer gives a GPU work to do while a write is made ready: the set as early as the write
allows, the wait as late as the read allows. Whether that buys time depends on the GPU; it was not measured
here. What does not depend on the GPU are Steps 3 to 5: the infos equal, nothing between that touches what is
guarded, and a reset before the next run.
@end

# Where this shows up next

- [Lesson 70](lesson:70) is async compute and its hazards: work on a second queue, which no barrier of the first
  orders.
