# App 150b: checked against a reference

Lesson 150, ReSTIR for indirect light, **checked**. The same kind of room as App A, with no box: a white floor,
ceiling and back wall, a red wall and a green wall, one square lamp under the ceiling, and a **glass ball** standing
in front, through which the camera sees the room upside down, bent by
[Lesson 143](../../lessons/143-refraction-and-caustics.html)'s law. The picture is **the light that bounced once**,
nothing else, found two ways. Then the two are compared, and the reservoirs themselves are checked by
[Lesson 149](../../lessons/149-reservoir-validation.html)'s `ValidateReservoirs`. 768 by 256, three square panels:

| Left: **ReSTIR** | Middle: **the reference** | Right: **the difference**, and five tiles |
|---|---|---|
| one bounce a frame, kept in a reservoir and reused from last frame and from 3 neighbours, with the Jacobian | 8 plain bounces a pixel a frame, no reuse, averaged over every frame so far | grey where the two agree; each 8 by 8 block shows its ReSTIR mean less its reference mean, four times as bright |

A ReSTIR picture is noisy, and one picture cannot say whether it is right on average. The reference is slow and
simple and has nothing to get wrong in reuse: it averages many plain bounces. Where ReSTIR is right on average, the
difference panel is grey; where it is biased, it is not. Along the bottom of the difference panel, **five tiles**, one
for each of Lesson 149's five rules: the app reads last frame's reservoirs back and runs `ValidateReservoirs` on them.
Green: no reservoir broke the rule; red: at least one did; grey: nothing checked yet (the first frame).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::ReferenceCheck>(argc, argv)`.
- `Source/ReferenceCheck.hpp` and `Source/ReferenceCheck.cpp`: the class `Apps::ReferenceCheck`, derived from
  `FRG::Framework::App`: its options, its Setup (the device, the room, the buffers, the pipeline), its check of the
  reservoirs and its frame.
- `Source/Shaders/check.comp`: both passes and all three panels.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's.

## The device, the room, the buffers, the pipeline and the frame

- The device: compute, with the acceleration structure, deferred host operations and ray query extensions, and the
  features `accelerationStructure`, `rayQuery` and `bufferDeviceAddress`.
- **The room**: one bottom level, `Common::MakePlane(1, 1)`; six instances, as App A's but with no box: custom index 0
  the floor, 1 the ceiling, 2 the back wall, 3 the red wall, 4 the green wall (the same transforms as App A's) and 5
  the lamp (`ReferenceCheck::kSurfaces`, 5: a sample point lies on one of the five sides of the room, never on the
  lamp). The **glass ball** is not in the scene: centre `(0.3, 0.52, 0.2)`, radius 0.5, index of refraction 1.5; the
  shader meets it by solving for it, and only camera rays do, so it casts no shadow and bounces pass through it.
- The width must be three times the height and the height a multiple of 8 (each 8 x 8 group is one block of the
  difference panel), else Setup ends with `InvalidArgument`; so must `--samples 0`.
- The **picture**: as App A's.
- **The reservoirs**, three parts as App A's, each reservoir in two halves: the **headers**, one
  `PathTracing::GpuReservoir` (Lesson 145's 16 bytes: the side of the room its point lies on, the sum, the count, `W`)
  a pixel a part, in **host-cached** memory, since the CPU reads them back; and the **sample points**, 48 bytes a pixel
  a part (the point, its normal, its light), device-local. **The surfaces**: 32 bytes a pixel, device-local. **The
  sums**: 32 bytes a pixel, device-local: the reference's running sum and ReSTIR's. Logged:
  `3 parts of 65536 reservoirs: headers of 16 bytes, sample points of 48; the running sums`.
- One set layout for the compute stage: binding 0 the picture, 1 the room, 2 the headers, 3 the sample points, 4 the
  surfaces, 5 the sums. One set.
- The groups: `Pipelines::DispatchFor` of the view, in groups of 8 x 8, checked by `ValidateDispatch`. Logged:
  `32 x 32 groups of 8 x 8, two passes a frame; 3 neighbours; the reference 8 bounces a pixel a frame`.
- One compute pipeline from `Shaders/check.comp` with that layout and 44 bytes of push constants,
  `ReferenceCheck::Push`: the pass, the frame's index, the seed, the neighbours, the samples, `checked` (0 until a
  frame's reservoirs have been checked) and `problems[5]`, how many reservoirs broke each of Lesson 149's rules.
- **At the start of each frame from frame 1 on**: invalidate the headers, then `ValidateReservoirs` on the part last
  frame's results went to, `1 + (f - 1) % 2`, every pixel's header, with 5 sides (`kSurfaces`) and a cap of 20
  (`kCap`). The five counts in `ReservoirHealth`'s order (`notFinite`, `negative`, `lightOutOfRange`, `countOverCap`,
  `weightWithoutCount`) go into `problems`, and `checked` becomes 1. Logged:
  `frame 30: 65536 reservoirs checked, 0 bad`.
- **The frame**: as App A's, two passes with the barriers, and after them one more barrier, from the compute shader's
  storage writes to the host's reads (`VK_PIPELINE_STAGE_2_HOST_BIT`, `VK_ACCESS_2_HOST_READ_BIT`): the CPU reads the
  headers at the start of next frame.

## The shader

`Source/Shaders/check.comp` starts with these lines:

```glsl
#version 460
#extension GL_EXT_ray_query : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;

struct Header        // Lesson 145's GpuReservoir
{
    uint  surface;   // the side of the room the point lies on, 0 to 4
    float weightSum;
    uint  count;
    float W;
};
struct SamplePoint
{
    vec4 point;
    vec4 normal;
    vec4 radiance;   // the light leaving the point towards the pixel
};
layout(set = 0, binding = 2, std430) buffer Headers { Header h[]; } headers;                  // three parts
layout(set = 0, binding = 3, std430) buffer SamplePoints { SamplePoint s[]; } samplePoints;   // three parts

struct Surface
{
    vec4 point;    // w: 1 for a point of the room, 0 for none
    vec4 normal;   // w: what it is, its custom index; -1 for the sky
};
layout(set = 0, binding = 4, std430) buffer Surfaces { Surface s[]; } surfaces;

struct Sums
{
    vec4 reference;   // the reference's bounces' light, and how many bounces
    vec4 restir;      // ReSTIR's estimates, and how many frames
};
layout(set = 0, binding = 5, std430) buffer Running { Sums s[]; } sums;

layout(push_constant) uniform Push
{
    uint pass_;
    uint frame;
    uint seed;
    uint neighbours;
    uint samples;
    uint checked;
    uint problems[5];
} push;
```

- One invocation for each pixel of the view, as App A's; the same stream of random numbers, in the order written here.
- **The camera's path** from the eye `(0, 1, 3.4)` through the pixel's centre, as App A's ray, up to 8 times: the room
  traced to tMax 100 and the ball solved for (its nearer crossing beyond 1e-4); if the ball is nearer, the ray is bent
  there by Snell's law with GLSL's `refract`: the normal turned to the side the ray comes from, the ratio
  `1 / 1.5` going in and `1.5` coming out; if `refract` gives nothing, total internal reflection, `reflect`. The new
  ray starts 1e-4 past the crossing on the side it goes to. The first point of the room it meets is the pixel's.
- Normals and albedos as App A's. **The light leaving a point** (both ways use this same estimate): one lamp point
  (a, b), one shadow ray, `albedo / pi x Le x cos x cos' / d^2 x area`.
- **Pass 0**: the fresh reservoir, the bounce (r, phi), and temporal reuse, all as App A's; the side the point lies
  on, its custom index, kept with the point. Stored at part 0. Then **the reference**: `samples` cosine-weighted
  bounces (r, phi; then a, b for each that meets a side of the room), each `albedo here x L`, summed and added, with
  their number, to the pixel's running sum (on frame 0, started from nothing).
- **Pass 1**: spatial reuse, as App A's, with the Jacobian; its count cut to 20; stored at this frame's part. ReSTIR's
  estimate is added to its running sum; its mean and the reference's mean are the pixel's two values.
- **The panels**: left, this frame's ReSTIR estimate; middle, the reference's mean; each times 3, clamped, raised to
  1 / 2.2; the lamp white and the sky black. Right: each 8 x 8 group writes its 64 ReSTIR means and 64 reference means
  into shared memory, waits at a `barrier()`, and every pixel of it shows `0.5 + 4 x 3 x (ReSTIR's mean - the
  reference's mean)` over the block, clamped. The tiles: rule k's tile is the 24 x 24 square at
  `(8 + 32k, 224)` of the right panel: `(0.4, 0.4, 0.4)` until `checked`, then `(0.1, 0.75, 0.25)` if `problems[k]`
  is 0, else `(0.9, 0.12, 0.1)`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--seed N` | mixed into every pixel's random numbers | 150 |
| `--neighbours N` | neighbours each pixel takes in | 3 |
| `--samples N` | the reference's bounces a pixel a frame | 8 |

The checks run 32 frames at 768 x 256 (the spec's `args` line) and read the last.

## The checks (`expected.spec`)

Stage 5, the picture:

- ReSTIR agrees with the reference
- The reference is smooth
- Tile 0: no reservoir holds a number that is not finite
- Tile 2: every reservoir's point lies on a side of the room
- Tile 3: no reservoir counts more than 20 candidates
- The glass bends the camera's rays

Some mistakes pass every check, and are wrong all the same: Lesson 150, Step 6 has the runs.

## Running it

```
RunApps.bat 150b
```
