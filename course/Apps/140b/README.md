# App 140b: many little lamps

Lesson 140, next event estimation, with many lights. A grey floor with three white balls, under 64 little lamps hung
in a grid of 8 by 8, 48 of them lit at a time, seen from straight above, twice side by side, 512 by 256. Every pixel's
light is estimated by next event estimation with **one lamp a sample**: a lamp chosen from the list of lit ones, a point
chosen on it, a shadow ray, and the sample divided by both chances, the lamp's and the point's.

- On the **left** the lamp is chosen **uniformly**: each of the 48 with the chance 1 / 48.
- On the **right** it is chosen **in proportion to its power**, by a running total of the lamps' weights and a binary
  search, as [Lesson 137](../../lessons/137-importance-sampling-in-practice.html) drew from a map's light. One lamp in
  seven is ten times as bright as the rest; chosen by power, the bright ones come up as often as they matter, and the
  right half has less grain than the left.

The lamps live in a **table of slots** that the shader reads by index, the slots handed out and taken back by
[Lesson 41](../../lessons/41-bindless-indexing.html)'s `BindlessIndexAllocator`. Every frame one column of lamps goes
out and another lights up: the lamps put out give their slots back, the lamps lit take slots, and a slot given back
is given out again one frame later. Each frame the app writes the list of lit lamps, their slots in the table, for the
shader.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::ManyLamps>(argc, argv)`.
- `Source/ManyLamps.hpp` and `Source/ManyLamps.cpp`: the class `Apps::ManyLamps`, derived from `FRG::Framework::App`:
  its options, its Setup (the device, the scene, the buffers, the pipeline), its lamps and its frame.
- `Source/Shaders/lamps.comp`: both halves.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's.

## The device, the scene, the buffers and the pipeline

- The device: as App 140a's, compute with the acceleration structure, deferred host operations and ray query
  extensions, and the features `accelerationStructure`, `rayQuery` and `bufferDeviceAddress`.
- **The scene**: two bottom levels, `Common::MakePlane(8, 1)` (the floor, x and z from -4 to 4 at y = 0) and
  `Common::MakeSphere(1, 48, 24)`; four instances: the floor as it is, custom index 0, and the ball scaled by 0.2 and
  moved to (-1, 0.2, 0.5), (0.5, 0.2, -1) and (1, 0.2, 1), custom indices 1, 2 and 3. The lamps are not in the scene:
  the shader knows them from the table, and no ray of it needs to meet one.
- The width must be twice the height, else Setup ends with `InvalidArgument`; so must `--samples 0`.
- The **picture**: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source, blitted onto the target.
- **The table**: a host buffer of 56 `ManyLamps::Lamp`s, usage storage buffer. 56 slots: 48 lamps lit, plus the 8
  changed a frame times the 1 frame in flight, as Lesson 41, Step 5 sizes a table. Logged: `a lamp table of 56 slots
  for 48 lamps lit and 8 changed a frame`.
- **The list**: a host buffer of one `ManyLamps::LightList`, usage storage buffer.
- One set layout for the compute stage: binding 0 a storage image (the picture), 1 an acceleration structure (the
  scene), 2 a storage buffer (the table), 3 a storage buffer (the list). One set.
- The groups: `DispatchFor` the target's size in groups of 8 x 8, checked by `ValidateDispatch`. Logged:
  `X x Y groups of 8 x 8; N lamps chosen a pixel`.
- One compute pipeline from `Shaders/lamps.comp` with that layout and 20 bytes of push constants (`ManyLamps::Push`):
  `uint32_t frame, seed, samples, count; float total`.

```cpp
struct Lamp final        // 32 bytes, as the shader reads it
{
    float centre[3];     // the middle of its square, which faces down
    float halfSide;
    float light[3];      // the light it sends, in each direction below it
    float weight;        // its power, as the choice by power weighs it: brightness times area
};
struct LightList final   // 512 bytes
{
    uint32_t slot[64];   // the first count entries: each lit lamp's slot in the table
    float    cdf[64];    // the running total of their weights, over the total: the last is 1
};
```

## The lamps

Fixture f, from 0 to 63, is column `c = f mod 8` and row `r = f / 8`:

- its centre `(-1.75 + 0.5 c, 0.55 + 0.1 ((3 r + 5 c) mod 4), -1.75 + 0.5 r)`, half its side 0.05;
- its light, one of five colours, number `(r + 2 c) mod 5` of `(1, 0.75, 0.45)`, `(1, 0.5, 0.15)`, `(1, 0.35, 0.5)`,
  `(0.25, 0.85, 0.8)`, `(0.6, 0.4, 1)`, times 120 when `f mod 7` is 3 and 12 otherwise;
- its weight, the light's brightness `0.2126 r + 0.7152 g + 0.0722 b` times its area, `4 x halfSide^2`.

**The frames.** The allocator is `BindlessIndexAllocator(56, 1)`: the framework waits for every frame before the next
(Lesson 37), so it has 1 frame in flight. Frame 0 lights columns 0 to 5. Every later frame k first puts out column
`(k - 1) mod 8`, then lights column `(k + 5) mod 8`, so after frame k columns k to k + 5 are lit, counted round the
eight. Lighting a lamp: `Acquire` a slot (none: the frame ends with `OutOfMemory`, `the lamp table is full: no slot
for lamp F`), write the lamp into the table at that slot, keep the slot beside the fixture. Putting one out: `Release`
its slot (refused: `InvalidArgument`) and forget it. Then the list: every lit fixture in order 0 to 63, its slot, and
the running total of the weights; then every running total divided by the total. Write the list, flush both buffers,
log `frame K: 48 lamps lit, P slots waiting`. Record and submit the frame (the picture from `UNDEFINED` to `GENERAL`,
the dispatch, the picture to `TRANSFER_SRC_OPTIMAL`, the blit onto the target, the target to its final layout), and
after the submit call `EndFrame` once.

## The shader

`Source/Shaders/lamps.comp` starts with these lines and constants:

```glsl
#version 460
#extension GL_EXT_ray_query : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;

struct Lamp
{
    vec3  centre;
    float halfSide;
    vec3  light;    // the light it sends, in each direction below it
    float weight;   // its power, as the choice by power weighs it
};
layout(set = 0, binding = 2, std430) readonly buffer Table { Lamp lamp[]; } table;

layout(set = 0, binding = 3, std430) readonly buffer List
{
    uint  slot[64];   // each lit lamp's slot in the table
    float cdf[64];    // the running total of their weights, over the total: the last is 1
} list;

layout(push_constant) uniform Push
{
    uint  frame;     // this frame's index, for its random numbers
    uint  seed;      // mixed into every pixel's random numbers
    uint  samples;   // lamps chosen a pixel
    uint  count;     // lamps in the list
    float total;     // the sum of their weights
} push;

const float kPi = 3.14159265358979;

// Each half sees x and z from -2 to 2, from straight above.
const float kHalfView = 2.0;
const vec3  kFloorAlbedo = vec3(0.6), kBallAlbedo = vec3(0.8);
const vec3  kBalls[3] = vec3[3](vec3(-1.0, 0.2, 0.5), vec3(0.5, 0.2, -1.0), vec3(1.0, 0.2, 1.0));   // radius 0.2
```

- One invocation for each pixel; one outside the image returns. The right half chooses by power.
- **Where it looks**: `at = ((x mod halfWidth, y) + 0.5) / (halfWidth, height) x 2 - 1`, times `kHalfView`: the
  point (at.x, at.y) of the xz plane.
- **A lit lamp right above**, whose square holds that point in x and z: the pixel is the lamp's light divided by its
  largest channel, and nothing more.
- Else a ray from (at.x, 5, at.y) straight down, tMax 10. Nothing met: black. The floor (custom index 0): normal +y,
  `kFloorAlbedo`; ball i (custom index i + 1): normal from `kBalls[i - 1]`, `kBallAlbedo`. Every shadow ray starts at
  `OffsetRayOrigin(p, n)`, Lesson 129's.
- **The random numbers**, as App 140a: `PixelRng(x, y, width, push.frame + 65536 x push.seed)`, Lesson 139's.
- **Each sample**, `samples` times: a lamp from the first number. Uniformly: entry `min(floor(u x count), count - 1)`
  of the list, chance `1 / count`. By power: the first entry whose `cdf` is above u (a binary search), chance its
  lamp's weight over `push.total`. The lamp is `table.lamp[list.slot[entry]]`. A point on it, x and z each from a
  number of its own; `d`, `w`, `cos(theta) = n . w`, `cos(theta') = w.y`; nothing if either cosine is 0 or below, or
  if a shadow ray along `w`, tMax `d x (1 - 1e-4)`, meets anything; else add
  `albedo / pi x light x cos(theta) x cos(theta') x area / d^2 / chance`.
- The pixel is the sum over `samples`, each channel at most 1.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--samples N` | lamps chosen a pixel | 64 |
| `--seed N` | mixed into every pixel's random numbers | 140 |

The checks run at 512 x 256 for 4 frames (`--width 512 --height 256 --frames 4`, the spec's `args` line). Try
`--frames 9`: every column has been out once, and the slots have gone round.

## The checks (`expected.spec`)

No stage 3 checks. Stage 4 stops the run if the table runs out of slots (`OutOfMemory`). Stage 5, the picture:

- Lamps chosen by power leave less grain
- Lamps chosen uniformly leave more grain
- Lamps chosen by power are divided by their own chance
- Each lamp's light is weighed by its area and its cosines
- Light falls off with the distance squared
- The lamps put out are out
- The lamps lit in recycled slots shine

One mistake passes every check, and is wrong all the same: a slot given back handed out again in the same frame (0
frames in flight). Here the framework waits for each frame before the next, so no frame still reads the slot; with
frames in flight it would. Lesson 140, Step 7 has the runs.

## Running it

```
RunApps.bat 140b
```
