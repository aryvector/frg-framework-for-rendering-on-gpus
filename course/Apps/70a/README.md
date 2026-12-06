# App 70a: twin-queue clouds

Lesson 70, async compute and its hazards. A sky at sunset over the sea, with clouds that drift from frame to frame.
The clouds are made by a compute shader on the compute side; the sky is drawn by a fragment shader on the graphics side,
which samples them. The two sides submit separately, and a timeline semaphore is the only thing that orders them: the
compute side signals it when the clouds are written, the graphics side waits for it before its fragment shader reads
them. It also uses two older topics of [Lesson 59](../../lessons/59-multi-queue-submission.html): submissions of your
own (a command pool for each side's queue family, a command buffer that knows its state, `SubmitBuilder` with its
waits, command buffers and signals) and a timeline semaphore (one counter for the whole run, its values rising).

## Your files

In `Apps/70a/Source/`: `main.cpp`, which only runs the class (`return FRG::Framework::Run<Apps::Clouds>(argc, argv);`);
`Clouds.hpp` and `Clouds.cpp`, the class `Apps::Clouds`, derived from `FRG::Framework::App`; and in `Shaders/`,
`clouds.comp`, `sky.vert` and `sky.frag`. RunApps builds every `.cpp` in `Source/`; stage 3 looks for the compute shader
by this path.

## Two sides, on two queues where the GPU has them

Ask the device for a compute queue of its own (`AsyncCompute()` of the `DeviceFeatureSet`, Lesson 59, Step 20), and give
the compute side `Device().ComputeQueue()` and the graphics side `Device().GraphicsQueue()`. Keep a pointer to each
side's queue, give each side a command pool of its queue's `FamilyIndex()`, and submit each side's work in submissions
of its own. The clouds' image is used by both sides: when the two queues' families differ, make it for both
(`AddQueueFamily` of each, which makes it `CONCURRENT`, Lesson 59, Step 3); when they are the same, add none (one
family named twice is refused). In `Setup`, log the line

    the clouds go to queue family 0, the sky to queue family 0: one queue

with each side's queue family, then `: two queues` when `HasAsyncComputeQueue()` is true and `: one queue` when it is
not. The line above is the course's GPU's, which has one queue family with one queue (Lesson 59, Step 1): there
`ComputeQueue()` is the graphics queue itself, and both sides' submissions go to one queue. On an AMD Radeon RX 9070
XT, whose family 1 computes without drawing, the line should read `the clouds go to queue family 1, the sky to queue
family 0: two queues`, and the clouds' image is made for both families. That was worked out from the code and from
the families that GPU reports; it was not run here.

## What it draws

- The **clouds**: an image of the app's own, 256 x 256, `R8G8B8A8_UNORM`, usage storage and sampled, written by
  `clouds.comp` every frame and sampled by `sky.frag`. It stays in `GENERAL`, where a storage image is written and
  where a sampled image may also be read.
- The **sky**: an image of the app's own, the target's size, `R8G8B8A8_UNORM`, usage colour attachment and transfer
  source, drawn by one triangle that covers it.
- The **target**: the sky, blitted onto it (whole image, `VK_FILTER_NEAREST`) by the frame's own submission.

## The three submissions of frame k

The timeline semaphore starts at 0. Frame k uses two values: **2k + 1**, the clouds are written, and **2k + 2**, the
sky has drawn.

1. **The clouds, on the compute side.** Its command buffer: the clouds' image from nothing (stage `NONE`, no access,
   `UNDEFINED`) to `COMPUTE_SHADER`, `SHADER_STORAGE_WRITE`, `GENERAL`; the compute pipeline; the set; the push
   constant, the time, `speed x k`; one dispatch of 32 x 32 groups. The submission waits for nothing and signals 2k + 1
   at `COMPUTE_SHADER`, the stage of the write it hands over.
2. **The sky, on the graphics side.** Its command buffer: the sky image from nothing to `COLOR_ATTACHMENT_OUTPUT`,
   `COLOR_ATTACHMENT_WRITE`, `COLOR_ATTACHMENT_OPTIMAL`; dynamic rendering of the sky image (load `DONT_CARE`, store),
   the graphics pipeline, the viewport and scissor of the target's size, the set, one draw of 3 vertices. The
   submission waits for 2k + 1 at `FRAGMENT_SHADER`, the stage that reads the clouds, and signals 2k + 2 at
   `ALL_COMMANDS`: after everything in it.
3. **The target, the frame's own** (`frame.Submit`, after the sky's on the same queue): a barrier on the sky image from
   `COLOR_ATTACHMENT_OUTPUT`, `COLOR_ATTACHMENT_WRITE`, `COLOR_ATTACHMENT_OPTIMAL` to `BLIT`, `TRANSFER_READ`,
   `TRANSFER_SRC_OPTIMAL`; the target from nothing to `BLIT`, `TRANSFER_WRITE`, `TRANSFER_DST_OPTIMAL`; the blit; the
   target to `frame.Target().FinalLayout()` (`TransitionImage`). `Frame::Submit` waits for no semaphore of yours, so the
   sky cannot be drawn in it; on the same queue as the sky's submission, a barrier is enough here.

Each side's command buffer is a `Commands::CommandBuffer` (Lesson 59), re-recorded every frame: `Reset`, `Begin`,
record, `End`; after its submission succeeds, `MarkSubmitted`. Both pools are resettable.

## Frame to frame

Before frame k (k > 0) records anything, the host waits for the timeline to reach 2(k - 1) + 2, the last frame's sky:
the sky signals after everything in it, and it waited for the clouds, so at that value both command buffers have run.
Then it marks both complete (`MarkComplete`) so that `Reset` may take them back. In `Cleanup`, log
`the timeline ends at N` with the timeline's value: 6 after three frames.

Each frame's work is four named steps, `RunSteps("Frame k", ...)`: `last frame`, `clouds`, `sky`, `target`; a failure
is logged once, with the step's name.

## The shaders

- `clouds.comp`: local size 8 x 8; set 0, binding 0: the clouds, `rgba8`, `writeonly image2D`; a push block of one
  float, `time`. Texel (x, y), uv = ((x + 0.5) / 256, (y + 0.5) / 256). The density is the sum of five octaves
  o = 0 to 4 of `amplitude x ValueNoise((uv x cells, time + 7o), cells)`, cells 4, 8, 16, 32, 64 and amplitude 0.5,
  0.25, ... (each octave twice the cells, half the amplitude). Stored as (density, density, density, 1).
  - `ValueNoise(p, cells)`: the lattice point i = floor(p), f = fract(p), u = f x f x (3 - 2f); the eight values
    `Lattice(i + (a, b, c), cells)` for a, b, c each 0 or 1, mixed by u on x, then on y, then on z.
  - `Lattice(c, cells)`: x and y wrapped into 0 to cells - 1 (so the noise repeats across the image's edge), then
    `Hash(wrapped x, wrapped y, c.z) / 65535`.
  - `Hash(p)`, all `uint`: h = p.x x 73856093 ^ p.y x 19349663 ^ p.z x 83492791; h ^= h >> 13; h *= 0x5bd1e995;
    h ^= h >> 15; return h & 0xffff.
- `sky.vert`: no inputs; one triangle, corners (-1, -1), (-1, 3), (3, -1) from `gl_VertexIndex`; uv = corner x 0.5 +
  0.5 out at location 0.
- `sky.frag`: set 0, binding 1: the clouds, `sampler2D`; uv in at location 0; colour out at location 0, alpha 1.
  Colours are the bytes the target stores, 0 to 1. The horizon is at uv.y = 0.68; the sun's middle at uv (0.72, 0.52).
  - Below the horizon, the **sea**: g = (uv.y - 0.68) / 0.32; `mix(low x 0.55, deep, sqrt(g))` plus a path of light,
    (1, 0.8, 0.5) x exp(-|uv.x - 0.72| x 30) x (1 - g) x 0.5.
  - Above it: h = (0.68 - uv.y) / 0.68 and the ray d = normalize((uv.x - 0.5) x 1.2, h x 0.9, 1). The **sky**
    `mix(low, zenith, pow(h, 0.55))`, plus (1, 0.85, 0.6) x exp(-s x 9) x 0.6 with s the distance from uv to the sun;
    then the **sun**, `mix(sky, (1, 0.97, 0.88), 1 - smoothstep(0.035, 0.040, s))`.
  - The **clouds**, on a layer one unit up: place = d.xz x (1 / d.y) x 0.45 + (0.3, 0.1); density = the clouds' red
    at place; cover = smoothstep(0.46, 0.70, density) x smoothstep(0, 0.25, h); the cloud's colour
    `mix((1, 0.92, 0.84), (0.52, 0.48, 0.60), smoothstep(0.55, 0.85, density))` plus (0.4, 0.25, 0.1) x
    exp(-s x 6), each channel at most 1; the pixel `mix(sky, cloud, cover)`.
  - zenith (0.16, 0.30, 0.62), low (0.98, 0.74, 0.52), deep (0.05, 0.12, 0.25).
- One set for both pipelines: binding 0 a storage image for the compute stage, binding 1 a combined image sampler for
  the fragment stage, both the clouds' view in `GENERAL`; the sampler linear, repeating on every axis.
- The compute pipeline: `clouds.comp`, the set's layout, a push range of 4 bytes for the compute stage. The graphics
  pipeline: `sky.vert` and `sky.frag`, one colour attachment of `R8G8B8A8_UNORM`, the set's layout; everything else the
  builder's default.
- The device: `GraphicsOperations()`, `ComputeOperations()`, `AsyncCompute()`, and the feature `timelineSemaphore`
  (`VkPhysicalDeviceTimelineSemaphoreFeatures`), required.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--speed S` | how far the clouds move along the noise's third axis each frame | 0.35 |

Try `--frames 30 --capture_frame 29`, or `--speed 0`. The checks run with the defaults and `--frames 3` (the spec's
`args` line), and read frame 2.

## The checks (`expected.spec`)

Stage 3, the compute shader:

- The clouds are written as a storage image

Stage 5, the picture of frame 2:

- The sky reaches the target
- A cloud covers the top left
- The clouds are this frame's

Stage 4 is where this lesson's mistakes show. On the course's GPU both sides' submissions go to one queue, which runs
them in the order they were submitted, so a missing or misplaced wait changes no pixel; the validation layer's
synchronization checks see it, and stage 4 stops on what they report. A barrier in the sky's command buffer in place of
the semaphore passes here (one queue: a barrier reaches back to the earlier submission) and is wrong on two queues;
and nothing here can see the host's wait for the last frame missing (the framework's own fence wait covers it). Nor
can it see `AsyncCompute()` left out, or the compute side given the graphics queue: here the two are one queue either
way. Write all of these as above, and check them by reading.

## Running it

```
RunApps.bat 70a
```

On a GPU with a compute family of its own the two sides run on two queues, and stage 4 is where a mistake of that path
would show, if the validation layer sees it. Every check should pass there as here; this app has not been run on such a
GPU.
