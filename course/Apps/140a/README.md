# App 140a: a small lamp in a Cornell box

Lesson 140, next event estimation. A Cornell box, two metres high, with a red wall on the left, a green wall on the
right, a white ball and a blue ball on its floor, and one small square lamp in its ceiling. The box is drawn twice side
by side, 512 by 256, each half a camera of its own on the same box, and every pixel is a path traced with ray queries
from a compute shader ([Lesson 126](../../lessons/126-ray-queries-from-a-compute-shader.html)), its light averaged over
16 frames.

- On the **left**, **brute force**: a path bounces from surface to surface in cosine-weighted directions, and adds the
  lamp's light only when a bounce happens to hit the lamp. The lamp is small, so few bounces do: the left half is
  speckled with white dots on black.
- On the **right**, **next event estimation**: at every bounce, before the bounce, a point is chosen on the lamp and a
  **shadow ray** ([Lesson 129](../../lessons/129-traced-shadow-integration.html)) asks whether the point can see it. If
  it can, the lamp's light is added, weighted as Lesson 140 works out. A bounce that hits the lamp then adds nothing:
  that light was counted already. The right half is smooth after the same work.

Both halves are averaged over the frames in a 32-bit float image, by the running average of
[Lesson 138](../../lessons/138-accumulation-buffers.html). The first 4 frames are a **preview**: they trace 1 bounce,
direct light only, and when the full paths start the average must be thrown away and started over.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::SmallLamp>(argc, argv)`.
- `Source/SmallLamp.hpp` and `Source/SmallLamp.cpp`: the class `Apps::SmallLamp`, derived from `FRG::Framework::App`:
  its options, its Setup (the device, the box, the images, the pipeline) and its frame.
- `Source/Shaders/box.comp`: the paths, both halves, and the average.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's.

## The device, the box, the images, the pipeline and the frame

- The device: compute, with the acceleration structure, deferred host operations and ray query extensions, and the
  features `accelerationStructure`, `rayQuery` and `bufferDeviceAddress`.
- **The box**: two bottom levels, `Common::MakePlane(2, 1)` (a square 2 wide in the xz plane, facing +y) and
  `Common::MakeSphere(1, 64, 32)`; eight instances in one top level, each with its own transform and custom index:

| Custom index | What | Its transform, applied to the square or the ball |
|---|---|---|
| 0 | the floor, white | none |
| 1 | the ceiling, white | turned half a turn about x, then moved to (0, 2, 0) |
| 2 | the back wall, white | turned a quarter turn about x, then moved to (0, 1, -1) |
| 3 | the left wall, red | turned a quarter turn back about z (minus pi / 2), then moved to (-1, 1, 0) |
| 4 | the right wall, green | turned a quarter turn about z, then moved to (1, 1, 0) |
| 5 | the lamp | scaled by 0.2 (a square 0.4 wide), then moved to (0, 1.98, 0) |
| 6 | the white ball | scaled by 0.45, then moved to (-0.4, 0.45, -0.35) |
| 7 | the blue ball | scaled by 0.3, then moved to (0.45, 0.3, 0.35) |

  The box's inside is x and z from -1 to 1, y from 0 to 2, open at the front (z = 1). Logged: `the box: 8 instances, a
  lamp 0.4 square at height 1.98, a top level of N bytes`.
- The width must be twice the height (two square views), else Setup ends with `InvalidArgument`; so must
  `--samples 0` or `--bounces 0`.
- The **picture**: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source; written by `box.comp`,
  blitted onto the target pixel for pixel. The **average**: the target's size, `R32G32B32A32_SFLOAT`, usage storage.
- One set layout for the compute stage: binding 0 a storage image (the picture), 1 a storage image (the average), 2 an
  acceleration structure (the scene). One set.
- The groups: `Pipelines::DispatchFor` (Lesson 55) of the target's size in groups of 8 x 8, checked by
  `ValidateDispatch`. Logged: `X x Y groups of 8 x 8; N paths a pixel a frame, B bounces after P preview frames`.
- One compute pipeline from `Shaders/box.comp` with that layout and 24 bytes of push constants (`SmallLamp::Push`):
  `uint32_t frame, seed, samples, bounces; float weight; uint32_t reset`.
- **The frame**: this frame's bounces are 1 for the frames before `--preview_frames`, then `--bounces`. An
  `AccumulationKey` with the target's extent and this frame's bounces goes to `PathTracing::NextAccumulationFrame`
  (Lesson 138) with the samples, which gives the weight and whether the average starts over; when it does, log
  `frame K: the average starts over, B bounce(s)`. Then: the average from `UNDEFINED` to `GENERAL` on frame 0, and on
  every later frame a memory barrier from the compute shader's storage writes to its storage reads and writes; the
  picture from `UNDEFINED` to `GENERAL`; the pipeline, the set, the push constants, the dispatch; the picture to
  `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit; the target to its final
  layout; one `Submit`.

## The shader

`Source/Shaders/box.comp` starts with these lines, the contract with the app, and these constants, which the checks
depend on:

```glsl
#version 460
#extension GL_EXT_ray_query : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1, rgba32f) uniform image2D average;
layout(set = 0, binding = 2) uniform accelerationStructureEXT scene;

layout(push_constant) uniform Push
{
    uint  frame;     // this frame's index, for its random numbers
    uint  seed;      // mixed into every pixel's random numbers
    uint  samples;   // paths a pixel this frame
    uint  bounces;   // bounces a path at most this frame: 1 is direct light only
    float weight;    // this frame's share of the average
    uint  reset;     // 1: this frame replaces the average
} push;

const float kPi = 3.14159265358979;

// The camera of each half: from kEye, looking along -z into the box through its open front.
const vec3  kEye     = vec3(0.0, 1.0, 3.5);
const float kTanHalf = 0.42;   // the tangent of half the angle of view

// The custom indices the app gave the instances.
const int kFloor = 0, kCeiling = 1, kBack = 2, kLeft = 3, kRight = 4, kLamp = 5, kBigBall = 6, kSmallBall = 7;

// The lamp: a square in the ceiling, facing down.
const float kLampHalf   = 0.2;    // x and z from -0.2 to 0.2
const float kLampHeight = 1.98;
const float kLampArea   = 4.0 * kLampHalf * kLampHalf;
const vec3  kLampLight  = vec3(60.0, 54.0, 45.0);

const vec3 kWhite = vec3(0.75), kRed = vec3(0.75, 0.15, 0.12), kGreen = vec3(0.15, 0.60, 0.20),
           kBlue = vec3(0.25, 0.40, 0.75);
const vec4 kBigBallAt = vec4(-0.4, 0.45, -0.35, 0.45), kSmallBallAt = vec4(0.45, 0.3, 0.35, 0.3);   // centre, radius
```

- One invocation for each pixel (x, y); one outside the image's size returns. The pixel is in the right half when x is
  at least half the width.
- **The camera's ray**: with `screen = ((x mod halfWidth, y) + 0.5) / (halfWidth, height) x 2 - 1`, the direction is
  `normalize((screen.x kTanHalf, -screen.y kTanHalf, -1))` from `kEye`, tMax 100. Nothing met: the estimate is 0 (the
  front is open). The lamp met: the estimate is `kLampLight`.
- **What a ray met**, from its custom index: the floor's normal is +y, the ceiling's -y, the back wall's +z, the left
  wall's +x, the right wall's -x (every normal into the box); a ball's is the point less its centre, made unit length.
  The walls are `kWhite` but the left `kRed` and the right `kGreen`; the white ball `kWhite`, the blue ball `kBlue`.
- **The random numbers**: Lesson 139's PCG in GLSL (`PcgHash`, `NextUint`, `NextFloat` from the top 24 bits, the
  state passed `inout`); each pixel's state is `PixelRng(x, y, width, push.frame + 65536 x push.seed)`.
- **Every ray** but the camera's starts at `OffsetRayOrigin(p, n)`, Lesson 129's, ported to GLSL (as Lesson 132's
  apps port it), with tMin 0. Every ray query is opaque, cull mask 0xFF.
- **A path**, `samples` times a pixel, from the camera's point: up to `bounces` times, (right half only) add the next
  event; then a cosine-weighted direction about the normal (Lesson 136: Duff and others' basis, `r` and `phi = 2 pi u`
  from the next two numbers), the path's throughput times the albedo, and the ray traced to 100. Nothing met: the
  path ends. The lamp met: in the left half only, and only when the direction's y is above 0 (the lamp's face), add
  the throughput times `kLampLight`; the path ends. Anything else: the path goes on from there.
- **The next event** at a point p with normal n and albedo: a point on the lamp, x and z each `-kLampHalf + 2
  kLampHalf u` from a number of its own, at `kLampHeight`; `toLamp` from the offset origin to it, `d` its length, `w`
  its direction; `cos(theta) = n . w`, `cos(theta') = w.y` (the lamp faces -y). If either is 0 or below, nothing. A
  shadow ray from the offset origin along `w`, tMax `d x (1 - 1e-4)`: if it meets anything, nothing. Else add the
  throughput times `albedo / pi x kLampLight x cos(theta) x cos(theta') x kLampArea / d^2`.
- **The estimate** is the sum over the samples, divided by `samples`. **The average**: when `reset` is 1 it is the
  estimate; else the average read from the image plus `(estimate - average) x weight`. Store it in the average, and in
  the picture with each channel at most 1.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--samples N` | paths a pixel a frame | 2 |
| `--bounces N` | bounces a path at most, after the preview | 2 |
| `--preview_frames N` | the first frames, drawn with 1 bounce, direct light only | 4 |
| `--seed N` | mixed into every pixel's random numbers | 140 |

The checks run at 512 x 256 for 16 frames (`--width 512 --height 256 --frames 16`, the spec's `args` line). Try
`--frames 256`, and compare the two halves.

## The checks (`expected.spec`)

Stage 3, the shader: Every ray query is walked through the scene. Stage 5, the picture:

- The floor in front is lit by next event estimation
- Next event estimation leaves little grain
- Brute force finds the lamp only by chance
- The blue ball casts a shadow
- The ceiling is lit by the walls, and the preview is thrown away
- Sixteen frames are averaged
- Only points the lamp faces are lit by it

Some mistakes pass every check, and are wrong all the same: a shadow ray run all the way to the point on the lamp
(on this GPU a few rays find the lamp there, and every lit region comes out at most 0.0006 darker, too little for any
check; another GPU's rounding may find it more often), and the reset ignored (the first frame of an average has the
weight 1, so `before + (estimate - before) x 1` is the estimate whenever `before` is a small finite number, as the fresh
image held here; an image from `UNDEFINED` may hold anything: a large value rounds the estimate away, an infinity or
NaN gives NaN), and the barrier
between one frame and the next left out (the framework waits for every frame before the next). Lesson 140,
Step 7 has the runs.

## Running it

```
RunApps.bat 140a
```
