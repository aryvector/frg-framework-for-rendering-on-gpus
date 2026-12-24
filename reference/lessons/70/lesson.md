lesson: 70
title: Async compute and its hazards
emoji: 🔀
kind: Shader
shape: 4
time: about three hours: ten minutes of warm-up, thirty of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 69, about ten minutes. A colleague's frame is recorded once and submitted every frame: before
you open a hint, say what each frame must do to every event it sets.

@fixit 69a

# Before you start

@outcome
Work that runs beside other work: compute on a second queue while the first draws. That is what async compute means.
Nothing orders work on two queues but a semaphore, and two submissions to one queue are ordered by a semaphore or a
barrier, never by their order alone. First measured on the course's GPU, {os|which has one queue|on one queue}; then two apps of yours,
each split into two sides that submit separately. App A paints a sunset sky over the sea: the compute side makes the
clouds, the graphics side draws the sky and samples them, and a timeline semaphore is all that orders the two. App B
hands one buffer, the baton, between the two sides six times a frame: a release, a semaphore and an acquire at each
hand-over. Its six curves make a mandala.

**Time:** about three hours. Ten minutes of warm-up, thirty of reading with measurements, then eleven steps over two
apps, each run.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Work beside other work {background}

Many GPUs have more than one queue, and some have a family of queues that run compute only. Work submitted to a compute
queue can run while the graphics queue draws: the dispatches fill the time the draws leave unused. Nothing orders the
two. In the specification's words, from its chapter on fundamentals: "There are no implicit ordering constraints
between queue operations on different queues, or between queues and the host, so these may operate in any order with
respect to each other." A barrier orders work within one queue's submissions. Between queues, on the GPU, only a
semaphore does: the first signals it when its work is done, the second waits for it at the stage that needs the
result. A fence orders them only through the host, which waits for it before it submits the next work.

@figure queues

The same holds within one queue, more than it seems: "Command buffer submissions to a single queue respect submission
order and other implicit ordering guarantees, but otherwise may overlap or execute out of order." Submission order is
what a barrier and a semaphore build on; on its own, it orders nothing.

## Step 2 · Measured: two submissions {background}

The course's GPU, and two compute passes: the first writes an image A, the second reads A and writes an image B. They
go in two submissions to {os|the GPU's one queue|one queue of the GPU}, five ways (`renders/measure70.cpp`, built and run twice by
`renders/make.py`; what it printed is `renders/make.out`, the layer's whole messages `renders/words.out`). The layer is
1.4.357, with its synchronization checks on. Asked as a plain program asks, it reported nothing in any case (lines 2 to
33). It counts what a shader reads and writes only with a setting, `syncval_shader_accesses_heuristic`, which your
framework turns on ([Lesson 37](lesson:37#step-14), Step 14). With it:

@terminal renders/make.out 34-50

One queue family with {os|one queue|two queues}, as [Lesson 59](lesson:59#step-1), Step 1 measured{os||; the program uses the first}. The semaphore, waited for at
`COMPUTE_SHADER`, ordered the two submissions. With nothing between them, the second submission's read is a hazard,
though B was right. The layer checks a submission when it is made, and the program's messenger returns `VK_FALSE`, so
a reported submission still runs. A wait holds back the stages it names and those after them. A destination stage
mask's second synchronization scope "only includes execution of the [[pipeline]] stages specified in that mask and any
logically later stages" (the specification). A dispatch runs at `COMPUTE_SHADER`, which is not after `VERTEX_SHADER`,
so a wait at `VERTEX_SHADER` holds back nothing the dispatch does (line 43). A barrier at the start of the second
command buffer worked too (line 46): its first half takes in everything earlier in submission order on the queue.
Between two queues there is no such order, and the semaphore is the only way. Two command buffers in one submission
are no more ordered than two submissions (line 49).

## Step 3 · Measured: the next frame {background}

A frame's work is submitted again in the next: there, the first pass writes A again, while this frame's second pass may
still be reading it. The runs, in order:

- case 1's semaphores, then the next frame's write waiting for nothing;
- for 2, the second submission's value;
- for 1, the first submission's, signalled before the read;
- barriers and no semaphores;
- this frame in one submission with a barrier, and the next frame's in its own.

@terminal renders/make.out 51-65

@figure frames

{os|The layer reported nothing when the next frame's write waited for nothing, for 2 or for 1 (lines 52, 55 and 58), though
only the wait for 2 orders that write after this frame's read. So the layer did not see this hazard, a write in one
submission after a read in an earlier one, and these runs cannot show that the wait matters. With barriers it reported
another pair (lines 61 and 64): the next frame's write against this frame's first write, which the barrier had made
visible to reads only (`renders/words.out`).|The layer reported a write-after-read hazard when the next frame's write waited for nothing and when it waited for 1
(lines 52 and 58), and nothing when it waited for 2 (line 55): only the wait for 2 orders that write after this frame's
read. B was right every time, so the pixels alone would not have shown that the wait matters. With barriers and no
semaphores it reported the same kind of hazard (lines 61 and 64). (Layer 1.4.357, in the Windows recording, did not see
a write in one submission after a read in an earlier one, and the figure's line about the layer is that run's.)}

The rule comes from the specification (1.4.357, under `vkQueueSubmit2`). A semaphore wait's second synchronization
scope "includes every command in the same batch that the wait operation is defined in, and all commands that occur
later in submission order". The second submission signals 2 at `ALL_COMMANDS`, after its read of A; so a wait for 2
orders the next frame's write after that read, and nothing else here does. Both apps of this lesson run one frame at a
time. Your framework runs one frame in flight unless an app asks for more ([Lesson 37](lesson:37#step-4), Step 4).
So it waits for each frame's fence before the next begins (`Framework/App.hpp`), and that host wait orders the next
frame too. App A still waits for its own semaphore (Step 11).

## Step 4 · What a second queue adds {background}

On a GPU with a compute queue in a family of its own, two things come in that the course's GPU cannot run. The two
queues' speeds differ, so a hazard that one queue's order happened to hide may show. And an image or buffer used by two
queue families is shared between them in one of two ways ([Lesson 59](lesson:59#step-3), Step 3):

- **Made for both families** (`VK_SHARING_MODE_CONCURRENT`, a list of two or more families): either queue may use it.
  App A's clouds are made so when the two sides' families differ. One family named twice is not allowed: your
  `ImageBuilder` refuses it, so on one family App A adds none.
- **One family at a time** (`VK_SHARING_MODE_EXCLUSIVE`): [[moving]] it takes a queue family ownership transfer. A
  release barrier goes on a queue of the giving family, an acquire barrier on one of the taking family, with "an
  execution dependency between them, e.g. using a semaphore" (the specification). App B's baton is handed over so,
  twelve times a frame.

A release's destination half is ignored, and so is an acquire's source half (Vulkan-Docs 1.4.357, without a newer flag
of `VK_KHR_maintenance8`). Its note adds that `VK_PIPELINE_STAGE_ALL_COMMANDS_BIT` "is the only valid stage to wait on
or wait for these operations, as the acquire and release operations do not occur in a defined stage". So App B's
semaphores signal and wait at `ALL_COMMANDS`. App A hands over no ownership: it signals and waits at the stages of the
work.

Both apps ask for a compute queue of its own with `AsyncCompute()` and give the compute side
`Device().ComputeQueue()` ([Lesson 59](lesson:59#step-20), Step 20). It gives queue 0 of another family where the GPU
has one, the graphics queue where it has not. On your GPU, an AMD Radeon RX 9070 XT, that is family 1, which computes
without drawing. On the course's GPU both sides are family 0 on one queue, and "If the values of srcQueueFamilyIndex
and dstQueueFamilyIndex are equal, no ownership transfer is performed" (the specification). So what runs here is the
code, not the transfer; the two-queue run is yours to make.

One limit is your framework's: `Frame::Submit` waits for the window's acquire semaphore and for no semaphore of yours
(`Framework/App.hpp`). So work that waits for the compute side goes in a submission of the app's own, and the frame's
submission comes after it on the same queue, where a barrier is enough.

## Step 5 · Measured: what each mistake looks like {background}

Each finished app was changed one way at a time and run as `RunApps` runs it, with the course's reference framework,
on Windows 11 with lavapipe (llvmpipe, a software GPU). Validation layer 1.4.357 had its synchronization checks
on. The mistakes are `renders/variants/*.patch`; what each run printed, less the Why and Hint paragraphs, is in
`renders/appvariants.out`. Your framework's messenger logs each error the layer reports and lets the call go on, so
the work still runs. A submission or a reset the layer reported then returns `ValidationFailed`, and the app stops at
that frame's step (a01: "Frame 0 failed at step 3 of 4, sky"). An error in a recorded command or a create is only
counted, and the app fails at its end on the count (b09: "The validation layer reported 16 error(s)"). Either way
`RunApps` stops at stage 4. Each build step's By-hand answers name these runs.

{os|Twelve|Eleven} runs of the mistakes pass every stage: a05, a06, a18, a19, {os|b02, |}b04 to b07, b12, b15 and b37. On this GPU
every submission goes to one queue, which runs them in order, so no synchronization mistake changed a pixel. {os|Two are
wrong on one queue as on two, and the layer did not see them: b02 (Step 17) and b12 (Step 15).|One is
wrong on one queue as on two, and the layer did not see it: b12 (Step 15). A second, b02 (Step 17), passes on Windows,
where layer 1.4.357 does not see it. Layer 1.4.370 reports it, and stage 4 stops.} The others are right
only because this GPU has one family, or are made redundant by your framework's wait for each frame's fence, with its
one frame in flight (a06, Step 11). The step each belongs to says why, and what is then checked only by reading.

@details Deeper: all 46 runs
| Run | Lesson | The change | Where `RunApps` stops | What fails, or what the layer says |
|---|---|---|---|---|
| a01 | 70 | the sky waits for nothing | stage 4 | `READ_AFTER_WRITE`: the sky's draw reads the clouds the dispatch wrote |
| a02 | 70 | the sky's wait at `COLOR_ATTACHMENT_OUTPUT` | stage 4 | the same hazard |
| a03 | 70 | the clouds' signal at `VERTEX_SHADER` | stage 4 | the same hazard |
| a04 | 70 | the sky waits for 1 in every frame | stage 4 | the same hazard, at frame 1 |
| a05 | 70 | no wait: a barrier at the start of the sky's command buffer | passes, 3 of 3 | none: one queue (Step 10) |
| a06 | 70 | no host wait before a frame records again | passes, 3 of 3 | none: the framework's fence (Step 11) |
| a07 | 59 | the clouds signal 1 in every frame | stage 4 | VUID-VkSubmitInfo2-semaphore-03882 |
| a08 | 59 | the device without `timelineSemaphore` | stage 4 | "timelineSemaphore feature was not enabled" |
| a09 | 59 | the clouds' command buffer not in its submission | stage 4 | the clouds still `UNDEFINED` at the draw |
| a10 | 59 | the compute pool for queue family 1, which this device does not have | stage 4 | {os|six errors, the pool's family first|one error, the pool's family; then the app ends itself, exit code -6} |
| a11 | 59 | both pools `SetResettable(false)` | stage 4 | VUID-vkResetCommandBuffer-commandBuffer-00046 |
| a12 | 59 | the clouds' buffer never marked complete | stage 4 | "Reset on a pending command buffer" |
| a13 | 70 | no `imageStore` | stage 3 | "The clouds are written as a storage image" |
| a14 | 70 | the time 0 in every frame | stage 5, 2 of 3 | the clouds are this frame's |
| a15 | 70 | no octave | stage 5, 2 of 3 | a cloud covers the top left |
| a16 | 70 | no blit | stage 5, 0 of 3 | all three |
| a17 | 59 | the clouds made for both families, here one | stage 4, exit code -1073740791 | "Assertion failed: unique queue family" |
| a18 | 59 | the device without `AsyncCompute()` | passes, 3 of 3 | none: one family (Step 4) |
| a19 | 59 | the clouds' side on `GraphicsQueue()`, not `ComputeQueue()` | passes, 3 of 3 | none: one queue |
| b01 | 70 | the graphics legs wait for nothing | stage 4 | `READ_AFTER_WRITE`: the draw reads the baton the dispatch wrote |
| b02 | 70 | the compute legs wait for nothing | {os|passes, 5 of 5|stage 4} | {os|none: the layer does not see it (Step 3)|`WRITE_AFTER_READ`: the dispatch writes the baton the draw read} |
| b03 | 70 | the graphics legs' wait at `VERTEX_SHADER` | stage 4 | the same hazard as b01 |
| b04 | 70 | the graphics legs' wait at `VERTEX_ATTRIBUTE_INPUT` | passes, 5 of 5 | none: no transfer here (Step 17) |
| b05 | 70 | no acquire on the graphics side | passes, 5 of 5 | none: one family (Step 4) |
| b06 | 70 | no release on the compute side | passes, 5 of 5 | none: one family |
| b07 | 70 | no release in `Setup` | passes, 5 of 5 | none: one family |
| b08 | 70 | the baton made for both families, here one | stage 4, exit code -1073740791 | "Assertion failed: unique queue family" |
| b09 | 70 | each part's descriptor to the end of the baton | stage 4 | `WRITE_AFTER_WRITE` and `READ_AFTER_WRITE` at the dispatches |
| b10 | 69 | the wait's info not the set's | stage 4 | `READ_AFTER_WRITE`; VUID-vkCmdWaitEvents2-pEvents-10788 |
| b11 | 69 | no reset, recorded or checked | stage 4 | `Setup` stops: "event 0 is still set at the end" |
| b12 | 69 | no reset recorded, one checked | passes, 5 of 5 | none{os|, as Lesson 69 measured|: layer 1.4.370 reports nothing in this app} |
| b37 | 69 | no barrier after the reset | passes, 5 of 5 | none: one queue (Step 15) |
| b13 | 69 | the tint before the wait | stage 4 | `READ_AFTER_WRITE` at the tint |
| b14 | 69 | the set before the trace | stage 4 | the same |
| b15 | 59 | the compute side on `GraphicsQueue()`, not `ComputeQueue()` | passes, 5 of 5 | none: one queue |
| b20 | 68 | the barrier before the blit at `COPY` | stage 4 | `READ_AFTER_WRITE` at the blit |
| b21 | 68 | that barrier with no source access | stage 4 | `WRITE_AFTER_WRITE` at the change of layout |
| b22 | 68 | the event's barrier on the echo's bytes | stage 4 | `READ_AFTER_WRITE` at the tint |
| b23 | 68 | the event's barrier for uniform reads | stage 4 | the same |
| b33 | 70 | lap 0 loads the canvas too | stage 4 | `READ_AFTER_WRITE` at the load |
| b35 | 70 | the device without `wideLines` | stage 4 | `Setup` stops: "a line width of 3 needs the wideLines feature" |
| b30 | 70 | the tint at full brightness | stage 5, 3 of 5 | dim in its loops, the sixth lap's ring |
| b31 | 70 | no echo draw | stage 5, 4 of 5 | each lap has its echo |
| b32 | 70 | every lap pushes lap 0 | stage 5, 4 of 5 | the sixth lap's ring |
| b34 | 70 | vertex binding 1 at the echo's colours | stage 5, 1 of 5 | four: all but the canvas |
| b36 | 70 | lap 0's clear value left zero | stage 5, 4 of 5 | the canvas is cleared to the night |

The lessons are those each mistake belongs to: this one (70) and the older ones the apps use. Exit code -1073740791 is
0xC0000409, a fast fail: the way `abort()`, which a failed assertion calls, ends a program on Windows. Every check of
both apps fails for at least one mistake aimed at it.
@end

# Part 2 · Where the code goes

## Step 6 · Two apps, six files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/70a/Source/` (new) | `main.cpp`, `Clouds.hpp`, `Clouds.cpp`, `Shaders/clouds.comp`, `Shaders/sky.vert`, `Shaders/sky.frag` | 7 to 11 |
| `Apps/70b/Source/` (new) | `main.cpp`, `Relay.hpp`, `Relay.cpp`, `Shaders/relay.comp`, `Shaders/trail.vert`, `Shaders/trail.frag` | 12 to 17 |

Given: each app's `README.md`, the whole assignment (what it draws, its numbers, its checks), and `expected.spec` (the
checks). Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21), as in [Lesson 56](lesson:56#step-8)'s two apps. `Setup` makes what every
frame uses, `ExecuteIteration` records and submits one frame, and `main.cpp` runs the class. App A also uses
[Lesson 59](lesson:59) (submissions of your own, and a timeline semaphore). App B also uses [Lesson 69](lesson:69) (an
event: one barrier split around other work) and [Lesson 68](lesson:68) (barriers that name exactly the stages and
accesses of the work on each side). Both use Lesson 59's compute queue of its own.

`RunApps.bat 70` runs both apps, App A then App B, each through the five stages of [Lesson 56](lesson:56#step-6),
Step 6; `RunApps.bat 70a` runs App A alone. Each spec's `args` line runs more than one frame (App A three, App B two).
The second frame is where a command buffer used again, a timeline's next values and an event left set would show.
Stage 4 runs each app with the validation layer and its synchronization checks, and stops on anything the layer
reports. Run it before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · App A: the app, a device with timelines, and the sea {quick sim=7}

App A's first form runs and clears the target to the deep sea's colour, `0D1F40`, which it keeps until Step 10 draws
the sky. The colour, as the code will give it:

```
Colour deep = Colour::FromHex(0x0D1F40);        // deep: r 0.051, g 0.122, b 0.251: each byte over 255
VkClearColorValue clear = deep.AsClearColor();  // clear.float32: 0.051, 0.122, 0.251, 1
```

The target is `R8G8B8A8_UNORM`: it stores 0.051 as 0.051 × 255, rounded, 13. The sea is 13, 31, 64.

**The contract.** `Setup` makes, in one named step `"device"`, a device that draws, dispatches, has timeline semaphores
and asks for a compute queue of its own. Each frame, in one step `"target"`, clears the target to `0D1F40`, leaves it in
`FinalLayout()`, and submits once.

The two sides will be ordered by one timeline semaphore (Step 8), and a device has them only when asked: "If the
timelineSemaphore feature is not enabled, semaphoreType must not equal VK_SEMAPHORE_TYPE_TIMELINE"
(`VUID-VkSemaphoreTypeCreateInfo-timelineSemaphore-03252`). A `DeviceFeatureSet` ([Lesson 06](lesson:6#step-16),
Step 16) asks for a feature with `Require`, given the feature's member of its structure. `AsyncCompute()`
([Lesson 59](lesson:59#step-20), Step 20) asks for a second queue of a family that is not the graphics one; a GPU
without one (the course's) is not refused. A clear writes only in `TRANSFER_DST_OPTIMAL`, `GENERAL` or
`SHARED_PRESENT_KHR` (`VUID-vkCmdClearColorImage-imageLayout-01394`), so the target [[moves]] there first, from
`UNDEFINED`, with `TransitionImage` ([Lesson 26](lesson:26#step-14), Step 14). `RunSteps`
([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and stops at the first that fails.

@byhand
Q: The device made without the `timelineSemaphore` feature. Where does `RunApps` stop, once Step 8 makes the semaphore?
A: Stage 4. The layer reports "vkCreateSemaphore(): pCreateInfo->semaphoreType is VK_SEMAPHORE_TYPE_TIMELINE, but timelineSemaphore feature was not enabled." and names VUID 03252 under it (run a08; the whole message is in `renders/layerwords.out`). The framework's messenger lets the call go on, so the app runs to its end and fails on the count of errors.
Q: The device made without `AsyncCompute()`?
A: All five stages pass here (run a18): the course's GPU has no other family, so the device has one queue either way. On your GPU the clouds would go to the graphics queue and nothing would overlap. Checked only by reading.

**Also required.** The class `Apps::Clouds` in `Source/Clouds.hpp` and `Source/Clouds.cpp`; `main.cpp` only runs it
(the README's names). One `Submit` a frame: `Frame::Submit` refuses a second, and the framework reports a frame with
none (`Framework/App.hpp`). Both checked only by reading.

**Write** `main.cpp`, `Clouds.hpp` and `Clouds.cpp`.

@details Need a reminder? A pointer to a member
`&VkPhysicalDeviceTimelineSemaphoreFeatures::timelineSemaphore` names a member of the structure, not of any one object.
`Require` takes it and finds that member in the structure it chains for the device. `std::move(features)` hands the
set over: a `DeviceFeatureSet` owns its structures and cannot be copied.
@end

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 9 writes.

## Step 8 · Two sides: queues, pools, command buffers, one timeline {think sim=8}

`Setup`'s second step, `"queues"`, makes what the two sides submit with. Each side has a queue, a command pool of that
queue's family, and one command buffer it records again every frame; the two share one timeline semaphore. Which
family the compute side gets, by Lesson 59's `FindSeparateComputeFamily` ([Lesson 59](lesson:59#step-19), Step 19),
which the device uses when it makes its queues:

```
std::vector<QueueFamily> rx9070 = {                  // your GPU's first two families, from your report
    {0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT | VK_QUEUE_SPARSE_BINDING_BIT, 8u, true},
    {1u, VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT | VK_QUEUE_SPARSE_BINDING_BIT, 8u, false}};
std::optional<uint32_t> clouds = FindSeparateComputeFamily(rx9070, 0u);   // 1: the clouds' family there, the sky's 0
std::vector<QueueFamily> here = {{0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 1u, true}};
std::optional<uint32_t> none = FindSeparateComputeFamily(here, 0u);     // std::nullopt: both sides on family 0
```

Each `QueueFamily` is, in order, the family's index, its flags, how many queues it has, and whether it can present
(`Devices/Queues.hpp`). The second argument, `0u`, is the graphics family, which the search never returns
([Lesson 59](lesson:59#step-19), Step 19). `Device().ComputeQueue()` gives the second queue where there is one, and
the graphics queue itself where there is not. Everything below asks the side's own queue, never the device, so the
same code runs on two queues or on one.

**The contract.** `"queues"` points the compute side at `ComputeQueue()`, the graphics side at `GraphicsQueue()`, and
logs each side's family. It makes a resettable pool for each side's family, one command buffer from each, and a
timeline semaphore from 0. A failure comes back as its error.

A pool's command buffers may go only to a queue of its family: "The commandBuffer ... must have been allocated from a
VkCommandPool that was created for the same queue family queue belongs to" (`VUID-vkQueueSubmit2-commandBuffer-03878`).
`CommandPoolBuilder` ([Lesson 59](lesson:59#step-14), Step 14) makes each pool for its side's `FamilyIndex()`;
resettable, because each buffer is reset on its own every frame. `Commands::CommandBuffer`
([Lesson 59](lesson:59#step-16), Step 16) wraps a handle from `AllocatePrimary()` ([Lesson 15](lesson:15#step-13),
Step 13) and refuses a step its lifecycle does not have, such as a `Reset` while it is pending.
`TimelineSemaphore::Create` ([Lesson 59](lesson:59#step-17), Step 17) makes a counter that only rises: one for the
whole run, so there is no semaphore a frame and nothing to reset.

@byhand
Q: The compute pool made for family 1, which this device does not have?
A: Stage 4, {os|six errors. The first|one error}: "vkCreateCommandPool(): pCreateInfo->queueFamilyIndex (1) is not one of the queue families given via VkDeviceQueueCreateInfo structures when the device was created." {os|The last, at the submission: "Primary command buffer [...] created in queue family 1 is being submitted on VkQueue [...] from queue family 0."|Then a check in GCC's `std::vector` ends the app, exit code -6: it was asked for queue family 1 in a list that is too short} (run a10).
Q: Both pools made with `SetResettable(false)`?
A: Stage 4, at frame 0's first `Reset`: "vkResetCommandBuffer(): VkCommandBuffer [...] was created from VkCommandPool [...][compute pool]  which was created with VkCommandPoolCreateFlags(0)." (run a11, VUID-vkResetCommandBuffer-commandBuffer-00046). Left out, the setter changes nothing: a pool's description starts resettable.
Q: The compute side given `GraphicsQueue()`?
A: All five stages pass here (run a19): on the course's GPU the two are one queue. On your GPU both sides would be on family 0's queue, and nothing would overlap. Checked only by reading.
Q: What does the log line say here, and on your GPU?
A: Here "the clouds go to queue family 0, the sky to queue family 0: one queue" (`renders/window.out`). There, by the trace, family 1 for the clouds, family 0 for the sky, and two queues: worked out, not run.

**Also required.** The log line in the README's words; no check reads it.

**Write** the step `"queues"`.

@details Need a reminder? A pointer kept from a reference
`ComputeQueue()` returns a `const Queue&` that lives as long as the device. `&Device().ComputeQueue()` is its address,
which a `const Queue*` member can keep; `computeQueue_->FamilyIndex()` then calls through it, and `*computeQueue_` is
the queue again.
@end

@nudge
`AllocatePrimary()` returns a `Result<VkCommandBuffer>`. What do you return when it holds an error, and what do you wrap
when it does not?

@nudge
`<<` binds more tightly than `?:`. How do you write the log's ending, `": two queues"` or `": one queue"`, in one
expression after the families?

@mine

@seen Still stage 3: the shader is Step 9's.

## Step 9 · The compute side: the clouds {think sim=9}

The clouds, made on the compute side every frame. `Setup` gains `"images"` (the clouds' image, 256 by 256),
`"set"` (binding 0, the image as a storage image) and `"pipelines"` (the compute pipeline from `clouds.comp`, with a
push constant of one float, the time). Each frame gains `"clouds"`, before `"target"`. The shader makes value noise.
A lattice is a grid of points over the image: in the first, 4 cells across the 256 texels, 64 texels each. Each
lattice point gets a random value, and a texel's value is a smooth mix of the eight points around it (the third axis
is the time). The shader sums five octaves: layers of that noise, each on a lattice twice as fine as the last and half
as strong. The numbers of the noise, worked on the CPU:

```
int cells = 4;                                    // octave 0: 4 lattice cells across the 256 texels, 64 each
int right = ((4 % cells) + cells) % cells;        // 0: the point right of the last cell is point 0, so the image tiles
float most = 0.5f + 0.25f + 0.125f + 0.0625f + 0.03125f;   // 0.96875: five octaves, the densest a texel can be
int finest = cells * 2 * 2 * 2 * 2;               // 64: octave 4's cells across, 4 texels each
float time = 0.35f * 2;                           // 0.7: frame 2's place on the noise's third axis
uint32_t groups = 256 / 8;                        // 32: groups each way, of 8 x 8 invocations
uint64_t written = 2 * 2 + 1;                     // 5: frame 2's signal, 2k + 1
```

The time is the third coordinate, so frame k's clouds are a slice further along than frame k - 1's.

**The contract.** The image is `R8G8B8A8_UNORM`, storage and sampled, made for both sides' families only when they
differ. Each frame's `"clouds"` resets, begins, records and ends the clouds' command buffer, submits it to the compute
side's queue signalling 2k + 1 at `COMPUTE_SHADER`, then marks it submitted.

The recording: a barrier from `NONE` and `UNDEFINED` (what the image held is not needed) to the shader's storage write
in `GENERAL`. The image stays there, since a storage image is written in `GENERAL`, and the sky may sample it there.
Then the
pipeline, the set, the time (`speed_` × k, the option `--speed`, 0.35) and a dispatch of 32 by 32 groups.
`SubmitBuilder` ([Lesson 59](lesson:59#step-18), Step 18) builds the submission's three lists: no wait, the command
buffer, and the signal. A signal comes after the stages it names in everything submitted before it: here, the
dispatch's writes.

@figure twin

@byhand
Q: The clouds made for both families on this GPU, where they are one?
A: The app stops at stage 4 on "Assertion failed: unique queue family — queue family 0 named twice", exit code -1073740791 (run a17): `ImageBuilder::AddQueueFamily` asserts "the same family twice is a bug" (`Resources/Image.hpp`).
Q: The signal at `VERTEX_SHADER`?
A: Stage 4, `READ_AFTER_WRITE` at the sky's submission (run a03): the signal comes after the work at the stages it names, and no dispatch runs at `VERTEX_SHADER`.
Q: The clouds signal 1 in every frame?
A: Stage 4 at frame 1: "signal value (1) in VkQueue [...] must be greater than current timeline semaphore VkSemaphore [...] value (2)." (run a07, VUID-VkSubmitInfo2-semaphore-03882).
Q: The command buffer recorded but not added to its submission?
A: Stage 4 at the sky's submission: it "expects VkImage [...][clouds] (subresource: [...]) to be in layout VK_IMAGE_LAYOUT_GENERAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED." (run a09).
Q: The time 0 in every frame?
A: "The clouds are this frame's" fails: pixel (148, 60) is rgb(208, 194, 194), a cloud, where frame 2 has a gap of blue sky, 62, 88, 156 (run a14).
Q: The octave loop runs no times?
A: The density is 0 everywhere, and "A cloud covers the top left" fails: pixel (60, 20) is rgb(48, 80, 157), plain sky (run a15).
Q: No `imageStore`?
A: Stage 3 stops: "The clouds are written as a storage image" looks for `OpImageWrite` (run a13).

**Also required.** `clouds.comp` as the README gives it: version 450, local size 8 by 8, binding 0 an `rgba8 writeonly
image2D`, the push constant block of one `float`, its `Hash` and its wrap. Only the picture checks them.

**Write** the steps `"images"`, `"set"`, `"pipelines"` and `"clouds"`, and `clouds.comp`.

@nudge
`AddQueueFamily` makes the image `CONCURRENT`. Which two families does it get, and when is it called at all?

@nudge
`SubmitBuilder` has `AddCommandBuffer` and `AddSignal`. Which value does frame k signal, at which stage, and which call
tells the `CommandBuffer` its work is pending?

@mine

@seen The shader passes stage 3, and the app runs; but the second frame stops: the clouds' command buffer is still
pending as far as the `CommandBuffer` knows, and its `Reset` is refused. Step 11 tells it otherwise.

## Step 10 · The graphics side: the sky, waiting for the clouds {think sim=10}

The sky, drawn on the graphics side into an image of the app's own, then blitted onto the target. A blit is a copy
from one image to another made by the GPU, which may change the format ([Lesson 56](lesson:56#step-3), Step 3).
`"images"` gains the sky's image, `"set"` gains binding 1 (the clouds through a linear, repeating sampler),
`"pipelines"` the sky's pipeline, and each frame a step `"sky"` between `"clouds"` and `"target"`. The shaders draw one
triangle over the target; `sky.frag` paints a sky, a sun, the clouds on a layer above, and the sea below the horizon.
One pixel of the sea, worked on the CPU as `sky.frag` works it:

```
float u = (60 + 0.5f) / 512;                     // 0.118: pixel (60, 480)'s middle, across the target
float v = (480 + 0.5f) / 512;                    // 0.938: below the horizon, 0.68, so the sea
float g = (v - 0.68f) / (1 - 0.68f);             // 0.808: from the horizon, 0, to the bottom edge, 1
float s = std::sqrt(g);                          // 0.899: how far from the horizon's colour to the deep sea's
float r = 0.98f * 0.55f + (0.05f - 0.98f * 0.55f) * s;   // 0.0995: stored as 25
float gr = 0.74f * 0.55f + (0.12f - 0.74f * 0.55f) * s;  // 0.149: stored as 38
float b = 0.52f * 0.55f + (0.25f - 0.52f * 0.55f) * s;   // 0.254: stored as 65
float path = std::exp(-std::fabs(u - 0.72f) * 30) * (1 - g) * 0.5f;   // 0.0000000014: the sun's path is far right
```

"The sky reaches the target" reads 25, 38, 65 at (60, 480).

**The contract.** `"sky"` records the sky's buffer (the sky's image to a colour attachment, one draw of 3 vertices).
It submits that buffer to the graphics side's queue, waiting for 2k + 1 at `FRAGMENT_SHADER`, signalling 2k + 2 at
`ALL_COMMANDS`. `"target"` blits the whole sky onto the target instead of clearing it.

The wait holds back the stages it names and those after them (Step 2): at `FRAGMENT_SHADER`, the sky's vertex work may
start at once, and the fragment shader, which samples the clouds, waits. The sky's own signal says the whole submission
has run, so the host can wait for it (Step 11): `ALL_COMMANDS`. `Frame::Submit` waits for no semaphore of yours
(Step 4), which is why the sky has an image and a submission of its own. The frame's submission comes after it on the
same queue, so a barrier orders the blit: from the sky's `COLOR_ATTACHMENT_WRITE` to the blit's `TRANSFER_READ` at
`BLIT`. A blit runs at `BLIT`, not at `COPY` ([Lesson 68](lesson:68#step-5), Step 5). With `--window` the target is a
`B8G8R8A8_UNORM` swapchain image ([Lesson 37](lesson:37#step-16), Step 16), and a blit converts to it, where a copy
would swap red and blue.

@byhand
Q: The sky waits for nothing?
A: Stage 4 at the sky's submission: "vkQueueSubmit2(): READ_AFTER_WRITE hazard detected. vkCmdDraw [...] reads VkImage [...][clouds], which was previously written by vkCmdDispatch" (run a01).
Q: The wait at `COLOR_ATTACHMENT_OUTPUT`?
A: The same hazard (run a02): that stage comes after the fragment shader, which may then read before the clouds are written.
Q: The sky waits for 1 in every frame?
A: The same hazard, at frame 1 (run a04): 1 was reached in frame 0, so frame 1's wait waits for nothing.
Q: No wait, and a barrier from the clouds' write to the fragment shader's read at the start of the sky's buffer?
A: All five stages pass here (run a05): on one queue a barrier's first half takes in the earlier submission (Step 2). On two queues it cannot. Checked only by reading.
Q: No blit?
A: 0 of 3: "The sky reaches the target" reads pixel (60, 480) as rgb(0, 0, 0) (run a16), and the two cloud checks fail with it.

**Also required.** The sampler linear and repeating, the clouds bound at binding 1 in `GENERAL`: no run uses another,
checked only by reading. The barrier before the blit at `BLIT`: App B's run b20 measures the same barrier at `COPY`
(Step 17). `sky.vert` and `sky.frag` as the README gives them.

**Write** the sky's image, binding 1 and its sampler, the sky's pipeline, the step `"sky"`, the blit, and the two
shaders.

@nudge
`AddWait` and `AddSignal` each take a semaphore, a stage and a value. Which two values does frame k use, and which
stage goes with each?

@nudge
A `VkImageBlit` names two corners on each side. What are the sky's, and the target's, for a blit of the whole image?

@mine

@seen The sky is drawn and blitted, but the run still stops at the second frame, on the refused `Reset`.

## Step 11 · Frame to frame {quick sim=11}

A first step in every frame, `"last frame"`. From the second frame on, the host waits for the timeline to reach the
last frame's sky. Then it marks both command buffers complete, so `Reset` takes them back. And `Cleanup`, which logs
the timeline's last value. The values:

```
uint64_t k = 1;                                  // frame 1
uint64_t last = 2 * (k - 1) + 2;                 // 2: frame 0's sky has drawn, after its clouds
k = 2;                                           // frame 2, the last of the spec's three
last = 2 * (k - 1) + 2;                          // 4
uint64_t end = 2 * k + 2;                        // 6: what Cleanup logs after frame 2
```

**The contract.** `"last frame"` does nothing in frame 0; otherwise it waits for 2(k - 1) + 2, then marks both command
buffers complete. `Cleanup` logs `the timeline ends at ` and the value, or does nothing when there is no timeline.

A `CommandBuffer` cannot know when its work has run: `MarkComplete` is the app saying so, once a fence or a semaphore
has ([Lesson 59](lesson:59#step-16), Step 16). Here the semaphore says it: the sky signals after everything in it, and
it waited for the clouds. `TimelineSemaphore::WaitFor` ([Lesson 59](lesson:59#step-17), Step 17) blocks until the
counter reaches a value. `Cleanup` runs after a failure too, when `Setup` may have stopped before the timeline was made.

@byhand
Q: The clouds' buffer never marked complete?
A: Frame 1 stops: "Frame 1 failed at step 2 of 4, clouds: InvalidArgument: Reset on a pending command buffer: wait for its execution to complete first" (run a12).
Q: No wait before the marks?
A: All five stages pass here (run a06): with its one frame in flight, your framework waited for frame k - 1's fence before frame k began. The mark would still be a claim with nothing behind it in this app. Checked only by reading.
Q: What does `Cleanup` log on the finished app?
A: "the timeline ends at 6" (`renders/window.out`).

**Write** `"last frame"` and `Cleanup`.

@mine

@seen

## Step 12 · App B: the app, its device, and the night {quick sim=12}

App B's first form clears the target to the night, `0B1026`. Its device has one feature more than App A's:
`wideLines`, because the trails are lines 3 pixels wide (Step 14).

```
Colour night = Colour::FromHex(0x0B1026);        // night: r 0.043, g 0.063, b 0.149
VkClearColorValue clear = night.AsClearColor();  // clear.float32: 0.043, 0.063, 0.149, 1: stored as 11, 16, 38
```

**The contract.** As Step 7's, with the class `Apps::Relay`, `Require` of `VkPhysicalDeviceFeatures::wideLines` as
well, and the night as the clear colour.

Without the feature, "the lineWidth member of pRasterizationState must be 1.0"
(`VUID-VkGraphicsPipelineCreateInfo-pDynamicStates-00749`; `SetLineWidth` in `Pipelines/GraphicsPipelineBuilder.hpp`
says so too). `wideLines` is a member of `VkPhysicalDeviceFeatures`, which `Require` takes as well.

@byhand
Q: The device made without `wideLines`, once Step 14's pipeline exists?
A: `Setup` stops at stage 4: "Setup failed at step 5 of 7, pipelines: Could not build the pipeline", under it "a line width of 3 needs the wideLines feature: DeviceBuilder::SetWideLines(true)" (run b35). Your framework's builder refuses before Vulkan sees the pipeline.
Q: Which check passes already?
A: "The canvas is cleared to the night" reads 11, 16, 38 at (5, 5), and the cleared target has it.

**Write** `main.cpp`, `Relay.hpp` and `Relay.cpp`, as Step 7's.

@mine

@seen All four stages before the picture pass; at stage 5, the canvas's check alone: the target is cleared to the
night, and nothing is drawn yet.

## Step 13 · Two sides, and the baton {think sim=13}

`Setup` gains `"sides"` and `"baton"`. The sides are App A's, with six command buffers each, one a lap. The baton is
one buffer of four parts: the trail's 512 positions, the echo's, the trail's 512 colours, the echo's. The positions of
both curves are in a row, so one vertex binding can read 1024 of them (Step 16):

```
VkDeviceSize positions = 512 * 2 * sizeof(float);       // 4096: 512 vec2, the trail's at bytes 0 to 4095
VkDeviceSize colours = 512 * 4 * sizeof(float);         // 8192: 512 vec4
VkDeviceSize echoPositions = 0 + positions;             // 4096
VkDeviceSize trailColours = echoPositions + positions;  // 8192
VkDeviceSize echoColours = trailColours + colours;      // 16384
VkDeviceSize baton = echoColours + colours;             // 24576: every part's offset a multiple of 256
```

Each part is bound as a storage buffer at its offset (Step 14), which must be a multiple of the device's
`minStorageBufferOffsetAlignment`, at most 256 on any device (the specification's table of required limits).

**The contract.** `"sides"` sets the two queue pointers and logs each side's family, makes a pool of each side's
family, six primary command buffers from each, and a timeline from 0. `"baton"` makes the buffer, 24576 bytes, storage
and vertex usage, `EXCLUSIVE`, then once, on the graphics queue, records and waits for a release of the whole baton
from the graphics family to the compute family.

The baton belongs to one family at a time (Step 4): a release on the side that has it, an acquire on the side that
takes it. Each is a buffer barrier whose `srcQueueFamilyIndex` and `dstQueueFamilyIndex` are the giving and the taking
families. Every lap's compute leg starts with an acquire (Step 15). An acquire needs a release to match: "The
buffer range ... specified in an acquire operation must match exactly that of a previous release operation" (the
specification). So `Setup` makes the first, with `ImmediateSubmit` ([Lesson 15](lesson:15#step-16), Step 16). These
pools need not be resettable: App B records its command buffers once, in `Setup`, and submits them every frame.

@byhand
Q: The baton made for both families, which here are one?
A: The app stops at stage 4 on the assertion of App A's a17, "unique queue family — queue family 0 named twice", exit code -1073740791 (run b08).
Q: No release in `Setup`?
A: All five stages pass here (run b07): on one family a release and an acquire transfer nothing. Checked only by reading.
Q: The compute side given `GraphicsQueue()`?
A: All five stages pass here (run b15), where the two are one queue; on your GPU nothing would be transferred and nothing would overlap. Checked only by reading.
Q: What does the families' log line say here?
A: "the compute side: queue family 0; the graphics side: queue family 0" (`renders/window.out`).

**Write** `"sides"` and `"baton"`.

@details Need a reminder? A function handed in
`ImmediateSubmit(device, pool, record)` takes `record` as a `std::function<void(VkCommandBuffer)>`: anything callable
with a command buffer. A lambda, `[&](VkCommandBuffer cb) { ... }`, is one; `[&]` lets it use the function's locals.
@end

@nudge
`AllocatePrimary(count)` gives a `Result<std::vector<VkCommandBuffer>>`. Which call puts the vector in your member and
hands back the error if there is one?

@nudge
A release is a barrier on the giving side. Which two families does `Setup`'s release name, and in which order?

@mine

@seen As at Step 12: the baton is made and released once, and nothing uses it yet.

## Step 14 · The canvas, the set, and four pipelines {think sim=14}

`Setup` gains `"canvas"` (an image of the target's size that the laps draw on) and `"pipelines"`, and the three
shaders arrive. `relay.comp` has three passes, each one invocation a point:

- the trace writes the trail's positions on a rosette of six loops;
- the echo writes the same rosette turned by a twelfth of a turn, dim;
- the tint colours the trail, brighter where it moves fast.

One point, and the sizes, worked on the CPU:

```
float size = 0.42f * (1 - 0.13f * 0);           // 0.42: lap 0's rosette, the outer ring
float a = 6.28318530718f * 0.5f;                // 3.14: point t = 0.5, half way round
float qx = 0.75f * std::cos(a) + 0.25f * std::cos(7 * a);   // -1: both circles at their left
float x = 0.5f + size * qx;                     // 0.08: 41 pixels from the left of 512, at y 256
float inner = 0.42f * (1 - 0.13f * 5);          // 0.147: lap 5's rosette, the innermost ring
float dimmest = 1 / 2.5f;                       // 0.4: the tint where a loop turns, |0.75 - 1.75| over 2.5
```

The curve's speed runs from the size × 2π × |0.75 - 1.75| to the size × 2π × 2.5. The tint divides by the
fastest, so a point's brightness is from 0.4 to 1, above the shader's lower clamp of 0.25. Lap 0's colour is
`FF6B6B`: "The first lap's trail is drawn from the baton" reads it at full brightness, 255, 107, 107, at (41, 256).

**The contract.** The set has four storage buffers for the compute stage, binding n the baton's part n, each its exact
bytes. Three compute pipelines from `relay.comp`, each compiled with one define (`TRACE`, `ECHO`, `TINT`) and a push
range of two `uint`. One graphics pipeline from `trail.vert` and `trail.frag`, line strips 3 pixels wide from two
vertex bindings.

The layer, with your framework's setting, decides what a dispatch touches from its shader and its descriptors. It takes
what the shader does to each resource, by a static reading of it ([Lesson 68](lesson:68#step-4), Step 4), over every
byte a declared storage buffer's descriptor covers. So each define declares only the parts its pass uses, and each part
is a descriptor of its own bytes. One shader for all three passes, or one descriptor over the whole baton, would make
every dispatch touch everything. The graphics side reads the baton as two vertex bindings of the one buffer: positions
at binding 0 (stride 8), colours at binding 1 (stride 16). A line strip joins each point to the next: 511 segments a
curve.

@byhand
Q: Each descriptor from its part's offset to the end of the baton?
A: Stage 4 stops on `WRITE_AFTER_WRITE` and `READ_AFTER_WRITE` hazards at the compute legs' dispatches, "Shader stage VK_SHADER_STAGE_COMPUTE_BIT writes to VkBuffer [...][baton], which was previously written by another vkCmdDispatch command." (run b09), though each shader touches only its own part.
Q: Vertex binding 1 at the echo's colours?
A: 1 of 5: the trail is drawn in the echo's dim colour, rgb(89, 37, 37) at (41, 256) (run b34).
Q: The tint at full brightness everywhere?
A: 3 of 5: "The trail is dim where it loops" reads rgb(255, 107, 107) at (264, 146), where 106, 44, 44 belongs, and the sixth lap's ring fails with it (run b30).
Q: Lap 5's colour is `F28AC0` (242, 138, 192). What does a point where its loop turns store?
A: 0.4 of it: 96.8, 55.2, 76.8, stored as 97, 55, 77, which "The innermost ring is the sixth lap's" reads at (255, 293).
Q: Lap 0's echo is 0.35 of `FF6B6B`. Which colour?
A: 89.25, 37.45, 37.45: 89, 37, 37, which "Each lap has its echo" reads at (405, 400).

**Also required.** `TINT` declares the positions `readonly` and the colours `writeonly`, for the reader and for the
compiler, which refuses a store to what is only read. The layer reads the shader's instructions instead (Lesson 68,
Step 4). Checked only by reading. Width 1 was not measured: no run draws at it. The three shaders as the README gives
them.

**Write** `"canvas"` and `"pipelines"`, and `relay.comp`, `trail.vert` and `trail.frag`.

@details Need a reminder? A loop over pairs
`for (auto [define, pipeline] : {std::pair{"TRACE", &trace_}, ...})` runs once for each pair of the list, and the
brackets name the pair's two halves. A pointer to the member lets the loop build into whichever member that pass has.
@end

@nudge
`SetShader(path, defines)` takes a list of `Shaders::ShaderDefine`, each a name and a value. What does the trace's
pipeline get?

@nudge
`DescriptorWriter::WriteBuffer` takes a binding, a buffer, an offset and a size. Which four offsets and sizes does the
trace above give?

@mine

@seen As at Step 12: the pipelines are built, and nothing runs them yet.

## Step 15 · The compute leg: an event around the echo {think sim=15}

`Setup` gains `"event"` and `"laps"`, which records each lap's compute leg once:

- acquire the baton;
- the trace;
- set the event;
- the echo;
- wait for the event;
- the tint;
- reset the event, then a barrier;
- release the baton.

The tint reads positions other invocations of the trace wrote, so a barrier must stand between them. The echo, between
them, touches neither part the barrier guards, so an event splits that barrier around it
([Lesson 69](lesson:69#step-1), Step 1). Before anything is recorded, `CheckEventSteps`
([Lesson 69](lesson:69#step-10), Step 10) reads the leg's event commands as data:

```
std::vector<EventStep> leg = {{EventCommand::Set, 0u, 0u}, {EventCommand::Wait, 0u, 0u},
                              {EventCommand::Reset, 0u, 0u}};   // event 0, info 0: set, wait, reset
std::vector<std::string> problems = CheckEventSteps(leg, true); // empty: ready to be submitted again
leg.pop_back();                                                 // set, wait: no reset
problems = CheckEventSteps(leg, true);
    // 1: "event 0 is still set at the end: the next submission's wait finds it set, and waits for nothing"
```

**The contract.** `"event"` returns `InvalidArgument` with `"the compute leg's events: "` and the first problem, or
makes the event. `"laps"` records lap j's compute leg, begun without `ONE_TIME_SUBMIT`: acquire, trace, set, echo,
wait with the set's info, tint, reset at `COMPUTE_SHADER`, a barrier from `ALL_COMMANDS` to `COMPUTE_SHADER` with no
access, release.

The event's barrier is on the trail's positions only, bytes 0 to 4095, from the trace's storage write to the tint's
storage read, both at `COMPUTE_SHADER`. A buffer barrier names its bytes ([Lesson 68](lesson:68#step-5), Step 5).
The six compute legs share the one event. An event left set is found set by the next leg's wait, which then waits for
nothing ([Lesson 69](lesson:69#step-5), Step 5). So the leg resets it after the tint. A reset does not order itself
before a later set: "There is no direct ordering guarantee between vkCmdSetEvent2 and vkCmdResetEvent2 [...] Another
execution dependency (e.g. a pipeline barrier or semaphore with VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT) is needed" (the
specification). The semaphores between the legs are one, but the layer's source (Vulkan-ValidationLayers 1.4.357,
`layers/sync/sync_submit.cpp`) counts a semaphore for an event only when it is signalled and waited on one queue. Run
b37 below shows the one-queue half; the two-queue half is read there, not run here. So the leg adds a barrier on its
own queue (`RecordMemoryBarrier`, [Lesson 26](lesson:26#step-25), Step 25). The acquire's source half is `NONE` (it
is ignored), its destination the shaders' reads and writes; the release is from the shaders' writes, its destination
`NONE`. The legs are submitted every frame, and a buffer begun with `ONE_TIME_SUBMIT` is invalid once it has run
([Lesson 59](lesson:59#step-4), Step 4).

@figure leg

@byhand
Q: The event set before the trace, or the tint dispatched before the wait?
A: Stage 4, both times: "vkCmdDispatch(): READ_AFTER_WRITE hazard detected. Shader stage VK_SHADER_STAGE_COMPUTE_BIT reads VkBuffer [...][baton], which was previously written by another vkCmdDispatch command." at the tint (runs b14 and b13).
Q: The wait given another info, `FRAGMENT_SHADER` as its second stage?
A: The same hazard, VUID-vkCmdWaitEvents2-pEvents-10788, and after each "vkCmdResetEvent2(): does not create an execution dependency with the previous vkCmdWaitEvents2" (run b10): the reset at `COMPUTE_SHADER` is no longer after the wait's second stage.
Q: The event's barrier on the echo's positions, or to `UNIFORM_READ`?
A: Stage 4 on the same `READ_AFTER_WRITE` at the tint (runs b22 and b23).
Q: No reset, recorded or checked?
A: `Setup` stops: "Setup failed at step 6 of 7, event: InvalidArgument: the compute leg's events: event 0 is still set at the end: the next submission's wait finds it set, and waits for nothing" (run b11).
Q: The reset checked but not recorded?
A: All five stages pass here (run b12), {os|as Lesson 69 measured: the layer does not report an event left set. The next leg's tint may read before its trace has written: a race the layer misses, checked only by reading.|and the layer reports nothing, though layer 1.4.370 did report a read after an event left set in Lesson 69's program. The next leg's tint may read before its trace has written: a race the layer misses in this app, checked only by reading.}
Q: No barrier after the reset?
A: All five stages pass here (run b37): on one queue the layer counts the semaphores between the legs. On two, by its source, it does not. `renders/resetrace.c` makes that case here: two submissions of set, wait, reset with nothing between them. Without the barrier the layer prints "vkCmdSetEvent2(): VkEvent [...] is set after vkCmdResetEvent2 without an intervening execution dependency. This is a race condition and may result in data hazards." and its twin for the reset, with it none (`renders/resetrace.out`). Your own run of the apps on your AMD GPU, not repeated here, stopped in frame 0 at `"laps"` on the same report.
Q: No acquire, or no release?
A: All five stages pass here (runs b05 and b06): equal families transfer nothing. Checked only by reading.
Q: Every lap pushes lap 0?
A: 4 of 5: "The innermost ring is the sixth lap's" reads the night at (255, 293) (run b32): all six rosettes are lap 0's ring.

**Also required.** No `ONE_TIME_SUBMIT`: no run here begins a leg with it, checked only by reading.

**Write** `"event"`, `"laps"` and the compute leg.

@nudge
`CheckEventSteps` returns a list of messages. What does `"event"` do with an empty list, and with one that is not?

@nudge
`RecordSetEvent` and `RecordWaitEvent` each take a `VkDependencyInfo`. How do you make sure both get the same one?

@mine

@seen As at Step 12: the compute legs are recorded, and nothing submits them yet.

## Step 16 · The graphics leg: the trail on the canvas {think sim=16}

`"laps"` records each lap's graphics leg too:

- acquire the baton for the vertex input;
- on lap 0 only, the canvas from nothing to a colour attachment;
- render the canvas, cleared on lap 0 and loaded on the others;
- draw the trail and its echo;
- release the baton.

Where a draw reads its vertices, with binding 0 at byte 0 and binding 1 at byte 8192:

```
VkDeviceSize trailVertex = 0 + 300 * 8;         // 2400: vertex 300's position, in the trail's part (0 to 4095)
VkDeviceSize echoVertex = 0 + 812 * 8;          // 6496: vertex 812, the echo's point 300, in the echo's (4096 to 8191)
VkDeviceSize echoColour = 8192 + 812 * 16;      // 21184: its colour, in the echo's colours (16384 to 24575)
```

So a draw of 512 vertices from vertex 0 is the trail, and from vertex 512 the echo: one pair of bindings for both.

**The contract.** The acquire makes the whole baton visible at `VERTEX_ATTRIBUTE_INPUT` for `VERTEX_ATTRIBUTE_READ`,
from the compute family. Lap 0 clears the canvas to the night, the others load it. Two draws of 512. The release is
from `VERTEX_ATTRIBUTE_INPUT` with no access, to the compute family.

A draw reads its vertex buffers before any shader, at `VERTEX_ATTRIBUTE_INPUT` ([Lesson 68](lesson:68#step-5), Step 5).
The release's source half has no access: "a read leaves nothing to make available" (Lesson 68, Step 5). Lap j's draws
are ordered after lap j - 1's by the semaphores between the legs (Step 17), so the canvas needs no barrier of its own
between laps.

@byhand
Q: Lap 0's clear value left zero?
A: 4 of 5: "The canvas is cleared to the night" reads rgb(0, 0, 0) at (5, 5) (run b36).
Q: Lap 0 loads the canvas too?
A: Stage 4 stops first: "vkCmdBeginRendering(): READ_AFTER_WRITE hazard detected. vkCmdBeginRendering reads pRenderingInfo.pColorAttachments[0] (VkImageView [...], loadOp VK_ATTACHMENT_LOAD_OP_LOAD), which was previously written during an image layout transition initiated by vkCmdPipelineBarrier2." (run b33; the whole message in `renders/layerwords.out`): lap 0's barrier made the change of layout visible to writes alone.
Q: One draw a lap?
A: 4 of 5: "Each lap has its echo" reads the night at (405, 400) (run b31).

**Also required.** The acquire and the release at `VERTEX_ATTRIBUTE_INPUT`: on this GPU the pair transfers nothing and
the semaphores order everything, checked only by reading.

**Write** the graphics leg, and its place in `"laps"`.

@nudge
`vkCmdBindVertexBuffers(cb, 0, 2, buffers, offsets)` takes two arrays of two. What goes in each?

@nudge
The clear value is used only with `LOAD_OP_CLEAR`. Which lap gets which load op?

@mine

@seen As at Step 12: both legs of every lap are recorded, and nothing submits them yet.

## Step 17 · The relay {think sim=17}

Each frame gains `"laps"`, before `"target"`: for each lap, the compute leg submitted to the compute side's queue,
then the graphics leg to the graphics side's, each waiting for the one before. A lap has two values of the timeline.
The compute leg signals Traced, the graphics leg Drawn:

```
uint64_t k = 1, lap = 0;                         // frame 1, lap 0
uint64_t before = 12 * (k - 1) + 2 * 5 + 2;      // 12: Drawn of frame 0's last lap, what this compute leg waits for
uint64_t traced = 12 * k + 2 * lap + 1;          // 13: Traced, what this graphics leg waits for
uint64_t drawn = 12 * k + 2 * lap + 2;           // 14: Drawn, what lap 1's compute leg waits for
```

**The contract.** Lap j's compute leg waits for the Drawn before it (0 in frame 0's lap 0) and signals Traced =
12k + 2j + 1. Its graphics leg waits for Traced and signals Drawn = 12k + 2j + 2. Every wait and signal is at
`ALL_COMMANDS`. `"target"` blits the canvas onto the target, as App A's sky.

The graphics leg waits for Traced: the compute leg's release, and its writes, come first. The compute leg waits for
the graphics leg before it: the compute side writes the baton again only after the graphics side has read it, Step 3's
write after a read, here inside one frame. Nothing else orders that write after that read: the graphics leg's own wait
is for Traced, signalled before its draw read the baton, and the release and the next acquire meet with halves of
`NONE`. A release and an acquire happen at no stage of their own (Step 4), so every wait and signal is at
`ALL_COMMANDS`.

@figure relay

@byhand
Q: Each graphics leg waits for nothing?
A: Stage 4: "vkQueueSubmit2(): READ_AFTER_WRITE hazard detected. vkCmdDraw [...] reads VkBuffer [...][baton], which was previously written by vkCmdDispatch" (run b01).
Q: Each compute leg waits for nothing?
A: {os|All five stages pass here (run b02), though it is a race on one queue as on two. The layer does not see a write after a read in an earlier submission (Step 3), and lavapipe runs the submissions in order. Checked only by reading.|Stage 4 stops on "WRITE_AFTER_READ hazard detected" (run b02): the dispatch writes the baton, which the draw of an earlier submission read. It is a race on one queue as on two. On Windows all five stages pass: layer 1.4.357 does not see a write after a read in an earlier submission.}
Q: The graphics leg's wait at `VERTEX_SHADER`, then at `VERTEX_ATTRIBUTE_INPUT`?
A: At `VERTEX_SHADER`, after the vertex input that reads the baton, stage 4 stops on `READ_AFTER_WRITE` (run b03). At `VERTEX_ATTRIBUTE_INPUT`, the stage that reads, all five stages pass here, where no transfer happens (run b04); the specification's note asks for `ALL_COMMANDS`. Checked only by reading.
Q: The barrier before the blit at `COPY`, or with no source access?
A: At `COPY`, stage 4 stops on "vkCmdBlitImage(): READ_AFTER_WRITE hazard detected. vkCmdBlitImage reads VkImage [...][canvas], which was previously written during an image layout transition initiated by vkCmdPipelineBarrier2." (run b20). With no source access, on `WRITE_AFTER_WRITE` at the change of layout (run b21).
Q: Frame 0, lap 0's compute leg waits for 0. Does it wait at all?
A: No. A timeline wait is met once the counter has reached its value, as `WaitFor(7u, 0u)` on a timeline at 7 succeeded at once ([Lesson 59](lesson:59#step-17), Step 17). A timeline from 0 is at 0 already. The queue's wait shows it in the finished App B: nothing is signalled before frame 0's lap 0, which waits for 0, and the app passes (reference-b in `renders/appvariants.out`, and `renders/window.out`). A wait that was not met would have held back every lap after it.

**Write** `"laps"` in the frame, and the blit.

@nudge
The value before lap 0 of frame k is the last lap's Drawn of frame k - 1. What is it in frame 0?

@nudge
App A's blit (Step 10) is this one with the sky for the canvas. Which barrier comes before it?

@mine

@seen

# Run it

## Step 18 · Run it {quick}

```
RunApps.bat 70
```

**Done when** both apps pass all five stages. Each step's What you see now comes from `RunApps` run here with the
course's reference framework in place of yours. In a window, `RunApps.bat 70a window` and `RunApps.bat 70b window`;
both finished apps ran so here, each capture checked against its spec (`renders/window.out`):

@terminal renders/window.out 1-16

The runs here cannot show a second queue, or a transfer of ownership between two families (Step 4). What the twelve
mistakes that pass here would break is checked only by reading (Step 5).

On your GPU, an AMD Radeon RX 9070 XT, the same apps run on two queues. Worked out from the code and the families
your GPU reports, not run here: App A's log names family 1 for the clouds, family 0 for the sky, and two queues.
App B's names the compute side's family 1 and the graphics side's family 0. Every check should pass as it does here:
the pictures do not depend on which queue made them. If a run there stops at stage 4 or draws something else, that is a
finding the runs here could not have shown. One of your own runs there, not repeated here, did stop: App B before
Step 15's barrier after the reset (run b37). With that barrier, the two-queue path has not run yet: run
`RunApps.bat 70` there.

@box At work
Engines that use async compute choose what goes on the compute queue by what can overlap the graphics work, and pay
for it in semaphores and ownership transfers at each hand-over. The habit this lesson measures carries over whole:
every hand-over waits for a semaphore, named at the stage that reads (or at `ALL_COMMANDS`, where ownership [[moves]]).
And the next frame's writes wait for this frame's reads, or use another copy of what they write.
@end

# Where this shows up next

- [Lesson 71](lesson:71) puts a race in on purpose: each of its two apps has an option, `--mistake`, that leaves out
  one barrier, and what the layer reports is set beside what the picture shows.
- [Lesson 72](lesson:72#step-3), Step 3 names this lesson's Step 3 among what {os|the layer does not see|layer 1.4.357 does not see}: the next
  frame's write that waits for nothing.
