lesson: 70
title: Async compute and its hazards
emoji: 🔀
kind: Shader
time: about three hours: ten minutes of warm-up, forty-five of reading with measurements, then eleven steps over two apps, each run.

# Warm-up

One fixit from Lesson 69, about ten minutes. A colleague's frame is recorded once and submitted every frame: before
you open a hint, say what each frame must do to every event it sets.

@fixit 69a

# Before you start

@outcome
Work that runs beside other work: compute on a second queue while the first draws, which is what async compute means.
Nothing orders work on two queues but a semaphore. Two submissions to one queue, sent one after the other with no
wait on the host between them, are ordered by a semaphore or by a barrier, never by their order alone. Measured
first, on the course's GPU, which has one queue: two dispatches in two submissions, with a semaphore between them, a
barrier, nothing, and the next frame's write of what this frame still reads. Then two apps of yours, each split into
two sides that submit separately: the compute side to your framework's compute queue ([Lesson 59](lesson:59#step-20),
Step 20), a queue of its own on a GPU with a family for one, as yours has, and the graphics queue itself here. App A
paints a sunset sky over the
sea: the compute side makes the clouds, the graphics side draws the sky and samples them, and a timeline semaphore
between them is all that orders the two. App B relays one buffer, the baton, between the two sides six times a frame:
the compute side writes a curve into it, the graphics side draws it, and each hand-over is a release, a semaphore and
an acquire; the six curves make a mandala.

**Time:** about three hours: ten minutes of warm-up, forty-five of reading with measurements, then eleven steps over
two apps, each run.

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
go in two submissions to the GPU's one queue: with a timeline semaphore between them, nothing, the wait at the wrong
stage, a barrier instead, and both command buffers in one submission (`renders/measure70.cpp`). It was run with the
validation layer that `RunApps` uses here, 1.4.357, twice (`renders/make14.sh`; everything it printed is in
`renders/make14.out`, the layer's words in `renders/words14.out`). Asked as a plain program asks, with the
synchronization feature alone, the layer reported nothing in any case (lines 2 to 33). Layer 1.4.357 counts what a
shader reads and writes only with a setting, `syncval_shader_accesses_heuristic`, which your framework turns on
([Lesson 37](lesson:37#step-14), Step 14), as [Lesson 68](lesson:68#step-4), Step 4 measured. With it:

@terminal renders/make14.out 34-50

One queue family with one queue, as [Lesson 59](lesson:59#step-1), Step 1 measured. The semaphore, waited for at
`COMPUTE_SHADER`, ordered the two submissions, and the layer said nothing. With nothing between them, the second
submission's read is a hazard, though B was right: the layer checks it when the submission is made, and
`measure70.cpp`'s messenger returns `VK_FALSE`, so a reported submission still runs (the tests' messenger returns
`VK_TRUE`, and would stop it). A wait holds back
the stages it names and the stages after them; in the specification's words, a destination stage mask's second
synchronization scope "only includes execution of the [[pipeline]] stages specified in that mask and any logically
later stages". A dispatch runs at `COMPUTE_SHADER`, which is not a stage after `VERTEX_SHADER`, so a wait at
`VERTEX_SHADER` waits where no dispatch runs, and nothing holds back the read (line 43). A barrier at the start of the
second command buffer worked too (line 46): its first half takes in everything earlier in submission order on the
queue. Between two queues that is not possible, and the semaphore is the only way. Two command buffers in one
submission are no more ordered than two submissions (line 49).

## Step 3 · Measured: the next frame {background}

A frame's work is submitted again in the next: there, the first pass writes A again, while this frame's second pass may
still be reading it. With case 1's semaphores, and the next frame's write waiting for nothing; then waiting for 2,
the second submission's value; then for 1, the first submission's, which comes after this frame's write but not after
its read; then with no semaphores at all, barriers instead; then this frame's two command buffers in one submission,
with a barrier, and the next frame's in a submission of its own:

@terminal renders/make14.out 51-65

@figure frames

Lines 52, 55 and 58 are the same. The layer reported nothing when the next frame's write waited for nothing, for 2 or
for 1, though only the wait for 2 orders it after this frame's read. So the layer, 1.4.357 with the framework's setting,
did not see this hazard, a write in one submission after a read in an earlier one with nothing between them, and these
runs cannot show that the wait matters. With barriers and no semaphores, the layer did report a hazard (lines 61 and
64), but another pair: the next frame's write against this frame's first write, "writes to VkImage ..., which was
previously written by another vkCmdDispatch command" (`renders/words14.out`). The barrier had made that write visible
to reads only: "The current synchronization allows VK_ACCESS_2_SHADER_STORAGE_READ_BIT accesses at
VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, but to prevent this hazard, it must allow VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT
accesses". It was not reported against this frame's read.

The rule comes from the specification, not from the layer. In its words (Vulkan-Docs 1.4.357, under
`vkQueueSubmit2`), a semaphore wait's second synchronization scope "includes every command in the same batch that the
wait operation is defined in, and all commands that occur later in submission order", and the second submission
signals 2 at
`ALL_COMMANDS`, after its read of A. So a wait for 2 orders the next frame's write after that read, and nothing else
here does: submission order alone does not, and the value 1 is signalled before the read starts. The next frame's first
pass waits for the value the last submission signals, or writes another image than the one still being read. Both
apps of this lesson run one frame at a time: your framework waits for each frame's fence before the next begins
(`Framework/App.hpp`), and that wait, on the host, also orders the next frame after this one. App A says so where it
waits (Step 11).

## Step 4 · What a second queue adds {background}

On a GPU with a compute queue in a family of its own, two more things come in, and the course's GPU can run neither.
The two queues' speeds differ: a hazard that the order of one queue happened to hide may show. And an image or buffer
used by two queue families must be shared between them, in one of two ways ([Lesson 59](lesson:59#step-3), Step 3).

- **Made for both families** (`VK_SHARING_MODE_CONCURRENT`, a list of two or more families): either queue may use it,
  and nothing more is needed. App A's clouds are made so when the two sides' families differ. On one family the list
  would name it twice, which is not allowed: your `ImageBuilder` refuses `AddQueueFamily` of a family it already has,
  and App A then adds none.
- **One family at a time** (`VK_SHARING_MODE_EXCLUSIVE`): [[moving]] it takes a queue family ownership transfer, a
  release barrier on a queue of the family that gives it and an acquire barrier on a queue of the family that takes
  it, with "an execution dependency between them, e.g. using a semaphore" (the specification's synchronization
  chapter). App B's baton is handed over so, twelve times a frame.

A release ignores its own destination half and an acquire its source half: the specification's text here (Vulkan-Docs
1.4.357) says the release's destination access mask, and (without a newer flag of `VK_KHR_maintenance8`) its destination stage
mask, are ignored, and the acquire's source access and stage masks likewise. Its note adds that, without that flag,
`VK_PIPELINE_STAGE_ALL_COMMANDS_BIT` "is the only valid stage to wait on or wait for these operations, as the acquire
and release operations do not occur in a defined stage"; the 1.3.275 text has no such note. So App B's semaphores
signal and wait at `ALL_COMMANDS`. App A hands over no ownership: its clouds signal, and its sky waits, at the stages
of the work, and the sky's own signal, which the host waits for, is at `ALL_COMMANDS` (Step 10).

Both apps ask for a compute queue of their own with `AsyncCompute()`, and give the compute side
`Device().ComputeQueue()` ([Lesson 59](lesson:59#step-20), Step 20): queue 0 of another family where the GPU has one,
the graphics queue where it has not. On your GPU, an AMD Radeon RX 9070 XT, that is family 1, which computes without
drawing, beside the graphics queue of family 0: two queues, the clouds made for both families, and the baton
transferred. Both apps hand every result over with a semaphore, so their two sides take turns; on two queues, those
semaphores are all that keeps the turns. On the course's GPU, with one family and one queue
([Lesson 59](lesson:59#step-1), Step 1), `ComputeQueue()` is the graphics queue itself: both sides are family 0, their
submissions go to one queue, and "If the values of srcQueueFamilyIndex and dstQueueFamilyIndex are equal, no ownership
transfer is performed, and the barrier operates as if they were both set to VK_QUEUE_FAMILY_IGNORED". So what runs here
is the code, not the transfer; the two-queue run is yours to make, and was not made here.

One more limit is your framework's: `Frame::Submit` waits for the window's acquire semaphore and for no semaphore of
yours (`Framework/App.hpp`), so the work that waits for the compute side is a submission of the app's
own, and the frame's submission comes after it on the same queue, where a barrier is enough.

## Step 5 · Measured: what each mistake looks like {background}

Each finished app changed one way at a time, each run as `RunApps` runs it, with the reference framework
(`renders/appvariants.sh`; the mistakes are `renders/variants/*.patch`, written by `renders/make_variants.py`; what
each run said is in `renders/appvariants.out`, which keeps a run's first ten error lines and the last five lines of
its log; the whole first message of runs a08 and b33 is in `renders/layerwords.out`). The runs were measured with
validation layer 1.4.357 on lavapipe (llvmpipe, a software GPU; Vulkan 1.4.318), with your framework's messenger,
which returns `VK_FALSE`: where the layer reports, the call goes on, and the run fails at its end on the count of
errors.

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
| a10 | 59 | the compute pool for queue family 1, which this device does not have | stage 4 | six errors, the pool's family first |
| a11 | 59 | both pools `SetResettable(false)` | stage 4 | VUID-vkResetCommandBuffer-commandBuffer-00046 |
| a12 | 59 | the clouds' buffer never marked complete | stage 4 | "Reset on a pending command buffer" |
| a17 | 59 | the clouds made for both families, here one | stage 4, code 134 | "Assertion failed: unique queue family" |
| a18 | 59 | the device without `AsyncCompute()` | passes, 3 of 3 | none: one family (Step 4) |
| a19 | 59 | the clouds' side on `GraphicsQueue()`, not `ComputeQueue()` | passes, 3 of 3 | none: one queue |
| a13 | 70 | no `imageStore` | stage 3 | "The clouds are written as a storage image" |
| a14 | 70 | the time 0 in every frame | stage 5, 2 of 3 | the clouds are this frame's |
| a15 | 70 | no octave | stage 5, 2 of 3 | a cloud covers the top left |
| a16 | 70 | no blit | stage 5, 0 of 3 | all three |
| b01 | 70 | the graphics legs wait for nothing | stage 4 | `READ_AFTER_WRITE`: the draw reads the baton the dispatch wrote |
| b02 | 70 | the compute legs wait for nothing | passes, 5 of 5 | none: the layer does not see it (Step 3) |
| b03 | 70 | the graphics legs' wait at `VERTEX_SHADER` | stage 4 | the same hazard as b01 |
| b04 | 70 | the graphics legs' wait at `VERTEX_ATTRIBUTE_INPUT` | passes, 5 of 5 | none: no transfer here (Step 17) |
| b05 | 70 | no acquire on the graphics side | passes, 5 of 5 | none: one family (Step 4) |
| b06 | 70 | no release on the compute side | passes, 5 of 5 | none: one family |
| b07 | 70 | no release in `Setup` | passes, 5 of 5 | none: one family |
| b08 | 70 | the baton made for both families, here one | stage 4, code 134 | "Assertion failed: unique queue family" |
| b09 | 70 | each part's descriptor to the end of the baton | stage 4 | `WRITE_AFTER_WRITE` and `READ_AFTER_WRITE` at the dispatches |
| b10 | 69 | the wait's info not the set's | stage 4 | `READ_AFTER_WRITE`; VUID-vkCmdWaitEvents2-pEvents-10788 |
| b11 | 69 | no reset, recorded or checked | stage 4 | `Setup` stops: "event 0 is still set at the end" |
| b12 | 69 | no reset recorded, one checked | passes, 5 of 5 | none, as Lesson 69 measured |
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

The lessons are those each mistake belongs to: this lesson's (70) and the older ones the apps use. a11 makes both
pools `SetResettable(false)`: leaving the setter out would change nothing, because a pool's description starts
resettable ([Lesson 59](lesson:59#step-14), Step 14). a17 and b08 stop on an assertion, whose words are the `CRITICAL`
line under each in `renders/appvariants.out`.

Every check of both apps fails for at least one mistake aimed at it. Each older lesson's mistakes are caught, by a
check of the picture or at stage 4, but those that need a second queue or a second family to matter, and one more,
b12. On this GPU every submission goes to one queue, which runs them in order, so no synchronization mistake changed
a pixel. The layer, which `RunApps` runs with its synchronization checks and your framework's setting on, missed two
mistakes that are wrong on one queue as on two:

- **b02** is a write after a read in an earlier submission, which the layer does not see (Step 3).
- **b12** leaves the event set. The six compute legs share one event, so the next leg's wait finds it set and waits
  for nothing, and that leg's tint may read before its trace has written. The layer does not report an event left set
  ([Lesson 69](lesson:69#step-5), Step 5, measured it too).

Both are races, and both pass here because lavapipe runs the work in order. One more that passes is not a race on any
GPU: a06, the host's wait left out, which your framework's wait for each frame's fence makes redundant (Step 11). The
others that pass are right only because this GPU has one family: a barrier where two queues need a semaphore (a05),
every ownership transfer done wrong (b04 to b07): on one family a release and an acquire transfer nothing; and the
compute queue of its own not asked for or not used (a18, a19, b15): with one family, `ComputeQueue()` is the graphics
queue either way. One more passes here for another reason: b37, the barrier after the event's reset left out. The
semaphores between the legs order the reset before the next set on one queue or two; on one queue the layer counts
them, and on two it does not, and stops (Step 15). All of them are checked by reading them.

# Part 2 · Where the code goes

## Step 6 · Two apps, six files each {background}

| Folder | What goes in it | Steps |
|---|---|---|
| `Apps/70a/Source/` (new) | `main.cpp`, `Clouds.hpp`, `Clouds.cpp`, `Shaders/clouds.comp`, `Shaders/sky.vert`, `Shaders/sky.frag` | 7 to 11 |
| `Apps/70b/Source/` (new) | `main.cpp`, `Relay.hpp`, `Relay.cpp`, `Shaders/relay.comp`, `Shaders/trail.vert`, `Shaders/trail.frag` | 12 to 17 |

Given: each app's `README.md` (the whole assignment: what it draws, its numbers, its checks) and `expected.spec` (the
checks). Each app is a class of yours in `namespace Apps`, derived from your framework's `FRG::Framework::App`
([Lesson 37](lesson:37), Steps 11 to 21), as [Lesson 56](lesson:56#step-8)'s are: `Setup` makes what every frame uses,
`ExecuteIteration` records and submits one frame, and `main.cpp` runs the class. Each app also uses older lessons,
where it needs them:

- App A uses [Lesson 59](lesson:59) twice: submissions of your own (a command pool for each side's queue family, a
  `CommandBuffer` that knows its state, and `SubmitBuilder` with its waits, command buffers and signals), and a
  timeline semaphore (one counter for the whole run, its values rising frame after frame).
- App B uses [Lesson 69](lesson:69) (an event: the barrier between the compute leg's first and last dispatch split
  around the work between them, and the leg's event commands checked by `CheckEventSteps` before they are recorded) and
  [Lesson 68](lesson:68) (every barrier names the stages and accesses of exactly the work on each side: a buffer
  barrier on the bytes that matter, a blit at `BLIT`, a vertex buffer read at `VERTEX_ATTRIBUTE_INPUT`).
- Both use the compute queue of [Lesson 59](lesson:59#step-20), Step 20: the device asked with `AsyncCompute()`, the
  compute side given `ComputeQueue()`.

`RunApps 70` runs both apps, App A and then App B, each through the five stages of [Lesson 56](lesson:56#step-6),
Step 6; `RunApps 70a` runs only App A. Each spec's `args` line runs more than one frame (App A three, App B two): the
second frame is where a command buffer used again, a timeline's next values and an event left set would show. Stage 4
is this lesson's: `RunApps` runs each app with the validation layer and its synchronization checks on, and stops on
anything the layer reports. Run `RunApps.bat 70a` (Linux: `./RunApps.sh 70a`) before writing anything:

@terminal sim/step-0.txt 1-5

# Part 3 · Build it

## Step 7 · App A: the app, a device with timelines, and the sea {quick}

@job
The three C++ files of App A, in a first form that runs: `main.cpp`, `Clouds.hpp` and `Clouds.cpp`. The class
`Apps::Clouds` makes the device in `Setup`: one that draws, dispatches compute work, has timeline semaphores, and has
a compute queue of its own where the GPU has a family for one. Each
frame, in one named step, `"target"`, it clears the whole target to the deep sea's colour, `0D1F40`, and leaves it in
the layout the framework reads. Input: the command line, which the framework reads; result: a captured frame of that
one colour. A device that cannot be made comes back from `Setup` as `CreateDevice`'s error, a failed submission from
`ExecuteIteration` as the queue's; the framework logs either and ends the run with code 1.

@idea
1. **The class, and one line of `main`.** As in [Lesson 56](lesson:56#step-8), Step 8: `main.cpp` hands the class to
   `FRG::Framework::Run` (`Framework/Run.hpp`), which makes it, reads the options, calls `Setup` once and `ExecuteIteration` once a frame,
   and returns the run's exit code.
2. **A device with timeline semaphores.** The two sides will be ordered by one timeline semaphore (Step 10), and a
   device has them only when asked: "If the timelineSemaphore feature is not enabled, semaphoreType must not equal
   VK_SEMAPHORE_TYPE_TIMELINE" (VUID 03252, which the layer names in run a08 of Step 5). A `DeviceFeatureSet`
   ([Lesson 06](lesson:6#step-16), Step 16) asks for queue abilities with `GraphicsOperations()` and
   `ComputeOperations()`, and for a feature with `Require`, given the feature's member of its structure. `CreateDevice`
   takes the set moved in: it owns its structures, and cannot be copied.
3. **A compute queue of its own, where there is one.** `AsyncCompute()` ([Lesson 59](lesson:59#step-20), Step 20) asks
   the device for a second queue, of a family other than the graphics one: on your GPU, an AMD Radeon RX 9070 XT,
   family 1, which computes without drawing. A GPU without such a family, the course's, is not refused: its device
   keeps one queue, and Step 8's `ComputeQueue()` gives that one.
4. **A frame of named steps.** `RunSteps` ([Lesson 37](lesson:37#step-11), Step 11) runs named steps in order and
   returns a `Result<void>`: `Ok`, or the error of the first step that fails, logged once with the step's name. A frame of this app will be four steps (Step 11): the last frame, the
   clouds, the sky, the target. Here it is the target alone.
5. **The target, cleared.** The framework starts each frame with the target in `UNDEFINED`. `TransitionImage`
   ([Lesson 26](lesson:26#step-14), Step 14) [[moves]] it to `TRANSFER_DST_OPTIMAL`, `vkCmdClearColorImage` fills it,
   and `TransitionImage` [[moves]] it to `FinalLayout()`; the frame's command buffer goes to `Submit` once. Step 10
   puts the sky there instead.

@plan
1. `main.cpp`: `main` returns what `FRG::Framework::Run` gives for `Apps::Clouds`, and holds nothing else.
2. `Clouds.hpp`: the class `Clouds`, final, in the namespace `Apps`, derived from `FRG::Framework::App`: a
   constructor, the overrides `Setup` and `ExecuteIteration`, and a private `SubmitTarget` taking the frame.
3. `Clouds.cpp`: the constructor passes the name `"Clouds"` and a one-line brief to `App`.
4. `Setup`: return `RunSteps` of one step, `"device"`: a `DeviceFeatureSet`; its `GraphicsOperations()`,
   `ComputeOperations()`, `AsyncCompute()`, and `Require` of the `timelineSemaphore` member of
   `VkPhysicalDeviceTimelineSemaphoreFeatures`; return `CreateDevice` given the set, moved in.
5. `ExecuteIteration`: the frame's `Index()`; return `RunSteps` named `"Frame "` and that number, of one step,
   `"target"`, which returns `SubmitTarget` of the frame.
6. `SubmitTarget`: begin the frame's command buffer for one submission; the target, the `Image()` of the frame's
   `Target()`, from `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` with `TransitionImage`.
7. Clear it with `vkCmdClearColorImage` to `Colour::FromHex()` of `0x0D1F40`, as a clear colour, over its one level
   and one layer; then from `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL` to the target's `FinalLayout()`.
8. End the command buffer, and return what the frame's `Submit` returns.

@rules
the class `Apps::Clouds`, derived from `FRG::Framework::App`, in `Source/Clouds.hpp` and `Source/Clouds.cpp`; `main.cpp` only runs it | `RunApps` builds every `.cpp` of `Source/` into one program (stage 2), and the README asks for these names.
the device with `GraphicsOperations()`, `ComputeOperations()` and the `timelineSemaphore` feature, required | the sky draws, the clouds are a dispatch, and the two sides are ordered by a timeline semaphore. Measured: without the feature, the layer reports "pCreateInfo->semaphoreType is VK_SEMAPHORE_TYPE_TIMELINE, but timelineSemaphore feature was not enabled" when Step 8 makes the semaphore, and names `VUID-VkSemaphoreTypeCreateInfo-timelineSemaphore-03252` under it (run a08; the layer's whole message is in `renders/layerwords.out`). Your framework's messenger returns `VK_FALSE`, so the reported call still runs: the app runs to its end, and stage 4 stops on the error count.
the device asks for `AsyncCompute()` | without it, the device has one queue on every GPU, and Step 8's `ComputeQueue()` is the graphics queue (`Devices/Device.hpp`: "Create makes the second queue only when this is true and such a family exists"). Measured: without it the app passes here (run a18), where there is no other family. On your GPU it would put the clouds on the graphics queue, and nothing would overlap. Checked here only by reading it.
the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`, cleared, then to `FinalLayout()` | "imageLayout must be VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL or VK_IMAGE_LAYOUT_GENERAL" (`VUID-vkCmdClearColorImage-imageLayout-01394`); the framework reads the target from `FinalLayout()` after the frame (`Framework/App.hpp`). Step 10 replaces the clear and the first move (with a barrier at `BLIT`); the move to `FinalLayout()` stays.
one `Submit` a frame | a second `Submit` is refused by `Submit` itself (`InvalidArgument`: "Frame::Submit called twice in frame N: a frame submits once"); none is reported by `ExecuteIteration`'s caller ("ExecuteIteration must Submit exactly once; frame N submitted 0 times") (`Framework/App.hpp`, `Frame::Submit`).

@checks Stage 3 first looks for `Source/Shaders/clouds.comp`, which Step 9 writes: no check is read until then.

@hint
[Lesson 56](lesson:56#step-8)'s Step 8 is this step's shape, with a `RunSteps` in `ExecuteIteration` as well as in
`Setup`. `"Frame " + std::to_string(frame.Index())` names the frame's steps. `Require` takes a pointer to a member:
`&VkPhysicalDeviceTimelineSemaphoreFeatures::timelineSemaphore`. The trap: `DeviceFeatureSet` cannot be copied, so make
it, call its setters, then `std::move` it in. `AsyncCompute()` chains like the others.

@pseudo
main(argc, argv): return Run<Apps::Clouds>(argc, argv)
Clouds(): App("Clouds", "Clouds made on a compute submission, ...")
Setup: return RunSteps("Setup", {
    "device": features = DeviceFeatureSet
              features.GraphicsOperations().ComputeOperations()
                  .AsyncCompute()
                  .Require(&TimelineSemaphoreFeatures::timelineSemaphore)
              return CreateDevice(move(features)) })
ExecuteIteration(frame): k = frame.Index()
    return RunSteps("Frame " + k, { "target": SubmitTarget(frame) })
SubmitTarget(frame):
    cb = frame.CommandBuffer(); begin it, one-time submit
    target = frame.Target().Image()
    TransitionImage(cb, target, colour, UNDEFINED -> TRANSFER_DST)
    vkCmdClearColorImage(cb, target, TRANSFER_DST, FromHex(0x0D1F40), all)
    TransitionImage(cb, target, colour, TRANSFER_DST -> FinalLayout())
    end cb; return frame.Submit(cb)

@mine

@seen The framework and the app build (stages 1 and 2). Stage 3 needs the shader the spec names, which Step 9 writes.

## Step 8 · Two sides: queues, pools, command buffers, one timeline {think}

@job
`Clouds.hpp` and `Clouds.cpp`: a second step of `Setup`, `"queues"`, which makes everything the two sides submit with.
Each side has a queue, a command pool of that queue's family, and one command buffer it will record again every frame;
the two share one timeline semaphore, starting at 0. The compute side's queue is the device's compute queue, the
graphics side's its graphics queue, and the step logs each side's family and whether they are two queues or one.
Input: the device; results: members. A
pool, a command buffer or the semaphore that cannot be made comes back as its error, and stops `Setup`.

@idea
1. **Which queue each side uses.** The device was asked for a compute queue of its own (Step 7), and
   `ComputeQueue()` ([Lesson 59](lesson:59#step-20), Step 20) gives it: queue 0 of another family where the GPU has
   one (your GPU's family 1), and the graphics queue itself where it has not, as here. The compute side takes
   `ComputeQueue()`, the graphics side `GraphicsQueue()`. Keeping a pointer for each side keeps the rest of the app
   honest: everything below asks the side's queue, never the device, so the same code runs on two queues or on one.
   `HasAsyncComputeQueue()` says which, for the log.
2. **A pool for each side's family.** "The commandBuffer ... must have been allocated from a VkCommandPool that was
   created for the same queue family queue belongs to" (`VUID-vkQueueSubmit2-commandBuffer-03878`). So each side's pool
   is made for its queue's `FamilyIndex()`, with `CommandPoolBuilder` ([Lesson 59](lesson:59#step-14), Step 14). Both
   are resettable: each command buffer is recorded again every frame, and resetting one buffer on its own needs the
   pool's `RESET_COMMAND_BUFFER` flag (VUID 00046, measured in Step 5). `CommandPoolDesc` has that flag by default;
   `SetResettable(true)` says so where the next reader looks.
3. **A command buffer that knows its state.** `Commands::CommandBuffer` ([Lesson 59](lesson:59#step-16), Step 16) holds
   a handle from the pool and refuses a step its lifecycle does not have: a `Reset` while it is pending, a `Begin`
   that is not from initial. `AllocatePrimary()` ([Lesson 15](lesson:15#step-13), Step 13) gives the handle, or an
   error.
4. **One timeline for the whole run.** `TimelineSemaphore::Create` ([Lesson 59](lesson:59#step-17), Step 17), from 0:
   a counter that only rises. Frame k will use two values, 2k + 1 and 2k + 2 (Step 10): no semaphore a frame, nothing
   to reset.

@plan
1. `Clouds.hpp`: two pointers to `FRG::Devices::Queue`, const, null at first, one a side; two optional
   `CommandPool`; two `Commands::CommandBuffer`; an optional `TimelineSemaphore`; the private `MakeQueues`.
2. `Setup`: a second step, `"queues"`, which returns `MakeQueues()`.
3. `MakeQueues`: the compute side's pointer, the address of the device's `ComputeQueue()`; the graphics side's, the
   address of its `GraphicsQueue()`.
4. Log, in the app's category, in the README's words: each side's `FamilyIndex()`, then `": two queues"` when the
   device's `HasAsyncComputeQueue()` is true and `": one queue"` when it is not.
5. The compute pool: `CommandPoolBuilder` with the compute side's `FamilyIndex()`, resettable, named; `Build()` into
   the member with `MoveInto()`; on failure return its error. The same for the graphics pool.
6. `AllocatePrimary()` of each pool; on failure return its error; wrap each handle in a `Commands::CommandBuffer`
   member.
7. Return `TimelineSemaphore::Create` of the device and `0u`, moved into its member.

@rules
the compute side on `Device().ComputeQueue()`, the graphics side on `Device().GraphicsQueue()` | `ComputeQueue()` is "Always a queue of this device, never one with a null handle" (`Devices/Device.hpp`): the compute queue of its own where there is one, the graphics queue where not. Measured: the compute side given the graphics queue passes here (run a19), where the two are one queue. On your GPU it would put both sides on family 0's queue, and nothing would overlap. Checked here only by reading it.
each pool made for its side's queue family | VUID-vkQueueSubmit2-commandBuffer-03878. Measured: the compute pool made for family 1, which this device does not have, stage 4 stops on six errors, the first "pCreateInfo->queueFamilyIndex (1) is not one of the queue families given via VkDeviceQueueCreateInfo structures when the device was created", the last at the submission, "created in queue family 1 is being submitted on VkQueue ... from queue family 0" (run a10).
both pools resettable | each command buffer is reset on its own every frame. Measured: with `SetResettable(false)`, stage 4 stops on VUID-vkResetCommandBuffer-commandBuffer-00046 (run a11). Left out, the default is resettable.
one timeline semaphore, from 0 | its values only rise: frame k signals 2k + 1 and 2k + 2, each above every value before (Step 10).
the log line | the README's words; no check reads it. Here it says family 0 for both, one queue. On your GPU it should say family 1 for the clouds, family 0 for the sky, two queues: Lesson 59's test of `MakeQueueCreateInfos` runs your GPU's five families through `FindSeparateComputeFamily` and gets family 1, but no app was run on that GPU here.

@checks Still stage 3: the shader is Step 9's.

@hint
`Device()` gives a const `Device&`, and `ComputeQueue()` and `GraphicsQueue()` each a const `Queue&` that lives as long
as the device: their addresses are what the pointers keep. The log's ending, in brackets, because `<<` binds more
tightly than `?:`: `(Device().HasAsyncComputeQueue() ? ": two queues" : ": one queue")`. `AllocatePrimary()` returns a
`Result<VkCommandBuffer>`: on failure, return its `GetError()`.

@pseudo
computeQueue_  = &Device().ComputeQueue()     (its own, or the graphics one)
graphicsQueue_ = &Device().GraphicsQueue()
log: each side's FamilyIndex(), ": two queues" or ": one queue"
for side in (compute, graphics):
    pool = CommandPoolBuilder().SetQueueFamily(side queue's family)
             .SetResettable(true).SetDebugName(...).Build(Device())
    handle = pool.AllocatePrimary(); side's cb = CommandBuffer(handle)
return TimelineSemaphore::Create(Device(), 0).MoveInto(timeline_)

@mine

@seen Still stage 3.

## Step 9 · The compute side: the clouds {think}

@job
The clouds, made on the compute side every frame. `Setup` gains three steps: `"images"` makes the clouds' image,
256 by 256, `R8G8B8A8_UNORM`, storage and sampled; `"set"` makes a set whose binding 0 is that image as a storage
image; `"pipelines"` makes the compute pipeline from `clouds.comp`, with a push constant of one float, the time. Each
frame gains a step, `"clouds"`, before `"target"`: reset, begin, record, end the clouds' command buffer, then submit it
to the compute side's queue, signalling the timeline's value 2k + 1 when the shader has written. And `clouds.comp`:
fractal value noise, five octaves, which repeats across the image's edge and [[moves]] with the time (the README has every
number). The target is still the sea's colour: nothing reads the clouds until Step 10.

@idea
1. **The clouds' image, and who may use it.** Both sides use it, the compute side to write it and the graphics side to
   sample it. On two families it is made for both, `CONCURRENT` (Step 4): `AddQueueFamily` of each side's family,
   only when they differ, as on your GPU (families 1 and 0). Here they do not, and the image is the one family's.
2. **Written and read in `GENERAL`.** A storage image is written in `GENERAL`, and a sampled image may be read there
   too: the clouds never change layout after the first barrier of each frame, which takes them from `UNDEFINED` (what
   they held is not needed) to where the shader writes.
3. **The noise.** Each texel sums five octaves of value noise: a smooth mix of random values on a lattice, each octave
   twice as fine and half as strong as the one before. The lattice wraps at the image's edge, so the image tiles; the
   third coordinate is the time, so frame k's clouds are a slice further along than frame k - 1's.
4. **Recorded again every frame.** The time changes, so the command buffer is recorded each frame: `Reset`, `Begin`,
   record, `End`, each refused by the `CommandBuffer` if its lifecycle has no such step. After the submission succeeds,
   `MarkSubmitted()`: the buffer is pending.
5. **The submission, and its signal.** `SubmitBuilder` ([Lesson 59](lesson:59#step-18), Step 18) builds one
   submission's three lists: no wait, the command buffer, and a signal of the timeline to `2k + 1` at
   `COMPUTE_SHADER`. Its `Submit` returns a `Result<void>`: `Ok`, or the queue's error. A signal comes after the stages it names in everything submitted before it: here, the dispatch's
   writes, which are what the sky will read.

@plan
1. `Clouds.hpp`: the option's member `speed_`, a float, `0.35f`; optional members for the clouds' image, the set's
   [[layout]], the set allocator, a `VkDescriptorSet` and the compute pipeline; the private `MakeImages`, `MakeSet`,
   `MakePipelines` and `SubmitClouds`, the last taking the frame's index.
2. In `Clouds.cpp`'s unnamed namespace: the image's size, `256u`; the group's, `8u`; a function that fills a
   `VkImageMemoryBarrier2` on the whole of a colour image (the two stages, the two accesses, the two layouts, both
   families `VK_QUEUE_FAMILY_IGNORED`), and one that records one such barrier with `vkCmdPipelineBarrier2`; and
   `CloudsWritten` of a frame, 2k + 1.
3. The constructor: `AddOption()` of `"speed"`, with a line of help, into `speed_`.
4. `Setup`: three more steps, `"images"`, `"set"` and `"pipelines"`.
5. `MakeImages`: an `ImageBuilder` of 256 by 256, `VK_FORMAT_R8G8B8A8_UNORM`, storage and sampled usage, named
   `"clouds"`; if the two sides' `FamilyIndex()` differ, `AddQueueFamily()` of each; `Build()` into the member.
6. `MakeSet`: a set layout of binding 0, `VK_DESCRIPTOR_TYPE_STORAGE_IMAGE`, compute stage; an allocator of one set and
   one storage image; the set; a `DescriptorWriter` writing the clouds' `View()` at binding 0 in
   `VK_IMAGE_LAYOUT_GENERAL`.
7. `MakePipelines`: a `ComputePipelineBuilder` of `ShaderPath()` of `"Shaders/clouds.comp"`, the set's [[layout]], and a
   push range of 4 bytes for the compute stage.
8. `SubmitClouds`: `Reset()`, `Begin()`; the barrier on the clouds from `VK_PIPELINE_STAGE_2_NONE`, no access,
   `VK_IMAGE_LAYOUT_UNDEFINED` to `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT`, `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`,
   `VK_IMAGE_LAYOUT_GENERAL`; bind the pipeline and the set; push the time, `speed_` times the frame's index; dispatch
   32 by 32 groups; `End()`. Any refusal: return it.
9. A `SubmitBuilder` with the command buffer's `Handle()` and a signal of the timeline at
   `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT` to `CloudsWritten()` of the index; `Submit()` to the compute side's queue;
   on failure return it; then `MarkSubmitted()`.
10. `ExecuteIteration`: a step `"clouds"` before `"target"`, returning `SubmitClouds()` of the index. And
    `clouds.comp`, as the README gives it.

@figure twin

@rules
the clouds' image made for both families only when they differ | one family named twice is refused: `ImageBuilder::AddQueueFamily` asserts "the same family twice is a bug" (`Resources/Image.hpp`). Measured: both added on this GPU's one family, the app aborts at stage 4, exit code 134: "Assertion failed: unique queue family — queue family 0 named twice" (run a17).
the clouds from `UNDEFINED` to `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE`, `GENERAL` before the dispatch | the shader stores to them in `GENERAL`, the layout the set's descriptor names; `UNDEFINED`, because every texel is written again.
the time `speed x k`, pushed before the dispatch | "The clouds are this frame's" reads a gap that frame 2's clouds have and frame 0's do not. Measured: with the time 0 in every frame, it fails (run a14).
`Reset`, `Begin`, `End` through the `CommandBuffer`; `MarkSubmitted` after the submission succeeds | the class follows the buffer's state only through these calls. From the second frame on, `Reset` is refused while the buffer is pending: Step 11 marks it complete.
the command buffer added to the submission | measured: recorded but not added, stage 4 stops: the sky's draw then finds the clouds in `UNDEFINED`, "expects VkImage ... [clouds] ... to be in layout VK_IMAGE_LAYOUT_GENERAL--instead, current layout is VK_IMAGE_LAYOUT_UNDEFINED" (run a09).
the signal to 2k + 1 at `COMPUTE_SHADER` | the stage of the write it hands over. Measured: at `VERTEX_SHADER`, a stage no dispatch runs at, stage 4 stops on `READ_AFTER_WRITE` at the sky's submission (run a03). The value must rise: signalling 1 in every frame, stage 4 stops at frame 1 on VUID-VkSubmitInfo2-semaphore-03882, "signal value (1) ... must be greater than current timeline semaphore ... value (2)" (run a07).
`imageStore` in `clouds.comp` | "The clouds are written as a storage image" (stage 3). Measured: without it, stage 3 stops (run a13).
five octaves, from 4 cells across | "A cloud covers the top left" reads a thick cloud. Measured: with no octave, a density of 0 everywhere, it fails (run a15).

@checks

@hint
The barrier helper is a one-level form of `Levels`, Lesson 68's App A's ([Lesson 68](lesson:68#step-10), Step 10): a
`VkImageMemoryBarrier2` with its subresource range `{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}`, recorded in a
`VkDependencyInfo` of one image barrier. `vkCmdPushConstants` takes
the pipeline's `Layout()`, the compute stage, offset 0, `sizeof(float)` and the float's address. `SubmitBuilder` is in
`Sync/Sync.hpp`; `Submit` takes a `Devices::Queue`, so dereference the pointer.

@pseudo
MakeImages: clouds = ImageBuilder 256x256 R8G8B8A8_UNORM STORAGE|SAMPLED
            if compute family != graphics family: AddQueueFamily both
            Build -> clouds_
MakeSet: layout {0: STORAGE_IMAGE, COMPUTE}; allocator; set_
         write binding 0: clouds_.View(), GENERAL
MakePipelines: ComputePipelineBuilder clouds.comp, layout, push 4 bytes
SubmitClouds(k):
    cloudsCb_.Reset(); cloudsCb_.Begin(); cb = cloudsCb_.Handle()
    barrier clouds: NONE/none/UNDEFINED -> COMPUTE/STORAGE_WRITE/GENERAL
    bind noise_, set_; push time = speed_ * k; dispatch 32 x 32
    cloudsCb_.End()
    SubmitBuilder().AddCommandBuffer(cb)
        .AddSignal(timeline, COMPUTE_SHADER, 2k + 1).Submit(*computeQueue_)
    cloudsCb_.MarkSubmitted()

@mine

@seen The shader passes stage 3, and the app runs; but the second frame stops: the clouds' command buffer is still
pending as far as the `CommandBuffer` knows, and its `Reset` is refused. Step 11 tells it otherwise.

## Step 10 · The graphics side: the sky, waiting for the clouds {think}

@job
The sky, drawn on the graphics side, and put on the target. `"images"` also makes the sky's image, the target's size,
`R8G8B8A8_UNORM`, colour attachment and transfer source; `"set"` gains a sampler (linear, repeating) and binding 1,
the clouds as a combined image sampler for the fragment stage, in `GENERAL`; `"pipelines"` makes the sky's pipeline
from `sky.vert` and `sky.frag`. Each frame gains `"sky"`, after `"clouds"`: the sky's command buffer recorded and
submitted to the graphics side's queue, waiting for 2k + 1 at `FRAGMENT_SHADER` and signalling 2k + 2 at
`ALL_COMMANDS`. `"target"` now blits the sky onto the target instead of clearing it. And the two shaders, as the README
gives them.

@idea
1. **Wait where the reading starts.** The sky's fragment shader samples the clouds. A wait holds back the stages it
   names and every stage logically after them (Step 2), and nothing before them: at `FRAGMENT_SHADER`, the vertex work
   of the sky may start at once, and its fragment work waits for the clouds. A wait at a later stage,
   `COLOR_ATTACHMENT_OUTPUT`, would let the fragment shader read before the clouds are written.
2. **Signal after everything.** The sky's own signal, 2k + 2, says the sky has been drawn: the host waits for it
   (Step 11), so it comes after every command of the submission, at `ALL_COMMANDS`.
3. **The sky into an image of its own.** `Frame::Submit` waits for no semaphore of yours (Step 4), so the sky cannot
   be drawn in the frame's own command buffer. It is drawn, with dynamic rendering, into an image of the app's; the
   frame's submission, on the same queue after the sky's, blits it onto the target. On one queue a barrier orders the
   blit after the sky's writes: its first half takes in everything earlier in submission order (Step 2).
4. **The barrier before the blit.** From the sky's writes, `COLOR_ATTACHMENT_OUTPUT` and `COLOR_ATTACHMENT_WRITE` in
   `COLOR_ATTACHMENT_OPTIMAL`, to the blit's read, `BLIT` and `TRANSFER_READ` in `TRANSFER_SRC_OPTIMAL`: a blit runs at
   `BLIT`, not at `COPY` ([Lesson 68](lesson:68#step-5), Step 5). The target from nothing to the blit's write,
   `TRANSFER_DST_OPTIMAL`; after the blit, to `FinalLayout()` as before.
5. **A blit, not a copy.** With `--window` the target is a `B8G8R8A8_UNORM` swapchain image
   ([Lesson 37](lesson:37#step-16), Step 16), and a blit converts the sky's `R8G8B8A8_UNORM` to it, where a copy would
   swap red and blue.

@plan
1. `Clouds.hpp`: optional members for the sky's image, the sampler and the sky's pipeline; the private `SubmitSky`,
   taking the frame's index. In the unnamed namespace, `SkyDrawn` of a frame, 2k + 2.
2. `MakeImages`: after the clouds, an `ImageBuilder` of `TargetWidth()` by `TargetHeight()`,
   `VK_FORMAT_R8G8B8A8_UNORM`, colour attachment and transfer source usage, named `"sky"`.
3. `MakeSet`: first a `SamplerBuilder`, linear filter, repeat on every axis; then binding 1,
   `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER`, fragment stage, in the [[layout]]; one more descriptor of that type in the
   allocator; and the writer's second image: the clouds' `View()` with the sampler's `Handle()`, in
   `VK_IMAGE_LAYOUT_GENERAL`, at binding 1.
4. `MakePipelines`: a `GraphicsPipelineBuilder` with `sky.vert` and `sky.frag`, one colour attachment of
   `VK_FORMAT_R8G8B8A8_UNORM`, the set's [[layout]].
5. `SubmitSky`: `Reset()`, `Begin()`; the sky's image from nothing to `VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT`,
   `VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT`, `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`; `vkCmdBeginRendering` of its
   `View()`, load `VK_ATTACHMENT_LOAD_OP_DONT_CARE`, store; the pipeline, the viewport and scissor of the target's
   size, the set at the graphics bind point; `vkCmdDraw()` of 3 vertices; `vkCmdEndRendering`; `End()`.
6. A `SubmitBuilder`: a wait for the timeline at `VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT` for `CloudsWritten()`, the
   command buffer, a signal at `VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT` to `SkyDrawn()`; `Submit()` to the graphics
   side's queue; on failure return it; `MarkSubmitted()`.
7. `ExecuteIteration`: a step `"sky"` between `"clouds"` and `"target"`.
8. `SubmitTarget`, in place of the clear: the barrier on the sky's image (idea 4); the target from nothing to
   `VK_PIPELINE_STAGE_2_BLIT_BIT`, `VK_ACCESS_2_TRANSFER_WRITE_BIT`, `VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL`; one
   `VkImageBlit` of the whole image, the same size on both sides; `vkCmdBlitImage` with `VK_FILTER_NEAREST`; the move
   to `FinalLayout()` as before.

@rules
the sky waits for 2k + 1 | measured: waiting for nothing, stage 4 stops on `READ_AFTER_WRITE`: "vkCmdDraw ... reads VkImage ...[clouds], which was previously written by vkCmdDispatch" (run a01). Waiting for 1 in every frame, the same at frame 1, where 1 was reached long before (run a04).
the wait at `FRAGMENT_SHADER` | the stage that reads the clouds. Measured: at `COLOR_ATTACHMENT_OUTPUT`, after the fragment shader, stage 4 stops on the same hazard (run a02).
a semaphore, not a barrier in the sky's command buffer | measured: no wait and a barrier from the clouds' write to the fragment shader's read at the start of the sky's command buffer passes here (run a05): on one queue a barrier reaches back over the earlier submission. On two queues it cannot. Checked only by reading it.
the signal to 2k + 2 at `ALL_COMMANDS` | the host's wait for it (Step 11) must mean everything of the sky's submission has run, and the sky waited for the clouds: so both command buffers have.
the clouds bound as a combined image sampler in `GENERAL`, with a linear, repeating sampler | the descriptor's layout is the image's own, which never leaves `GENERAL`; "A cloud covers the top left" reads the sky's samples of the image, which repeats across the sky. No run uses another sampler: checked only by reading it.
the barrier before the blit at `BLIT`, from the sky's `COLOR_ATTACHMENT_WRITE` | the specification keeps blits out of `COPY` ([Lesson 68](lesson:68#step-5), Step 5); App B's run b20 measures the same barrier at `COPY`.
the blit of the whole sky | "The sky reaches the target" reads the sea on the target. Measured: without the blit, it fails (run a16).

@checks

@hint
`VkRenderingAttachmentInfo` and `VkRenderingInfo` as in Lesson 68's App A ([Lesson 68](lesson:68#step-8), Step 8);
the render area is `TargetScissor()`.
`TargetViewport()` and `TargetScissor()` give the viewport and scissor; `vkCmdSetViewport` and `vkCmdSetScissor` record
them. A `VkImageBlit`'s two offsets on each side are opposite corners, the far corner's z 1.

@pseudo
SubmitSky(k):
    skyCb_.Reset(); skyCb_.Begin(); cb = skyCb_.Handle()
    barrier sky: NONE/none/UNDEFINED -> COLOR_OUTPUT/COLOR_WRITE/COLOR_OPT
    BeginRendering(sky_.View(), DONT_CARE, STORE)
    bind skyPipeline_; viewport, scissor; bind set_ (GRAPHICS); draw 3
    EndRendering; skyCb_.End()
    SubmitBuilder().AddWait(timeline, FRAGMENT_SHADER, 2k + 1)
        .AddCommandBuffer(cb).AddSignal(timeline, ALL_COMMANDS, 2k + 2)
        .Submit(*graphicsQueue_)
    skyCb_.MarkSubmitted()
SubmitTarget(frame): begin
    barrier sky: COLOR_OUTPUT/COLOR_WRITE/COLOR_OPT -> BLIT/READ/SRC
    barrier target: NONE/none/UNDEFINED -> BLIT/WRITE/DST
    vkCmdBlitImage(sky, SRC, target, DST, whole image, NEAREST)
    TransitionImage(target, DST -> FinalLayout()); end; Submit

@mine

@seen The sky is drawn and blitted, but the run still stops at the second frame, on the refused `Reset`.

## Step 11 · Frame to frame {quick}

@job
A first step in every frame, `"last frame"`: from the second frame on, the host waits for the timeline to reach the
last frame's 2(k - 1) + 2, then marks both command buffers complete, so that `Reset` takes them back. And `Cleanup`,
which logs `the timeline ends at N` with the timeline's value. Input: the frame's index; result: nothing, or the
wait's error.

@idea
1. **Evidence, then the mark.** A `CommandBuffer` cannot know when its work has run: `MarkComplete` is the app saying
   so, once a fence or a semaphore has ([Lesson 59](lesson:59#step-16), Step 16). Here the semaphore says it: the sky
   signals 2k + 2 after everything in it, and it waited for the clouds, so when the timeline reaches it, both command
   buffers of frame k have run.
2. **A host wait for a value.** `TimelineSemaphore::WaitFor` ([Lesson 59](lesson:59#step-17), Step 17) blocks until
   the counter reaches a value, or returns the error. With one frame at a time the value has been reached already, and
   the wait returns at once: your framework waited for the frame's fence (Step 3). It is still this app's own evidence
   that frame k - 1's sky has read the clouds before frame k's are written, whatever the framework does.
3. **What the counter ends at.** Three frames signal 1 to 6: the line `Cleanup` logs says so, the app's last (the framework's own lines follow it).

@plan
1. `Clouds.hpp`: the private `FinishLastFrame`, taking the frame's index, and the override `Cleanup`.
2. `FinishLastFrame`: for frame 0, return `Ok()`. Otherwise `WaitFor()` of `SkyDrawn()` of the index less one; on
   failure return it; then `MarkComplete()` of both command buffers, and `Ok()`.
3. `ExecuteIteration`: a first step, `"last frame"`, returning `FinishLastFrame()` of the index.
4. `Cleanup`: if there is no timeline (`Setup` stopped before it), `Ok()`; otherwise its `Value()`; on failure return
   its error; log `"the timeline ends at "` and the value, in the app's category; `Ok()`.

@rules
`MarkComplete` of both command buffers before they are reset | measured: the clouds' never marked complete, stage 4 stops: "Frame 1 failed at step 2 of 4, clouds: InvalidArgument: Reset on a pending command buffer: wait for its execution to complete first" (run a12).
the wait for 2(k - 1) + 2 before `MarkComplete` | the mark says the work has run, so something must have said so first. Measured: without the wait, the app passes here (run a06): your framework's wait for each frame's fence came first. Checked only by reading it.
`Cleanup` safe without a timeline | `Cleanup` runs after a failure too ([Lesson 37](lesson:37), `Framework/App.hpp`), when `Setup` may have stopped before the timeline was made.

@checks

@hint
`WaitFor` returns a `Result<void>`; `Value` a `Result<uint64_t>`. `Cleanup` is `virtual` in `App`, with a default that
returns `Ok()`.

@pseudo
FinishLastFrame(k):
    if k == 0: return Ok()
    timeline_.WaitFor(SkyDrawn(k - 1))   (on failure: return it)
    cloudsCb_.MarkComplete(); skyCb_.MarkComplete(); return Ok()
ExecuteIteration: steps "last frame", "clouds", "sky", "target"
Cleanup:
    if no timeline_: return Ok()
    value = timeline_.Value()   (on failure: return its error)
    log "the timeline ends at " value; return Ok()

@mine

@seen

## Step 12 · App B: the app, its device, and the night {quick}

@job
The three C++ files of App B, in a first form that runs: `main.cpp`, `Relay.hpp` and `Relay.cpp`. The class
`Apps::Relay` makes the device in `Setup`: one that draws, dispatches compute work, has timeline semaphores, has a
compute queue of its own where the GPU has a family for one, and draws lines wider than one pixel. Each frame, in one named step, `"target"`, it clears the target to the night, `0B1026`, and
leaves it in `FinalLayout()`. Failures come back as in Step 7.

@idea
1. **App A's first step, again.** The class, `main`, `Setup` of named steps, a frame of named steps, the target cleared
   and left in `FinalLayout()`: Step 7's stations 1, 4 and 5; and `AsyncCompute()`, its station 3.
2. **Two features.** Timeline semaphores, as App A's (Step 7). And `wideLines`: the trails are drawn as lines 3 pixels
   wide, and if "the wideLines feature is not enabled, and no element of the pDynamicStates member of pDynamicState is
   VK_DYNAMIC_STATE_LINE_WIDTH, the lineWidth member of pRasterizationState must be 1.0"
   (`VUID-VkGraphicsPipelineCreateInfo-pDynamicStates-00749`; `SetLineWidth` in `Pipelines/GraphicsPipelineBuilder.hpp`
   says so too). It is a member of `VkPhysicalDeviceFeatures`, which `Require` takes as well.

@plan
1. `main.cpp`, `Relay.hpp` and `Relay.cpp` as Step 7's, with the class `Relay`, the name `"Relay"`, and its brief.
2. `Setup`'s `"device"`: `GraphicsOperations()`, `ComputeOperations()`, `AsyncCompute()`, `Require` of the
   `timelineSemaphore` member of `VkPhysicalDeviceTimelineSemaphoreFeatures`, and `Require` of the `wideLines` member of
   `VkPhysicalDeviceFeatures`.
3. In the unnamed namespace, the night, `0x0B1026u`.
4. `ExecuteIteration` and `SubmitTarget` as Step 7's, the clear colour the night.

@rules
the device with the `timelineSemaphore` and `wideLines` features, required | the relay's semaphore is a timeline (Step 13), and the trails are 3 pixels wide (Step 14). Measured: without `wideLines`, your framework's pipeline builder refuses before Vulkan sees it: "Setup failed at step 5 of 7, pipelines: Could not build the pipeline", "a line width of 3 needs the wideLines feature" (run b35).
the device asks for `AsyncCompute()` | as App A's (Step 7): without it the device has one queue on every GPU, and the baton never changes family. Its absence passes here (App A's run a18). Checked here only by reading it.
the target cleared to `0B1026` | "The canvas is cleared to the night" reads it at (5, 5); until Step 17 the target is cleared, and that check already passes.

@checks

@hint
Step 7, with `Relay` for `Clouds`. `AsyncCompute()` and `Require` chain: `.Require(&VkPhysicalDeviceTimelineSemaphoreFeatures::timelineSemaphore)`
then `.Require(&VkPhysicalDeviceFeatures::wideLines)`.

@pseudo
as Step 7, with:
    Relay(): App("Relay", "One buffer handed between a compute ...")
    features: Graphics, Compute, AsyncCompute(),
              Require(timelineSemaphore),
              Require(&VkPhysicalDeviceFeatures::wideLines)
    the clear colour FromHex(0x0B1026)

@mine

@seen All four stages before the picture pass; at stage 5, the canvas's check alone: the target is cleared to the
night, and nothing is drawn yet.

## Step 13 · Two sides, and the baton {think}

@job
`Setup` gains `"sides"` and `"baton"`. `"sides"`: a queue pointer for each side (the compute side's the device's
compute queue, the graphics side's its graphics queue), a command pool of each queue's family,
six primary command buffers from each (one a lap), and one timeline semaphore from 0; a log line names each side's
family. `"baton"`: the buffer, 24576 bytes, device local, storage and vertex usage, `EXCLUSIVE`; then, once, on the
graphics queue, a release of the whole baton from the graphics side's family to the compute side's, so that the first
lap's acquire has a release to match. A failure comes back as its error and stops `Setup`.

@idea
1. **The sides, as in App A.** The compute side on `Device().ComputeQueue()`, the graphics side on
   `Device().GraphicsQueue()`: two queues of families 1 and 0 on your GPU, one queue here (Step 8). A pool for each
   queue's family. These pools need not be resettable: App B records its command buffers once, in `Setup`, and
   submits them every frame.
2. **The baton belongs to one family at a time.** Made `EXCLUSIVE` (no `AddQueueFamily`), it is handed over by a
   release on the side that has it and an acquire on the side that takes it (Step 4). Each is a buffer barrier whose
   `srcQueueFamilyIndex` and `dstQueueFamilyIndex` are the giving and the taking families. On this GPU both are 0, and
   the pair transfers nothing; on your GPU they are 1 and 0 (family 0 is its only family that draws), and the same
   code transfers the baton. That was not run here.
3. **The baton's [[layout]].** Four parts, each a whole number of 16 bytes: the trail's 512 positions (`vec2`, bytes 0 to
   4095), the echo's (4096 to 8191), the trail's 512 colours (`vec4`, 8192 to 16383), the echo's (16384 to 24575).
   The positions of both curves are in a row, so one vertex binding reads 1024 of them; and each part will be a
   descriptor of its own (Step 14).
4. **A release before the first lap.** Every frame will end with the graphics side giving the baton back to the
   compute side (Step 16), and every lap's compute leg will start by acquiring it from the graphics side. The very
   first acquire needs a release too: "The buffer range ... specified in an acquire operation must match exactly that
   of a previous release operation" (the specification). `ImmediateSubmit` ([Lesson 15](lesson:15#step-16), Step 16)
   records one such release in `Setup`, on the graphics queue, and waits for it.

@plan
1. `Relay.hpp`: as App A's, a const queue pointer a side, two optional `CommandPool`, two vectors of
   `VkCommandBuffer` (the legs), an optional `TimelineSemaphore`, an optional `Resources::Buffer`; the private
   `MakeSides` and `MakeBaton`.
2. In the unnamed namespace: `kLaps`, `6u`; `kPoints`, `512u`; the four parts' sizes and offsets (idea 3) and the
   baton's size; a function that fills a `VkBufferMemoryBarrier2` (the bytes from an offset for a size, the two stages,
   the two accesses, the two families); one that puts one in a `VkDependencyInfo`; one that records it with
   `vkCmdPipelineBarrier2`.
3. `MakeSides`: the compute side's pointer the address of the device's `ComputeQueue()`, the graphics side's of its
   `GraphicsQueue()`; log each side's `FamilyIndex()` in the README's words; each
   pool with `CommandPoolBuilder` of its side's family, named; `AllocatePrimary()` of `kLaps` from each, moved into its
   vector; the timeline from `0u`.
4. `MakeBaton`: a `BufferBuilder` of the baton's size, `VK_BUFFER_USAGE_STORAGE_BUFFER_BIT` and
   `VK_BUFFER_USAGE_VERTEX_BUFFER_BIT`, named `"baton"`, built into the member; on failure return it.
5. Then return `ImmediateSubmit()` of the device and `SetupPool()`, recording one barrier on the whole baton (`0u`,
   `VK_WHOLE_SIZE`): stages `VK_PIPELINE_STAGE_2_NONE` and accesses `VK_ACCESS_2_NONE` on both sides, from the graphics
   side's family to the compute side's.
6. `Setup`: the steps `"sides"` and `"baton"`.

@rules
the baton `EXCLUSIVE`: no `AddQueueFamily` | App B's way of sharing is the hand-over. Measured: made for both sides' families, which here are one, the app aborts at stage 4, exit code 134: "Assertion failed: unique queue family — queue family 0 named twice" (run b08).
the release before the first lap | the first acquire's matching release. Measured: without it, the app passes here (run b07): equal families transfer nothing. Checked only by reading it.
each part's offset a multiple of 256 | each is bound as a storage buffer at its offset (Step 14), which must be a multiple of the device's `minStorageBufferOffsetAlignment`, at most 256 on any device (the specification's table of required limits). The README's offsets, 0, 4096, 8192 and 16384, are.
the compute side on `Device().ComputeQueue()` | as App A's (Step 8). Measured: the graphics queue in its place passes here (run b15), where the two are one queue; on your GPU nothing would be transferred and nothing would overlap. Checked here only by reading it.
six command buffers a side, from pools of each side's family | one a lap, recorded once (Step 15); VUID-vkQueueSubmit2-commandBuffer-03878, as in App A.

@checks

@hint
`AllocatePrimary(count)` returns a `Result<std::vector<VkCommandBuffer>>`: `MoveInto` the vector. `ImmediateSubmit` is
in `Commands/Command.hpp`; its last argument is a function that records into the command buffer it is given. The
families: `graphicsQueue_->FamilyIndex()` and `computeQueue_->FamilyIndex()`.

@pseudo
MakeSides:
    computeQueue_ = &Device().ComputeQueue()
    graphicsQueue_ = &Device().GraphicsQueue(); log families
    each pool: CommandPoolBuilder().SetQueueFamily(its family) ... Build
    computeLegs_ = computePool_.AllocatePrimary(6)
    graphicsLegs_ = graphicsPool_.AllocatePrimary(6)
    timeline_ = TimelineSemaphore::Create(Device(), 0)
MakeBaton:
    baton_ = BufferBuilder 24576 bytes, STORAGE_BUFFER | VERTEX_BUFFER
    ImmediateSubmit(Device(), SetupPool(), record:
        barrier on baton 0..WHOLE: NONE/none -> NONE/none,
                family graphics -> family compute)

@mine

@seen As at Step 12: the baton is made and released once, and nothing uses it yet. The app's log now has the line of
the two sides' families; on the course's GPU, from the finished app's run (`renders/window.out`): "the compute side:
queue family 0; the graphics side: queue family 0".

## Step 14 · The canvas, the set, and four pipelines {think}

@job
`Setup` gains `"canvas"` and `"pipelines"`, and the three shaders arrive. The canvas: an image of the target's size,
`R8G8B8A8_UNORM`, colour attachment and transfer source. The set: four storage buffers for the compute stage, binding n
the baton's part n, each its exact bytes. Three compute pipelines from one file, `relay.comp`, each compiled with one
define (`TRACE`, `ECHO`, `TINT`) and a push range of two `uint`; one graphics pipeline from `trail.vert` and
`trail.frag`, drawing line strips 3 pixels wide from two vertex bindings into an `R8G8B8A8_UNORM` attachment. Nothing
runs them yet.

@idea
1. **One pipeline for each kind of work.** The validation layer, with your framework's setting, decides what a
   dispatch touches from its shader and its descriptors: what the shader does to each resource, by a static reading of
   it ([Lesson 68](lesson:68#step-4), Step 4, which keeps one pipeline for each kind of work for that reason), over
   every byte a declared storage buffer's descriptor covers (measured here, run b09, Step 5). One shader
   that traces, echoes and tints by a push constant would count as writing everything in every dispatch, and the
   layer would see the echo overwrite the trace: that is what Lesson 68's Step 4 measured for one shader on an image,
   and it was not run with this app. So `relay.comp` is compiled three times, and each define declares only
   the parts its pass uses: `TRACE` writes the trail's positions; `ECHO` writes the echo's positions and colours;
   `TINT` reads the trail's positions and writes its colours. `TINT` also declares the positions `readonly` and the
   colours `writeonly`. That is the course's habit, for the reader and for the compiler, which refuses a store to
   what is only read. It is not for the layer, which reads the shader's instructions (Lesson 68, Step 4), and
   nothing checks it: checked only by reading it.
2. **A descriptor per part.** For the same reason each binding is one part of the baton, at its offset and size: a
   descriptor over the whole baton would make every dispatch touch all of it.
3. **The trail, as vertices.** The graphics side reads the baton itself, as two vertex bindings of the one buffer:
   positions at binding 0 (stride 8), colours at binding 1 (stride 16), each from its part's start. A line strip
   joins each point to the next: 511 segments a curve.
4. **The curves.** A rosette of six loops, `Curve(t, size, turn)`: three quarters of a circle's turn plus a quarter of
   seven turns, so the point loops back six times a revolution; lap j's size is lap 0's less 13 % of lap 0's for
   each lap, 0.42 times (1 - 0.13 j), so the six laps are
   six rings. The echo is the same rosette turned by a twelfth of a turn, dim. The tint makes each point brighter where
   the curve [[moves]] fast: the distance between its neighbours, which the trace wrote.

@plan
1. `Relay.hpp`: optional members for the canvas, the set's [[layout]], the allocator, the four pipelines (`trace_`,
   `echo_`, `tint_`, `trail_`), and the `VkDescriptorSet`; the private `MakeCanvas` and `MakePipelines`.
2. `MakeCanvas`: an `ImageBuilder` of `TargetWidth()` by `TargetHeight()`, `VK_FORMAT_R8G8B8A8_UNORM`, colour
   attachment and transfer source usage, named `"canvas"`.
3. `MakePipelines`: a set layout of four bindings, 0 to 3, each `VK_DESCRIPTOR_TYPE_STORAGE_BUFFER`, compute stage; an
   allocator of one set and four storage buffers; the set; a `DescriptorWriter` writing binding n as the baton at its
   part's offset, for its part's size.
4. For each of `"TRACE"`, `"ECHO"`, `"TINT"`: a `ComputePipelineBuilder` with `ShaderPath()` of `"Shaders/relay.comp"`
   and one define, that name with the value `"1"`; the set's [[layout]]; a push range of 8 bytes for the compute stage;
   built into its member; on failure return it.
5. A `GraphicsPipelineBuilder` with `trail.vert` and `trail.frag`; vertex binding 0 of stride 8 with attribute 0,
   `VK_FORMAT_R32G32_SFLOAT` at 0; binding 1 of stride 16 with attribute 1, `VK_FORMAT_R32G32B32A32_SFLOAT` at 0;
   `VK_PRIMITIVE_TOPOLOGY_LINE_STRIP`; line width `3.f`; one colour attachment of `VK_FORMAT_R8G8B8A8_UNORM`.
6. `Setup`: the steps `"canvas"` and `"pipelines"`. The three shaders, as the README gives them.

@rules
each pass declares only the parts it uses, and each part is a descriptor of its exact bytes | the layer counts a dispatch's accesses from its shader and descriptors ([Lesson 68](lesson:68#step-4), Step 4). Measured: each descriptor from its part's offset to the end of the baton, stage 4 stops on `WRITE_AFTER_WRITE` and `READ_AFTER_WRITE` hazards at the compute legs' dispatches, though each shader touches only its own part (run b09).
the vertex bindings at bytes 0 and 8192, strides 8 and 16 | "The first lap's trail is drawn from the baton" reads its colour through binding 1. Measured: binding 1 at the echo's colours, it fails (run b34).
line width 3, with `wideLines` | the README's width. Measured: without the feature, `Setup` stops (run b35). Width 1 was not measured: no run draws at it.

@checks

@hint
`SetShader(path, defines)` takes a list of `Shaders::ShaderDefine`, each a name and a value: `{{"TRACE", "1"}}`. A
loop over three pairs of a define's name and a pointer to its member keeps the three builds one piece of code.
`AddVertexBinding(binding, stride)` and `AddVertexAttribute(location, binding, format, offset)`.

@pseudo
MakeCanvas: ImageBuilder target size, R8G8B8A8_UNORM, COLOR | TRANSFER_SRC
MakePipelines:
    layout: bindings 0..3 STORAGE_BUFFER, COMPUTE; allocator; set_
    write 0: baton @ 0, 4096       write 1: baton @ 4096, 4096
    write 2: baton @ 8192, 8192    write 3: baton @ 16384, 8192
    for (define, member) in (TRACE, trace_), (ECHO, echo_), (TINT, tint_):
        ComputePipelineBuilder relay.comp {define = "1"}, layout,
            push 8 bytes COMPUTE -> member
    trail_ = GraphicsPipelineBuilder trail.vert, trail.frag
        binding 0 stride 8: location 0 R32G32_SFLOAT
        binding 1 stride 16: location 1 R32G32B32A32_SFLOAT
        LINE_STRIP, line width 3, colour R8G8B8A8_UNORM

@mine

@seen As at Step 12: the pipelines are built, and nothing runs them yet.

## Step 15 · The compute leg: an event around the echo {think}

@job
`Setup` gains `"event"` and `"laps"`. `"event"` checks the compute leg's event commands as data with `CheckEventSteps`
and, if there is nothing to say, makes the event. `"laps"` records each lap's compute leg, once: acquire the baton from
the graphics side; the trace; the event set, with a barrier on the trail's positions; the echo; the event's wait with
the same barrier; the tint; the event's reset, and a barrier after it; release the baton to the graphics side. Each
leg is begun without
`ONE_TIME_SUBMIT`, through a `Commands::CommandBuffer`. Still nothing submits it.

@idea
1. **A barrier with work between its halves.** The tint reads the positions the trace wrote, other invocations'
   among them: a barrier must stand between them. The echo, between them, touches neither part the barrier guards, so
   it need not wait: an event splits the barrier, its set after the trace and its wait before the tint, and the echo
   runs between ([Lesson 69](lesson:69#step-1), Step 1). The barrier is on the trail's positions only, bytes 0 to
   4095 ([Lesson 68](lesson:68#step-5), Step 5: a buffer barrier names its bytes), from the trace's storage write to
   the tint's storage read, both at `COMPUTE_SHADER`.
2. **The wait's info is the set's.** "that command's dependencyInfo parameter must be exactly equal to the ith element
   of pDependencyInfos" ([Lesson 69](lesson:69#step-1), Step 1): one `VkDependencyInfo`, given to both.
3. **Reset at the end.** The legs are submitted lap after lap, every frame, and the six compute legs share the one
   event. An event left set is found set by the next leg's wait (lap j + 1's, or the next frame's lap 0), which then waits for nothing ([Lesson 69](lesson:69#step-5), Step 5). So the leg resets it, after the tint, at
   `COMPUTE_SHADER`, the stage of the work after the wait.
4. **The reset before the next set.** A reset does not order itself before a later set: "There is no direct ordering
   guarantee between vkCmdSetEvent2 and vkCmdResetEvent2 [...] Another execution dependency (e.g. a pipeline barrier
   or semaphore with VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT) is needed" (the specification's note under `vkCmdWaitEvents2`,
   which names `vkCmdSetEvent2`).
   The semaphores between the legs are one: each wait and signal is at `ALL_COMMANDS` (Step 17). But the layer
   1.4.357 counts a semaphore for an event only when it is signalled and waited on the same queue. Here there is one
   queue, and it counts them. On your AMD RX 9070 XT the legs run on two queues, and before this barrier your run
   stopped in frame 0, at `"laps"`: "vkCmdSetEvent2(): VkEvent 0x210000000021 is set after vkCmdResetEvent2 without an
   intervening execution dependency". So the leg adds a dependency the layer does see, on the compute queue itself:
   after the reset, `RecordMemoryBarrier` ([Lesson 26](lesson:26#step-25), Step 25) from `ALL_COMMANDS`, the note's example,
   to `COMPUTE_SHADER`, the stage of the next leg's work before its set. No access on either side: the event
   guards no memory of its own, so there is nothing to make visible.
5. **Checked as data first.** `CheckEventSteps` ([Lesson 69](lesson:69#step-10), Step 10) takes the order of event
   commands, set, wait, reset, and `resubmitted` true, and says what is wrong with it, or nothing. Lesson 69 measured
   that the layer does not report a missing reset: this check does.
6. **The hand-over's two halves.** The leg starts by acquiring the whole baton from the graphics family (source half
   `NONE`: an acquire's is ignored) for the compute shader's reads and writes, and ends by releasing it to the
   graphics family (destination half `NONE`, ignored likewise) from the shader's writes.
7. **Not one-time.** A command buffer begun with `ONE_TIME_SUBMIT` is invalid once it has run
   ([Lesson 59](lesson:59#step-4), Step 4); these run every frame, so `Begin` is given no usage flags.

@figure leg

@plan
1. `Relay.hpp`: an optional `Sync::Event`; the private `MakeEvent`, `RecordLaps`, and `RecordComputeLeg`, const,
   taking a command buffer and the lap.
2. In the unnamed namespace: the group's size, `64u`; a struct of two `uint32_t`, the lap and the laps; a function
   `Recorded` that wraps a handle in a `Commands::CommandBuffer`, calls `Begin()` with `0u`, the given function with
   the handle, and returns `End()` (or the refusal).
3. `MakeEvent`: three `Sync::EventStep`, `Set`, `Wait` and `Reset`, each of event 0 and info 0; give them to
   `CheckEventSteps` with `true`; if it says anything, return `Failed()` with `ErrorCode::InvalidArgument`,
   `"the compute leg's events: "` and its first message. Otherwise `Event::Create()` of the device, into the member.
4. `RecordLaps`: for each lap, `Recorded()` of the lap's compute leg with a function that calls `RecordComputeLeg`;
   on failure return it.
5. `RecordComputeLeg`: the acquire, a barrier on the whole baton from `VK_PIPELINE_STAGE_2_NONE`, no access, to
   `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT`, storage read and write, from the graphics side's family to the compute
   side's.
6. Bind the set at the compute bind point with the trace pipeline's `Layout()`; push the lap and `kLaps` (the three
   pipelines share the [[layout]], so once for all three); bind `trace_`; dispatch 8 groups.
7. The barrier on the trail's positions (bytes 0, for 4096) from `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT`,
   `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT` to the same stage, `VK_ACCESS_2_SHADER_STORAGE_READ_BIT`, families
   `VK_QUEUE_FAMILY_IGNORED`; its `VkDependencyInfo`; `RecordSetEvent()` with it.
8. Bind `echo_`, dispatch. `RecordWaitEvent()` with the same info; bind `tint_`, dispatch; `RecordResetEvent()` at
   `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT`; then `RecordMemoryBarrier()` from `VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT`,
   `VK_ACCESS_2_NONE`, to `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT`, `VK_ACCESS_2_NONE`.
9. The release: the whole baton from `VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT`, `VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT`
   to `VK_PIPELINE_STAGE_2_NONE`, no access, from the compute side's family to the graphics side's.
10. `Setup`: the steps `"event"` and `"laps"`.

@rules
the set after the trace, the wait before the tint, the same info for both | measured: the set before the trace (run b14), the tint before the wait (run b13): stage 4 stops on `READ_AFTER_WRITE` at the tint's dispatch. The wait given another info, `FRAGMENT_SHADER` as its second stage: the same hazard, VUID-vkCmdWaitEvents2-pEvents-10788, and after each hazard "vkCmdResetEvent2(): does not create an execution dependency with the previous vkCmdWaitEvents2" (run b10). That last report is the rule Lesson 69, Step 5 quotes, VUID-vkCmdResetEvent2-event-03832 (the kept lines do not print its number): once the wait's second stage is `FRAGMENT_SHADER`, a reset at `COMPUTE_SHADER` is no longer ordered after the wait. It is why the reset's stage is the wait's second stage.
the barrier on the trail's positions, to `SHADER_STORAGE_READ` | measured: on the echo's positions instead (run b22), or to `UNIFORM_READ` (run b23), stage 4 stops on the same `READ_AFTER_WRITE`.
the reset, recorded, and in the steps `CheckEventSteps` is given | measured: missing from both, `Setup` stops at stage 4 on "the compute leg's events: event 0 is still set at the end: the next submission's wait finds it set, and waits for nothing" (run b11). Missing from the recording only, the app passes here (run b12), as Lesson 69 measured: checked only by reading it.
after the reset, a barrier from `ALL_COMMANDS` to `COMPUTE_SHADER`, no access | the specification's note: there is no direct ordering between a set and a reset, and another execution dependency, such as a barrier from `ALL_COMMANDS`, is needed. Measured without it: the app passes here (run b37), because on one queue the layer counts the semaphores between the legs. Your AMD run, on two queues, stopped frame 0 at `"laps"` on "is set after vkCmdResetEvent2 without an intervening execution dependency", then "is reset after vkCmdSetEvent2 without an intervening execution dependency". `renders/resetrace.c` makes that case here: two submissions of set, wait, reset on one queue with nothing between them, the second as the compute queue sees the next leg. Without the barrier the layer prints those two reports; with it, none (`renders/resetrace.out`). The two-queue run itself is not made here.
the acquire before the trace and the release after the tint, naming the two families | the hand-over's halves (Step 4). Measured: without the acquire (run b05) or the release (run b06) the app passes here: equal families transfer nothing. Checked only by reading it.
begun without `ONE_TIME_SUBMIT` | each leg is submitted every frame (Step 17), and a command buffer begun with the flag is invalid once it has run ([Lesson 59](lesson:59#step-4), Step 4), while a submitted one "must be in the pending or executable state" (`VUID-vkQueueSubmit2-commandBuffer-03874`). No run here begins a leg with the flag: checked only by reading it.

@checks

@hint
`Sync::RecordSetEvent`, `RecordWaitEvent` and `RecordResetEvent` are in `Sync/Events.hpp`, with `Event::Create`,
`EventStep` and `CheckEventSteps`; `Sync::RecordMemoryBarrier` is in `Sync/Sync.hpp`. The three pipelines were built with the same set layout and push range, so binding
the set and pushing the constants once, with any one's `Layout()`, serves all three dispatches.

@pseudo
MakeEvent:
    steps = {Set 0 0, Wait 0 0, Reset 0 0}
    problems = CheckEventSteps(steps, true)
    if problems: return InvalidArgument("the compute leg's events: " + p)
    return Event::Create(Device()).MoveInto(traced_)
RecordLaps: for lap: Recorded(computeLegs_[lap], RecordComputeLeg(cb, lap))
RecordComputeLeg(cb, lap):
    acquire: baton, NONE/none -> COMPUTE/STORAGE_READ|WRITE, gfx -> compute
    bind set_ (COMPUTE, trace_.Layout()); push {lap, 6}
    bind trace_; dispatch 8
    written = barrier bytes 0..4096: COMPUTE/STORAGE_WRITE -> COMPUTE/READ
    info = Dependency(written); RecordSetEvent(cb, traced_, info)
    bind echo_; dispatch 8
    RecordWaitEvent(cb, traced_, info); bind tint_; dispatch 8
    RecordResetEvent(cb, traced_, COMPUTE_SHADER)
    RecordMemoryBarrier(cb, ALL_COMMANDS, NONE, COMPUTE_SHADER, NONE)
    release: baton, COMPUTE/STORAGE_WRITE -> NONE/none, compute -> gfx

@mine

@seen As at Step 12: the compute legs are recorded, and nothing submits them yet.

## Step 16 · The graphics leg: the trail on the canvas {think}

@job
`"laps"` records each lap's graphics leg too: acquire the baton from the compute side, for the vertex input; on lap 0
only, the canvas from nothing to a colour attachment; render the canvas (lap 0 clears it to the night, the others load
it); draw the trail and its echo from the baton; release the baton to the compute side. Still nothing submits it.

@idea
1. **The acquire for the vertex input.** A draw reads its vertex buffers before any shader, at
   `VERTEX_ATTRIBUTE_INPUT`, with `VERTEX_ATTRIBUTE_READ` ([Lesson 68](lesson:68#step-5), Step 5). The acquire makes
   the baton visible there.
2. **The canvas, kept between laps.** Each lap draws over the laps before it, so only lap 0 starts from `UNDEFINED`
   and clears; the others load. Lap j's draws are ordered after lap j - 1's by the semaphores between the legs
   (Step 17), every one at `ALL_COMMANDS`, so the canvas needs no barrier of its own between laps.
3. **Two draws from one binding.** The positions are in a row, trail then echo: a draw of 512 vertices from vertex 0
   is the trail, from vertex 512 the echo, and binding 1's colours follow the same numbering.
4. **The release of a read.** The graphics side only read the baton: its release's source half is
   `VERTEX_ATTRIBUTE_INPUT` and no access ("a read leaves nothing to make available",
   [Lesson 68](lesson:68#step-5), Step 5); the compute side's next acquire takes it back.

@plan
1. `Relay.hpp`: the private `RecordGraphicsLeg`, const, taking a command buffer and the lap.
2. In the unnamed namespace, App A's image-barrier helper (Step 9), and its recorder as an overload beside the
   buffer barrier's recorder.
3. `RecordLaps`: after each compute leg, `Recorded()` of the lap's graphics leg with `RecordGraphicsLeg`.
4. `RecordGraphicsLeg`: the acquire, the whole baton from `VK_PIPELINE_STAGE_2_NONE`, no access, to
   `VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT`, `VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT`, from the compute side's
   family to the graphics side's.
5. Lap 0 only: the canvas from nothing to `VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT`,
   `VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT`, `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`.
6. `vkCmdBeginRendering` of the canvas's `View()` in `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL`: lap 0
   `VK_ATTACHMENT_LOAD_OP_CLEAR` to the night, the others `VK_ATTACHMENT_LOAD_OP_LOAD`; store.
7. Bind `trail_`, the viewport and scissor of the target's size; `vkCmdBindVertexBuffers` of the baton twice, at
   offsets 0 and 8192; `vkCmdDraw()` of `kPoints` from vertex 0, and of `kPoints` from vertex `kPoints`;
   `vkCmdEndRendering`.
8. The release: the whole baton from `VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT`, no access, to
   `VK_PIPELINE_STAGE_2_NONE`, no access, from the graphics side's family to the compute side's.

@rules
lap 0 clears the canvas to the night, the others load it | "The canvas is cleared to the night" reads it. Measured: lap 0's clear value left zero, the canvas is black and the check fails (run b36). Lap 0 loading too, stage 4 stops first, on `READ_AFTER_WRITE`: the load reads what the change of layout wrote, and lap 0's barrier made it visible to writes alone. In the layer's words: "The current synchronization allows VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT accesses at VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, but to prevent this hazard, it must allow VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT accesses at VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT" (run b33; `renders/layerwords.out`).
two draws, the trail from vertex 0 and the echo from vertex 512 | "Each lap has its echo" reads the echo. Measured: one draw a lap, it fails (run b31).
the acquire for `VERTEX_ATTRIBUTE_INPUT`, `VERTEX_ATTRIBUTE_READ`; the release from `VERTEX_ATTRIBUTE_INPUT` | where and how a draw reads its vertex buffers. On this GPU the pair transfers nothing and the semaphores order everything (Step 17): checked only by reading it.

@checks

@hint
The rendering is App A's sky's (Step 10) with a clear value on lap 0: `Colour::FromHex(kNight).AsClearColor()`.
`vkCmdBindVertexBuffers(cb, 0, 2, buffers, offsets)`: two arrays of two, the baton in both.

@pseudo
RecordLaps: for lap: Recorded(computeLegs_[lap], ...)
                    Recorded(graphicsLegs_[lap], RecordGraphicsLeg(cb, lap))
RecordGraphicsLeg(cb, lap):
    acquire: baton, NONE/none -> VERTEX_INPUT/VERTEX_READ, compute -> gfx
    if lap == 0: canvas NONE/none/UNDEFINED -> COLOR_OUT/WRITE/COLOR_OPT
    BeginRendering(canvas_.View(), lap == 0 ? CLEAR night : LOAD, STORE)
    bind trail_; viewport, scissor
    vkCmdBindVertexBuffers(cb, 0, 2, {baton, baton}, {0, 8192})
    draw 512 from 0 (the trail); draw 512 from 512 (the echo)
    EndRendering
    release: baton, VERTEX_INPUT/none -> NONE/none, gfx -> compute

@mine

@seen As at Step 12: both legs of every lap are recorded, and nothing submits them yet.

## Step 17 · The relay {think}

@job
Each frame gains `"laps"`, before `"target"`: for each lap, the compute leg submitted to the compute side's queue,
waiting for the graphics leg before it and signalling Traced (Traced and Drawn are two values of the timeline,
idea 1); then the graphics leg submitted to the graphics side's
queue, waiting for Traced and signalling Drawn; every wait and signal at `ALL_COMMANDS`. `"target"` now blits the
canvas onto the target. Result: the mandala, every check passing.

@idea
1. **Two values a lap.** In frame k, lap j's compute leg signals Traced = 12k + 2j + 1 and its graphics leg Drawn =
   12k + 2j + 2: each above every value before, as a timeline's must be (App A's run a07 measured one that was not).
2. **Each hand-over waits for the one before.** The graphics leg waits for Traced: the compute leg's release, and its
   writes, come first. The compute leg waits for the graphics leg before it, Drawn of lap j - 1 (or of the last lap of
   the frame before, or 0 in frame 0): the compute side writes the baton again only after the graphics side has read
   it, Step 3's write after a read, here inside one frame. Nothing else orders that write after that read, on one
   queue or two: the graphics leg's own wait is for Traced, signalled before its draw read the baton (Step 3's case
   8), and its release and the next acquire meet with halves of `NONE`. Without the wait it is a race; the layer does
   not see it (Step 3: a write after a read in an earlier submission), and lavapipe runs the submissions one after
   another, so here it passes.
3. **At `ALL_COMMANDS`.** A release and an acquire happen at no stage of their own (Step 4), so the signal after a
   release and the wait before an acquire name every stage.
4. **The canvas to the target.** As App A's sky (Step 10): the frame's own submission, after the last graphics leg on
   the same queue, with a barrier from the canvas's colour writes to the blit's read at `BLIT`.

@figure relay

@plan
1. `Relay.hpp`: the private `SubmitLaps`, taking the frame's index. In the unnamed namespace, `Traced` and `Drawn` of a
   frame and a lap.
2. `SubmitLaps`: for each lap, the value before it: for lap 0, 0 in frame 0, else `Drawn()` of the frame before and
   the last lap; for the others, `Drawn()` of this frame and the lap before.
3. A `SubmitBuilder`: a wait for the timeline at `VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT` for that value, the lap's
   compute leg, a signal at `VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT` to `Traced()`; `Submit()` to the compute side's
   queue; on failure return it.
4. A `SubmitBuilder`: a wait at `VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT` for `Traced()`, the lap's graphics leg, a signal
   at `VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT` to `Drawn()`; `Submit()` to the graphics side's queue; on failure return
   it.
5. `ExecuteIteration`: the step `"laps"` before `"target"`.
6. `SubmitTarget`, in place of the clear: the canvas from `VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT`,
   `VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT`, `VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL` to
   `VK_PIPELINE_STAGE_2_BLIT_BIT`, `VK_ACCESS_2_TRANSFER_READ_BIT`, `VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL`; the target
   from nothing to the blit's write; the blit; `FinalLayout()`, as App A's Step 10.

@rules
each graphics leg waits for Traced | measured: waiting for nothing, stage 4 stops on `READ_AFTER_WRITE`: "vkCmdDraw ... reads VkBuffer ...[baton], which was previously written by vkCmdDispatch" (run b01). The release and the acquire alone order nothing: on one family they are two barriers whose facing halves are `NONE`.
each compute leg waits for the graphics leg before it | the graphics side's read comes before the compute side's next write, and nothing else orders them: the graphics leg's wait is for Traced, signalled before its draw, and the release and acquire between meet with halves of `NONE`. Measured: waiting for nothing, the app passes here (run b02), though it is a race on one queue as on two: the layer does not see a write after a read in an earlier submission (Step 3), and lavapipe runs the submissions in order. Checked only by reading it.
every wait and signal at `ALL_COMMANDS` | the specification's note on ownership transfers (Step 4). Measured: the graphics leg's wait at `VERTEX_SHADER`, a stage after the vertex input that reads the baton, stops at stage 4 on `READ_AFTER_WRITE` (run b03); at `VERTEX_ATTRIBUTE_INPUT`, the stage that reads, it passes here (run b04), where no transfer happens. Checked only by reading it.
the barrier before the blit at `BLIT`, from the canvas's `COLOR_ATTACHMENT_WRITE` | measured: at `COPY`, stage 4 stops on `READ_AFTER_WRITE` at the blit (run b20); with no source access, on `WRITE_AFTER_WRITE` (run b21).
lap j's push of its own lap number | "The innermost ring is the sixth lap's". Measured: every lap pushing 0, it fails (run b32).
the tint's brightness from the speed | "The trail is dim where it loops". Measured: at full brightness everywhere, it fails (run b30).

@checks

@hint
The value before lap 0 of frame k is `Drawn(k - 1, kLaps - 1)`, and 0 in frame 0: a timeline at 0 has reached 0, so
that wait returns at once. The blit is App A's Step 10, with the canvas for the sky.

@pseudo
SubmitLaps(k): for lap in 0..5:
    before = lap > 0 ? Drawn(k, lap - 1) : (k > 0 ? Drawn(k - 1, 5) : 0)
    SubmitBuilder().AddWait(timeline, ALL_COMMANDS, before)
        .AddCommandBuffer(computeLegs_[lap])
        .AddSignal(timeline, ALL_COMMANDS, Traced(k, lap))
        .Submit(*computeQueue_)
    SubmitBuilder().AddWait(timeline, ALL_COMMANDS, Traced(k, lap))
        .AddCommandBuffer(graphicsLegs_[lap])
        .AddSignal(timeline, ALL_COMMANDS, Drawn(k, lap))
        .Submit(*graphicsQueue_)
SubmitTarget: as App A's: canvas -> BLIT/READ/SRC, target -> DST, blit

@mine

@seen

# Run it

## Step 18 · Run it {quick}

```
REM Linux: ./RunApps.sh 70
RunApps.bat 70
```

**Done when** both apps pass all five stages. `RunApps` was run here on Linux, with the course's GPU (lavapipe) and the
course's reference framework in place of yours (What you see now, at each step). This machine has not run it on Windows or on
a hardware GPU, and no window was opened: this machine has no display. Both finished apps ran on the framework's
`--headless_surface`, the window path on a surface with no screen, each capture checked against its spec
(`renders/window.sh`, whose first line names the validation layer it found, 1.4.357):

@terminal renders/window.out 1-16

Passing does not show what this GPU cannot run: a second queue, and a transfer of ownership between two families
(Step 4). What the layer could not see here is checked by reading it: App A's host wait (run a06) and its semaphore
in place of a barrier (a05), App B's compute legs' waits (b02), its recorded reset of the event (b12) and the barrier after it (b37), its acquires, releases and their `ALL_COMMANDS` (b04
to b07), and both apps' `AsyncCompute()` and `ComputeQueue()` (a18, a19, b15).

On your GPU, an AMD Radeon RX 9070 XT, the same apps run on two queues. What to expect there, worked out from the code
and from the families your GPU reports, and not run here: the device's log line ends `, compute queue family 1`; App
A's log names family 1 for the clouds, family 0 for the sky, and two queues; App B's names the compute side's family
1 and the graphics side's family 0. Every check should pass as it does here: the pictures do not depend on which
queue made them, and stage 4 is where a mistake of the two-queue path would show, if the layer sees it. If a run
there stops at stage 4 or draws something else, that is a finding: the reports here could not have shown it. One did:
before Step 15's barrier after the reset, App B stopped there at stage 4, in frame 0 at `"laps"`, on "vkCmdSetEvent2():
VkEvent 0x210000000021 is set after vkCmdResetEvent2 without an intervening execution dependency" (Step 15). With the
barrier, the two-queue path has not run. Run both there again: the course's reference apps, as
before, with `VerifyWindows.bat --references` and the folder of the maintainer references (its test 22, the run that
failed), and your own apps with `RunApps.bat 70`.

@box At work
Engines that use async compute choose what goes on the compute queue by what can overlap the graphics work, and pay
for it in semaphores and ownership transfers at each hand-over. The habit this lesson measures carries over whole:
every hand-over waits for a semaphore, named at the stage that reads (or at `ALL_COMMANDS`, where ownership [[moves]]),
and the next frame's writes wait for this frame's reads, or use another copy of what they write.
@end

# Where this shows up next

- [Lesson 71](lesson:71) puts a race in on purpose: each of its two apps has an option, `--mistake`, that leaves out
  one barrier, and what the layer reports is set beside what the picture shows.
- [Lesson 72](lesson:72#step-3), Step 3 names this lesson's Step 3 among what the layer does not see: the next
  frame's write that waits for nothing.
