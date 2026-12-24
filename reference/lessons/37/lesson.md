lesson: 37
title: Frame pacing and resource rings
emoji: 🔄
kind: Engine
time: about five hours, in three sittings: the warm-up, the reading and the ring (Steps 1 to 10, about an hour and a half); the framework's steps, state, instance, GPU, device and targets (Steps 11 to 16); its command line, log, frames, capture and whole run, and the tests (Steps 17 to 22). Each of those is a good place to stop.
shape: 4

# Warm-up

One fixit from Lesson 36, about ten minutes. A colleague's screenshot works and the picture is right, yet the
validation layer objects once: before you open a hint, say in which layout `EndFrame` expects the swapchain image.

@fixit 36a

# Before you start

@outcome
Why a renderer keeps several of everything a frame uses, and which ring each thing belongs to. Measured on the
course's GPU: one buffer of per-frame data shared by two frames in flight is read wrong by 15 frames of 16, with the
validation layer silent. A render target shared and [[moved]] the wrong way is reported; one kept per slot is clean.
Last, how long the CPU waits for its slot with one, two and three frames in flight. Then the framework every app from
Lesson 56 on runs on. An app writes three functions (`Setup`, `ExecuteIteration`, `Cleanup`), and FRG's Framework
module turns them into a whole program. It has a command line, a log file, a device, a target to draw into, the
frames, a picture of the frame asked for, and a summary of the run. Your FRG gains the 7 functions of `FrameRing`,
which maps a frame to its slot (Steps 8 to 10; 7 tests, no GPU). It also gains the Framework module (Steps 11 to 21;
20 tests, 14 need your GPU).

**Time:** about five hours, in three sittings:

- the warm-up, the reading and the ring (Steps 1 to 10);
- the framework's first six steps (11 to 16);
- its last five, and the tests (17 to 22).

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two frames at once {background}

**What it is for.** The CPU records a frame and the GPU draws it. If each waits while the other works, a frame costs
the two times added together.

**Where it sits.** Lesson 36's frame loop keeps two *frame slots*: two command buffers and two fences, used in turn. A
frame takes a slot, and before it touches that slot's things it waits on the slot's fence, which the last frame that
used the slot signals when the GPU has finished it.

**By numbers.** Six frames, one slot against two:

@figure overlap

With one slot, frame k + 1 cannot be recorded until frame k is drawn: its command buffer and fence are the ones frame
k is still using. With two, the CPU records frame k + 1 into the other slot while the GPU draws frame k. It waits only
for frame k − 1, the frame that last used the slot it is about to take. A frame whose work the CPU has submitted and
the GPU has not finished is *in flight*; with two slots, two frames can be.

The price: whatever a frame writes, or the GPU reads for it, must exist once per slot, or two frames in flight use it
at once. Steps 2 to 4 measure what that means.

## Step 2 · Per-frame data: once per slot {background}

**What it is for.** A frame has data of its own that the CPU writes for it: a camera matrix, the time, here just the
frame's number.

**Where it sits.** In memory the CPU writes through a mapping and the GPU reads (host-visible memory, Lesson 11). A
small program, `renders/measure37.cpp`, runs a frame loop with two slots and no swapchain, as a test or an offscreen
renderer runs one. Each frame waits on its slot's fence and writes its number into a buffer. Then it records some GPU
work (clears of a 1024 x 1024 image) and a copy of the number into its own result. It needs the reference engine,
which is not in your copy; its output is `renders/make.out`.

**By numbers.** Once with one shared buffer, once with a buffer per slot:

@terminal renders/make.out 10-15

@figure shared_data

With one buffer, {os|15|14} frames of 16 read the number of the frame after them: by the time the GPU ran frame k's copy, the
CPU had already written k + 1 over it. Frame 1's wait was on slot 1's fence, which says nothing about frame 0 in slot 0.
With a buffer per slot, frame k + 2 writes the buffer frame k read only after slot k mod 2's fence. Frame k signalled
that fence when it was done: every frame read its own number.

The same two runs, with synchronization validation on (Lesson 26):

@terminal renders/make.out 39-46

The race happened again, and the layer reported nothing: synchronization validation checks the GPU's accesses against
each other, and a write by the CPU through mapped memory is not one of them. So the rule is kept by construction:
anything the CPU writes for a frame is one per slot, picked by the slot number. (Which frame reads which number is a
matter of timing, so another run need not give the same ones. The layer is the one the loader finds here; `make.out`
shows it near the end, line 48: version 1.4.357.)

## Step 3 · A render target, shared or one per slot {background}

**What it is for.** Some images every frame draws into before its last one: a shadow map, an offscreen colour target.

**Where it sits.** The GPU uses such an image and the CPU does not, so synchronization validation can see it. The same
loop, eight frames, two slots; each frame moves the target to `COLOR_ATTACHMENT_OPTIMAL` with a barrier, then clears it
in one rendering. Three ways; a run stops at the first submit that fails:

@terminal renders/make.out 16-25

@figure target

Shared and [[moved]] from `UNDEFINED` each frame: the second frame's barrier writes the image (a layout change is a
write). Meanwhile the first frame's rendering may still be storing its colour, a write after a write.
`TransitionImage`'s row for `UNDEFINED` names no stage to wait for (Lesson 26, Step 3), so nothing orders the two. The
layer reported it during the submit, so the submit returned `ValidationFailed`. Shared and [[moved]] from the layout
it is really in, the barrier's source half is the last drawing, so the second frame waits for the first: clean. One
target per slot, from `UNDEFINED` each frame, is clean too: frame 2 reuses frame 0's target only after slot 0's fence,
and the layer counts that wait as ordering them. Lesson 36's depth image is the first way made safe: shared, from
`UNDEFINED`, with the source half set by hand to the last frame's depth writes (Lesson 36, Step 6).

## Step 4 · How long the CPU waits {background}

**What it is for.** Fences make each slot safe. The question left is how many slots to have.

**Where it sits.** The course's GPU, lavapipe, is a program that runs on the CPU's own hardware threads:

@terminal renders/make.out 26-26

So the CPU's work and the GPU's are never fully independent here, and every time below varies from run to run.

**By numbers.** The same loop, with no validation. Each frame's CPU work is a busy loop of 8 ms, and its GPU work 12
clears; three runs of 30 frames each, with 1, 2 and 3 slots:

@terminal renders/make.out 27-32

The mean wait counts every frame but the first in its slot. One slot: the CPU waited about {os|3 ms|0.7 ms} a frame for the frame
before it to be drawn, and a frame took about {os|11 ms|9 ms}, the CPU's work and the GPU's one after the other. Two slots: no
wait, and about 8 ms a frame, the CPU's 8 ms alone, because the GPU draws while the CPU works. Three slots: no faster;
the CPU was already the only thing a frame waited for. Then 2 ms of CPU work and 40 clears, {os|so the GPU is the
slower|more work
for the GPU and less for the CPU}:

@terminal renders/make.out 33-38

{os|Now the CPU waits with any number of slots, and no number of slots makes a frame much faster than the GPU's own work.|With one slot the CPU waited 1.5 ms a frame, and a frame took about 3.5 ms: this GPU does the 40 clears in less than the CPU's 2 ms, so the CPU is still the slower. A second slot took most of the wait away and a third all of it, down to 2.1 ms a frame. On Windows the clears took about 8 ms: the CPU waited with any number of slots, and no number made a frame much faster than the GPU's own work.}
What each slot more does is let the CPU run one frame further ahead, so what is shown is one frame older. That is why
two is the usual choice, and why the wait is worth recording (Step 10). With two slots, a mean wait near 0 says the
CPU is the slower and more slots would not help. A large one says the GPU is.

The framework of Steps 11 to 21 runs one frame in flight unless the app asks for more: the slower way, on purpose
(Step 19 says why).

@details Deeper: why there are no swapchain timings here, and what of the window path runs
A frame loop through a swapchain needs a surface, and {os|the runs|the timed runs} on this page make none. This machine's Vulkan offers
{os|the surface of a Windows window (Lesson 36's tests open one), and not `VK_EXT_headless_surface`|`VK_EXT_headless_surface`, which Lesson 36's tests use}. That extension's
surface belongs to no window and shows nothing; it is made to run the window path without a display:

@terminal renders/make.out 49-50

The framework's own window comes from GLFW, which `TestEngine.bat` leaves out. So does `RunApps.bat`, the script that
builds and runs the apps from Lesson 56 on, unless asked: `RunApps.bat NNx window`, where NNx is an app such as 56a
(Step 14). So no run on this page has a window{os|: each run of the window path here is a refusal, and the rest of it is
checked only by reading it.|. The window path itself
runs on the headless surface, in this lesson's test of it (Step 7).} With a window, the present can add its own wait; that is not measured here.
@end

## Step 5 · Two counts, two rings {background}

**What it is for.** A program keeps several of each per-frame thing. It must know when each copy is free again.

**Where it sits.** A frame slot and a swapchain image are two different rings, and rarely the same size: the slot count
is the program's choice, the image count the swapchain's (Lesson 36).

@figure rings

Everything kept per slot is free again when the slot's fence is signalled. The render-finished semaphore of Lesson 36
belongs to the images: it is free again only when its image comes back (Lesson 36, Step 4).

**By numbers.** The runs on this page have no swapchain (Step 4's box), so a short program works the mistake out frame
by frame, rather than the GPU. It has 2 slots, and 3 images assumed to come back in turn, 0, 1, 2, 0, ...; the
semaphore is kept per slot:

@terminal renders/make.out 1-9

From frame 2 on, every frame signals its slot's semaphore while the present that last waited on it is not known to
have finished. Frame 2 signals semaphore 0, last presented with image 0 at frame 0, and image 0 has not come back
since. Kept per image, frame 2 signals image 2's, which nothing has used yet, and frame 3 image 0's, after image 0 has
come back at frame 3's own acquire. This is a model: a real presentation engine chooses its own order.

## Step 6 · The first frames, and a counter that lasts {background}

**What it is for.** The ring must work from the first frame to the last of a long run.

**Where it sits.** At the start no slot has been used. With two slots, frames 0 and 1 have no earlier frame in their
slot. Lesson 36's slots make their fences signalled (`FenceDesc::signalled`, Lesson 15, Step 12), so the first wait
returns at once. `FrameRing` also says which frames are the first in their slot, so a loop can skip the wait.

**By numbers.** The frame number counts up for the program's whole life. At 60 frames a second, a 32-bit counter wraps
to 0 after 2^32 / 60 seconds, about 828 days. `FrameRing` takes it as 64 bits, and one test uses frame 5,000,000,002,
above 2^32.

# Part 2 · Where the code goes, and what it runs

## Step 7 · Five files, and an app {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/include/Presentation/FrameRing.hpp` | the ring's 7 functions, below the class, at `YOUR IMPLEMENTATION GOES HERE` | 8 to 10 |
| `frg/src/Framework/Steps.cpp` (new) | `RunSteps` | 11 |
| `frg/src/Framework/Frame.cpp` (new) | the frame's two functions | 12 |
| `frg/src/Framework/App.cpp` (new) | the app's state and what it lends, and `CreateDevice` with its six steps | 13 to 16 |
| `frg/src/Framework/Run.cpp` (new) | a class of its own, `AppRunner`, for the command line, the output, the frames, the capture and a whole run; and `RunApp` | 17 to 21 |

`FrameRing`'s functions are `constexpr`: they can run while the program is compiled, which the course's own checks use
(`TestCraft.cpp` asks for `FrameRing{2u}.Slots()` in a `static_assert`). A `constexpr` function's body must be seen
wherever it is called, so, like `UniqueHandle`'s (Lesson 01), the definitions go in the header, each written outside
the class. The constructor and `Slots()` are given.

The Framework module's three headers are given:

- `Framework/Steps.hpp` (`Step`, `RunSteps`);
- `Framework/App.hpp` (`App`, `Frame`, `TargetImage`, the standard options, and the `State` the framework keeps for an
  app);
- `Framework/Run.hpp` (`RunApp`, and the one-line `Run` that an app's `main.cpp` calls).

Each `.cpp` starts with
`#include "Pch.hpp"` (given, in `frg/src/Framework/`) and puts its definitions in `namespace FRG::Framework`.

**What the framework is for.** From Lesson 56 on, every app in the course is a class derived from your `App`. An app
says what it needs and what it does each frame; the framework does the rest. Its header puts the rule it keeps this
way: "it takes the ceremony, never the topic". Here is a whole app, `Clear`, in the three files every app's Source
folder holds. It clears its target to one colour each frame. `main.cpp`:

@terminal renders/app/Source/main.cpp

`Clear.hpp`:

@terminal renders/app/Source/Clear.hpp

`Clear.cpp` (`Cleanup` is left out, because `App`'s own returns success):

@terminal renders/app/Source/Clear.cpp

The constructor names the app (the log's category, and the names of its files) and declares its own options beside the
standard ones every app has (Step 17). `Setup` makes what every frame uses, here only the device, as a list of named
steps (`RunSteps`, Step 11). `ExecuteIteration` records one frame into the frame's command buffer and submits it, once
(Step 12). One contract holds between every frame and the framework: the target starts each frame in `UNDEFINED`, and
the app leaves it in `Target().FinalLayout()`.

What one run does, in order, and which step writes each part:

@figure run_order

The app built as `RunApps.bat` builds an app, against the course's reference framework (whose Framework code is this
lesson's answer), and run with three frames:

@terminal renders/app.out 2-19

Each line is one log record: the time, the level, the category, the message, and the file and line that logged it
(`refimpl.cpp`, the reference's one file; yours name your own). In order:

- the parser's record of every option's value (Lesson 10's `Arguments`), the command line, the instance;
- `CreateDevice`'s six steps with their times (the device's and the allocator's own lines inside its fourth);
- the line that says what the app runs on, `Setup`'s own two steps, the capture of the last frame, and "Finished".

The same lines are in the log file. What the run left in its output folder, and its summary:

@terminal renders/app.out 21-37

`Run<Apps::Clear>(argc, argv)` is one call, `RunApp(make, argc, argv, folder)`: `make` a function that makes a
`Clear`, `folder` the app's folder. The traces of Steps 14 to 21 call `RunApp` that way, each with its command line
written out, each in a folder of its own. Where a trace's lines belong inside an app's `Setup` or `ExecuteIteration`
(Steps 12, 13 and 16), they run in a Probe: an app like Clear whose `Setup` and `ExecuteIteration` are the trace's
lines. It calls itself `app`.

Run `TestEngine.bat 37` before writing anything. Each test but {os|three|two} waits for a function not written yet. {os|Two of the
three|The
two}, `CaptureToRgba8`'s and the capture names', test given code (`Framework/Capture.hpp` and `Framework/App.hpp`).
{os|The third tests the window path (Step 4's box). It looks for `VK_EXT_headless_surface` first and, not finding it,
returns, which counts as a pass (Test37Framework.cpp).|The test of the window path (Step 4's box) looks for `VK_EXT_headless_surface` first. It finds it
here, so it waits like the others (Test37Framework.cpp).} The list at the end names every function the tests need, by the
file it goes in:

@terminal sim/step-0.txt 58-101

One line of that list is wrong: `Frame::Submit` goes in `Frame.cpp` (Step 12), not `src/Core/Result.cpp`. The list
finds a member's file from the header that defines a class of its class's name, reading the headers in name order.
Lesson 10's `Error`, in `Core/Result.hpp`, holds a struct named `Frame` too (its frames, `Context`). `Frame`'s other
function, `SetViewportAndScissor`, is not listed: no test calls it.

# Part 3 · Build it: the ring

## Step 8 · The slot {quick sim=8} `constexpr uint32_t SlotFor(uint64_t frame) const noexcept;`

Frames take the slots in turn: with two slots, frames 0, 1, 2, 3 take slots 0, 1, 0, 1. So the last frame to use a
slot before frame k is the one a full ring back, which Step 9 relies on. The slot count is the member `slots_`, which
the constructor never lets fall below 1.

```
FrameRing ring{2u};                            // two slots
uint32_t a = ring.SlotFor(0u);                 // a: 0
uint32_t b = ring.SlotFor(1u);                 // b: 1
uint32_t c = ring.SlotFor(2u);                 // c: 0: frame 2 takes the slot frame 0 had
FrameRing three{3u};                           // three slots
uint32_t d = three.SlotFor(5000000002u);       // d: 1, the remainder of 5,000,000,002 by 3
```

**The contract.** The frame modulo `Slots()`, as a `uint32_t`. It cannot fail, and every per-frame thing (a command
buffer, a fence, a buffer of data) takes its index from it: "This is the only place the mapping lives", says the header.

Further cases:

| The ring, the frame | Slot |
|---|---|
| three slots: frames 0, 2, 3, 7 | 0, 2, 0, 1 |
| one slot: any frame | 0 |

@byhand
Q: A version with `2u` written in place of `slots_`. What does `three.SlotFor(2u)` give?
A: 0, where it should be 2: two slots, whatever the ring was made with. The three-slot test catches it.
Q: A version that narrows the frame to `uint32_t` first, then takes the remainder. What is `d`?
A: 0. Cut to 32 bits, 5,000,000,002 is 705,032,706, whose remainder by 3 is 0. The remainder, by contrast, is below the slot count, itself a `uint32_t`: narrowing it loses nothing.

**Write** `SlotFor` in `FrameRing.hpp`, below the class. Written outside the class, it repeats `constexpr`, `const`
and `noexcept`, and names the class: `constexpr uint32_t FrameRing::SlotFor(uint64_t frame) const noexcept`.

@nudge
Which operator gives what is left after a division, and where does the cast go so that it sees the whole frame?

@mine

@seen

## Step 9 · What to wait for {think sim=9} `constexpr bool IsFirstUseOfSlot(uint64_t frame) const noexcept;   constexpr uint64_t FrameToWaitFor(uint64_t frame, bool& hasPrevious) const noexcept;`

Before a frame reuses its slot, the CPU must know the GPU has finished with it: that is the fence of the frame one
slot count earlier (Step 1). The frames below the slot count each open a slot (Step 6), and have nothing to wait for.
`IsFirstUseOfSlot` asks that one question; `FrameToWaitFor` names the frame to wait for, and says through `hasPrevious`
whether there is one.

```
FrameRing ring{2u};                            // two slots
bool first = ring.IsFirstUseOfSlot(1u);        // first: true: frames 0 and 1 each open a slot
bool has = false;
uint64_t w = ring.FrameToWaitFor(4u, has);     // w: 2, has: true: frame 2 last used slot 0
w = ring.FrameToWaitFor(1u, has);              // w: 0, has: false: nothing to wait for; the 0 names no frame
```

**The contract.** `IsFirstUseOfSlot` is true exactly for a frame below the slot count. `FrameToWaitFor` writes
`hasPrevious` on every call, and returns the frame minus the slot count when there is one, else 0.

Further cases:

| The ring, the frame | Gives |
|---|---|
| one slot, frame 5 | 4, `hasPrevious` true |
| one slot, frame 1 | 0, `hasPrevious` true: frame 0 is a real frame, the one before |
| three slots, frame 2 | first in its slot |
| three slots, frame 5,000,000,002 | 4,999,999,999, `hasPrevious` true |

@byhand
Q: Why can't the function say "none" by returning a number?
A: 0 is a real frame, and every other number is one too. So a `bool` says it, and the 0 returned with false is only a filler. Read as a frame, it would make frame 1 wait for frame 0, which shares no slot with it.
Q: A version that always returns `frame - slots_`. What is `w` for frame 1?
A: 18,446,744,073,709,551,615, which is 2^64 − 1: unsigned subtraction below 0 wraps round. The test expects 0.
Q: A version that sets `hasPrevious` only when it is true. The trace's last line, after the call for frame 4?
A: `has` stays true from the call before, and the subtraction follows it: `w` is 2^64 − 1 again. The two-slot test asks in that order, and expects false.
Q: One slot: does it need a case of its own?
A: No. Every frame but frame 0 then waits for the one before: the general rule.

**Write** both, below `SlotFor`.

@nudge
`FrameToWaitFor` can ask `IsFirstUseOfSlot`. Why is that better than writing the comparison twice?

@nudge
How can one line choose between `frame - slots_` and 0, and evaluate only the one it chooses?

@mine

@seen

## Step 10 · The waits, recorded {quick sim=10} `constexpr void RecordWait(uint64_t nanoseconds) noexcept;   constexpr uint64_t MeanWaitNs() const noexcept;   constexpr uint64_t WorstWaitNs() const noexcept;   constexpr uint32_t WaitSamples() const noexcept;`

Step 4's mean wait says which side is the slower. The caller times each wait for a slot's fence and hands the time to
`RecordWait`; the ring holds no clock, so it stays a few plain integers. It keeps three numbers, declared already and
starting at 0: `totalWaitNs_`, `worstWaitNs_` and `waitSamples_`.

```
FrameRing ring{2u};
uint64_t mean = ring.MeanWaitNs();             // mean: 0: no samples, so no division
ring.RecordWait(1000u);
ring.RecordWait(200000u);
ring.RecordWait(3000u);                        // samples: 3, total: 204000, worst: 200000
mean = ring.MeanWaitNs();                      // mean: 68000
```

**The contract.** Each wait adds to the total and the count, and becomes the worst if it is longer. The mean is the
total over the count, or 0 with no samples; the worst and the count are what was kept.

@byhand
Q: Why keep the worst apart from the mean?
A: A single long stall, the hitch someone reports, disappears in a mean over hundreds of frames.
Q: A version that keeps the last wait as the worst. What is the worst after the trace? Does the test notice?
A: 3000. The test records 1, 3 and 200 microseconds, the longest last, so it passes: "the longer" is checked only by reading it.
Q: Why is the total 64 bits?
A: 32 bits of nanoseconds hold about 4.3 seconds of waiting; a run of hours adds up more.

**Write** the four.

@nudge
`RecordWait` is the one of the four that is not `const`. Which members does it change?

@mine

@seen

# Part 4 · Build it: the framework

## Step 11 · Steps that stop at the first failure {think sim=11} `Core::Result<void> RunSteps(std::string_view what, std::initializer_list<Step> steps);`

An app's `Setup` is a list of things to make, each needing the ones before it: a device, then a pipeline on it, then
the buffers it reads. A `Step` (given in `Framework/Steps.hpp`) is a name and a function returning a `Result<void>`.
`RunSteps` runs a list of them in order, and writes what a person reads when a run goes wrong: how long each step took,
and which step failed and why.

```
Step ok{"device", [] { return Ok(); }};
Step no{"geometry", [] { return Result<void>{Error{ErrorCode::NotSupported, "no mesh"}}; }};
Result<void> r = RunSteps("Setup", {ok, no, ok});   // r: NotSupported, one frame added, "Setup: geometry"
Result<void> outer = RunSteps("Load", {{"setup", [&] { return RunSteps("Setup", {ok, no}); }}});
                                               // one line for r's failure, one for outer's: logged once each
```

The log, category "Steps", after `r`: "Setup: step 1 of 3, device: 0.0 ms" (a measured time, so it can differ
from run to run). Then "Setup failed at step 2 of 3,
geometry: NotSupported: no mesh" and where the error was made. The third step never ran.

**The contract.** Each step in order; a success logs at Info, category "Steps", `<what>: step k of n, <name>: T ms`,
T to one decimal place. The first failure is logged once, at Error: `<what> failed at step k of n, <name>: ` and the
error's `ToString()`, and returned with the frame `<what>: <name>` added (`Error::Context`, Lesson 10); nothing after it
runs. An empty list succeeds.

**Once.** A step may itself call `RunSteps`: `CreateDevice`'s six steps run inside the app's "device" step (Step 16).
A failure deep inside comes up through every `RunSteps` above it, and only the innermost may log it; the others add
their frame. So `RunSteps` keeps two variables of its own, declared inside it as `thread_local`: how deep this thread
is, and whether the failure on its way up has been logged. A `thread_local` variable inside a function is made once
per thread and keeps its value between calls, as a `static` one would; `thread_local`, because two threads running
steps of their own must not share them. The outermost call, at depth 0, clears the flag.

Further cases, each a change to the trace:

| The change | Gives |
|---|---|
| `RunSteps("Empty", {})` | success, no line |
| `outer`: `r`'s failure one level down | two frames, "Setup: geometry" then "Load: setup"; one "failed at" line |
| a `Step` whose function is empty | mine: `InvalidArgument`, "the step has nothing to run" |

@byhand
Q: A version that logs every failure it receives. How many "failed at" lines does the trace leave?
A: Three: `outer`'s failure is logged by both of its `RunSteps`. The nested test counts exactly 1.
Q: A version that never clears the flag. How many?
A: One: `r` sets the flag, and nobody logs `outer`'s failure. In the tests, the first test's failure leaves the flag set, and the nested test finds no line.
Q: A version that returns the error without `Context`. What does `r` carry?
A: No frames. The tests expect "Setup: geometry", and in the nested test "Scene: textures" then "Setup: scene".
Q: Where must the depth go back down?
A: On every way out, the failure's too, or the next outermost call is not at depth 0 and does not clear the flag.

**Also required:** T to one decimal place; the tests read only the start and " ms". The failure at Error; the tests
find it by category, not level. Both are checked only by reading them.

**Write** `RunSteps` in `Steps.cpp`.

@details Need a reminder? Timing a call
`std::chrono::steady_clock::now()` before and after; `std::chrono::duration<double, std::milli>(end - start).count()`
is the milliseconds as a `double`. `steady_clock` only goes forward; the wall clock can be set back while a step runs.
@end

@nudge
The error comes out of a failed `Result` by moving it (Lesson 10, Step 13). What do you add to it before returning it,
and what must happen to the depth first?

@nudge
`"%.1f"` with `std::snprintf` writes a `double` to one decimal place.

@mine

@seen

## Step 12 · The frame {quick sim=12} `void SetViewportAndScissor(VkCommandBuffer commandBuffer) const;   Core::Result<void> Submit(VkCommandBuffer commandBuffer);`

A `Frame` (declared in `Framework/App.hpp`, its accessors given) is what the framework hands `ExecuteIteration` each
frame. It holds the frame's number, a command buffer, reset and not begun, the target to draw into, the frame's fence,
and, with a window, two semaphores. The app records, then gives the buffer back through `Submit`. The fence is
signalled by this frame's one submission, and the framework waits on it before the slot is used again. A second
submission with the same fence while the first runs breaks a rule ("must not be associated with any other queue
command that has not yet completed execution", VUID-vkQueueSubmit2-fence-04895). So a frame counts its submits. Inside
a Probe app's
`ExecuteIteration`, after recording Clear's commands into `cb`:

```
Result<void> first = frame.Submit(cb);         // first: ok
Result<void> second = frame.Submit(cb);        // second: InvalidArgument, "Frame::Submit called twice in frame 0:
                                               // a frame submits once"; nothing reached the queue
```

The run ended with exit code 0.

**The contract.** `Submit` puts the command buffer in one `vkQueueSubmit2` (Lesson 15, Step 16) on the frame's queue
with the frame's fence, under `FRG_CHECK`, and counts it. A second call in the frame is refused before the queue. With
a window, it also waits on the acquired semaphore at every stage and signals the ready-to-present one; without, both
are null and the submission lists neither.

@byhand
Q: A version without the count. What happens in the trace's run?
A: The second submission reaches the queue while the fence is in use; the layer reports it during the call, so `second` is `ValidationFailed`, and the run ends with exit code 1.
Q: Why wait on the acquired semaphore at every stage?
A: The image is the presentation engine's until it is signalled (Lesson 36, Steps 4 and 5), and the framework cannot know which of the app's commands touches the image first.
Q: A submission that lists a null semaphore with a count of 1, offscreen?
A: Invalid: the count says how many of the list are read. With a count of 0, the null in the list is never read.

**Also required:** `SetViewportAndScissor` records, at index 0, a viewport from 0, 0 of the target's width and height
with depths 0 to 1, and a scissor of the same rectangle. Checked only by reading it: no test draws.
`ValidationFailed` means the call went through all the same (Lesson 10, Step 6): the submit is not counted, and the
frame fails. The window's two semaphores: checked only by reading them (Step 4's box).

**Write** both in `Frame.cpp`. The frame's members are `target_`, `acquired_`, `readyToPresent_`, `fence_`, `queue_`,
`index_` and `submits_`.

@nudge
`VkSubmitInfo2` has a count beside each list. What decides the wait count and the signal count?

@mine

@seen

## Step 13 · The app's state, and what it lends {quick sim=13} `~State();   App(std::string name, std::string brief);   const Devices::Device& Device() const;   std::span<const TargetImage> TargetImages() const;   std::filesystem::path ShaderPath(std::string_view relative) const;   std::filesystem::path OutputFolder() const;   and the other accessors`

`App` keeps everything `CreateDevice` makes in one private `State` (in `Framework/App.hpp`), which it owns: the instance,
the surface, the device, the allocator, the pools, each slot's command buffer and fence, the targets, the capture
buffer. They are declared in the order made.

@figure state

The app reaches what was made through accessors. Inside a Probe app's `Setup`, run with `--width 24 --height 16`:

```
Result<void> made = app.CreateDevice(DeviceFeatureSet{});          // made: ok
VkFormat format = app.TargetFormat();                               // format: VK_FORMAT_R8G8B8A8_UNORM
VkViewport viewport = app.TargetViewport();                         // viewport: 0, 0, 24 x 16, depths 0 to 1
std::filesystem::path shader = app.ShaderPath("Shaders/x.vert");    // shader: <folder>/Source/Shaders/x.vert
std::filesystem::path out = app.OutputFolder();                     // out: <folder>/Output
```

**The contract.** The constructor keeps the name and the brief, and makes an empty `State`. The accessors give what
`CreateDevice` made: the target's format and extent are the first target's, the viewport and scissor cover it.
`ShaderPath` is the app's folder, then Source, then the path; `OutputFolder` is `--output_folder` when given, else the
app's folder, then Output.

Further cases:

| Asked | Gives |
|---|---|
| `Device()`, `TargetImages()` and the rest, before `CreateDevice` has succeeded | an assertion (Lesson 05, Step 18): a bug, not a failure |
| `OutputFolder()`, run with `--output_folder D` | D |
| `Functions()` | the device's extension functions; an assertion before the device |

@byhand
Q: `Device()` before `CreateDevice`. Why an assertion and not an error?
A: The caller wanted a reference, so there is nothing to return and no `Result` to say "none"; and it is the app's mistake, found by the program (Lesson 10, Step 7).
Q: A version whose `OutputFolder` ignores `--output_folder`. A run of Clear with `--output_folder D`: where is its log?
A: In the app's own Output folder, not in D (measured). RunApps runs every app from Lesson 56 on with `--output_folder`.
Q: The `State`'s destructor destroys the device first, then the buffers. Why is that wrong?
A: Each thing is destroyed through the one it was made with: a buffer through its device. Destroyed in the reverse of the order made, each goes before what it needs.

**Also required:** the `State`'s destructor waits for the device first (`WaitIdle`, Lesson 10, Step 34), then resets
every member in the reverse of the header's order. Last, with `FRG_HAS_GLFW` and a window, it destroys the window and
stops GLFW. A run has waited for the device already (Step 21), so no test sees the wait: checked only by reading it.
The table's two assertion rows are checked only by reading them too: an assertion ends the program, which no trace
survives.
`FRG_LOG_CATEGORY_FILE(Framework)` names the file's category, for Steps 14 to 16's failures.

**Write** them in `App.cpp`. `App`'s destructor is the header's.

@details Need a reminder? A template for every optional member
One small template, `template <class T> const T& Need(const std::optional<T>& made, const char* what)`, can serve every
accessor: made, it returns what the optional holds; not made, it asserts with
`AssertionFailed("CreateDevice succeeded", ...)`. `Allocator()` and `SetupPool()` lend an object the app may change:
`const_cast` the template's answer back, which is allowed because the member itself is not `const`.
@end

@nudge
Folders join with `/`: `appFolder_ / "Source" / std::filesystem::path(relative)`.

@mine

@seen

## Step 14 · The instance and the surface {think sim=14} `Core::Result<void> MakeInstance(const App& app);   Core::Result<void> MakeSurface(const App& app);`

The first two of `CreateDevice`'s six steps (Step 16 puts them together). `MakeInstance` makes the instance through
Lesson 05's `InstanceBuilder`, with the app's name and the validation layer as `--validation` says. `MakeSurface` makes
the surface a swapchain needs, only with `--window` or `--headless_surface`. Each failure is logged where it is found.

@figure three_ways

```
const char* window[] = {"Clear", "--window"};
int a = RunApp(make, 2, window, folder);       // a: 1: "this build has no window support: ..."
const char* wrong[] = {"Clear", "--wrong_layout"};
int b = RunApp(make, 2, wrong, folder);        // b: 1: the layer reports the target left in GENERAL
const char* off[] = {"Clear", "--wrong_layout", "--validation", "false"};
int c = RunApp(make, 4, off, folder);          // c: 0: no layer, so nobody reports it
```

**The contract.** The instance has the layer as `--validation` says; with the layer and `--sync_validation`, the
layer's synchronization checks too. With `--headless_surface` it requires `VK_KHR_surface` and
`VK_EXT_headless_surface`; with `--window`, it opens a window through GLFW when the build has GLFW, and requires the
extensions GLFW names, else it fails with `NotSupported`. A surface adds `VK_KHR_swapchain` to what the app requires.

**Synchronization checks are asked for in a structure.** The layer checks synchronization only when asked: its
setting `validate_sync` is off by default in the manifest of the layer installed here. A `VkValidationFeaturesEXT`
enabling `VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT`, in the instance's chain (`AddExtensionStruct`,
Lesson 05, Step 20), asks. A `VkLayerSettingsCreateInfoEXT` turns on one more setting,
`syncval_shader_accesses_heuristic`. Both must still exist when `Build` reads them. `VK_EXT_validation_features` is
the layer's own extension, so it is asked for as optional: where the layer is missing, so is it.

Further cases:

| The run | Gives |
|---|---|
| `--headless_surface` | {os|1: the instance cannot have `VK_EXT_headless_surface` here, so `Build` fails|0: the instance has `VK_EXT_headless_surface` here, and the frames go through a swapchain} |
| no option | no surface: offscreen |

@byhand
Q: A version that always turns the layer off. What is `b`?
A: 0: nothing reports the wrong layout (measured). The test "A validation error makes the run fail" expects 1.
Q: Why is `--window` refused here, and what does the message suggest?
A: `TestEngine.bat`, and `RunApps.bat` without the word `window`, do not define `FRG_HAS_GLFW`, so the build has no GLFW and no window; the message names `RunApps.bat NNx window`, which builds an app with GLFW.
Q: With a surface, why require `VK_KHR_swapchain` on the app's features?
A: The swapchain is a device extension: Step 15 must choose a GPU that has it, and make the device with it, or `vkCreateSwapchainKHR` does not exist.

**Also required:** `vkCreateHeadlessSurfaceEXT` is an extension's command, so `MakeSurface` looks it up with
`vkGetInstanceProcAddr` and checks for null as well as a failed call (`NotSupported`, "vkCreateHeadlessSurfaceEXT
failed"). A window's surface comes from `glfwCreateWindowSurface`. Either way `Surface::Adopt` (Lesson 36, Step 14)
takes it over. {os|The window path is compiled, and checked only by reading it (Step 4's box).|The window path runs on the headless surface, in this lesson's test of it (Step 4's box); a real window is checked only by reading.} Every line that names GLFW
sits inside `#if defined(FRG_HAS_GLFW)`.

**Write** both in `App.cpp`. The detail of the refused window is exactly: "this build has no window support: it was
built without GLFW (RunApps.bat NNx window, or RunProject.bat NAME window, builds one with it)".

@details Deeper: the window, through GLFW
With GLFW in the build:

- `glfwInit` (failing: `NotSupported`, "GLFW could not start: is there a display?");
- the hints `GLFW_CLIENT_API` to `GLFW_NO_API` (Vulkan draws; GLFW only opens the window) and `GLFW_RESIZABLE` to
  `GLFW_FALSE` (so the targets can live as long as the app);
- `glfwCreateWindow` of the options' width and height, titled with the app's name (failing: "GLFW could not open a
  window");
- then every name `glfwGetRequiredInstanceExtensions` gives, required.
@end

@nudge
Mine makes the two structures and the setting `static`, so that they outlive `Build` without a thought. What must be
true of them otherwise?

@nudge
`PFN_vkCreateHeadlessSurfaceEXT` is the type to `reinterpret_cast` the looked-up function to.

@mine

@seen

## Step 15 · Choosing the GPU, and making the device {think sim=15} `Core::Result<void> ChooseGpu(const App& app);   Core::Result<void> MakeDevice(const App& app);`

The next two steps. `ChooseGpu` picks the GPU: with `--gpu`, the one the person named; without it, the best of those
that have everything the app requires. `MakeDevice` makes the device on it, loads the device's extension functions,
and makes the memory allocator.

```
const char* upper[] = {"Clear", "--gpu", "LLVMPIPE"};
int a = RunApp(make, 3, upper, folder);        // a: 0: "llvmpipe (LLVM 21.1.7, 256 bits)" holds it, case ignored
const char* none[] = {"Clear", "--gpu", "nvidia"};
int b = RunApp(make, 3, none, folder);         // b: 1, and the log says "no GPU matches --gpu nvidia;
                                               // the GPUs: 0: llvmpipe (LLVM 21.1.7, 256 bits)"
```

**The contract.** A `--gpu` of digits only is an index into `EnumeratePhysicalDevices`'s list (Lesson 10, Step 26),
which `--list_gpus` prints; anything else picks the first GPU whose name contains it, case ignored. No match is
`NoSuitableDevice`, logged, listing every GPU. Without `--gpu`: of the GPUs `Missing` (Lesson 10, Step 36) finds
nothing lacking in, `SelectBestDevice` (Lesson 06, Step 11) picks; none is `NoSuitableDevice`, with what each lacks.

**The device.** A `DeviceBuilder` that requires presenting, and is given the surface (`SetSurface`), when there is a
surface. `ApplyTo` (Lesson 10, Step 37) puts the GPU and the app's features into it, or refuses a GPU that lacks a
requirement. `Build` makes it. Then `DeviceFunctions::Load` (Lesson 10, Step 38), and an allocator (Lesson 11, Step
12) that asks for device addresses exactly when `bufferDeviceAddress` is enabled, in Vulkan 1.2's structure or its
extension's (`IsEnabled`).

@byhand
Q: A version that compares names with their case kept. What is `a`?
A: 1: "LLVMPIPE" is not in "llvmpipe (LLVM 21.1.7, 256 bits)" (measured). The `--gpu` test upper-cases the name's first four letters, "LLVM", which the name already holds in capitals, so that test passes either way: checked here only by the trace.
Q: The test runs `--gpu 0`. Read as a name, would "0" find the GPU?
A: No: the name, "llvmpipe (LLVM 21.1.7, 256 bits)", holds no 0. A version that reads every `--gpu` as a name gives "no GPU matches --gpu 0" and exit code 1 (measured), so the test's `--gpu 0` run fails.
Q: A version that always asks the allocator for device addresses. What happens to a run?
A: Every allocation then carries `VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT` without the feature, which VUID-VkMemoryAllocateInfo-flags-03331 forbids: the layer reports it, and the run fails (`a` is 1, measured).
Q: Why list every GPU when `--gpu` matches none?
A: A typing mistake is the likely cause; the list shows what to type.

**Also required:** with a surface the device must be able to present to it (`SetPresentRequired`, Lesson 06, Step 15);
without `--gpu`, a GPU that lacks something is never chosen. The course's machine has one GPU, the tests require
nothing it lacks, and the framework makes no surface here (Step 4's box), so no test can tell: checked only by reading
them.

**Write** both in `App.cpp`.

@nudge
`std::all_of` with `std::isdigit(static_cast<unsigned char>(c))` says whether every character is a digit;
`std::tolower` the same way lowers a copy.

@nudge
`features.IsEnabled(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress)` asks about one member of one structure.

@mine

@seen

## Step 16 · The frame's resources, the targets, and CreateDevice {think sim=16} `Core::Result<void> MakeFrameResources(const App& app);   Core::Result<void> MakeTargets(const App& app);   Core::Result<void> CreateDevice(Devices::DeviceFeatureSet features);`

The last two steps, and `CreateDevice` itself, which runs the six through your `RunSteps`:

@figure create_device

`MakeFrameResources` makes the command pools, and a command buffer and a fence for each slot. `MakeTargets` makes what
frames draw into, and the buffer a capture is copied into. An app chooses its slot count before `CreateDevice`, with
`SetFramesInFlight` (given: it checks 1 to `kMaxFramesInFlight`, refuses a call after `CreateDevice`, and stores).
Inside a Probe app's `Setup`:

```
app.SetFramesInFlight(3u);
Result<void> made = app.CreateDevice(DeviceFeatureSet{});    // made: ok, after six steps
size_t targets = app.TargetImages().size();                  // targets: 3, an image for each slot
Result<void> again = app.CreateDevice(DeviceFeatureSet{});   // again: InvalidArgument,
                                                             // "CreateDevice called twice: an app has one device"
```

The log's last line from it: "Probe runs on llvmpipe (LLVM 21.1.7, 256 bits), target 512 x 512, offscreen".

**The contract.** Two command pools of the graphics family: the setup pool, `SetupPool()`, and the frames' pool, whose
buffers are reset one by one (`VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT`, `CommandPoolDesc`'s default). Per
slot, a command buffer and a fence made signalled. Offscreen, an image per slot of `--width` x `--height`,
`R8G8B8A8_UNORM`, final layout `TRANSFER_SRC_OPTIMAL`; with a surface, the swapchain's images, `B8G8R8A8_UNORM`, final
layout `PRESENT_SRC_KHR`. Last, a host-visible capture buffer of width x height x 4 bytes.

**CreateDevice.** It refuses a second call. It moves the features into the `State` (`ApplyTo` keeps in the set the
structures it fills, and they must outlive the device's `Build`). It runs instance, surface, gpu, device, frame
resources and targets under the name "CreateDevice". Then it logs at Info `<name> runs on <GPU>, target W x H,
offscreen` (or "window", or "headless surface").

Further cases:

| What | Why |
|---|---|
| the offscreen image's usage: colour attachment, storage, sampled, transfer source and destination | what the header promises an app; the capture copies from it |
| each `TargetImage` holds the usage its image was made with | an app asks `Usage()` before writing the target as a storage image |
| with a surface: one acquired semaphore per slot, one ready-to-present per image | Step 5: a present's semaphore is free again only when its image comes back |

@byhand
Q: A version whose frames' pool has no flags. What happens?
A: The frame loop resets the slot's command buffer every frame. The layer reports VUID-vkResetCommandBuffer-commandBuffer-00046 at the reset, and the run fails with "The validation layer reported N error(s)" (measured: the trace's run ends with exit code 1).
Q: A capture buffer of width x height x 2 bytes?
A: The copy writes past its end: the layer reports VUID-vkCmdCopyImageToBuffer-pRegions-00183, and the run fails (measured).
Q: Why make all the images first, then the `TargetImage`s, in a second loop?
A: A `TargetImage` keeps the image's handles, and a vector still growing may move its images.
Q: One image behind all three targets: would the tests see it?
A: Yes: the frames-in-flight test checks that the slots' targets are three different images, and fails (checked by reading the test, Test37Framework.cpp).

**Also required:** each slot's fence is made signalled. Step 19 never waits for a slot's first frame, so no test sees
it: checked only by reading it. The fences' names end " slot k" when there is more than one. With a surface, the
swapchain's usage adds transfer source and destination, and its `TargetImage` also holds the colour attachment bit,
which `SwapchainBuilder` adds itself. The table's first two rows are traced (an offscreen target's `Usage()` is those
five bits); the surface's semaphores, and the swapchain's usage, {os|are checked only by reading them|run in the window path's test} (Step 4's box).

**Write** the three in `App.cpp`.

@details Need a reminder? Moving into the state
A `DeviceFeatureSet` can be moved, not copied: keep it in the state with `std::move`. Each step is a name and a
lambda that captures by reference and returns what one of the state's functions returns, `MakeInstance(*this)` for
the first. `State` is nested in `App`, so it may read `app.framesInFlight_`.
@end

@nudge
Say each kind of target's usage once, in a constant, and give the same constant to the builder and to the
`TargetImage`. Why can they then not disagree?

@nudge
`targets.emplace_back(image, view, format, extent, index, finalLayout, usage)` makes a `TargetImage` in place.

@mine

@seen

## Step 17 · The command line {think sim=17} `App's friend, a class of your own in Run.cpp: static std::optional<int> AppRunner::ParseCommandLine(App& app, int argc, const char* const* argv)`

From here on the code is `Run.cpp`'s. `App` names a friend, `AppRunner` (`friend class AppRunner;` and no more): a
class of `Run.cpp`'s own, whose static functions read and write the app's private parts, one function for each part of
a run. This step declares it, with all five (`ParseCommandLine`, `OpenOutput`, `RunFrames`, `CaptureTarget`, `Run`, as
the step titles show), and writes the first. The standard options every app has:

| Option | What it does | Default |
|---|---|---|
| `--frames N` | `ExecuteIteration` runs N times; with `--window`, 0 runs until the window is closed | 1 |
| `--output_folder DIR` | where the log, the run's summary and the captures go | the app's Output folder |
| `--output_image FILE` | the capture, written exactly here | `<App>_frameNNNN.png` in the output folder |
| `--capture_frame N` | which frame is captured | -1: the last |
| `--width W`, `--height H` | the target's size | 512, 512 |
| `--window` | a window, its surface and a swapchain, presented each frame | off: offscreen |
| `--headless_surface` | the window path with no display: a swapchain on `VK_EXT_headless_surface` | off |
| `--gpu NAME_OR_INDEX` | the GPU whose name contains NAME, case ignored, or of index N in `--list_gpus` | the best that suits (Step 15) |
| `--list_gpus` | print each GPU's index, name, type, Vulkan version and driver version, then stop | |
| `--validation true/false` | the validation layer | true |
| `--sync_validation true/false` | its synchronization checks | true |
| `--help` | every option, the standard ones and the app's, with its default | |

```
const char* purple[] = {"Clear", "--colour", "purple"};
int a = RunApp(make, 3, purple, folder);       // a: 2: the parser refused it; no Output folder was made
const char* narrow[] = {"Clear", "--width", "0"};
int b = RunApp(make, 3, narrow, folder);       // b: 2: "--width and --height must be at least 1"
```

**The contract.** Declare the standard options with Lesson 10's `Arguments` (`--output_folder`, `--output_image` and
`--gpu` with no default), then each of the app's `OptionBinding`s' `declare`; `Parse`. Refused: 2, before any output
or Vulkan object. `--help`: print `Help()`, 0. Otherwise read every value into the standard options, then each
binding's `read`, before `Setup`; a width or height of 0, or `--frames 0` without `--window`, logged, 2; `--list_gpus`
prints one line per GPU, 0. Else no exit code: the run goes on.

The help, as Clear prints it, its own three options after the standard ones:

@terminal renders/app.out 61-96

The two refusals of the trace, as the console shows them (the parser's record of the values comes first in the
second):

@terminal renders/app.out 98-105

@byhand
Q: Why is the parser's refusal 2, and before the output folder is made?
A: `Run.hpp`: "2: the command line was refused (nothing was run)". A typing mistake must cost nothing, and leave no folder behind; the options test checks there is none.
Q: A version without the width check. What happens to the run of `b`?
A: It goes on to `CreateDevice`, and `ImageBuilder`'s own check stops the program at the targets. It says "Assertion failed: extent > 0 — an image extent of 0 x 512 x 1" (measured: the end of `renders/app.out`, Clear against a framework without the check). The framework's check gives the person the reason, and 2, before anything is made.
Q: `--gpu` is declared with no default. How does the code know whether it was given?
A: `Has("gpu")` (Lesson 10, Step 21); the same for the two paths.

**Also required:** `--list_gpus` builds an instance with the layer off. It prints "i: name, type, Vulkan x.y.z,
driver N" for each GPU (`NameOf` for the type, `VK_API_VERSION_MAJOR` and its two siblings for the version), then 0.
No test asks for it, or for `--help`: checked only by reading them. `--frames 0` without `--window` is logged as
"--frames 0 runs until the window is closed: it needs --window". Clear with `--list_gpus` on this machine:

@terminal renders/app.out 182-186

**Write** the class and `ParseCommandLine` in `Run.cpp`, the class first, `final`.

@nudge
`args.AddOption("frames", help, o.frames)` declares a `uint32_t` option whose default is the standard options' 1;
`AddOption("gpu", help, ArgumentType::Text)` one with no default.

@nudge
A `std::optional<int>` function returns `2` for "stop with 2", or `std::nullopt` for "go on".

@mine

@seen

## Step 18 · The output folder, and the log file {quick sim=18} `static Result<std::shared_ptr<FileSink>> AppRunner::OpenOutput(App& app, const MemorySink& early)`

Every run leaves its files in the app's `OutputFolder()`: the log, the summary (Step 21) and the capture (Step 20).
Until that folder is known (it is an option), the run logs into a `MemorySink` as well as to the console (Step 21).
`OpenOutput` makes the folder, opens the log file, and writes those early lines into it first.

```
const char* three[] = {"Clear", "--frames", "3"};
int a = RunApp(make, 3, three, folder);        // a: 0: <folder>/Output made, Clear.log written
int b = RunApp(make, 3, three, folder);        // b: 0: Clear.log replaced: one "Finished" line, the second run's
```

**The contract.** `std::filesystem::create_directories` makes the folder and every folder above it. The log is the
folder's file named after the app with `.log`, deleted first, since a `FileSink` (Lesson 05, Step 13) appends. A file
that does not open is `FileNotFound`, "cannot write the log file " and the path, logged under `"Framework"`. Then each
of `early`'s `Records()`, in order; return the sink.

Clear run twice, the second time with one frame and green:

@terminal renders/app.out 39-59

@byhand
Q: A version that does not delete the old log. How many "Finished" lines after `b`?
A: Two (measured). The test "A run writes its log ..." runs twice with different labels, and expects only the second.
Q: Why `create_directories`, not `create_directory`?
A: The tests run each app in a fresh folder, where Output does not exist yet, nor might the parent of an `--output_folder`.
Q: A file without the early lines: which test notices?
A: None: the tests look for lines logged after the file was opened. Checked only by reading it.

**Write** `OpenOutput` in `Run.cpp`.

@nudge
`std::error_code ignored;` as the last argument turns the filesystem calls' exceptions into a code you may ignore.
Why may you ignore it here?

@mine

@seen

## Step 19 · The frames {think sim=19} `static Result<void> AppRunner::RunFrames(App& app, std::ostringstream& summary, uint64_t& framesRun)`

`RunFrames` runs `ExecuteIteration` `--frames` times, with the app's `FramesInFlight()` slots, through your
`FrameRing`. With one slot, the default, each frame waits for the one before. So an app can rewrite one buffer of
per-frame data every frame, and Step 2's race cannot happen: every app written for one frame in flight stays right.
The price is Step 4's: the CPU and the GPU take turns. An app that wants the speed asks for more slots, and keeps its
per-frame data once per slot, picked by `frame.Slot()`.

@figure in_flight

Clear's frames, three in flight (`make3` makes a Clear that calls `SetFramesInFlight(3u)`):

```
const char* seven[] = {"Clear", "--frames", "7"};
int code = RunApp(make3, 3, seven, folder);    // code: 0; the summary: "frames in flight: 3, waits: 4",
                                               // "frames run: 7"
```

**The contract.** For each frame f: the slot is `SlotFor(f)`; when `FrameToWaitFor` says there is a previous frame,
wait on the slot's fence, timed and given to `RecordWait`; then `Reset()` the fence. With a swapchain, acquire an image
(its index picks the target and its ready-to-present semaphore); without, the slot's own target. Reset the slot's
command buffer, make the `Frame`, call `ExecuteIteration`. A frame that did not submit exactly once fails; a failed
frame ends the run. After the last frame, wait for every slot still running.

**Capture, then present.** When f is the captured frame (`--capture_frame`, or else the last), wait for it. Then
`CaptureTarget` (Step 20) into `--output_image`, or the output folder's `<name>_frameNNNN.png`, with a line "capture: "
and the path in the summary. Then each image the app asked for with `Frame::Capture` (given), written with
`CaptureImage` to the file `CaptureFileFor` gives (both given, in `Framework/Capture.hpp` and `App.hpp`), one
"capture: " line each. With a swapchain, then present, waiting on the ready-to-present semaphore: once presented, the
image is the presentation engine's until an acquire gives it back.

Further cases:

| The run | Gives |
|---|---|
| one slot | no "frames in flight" line; every frame but the first waits for the one before |
| a frame that returned success with no submit | `InvalidArgument`, "ExecuteIteration must Submit exactly once; frame N submitted 0 times", logged; the run ends |
| `--capture_frame` past the last frame | a warning: nothing is captured |
| more than one slot | the log: the mean and the worst wait |

@byhand
Q: A version without the wait before reusing a slot. What happens?
A: Frame 3 resets slot 0's fence while frame 0 may still signal it; the layer reports the reset (VUID-vkResetFences-pFences-01123), and the run fails (measured: exit code 1).
Q: A version that never resets the fence. Even the first frame?
A: Yes: the fences are made signalled, and a submission's fence "must be unsignaled" (VUID-vkQueueSubmit2-fence-04894). The run fails (measured).
Q: A version that does not wait for the captured frame before the capture. Does the trace notice?
A: No (measured: exit code 0, and no validation error). The capture's own submission goes to the same queue after the frame's, and the layer reported no hazard between them here. Without the wait nothing promises the frame is drawn before the copy reads it: checked only by reading it.
Q: Why does a failed frame leave its fence as it is?
A: A submit that came back `ValidationFailed` is on the queue all the same (Step 12), and a fence may not be reset while a submission that signals it runs; Step 21 waits for the device.
Q: Why count "waits: 4" for 7 frames on three slots?
A: Frames 0 to 2 open their slots and wait for nothing; 3 to 6 each wait for the frame three back.

**Also required:** a frame counts in `framesRun` once its fence has been waited for. The summary's "frames in flight:
N, waits: W" only with more than one slot (the one-slot test expects none). `VK_SUBOPTIMAL_KHR` from the acquire or
the present still gave an image, and is not a failure (Lesson 36, Steps 16 and 17). With `FRG_HAS_GLFW` and a window,
`glfwPollEvents` each frame. Then, while the window is minimised (`glfwGetWindowAttrib(s.window, GLFW_ICONIFIED)`),
`glfwWaitEvents` before the acquire, because a minimised window is 0 x 0 and has no image to give (Lesson 36's
`WindowMinimized`). The loop ends, successfully, when `glfwWindowShouldClose`: checked only by reading it (Step 4's
box). The table's rows of one slot, no submit, a capture frame past the last, and the log's waits are
traced.

**Write** `RunFrames` in `Run.cpp`.

@details Need a reminder? A lambda that finishes a slot
`std::vector<bool> running(ring.Slots(), false);` says which slots have a frame submitted and not yet waited for. A
lambda `auto finish = [&](uint32_t slot, bool reuse) -> Result<void> { ... };` waits for a running slot's fence, times
the wait (`std::chrono::steady_clock`), gives it to `RecordWait` only for a reuse, marks the slot free and counts the
frame. The captured frame is finished early, and is then not waited for again.
@end

@nudge
`Frame frame(f, s.frameCommands[slot], s.targets[index], acquired, ready, s.fences[slot].Handle(),
s.device->GraphicsQueue().Handle(), slot, ring.Slots(), f == captured);` What are `acquired` and `ready` without a
swapchain?

@nudge
`"_frame%04llu.png"` with `std::snprintf` wants `static_cast<unsigned long long>(f)`.

@mine

@seen

## Step 20 · The capture {quick sim=20} `static Result<void> AppRunner::CaptureTarget(App::State& s, const TargetImage& target, const std::filesystem::path& file)`

After the captured frame's fence, the target holds the frame as drawn, in its final layout. `CaptureTarget` copies it
into the capture buffer and writes it as a PNG, red, green, blue, alpha, whatever the target's own order. This is
Lesson 26's read-back (`ReadBack`, Step 26), into the buffer made once (Step 16), through the setup pool.

```
const char* sized[] = {"Clear", "--width", "8", "--height", "4"};
int code = RunApp(make, 5, sized, folder);     // code: 0; Output/Clear_frame0000.png: 8 x 4,
                                               // every texel plum, (102, 0, 51, 255)
```

**The contract.** One `ImmediateSubmit` (Lesson 15, Step 16): when the final layout is not `TRANSFER_SRC_OPTIMAL`, move
the image there (`TransitionImage`); copy the whole image, one region, into the capture buffer; move it back; record
the host-read barrier. Then `Invalidate`, copy the bytes out of `MappedData()`, swap red and blue for a `B8G8R8A8`
format, and `Common::WritePng`; a file that cannot be written is `FileNotFound`, logged. Last, at Info, "Captured frame
to " and the file.

@byhand
Q: The offscreen target's final layout is `TRANSFER_SRC_OPTIMAL`. Is it moved?
A: No: it is where the copy reads it. A swapchain image, in `PRESENT_SRC_KHR`, is moved there and back, for the present that comes next.
Q: A version that swaps red and blue for every format. What is the first texel?
A: (51, 0, 102, 255): plum's red and blue changed places (measured). The capture test's green, with red and blue both 0, would not show it.
Q: A version without `Invalidate`. Does the trace notice?
A: No (measured): this machine's memory is coherent (Lesson 16, Step 5), so nothing is cached to read again. On a GPU whose host-cached memory is not coherent, it could read stale bytes: checked only by reading it.

**Write** `CaptureTarget` in `Run.cpp`.

@nudge
`region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};` and an `imageExtent` of the target's width,
height and 1. What do a buffer offset of 0 and a row length of 0 mean?

@mine

@seen

## Step 21 · A whole run {think sim=21} `static int AppRunner::Run(const std::function<std::unique_ptr<App>()>& make, int argc, const char* const* argv, const std::filesystem::path& appFolder)   int RunApp(const std::function<std::unique_ptr<App>()>& make, int argc, const char* const* argv, const std::filesystem::path& appFolder);`

`RunApp` makes the app with `make`, runs it from start to end, and returns the exit code. It hands the work to
`AppRunner::Run`, which puts Steps 13 to 20 together in Step 7's order. The exit codes:

| Exit code | When |
|---|---|
| 0 | every step succeeded and the validation layer reported no error; or `--help`, or `--list_gpus` |
| 1 | something failed, or the layer reported an error; the log's last line then says `Finished: FAILED` |
| 2 | the command line was refused: nothing was run |

```
const char* fail[] = {"Clear", "--fail_at", "2"};
int a = RunApp(make, 3, fail, folder);         // a: 1; the summary: "setup: FAILED", "frames run: 0"
const char* wrong[] = {"Clear", "--wrong_layout"};
int b = RunApp(make, 2, wrong, folder);        // b: 1; the summary: "validation errors: 1"
```

**The contract.** Set the sinks (a `ConsoleSink`, and a `MemorySink` for the early lines). Make the app and set its
folder. `ParseCommandLine`, whose exit code ends the run; `OpenOutput` (failing: 1); then the console, the file and a
validation counter as the sinks. Log the command line and start the summary. `Setup`, timed; the frames only after a
successful `Setup`; `WaitIdle`; `Cleanup`, always. Destroy the app, then count the validation errors. Write the summary,
`<name>.run.txt`, replacing the last; log "Finished: ok, exit code 0" (or FAILED and 1); clear the sinks.

**The counter.** A sink of your own, derived from `LogSink`, that counts records of category "Validation" at
`LogLevel::Error` or above, not `Off`, from any thread: GPU-assisted validation (Lesson 107) reports from a thread of
the layer's own. So `ValidationErrorsOnThisThread` (Lesson 05, Step 17), which counts only the thread that asks, would
miss it. (That thread is what `Core/Log.hpp` says of `LogValidationMessage`; it is not measured on this machine.) Its
count is changed and read under a `std::mutex`, as `MemorySink` keeps its records.

Clear with `--fail_at 2`: `Setup` fails, so no frame runs. The first line is `Failed`'s own (Lesson 10, Step 35), the
second `RunSteps`':

@terminal renders/app.out 121-136

And with `--wrong_layout`: the app leaves its target in `GENERAL`, and the capture copies it as if it were in
`TRANSFER_SRC_OPTIMAL`. The layer objects while the capture's work is submitted under `FRG_CHECK`, so the capture fails
and writes no picture. The folder, emptied before the run, holds only the log and the summary after it. The count says
1 as well:

@terminal renders/app.out 141-164

{os|The layer files this layout check under a draw's rule, `VUID-vkCmdDraw-None-09600`, although the command is a copy, as
it does for a clear|The layer files this layout check under the copy's own rule, `VUID-vkCmdCopyImageToBuffer-srcImageLayout-00189`, as
it does a clear under the clear's} (Lesson 26, Step 5).

@byhand
Q: Why does the app get destroyed before the count?
A: Destroying it destroys the device and everything made with it, and a mistake there (an object left alive, say) is reported only then.
Q: A version without the count. What is `b`?
A: Still 1 (measured): the layer reported during the capture's submission, which `FRG_CHECK` already fails with `ValidationFailed`. The count is for the others: errors in an app's own unchecked calls, at destruction, or on the layer's thread. In Step 16's pool without flags, the error comes at `vkResetCommandBuffer`, which the frame loop calls without `FRG_CHECK`, and the log holds the count's line.
Q: Why is `RunApp` given `make`, a function, rather than an app?
A: So that `Run` itself destroys the app, before counting.
Q: `Setup` returns success without calling `CreateDevice`?
A: `InvalidArgument`, "Setup returned without calling CreateDevice", logged: there is nothing to run frames on. No test does it: checked only by reading it.

**Also required:** when there is a device, the summary records "gpu: ", "driver version: ", and "vulkan: instance x.y,
device x.y.z" (`NegotiatedVersion()`, Lesson 10, Step 26), then "setup: ok" or "setup: FAILED" with its time. At the
end, "frames run: ", "validation errors: ", "result: " and "exit code: ". `RunApp` is one line: `AppRunner::Run` with
what it was given.

**Write** the counter, `AppRunner::Run` and `RunApp` in `Run.cpp`.

@details Deeper: why the counter needs its mutex
The count is added to on whichever thread reports, the layer's own among them, and read on the run's own; nothing the
course can point to makes the layer's last write happen before the read. A read beside an unlocked write on another
thread is a data race, which C++ leaves undefined. Under one mutex each waits for the other, and the read counts every
write that held the lock before it. Every error in this lesson's tests is reported on the run's own thread, so they
pass without the lock: checked only by reading it.
@end

@nudge
`std::ofstream(path, std::ios::trunc) << text;` writes a file in one line. Where is the output folder, and the app's
name, once the app is gone?

@nudge
`std::lock_guard lock(mutex_);` holds the mutex to the end of the block; a `const` `Count()` may lock it only if the
mutex is `mutable`.

@mine

@seen

# Run the tests

## Step 22 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 37
TestEngine.bat 37 upto
```

@tests
Slots cycle with the frame number | `SlotFor`
Three slots cycle over three frames | `slots_`, never a 2
The first frames in each slot wait for nothing | `IsFirstUseOfSlot`
A frame waits for the one that shared its slot | `FrameToWaitFor`, `hasPrevious`
A single slot means every frame waits for the one before it | no special case
Slot arithmetic survives a long run | 64 bits, the cast after the modulo
Wait statistics keep the mean, the worst and the count | `RecordWait`, `MeanWaitNs`
RunSteps runs the steps in order, and stops at the first that fails | the order, both lines, the context
A failure inside nested steps is logged once, and carries every step's name | the flag and the depth
The app's options reach its variables before Setup; a bad value stops the run with exit code 2 | the app's options, exit code 2, `Cleanup` after a failed `Setup`
A run writes its log, its summary and its capture into the output folder, replacing the last run's | the log replaced, the summary, the capture's name
The capture is the frame asked for, as the frame drew it | `--capture_frame`, `--output_image`, every texel
After CreateDevice, the app's accessors give what it made | the accessors, `ShaderPath`, `OutputFolder`
The window path acquires, presents and captures on a headless surface | the swapchain, the acquire, the present, red before blue (Step 4's box)
A frame submits exactly once | `Frame::Submit`, and the count after `ExecuteIteration`
With frames in flight, frame N uses slot N % slots, and the run waits only to reuse a slot | `SetFramesInFlight`, a target per slot, the waits, the summary's line
With frames in flight, the capture is still the frame asked for | the captured frame's own wait
Data kept once per slot is not overwritten while its frame is in flight | the slots, read back by `Cleanup`
SetFramesInFlight refuses 0 and more than kMaxFramesInFlight | `SetFramesInFlight` (given), `App`'s constructor
A validation error makes the run fail, and the summary counts it | the counter, the final layout
--gpu chooses by index or by part of the name; one that matches none lists the GPUs | `ChooseGpu`
An app's log category is its name, with nothing to declare | `App::LogCategory()` (given), the constructor's name
CaptureToRgba8 turns each format it reads into the PNG's RGBA, and refuses the rest | nothing of yours: `Framework/Capture.hpp` is given
Frame::Capture writes the app's own images after the captured frame, beside the target | the captured `Frame`, the loop over `Captures()`, the summary's lines
Frame::Capture refuses a bad name, and a format it cannot read fails the run | `CaptureImage`'s error returned (the name checks are given)
Capture names are refused up front: folders, the characters and names Windows forbids, the target's own file | nothing of yours: `CaptureNameProblem` and `CaptureFileFor` are given
Frame::Capture refuses an image a copy cannot read, and a name that is the target's file | `CaptureFileFor` called, and its error and `CaptureImage`'s returned

**Done when** all 27 pass, and `TestEngine.bat 37 upto` passes too. Thirteen run without a GPU: the ring's seven,
`RunSteps`'s two, the log category's, `SetFramesInFlight`'s refusals, `CaptureToRgba8`'s formats and the capture
names. The other fourteen need your GPU: each makes a small app in the test file and runs it, the way `main.cpp` does,
into a folder of its own under the system's temporary folder, then reads what the run left there; the window-path test
does so only where its surface exists (Step 7).

@box At work
A GPU test application is a frame loop too, often with no window: set up, run the same iteration again and again,
clean up. That is the shape of the framework you have written. It keeps the command line, the log, the summary and the
picture of every run beside it, so a run on one GPU can be compared with a run on another. Step 2's mistake makes
such a test flaky rather than failing. One buffer of per-iteration data, written while the last iteration still reads
it, gives wrong results only when the timing is unlucky, and the layer is silent. And when a test
runs slower than expected, Step 4's two numbers, the frame time and the fence wait, say whether the CPU or the GPU is
the one to look at.
@end

# Going deeper

@details What else rings
Command pools and buffers, fences, per-frame data and render targets are the slots' things in this lesson. Descriptor
sets written every frame ring too, and so does a query pool of GPU timestamps, whose results are read a frame or two
later. The rule for each is the same question: what tells me it is free again, a slot's fence or something else?
Lesson 36's render-finished semaphore is the case where the answer is something else.
@end

# Where this shows up next

- [Lesson 38](lesson:38) goes back to shading: energy conservation and Fresnel.
- [Lesson 56](lesson:56) is the first app lesson: two apps, each a class derived from your `App` and run by your
  framework, as is every app after them.
