# App 142a: deep bounces in a mirror box

Lesson 142, Russian roulette. You stand inside a closed box whose six walls are glossy metal: five are sharp mirrors,
the floor is rough. A strip of light runs along each of the box's twelve edges, and a small ball of light hangs inside.
Every mirror shows the others, so the strips and the ball are seen again and again, further and further away: light
goes round this box for many bounces, and every wall gives back most of what reaches it. The scene is drawn twice side
by side, 512 by 256, each panel the same camera, every pixel's light estimated by paths of ray queries from a compute
shader ([Lesson 126](../../lessons/126-ray-queries-from-a-compute-shader.html)):

- On the **left**, every path **stops after its third wall**. Only the first few reflections are there; the deep ones
  are black.
- On the **right**, every path **goes on**: its first three walls are sure, and from then on each wall is played for by
  **Russian roulette**. The path goes on with a chance taken from its throughput, and a path that goes on is divided
  by that chance. Nothing is left out on average, and no path runs for ever.

At every wall a path reaches, the ball's light is found both ways, by a point chosen on the ball and by the direction
the wall's lobe chose, each weighed by the **balance heuristic**: multiple importance sampling, as
[Lesson 141](../../lessons/141-multiple-importance-sampling.html) did it. And the frames are averaged into one picture,
as [Lesson 138](../../lessons/138-accumulation-buffers.html)'s accumulation does it: 16 frames of 16 paths a pixel.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::MirrorBox>(argc, argv)`.
- `Source/MirrorBox.hpp` and `Source/MirrorBox.cpp`: the class `Apps::MirrorBox`, derived from
  `FRG::Framework::App`: its options, its Setup (the device, the scene, the pictures, the pipeline) and its frame.
- `Source/Shaders/mirrors.comp`: the two panels.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's.

## The device, the scene, the pictures, the pipeline and the frame

- The device: a queue that draws (on by default, and needed by the blit) and also dispatches, with the acceleration
  structure, deferred host operations and ray query extensions, and the features `accelerationStructure`, `rayQuery`
  and `bufferDeviceAddress`.
- **The scene**: two bottom levels and two instances in one top level.
  - The **box**: 24 corners, 4 a face, every coordinate -1 or 1, each face's corners in order round it, the faces in
    this order: the floor (y = -1), the ceiling (y = 1), left (x = -1), right (x = 1), back (z = -1), front (z = 1).
    Its indices are 4f + 0, 1, 2 and 4f + 0, 2, 3 for face f, so triangles 2f and 2f + 1 are face f. Its instance is
    the identity, custom index 0.
  - The **ball**: `Common::MakeSphere(1, 32, 16)`; its instance scaled by 0.18 and moved to (0.3, 0.45, -0.35),
    custom index 1.
  - Logged: `the scene: a box of 12 triangles and a light, a top level of N bytes`.
- The width must be twice the height (two square panels), else Setup ends with `InvalidArgument`; so does
  `--samples 0`.
- The **picture**: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source; written by `mirrors.comp`,
  blitted onto the target pixel for pixel.
- The **average**: the target's size, `R32G32B32A32_SFLOAT`, usage storage: every pixel's running mean, kept from frame
  to frame.
- One set layout for the compute stage: binding 0 a storage image (the picture), 1 a storage image (the average), 2 an
  acceleration structure (the scene). One set.
- The groups: `Pipelines::DispatchFor` (Lesson 55) of the target's size in groups of 8 x 8, checked by
  `ValidateDispatch`. Logged: `X x Y groups of 8 x 8; N paths a pixel a frame`.
- One compute pipeline from `Shaders/mirrors.comp` with that layout and 16 bytes of push constants
  (`MirrorBox::Push`): `uint32_t samples, seed, frame` and `float weight`.
- **The frame**:
  - The average's share: an `AccumulationKey` of the camera (`glm::perspective` of 90 degrees, square, near 0.01, far
    10, times `glm::lookAt` from (0, -0.1, 0.92) to (0, -0.1, -1), up +y), the target's extent and `maxBounces` 3;
    `NextAccumulationFrame` of the app's `AccumulationState`, that key and `--samples`. The push constants: the samples,
    the seed, the frame's index and the step's weight.
  - The average: on a reset, from `UNDEFINED` to `GENERAL`; otherwise a barrier from the compute shader's storage
    writes to its storage reads and writes.
  - The picture from `UNDEFINED` to `GENERAL`; the pipeline, the set, the push constants, the dispatch; the picture to
    `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit; the target to its final
    layout; one `Submit`.

## The shader

`Source/Shaders/mirrors.comp` starts with these lines, the contract with the app, and these constants, which the checks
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
    uint  samples;   // paths a pixel in this frame
    uint  seed;      // mixed into every pixel's random numbers
    uint  frame;     // this frame's number: new random numbers every frame
    float weight;    // this frame's share of the average
} push;

const float kPi = 3.14159265358979;

// The camera of each panel: at kEye, looking along -z, 90 degrees from top to bottom.
const vec3  kEye     = vec3(0.0, -0.1, 0.92);
const float kTanHalf = 1.0;

// The box's faces, in the app's order: floor, ceiling, left, right, back, front. Each one's normal points into the
// box; each is a glossy metal of Lesson 39's model, with its own colour at normal incidence and its own roughness:
// the floor rough, the other five sharp mirrors.
const vec3  kNormal[6]    = vec3[6](vec3(0, 1, 0), vec3(0, -1, 0), vec3(1, 0, 0), vec3(-1, 0, 0), vec3(0, 0, 1), vec3(0, 0, -1));
const vec3  kF0[6]        = vec3[6](vec3(0.9, 0.9, 0.9), vec3(0.9, 0.9, 0.9), vec3(0.95, 0.75, 0.45),
                                    vec3(0.5, 0.75, 0.95), vec3(0.92, 0.92, 0.92), vec3(0.92, 0.92, 0.92));
const float kRoughness[6] = float[6](0.4, 0.06, 0.06, 0.06, 0.06, 0.06);

// Along each of the box's twelve edges, a strip of light on the walls: a point within kStrip of two faces glows.
const float kStrip      = 0.03;
const vec3  kStripLight = vec3(0.6, 1.2, 2.0);

// The light: a ball, custom index 1.
const vec3  kLightAt     = vec3(0.3, 0.45, -0.35);
const float kLightRadius = 0.18;
const vec3  kLightLight  = vec3(14.0, 12.6, 9.8);

// How a path ends: the left panel after its third wall; the right panel goes on, three walls sure, then roulette.
const int kSureWalls = 3;
const int kMostWalls = 256;   // a guard: no path is longer
```

- One invocation for each pixel (x, y); one outside the image's size returns. The panel is x over half the width:
  0 stopped after three walls, 1 Russian roulette.
- **The random numbers**: Lesson 139's PCG in GLSL (`PcgHash`, `NextUint`, `NextFloat` from the top 24 bits, the state
  passed `inout`); each pixel's state is `PixelRng(x, y, width, PcgHash(push.seed) + push.frame)`.
- **A path**, `samples` times a pixel: the camera's ray from `kEye` through a random point of the pixel in its panel,
  `screen = ((x - panel x panelWidth, y) + (u, u')) / (panelWidth, height) x 2 - 1`, the direction
  `normalize(screen.x kTanHalf, -screen.y kTanHalf, -1)`. Radiance 0, throughput 1. Every ray query is opaque, cull
  mask 0xFF, tMin 0, tMax 100. The ball met straight from the camera: its `kLightLight`, and the path ends.
- **At each wall** (the committed custom index 0), numbered from 1: its face is the primitive index over 2, its normal,
  colour and roughness from the tables; the point `p`, and the next ray's origin `OffsetRayOrigin(p, n)`, Lesson 129's,
  ported to GLSL (as Lesson 132's apps port it).
  - **The strip**: if two of `p`'s coordinates are at least `1 - kStrip` in size, radiance plus throughput times
    `kStripLight`.
  - **The ball, from a point on it**: `z = 1 - 2u`, the angle `2 pi u'`, the outward normal
    `o = (sqrt(1 - z^2) cos, z, sqrt(1 - z^2) sin)`, the point `kLightAt + kLightRadius o`; from the origin `d^2` and
    the direction `w`; `cos(theta) = n.w`, `cos(theta') = o.(-w)`. If either is 0 or below, nothing. Else
    `f kLightLight cos(theta) / (p_light + p_lobe)`, both pdfs of `w`, times the throughput. No shadow ray: nothing in
    the box stands between a wall and the side of the ball that faces it.
  - **The next direction, from the lobe**: Lesson 39's specular model (`a = roughness^2`, GGX's `D`, `G1(c) = c /
    (c (1 - k) + k)` with `k = (roughness + 1)^2 / 8`, `F = f0 + (1 - f0)(1 - h.v)^5`, `f = D G1(n.l) G1(n.v) F /
    max(0.001, 4 (n.l)(n.v))`); the facet normal `h` at `cos(theta_h) = sqrt((1 - u) / (1 + (a^2 - 1) u))` and the
    angle `2 pi u'` about the normal (Duff and others' basis); `l = reflect(-v, h)`. If `n.l` is 0 or below, the path
    ends. Else the throughput times `f (n.l) / p_lobe`, `p_lobe = D (n.h) / (4 (h.v))`, and the ray along `l`.
  - **The ball, along the lobe's direction**: if that ray meets the ball at `t`, radiance plus throughput times
    `kLightLight p_lobe / (p_lobe + p_light)`, with `p_light = t^2 / (cos(theta') 4 pi r^2)` from the point it met;
    the path ends.
  - **How a path ends**: on the left, after wall 3. On the right, after every wall from wall 3 on: the chance of going
    on is the throughput's largest channel, at most 0.95; a new number at or above it ends the path; a path that goes
    on has its throughput divided by it. At most `kMostWalls` walls.
- **The average**: this frame's estimate is the paths' radiance over `samples`. With `push.weight` 1 (a reset) it is
  the average; otherwise `average + (estimate - average) x weight`. Stored in the average; the picture is
  `1 - exp(-average)`, a channel at a time.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--samples N` | paths a pixel in each frame | 16 |
| `--seed N` | mixed into every pixel's random numbers | 142 |

The checks run at 512 x 256 and 16 frames (`--width 512 --height 256 --frames 16`, the spec's `args` line). Try
`--frames 64` and watch the right panel's grain fall.

## The checks (`expected.spec`)

Stage 3, the shader: Every ray query is walked through the scene. Stage 5, the picture:

- The left panel stops every path after its third wall
- Russian roulette keeps the deep reflections, at their right brightness
- MIS lights the floor under the ball, in the left panel
- MIS lights the floor under the ball, in the right panel
- Sixteen frames averaged leave the floor smooth

Lesson 142, Step 7 has every mistake measured, and the ones no check can see.

## Running it

```
RunApps.bat 142a
```
