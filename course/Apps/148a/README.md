# App 148a: the carousel

Lesson 148, temporal and spatial reuse: this app is the **temporal** half. A grey floor and four white balls under
**1,024 coloured point lights**, seen by a camera that circles the middle of the floor a little each frame and then
stands still. Each panel spends **one shadow ray a pixel a frame**, and every pixel keeps its reservoir
([Lesson 145](../../lessons/145-reservoir-storage.html)) from one frame to the next: this frame's 8 fresh candidates are
**combined** with what the same surface kept last frame. The camera moves, so "the same surface" is not "the same
pixel": last frame's pixel is found by **reprojection**, as
[Lesson 147](../../lessons/147-reprojection-and-its-failures.html) found it, with its off-screen test and its depth
test. The random numbers are [Lesson 139](../../lessons/139-random-numbers-per-pixel.html)'s PCG, new in every pixel
and every frame. 768 by 256, three square panels of the same view:

| Left: **no reuse** | Middle: **temporal reuse** | Right: **how much history** each pixel holds |
|---|---|---|
| the 8 fresh candidates alone, one shadow ray | the same fresh reservoir combined with last frame's, one shadow ray | the combined count M, on a ramp from dark blue (no history) through magenta to gold |

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Carousel>(argc, argv)`.
- `Source/Carousel.hpp` and `Source/Carousel.cpp`: the class `Apps::Carousel`, derived from `FRG::Framework::App`:
  its options, its Setup (the device, the scene, the buffers, the pipeline) and its frame.
- `Source/Shaders/carousel.comp`: all three panels.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's.

## The device, the scene, the buffers, the pipeline and the frame

- The device: compute, with the acceleration structure, deferred host operations and ray query extensions, and the
  features `accelerationStructure`, `rayQuery` and `bufferDeviceAddress`.
- **The scene**: two bottom levels, `Common::MakePlane(12, 1)` (the floor, x and z from -6 to 6 at y = 0) and
  `Common::MakeSphere(1, 48, 24)`; five instances: the floor as it is, custom index 0, and the ball scaled and moved to
  each of the four balls below, custom indices 1 to 4. The lights are points: they are not in the scene.

| Custom index | Centre | Radius |
|---|---|---|
| 1 | (-1.3, 0.45, 0.3) | 0.45 |
| 2 | (1.2, 0.35, -0.5) | 0.35 |
| 3 | (0.2, 0.3, 1.4) | 0.3 |
| 4 | (-0.1, 0.4, -1.5) | 0.4 |

- The width must be three times the height (three square panels), else Setup ends with `InvalidArgument`; so must
  `--candidates 0`.
- The **picture**: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source; written by
  `carousel.comp`, blitted onto the target pixel for pixel.
- **The lights**: a host buffer of 1,024 `Carousel::Light`s, usage storage buffer.
- **The camera**: a host buffer of one `Carousel::Camera`, usage uniform buffer, written and flushed at the start of
  every frame (one frame in flight: last frame's work is done by then).
- **The reservoirs**: `PathTracing::PlanReservoirBuffers` (Lesson 145) of the view, the target's height by its height:
  two parts of one 16-byte reservoir a pixel, `totalBytes` in all; device-local, usage storage buffer. **The depths**:
  two parts of one `float` a pixel, the same way. Frame f writes part `f % 2` of each and reads part `(f + 1) % 2`,
  which frame f - 1 wrote. Logged: `2 parts of 65536 reservoirs, 2097152 bytes`.
- One set layout for the compute stage: binding 0 the camera (uniform buffer), 1 the picture (storage image,
  `GENERAL`), 2 the scene, 3 the lights, 4 the reservoirs, 5 the depths (storage buffers). One set.
- The groups: `Pipelines::DispatchFor` (Lesson 55) of the view, the height by the height, in groups of 8 x 8, checked
  by `ValidateDispatch` (a problem ends Setup with `NotSupported`). Logged:
  `32 x 32 groups of 8 x 8; 8 fresh candidates a pixel a frame; 3 degrees a frame for 6 frames`.
- One compute pipeline from `Shaders/carousel.comp` with that layout and no push constants.
- **The camera's path**: frame f's eye is `(4.6 sin a, 3.2, 4.6 cos a)` with `a = min(f, turns) x step` degrees,
  looking at (0, 0, 0) with up (0, 1, 0): `Common::Perspective` with a vertical field of view of 60 degrees, aspect 1,
  near 0.1 and far 100, times `Common::LookAt`. The buffer gets this frame's view-projection matrix, its inverse, last
  frame's view-projection matrix (on frame 0, this frame's), the eye, the frame's index, the seed, the candidates, and
  `hasHistory`, 0 on frame 0 and 1 after. The app keeps each frame's matrix as the next frame's "last frame".
- **The frame**: a memory barrier from the compute shader's storage writes to its storage reads and writes (last
  frame's dispatch wrote the part this frame reads, and read the part it writes); the picture from `UNDEFINED` to
  `GENERAL`; the dispatch; the picture to `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to
  `TRANSFER_DST_OPTIMAL`; the blit; the target to its final layout; one `Submit`.

```cpp
struct Light final       // 32 bytes, as the shader reads it
{
    float position[3];
    float brightness;    // the mean of its intensity's red, green and blue
    float intensity[3];  // the light it sends in every direction
    float padding;       // std430 starts a vec3 on 16 bytes, so the struct is 32
};

struct Camera final      // 224 bytes, std140, as the shader reads it
{
    glm::mat4 viewProjection, inverseViewProjection, previousViewProjection;
    glm::vec4 eye;
    uint32_t  frame, seed, candidates, hasHistory;
};
```

## The lights

Light i, from 0 to 1023: its radius from the middle `3 sqrt((i + 0.5) / 1024)`, its angle `2.39996323 i` radians,
its height `1 + 0.6 fract(0.7548777 i)`, so its position is `(radius cos(angle), height, radius sin(angle))`; its hue
`h = fract(angle / 2 pi)`, its colour `clamp((|6h - 3| - 1, 2 - |6h - 2|, 2 - |6h - 4|), 0, 1)`, its intensity
`0.035` times its colour, and its brightness the mean of its intensity's red, green and blue.

## The shader

`Source/Shaders/carousel.comp` starts with these lines:

```glsl
#version 460
#extension GL_EXT_ray_query : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, std140) uniform Camera
{
    mat4 viewProjection;           // this frame's camera: world to clip
    mat4 inverseViewProjection;    // clip to world
    mat4 previousViewProjection;   // last frame's camera: world to clip
    vec4 eye;                      // this frame's eye; w unused
    uint frame;                    // this frame's index
    uint seed;                     // mixed into every pixel's random numbers
    uint candidates;               // fresh candidates a pixel a frame
    uint hasHistory;               // 0 on the first frame
} camera;

layout(set = 0, binding = 1, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 2) uniform accelerationStructureEXT scene;

struct Light
{
    vec3  position;
    float brightness;   // the mean of its intensity's red, green and blue
    vec3  intensity;    // the light it sends in every direction
    float padding;
};
layout(set = 0, binding = 3, std430) readonly buffer Lights { Light light[]; } lights;

// Lesson 145's GpuReservoir, 16 bytes: the kept light, the sum of the weights, the count M, and W.
struct StoredReservoir
{
    uint  light;
    float weightSum;
    uint  count;
    float W;
};
layout(set = 0, binding = 4, std430) buffer Reservoirs { StoredReservoir r[]; } reservoirs;   // two parts
layout(set = 0, binding = 5, std430) buffer Depths { float d[]; } depths;                     // two parts
```

- One invocation for each pixel of the view, `size` the picture's height; one outside the view returns. Its index is
  `y x size + x`; this frame's part starts at `(frame % 2) x size x size`, last frame's at
  `((frame + 1) % 2) x size x size`.
- **The camera's ray** through the pixel's centre: `ndc = (pixel + 0.5) / size x 2 - 1`, the point
  `inverseViewProjection x (ndc, 1, 1)` divided by its w, the direction from the eye to it, normalised; tMax 100.
  Nothing met: the sky, `(0.02, 0.02, 0.05)` in the left and middle panels, black on the right, and an empty reservoir
  and a depth of 0 stored (no surface matches a depth of 0). The floor: normal +y, albedo 0.5; ball i: the normal from
  its centre, albedo 0.8. Every shadow ray starts at `OffsetRayOrigin(p, n)`, Lesson 129's.
- **A light's contribution**, if nothing is in the way: `albedo / pi x intensity x cos(theta) / d^2`, 0 when
  `cos(theta)` is 0 or below; its **target**: `brightness x max(cos(theta), 0) / d^2`; the **shadow ray** from the
  start towards the light, tMax `|d| x (1 - 1e-4)`.
- **The fresh reservoir**: the stream `PixelRng(x, y, size, frame + 65536 x seed)`; `candidates` times, a light
  `min(floor(u x 1024), 1023)` offered with the weight `target x 1024` and the next u (Lesson 145's
  `UpdateReservoir`: the sum and the count grow, and the light is kept when `u x sum < weight`); then
  `FinalizeReservoir` (`W = sum / (count x target kept)`, 0 when nothing was kept).
- **Temporal reuse**, Lesson 145's `CombineReservoirs`: an empty reservoir; into it the fresh one, with the next u;
  then, with the u after that (drawn whether or not it is used), last frame's, when there is one:
  - last frame's clip position of the point, `previousViewProjection x (p, 1)`; its pixel
    `floor((clip.xy / clip.w x 0.5 + 0.5) x size)`;
  - used only when `hasHistory` is 1, that pixel is inside the view, and the depth stored there by last frame is within
    1% of `clip.w`, the point's depth in last frame's view;
  - its count cut to at most 20 frames' candidates, `20 x candidates`, and its light offered with the weight
    `target here x W x count` (the target of its light at this point), then the counts added.
  Then `FinalizeReservoir`. Combining puts other's light in as one candidate standing for all the candidates it saw.
- Stored in this frame's part: the combined reservoir (light, sum, count, W), and the point's depth in this frame's
  view, the w of `viewProjection x (p, 1)`.
- **The panels**, each colour clamped to 0 to 1: left, the fresh reservoir's light, one shadow ray, times its W (0 if
  W is 0 or the light is not seen); middle, the same for the combined reservoir; right, `t = min(count / (20 x
  candidates), 1)` on the ramp `(0.05, 0.1, 0.4)` to `(0.7, 0.15, 0.55)` for t from 0 to 0.5, then to
  `(1.0, 0.85, 0.35)` at 1.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--step D` | how far round the camera moves each frame, in degrees | 3 |
| `--turns N` | frames the camera turns for; then it stands still | 6 |
| `--candidates N` | fresh candidate lights a pixel a frame | 8 |
| `--seed N` | mixed into every pixel's random numbers | 148 |

The checks run 16 frames at 768 x 256 (the spec's `args` line) and read the last.

## The checks (`expected.spec`)

Stage 5, the picture:

- Temporal reuse leaves less grain
- Without reuse the left panel stays grainy
- Reuse keeps the floor's brightness
- Every frame draws new candidates
- What came into view has no history yet
- The floor a ball uncovered starts again
- The floor finds its history

Some mistakes pass every check, and are wrong all the same: Lesson 148, Step 6 has the runs.

## Running it

```
RunApps.bat 148a
```
