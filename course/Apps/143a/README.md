# App 143a: a glass ball and its caustic

Lesson 143, refraction and caustics. A glass ball hangs a little above a tiled floor, lit by a ball of light up and
to the left. The glass bends the light that passes through it, as a lens does, and gathers it into a bright patch on
the floor, a **caustic**, in the middle of the ball's own shadow. Looking into the ball you see the floor behind it
bent and turned upside down, and on its top the light itself, reflected. Every pixel is path traced in a compute
shader, 1024 paths a pixel, 512 by 384; the ball, the floor and the light are worked out in the shader, with no
acceleration structure.

- At the **glass**, a path reflects or refracts, chosen at random with the chance F of Fresnel's reflection, its
  weight left alone: Snell's law for the direction, and Schlick's F from
  [Lesson 38](../../lessons/38-energy-conservation-and-fresnel.html), with F0 = ((n - 1) / (n + 1))^2 = 0.04, taken at
  the angle on the air side.
- At the **floor**, the light is found two ways: a point chosen on the light, and the floor's own cosine-weighted
  direction, each weighed by the **balance heuristic**: multiple importance sampling, as
  [Lesson 141](../../lessons/141-multiple-importance-sampling.html) did it. The glass stands in the way of a point on
  the light; the light that comes through it, the caustic, is found by the floor's own directions.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::GlassBall>(argc, argv)`.
- `Source/GlassBall.hpp` and `Source/GlassBall.cpp`: the class `Apps::GlassBall`, derived from
  `FRG::Framework::App`: its options, its Setup (the device, the picture, the pipeline) and its frame.
- `Source/Shaders/glass.comp`: the paths.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, and the app loads
the shader by this path.

## The device, the picture, the pipeline and the frame

- The device: one that can dispatch compute work (`ComputeOperations`); nothing else.
- `--samples 0` ends Setup with `InvalidArgument`.
- The **picture**: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source; written by `glass.comp`,
  blitted onto the target pixel for pixel (with `--window` the target, a swapchain image, has no storage usage).
- One set layout for the compute stage: binding 0, a storage image (the picture). One set.
- The groups: `Pipelines::DispatchFor` (Lesson 55) of the target's size in groups of 8 x 8, checked by
  `ValidateDispatch`. Logged: `X x Y groups of 8 x 8; N paths a pixel`.
- One compute pipeline from `Shaders/glass.comp` with that layout and 8 bytes of push constants
  (`GlassBall::Push`): `uint32_t samples, seed`.
- **The frame**: the picture from `UNDEFINED` to `GENERAL`; the pipeline, the set, the push constants, the dispatch;
  the picture to `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit; the target
  to its final layout; one `Submit`.

## The shader

`Source/Shaders/glass.comp` starts with these lines, the contract with the app, and these constants, which the checks
depend on:

```glsl
#version 460

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;

layout(push_constant) uniform Push
{
    uint samples;   // paths a pixel
    uint seed;      // mixed into every pixel's random numbers
} push;

const float kPi = 3.14159265358979;

// The camera: at kEye, looking at kLookAt, the top of the picture up; kTanHalf the tangent of half the angle of view,
// top to bottom.
const vec3  kEye     = vec3(0.0, 2.4, 4.4);
const vec3  kLookAt  = vec3(0.0, 0.55, 0.0);
const float kTanHalf = 0.40;

// The glass ball: index 1.5, and its reflectance square on, ((n - 1) / (n + 1))^2 (Lesson 38).
const vec3  kBallAt     = vec3(0.0, 0.9, 0.0);
const float kBallRadius = 0.6;
const float kGlass      = 1.5;
const float kF0         = 0.04;

// The light: a ball.
const vec3  kLightAt     = vec3(-1.3, 3.3, -1.0);
const float kLightRadius = 0.8;
const vec3  kLightLight  = vec3(19.0, 16.0, 11.8);

// The floor, y = 0: tiles of kTile, two colours. Above it all, a dim sky.
const float kTile  = 0.5;
const vec3  kTileA = vec3(0.80, 0.78, 0.74);
const vec3  kTileB = vec3(0.40, 0.44, 0.52);
const vec3  kSky   = vec3(0.050, 0.060, 0.090);

const float kNudge        = 1e-4;   // a new ray starts this far off the surface it leaves
const int   kMostSurfaces = 12;     // a guard: no path is longer
```

- One invocation for each pixel (x, y); one outside the image's size returns.
- **The camera**: forward from `kEye` to `kLookAt`, made of length 1; right, forward crossed with (0, 1, 0), of
  length 1; up, right crossed with forward. A ray through the point (x + u, y + u') of the pixel, u and u' new random
  numbers: `screen = (x + u, y + u') / (width, height) x 2 - 1`, the direction
  `normalize(forward + screen.x aspect kTanHalf right - screen.y kTanHalf up)`, aspect the width over the height.
- **The random numbers**: Lesson 139's PCG in GLSL (`PcgHash`, `NextUint`, `NextFloat` from the top 24 bits, the state
  passed `inout`); each pixel's state is `PixelRng(x, y, width, PcgHash(push.seed))`.
- **What a ray meets**: the nearest of the ball (the nearer root of the quadratic, or from inside the glass the
  farther one), the floor (y = 0, only for a ray going down) and the light (the nearer root). Inside the glass only the
  ball's far side can be met. Nothing: the sky, `kSky`. A tile: (x, z) over `kTile`, rounded down; `kTileA` where the
  two add up to an even number, `kTileB` where odd.
- **A path**, `samples` times a pixel: radiance 0, throughput 1, outside the glass, at most `kMostSurfaces`
  surfaces. A path that meets the light counts the light, `kLightLight` times the throughput, in full if it came
  straight from the camera or the glass; from the floor, times `pdfFloor / (pdfFloor + pdfLight)`. Then it ends.
- **At the floor** (normal (0, 1, 0), albedo the tile's colour):
  - **A point on the light**: `z = 1 - 2u`, the angle `2 pi u'`, the outward normal
    `o = (sqrt(1 - z^2) cos, z, sqrt(1 - z^2) sin)`, the point `kLightAt + kLightRadius o`; from the floor's point
    `d^2` and the direction `w`; `cos(theta) = n.w`, `cos(theta') = o.(-w)`. If either is 0 or below, nothing. If the
    glass ball is met along `w` nearer than the point, nothing. Else
    `albedo / pi x kLightLight x cos(theta) / (pdfLight + pdfFloor)`, times the throughput, with
    `pdfLight = d^2 / (cos(theta') 4 pi r^2)` and `pdfFloor = cos(theta) / pi`.
  - **The floor's own direction**: cosine-weighted (`r = sqrt(u)`, the angle `2 pi u'`, the local direction
    `(r cos, r sin, sqrt(1 - u))` about the normal, Duff and others' basis), its pdf `cos / pi` kept as `pdfFloor`, the
    throughput times the albedo; the next ray from the point plus `kNudge` along the normal.
- **At the glass**: the outward normal `(p - kBallAt) / kBallRadius`, turned round inside the glass, so that `n`
  faces the ray; `cos(i) = -d.n`; `eta`, the index on the incoming side over the far side's, 1 / 1.5 going in and 1.5
  coming out; `sin^2(t) = eta^2 (1 - cos^2(i))`.
  - At 1 or more there is no refracted ray: F is 1 (total internal reflection). Otherwise `cos(t) = sqrt(1 - sin^2(t))`
    and F is Schlick's, `kF0 + (1 - kF0)(1 - c)^5`, with c the cosine on the air side: `cos(i)` going in, `cos(t)`
    coming out.
  - A new number below F reflects: `d + 2 cos(i) n`, the next ray from the point plus `kNudge n`. Otherwise it
    refracts: `normalize(eta d + (eta cos(i) - cos(t)) n)`, the next ray from the point minus `kNudge n`, and the path
    is now on the other side of the glass. Either way the throughput is left as it is.
- **The pixel**: the paths' radiance added and divided by `samples`; the picture is `1 - exp(-x)`, a channel at a time,
  alpha 1.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--samples N` | paths a pixel | 1024 |
| `--seed N` | mixed into every pixel's random numbers | 143 |

The checks run at 512 x 384 (`--width 512 --height 384`, the spec's `args` line). Try `--samples 16`: the whole floor
grows grainy, and the caustic and the shadow round it most of all, speckled with bright dots: the paths that find the
light through the glass are the rare ones.

## The checks (`expected.spec`)

Stage 5, the picture:

- The floor in the light, found two ways and weighed by MIS
- The ball focuses the light into a caustic
- The light, reflected in the glass
- The ball casts a shadow round its caustic
- Light reflected inside the ball

Lesson 143, Step 7 has every mistake measured, and the ones no check can see.

## Running it

```
RunApps.bat 143a
```
