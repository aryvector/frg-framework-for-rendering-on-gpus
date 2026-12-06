# App 152a: the denoised path trace

Lesson 152, spatiotemporal filtering: a path trace with **one sample a pixel a frame**, made smooth in two ways. A grey
floor and three coloured balls under a square lamp and a blue sky, seen by a camera that circles them 2 degrees a frame.
Each pixel **averages its samples over time**, on the same surface: the camera moves, so last frame's pixel is found by
**reprojection**, as [Lesson 147](../../lessons/147-reprojection-and-its-failures.html) found it, with its off-screen
test and its depth test. Beside the average, each pixel keeps the mean of its samples' brightness and of its square,
and so knows its **variance**, how noisy it is. Then [Lesson 151](../../lessons/151-the-denoiser-pass.html)'s a-trous
filter, five passes with the gaps of Lesson 151's plan, guided by depth and normal; and the same again, **guided by the
noise too**: a neighbour that differs from this pixel by more than its noise explains counts for little, so the blur
stops at a shadow's edge, which depth and normal cannot see. 1280 by 256, five square panels of the same view:

| 1: **one frame** | 2: **the average over time** | 3: **Lesson 151's filter** | 4: **guided by the noise too** | 5: **the history** |
|---|---|---|---|---|
| this frame's sample | each pixel's samples averaged on the same surface | panel 2 filtered by depth and normal | panel 2 filtered by depth, normal and brightness | how many frames each pixel's average holds, dark blue (none) through magenta to gold (10 or more) |

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Denoised>(argc, argv)`.
- `Source/Denoised.hpp` and `Source/Denoised.cpp`: the class `Apps::Denoised`, derived from `FRG::Framework::App`:
  its options, its Setup (the device, the scene, the images, the pipelines) and its frame.
- `Source/Shaders/trace.comp`: the sample, the history and the first panel.
- `Source/Shaders/filter.comp`: one a-trous pass, of either filter.
- `Source/Shaders/show.comp`: panels 2 to 5.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's.

## The device, the scene, the images, the pipelines and the frame

- The device: compute, with the acceleration structure, deferred host operations and ray query extensions, and the
  features `accelerationStructure`, `rayQuery` and `bufferDeviceAddress`.
- **The scene**: two bottom levels, `Common::MakePlane(40, 1)` (the floor, x and z from -20 to 20 at y = 0) and
  `Common::MakeSphere(1, 64, 32)`; four instances: the floor as it is, custom index 0, and the ball scaled and moved to
  each of the three balls below, custom indices 1 to 3. The lamp is not in the scene.

| Custom index | Centre | Radius | Albedo |
|---|---|---|---|
| 0 (the floor) | | | (0.6, 0.6, 0.6) |
| 1 | (-1.1, 0.7, 0.2) | 0.7 | (0.80, 0.25, 0.20) |
| 2 | (0.9, 0.5, -0.7) | 0.5 | (0.25, 0.70, 0.30) |
| 3 | (0.7, 0.35, 1.2) | 0.35 | (0.25, 0.40, 0.85) |

- The width must be five times the height (five square panels), else Setup ends with `InvalidArgument`.
- The **picture**: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source; blitted onto the target
  pixel for pixel.
- **The plan**: `PathTracing::PlanDenoiser` (Lesson 151) of one panel, the height by the height, 5 passes: its
  `stepWidths` are the gaps, 1, 2, 4, 8 and 16. Logged: `5 passes, gaps 1 to 16; 2752512 bytes as planned`.
- **The denoiser's images**, each a panel's size, usage storage, in the plan's formats, two of each kind, part 0 and
  part 1: the history (the average colour, `R16G16B16A16_SFLOAT`), the moments (`R32G32_SFLOAT`), the history's length
  (`R16_UINT`), the depth (`R32_SFLOAT`) and the normal (`R16G16_SNORM`, octahedral). Frame f writes part `f % 2` and
  reads part `(f + 1) % 2`, which frame f - 1 wrote. Then two ping-pong pairs, `R16G16B16A16_SFLOAT`: Lesson 151's
  filter's (plain ping, plain pong) and the noise-guided filter's (ping, pong). The plan counts one of each kind and
  one pair; this app keeps last frame's too, and a second pair.
- **The camera**: a host buffer of one `Denoised::Camera`, usage uniform buffer, written and flushed at the start of
  every frame (one frame in flight: last frame's work is done by then).
- One set layout for the compute stage: binding 0 the camera (uniform buffer), 1 the scene, 2 the picture, 3 to 7 this
  frame's history, moments, length, depth and normal, 8 to 12 last frame's five in the same order, 13 and 14 plain ping
  and plain pong, 15 and 16 ping and pong (storage images, `GENERAL`). Two sets: set k for the frames that write part k.
- The groups: `Pipelines::DispatchFor` (Lesson 55) of one panel in groups of 8 x 8, checked by `ValidateDispatch` (a
  problem ends Setup with `NotSupported`).
- Three compute pipelines with that layout: `Shaders/trace.comp` and `Shaders/show.comp` with no push constants, and
  `Shaders/filter.comp` with 12 bytes of push constants, one `Denoised::FilterPass`.
- **The camera's path**: frame f's eye is `(0, 0.5, 0) + (5.5 sin a, 2.3, 5.5 cos a)` with `a = f x step` degrees,
  looking at (0, 0.5, 0) with up (0, 1, 0): `Common::Perspective` with a vertical field of view of 50 degrees, aspect
  1, near 0.1 and far 100, times `Common::LookAt`. `Perspective` takes its field of view in radians, and `sin` and
  `cos` their angle: turn both from degrees with `glm::radians`. The buffer gets this frame's view-projection matrix,
  its inverse, last frame's view-projection matrix (on frame 0, this frame's), the eye, the frame's index, the seed,
  and `hasHistory`, 0 on frame 0 and 1 after. The app keeps each frame's matrix as the next frame's "last frame".
- **The frame**: on frame 0 only, every denoiser image from `UNDEFINED` to `GENERAL` (they keep what they hold from
  then on); the picture from `UNDEFINED` to `GENERAL`; a memory barrier from the compute shader's storage writes to its
  storage reads and writes; then, with this frame's set, the trace, a barrier, ten filter passes, each pushed
  `{i, stepWidths[i], 0}` for i from 0 to 4 and then `{i, stepWidths[i], 1}`, each followed by a barrier, and the show
  pass; the picture to `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit; the
  target to its final layout; one `Submit`.

```cpp
struct Camera final        // 224 bytes, std140, as the shaders read it
{
    glm::mat4 viewProjection, inverseViewProjection, previousViewProjection;
    glm::vec4 eye;
    uint32_t  frame, seed, hasHistory, padding;
};

struct FilterPass final    // 12 bytes of push constants
{
    uint32_t iteration;    // 0 to 4
    uint32_t gap;          // the plan's stepWidths[iteration]
    uint32_t byNoise;      // 0: Lesson 151's filter; 1: guided by the noise too
};
```

## The shaders

Each shader's first lines: `#version 460`, `trace.comp` also `#extension GL_EXT_ray_query : require`; then
`layout(local_size_x = 8, local_size_y = 8) in;`, the bindings it uses as the set layout above gives them, with these
formats: the picture `rgba8`, the history and the four ping-pong images `rgba16f`, the moments `rg32f`, the length
`r16ui` (a `uimage2D`), the depth `r32f`, the normal `rg16_snorm`; the camera block in the order of `Denoised::Camera`;
in `filter.comp` the push constants in the order of `Denoised::FilterPass`. One invocation for each pixel of one panel,
`size` the picture's height; one outside the panel returns.

**`trace.comp`**: the sample, the history, the filters' input, and panel 1.

- **The camera's ray** through the pixel's centre: `ndc = (pixel + 0.5) / size x 2 - 1`, the point
  `inverseViewProjection x (ndc, 1, 1)` divided by its w, the direction from the eye to it, normalised; tMax 100;
  opaque, cull mask 0xFF. Nothing met: the sky, radiance `(0.30, 0.42, 0.65)`: the history and both pings get the sky's
  colour (variance 0), the moments, the length, the depth and the normal 0, and panel 1 the sky. The floor: normal +y;
  ball i: the normal from its centre. Every other ray starts at `OffsetRayOrigin(p, n)`, Lesson 129's.
- **The sample**: the stream `PixelRng(x, y, size, frame + 65536 x seed)` (Lesson 139). Two numbers u: a point on the
  lamp, `(1.6, 3.4, -1.2) + ((u1 - 0.5) x 1.2, 0, (u2 - 0.5) x 1.2)`, a 1.2 by 1.2 square facing down, radiance
  `(22, 18, 13)`; if `cos(here) = n . l` is above 0 and a shadow ray towards it (tMax the distance x `(1 - 1e-4)`) meets
  nothing, the sample gets `albedo / pi x radiance x cos(here) x l.y x 1.2^2 / d^2`. Two more u: a direction of the sky
  drawn by the cosine, `r = sqrt(u3)`, `phi = 2 pi u4`, `r cos(phi) T + r sin(phi) B + sqrt(1 - u3) n` (T and B two unit
  vectors at right angles to n and to each other); if a ray along it (tMax 100) meets nothing, the sample gets
  `albedo x sky`. Panel 1 is the sample.
- **The guides**: the depth, the w of `viewProjection x (p, 1)`; the normal, Lesson 97's octahedral encoding.
- **The history**: last frame's clip position of the point, `previousViewProjection x (p, 1)`; its pixel
  `floor((clip.xy / clip.w x 0.5 + 0.5) x size)`; used only when `hasHistory` is 1, that pixel is inside the panel,
  and the depth last frame stored there is within 1% of `clip.w`. Then `n` is the length stored there, else 0.
- **The averages**: the brightness `b = 0.2126 r + 0.7152 g + 0.0722 b` of the sample. With n = 0, the average is the
  sample and the moments are `(b, b^2)`. Otherwise `alpha = max(1 / (n + 1), 0.2)`, and last frame's average and
  moments (at that pixel) are each mixed towards the sample and `(b, b^2)` by alpha. Stored: the average, the moments,
  and the length `n + 1`.
- **The filters' input**, plain ping and ping: the average, and in alpha the variance, `max(m2 - m1^2, 0)` of the
  moments; but 1 when the history holds fewer than 4 frames, where it cannot tell yet.

**`filter.comp`**: one a-trous pass. Iteration i reads its filter's ping and writes its pong when i is even, the other
way round when it is odd (`byNoise` 0: plain ping and plain pong; 1: ping and pong).

- A pixel whose depth is 0 (the sky) is copied as it is.
- **The depth gradient**: across, the smaller of the depth changes to the left and the right neighbour (those inside the
  panel); down, the same with the neighbours above and below; the gradient is the larger of the two.
- **The taps**: q = the pixel + (dx, dy) x gap, dx and dy from -2 to 2; a tap outside the panel or on the sky is
  skipped. Its weight: `k[dx + 2] x k[dy + 2]` with Lesson 151's B3-spline `k = (1/16, 1/4, 3/8, 1/4, 1/16)`, times
  Lesson 151's `DepthWeight(z_p, z_q, gradient, |(dx, dy)| x gap)` with sigmaDepth 1, times `NormalWeight(n_p, n_q)`,
  `max(0, n_p . n_q)^128`; and with `byNoise` 1, times the **brightness weight**
  `exp(-|b_p - b_q| / (4 x sqrt(max(variance_p, 0)) + 1e-4))`, b the brightness of this pass's input at p and at q,
  variance_p the alpha of this pass's input at p.
- Written: the sum of weight x colour over the sum of the weights; and in alpha the sum of weight^2 x the tap's alpha
  over the square of the sum of the weights.

**`show.comp`**: panel 2 the history, panel 3 plain pong, panel 4 pong (five passes end in pong); panel 5
`t = min(length / 10, 1)` on the ramp `(0.05, 0.1, 0.4)` to `(0.7, 0.15, 0.55)` for t from 0 to 0.5, then to
`(1.0, 0.85, 0.35)` at 1. Every colour is clamped to 0 to 1, alpha 1.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--step D` | how far round the camera moves each frame, in degrees | 2 |
| `--seed N` | mixed into every pixel's random numbers | 152 |

The checks run 12 frames at 1280 x 256 (the spec's `args` line) and read the last.

## The checks (`expected.spec`)

Stage 5, the picture:

- Averaging over time leaves less grain
- The noise-guided filter smooths the floor
- The noise-guided filter keeps the shadow under the green ball
- A short history is filtered too
- Filtering keeps the floor's brightness
- Lesson 151's filter, reaching 125 pixels, blurs the green ball's shadow away
- Lesson 151's filter smooths the red ball
- Lesson 151's filter keeps the floor off the green ball
- The history follows the surface: no green trail
- Floor the red ball uncovered starts a new history
- The floor keeps its history

Some mistakes pass every check, and are wrong all the same: Lesson 152, Step 6 has the runs.

## Running it

```
RunApps.bat 152a
```
