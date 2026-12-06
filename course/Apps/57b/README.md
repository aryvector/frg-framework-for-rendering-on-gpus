# App 57b: a histogram poster

Lesson 57, workgroups and shared memory. A compute pass paints a sunset; a second counts its pixels into 64 bins of
brightness, each group in shared memory first, then into one buffer; a graphics pipeline draws the bins as bars under
the picture; and a sweep of sizes checks the count against the CPU's, case by case, one tile a case. It also uses two
older lessons: [21](../../lessons/21-pipeline-builder.html) (the bars: a graphics pipeline, its vertex input one count
an instance) and [54](../../lessons/54-testing-sweeps-and-edge-cases.html) (a sweep of sizes chosen at the edges of a
group, each case checked and reported).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Poster>(argc, argv)`.
- `Source/Poster.hpp` and `Source/Poster.cpp`: the class `Apps::Poster`, derived from `FRG::Framework::App`: its
  Setup, its frames, and `Poster::Count`, the CPU's count.
- `Source/Shaders/paint.comp`, `histogram.comp`, `bars.vert` and `bars.frag`: the painting, the count and the bars.

## What it draws

The poster is 512 x 512 (the target must be at least that; the app refuses a smaller one, `InvalidArgument`):

- The **paper**: the whole target cleared to `EDE3D0`.
- The **picture**: an image of the app's own, 470 x 250 (neither a multiple of 16), `R8G8B8A8_UNORM`, usage storage
  and transfer source, painted once in Setup by `paint.comp` (its groups, `DispatchFor` of 470 x 250 for 16 x 16,
  checked with `ValidateDispatch` before anything is recorded, Lesson 55; then one `ImmediateSubmit`: the picture to
  `GENERAL`, the dispatch, then a memory barrier from the compute shader's storage writes to all commands' memory
  reads, for the later submissions that read it), then left in `GENERAL`; blitted each frame onto the paper at
  (21, 16), at its own size, after a barrier from the paper's clear.
- The **panel**: 470 x 160 at (21, 280), cleared to `1B1E2B` by the rendering that draws the bars.
- The **bars**: one a bin, in the chart, the viewport and scissor of 448 x 150 at (32, 285). Bin k's bar is the 6
  pixels from 32 + 7k across, rising from the chart's bottom; its height is `min(sqrt(count) / 128, 1)` of the
  chart's 150 rows (a count of 16384 fills it). Its colour mixes (0.42, 0.36, 0.85) and (1.0, 0.82, 0.35) by k / 63.
- The **tiles**: one a case of the sweep, 50 x 36, case c at (21 + 60c, 452): `2E9E5B` when the GPU's 64 bins equal
  the CPU's, `D62828` when any differs, `4C566A` before the sweep has run. Each tile is cleared by a rendering of its
  own area, with no draw: a rendering's load op `CLEAR` clears its render area, and only that.

## The picture (`paint.comp`)

Local size 16 x 16, one invocation a pixel; set 0, binding 0: the picture, `rgba8`, `writeonly image2D`. For pixel
(px, py), with x = (px + 0.5) / 470 and y = (py + 0.5) / 250:

- the sky: `mix((0.10, 0.12, 0.36), (1.0, 0.56, 0.26), pow(clamp(y / 0.66, 0, 1), 1.6))`;
- plus the sun's glow, `(1.0, 0.62, 0.30) × 0.55 × exp(-d / 0.12)`, with d the length of
  `((x - 0.68) × 470 / 250, y - 0.50)`; and where d < 0.085, the sun itself, (1.0, 0.96, 0.80), in place of both;
- three ranges of hills, far to near, k = 0, 1, 2: below the ridge of range k at x (call it `Ridge(k, x)`),
  `base[k] - height[k] × (sin(x × waves[k] + k) + 0.5 sin(x × waves[k] × 2.3 + 1.7k))`, with base
  (0.58, 0.70, 0.84), height (0.07, 0.06, 0.05) and waves (9, 13, 7), the colour (0.55, 0.30, 0.42),
  (0.30, 0.15, 0.30), (0.11, 0.06, 0.15), each over the one before;
- plus a grain, `((Hash(px + 4096 py) & 255) / 255 - 0.5) × 6 / 255`, added to each channel, with `Hash` the PCG hash
  (Jarzynski and Olano, 2020): `state = v * 747796405 + 2891336453;
  word = ((state >> ((state >> 28) + 4)) ^ state) * 277803737; return (word >> 22) ^ word`, 32-bit unsigned.

## The count (`histogram.comp`)

- Local size 16 x 16. Set 0, binding 0: the picture, `rgba8`, `readonly image2D`; binding 1: a std430 buffer of
  `uint counts[64]`. Push constants: `uvec2 size`, the area counted, from (0, 0).
- A pixel's bin is `(r + g + b) / 12`, of its stored bytes (0 to 255 each): 0 to 63.
- Each group: `shared uint bins[64]`. Invocations 0 to 63 set them to 0; `barrier()`; each invocation whose pixel is
  inside the area adds 1 to its bin with `atomicAdd`; `barrier()`; invocations 0 to 63 each add one bin, when it is not
  0, into `counts` with `atomicAdd`. Every invocation reaches both barriers: one past the area's edge counts nothing,
  and does not return.
- The C++ side, each count: `vkCmdFillBuffer` of the counts with 0; a barrier from the fill's write to the shader's
  reads and writes; the pipeline, the set, the size pushed; `DispatchFor` of the area's size for 16 x 16, rounded up.
- The counts buffer: `Resources::HostBuffer` of 64 zeros, usage storage, vertex and transfer destination.

## The bars

- `Source/Shaders/bars.vert` and `bars.frag`. The counts buffer is vertex binding 0, stride 4,
  `VK_VERTEX_INPUT_RATE_INSTANCE`; attribute 0, `VK_FORMAT_R32_UINT`, `uint count`. One draw: 6 vertices (two
  triangles, from `gl_VertexIndex`), 64 instances (`gl_InstanceIndex` is the bin).
- The pipeline: `Pipelines::GraphicsPipelineBuilder`, the two shaders, the binding and the attribute, cull mode none,
  one colour attachment of the target's format; drawn inside `vkCmdBeginRendering`, with the target in
  `COLOR_ATTACHMENT_OPTIMAL`.
- Each frame counts the whole picture again, then a barrier from the shader's writes to the vertex input's reads,
  then draws.

## The sweep

In Setup, after the painting: the picture read back once (`Resources::ReadBack`, Lesson 26), then for each case, in
this order: 1 x 1, 15 x 15, 16 x 16, 17 x 17, 1 x 250, 470 x 1, 33 x 47, 470 x 250: one count of that area, waited for
(`ImmediateSubmit`), with a barrier to the host's read; the 64 counts compared, exactly, with the CPU's count of the
same pixels from the read-back bytes (`Poster::Count`); the verdict kept and the case logged:
`case 17 x 17: counted 289 of 289, 0 of 64 bins differ`.

## Options

None of its own: the standard options only. The checks run with the defaults.

## The checks (`expected.spec`)

Stage 3, the shader `histogram.comp`: **Each pixel is counted with an atomic add**, and **The bins are zeroed before
anyone counts, and counted before anyone reads them**.

Stage 5, the poster:

- The picture is painted and on the poster
- The tallest bar reaches its count
- Above the tallest bar is the panel
- The sun has its bar
- Case 1 x 1: one pixel, one group
- Case 15 x 15: less than a group
- Case 16 x 16: exactly one group
- Case 17 x 17: one past a group
- Case 1 x 250: one column
- Case 470 x 1: one row
- Case 33 x 47: neither side a multiple
- Case 470 x 250: the whole picture

Stage 4 is where a barrier done wrong shows: RunApps runs the app with validation and synchronization validation on,
and stops on any validation error or synchronization hazard (layer 1.3.275 names one `SYNC-HAZARD-...`, layer
1.4.357 writes `... hazard detected`). Stage 3 sees a missing barrier only when both are missing; when one is, the
sweep's tiles caught it on the course's GPU. Three mistakes passed every stage there, measured: the add into the
buffer done with `+=` instead of `atomicAdd` (right in three runs, though nothing orders the groups' adds), no barrier
from the count to the bars' vertex input, and no barrier after the painting (the synchronization checks reported
neither). Write all three as this README says, and check them by reading.

## Running it

```
RunApps.bat 57b
```
