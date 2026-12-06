# App 141a: Veach's plates

Lesson 141, multiple importance sampling. After Eric Veach's test scene: four glossy metal plates, sharp at the back and
rough at the front, under four round lights, small to large, each sending out the same power. The scene is drawn three
times side by side, 768 by 256, each panel the same camera, every pixel's light estimated with ray queries from a
compute shader ([Lesson 126](../../lessons/126-ray-queries-from-a-compute-shader.html)), 32 pairs of directions a pixel:

- On the **left**, **BRDF sampling**: both directions of a pair drawn from the plate's microfacet lobe, the GGX model
  of [Lesson 39](../../lessons/39-a-microfacet-brdf.html), as
  [Lesson 137](../../lessons/137-importance-sampling-in-practice.html)'s App A draws them. Sharp plates come out right;
  on the rough plates the small lights are seldom found: bright specks on black.
- In the **middle**, **light sampling**: both directions of a pair towards a point chosen on a light, as
  [Lesson 140](../../lessons/140-next-event-estimation.html) chose a point on its lamp, with a shadow ray. Rough plates
  come out right; in the sharp plates the large lights are seldom found by the narrow lobe: specks again.
- On the **right**, **multiple importance sampling**: one direction of each kind a pair, each divided by the sum of
  both strategies' pdfs at its own direction, the **balance heuristic**. Right and smooth on every plate.

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::VeachScene>(argc, argv)`.
- `Source/VeachScene.hpp` and `Source/VeachScene.cpp`: the class `Apps::VeachScene`, derived from
  `FRG::Framework::App`: its options, its Setup (the device, the scene, the picture, the pipeline) and its frame.
- `Source/Shaders/plates.comp`: the three panels.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's.

## The device, the scene, the picture, the pipeline and the frame

- The device: graphics, which `DeviceFeatureSet` asks for by default and the blit needs, and compute, with the
  acceleration structure, deferred host operations and ray query extensions, and the features
  `accelerationStructure`, `rayQuery` and `bufferDeviceAddress`.
- **The scene**: two bottom levels, `Common::MakePlane(2, 1)` (a square 2 wide in the xz plane, facing +y) and
  `Common::MakeSphere(1, 64, 32)`; eight instances in one top level, each with its own transform and custom index:

| Custom index | What | Its transform, applied to the square or the ball |
|---|---|---|
| 0 | the far plate, roughness 0.06 | scaled by (3.2, 1, 0.6), turned 20.3 degrees about x, moved to (0, 2, -1.4) |
| 1 | plate 1, roughness 0.13 | scaled by (3.2, 1, 0.6), turned 11.3 degrees about x, moved to (0, 1.55, 0.6) |
| 2 | plate 2, roughness 0.25 | scaled by (3.2, 1, 0.6), turned 5.8 degrees about x, moved to (0, 1.1, 2.6) |
| 3 | the near plate, roughness 0.4 | scaled by (3.2, 1, 0.6), turned 1.4 degrees about x, moved to (0, 0.65, 4.6) |
| 4 | the smallest light | scaled by 0.03, moved to (-3, 5, -3.5) |
| 5 | light 1 | scaled by 0.1, moved to (-1, 5, -3.5) |
| 6 | light 2 | scaled by 0.3, moved to (1, 5, -3.5) |
| 7 | the largest light | scaled by 0.9, moved to (3, 5, -3.5) |

  Each plate is 6.4 by 1.2. A positive turn about x takes +y towards +z, the camera's side: the plate's normal is
  (0, cos, sin) of its turn. Logged: `the scene: 8 instances, 4 plates and 4 lights, a top level of N bytes`.
- The width must be three times the height (three square panels), else Setup ends with `InvalidArgument`; so does
  `--samples 0`.
- The **picture**: the target's size, `R8G8B8A8_UNORM`, usage storage and transfer source; written by `plates.comp`,
  blitted onto the target pixel for pixel.
- One set layout for the compute stage: binding 0 a storage image (the picture), 1 an acceleration structure (the
  scene). One set.
- The groups: `Pipelines::DispatchFor` (Lesson 55) of the target's size in groups of 8 x 8, checked by
  `ValidateDispatch`. Logged: `X x Y groups of 8 x 8; N pairs of directions a pixel`.
- One compute pipeline from `Shaders/plates.comp` with that layout and 8 bytes of push constants
  (`VeachScene::Push`): `uint32_t samples, seed`.
- **The frame**: the picture from `UNDEFINED` to `GENERAL`; the pipeline, the set, the push constants, the dispatch;
  the picture to `TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the blit; the target
  to its final layout; one `Submit`.

## The shader

`Source/Shaders/plates.comp` starts with these lines, the contract with the app, and these constants, which the checks
depend on:

```glsl
#version 460
#extension GL_EXT_ray_query : require

layout(local_size_x = 8, local_size_y = 8) in;

layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;

layout(push_constant) uniform Push
{
    uint samples;   // pairs of directions a pixel: two rays each
    uint seed;      // mixed into every pixel's random numbers
} push;

const float kPi = 3.14159265358979;

// The camera of each panel: from kEye towards kTarget, x across the picture.
const vec3  kEye     = vec3(0.0, 7.0, 18.0);
const vec3  kTarget  = vec3(0.0, 1.9, 0.8);
const float kTanHalf = 0.25;   // the tangent of half the angle of view

// The plates, custom indices 0 to 3, far to near: each tilted about x, its normal (0, cos, sin) of the tilt; Lesson
// 39's roughness, sharp at the back and rough at the front; one metal for all.
const float kPlateTilt[4] = float[4](20.3, 11.3, 5.8, 1.4);   // degrees
const float kRoughness[4] = float[4](0.06, 0.13, 0.25, 0.4);
const vec3  kF0           = vec3(0.85, 0.85, 0.8);

// The lights, custom indices 4 to 7, small to large, each sending out the same power: radiance times area the same.
const int   kFirstLight     = 4;
const vec3  kLightAt[4]     = vec3[4](vec3(-3.0, 5.0, -3.5), vec3(-1.0, 5.0, -3.5), vec3(1.0, 5.0, -3.5), vec3(3.0, 5.0, -3.5));
const float kLightRadius[4] = float[4](0.03, 0.1, 0.3, 0.9);
const vec3  kLightLight[4]  = vec3[4](vec3(1071, 630, 189), vec3(34.02, 102.06, 34.02),
                                      vec3(3.78, 5.67, 9.45), vec3(1.12, 0.56, 0.42));
```

- One invocation for each pixel (x, y); one outside the image's size returns. The panel is x over a third of the
  width: 0 BRDF sampling, 1 light sampling, 2 MIS.
- **The camera's ray**: with `screen = ((x - panel x panelWidth, y) + 0.5) / (panelWidth, height) x 2 - 1`,
  `forward = normalize(kTarget - kEye)`, `right = (1, 0, 0)` and `up = cross(right, forward)`, the direction is
  `normalize(forward + screen.x kTanHalf right - screen.y kTanHalf up)` from `kEye`, tMax 100. Nothing met: black. A
  light met: its `kLightLight`. A plate met: the estimate below. Every channel stored is at most 1.
- **What a ray met**, from its custom index: a plate's normal is `(0, cos, sin)` of `radians(kPlateTilt[i])`; a
  light's centre and radius are `kLightAt` and `kLightRadius`.
- **The random numbers**: Lesson 139's PCG in GLSL (`PcgHash`, `NextUint`, `NextFloat` from the top 24 bits, the
  state passed `inout`); each pixel's state is `PixelRng(x, y, width, push.seed)`.
- **Every ray from a plate** starts at `OffsetRayOrigin(p, n)`, Lesson 129's, ported to GLSL (as Lesson 132's apps
  port it), with tMin 0. Every ray query is opaque, cull mask 0xFF.
- **The BRDF**, Lesson 39's specular part: `a = roughness^2`, `D = a^2 / (pi ((n.h)^2 (a^2 - 1) + 1)^2)`,
  `G1(c) = c / (c (1 - k) + k)` with `k = (roughness + 1)^2 / 8`, `F = kF0 + (1 - kF0)(1 - h.v)^5`,
  `f = D G1(n.l) G1(n.v) F / max(0.001, 4 (n.l)(n.v))`, every cosine at least 0.
- **A direction from the lobe**: `u` and `u'` the next two numbers; the facet normal `h` at `cos(theta_h) =
  sqrt((1 - u) / (1 + (a^2 - 1) u))` and the angle `2 pi u'` about the normal (Duff and others' basis, as Lesson 137);
  the direction `l = reflect(-v, h)`, `v` towards the eye. Its pdf is `D(n.h) (n.h) / (4 (h.v))`. If `n.l` is 0 or
  below it brings nothing back. Else the ray is traced to 100: a light met brings `f kLightLight[j] (n.l)`, anything
  else nothing.
- **A direction towards a light**: a light `j = min(int(4 u), 3)`, then a point uniform over its sphere,
  `z = 1 - 2 u`, the angle `2 pi u'`, its outward normal `o = (sqrt(1 - z^2) cos, z, sqrt(1 - z^2) sin)` and the point
  `kLightAt[j] + kLightRadius[j] o`. From the offset origin: `d^2`, `d`, the direction `w`, `cos(theta) = n.w`,
  `cos(theta') = o.(-w)`. Its pdf is `1 / 4 x d^2 / (cos(theta') 4 pi r^2)`. If either cosine is 0 or below, nothing;
  a shadow ray along `w` to `d (1 - 1e-4)` that meets anything, nothing; else `f kLightLight[j] cos(theta)`.
- **The pdf of a direction under the other strategy**, for MIS: of a lobe direction that met light `j` at distance `t`,
  the light's pdf above with `d = t` and `cos(theta')` from the point met; of a light direction, the lobe's pdf above.
- **A pair**, `samples` times a pixel: on the left two lobe directions, `(g1 / p1 + g2 / p2) / 2`, each over the lobe's
  pdf; in the middle two light directions, the same with the light's pdf; on the right one of each, `g1 / (p_lobe(w1) +
  p_light(w1)) + g2 / (p_lobe(w2) + p_light(w2))`, added, not halved. A sample divided by a pdf of 0 adds nothing. The
  estimate is the sum over the pairs over `samples`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--samples N` | pairs of directions a pixel: two rays each | 32 |
| `--seed N` | mixed into every pixel's random numbers | 141 |

The checks run at 768 x 256 (`--width 768 --height 256`, the spec's `args` line). Try `--samples 512` and compare the three panels.

## The checks (`expected.spec`)

Stage 3, the shader: Every ray query is walked through the scene. Stage 5, the picture:

- BRDF sampling finds the large light in the sharpest plate
- Light sampling seldom finds the sharpest plate's narrow lobe
- MIS finds the large light in the sharpest plate
- MIS leaves the large light in the sharpest plate smooth
- BRDF sampling seldom finds the small light in the roughest plate
- Light sampling weighs each point on a light by its distance, its cosine and the light's area
- MIS finds the small light in the roughest plate
- MIS leaves the small light in the roughest plate smooth

Two changes pass every check: Veach's power heuristic in place of the balance heuristic, which is right too; and no shadow ray, since nothing here stands between a plate and a light. The second is a mistake all
the same. Lesson 141, Step 7 has the runs.

## Running it

```
RunApps.bat 141a
```
