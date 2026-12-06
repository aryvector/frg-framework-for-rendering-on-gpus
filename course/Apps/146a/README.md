# App 146a: a thousand lights

Lesson 146, ReSTIR for direct light. A grey floor with four white balls under **1,024 coloured point lights**, hung
on a sunflower spiral above the middle, each light's colour the hue of its direction from the middle: the floor is a
wheel of colour, and every ball casts soft shadows of many colours. The scene is drawn twice side by side, 512 by 256,
each half a camera of its own on the same scene, with ray queries from a compute shader
([Lesson 126](../../lessons/126-ray-queries-from-a-compute-shader.html)). Both halves spend the same budget: **4
shadow rays a pixel**. They differ only in which lights the rays go to.

- On the **left**, **one light chosen uniformly** for each shadow ray, as
  [Lesson 140](../../lessons/140-next-event-estimation.html)'s next event estimation chose a lamp: each light with the
  chance 1 / 1,024, so a light that is seen counts 1,024 times its contribution. Most lights give a point little, so
  the left half is grainy.
- On the **right**, **resampled importance sampling**, ReSTIR's first half: for each shadow ray, 32 candidate lights,
  drawn uniformly, are offered to a **reservoir** ([Lesson 145](../../lessons/145-reservoir-storage.html)), each
  weighed by its **target**, the light's unshadowed contribution to this point, over its chance. The reservoir keeps
  one; only that one gets the shadow ray, and its contribution is weighed by the reservoir's `W`. The candidates cost
  no ray, so the right half has far less grain for the same rays.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::ThousandLights>(argc, argv)`.
- `Source/ThousandLights.hpp` and `Source/ThousandLights.cpp`: the class `Apps::ThousandLights`, derived from
  `FRG::Framework::App`: its options, its Setup (the device, the scene, the buffers, the pipeline) and its frame.
- `Source/Shaders/lights.comp`: both halves.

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

- The width must be twice the height (two square views), else Setup ends with `InvalidArgument`; so must
  `--samples 0` or `--candidates 0`.
- The **picture**: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source; written by `lights.comp`,
  blitted onto the target pixel for pixel.
- **The lights**: a host buffer of 1,024 `ThousandLights::Light`s, usage storage buffer. Logged:
  `1024 lights, B brightness in all`.
- One set layout for the compute stage: binding 0 a storage image (the picture), 1 an acceleration structure (the
  scene), 2 a storage buffer (the lights). One set.
- The groups: `Pipelines::DispatchFor` (Lesson 55) of the target's size in groups of 8 x 8, checked by
  `ValidateDispatch`. Logged: `X x Y groups of 8 x 8; N shadow rays a pixel; M candidates for each on the right`.
- One compute pipeline from `Shaders/lights.comp` with that layout and 16 bytes of push constants
  (`ThousandLights::Push`): `uint32_t frame, seed, samples, candidates`.
- **The frame**: the picture from `UNDEFINED` to `GENERAL`, the push constants, the dispatch, the picture to
  `TRANSFER_SRC_OPTIMAL`, the blit onto the target, the target to its final layout, and one submit.

```cpp
struct Light final       // 32 bytes, as the shader reads it
{
    float position[3];
    float brightness;    // the luminance of its intensity, 0.2126 r + 0.7152 g + 0.0722 b
    float intensity[3];  // the light it sends in every direction
    float padding;       // std430 starts a vec3 on 16 bytes, so the struct is 32
};
```

## The lights

Light i, from 0 to 1023:

- its radius from the middle `3 sqrt((i + 0.5) / 1024)`, its angle `2.39996323 i` radians (the golden angle: the
  sunflower spiral), its height `1 + 0.6 fract(0.7548777 i)`; so its position is
  `(radius cos(angle), height, radius sin(angle))`;
- its hue `h = fract(angle / 2 pi)`, its colour `clamp((|6h - 3| - 1, 2 - |6h - 2|, 2 - |6h - 4|), 0, 1)`, its
  intensity `0.06` times its colour, and its brightness the luminance of its intensity.

## The shader

`Source/Shaders/lights.comp` starts with these lines and constants:

```glsl
#version 460
#extension GL_EXT_ray_query : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;

struct Light
{
    vec3  position;
    float brightness;   // the luminance of its intensity
    vec3  intensity;    // the light it sends in every direction
    float padding;
};
layout(set = 0, binding = 2, std430) readonly buffer Lights { Light light[]; } lights;

layout(push_constant) uniform Push
{
    uint frame;        // this frame's index, for its random numbers
    uint seed;         // mixed into every pixel's random numbers
    uint samples;      // shadow rays a pixel, in each half
    uint candidates;   // lights a reservoir weighs, in the right half
} push;

const float kPi     = 3.14159265358979;
const uint  kLights = 1024u;

// The camera of each half: from kEye towards kLookAt.
const vec3  kEye     = vec3(0.0, 4.2, 4.6);
const vec3  kLookAt  = vec3(0.0, 0.0, 0.0);
const float kTanHalf = 0.68;   // the tangent of half the angle of view
const vec3  kSky     = vec3(0.02, 0.02, 0.05);

const vec3 kFloorAlbedo = vec3(0.5), kBallAlbedo = vec3(0.8);
const vec4 kBalls[4] = vec4[4](vec4(-1.3, 0.45, 0.3, 0.45), vec4(1.2, 0.35, -0.5, 0.35), vec4(0.2, 0.3, 1.4, 0.3),
                               vec4(-0.1, 0.4, -1.5, 0.4));   // centre, radius
```

- One invocation for each pixel; one outside the image returns. The right half uses the reservoir.
- **The camera**: `screen = ((x mod halfWidth, y) + 0.5) / (halfWidth, height) x 2 - 1`; `forward` from `kEye` to
  `kLookAt`, `right = normalize(cross(forward, (0, 1, 0)))`, `up = cross(right, forward)`; the ray from `kEye` along
  `normalize(forward + screen.x kTanHalf right - screen.y kTanHalf up)`, tMax 100. Nothing met: `kSky`. The floor
  (custom index 0): normal +y, `kFloorAlbedo`; ball i (custom index i): normal from `kBalls[i - 1]`, `kBallAlbedo`.
  Every shadow ray starts at `OffsetRayOrigin(p, n)`, Lesson 129's.
- **The random numbers**: `PixelRng(x, y, width, push.frame + 65536 x push.seed)`, Lesson 139's PCG, in GLSL.
- **A light's contribution**, if nothing is in the way: `albedo / pi x intensity x cos(theta) / d^2`, with `d` the
  way from the shadow rays' start to the light and `cos(theta) = n . d / |d|`; 0 when `cos(theta)` is 0 or below.
- **Its target**: `brightness x max(cos(theta), 0) / d^2`: the contribution's luminance without `albedo / pi`, which is
  the same for every light at this point.
- **The shadow ray**: from the start along `d / |d|`, tMax `|d| x (1 - 1e-4)`, just short of the light; the light is
  seen when it meets nothing.
- **Each shadow ray**, `samples` times. On the left: the light `min(floor(u x 1024), 1023)`; if its contribution is not
  0 and it is seen, add the contribution times 1024. On the right: a reservoir, empty; `candidates` times, a light
  drawn the same way, offered with the weight `target x 1024` and the next number (Lesson 145's `UpdateReservoir`:
  the weight added to the sum, then kept when `u x sum < weight`); then `FinalizeReservoir` (`W = sum / (count x
  target kept)`, 0 when nothing was kept); if `W > 0` and the kept light is seen, add its contribution times `W`.
- The pixel is the sum over `samples`, each channel at most 1.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--samples N` | shadow rays a pixel, in each half | 4 |
| `--candidates N` | lights a reservoir weighs for each shadow ray, in the right half | 32 |
| `--seed N` | mixed into every pixel's random numbers | 146 |

The checks run at 512 x 256 (`--width 512 --height 256`, the spec's `args` line).

## The checks (`expected.spec`)

Stage 3, the shader:

- Every ray query is run to its end

Stage 5, the picture:

- A reservoir's shadow rays leave less grain
- Lights chosen uniformly leave more grain
- The reservoir's W weighs the light it kept
- A light chosen uniformly counts 1,024 times
- Light falls off with cos(theta) over d squared
- The balls cast shadows

## Running it

```
RunApps.bat 146a
```
