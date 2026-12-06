# App 70b: a queue-ownership relay

Lesson 70, async compute and its hazards. One buffer, the **baton**, is handed from the compute side to the graphics
side and back, six times a frame. On each lap the compute side writes a curve into it, a rosette of six loops; the
graphics side draws it onto a canvas. Six laps, six rings of a mandala, each in its lap's colour, bright where the
curve moves fast and dim in its loops. The baton belongs to one queue family at a time (`VK_SHARING_MODE_EXCLUSIVE`):
each hand-over is a release on the side that gives it and an acquire on the side that takes it, with a semaphore
between. It also uses two older lessons: [69](../../lessons/69-events-and-split-barriers.html) (an event: the barrier
between the compute leg's first and last dispatch split around the work between them, and the leg's event commands
checked with `CheckEventSteps` before they are recorded) and [68](../../lessons/68-barriers-stages-access-masks.html)
(every barrier names the stages and accesses of exactly the work on each side).

## Your files

In `Apps/70b/Source/`: `main.cpp`, which only runs the class (`return FRG::Framework::Run<Apps::Relay>(argc, argv);`);
`Relay.hpp` and `Relay.cpp`, the class `Apps::Relay`, derived from `FRG::Framework::App`; and in `Shaders/`,
`relay.comp`, `trail.vert` and `trail.frag`. RunApps builds every `.cpp` in `Source/`.

## Two sides, on two queues where the GPU has them

Ask the device for a compute queue of its own (`AsyncCompute()` of the `DeviceFeatureSet`, Lesson 59, Step 20), and give
the compute side `Device().ComputeQueue()` and the graphics side `Device().GraphicsQueue()`: a pointer to each side's
queue, a command pool of each queue's `FamilyIndex()`, and every release and acquire naming the two sides' families.
Log `the compute side: queue family 0; the graphics side: queue family 0`, with each side's family. That is the
course's GPU, which has one queue family with one queue (Lesson 59, Step 1): there `ComputeQueue()` is the graphics
queue itself, the two families are the same, and a barrier whose two family indices are equal transfers nothing (the
specification says it acts as one with both `VK_QUEUE_FAMILY_IGNORED`). On an AMD Radeon RX 9070 XT, whose family 1
computes without drawing, the compute side is family 1 and the graphics side family 0, and the same code transfers
the baton at every hand-over. That was worked out from the code and from the families that GPU reports; it was not run
here.

## The baton

One buffer, 24576 bytes, device local, usage storage buffer and vertex buffer, `EXCLUSIVE` (no `AddQueueFamily`), in
four parts:

| Part | Bytes | What |
|---|---|---|
| the trail's positions | 0 to 4095 | 512 `vec2`, 0 to 1 across the canvas from the top left |
| the echo's positions | 4096 to 8191 | 512 `vec2`: so the 1024 positions are in a row, trail then echo |
| the trail's colours | 8192 to 16383 | 512 `vec4` |
| the echo's colours | 16384 to 24575 | 512 `vec4` |

In `Setup`, right after the baton is made: one `ImmediateSubmit` (on the graphics queue, `SetupPool()`) that records a
release from the graphics side's family to the compute side's, both stages `NONE`, both accesses none, the whole
buffer. Every frame ends with the graphics side giving the baton back to the compute side; this release is the one
before the very first lap.

## A lap: two legs

Each lap j (0 to 5) has two command buffers, recorded once in `Setup` (begun without `ONE_TIME_SUBMIT`: they are
submitted every frame) through Lesson 59's `Commands::CommandBuffer`, from a pool of each side's family.

**The compute leg** (compute side), in this order:

1. Acquire: a buffer barrier on the whole baton, from stage `NONE`, no access, to `COMPUTE_SHADER`,
   `SHADER_STORAGE_READ | SHADER_STORAGE_WRITE`, from the graphics family to the compute family.
2. The set (bound once for the three pipelines, which share its layout), the push constant `{lap, 6}` (two `uint`),
   then the **trace** pipeline and one dispatch of 8 groups.
3. `RecordSetEvent` on the event with one buffer barrier on the trail's positions only (bytes 0 to 4095): from
   `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE` to `COMPUTE_SHADER`, `SHADER_STORAGE_READ`, families `IGNORED`.
4. The **echo** pipeline, one dispatch: work that does not touch the trail's positions, between the event's two halves.
5. `RecordWaitEvent` with the very same dependency; the **tint** pipeline, one dispatch; `RecordResetEvent` at
   `COMPUTE_SHADER`; then `RecordMemoryBarrier` from `ALL_COMMANDS`, no access, to `COMPUTE_SHADER`, no access. Nothing
   orders a set after a reset but another execution dependency (the specification's note under `vkCmdWaitEvents2`,
   which names `vkCmdSetEvent2`); the semaphores between the legs are one, but the validation layer counts them for an
   event only on one queue, and on two it stops the first frame. This barrier is a dependency on the compute queue
   itself.
6. Release: the whole baton from `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE` to stage `NONE`, no access, from the compute
   family to the graphics family.

**The graphics leg** (graphics side):

1. Acquire: the whole baton from `NONE`, no access, to `VERTEX_ATTRIBUTE_INPUT`, `VERTEX_ATTRIBUTE_READ`, from the
   compute family to the graphics family.
2. Lap 0 only: the canvas from nothing (`NONE`, no access, `UNDEFINED`) to `COLOR_ATTACHMENT_OUTPUT`,
   `COLOR_ATTACHMENT_WRITE`, `COLOR_ATTACHMENT_OPTIMAL`.
3. Dynamic rendering of the canvas: lap 0 clears it to `0B1026` (`Colour::FromHex`), the others load it; stored. The
   trail pipeline, the viewport and scissor of the target's size, the baton as two vertex buffers (binding 0 at byte 0,
   binding 1 at byte 8192), and two draws of 512 vertices: the trail from vertex 0, the echo from vertex 512.
4. Release: the whole baton from `VERTEX_ATTRIBUTE_INPUT`, no access (a read leaves nothing to make available), to
   `NONE`, no access, from the graphics family to the compute family.

Before the event is made, `Setup` checks the compute leg's event commands as data: set, wait, reset, on event 0 with
dependency 0, given to `Sync::CheckEventSteps` with `resubmitted` true (the legs are submitted every frame). Any message
stops `Setup` with `InvalidArgument`, "the compute leg's events: " and the first message.

## The submissions of frame k

A timeline semaphore, from 0. Lap j of frame k uses two values: **Traced** = 12k + 2j + 1 and **Drawn** = 12k + 2j + 2.

- Lap j's compute leg waits for the graphics leg before it (Drawn of lap j - 1; for lap 0, the last lap of frame
  k - 1, and 0 in frame 0) and signals Traced.
- Lap j's graphics leg waits for Traced and signals Drawn.
- Every one of these waits and signals is at `ALL_COMMANDS`: a release and an acquire happen at no stage of their own,
  and the specification's note on ownership transfers (Vulkan-Docs 1.4.357) says that, without a newer flag of
  `VK_KHR_maintenance8`, `ALL_COMMANDS` "is the only valid stage to wait on or wait for these operations".
- The frame's own submission (`frame.Submit`, after the last graphics leg on the same queue): the canvas from
  `COLOR_ATTACHMENT_OUTPUT`, `COLOR_ATTACHMENT_WRITE`, `COLOR_ATTACHMENT_OPTIMAL` to `BLIT`, `TRANSFER_READ`,
  `TRANSFER_SRC_OPTIMAL`; the target from nothing to `BLIT`, `TRANSFER_WRITE`, `TRANSFER_DST_OPTIMAL`; a blit of the
  whole canvas (`VK_FILTER_NEAREST`); the target to `frame.Target().FinalLayout()`.

Each frame is two named steps, `RunSteps("Frame k", ...)`: `laps` and `target`.

## The shaders

- `relay.comp`: local size 64; a push block of two `uint`, `lap` and `laps`. Compiled three times, with one define each
  (`SetShader(path, {{"TRACE", "1"}})` and so on), and each declares only the parts of the baton it uses, as `std430`
  buffers of 512 elements: TRACE writes binding 0 (the trail's positions); ECHO writes bindings 1 and 3 (the echo's
  positions and colours); TINT reads binding 0 and writes binding 2 (the trail's colours). One invocation a point i,
  0 to 511, t = i / 511.
  - `Curve(t, size, turn)`: a = 2 pi t; q = 0.75 (cos a, sin a) + 0.25 (cos 7a, sin 7a); the point (0.5, 0.5) +
    size x q turned by `turn` radians (x' = c q.x - s q.y, y' = s q.x + c q.y).
  - `LapSize(lap)` = 0.42 x (1 - 0.13 x lap); the lap's colour, as stored bytes over 255: FF6B6B, FFC857, 7BE0AD,
    4EA8DE, 9D79F2, F28AC0 for laps 0 to 5.
  - TRACE: the trail's position i = `Curve(t, LapSize(lap), 0)`.
  - ECHO: the echo's position i = `Curve(t, LapSize(lap), 2 pi / 12)`; its colour, the lap's colour x 0.35, alpha 1.
  - TINT: before and after, the trail's positions at max(i, 1) - 1 and min(i + 1, 511); speed = |after - before| x
    511 x 0.5; bright = clamp(speed / (2.5 x 2 pi x LapSize(lap)), 0.25, 1); the colour, the lap's colour x bright,
    alpha 1.
- `trail.vert`: a `vec2` position at location 0 and a `vec4` colour at location 1; `gl_Position` = (position x 2 - 1,
  0, 1); the colour on to location 0.
- `trail.frag`: the colour, as it comes.
- The set: four storage buffers for the compute stage, binding n the baton's part n of the table, each its exact bytes.
  The compute pipelines: `relay.comp` with its define, the set's layout, a push range of 8 bytes for the compute
  stage. The trail pipeline: `trail.vert` and `trail.frag`; vertex binding 0 of stride 8 with attribute 0
  `R32G32_SFLOAT`, binding 1 of stride 16 with attribute 1 `R32G32B32A32_SFLOAT`; topology `LINE_STRIP`; line width 3;
  one colour attachment of `R8G8B8A8_UNORM`.
- The canvas: an image of the target's size, `R8G8B8A8_UNORM`, usage colour attachment and transfer source.
- The device: `GraphicsOperations()`, `ComputeOperations()`, `AsyncCompute()`, and the features `timelineSemaphore`
  and `wideLines` (`VkPhysicalDeviceFeatures`), required.

## Options

None of its own. The checks run with `--frames 2` (the spec's `args` line): the second frame runs every command buffer
a second time, after the first frame's last release.

## The checks (`expected.spec`)

Stage 5, the picture of frame 1:

- The canvas is cleared to the night
- The first lap's trail is drawn from the baton
- The trail is dim where it loops
- The innermost ring is the sixth lap's
- Each lap has its echo

Stage 4 is where the hand-overs show. On the course's GPU every submission goes to one queue, which runs them in the
order they were submitted, so a missing or misplaced wait changes no pixel; the validation layer's synchronization
checks see it, and stage 4 stops on what they report. Four kinds of mistake pass here all the same. The compute leg's
wait for the graphics leg before it: without it the compute side's next write races the graphics side's read, on one
queue as on two (the graphics leg's own wait is for Traced, signalled before its draw); the layer does not see a write
after a read in an earlier submission, and lavapipe runs the submissions in order. The event's reset left out of the recording while the checked steps
still name it: the next leg's wait finds the event set and waits for nothing, a race on one queue as on two, which the
layer does not report. And what only two families can show: the family indices in a release and an acquire, a missing
release or acquire, the graphics leg's wait at `VERTEX_ATTRIBUTE_INPUT` instead of `ALL_COMMANDS`, `AsyncCompute()`
left out, or the compute side given the graphics queue: here the two sides' families are the same, and such a barrier
transfers nothing. The barrier after the reset left out passes here too: on one queue the layer counts the semaphores
between the legs. Write them as above,
and check them by reading.

## Running it

```
RunApps.bat 70b
```

On a GPU with a compute family of its own the baton changes family at every hand-over, and stage 4 is where a mistake
of that path would show, if the validation layer sees it. Every check should pass there as here; this app has not been
run on such a GPU.
