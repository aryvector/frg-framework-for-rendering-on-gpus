# App 132b: a salt flat at sundown

Lesson 132, where the seams show. A wet salt flat at sundown, the sun low ahead and to the left, and five **cairns**
of two stones standing on it, a grey stone with a painted cap. The flat lies **far from its world's origin**, at a
height of 3,000, tilted 2 degrees away from the camera. A ray tracing pipeline: camera rays colour what they hit; the
flat mirrors the sky as much as **Fresnel** says, which is little near the camera and nearly all of it far away, and
both the flat and the stones send **shadow rays** towards the sun.

Every ray that leaves a surface out there leaves it at a **grazing angle**: the reflection rays from the far flat, the
shadow rays towards a sun 10 degrees above the flat. At a height of 3,000 a float's steps are 0.00024 apart, so a hit
point lies off the flat by up to half of one. A ray from the hit point with a fixed tmin of 0.001 clears that only
when it leaves steeply; at a grazing angle it runs on under the flat and meets it again, and dark seams cross the far
flat, row after row. Started from Lesson 129's `OffsetRayOrigin` with tmin 0, every ray clears the flat at any angle.
`--ray_start tmin` shows the seams.

It also uses two older lessons: [124](../../lessons/124-hit-records-for-a-scene.html) (two ray types, so each geometry
has a hit record for each, planned by `PlanHitRecords`, the five cairns sharing one block, and each colour ray's record
carrying its material) and [38](../../lessons/38-energy-conservation-and-fresnel.html) (Schlick's Fresnel decides how
much of the flat is mirror).

## Files

- `Source/main.cpp`: only runs the app, `FRG::Framework::Run<Apps::Saltflat>(argc, argv)`.
- `Source/Saltflat.hpp` and `Source/Saltflat.cpp`: the class `Apps::Saltflat`, derived from `FRG::Framework::App`:
  its Setup and its frames.
- `Source/Shaders/camera.rgen`: one colour ray a pixel.
- `Source/Shaders/sky.rmiss`: a colour ray that meets nothing: the sky. `Source/Shaders/sun.rmiss`: a shadow ray that
  meets nothing: the sun reaches.
- `Source/Shaders/floor.rchit`: the flat's colour, its shadow ray and its reflection ray.
- `Source/Shaders/stone.rchit`: a stone's colour and its shadow ray. `Source/Shaders/shadow.rchit`: a shadow ray that
  meets something.

RunApps builds every `.cpp` in `Source/`, so other names would build too; these are the lesson's, the app loads the
shaders by these paths, and stage 3 checks `Shaders/floor.rchit`.

## The device

A queue that also computes, `ComputeOperations()`, for the trace; graphics stays on, as it is by default, for the
blit. The extensions `VK_KHR_acceleration_structure`, `VK_KHR_deferred_host_operations` and
`VK_KHR_ray_tracing_pipeline`; the features `accelerationStructure`, `rayTracingPipeline` and Vulkan 1.2's
`bufferDeviceAddress`.

## The meshes and the structures

- Three meshes, each its vertices (`Common::Vertex3D`, 32 bytes) and its indices in a `Resources::HostBuffer` with
  the usages build input read only and shader device address: the flat, `Common::MakePlane(1)`; the stone,
  `Common::MakeSphere(0.6, 48, 24)` lifted by 0.6; the cap, `Common::MakeSphere(0.35, 32, 16)` lifted by 1.55.
- Two bottom levels with `RayTracing::BuildBottomLevel` (Lesson 118), each geometry a `TriangleMeshDesc` of stride 32
  (every message of `ValidateTriangles` fails Setup): `flat`, of the flat; `cairn`, of **two geometries, the stone
  first, then the cap**: geometry 0 and geometry 1.
- The hit records (Lesson 124): two ray types, the colour ray 0 and the shadow ray 1. One `InstanceHitRequest` for
  each instance, in instance order: the flat, 1 geometry, a block of its own (`kUniqueBlock`); each of the five
  cairns, 2 geometries, share key 1. `PlanHitRecords` with 2 ray types; every message of `ValidateHitPlan` fails Setup.
  `HitGroupsFor` gives each record its group: a shadow ray's record the shadow group; a colour ray's, the floor group
  for instance 0 and the stone group for a cairn.
- One top level, `RayTracing::BuildTopLevel`, of six instances: the flat, then the five cairns. The flat's space is a
  move to (0, 3000, 0) times a turn of -2 degrees about x. The flat's transform: that times a stretch of
  (4000, 1, 4000); a cairn's: that times a move to its (x, 0, z), in the table's order. Each instance's `sbtOffset` is
  the plan's offset for it; transforms 16 floats column by column. Logged:
  `the hit records: the flat at 0, the cairns' cap at 4, 6 in all` (`RecordFor` of instance 0's geometry 0 and of
  instance 1's geometry 1, colour rays).

| Cairn | x | z |
|---|---|---|
| 1 | -2.2 | -7 |
| 2 | 1.8 | -12 |
| 3 | -4.5 | -22 |
| 4 | 6 | -40 |
| 5 | -10 | -75 |

## The pipeline and the binding table

- A picture of the app's own: the target's size, `VK_FORMAT_R8G8B8A8_UNORM`, storage and transfer source usage.
- The set: binding 0, the picture, a storage image, for the ray generation stage; binding 1, the top level, for the
  ray generation and closest hit stages.
- The pipeline (`RtPipelineBuilder`, Lesson 119): the six shaders, then six groups in this order: 0 ray generation
  (`camera.rgen`), 1 the sky (`sky.rmiss`), 2 the sun (`sun.rmiss`), 3 the floor hit group (`floor.rchit`), 4 the stone
  hit group (`stone.rchit`), 5 the shadow hit group (`shadow.rchit`); recursion depth 3; the set's layout; a push
  constant range of 4 bytes for the closest hit stage: `--ray_start`, 0 for offset, 1 for tmin.
- The binding table (Lesson 123): `QuerySbtLimits`; `PlanSbt` with 2 miss records, the plan's record count of hit
  records, no callables, and 32 bytes of record data; the table's buffer (binding table and device address usage,
  host visible), its start rounded up to the base alignment; every message of `ValidateSbt` fails Setup; `FillSbt`
  with the group handles, raygen group 0, miss groups 1 and 2, and the hit groups of `HitGroupsFor`. Then each colour
  ray's **record data**, after its handle: a colour and a centre (two `vec4`s), written into the record `RecordFor`
  gives: the flat's (instance 0, geometry 0) colour (0.62, 0.60, 0.56); the stone's (instance 1, geometry 0) colour
  (0.46, 0.43, 0.40) and centre (0, 0.6, 0); the cap's (instance 1, geometry 1) colour (0.80, 0.16, 0.10) and centre
  (0, 1.55, 0). Logged: `the binding table: N bytes, 6 hit records of M bytes`.

## One frame

One command buffer: the picture from `UNDEFINED` to `GENERAL`; the pipeline and the set bound; the push constant;
`vkCmdTraceRaysKHR` with the four regions (`StridedRegion`), the target's width and height, depth 1; the picture to
`TRANSFER_SRC_OPTIMAL`; the target from `UNDEFINED` to `TRANSFER_DST_OPTIMAL`; the picture blitted onto it, nearest;
the target to its final layout; one `Submit`. The rays write a picture of the app's own because the target may
have no storage usage: with `--window` it is a swapchain image, made without it (Lesson 37, Step 16).

## The shaders

Every ray carries the same payload, and these constants are the checks':

```glsl
struct Ray { vec3 colour; uint depth; };   // what every ray brings back; depth: how many surfaces it left before

// camera.rgen
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D picture;
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(location = 0) rayPayloadEXT Ray ray;
const vec3  kEye     = vec3(0.0, 3001.6, 0.0);
const vec3  kForward = normalize(vec3(0.0, -0.12, -1.0));
const float kTanHalf = 0.36397023;   // tan 20 degrees: a 40-degree field of view, top to bottom

// floor.rchit and stone.rchit
layout(location = 0) rayPayloadInEXT Ray ray;     // the ray that hit here
layout(location = 1) rayPayloadEXT Ray next;      // the rays sent from here
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
layout(push_constant) uniform Settings { uint rayStart; } settings;   // --ray_start: 0 offset, 1 tmin
layout(shaderRecordEXT, std430) buffer Material { vec4 colour; vec4 centre; } material;   // this hit record's data
const vec3  kSun       = normalize(vec3(-0.5, 0.16, -1.0));   // towards the sun: sky.rmiss's
const vec3  kSunLight  = vec3(1.25, 1.05, 0.85);
const vec3  kSkyLight  = vec3(0.22, 0.24, 0.30);
const float kStart     = 0.001;                               // --ray_start tmin: the fixed tmin
const uint  kColourRay = 0u, kShadowRay = 1u, kRayTypes = 2u;  // sbtRecordOffset, and sbtRecordStride
```

- `camera.rgen`: q, the pixel's centre from -1 to 1 across the launch; right = `normalize(cross(kForward, (0, 1, 0)))`,
  up = `cross(right, kForward)`; the direction `normalize(kForward + (q.x aspect right - q.y up) kTanHalf)`, aspect
  the launch's width over its height. The payload's depth 0; one trace: `gl_RayFlagsOpaqueEXT`, cull 0xFF,
  sbtRecordOffset 0, sbtRecordStride 2, miss 0, from `kEye`, tmin 0, tmax 10000, payload location 0; the colour it
  brings back stored with alpha 1.
- `sky.rmiss`: d, the ray's direction; `up = clamp(d.y, 0, 1)`; the sky `mix((1.0, 0.56, 0.32), (0.16, 0.26, 0.52),
  sqrt(up))`, plus `(1.0, 0.7, 0.4) pow(max(dot(d, kSun), 0), 64) 0.6`; where that dot product is above 0.9995, the sun's
  disc (1.0, 0.95, 0.82) instead; at most 1 in each channel.
- `sun.rmiss`: the colour (1, 1, 1). `shadow.rchit`: the colour (0, 0, 0).
- `Trace(p, n, d, rayType)`, in both closest hit shaders: the start `OffsetRayOrigin(p, n)` (Lesson 129's, in GLSL:
  each coordinate moved by `int(256 n)` steps of its float's bit pattern, away from zero when n points away from zero;
  under 1/32 in size by n / 65536 instead) with tmin 0, or with `--ray_start tmin` the point itself with tmin
  `kStart`; `next` given the colour 0 and the depth one more than this ray's; one trace with `gl_RayFlagsOpaqueEXT`
  (and `gl_RayFlagsTerminateOnFirstHitEXT` for a shadow ray), cull 0xFF, **sbtRecordOffset the ray type,
  sbtRecordStride 2, miss index the ray type**, tmax 10000, payload location 1; it returns `next`'s colour.
- `Lit(p, n)`: `facing = dot(n, kSun)`; the sun `kSunLight facing Trace(p, n, kSun, kShadowRay)` where facing is above 0
  and this ray's depth is below 2, else 0; the colour `material.colour.rgb (sun + kSkyLight)`.
- `floor.rchit`: p, the ray's origin plus its direction times `gl_HitTEXT`; n, `normalize(mat3(gl_ObjectToWorldEXT)
  (0, 1, 0))` (the square's up through the instance's turn: its stretch is along x and z only, so up stays at right
  angles to it); v, back towards the eye; `fresnel = 0.04 + 0.96 (1 - max(dot(n, v), 0))^5`; the diffuse colour
  `Lit(p, n)`; the mirror colour `Trace(p, n, reflect(-v, n), kColourRay)` for a ray of depth 0, else the diffuse
  colour; the colour `mix(diffuse, mirror, fresnel)`.
- `stone.rchit`: p as above; the point in the cairn's own space, `gl_ObjectRayOriginEXT + gl_ObjectRayDirectionEXT
  gl_HitTEXT`; n, `normalize(mat3(gl_ObjectToWorldEXT) (local - material.centre.xyz))`; the colour `Lit(p, n)`.

## Options

| Option | Choices | Default | What it does |
|---|---|---|---|
| `--ray_start` | `offset`, `tmin` | `offset` | where a ray that leaves a surface starts: `OffsetRayOrigin` with tmin 0, or the hit point with tmin 0.001 |

And the standard ones (`--width`, `--height`, `--frames` and the rest). The checks run at 512 x 256, with `offset`.

## The checks (`expected.spec`)

Stage 3, `Shaders/floor.rchit`: **The flat sends rays of its own** and **Those rays start by float steps**.

Stage 5, the picture, at 512 x 256:

- The far flat mirrors the sky evenly: no seams
- The flat in the sun is evenly lit: no seams
- The flat is lit at all
- Near the camera the flat is mostly its own colour
- Far away the flat is mostly a mirror of the sky
- The sun's glow lies in the flat where its tilt puts it
- The nearest cairn's cap is painted
- The nearest cairn's stone is stone
- A farther cairn's cap is painted too
- The nearest cairn's shadow lies on the flat

Stage 3 also stops a flat that sends no rays at all, and one whose rays no longer start from `OffsetRayOrigin`.

Choices no check can see here, measured: the offset origin with tmin 0.001 as well as tmin 0 (no pixel changed); and
the shadow rays' miss index 0, the sky's, instead of 1 (the sunlight tinted by the sky's colour: every check still
passed). Do as above.

## Running it

```
RunApps.bat 132b
```
