lesson: 69
title: Events and split barriers
emoji: 🚦
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then four steps, each checked.
shape: 4

# Warm-up

One fixit from Lesson 68, about ten minutes. A colleague's second dispatch waits for the first, and the layer still
reports a hazard: before you open a hint, say which of a barrier's two promises their barrier makes.

@fixit 68a

# Before you start

@outcome
A barrier in two halves: an event set after the work it waits for, and waited for before the work that needs it, with
other work free to run between. Measured first, on the course's GPU, with the validation layer's synchronization
checks on: a split barrier around a dispatch that touches nothing it guards, and every likely mistake with events.
One of them waits for ever. Then where a render graph can split its barriers, from Lesson 65's edges. Your FRG gains
a new file, `Events.cpp`. 14 tests, 2 of which need a GPU.

**Time:** about two hours. Ten minutes of warm-up, forty of reading with measurements, then four steps, each checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One barrier, in two halves {background}

**What it is for.** A frame often holds work that has nothing to do with what a barrier guards. A barrier holds that
work back too.

**Where it sits.** A barrier ([Lesson 26](lesson:26#step-2), Step 2) is a command between two pieces of work that makes
the second wait for the first. The work before it, in its *source stages*, finishes and its writes are made visible
before the work after it, in its *destination stages*, starts ([Lesson 68](lesson:68#step-1), Step 1). It is recorded
with `vkCmdPipelineBarrier2(cb, &info)`, `info` a `VkDependencyInfo` holding the image barriers
([Lesson 26](lesson:26#step-14), Step 14).

Three compute dispatches: W writes image A, X writes image B, R reads A. R must wait for W; X need wait for nothing.
All three run at the same stage, `COMPUTE_SHADER`, so a barrier on A at that stage makes each dispatch after it wait
for each one before it. Recorded after W, it holds X back too; recorded after X, it makes R wait for X.

An *event* (`VkEvent`) is a flag on the GPU that commands set, wait for and reset. It splits a barrier in two:

- `vkCmdSetEvent2`, recorded after W, sets the event once the work before it is done: the first half.
- `vkCmdWaitEvents2`, recorded before R, holds the work after it until the event is set: the second half.

X, recorded between them, is in neither half: nothing makes it wait. This is a *split barrier*. A third command,
`vkCmdResetEvent2`, unsets the event (Step 5).

@figure split

Both halves take a `VkDependencyInfo`, and it must be the same one. Validation layer 1.4.357 carries the
specification's words (VUID-vkCmdWaitEvents2-pEvents-10788): "that command's dependencyInfo parameter must be exactly
equal to the ith element of pDependencyInfos", the *i*th being this event's info.

A barrier that changes an image's layout changes it at the set, not at the wait. The specification (Vulkan-Docs
1.4.357, `vkCmdSetEvent2`): "The second synchronization scope includes only the event signal operation, and any
[[queue family]] ownership transfers and image layout transitions defined by pDependencyInfo." Step 6 needs this.

@details Deeper: the one exception to "exactly equal"
The rule has one exception, a dependency flag of the newer extension `VK_KHR_maintenance9`,
`VK_DEPENDENCY_ASYMMETRIC_EVENT_BIT_KHR`. With it, the set carries only the source stages, in one memory barrier and no
image or buffer barriers (VUID-vkCmdSetEvent2-dependencyFlags-10785, -10786 and -10787). The framework does not use it,
so in this lesson the two infos are always equal.
@end

## Step 2 · Measured: a barrier split around other work {background}

Step 1's three dispatches, in plain Vulkan: `renders/measure69.cpp`, built with cl and run by `renders/make.py`
(output `renders/make.out`, the layer's whole messages `renders/words.out`). Each image is 64 texels; R writes into a
third image, C, what it reads from A at the next column. The machine: Windows 11, lavapipe (llvmpipe, a GPU in
software), validation layer 1.4.357 with its synchronization checks on, including the setting your framework turns on
for what shaders read and write ([Lesson 37](lesson:37#step-14), Step 14). The program's messenger only listens: it
answers `VK_FALSE`, so every call the layer reports on is still made.

@terminal renders/make.out 1-9

Split (run 1): the layer reported nothing, and C was right. With no event and no barrier (run 2, X still between W
and R): the layer reported Lesson 68's read-after-write hazard, and in this run C was right anyway. Whether X starts
earlier was not measured: the program times nothing, and this GPU runs on the CPU.

## Step 3 · Measured: the wait's info, and work between that is not free {background}

The wait given another dependency info than the set's (its destination stage `FRAGMENT_SHADER`); then X writing A,
between the set and the wait:

@terminal renders/make.out 10-21

With the other info, C came out right, but the layer reported the mismatch (VUID 10788) and a hazard at R: "it must
allow these accesses at VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT" (`renders/words.out`).

X writing A is work the event does not order: the set covers only the work before it. In this run R read X's black, so
C was wrong in every column. The layer reported X's write after W's, and also R's read after X's. Work between a set
and its wait must not touch what the event guards.

@details Deeper: a wait whose info is not the set's
The layer judged the wait by the wait's own info. By the specification it is worse. A command's set counts for a wait
only when "The event was signaled by a vkCmdSetEvent2 command that occurred earlier in submission order with a
dependencyInfo parameter exactly equal to the element of pDependencyInfos at index i" (Vulkan-Docs 1.4.357,
`vkCmdWaitEvents2`). A wait whose info is not the set's does not count that set at all. The rule's other case, a set
by the host, is Step 4's.
@end

## Step 4 · Measured: an event nothing sets, and the host {background}

The wait recorded and the set not; then the event made so that the host may touch it, and set by the CPU with
`vkSetEvent` 100 ms after the submit:

@terminal renders/make.out 22-34

Nothing set the event, and the GPU waited. The fence ([Lesson 15](lesson:15#step-4), Step 4: a flag the GPU sets when
a submission has finished) was still unsignalled after 2 seconds. Nothing could signal the event. The layer reported
VUID-vkCmdWaitEvents2-pEvents-03841: such an event "must be signaled by a corresponding vkCmdSetEvent2 that occurred
earlier in submission order".

Set by the host, the GPU waited until then, and went on. The layer reported the same rule, and at the host's set
VUID-vkSetEvent-event-09543: "event must not be waited on by a [[command buffer]] in the pending state" (*pending*:
submitted and not yet finished). So the framework's events are for commands only (Step 8).

@details Deeper: when the host may set an event
Two more rules of `vkCmdWaitEvents2` cover the host. An event that `vkSetEvent` sets may be waited for only by
barriers whose source stages are the host's alone (VUID-vkCmdWaitEvents2-pEvents-03839), and it then "must be signaled
before vkCmdWaitEvents2 is executed" (VUID-vkCmdWaitEvents2-pEvents-03840). 03841's full words begin "if [[barriers]]
in the ith element of pDependencyInfos do not include host operations".
@end

## Step 5 · Measured: the second run {background}

The command buffer of Step 2 submitted twice, with the event not reset; then with the reset at the end, after R:

@terminal renders/make.out 35-44

{os|Both ran, and the layer said nothing. An event|Both ran. With the event not reset, the layer reported a read-after-write hazard in the second run (line 37); with the
reset, nothing. An event} is one flag: left set, the second run's wait can find it set by the
first run and wait for nothing. {os|Nothing here showed it.|The copy came out right all the same: only the layer showed it.} The specification (Vulkan-Docs 1.4.357, `vkCmdSetEvent2`):
"If event is already in the signaled state when vkCmdSetEvent2 is executed on the device, then vkCmdSetEvent2 has no
effect, no event signal operation occurs, and no dependency is generated." A reset at the end makes each run start
unset.

The reset takes one stage, and waits for the work before it at that stage. At the stage of the work after the wait
(`COMPUTE_SHADER`, R's) it waits for R, which waited for the wait. At `VK_PIPELINE_STAGE_2_NONE` it waits for nothing,
and the layer reported VUID-vkCmdResetEvent2-event-03832, "There must be an execution dependency between
vkCmdResetEvent2 and the execution of any vkCmdWaitEvents2 that includes event in its pEvents parameter":

@terminal renders/make.out 60-63

The same sentence settles a second set inside one run: it has no effect, so the event keeps the first set's info. Two
sets with no reset between, the second after X with another info (`FRAGMENT_SHADER`), and the wait with each info:

@terminal renders/make.out 45-59

With the second set's info, the mismatch of Step 3; with the first's, none. Both times the layer reported the two
sets as a race ("This is a race condition and may result in data hazards", `renders/words.out`), and a hazard at R.
A second set before a reset is a mistake, whatever its info.

## Step 6 · Where a graph can split {background}

**What it is for.** A render graph ([Lesson 65](lesson:65)) records its passes in one order, with a barrier for each
edge. Where other passes run between an edge's two passes, that barrier can be split around them.

**Where it sits.** An *edge* is Lesson 65's: a later pass that must wait for an earlier one, because both use one
resource and at least one writes it. Lesson 65's `DependenciesOf` gives a pass's edges; Lesson 66's `BarrierFor` the
barrier each needs.

Two passes next to each other in the order have nothing between them: one barrier. With passes between, the set goes
after the earlier pass and the wait before the later, unless a pass between uses the resource. One that writes it is
Step 3's mistake; one that reads it would meet the layout change made at the set (Step 1), a reason from the
specification, not measured here. Four passes, in the order a, b, c, d:

@figure plan

The plan decides only where to split, not which barrier. The order must be valid (Lesson 65's `OrderIsValid`); an edge
whose passes are the wrong way round is never split.

Steps 3 to 5 also give a check of a recording's event commands, before anything is recorded:

- a wait with nothing set;
- a wait whose info is not its set's;
- a second set;
- an event left set for the next submission.

# Part 2 · Where the code goes

## Step 7 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Sync/Events.cpp` (new) | `Event`; `ImageBarrierFor`, `MakeDependencyInfo`, the three commands; `CheckEventSteps`; `PlanSplits` | 8 to 11 |

`Events.hpp` is given, with `Event`, `EventCommand`, `EventStep` and `SplitPoint`. `Events.cpp` starts as every file
in `frg/src` does (`frg/src/README.md`):

- its module's `Pch.hpp`;
- the headers it uses;
- a `using namespace` line for each other module whose names it uses (`FRG::Core` for `Result` and the log,
  `FRG::Devices` for `Device`, `FRG::FrameGraph` for Lesson 66's `Barrier` and Lesson 65's `PassDescription`);
- then its definitions inside `namespace FRG::Sync`.

Run `TestEngine.bat 69` from the `frg` folder before writing anything. All 14 tests wait, for ten functions:

@terminal sim/step-0.txt 4-52

# Part 3 · Build it

## Step 8 · The event {quick sim=8} `static Core::Result<Event> Create(const Devices::Device& device);   VkEvent Handle() const noexcept;`

An `Event` owns one `VkEvent`, made as [Lesson 15](lesson:15#step-12)'s `Fence::Create` makes a fence: a create info,
one create call, the handle owned by a `UniqueHandle` ([Lesson 01](lesson:1)) whose deleter keeps the device's handle.
`device` is the course's GPU, under the tests' messenger:

```
Result<Event> made = Event::Create(device);   // holds an Event
VkEvent handle = made->Handle();              // not VK_NULL_HANDLE: the VkEvent it owns
```

**The contract.** `Create` makes one `VkEvent` with `VK_EVENT_CREATE_DEVICE_ONLY_BIT`, owned with a deleter that holds
the device; a failed `vkCreateEvent` is `VulkanCallFailed` naming it, logged once. `Handle` gives the owned handle.

The flag promises that the host never touches the event (Step 4). On this page's event, layer 1.4.357 reported the
host's `vkGetEventStatus` (VUID-vkGetEventStatus-event-03940). The specification forbids a `vkSetEvent` on it too
(VUID-vkSetEvent-event-03941); no run here tried that.

@byhand
Q: A version that leaves the flag out. What do the tests say?
A: All pass: the tests never let the host touch an event (`renders/mutations.out`, "08 event: not device-only
(passes)"), so the flag is checked only by reading. On this page's event, `vkGetEventStatus` is then allowed, and
answers `VK_EVENT_RESET`: not set.

**Also required.** The deleter destroys only when it has both a handle and a device; a default-made `Event` has
neither. The failure is logged under `FRG_LOG_CATEGORY_FILE(Event)` ([Lesson 05](lesson:5)), declared once at the top
of the namespace. No test reaches either: checked only by reading.

**Write** `Event::Create`, `Event::Handle` and the deleter, in the new `Events.cpp`.

@details Need a reminder? A static member and a private constructor
`Event()` is private: no code outside the class may make an `Event` with it. `Create` is a `static` member, so it is
inside the class, may call it, and fills the new event's members before returning it.
@end

@nudge
Which member of `VkEventCreateInfo`, besides `sType`, does the job need?

@nudge
What must the deleter know to call `vkDestroyEvent`, and where does `Create` find it?

@mine

@seen One test passes, the event's own. The rest wait for the commands, the check and the plan.

## Step 9 · The commands {quick sim=9} `VkImageMemoryBarrier2 ImageBarrierFor(const FrameGraph::Barrier& barrier, VkImage image, VkImageAspectFlags aspect) noexcept;   VkDependencyInfo MakeDependencyInfo(std::span<const VkImageMemoryBarrier2> barriers) noexcept;   void RecordSetEvent(VkCommandBuffer commandBuffer, const Event& event, const VkDependencyInfo& info) noexcept;   void RecordWaitEvent(VkCommandBuffer commandBuffer, const Event& event, const VkDependencyInfo& info) noexcept;   void RecordResetEvent(VkCommandBuffer commandBuffer, const Event& event, VkPipelineStageFlags2 stage) noexcept;`

Five small functions, none of which can fail. `ImageBarrierFor` turns a `Barrier` of [Lesson 66](lesson:66#step-9)
(two stages, two accesses, two layouts; `BarrierFor` returns one inside a `std::optional`) into Vulkan's
`VkImageMemoryBarrier2`, on a whole image. `MakeDependencyInfo` wraps such barriers in one `VkDependencyInfo`, made once
and handed to both halves, so they cannot differ. `a` is a 16 × 1 image:

```
std::optional<Barrier> copied = BarrierFor(Usage::TransferDest, Usage::TransferSource);
    // srcStage COPY, srcAccess TRANSFER_WRITE, dstStage COPY, dstAccess TRANSFER_READ,
    // oldLayout TRANSFER_DST_OPTIMAL, newLayout TRANSFER_SRC_OPTIMAL
VkImageMemoryBarrier2 onA[1]{ImageBarrierFor(*copied, a.Handle(), VK_IMAGE_ASPECT_COLOR_BIT)};
    // sType VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2; copied's six fields;
    // both queue families VK_QUEUE_FAMILY_IGNORED; image a's handle;
    // subresourceRange {COLOR, 0, VK_REMAINING_MIP_LEVELS, 0, VK_REMAINING_ARRAY_LAYERS}: all of it
VkDependencyInfo info = MakeDependencyInfo(onA);
    // sType VK_STRUCTURE_TYPE_DEPENDENCY_INFO; imageMemoryBarrierCount 1, pImageMemoryBarriers onA;
    // no memory or buffer barriers, dependencyFlags 0
```

`RecordSetEvent`, `RecordWaitEvent` and `RecordResetEvent` record Step 1's three commands. A run like the GPU test's:
`event` made by Step 8, `b` a second image, `source` 16 words (word x is `0xFF000000 | 16x`), `out` 16 words, `row` the
copy region. It differs from the test in two ways. `ImmediateSubmit` ([Lesson 15](lesson:15#step-16), Step 16)
records, submits and waits, where the test waits at most five seconds (Step 12). `TransitionImage`
([Lesson 26](lesson:26#step-14), Step 14) does the set-up layout changes, where the test records its own barriers
for them. Both end with `RecordHostReadBarrier` ([Lesson 26](lesson:26#step-15), Step 15): it makes the copy's write
into `out` visible to the CPU, which reads `out` after the wait. Coherent memory needs it too
([Lesson 16](lesson:16#step-4), Step 4):

```
Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
    TransitionImage(cb, a.Handle(), VK_IMAGE_ASPECT_COLOR_BIT,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    TransitionImage(cb, b.Handle(), VK_IMAGE_ASPECT_COLOR_BIT,
                    VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    vkCmdCopyBufferToImage(cb, source.Handle(), a.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &row);   // A written
    RecordSetEvent(cb, event, info);                             // the first half: after A's copy
    vkCmdCopyBufferToImage(cb, source.Handle(), b.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &row);   // in neither half
    RecordWaitEvent(cb, event, info);                            // the second half, with the same info
    vkCmdCopyImageToBuffer(cb, a.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.Handle(), 1u, &row);      // A read
    RecordResetEvent(cb, event, VK_PIPELINE_STAGE_2_COPY_BIT);   // unset again, after that copy
    RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);   // for the CPU's read
});
// ran: success. The layer reported nothing. Word 5 of out: 0xFF000050, as source's
```

**The contract.** `ImageBarrierFor`: its `sType`, the six fields, both families ignored, the image, every level and
layer through `aspect`. `MakeDependencyInfo`: its `sType`, the count and pointer of the span, nothing else.
`RecordSetEvent`, `RecordWaitEvent` and `RecordResetEvent` each record one command: the set and the wait with `info`,
the wait for one event, the reset at `stage`.

The reset's stage is that of the work after the wait (Step 5), here the copy. Further case, from a test: two zeroed
barriers give a count of 2, the pointer the array, no memory or buffer barriers.

@byhand
Q: An `ImageBarrierFor` that never copies `srcAccess`. What does this run say?
A: Layer 1.4.357 reports `SYNC-HAZARD-WRITE-AFTER-WRITE` at `vkCmdWaitEvents2`, in its words "vkCmdWaitEvents2
performs image layout transition": the change of A's layout writes A, and nothing makes the copy's write into A
available before it. The tests' messenger stops the wait, so more errors follow. The first test also fails, on
`srcAccessMask`.
Q: A `RecordSetEvent` that records nothing. What is `ran`?
A: An error. Layer 1.4.357 reports the wait for an event nothing set at the submit, VUID-vkCmdWaitEvents2-pEvents-03841,
and the tests' messenger stops the submit: nothing reaches the GPU.
Q: A `RecordWaitEvent` that records nothing. What does the layer say?
A: It reports the copy out of A, VUID-vkCmdCopyImageToBuffer-srcImageLayout-00189: the layout given,
`TRANSFER_SRC_OPTIMAL`, "doesn't match the previous known layout VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL". And the reset,
`SYNC-vkCmdResetEvent-set-race`: nothing orders it after the set.
Q: A `RecordResetEvent` that ignores `stage` and resets at `VK_PIPELINE_STAGE_2_NONE`. What does the layer say?
A: VUID-vkCmdResetEvent2-event-03832, Step 5's rule: the reset waits for nothing, so nothing orders it after the wait.

**Also required.** `dependencyFlags` stays 0: a set's must be 0, or the asymmetric flag the framework does not use
(VUID-vkCmdSetEvent2-dependencyFlags-03825). No test reads it back: checked only by reading.

**Write** the five functions.

@details Need a reminder? An array as a std::span, and an array of one
`MakeDependencyInfo(onA)` with `VkImageMemoryBarrier2 onA[1]` gives a `std::span` of one element; `size()` and `data()`
are its count and the address of its first element. A Vulkan call that takes a count and a pointer also takes `1u` and
the address of one local variable: an array of one.
@end

@nudge
The test passes `*copied`, the `Barrier` inside the `std::optional`. Which six fields of the `VkImageMemoryBarrier2`
come from it, and which three fields does the table not say?

@nudge
`vkCmdWaitEvents2` takes a count, an array of events and an array of infos. What do you pass for one event?

@mine

@seen Four of 14 pass: the barrier, the dependency info, the event, and the split barrier on the GPU. Ten wait: five
for `CheckEventSteps`, five for `PlanSplits`.

@details Deeper: when the wait never ends
The GPU test waits for its commands at most five seconds, not for ever. With a `RecordSetEvent` that records nothing,
layer 1.4.357 stops the submit, so the test fails at once with "the submit failed" (`renders/hang.out`, run 1). A
layer that let the submit through would leave the wait waiting for ever (Step 4). `renders/hang.out`, run 2, mutes
that one message: the test prints its FAILED line after five seconds, says why, and ends the whole run there, because
the GPU still uses what the test made. The tests after it do not run.
@end

## Step 10 · The check {think sim=10} `std::vector<std::string> CheckEventSteps(const std::vector<EventStep>& steps, bool resubmitted);`

`CheckEventSteps` checks a recording's event commands before anything is recorded, as data. Each `EventStep` is a
command (`Set`, `Wait` or `Reset`), a number that names its event, and a number that names its dependency info;
`resubmitted` says whether the recording will be submitted again. It returns one message for each mistake of Steps 3
to 5:

```
std::vector<EventStep> steps = {
    {EventCommand::Set,  0u, 7u},   // event 0 set, with info 7
    {EventCommand::Wait, 0u, 7u},   // waited for with info 7: its set's
    {EventCommand::Wait, 1u, 0u},   // event 1: nothing set it
    {EventCommand::Set,  0u, 8u},   // event 0 set again, before a reset: it keeps info 7
};
std::vector<std::string> once = CheckEventSteps(steps, false);
    // {"waits for event 1, which nothing set before it: the GPU waits for ever",
    //  "sets event 0 again before a reset"}
std::vector<std::string> again = CheckEventSteps(steps, true);
    // once's two, then "event 0 is still set at the end: the next submission's wait finds it set,
    // and waits for nothing"
```

**The contract.** One flag for each event, unset until a step names it, kept with the info of the set that raised it.
Each step adds at most one message, by this table, in step order; then, if `resubmitted`, one for each event still set,
by number.

| Step | Event's flag | Message (N the event's number) | Flag after |
|---|---|---|---|
| `Wait` | down | "waits for event N, which nothing set before it: the GPU waits for ever" | down |
| `Wait` | up, another info | "waits for event N with another dependency info than its set's" | up, as it was |
| `Wait` | up, the same info | none | up |
| `Set` | up | "sets event N again before a reset" | up, with the first set's info |
| `Set` | down | none | up, with this step's info |
| `Reset` | either | none | down |
| the end, `resubmitted` | up | "event N is still set at the end: the next submission's wait finds it set, and waits for nothing" | |

Further cases, from the tests:

| Steps | `resubmitted` | Messages |
|---|---|---|
| Wait 0 | no | the first: nothing set event 0 |
| Set 0, Reset 0, Wait 0 | no | the first again: the reset lowered the flag |
| Set 0 with 7, Wait 0 with 8; then with 7 | no | another info; then none |
| Set 2, Set 2 | no | event 2 set again |
| Set 0 with 7, Set 0 with 8, Wait 0 with 8; with 7 | no | set again and another info; set again alone |
| Set 1, Wait 1 | no, then yes | none, then event 1 still set at the end |
| Set 1, Wait 1, Reset 1 | yes | none |
| Set 0, Wait 1 | no | nothing set event 1, and no message that mentions event 0 |
| Set 2, Wait 2, Reset 2, twice over | no | none |

@byhand
Q: A version in which a wait lowers the flag. Set 1, Wait 1, submitted again?
A: No message: the event looks unset at the end. The test of an event left set fails.
Q: A version in which a second set replaces the info. `steps` with Wait 0 with 7 added at the end?
A: "waits for event 0 with another dependency info than its set's": the event now holds 8. The test of a set twice
expects none for 7, and the info message for 8, and fails.
Q: A version with one flag for every event. Set 0, Wait 1?
A: No message: event 1 looks set. The test "Events are checked one by one" fails.
Q: A version whose reset does nothing. Set 0, Reset 0, Wait 0?
A: No message. Three tests fail: the wait after a set and a reset, the second set after a reset, and the event left set.
Q: A version that also compares the info of a wait for an event that is down. Set 0 with 7, Reset 0, Wait 0 with 8?
A: Two messages, nothing set it and another info; the contract wants the first alone. The tests look for each message
in the list, so they pass: checked only by reading.

**Also required.** The messages come in step order, the end's last. The end's go by event number: with events 3 and 1
left set, in that order, event 1's message comes first, then event 3's. The tests search the list, so the order is
checked only by reading (`renders/mutations.out`, "10 the messages in reverse order (passes)").

**Write** `CheckEventSteps`.

@details Need a reminder? std::map, and a switch
`std::map<uint32_t, State> m;` keeps its entries in key order. `m[k]` gives the entry for `k`, and makes one,
default-made, the first time `k` is asked for. `for (const auto& [k, v] : m)` visits them in key order. A `switch` on
an `enum class` goes to the `case` of its value; `break` leaves it.
@end

@nudge
What must you keep for each event, and how does an event no step has named yet start?

@nudge
A wait finds the flag down. Which message is the one to give, and why is the info not asked about then?

@nudge
A set finds the flag up. What changes, and what must not?

@mine

@seen Nine of 14 pass. The five tests of the plan wait for `PlanSplits`.

## Step 11 · The plan {think sim=11} `std::vector<SplitPoint> PlanSplits(const std::vector<FrameGraph::PassDescription>& passes, const std::vector<uint32_t>& order);`

`PlanSplits` is Step 6's plan, for any graph. `order` is the order the passes run in. For every edge and every resource
it is on, it gives one `SplitPoint`: the earlier pass (`writer`), the later one (`reader`), the resource, and `split`,
true when the barrier can go in two halves. [Lesson 65](lesson:65#step-8)'s `DependenciesOf(passes, p)` gives the
passes that pass `p` waits for, as pass numbers. Step 6's four passes, the points written as {writer, reader, resource,
split} with the passes by name:

```
std::vector<PassDescription> passes = {
    {"a", {{0u, Access::Write}}},
    {"b", {{1u, Access::Write}}},
    {"c", {{0u, Access::Read}, {2u, Access::Write}}},
    {"d", {{1u, Access::Read}, {0u, Access::Read}, {3u, Access::Write}}},
};
std::vector<SplitPoint> plan = PlanSplits(passes, {0u, 1u, 2u, 3u});
    // {a, c, 0, split}: b runs between, and does not touch 0
    // {a, d, 0, not split}: c, between, reads 0
    // {b, d, 1, split}: c, between, does not touch 1
std::vector<SplitPoint> moved = PlanSplits(passes, {1u, 0u, 2u, 3u});
    // {a, c, 0, not split}: next to each other now, at positions 1 and 2
    // {b, d, 1, split}: d's writers by position, b (at 0) before a (at 1)
    // {a, d, 0, not split}
```

A pass's *position* is its index in `order`. **The contract.** For each reader in `order`, each of its
`DependenciesOf` by position, each resource both use with at least one access not `Read`, by number: a point. It is
split only when the reader's position is more than one past the writer's and no pass between uses that resource.

Further cases, from the tests:

| Passes | Order | Points |
|---|---|---|
| Step 6's four | a, c, b, d | {a, c, 0, not split}: next to each other |
| Step 6's four | c, b, a, d: c before a, not valid | the edge a, c still planned, not split |
| a writes 0; b reads 0, writes 1; c writes 0 | a, b, c | {a, b, 0}, {a, c, 0}, {b, c, 0}, none split: b between uses 0 |
| a writes 0; b writes 1; c writes 0 | a, b, c | {a, c, 0, split} |
| r reads 5; w writes 5 and 4; x writes 6; u reads 5, then 4 | r, w, x, u | {r, w, 5, not split}; {w, u, 4, split}; {w, u, 5, split} |
| Step 6's four, and e reading 0 and 2 | a, b, c, d, e | from c to e, one point, on 2: both only read 0 |

The `r` and `w` row: an edge's `writer` is its earlier pass even when, as `r`, it only reads.

@byhand
Q: A version that compares pass numbers, not positions. `moved`?
A: {a, c, 0, split}: a is 0 and c is 2, though they run next to each other. The test of every edge fails.
Q: A version that subtracts: `position[reader] - position[writer] > 1u`. The order c, b, a, d?
A: c is at 0 and a at 2: 0 − 2 wraps round to a huge unsigned number, so the edge a, c is split. The test expects
it not split.
Q: A version that keeps only the points it splits. How many in `moved`?
A: One, {b, d, 1, split}. The test of every edge requires exactly three.
Q: A version that leaves d's writers in number order. `moved`?
A: {a, d, 0} before {b, d, 1}; the test expects b, at position 0, first.
Q: A version that never looks at the passes between. `plan`?
A: {a, d, 0, split}, though c reads 0 between them. The test fails.
Q: A version that counts two reads as shared. From c to e, in the last further case?
A: Two points, on 0 and on 2. The test expects one, on 2.

**Also required.** Each resource once, though a pass may name it twice: no test has such a pass, so this is checked
only by reading.

**Write** `PlanSplits`.

@details Need a reminder? Sorting by a key, and finding in a vector
`std::sort(v.begin(), v.end(), less)` sorts `v`, where `less(x, y)` is true when `x` must come first; a lambda,
`[&](uint32_t x, uint32_t y) { return ...; }`, can be `less` and read the variables around it.
`std::find(v.begin(), v.end(), x) == v.end()` asks whether `x` is not there yet.
@end

@nudge
Before anything else, what do you need for every pass so that "between" can be asked in the order the frame runs?

@nudge
Two unsigned positions, the reader's perhaps the smaller. How do you ask "more than one apart" without a subtraction?

@nudge
Which passes are between, as positions, and how do you go from a position back to a pass?

@mine

@seen All 14 pass.

# Run the tests

## Step 12 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 69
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
skipped, and say so.

@details Deeper: how the tests themselves were tested
33 wrong versions of the [[reference]] engine's code for this lesson, each one mistake against a rule of Steps 8 to 11,
were run through `TestEngine.bat 69` (`renders/mutations.py`, `renders/mutations.out`). 28 fail at least one of the 14
tests. The 5 marked "(passes)" pass all 14. Each breaks a rule the steps call "checked only by reading":

- Step 8: the event made without `DEVICE_ONLY`, a deleter that calls Vulkan without a device, and a failure that names
  another call;
- Step 10: both messages for a wait on an event that is down, and the messages in reverse order.

The one whose `RecordSetEvent` records nothing failed the GPU test at once (`renders/hang.out` has that run whole,
and the run with the message muted).
@end

@box At work
Split barriers are how a renderer gives a GPU work to do while a write is made ready: the set as early as the write
allows, the wait as late as the read allows. Whether that buys time depends on the GPU; it was not measured here. What
does not depend on the GPU are Steps 3 to 5.
@end

# Where this shows up next

- [Lesson 70](lesson:70) is async compute and its hazards: work on a second queue, which no barrier of the first
  orders.
