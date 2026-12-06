# App 130b: neon

Lesson 130, traced reflections. Eight **neon bars** stand at night over a **wet floor of four strips**, from glassy on
the left to rough on the right, drawn by a ray tracing pipeline. A rough floor does not have one mirror direction: it is
made of tiny facets, each a mirror turned a little its own way. So each floor pixel sends `--rays` rays, each mirrored
in a facet drawn from the strip's **microfacet lobe**, and averages what they see, each weighted by the BRDF over the
chance of drawing it. The bars' reflections run down the floor towards you, sharp on the glassy strip and smeared on
the rough ones. It also uses two older lessons: [39](../../lessons/39-a-microfacet-brdf.html) (the microfacet BRDF:
GGX's a, Smith's G with Karis's k, Schlick's F of `H . V`) and [124](../../lessons/124-hit-records-for-a-scene.html)
(hit records planned for every instance, geometry and ray type by `PlanHitRecords`, checked by `ValidateHitPlan`,
filled from `HitGroupsFor`, and each strip's roughness kept in its own record, found with `RecordFor`).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Neon>(argc, argv)`.
- `Source/Neon.hpp` and `Source/Neon.cpp`: the class `Apps::Neon`, derived from `FRG::Framework::App`: its option, its
  Setup and its frames.
- `Source/Shaders/camera.rgen`, `night.rmiss`, `floor.rchit`, `neon.rchit` and `seen.rchit`: the pipeline's five
  shaders.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, and stage 3 looks
for `Shaders/floor.rchit` by this path.

## The device

Compute; the extensions `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations` and
`VK_KHR_ray_tracing_pipeline`; the features `accelerationStructure`, `rayTracingPipeline` and Vulkan 1.2's
`bufferDeviceAddress`. `--rays 0` ends Setup before any device is made, `InvalidArgument`.

## The hit records (Lesson 124)

Two **ray types**: 0, the camera's rays; 1, the **lobe rays** a floor pixel sends. Every trace passes record stride 2
and record offset its ray type. Nine instances, in this order: the floor, whose bottom level holds 4 geometries, one a
strip, its records its own; then the eight bars, one geometry each, sharing one block of records (share key 1: eight
copies of one box, shaded one way). `PlanHitRecords` of those nine requests and 2 ray types; `ValidateHitPlan` (a
problem ends Setup, `InvalidArgument`). Logged:
`hit records: R for 9 instances and 2 ray types; the floor's at F, the bars' at B`.

## The scene

- The floor: one bottom level of four geometries, in order: strip g from x = (g - 2) x 2 to (g - 1) x 2, z from -8
  to 8, at y = 0, two triangles (corners (x0, -8), (x1, -8), (x0, 8), (x1, 8), indices 0, 2, 1 and 1, 2, 3 of each
  strip's four). One vertex buffer of all 16 `Common::Vertex3D`s and one index buffer of all 24 indices; strip g's
  geometry reads 6 indices from byte `g x 24` of it.
- A bar: `Common::MakeCube(1)`, its own bottom level.
- The instances through `MakeInstance`, each with the binding table offset the plan gives it: the floor, as it is,
  custom index 0; bar k (0 to 7) the cube scaled by (0.18, 2.4, 0.18), moved to (x, 1.2, -2.5) with
  `x = (k + 0.5 - 4) x 1`, custom index k + 1. One top level. Logged:
  `the scene: a floor of 4 strips and 8 bars, a top level of N bytes`.

## The shaders

Each at `#version 460` with `GL_EXT_ray_tracing`. The contract:

```glsl
layout(set = 0, binding = 0) uniform accelerationStructureEXT scene;          // camera.rgen, floor.rchit
layout(set = 0, binding = 1, rgba8) uniform writeonly image2D picture;       // camera.rgen
layout(push_constant) uniform Lobe { uint rays; } lobe;                       // floor.rchit
layout(shaderRecordEXT, std430) buffer Strip { float roughness; float f0; } strip;   // floor.rchit: its record's data
layout(location = 0) rayPayloadEXT vec3 colour;   // camera.rgen; rayPayloadInEXT in night.rmiss and every rchit
layout(location = 1) rayPayloadEXT vec3 seen;     // floor.rchit: a lobe ray's payload
```

- `camera.rgen`: the eye (0, 1.1, 4.2) looking at (0, 0.8, -2.5), the directions as App 130a's (0.42, the picture's
  width over its height); ray type 0: record offset 0, **stride 2**, miss index 0; tmin 0.001, tmax 100, opaque.
- `night.rmiss`: `mix((0.06, 0.07, 0.12), (0.01, 0.012, 0.03), sqrt(clamp(d.y, 0, 1)))`.
- The bars' colours by `(gl_InstanceCustomIndexEXT - 1) % 4`: (1.0, 0.15, 0.6), (0.1, 0.85, 1.0), (1.0, 0.6, 0.1),
  (0.35, 1.0, 0.3).
- `neon.rchit`, a bar seen by a camera ray: the point in the box's own space,
  `gl_ObjectRayOriginEXT + gl_ObjectRayDirectionEXT x gl_HitTEXT`; `across = 1 - 2 |x|`; the colour
  `mix(bar colour, (1, 1, 1), across^3)`: white down the middle of the face you see.
- `seen.rchit`, anything a lobe ray meets: the floor (custom index 0), its own colour (0.015, 0.015, 0.02); a bar, 4
  times its colour.
- `floor.rchit`, the floor seen by a camera ray: the point, the normal n = (0, 1, 0), v = -dir,
  `nv = max(dot(n, v), 0.0001)`, `a = roughness^2`, `k = (roughness + 1)^2 / 8`. For each of `rays` rays s: a seed
  `Hash(launch.x + Hash(launch.y + Hash(s)))` and two numbers `u = Hash(seed) / 2^32`, `v = Hash(seed + 1) / 2^32`, with
  PCG's `Hash` (below); the facet normal
  `cosH = sqrt((1 - u) / (1 + (a^2 - 1) u))`, `sinH = sqrt(max(1 - cosH^2, 0))`,
  `h = (sinH cos 2 pi v, cosH, sinH sin 2 pi v)`; the lobe ray `l = reflect(dir, h)`; if `dot(n, l) <= 0`, it adds
  nothing; otherwise `vh = max(dot(v, h), 0)`, `G = G1(n . l) G1(nv)` with `G1(c) = c / (c (1 - k) + k)`,
  `F = f0 + (1 - f0) (1 - vh)^5`, the weight `G F vh / (nv cosH)`; the lobe ray from the point moved 0.001 along n,
  tmin 0, tmax 100, opaque, **record offset 1**, stride 2, miss index 0, payload location 1; it adds weight times what
  it saw. The colour: (0.015, 0.015, 0.02) plus the sum over `rays`.

```glsl
uint Hash(uint v)   // PCG's output function: a number that looks random, the same for the same input
{
    const uint state = v * 747796405u + 2891336453u;
    const uint word  = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}
```

## The pipeline, the table and every frame

- The picture, the set and every frame as App 130a's (binding 0 the top level for ray generation and closest hit;
  binding 1 the picture); `rays` pushed, 4 bytes for the closest-hit stage.
- The pipeline: the five stages; the groups in this order: general `camera.rgen` (0), general `night.rmiss` (1),
  triangle hit groups `floor.rchit` (2), `neon.rchit` (3) and `seen.rchit` (4); recursion depth 2 (the floor's hit
  shader traces the lobe rays).
- The binding table: `PlanSbt` for 1 miss record and the plan's records, with **8 bytes of record data**
  (`sizeof(Neon::StripRecord)`, a struct of two floats, roughness and F0); the buffer, its start, `ValidateSbt` as
  App 130a's; the hit list from `HitGroupsFor`: every ray type 1 record group 4; ray type 0, the floor's group 2 and
  the bars' group 3; `FillSbt`. Then each strip's data, after the handle of its ray type 0 record, the record
  `RecordFor(plan, 0, g, 0)`: at the hit region's offset plus the record times the stride plus the handle size.

| Strip | Roughness | F0 |
|---|---|---|
| 0 (left) | 0.02 | 0.06 |
| 1 | 0.12 | 0.06 |
| 2 | 0.3 | 0.3 |
| 3 (right) | 0.55 | 0.6 |

  Logged: `the binding table: B bytes; R hit records at H, S bytes apart`.

## Options

| Option | Meaning | Default |
|---|---|---|
| `--rays N` | rays into the lobe for each floor pixel | 64 |

Try `--rays 1` (one ray a pixel: the reflections turn to grain) and `--rays 256` (smoother, from four times the
rays). Each was run on the course's GPU (Lesson 130, Step 20). The checks run with the default at 640 x 360, so other
numbers may fail some of them.

## The checks (`expected.spec`)

Stage 3, `floor.rchit`:

- The floor traces its lobe rays

Stage 5, the picture (each a mean over a patch, since a rough reflection is grainy pixel by pixel):

- A bar seen by the camera runs the bars' camera-ray record: white down its middle
- The glassy strip shows bar 0's reflection, bright
- Between the glassy strip's reflections, the floor stays dark
- Strip 1 reads its own record: roughness 0.12
- Strip 2's reflections stay apart
- Strip 2 shows bar 5's reflection as bright as the BRDF says
- The rough strip glows evenly under its bars

The lobe rays' directions come from a hash of the pixel and the ray's number, not from the time or a counter: every run
and every GPU draws the same integers, so on one GPU the patches' means are the same from run to run (the float maths
after the hash may differ in the last bits from one GPU to another). Lesson 130, Step 6 lists every
mistake measured and where it stops, including those no check can see.

## Running it

```
RunApps.bat 130b
```
